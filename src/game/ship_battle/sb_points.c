/* UNIT_STATUS: Matching */
#include "game/ship_battle/sb_points.h"

typedef sbPointActorWork Work;
typedef sbShipPointState Root;
typedef sbPointState Point;
typedef sbPointSlot Slot;
typedef sbPointMatrix Matrix;
typedef sbTamaHitBounds Bounds;

extern sbTargetPointSelection *lbl_80346FB8;
extern Root *lbl_80346FC8[2];
extern UnkTask *mldLookupTaskById(u32);
extern void debugPrintf(const char *,...),setFirstErrorMessage(const char *,s32);
extern void *fn_801E1A74(s32,u32),*memset(void *,s32,u32);
extern void memFree(void *),mapReleaseTaskRecordAndCollider(UnkTask *);
extern s32 shipFindIndexById(s32);
extern void sbBuildAttachedActorMatrix(Matrix *,Work *,void *,void *,Matrix *);
extern f64 __fabs(f64);

const char sbPointMissingLeaderMessage[26]="Leader Ship Is Nothing %d";
const char sbPointMissingShipMessage[29]="Leader Ship Miss {%d} opt=%d";
const char sbMissingHitCollisionMessage[36]="SHIP %d \x82\xCC hit \x83\x52\x83\x8A\x83\x57\x83\x87\x83\x93\x82\xAA\x82\xC8\x82\xA2";

/* [V] Parameter count excludes the leading count word; values are unsigned. */
#define PARAM(work,index) ((work)->definition->parameters->count>(index) ? (work)->definition->parameters->values[index] : 0U)
#define SHIP(side) (lbl_80346FC8[side])
#define HIT(root,index) ((root)->hitPoints[index].work)
#define HALF(root,index,param) ((f32)(PARAM(HIT(root,index),param)>>1))
#define WRAP(value) do { (value)=(u16)(value); if ((value)>=32768) (value)=-(65536-(value)); } while (0)

#pragma dont_inline on

u8 sbGetTargetHitPoint(s32 side) { return lbl_80346FB8->targetPointIndices[side]; }
void sbSetTargetHitPoint(s32 side,u8 pointIndex) { lbl_80346FB8->targetPointIndices[side]=pointIndex; }

void sb_point(UnkTask *task)
{
    Work *work=task->unk24; UnkTask *leader;
    Point *point;
    s32 side;
    Matrix matrix; Matrix *parentMatrix;
    switch (task->unk19[0]) {
    case 0: case 254: task->unk19[0]=1; break;
    case 1:
        leader=mldLookupTaskById(PARAM(work,14)); work->leaderTask=leader;
        if (leader==0) debugPrintf(sbPointMissingLeaderMessage,work->id);
        task->unk19[0]=2;
        point=fn_801E1A74(1,sizeof(*point)); work->pointState=point; memset(point,0,sizeof(*point));
        side=shipFindIndexById(((Work *)work->leaderTask->unk24)->id);
        if (SHIP(side)->shipWork==0) debugPrintf(sbPointMissingShipMessage,work->id,((Work *)work->leaderTask->unk24)->id);
        point->side=side; point->leaderWork=work->leaderTask->unk24;
        point->worldMatrix=SHIP(side)->worldMatrix; point->modelMatrix=SHIP(side)->modelMatrix;
        if (work->definition->parameters->count>=19) {
            point->registered=1; point->kind=PARAM(work,15); point->index=PARAM(work,16);
            point->width=(f32)PARAM(work,17); point->height=(f32)PARAM(work,18);
            point->width=point->width>1.0f ? point->width : 1.0f;
            point->height=point->height>1.0f ? point->height : 1.0f;
            if (work->definition->parameters->count>=20) point->useWorldMatrix=PARAM(work,19); else point->useWorldMatrix=0;
            sbRegisterShipPoint(side,point->kind,point->index,work,point->width,point->height);
        }
        /* fall through */
    case 2:
        point=work->pointState;
        if (point->useWorldMatrix!=0) parentMatrix=point->worldMatrix; else parentMatrix=point->modelMatrix;
        if (point->registered!=0) sbBuildAttachedActorMatrix(parentMatrix,work,0,0,&matrix);
        break;
    case 255: memFree(work->pointState); mapReleaseTaskRecordAndCollider(task); break;
    }
}

void sbRegisterShipPoint(s32 side,s32 kind,s32 index,Work *work,f32 width,f32 height)
{
    Slot *slot;
    if (kind!=2) index&=7;
    switch (kind) {
    case 0: slot=&SHIP(side)->unk9C; break;
    case 1: slot=&SHIP(side)->unkB4[index]; break;
    case 2: index&=31; slot=&SHIP(side)->hitPointPool[index]; break;
    case 3: slot=&SHIP(side)->unk534[index]; break;
    }
    slot->kind=kind; slot->index=index; slot->height=height; slot->width=width; slot->work=work;
    if (kind==2 && index<8) SHIP(side)->hitPoints[index]=SHIP(side)->hitPointPool[index];
}

void sbUpdateShipHitCenter(s32 side)
{
    Root *root=SHIP(side);
    if (HIT(root,0)!=0 && HIT(root,1)!=0 && HIT(root,2)!=0 && HIT(root,3)!=0) {
        root->hitCenter.x=(HIT(root,3)->definition->position.x+(HIT(root,2)->definition->position.x+(HIT(root,0)->definition->position.x+HIT(root,1)->definition->position.x)))/4.0f;
        root->hitCenter.y=(HIT(root,3)->definition->position.y+(HIT(root,2)->definition->position.y+(HIT(root,0)->definition->position.y+HIT(root,1)->definition->position.y)))/4.0f;
        root->hitCenter.z=(HIT(root,3)->definition->position.z+(HIT(root,2)->definition->position.z+(HIT(root,0)->definition->position.z+HIT(root,1)->definition->position.z)))/4.0f;
        root->hitGeometryValid=1;
    } else {
        setFirstErrorMessage(sbMissingHitCollisionMessage,side);
        root->hitCenter.x=0.0f; root->hitCenter.y=0.0f; root->hitCenter.z=0.0f; root->hitGeometryValid=0;
    }
}

s32 sbFindHitPointFarthestFromHeading(s32 side,s32 heading)
{
    s32 pointIndex,bestIndex=0,pointYaw,yawDelta;
    f32 largestYawDistance=0.0f,yawDistance;
    for (pointIndex=0;pointIndex<8;pointIndex++) {
        if (HIT(SHIP(side),pointIndex)!=0) {
            pointYaw=(s32)(182.04445f*HIT(SHIP(side),pointIndex)->definition->rotationDegrees.y); WRAP(pointYaw);
            yawDelta=pointYaw-heading; WRAP(yawDelta);
            yawDistance=(f32)__fabs((f32)yawDelta);
            if (yawDistance>largestYawDistance) { largestYawDistance=yawDistance; bestIndex=pointIndex; }
        }
    }
    return bestIndex;
}

void sbClearHitPointTargets(void)
{
    s32 pointIndex;
    for (pointIndex=0;pointIndex<8;pointIndex++) {
        if (SHIP(0)->hitPoints[pointIndex].work!=0) { SHIP(0)->hitPoints[pointIndex].targetSelected=0; SHIP(0)->hitPoints[pointIndex].work->targetSelected=0; }
        if (SHIP(1)->hitPoints[pointIndex].work!=0) { SHIP(1)->hitPoints[pointIndex].targetSelected=0; SHIP(1)->hitPoints[pointIndex].work->targetSelected=0; }
    }
    for (pointIndex=0;pointIndex<32;pointIndex++) {
        if (SHIP(0)->hitPointPool[pointIndex].work!=0) { SHIP(0)->hitPointPool[pointIndex].targetSelected=0; SHIP(0)->hitPointPool[pointIndex].work->targetSelected=0; }
        if (SHIP(1)->hitPointPool[pointIndex].work!=0) { SHIP(1)->hitPointPool[pointIndex].targetSelected=0; SHIP(1)->hitPointPool[pointIndex].work->targetSelected=0; }
    }
}

void sbSelectHitPoint(s32 side,s32 index)
{
    Work **point=&SHIP(side)->hitPoints[index].work;
    if (*point!=0) { SHIP(side)->hitPoints[index].targetSelected=1; HIT(SHIP(side),index)->targetSelected=1; }
}

void sbGetShipHitBounds(s32 side,Bounds *out)
{
    Root *root=SHIP(side);
    if (root->hitGeometryValid==0) {
        out->positiveX=0.0f; out->negativeX=0.0f; out->positiveZ=0.0f; out->negativeZ=0.0f; out->centerY=0.0f;
        out->faces[0].positiveY=3.0f; out->faces[0].negativeY=3.0f; out->faces[0].sideExtentA=3.0f; out->faces[0].sideExtentB=3.0f;
        out->faces[1].positiveY=3.0f; out->faces[1].negativeY=3.0f; out->faces[1].sideExtentA=3.0f; out->faces[1].sideExtentB=3.0f;
        out->faces[3].positiveY=3.0f; out->faces[3].negativeY=3.0f; out->faces[3].sideExtentA=8.0f; out->faces[3].sideExtentB=8.0f;
        out->faces[2].positiveY=3.0f; out->faces[2].negativeY=3.0f; out->faces[2].sideExtentA=8.0f; out->faces[2].sideExtentB=8.0f;
    } else {
        out->positiveX=HIT(root,0)->definition->position.x; out->negativeX=-HIT(root,1)->definition->position.x;
        out->positiveZ=HIT(root,2)->definition->position.z; out->negativeZ=-HIT(root,3)->definition->position.z; out->centerY=root->hitCenter.y;
        out->faces[0].positiveY=HALF(root,2,18); out->faces[0].negativeY=HALF(root,2,18);
        out->faces[0].sideExtentA=HALF(root,2,17); out->faces[0].sideExtentB=HALF(root,2,17);
        out->faces[1].positiveY=HALF(root,3,18); out->faces[1].negativeY=HALF(root,3,18);
        out->faces[1].sideExtentA=HALF(root,3,17); out->faces[1].sideExtentB=HALF(root,3,17);
        out->faces[2].positiveY=HALF(root,0,18); out->faces[2].negativeY=HALF(root,0,18);
        out->faces[2].sideExtentA=HALF(root,0,17); out->faces[2].sideExtentB=HALF(root,0,17);
        out->faces[3].positiveY=HALF(root,1,18); out->faces[3].negativeY=HALF(root,1,18);
        out->faces[3].sideExtentA=HALF(root,1,17); out->faces[3].sideExtentB=HALF(root,1,17);
    }
}

#pragma dont_inline reset
