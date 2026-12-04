#include "game/status_menu/status_menu_vm_and_field_effects.h"
#include "game/memory.h"

typedef StatusMenuWidget Widget;
typedef StatusMenuSpriteLayout SpriteLayout;
typedef StatusMenuSpriteView Sprite;
typedef statusMenuVmPanelConfig VmPanelConfig;
typedef fldSurfaceEffectActorView SurfaceEffectActor;
typedef fldSurfaceEffectVector Vector;
typedef fldTouchParticle Particle;
typedef fldStormModelInfo ForceInfo;
typedef fldTouchModelInfo ParticleInfo;
extern void *lbl_803470E8,*lbl_803470F0,*lbl_803470F4;
extern UnkTask *lbl_8034710C;
extern s32 lbl_803475D8,lbl_803473A8;
extern SurfaceEffectActor *lbl_80347450;
extern u32 lbl_80310B3C[];
extern struct { u32 levelNextAndGold[3]; } lbl_803073F0;
extern struct { u8 pad0[8]; u8 minigameData[0x1D]; u8 level; u8 pad26[2]; u32 recordValue; } lbl_8030741C;
extern const statusMenuPanelOffset lbl_802EBCC0[];
extern const char *lbl_802EBCB0[];
extern const char lbl_802B48C0[],lbl_802B48CC[],lbl_802B48D8[];
extern const char lbl_8034B57C[],lbl_8034B588[],lbl_8034B598[];
extern const f32 lbl_8034B578,lbl_8034B580,lbl_8034B584,lbl_8034B59C,lbl_8034B5A0,lbl_8034B5A4,lbl_8034B5A8;
extern const f32 lbl_8034B5AC,lbl_8034B5B0,lbl_8034B5B4,lbl_8034B5B8,lbl_8034B5C8,lbl_8034B5CC,lbl_8034B5D0,lbl_8034B5D4;
extern Sprite *spriteImageArchiveGetImage(void *,s32);
extern void menuAnimUpdateEdgePoints(StatusMenuAnimation *);
extern f32 textGetPriority(void),fn_80291A5C(f32);
extern void textSetPriority(f32),textPushColor(void),textSetColor(u32),textPopColor(s32);
extern void *textQueueString(s16,s16,const char *),*textPrintf(s16,s16,const char *,...);
extern void spriteDrawFieldImageTilesWithState(Sprite *,u32,s32,f32,f32,f32,f32);
extern u32 fn_80193F58(void);
extern s32 statusMenuGetVmExplorationResult(void);
extern const char *itemGetName(s16);
extern fldSurfaceEffectCollisionView *collisionContactCreate(u16,u16,u16);
extern s32 collisionSnapPointToSurface(Vector *,fldSurfaceEffectCollisionView *);
extern void vecRotateY(Vector *,Vector *,s32),fldShipAddExternalVelocity(Vector *,f32),mapReleaseTaskRecordAndCollider(UnkTask *);
extern void debugPrintf(const char *,...);
extern void texLoadTexList(void *),texListRelease(void *,s32),drawTransformedObject(fldTouchParticleRender *);
extern void *mldGetChunkPayload(void *);
extern s32 rand(void);
extern u32 sndPlaySequence(s32,s8,s8);
extern void sndStopHandle(u32);
extern void *memcpy(void *,const void *,u32);

void statusMenuInitCardProgressSprites(SpriteLayout *layout)
{
    layout->unk0=-5440.0f; layout->unk4=lbl_8034B53C; layout->unk10=lbl_8034B550; layout->unk14=lbl_8034B53C;
    layout->unk18=lbl_8034B550; layout->unk1C=lbl_8034B53C; layout->unk8=0; layout->unkC=0;
    initAllocSpriteGroupArrays(layout,1,0,1);
    *layout->unk2C=spriteImageArchiveGetImage(lbl_803470E8,2); layout->unk30->x=lbl_8034B53C; layout->unk30->y=lbl_8034B53C;
    *layout->unk20=spriteImageArchiveGetImage(lbl_803470F0,10); layout->unk24->x=lbl_8034B53C; layout->unk24->y=lbl_8034B53C; layout->unk44=0;
}

void statusMenuInitVmPanelConfig(VmPanelConfig *config,s32 mode)
{
    config->mode=mode; config->vmData=lbl_8030741C.minigameData; config->rewards=0;
}

void statusMenuVmPanelTask(UnkTask *task)
{
    Widget *widget=task->unk24;
    StatusMenuAnimation *animation=&widget->unk8;
    VmPanelConfig *config=widget->unkBC;
    if (lbl_803475D8) task->unk19[0]=255;
    switch (task->unk19[0]) {
    case 0: case 254: task->unk19[0]=1; config->rewards=0;
    case 1:
        statusMenuUpdateWidgetAnimation(animation); menuAnimUpdateEdgePoints(animation); widget=task->unk24;
        if (widget->unk0==1) {
            statusMenuDrawWidgetFrame(widget);
            switch (config->mode) {
            case 0: statusMenuDrawVmLevelAndRecord(task->unk24); break;
            case 1: statusMenuDrawVmLevelAndGold(task->unk24); break;
            case 2: statusMenuDrawVmRewards(task->unk24); break;
            }
        }
        break;
    case 100: task->unk19[0]=255; break;
    case 255:
        if (config->rewards) { memFree(config->rewards); config->rewards=0; }
        widgetFreeBuffers(task->unk24); task->unk18|=0x40; break;
    }
}

static inline void drawListIcon(Widget *widget,s32 x,s32 y)
{
    spriteImageArchiveGetImage(lbl_803470F4,0x52)->unk14=(f32)x;
    spriteImageArchiveGetImage(lbl_803470F4,0x52)->unk18=(f32)y;
    spriteDrawFieldImageTilesWithState(spriteImageArchiveGetImage(lbl_803470F4,0x52),0,0,lbl_8034B578+widget->unk74.unk0,lbl_8034B580,lbl_8034B584,lbl_8034B584);
}

/* NON_MATCHING: statusMenuDrawVmRewards - Explicit halfword-wrapping list loop alters register allocation. */
void statusMenuDrawVmRewards(Widget *widget)
{
    StatusMenuParentWork *parent=lbl_8034710C->unk24;
    StatusMenuState *menu=parent->unk0;
    statusMenuVmRewardList *list=((VmPanelConfig *)widget->unkBC)->rewards;
    s16 x=(s16)widget->unk8.unk24,y=(s16)widget->unk8.unk28;
    f32 savedTextPriority=textGetPriority();
    s16 totalRows,firstRow,rowIndex;
    textSetPriority(lbl_8034B578+widget->unk74.unk0); textPushColor(); textSetColor(0xFF201008);
    totalRows=(s16)(list->count+1); firstRow=(s16)((u32)menu->unk44*12U);
    if (totalRows>1) {
        /* Original starts at the count word, reading +2/+4 at each 4-byte step. */
        statusMenuVmRewardEntry *entry=&list->entries[firstRow];
        rowIndex=firstRow;
        while ((s16)rowIndex<(s32)firstRow+12) {
            s32 absoluteRow=(s16)rowIndex;
            s32 rowY=(s32)y+12+(absoluteRow-firstRow)*24;
            if (absoluteRow>=totalRows) break;
            if (absoluteRow==totalRows-1) {
                textQueueString((s16)(x+2),(s16)rowY,lbl_802B48C0);
                textPrintf((s16)(x+180),(s16)rowY,lbl_8034B57C,fn_80193F58());
                drawListIcon(widget,x+254,rowY);
            } else {
                s16 count=entry->quantity;
                const char *name=itemGetName(entry->itemId);
                textQueueString((s16)(x+2),(s16)rowY,name);
                textPrintf((s16)(x+168),(s16)rowY,lbl_8034B588,count);
            }
            ++entry; rowIndex=(s16)(rowIndex+1);
        }
    } else {
        textQueueString((s16)(x+2),(s16)(y+12),lbl_802B48CC);
        textQueueString((s16)(x+2),(s16)(y+36),lbl_802B48C0);
        textPrintf((s16)(x+180),(s16)(y+36),lbl_8034B57C,fn_80193F58());
        drawListIcon(widget,x+254,y+36);
    }
    textPrintf((s16)(x+144),(s16)(y+301),lbl_8034B588,statusMenuGetVmExplorationResult());
    drawListIcon(widget,x+254,y+301); textPopColor(1); textSetPriority(savedTextPriority);
}

/* NON_MATCHING: statusMenuDrawVmLevelAndGold - Repeated typed layout accesses change scheduling. */
void statusMenuDrawVmLevelAndGold(Widget *widget)
{
    s16 x=(s16)widget->unk8.unk24,y=(s16)widget->unk8.unk28;
    f32 savedTextPriority=textGetPriority();
    textSetPriority(lbl_8034B578+widget->unk74.unk0); textPushColor(); textSetColor(0xFF201008);
    textQueueString((s16)(x+lbl_802EBCC0[0].x),(s16)(y+lbl_802EBCC0[0].y),lbl_802EBCB0[0]);
    textPrintf((s16)(x+lbl_802EBCC0[0].x+168),(s16)(y+lbl_802EBCC0[0].y),lbl_8034B598,lbl_803073F0.levelNextAndGold[0]);
    textQueueString((s16)(x+lbl_802EBCC0[1].x),(s16)(y+lbl_802EBCC0[1].y),lbl_802EBCB0[1]);
    textPrintf((s16)(x+lbl_802EBCC0[1].x+144),(s16)(y+lbl_802EBCC0[1].y),lbl_8034B588,lbl_803073F0.levelNextAndGold[1]);
    textQueueString((s16)(x+lbl_802EBCC0[3].x),(s16)(y+lbl_802EBCC0[3].y),lbl_802EBCB0[3]);
    textPrintf((s16)(x+lbl_802EBCC0[3].x+168),(s16)(y+lbl_802EBCC0[3].y),lbl_8034B588,lbl_803073F0.levelNextAndGold[2]);
    textPopColor(1); textSetPriority(savedTextPriority);
}

/* NON_MATCHING: statusMenuDrawVmLevelAndRecord - Explicit caller-derived animation address changes register allocation. */
void statusMenuDrawVmLevelAndRecord(Widget *widget)
{
    /* [V] Sole call: 8019B528. Its r31 is &widget->unk8, set at 8019B478
     * and preserved by every intervening callee. The original 8019BC68
     * prints the low halfword of that address, not a recovered game stat. */
    u16 animationAddress=(u16)(u32)&widget->unk8;
    s16 x=(s16)widget->unk8.unk24,y=(s16)widget->unk8.unk28;
    f32 savedTextPriority=textGetPriority();
    textSetPriority(lbl_8034B578+widget->unk74.unk0); textPushColor(); textSetColor(0xFF201008);
    textQueueString((s16)(x+lbl_802EBCC0[0].x),(s16)(y+lbl_802EBCC0[0].y),lbl_802EBCB0[0]);
    textPrintf((s16)(x+lbl_802EBCC0[0].x+168),(s16)(y+lbl_802EBCC0[0].y),lbl_8034B598,(u32)lbl_8030741C.level);
    textQueueString((s16)(x+lbl_802EBCC0[1].x),(s16)(y+lbl_802EBCC0[1].y),lbl_802EBCB0[1]);
    textPrintf((s16)(x+lbl_802EBCC0[1].x+144),(s16)(y+lbl_802EBCC0[1].y),lbl_8034B588,(u32)animationAddress);
    textQueueString((s16)(x+lbl_802EBCC0[2].x),(s16)(y+lbl_802EBCC0[2].y),lbl_802EBCB0[2]);
    textPrintf((s16)(x+lbl_802EBCC0[2].x+144),(s16)(y+lbl_802EBCC0[2].y),lbl_8034B588,lbl_8030741C.recordValue);
    textPopColor(1); textSetPriority(savedTextPriority);
}

void statusMenuInitVmPanelSprites(SpriteLayout *layout,s32 mode)
{
    layout->unk0=lbl_8034B59C; layout->unk4=lbl_8034B580; layout->unk10=lbl_8034B584; layout->unk14=lbl_8034B580;
    layout->unk18=lbl_8034B584; layout->unk1C=lbl_8034B580; layout->unk8=0; layout->unkC=0;
    switch (mode) {
    case 0: case 1:
        initAllocSpriteGroupArrays(layout,1,1,1); spriteSetSlotInGroup(layout,0,spriteImageArchiveGetImage(lbl_803470F4,0x4E),0,0,2);
        *layout->unk20=spriteImageArchiveGetImage(lbl_803470F0,0x68); layout->unk24->x=lbl_8034B580; layout->unk24->y=lbl_8034B580;
        *layout->unk2C=spriteImageArchiveGetImage(lbl_803470E8,11); layout->unk30->x=lbl_8034B580; layout->unk30->y=lbl_8034B580;
        layout->unk44=spriteImageArchiveGetImage(lbl_803470F0,0x6A);
        break;
    case 2:
        initAllocSpriteGroupArrays(layout,2,0,1);
        layout->unk20[0]=spriteImageArchiveGetImage(lbl_803470F0,0x20); layout->unk24[0].x=lbl_8034B580; layout->unk24[0].y=lbl_8034B5A0;
        layout->unk20[1]=spriteImageArchiveGetImage(lbl_803470F0,0x1F); layout->unk24[1].x=lbl_8034B580; layout->unk24[1].y=lbl_8034B5A4;
        *layout->unk2C=spriteImageArchiveGetImage(lbl_803470E8,12); layout->unk30->x=lbl_8034B580; layout->unk30->y=lbl_8034B580;
        layout->unk44=spriteImageArchiveGetImage(lbl_803470F0,0x6B);
        break;
    }
}

/* NON_MATCHING: fldStormInitForceVolume - Typed model configuration changes conversion scheduling. */
void fldStormInitForceVolume(UnkTask *task,SurfaceEffectActor *actor)
{
    fldSurfaceEffectModelView *model=actor->model;
    ForceInfo *info;
    task->unk19[0]=5;
    if (!model) return;
    actor->collision=collisionContactCreate(0xFFFF,(u16)model->id,2);
    if (!actor->collision) return;
    info=model->info;
    if (!info || (s32)info->kind<=10) return;
    actor->flag=info->disableFlagIndex; actor->mode=info->mode;
    switch (info->mode) {
    case 0:
        if (info->kind==15 && info->upperY>info->lowerY) {
            actor->velocityStep=lbl_8034B5AC*(f32)info->velocityStep; actor->speedLimit=lbl_8034B5AC*(f32)info->speedLimit;
            actor->upperY=lbl_8034B5B0*(f32)info->upperY; actor->lowerY=lbl_8034B5B0*(f32)info->lowerY;
            actor->forceHeading=(s32)(lbl_8034B5B4*(lbl_8034B5B0*(f32)info->headingOrCenterX));
            actor->externalVelocityStep.y=lbl_8034B5B8; actor->externalVelocityStep.x=lbl_8034B5B8; actor->externalVelocityStep.z=-actor->velocityStep;
            vecRotateY(&actor->externalVelocityStep,&actor->externalVelocityStep,actor->forceHeading); task->unk19[0]=3;
        }
        break;
    case 1:
        if (info->kind==16 && info->upperY>info->lowerY) {
            actor->velocityStep=lbl_8034B5AC*(f32)info->velocityStep; actor->speedLimit=lbl_8034B5AC*(f32)info->speedLimit;
            actor->upperY=lbl_8034B5B0*(f32)info->upperY; actor->lowerY=lbl_8034B5B0*(f32)info->lowerY;
            actor->position.x=lbl_8034B5B0*(f32)info->headingOrCenterX; actor->position.z=lbl_8034B5B0*(f32)info->centerZ;
            actor->externalVelocityStep.y=lbl_8034B5B8; task->unk19[0]=4;
        }
        break;
    }
}

static inline BOOL withinForce(SurfaceEffectActor *actor,Vector *point)
{
    s32 disableFlagIndex=actor->flag;
    f32 playerY;
    if (disableFlagIndex>=0 && (lbl_80310B3C[(u32)disableFlagIndex>>5]&(1U<<((u32)disableFlagIndex&31)))) return 0;
    playerY=lbl_80347450->position.y;
    /* blt rejects ordered upperY<playerY. The following ble admits unordered. */
    if (actor->upperY<playerY || actor->lowerY>playerY) return 0;
    *point=lbl_80347450->position;
    return collisionSnapPointToSurface(point,actor->collision);
}

/* NON_MATCHING: stormgrd - pass 1: shared typed volume predicate and state switch change branch/register layout. */
void stormgrd(UnkTask *task)
{
    SurfaceEffectActor *actor=task->unk24;
    Vector point;
    f32 deltaX,deltaZ,distanceSquared,velocityScale;
    switch (task->unk19[0]) {
    case 0: case 1: case 254:
        if (!lbl_80347450 || !lbl_803473A8) { task->unk19[0]=1; break; }
    case 2: fldStormInitForceVolume(task,actor); break;
    case 3:
        if (withinForce(actor,&point)) fldShipAddExternalVelocity(&actor->externalVelocityStep,actor->speedLimit);
        break;
    case 4:
        if (withinForce(actor,&point)) {
            deltaZ=lbl_80347450->position.z-actor->position.z; deltaX=lbl_80347450->position.x-actor->position.x;
            distanceSquared=(deltaX*deltaX)+(deltaZ*deltaZ);
            if (lbl_8034B5A8<distanceSquared) {
                velocityScale=actor->velocityStep/fn_80291A5C(distanceSquared);
                actor->externalVelocityStep.x=deltaX*velocityScale; actor->externalVelocityStep.z=deltaZ*velocityScale; fldShipAddExternalVelocity(&actor->externalVelocityStep,actor->speedLimit);
            }
        }
        break;
    case 5: debugPrintf(lbl_802B48D8,actor->id); break;
    default:
        if (actor->collision) { memFree(actor->collision); actor->collision=0; }
        mapReleaseTaskRecordAndCollider(task); break;
    }
}

/* NON_MATCHING: fldTouch - Typed particle setup and explicit CR signs alter stack/registers. */
void fldTouch(UnkTask *task)
{
    SurfaceEffectActor *actor=task->unk24;
    ParticleInfo *info=actor->model->info;
    f32 deltaX,deltaZ,horizontalSpeed,trailDistanceScale,lateralRandom,trailCoordinate,lateralVelocity,verticalVelocityRange;
    Vector point;
    UnkTask *particleTask;
    Particle *particle;
    u16 surfaceCode;
    s32 signX,signZ;
    if (!lbl_80347450) return;
    switch (task->unk19[0]) {
    case 0: texLoadTexList(actor->textureList); ++task->unk19[0];
    case 1:
        deltaZ=lbl_80347450->position.z-lbl_80347450->previousPosition.z;
        deltaX=lbl_80347450->position.x-lbl_80347450->previousPosition.x;
        horizontalSpeed=fn_80291A5C(deltaX*deltaX+deltaZ*deltaZ);
        surfaceCode=lbl_80347450->collision->surfaceCode;
        if (!(surfaceCode>>8) || ((surfaceCode>>8)&0x7F)!=info->surfaceKind) break;
        memcpy(&point,&lbl_80347450->position,sizeof(point)); collisionSnapPointToSurface(&point,lbl_80347450->collision);
        if (lbl_80347450->position.y<point.y || lbl_80347450->position.y>point.y+info->maxHeightAboveSurface || !(horizontalSpeed>info->minHorizontalSpeed)) break;
        actor->mode=1;
        if (!(lbl_8034B5C8*(f32)rand()>info->spawnRejectionThreshold)) break;
        particleTask=taskCreateAfterParentWithWork(task,fldTouchParticleUpdate,0x5C);
        if (!particleTask) break;
        trailDistanceScale=info->trailPositionScale*(lbl_8034B5C8*(f32)rand());
        lateralRandom=lbl_8034B5C8*(f32)rand();
        particleTask->unk24=particleTask+1; particle=particleTask->unk24;
        particle->render.textureList=actor->textureList; particle->render.object=mldGetChunkPayload(actor->objectChunk);
        particle->render.position.y=lbl_80347450->position.y+info->particleYOffset;
        particle->render.rotation.x=(u32)(s32)(lbl_8034B5CC*(lbl_8034B5C8*(f32)rand()));
        particle->render.rotation.y=(u32)(s32)(lbl_8034B5CC*(lbl_8034B5C8*(f32)rand()));
        particle->render.rotation.z=(u32)(s32)(lbl_8034B5CC*(lbl_8034B5C8*(f32)rand()));
        particle->render.scale.x=info->particleScale; particle->render.scale.y=info->particleScale; particle->render.scale.z=info->particleScale;
        particle->remainingFrames=info->lifetimeFrames; particle->horizontalDrag=info->horizontalDrag; particle->gravity=info->gravity;
        particle->angularVelocity.x=(u32)(s32)((f32)info->maxSpin*(lbl_8034B5C8*(f32)rand()));
        particle->angularVelocity.y=(u32)(s32)((f32)info->maxSpin*(lbl_8034B5C8*(f32)rand()));
        particle->angularVelocity.z=(u32)(s32)((f32)info->maxSpin*(lbl_8034B5C8*(f32)rand()));
        if (lbl_8034B5C8*(f32)rand()>lbl_8034B5D0) {
            signZ=(deltaZ>lbl_8034B5D4)-(deltaZ<lbl_8034B5D4); signX=(deltaX>lbl_8034B5D4)-(deltaX<lbl_8034B5D4);
            trailCoordinate=deltaX*trailDistanceScale+lbl_80347450->position.x;
            particle->render.position.x=info->lateralOffset*(f32)signZ+trailCoordinate;
            trailCoordinate=deltaZ*trailDistanceScale+lbl_80347450->position.z;
            particle->render.position.z=-(info->lateralOffset*(f32)signX-trailCoordinate);
            lateralVelocity=deltaZ*info->lateralVelocityScale; particle->velocity.x=lateralRandom*lateralVelocity+deltaX;
            verticalVelocityRange=horizontalSpeed*info->speedToVerticalVelocity;
            particle->velocity.y=verticalVelocityRange*(lbl_8034B5C8*(f32)rand())+info->baseVerticalVelocity;
            lateralVelocity=deltaX*info->lateralVelocityScale; particle->velocity.z=-(lateralRandom*lateralVelocity-deltaZ);
        } else {
            signZ=(deltaZ>lbl_8034B5D4)-(deltaZ<lbl_8034B5D4); signX=(deltaX>lbl_8034B5D4)-(deltaX<lbl_8034B5D4);
            trailCoordinate=deltaX*trailDistanceScale+lbl_80347450->position.x;
            particle->render.position.x=-(info->lateralOffset*(f32)signZ-trailCoordinate);
            trailCoordinate=deltaZ*trailDistanceScale+lbl_80347450->position.z;
            particle->render.position.z=info->lateralOffset*(f32)signX+trailCoordinate;
            lateralVelocity=deltaZ*info->lateralVelocityScale; particle->velocity.x=-(lateralRandom*lateralVelocity-deltaX);
            verticalVelocityRange=horizontalSpeed*info->speedToVerticalVelocity;
            particle->velocity.y=verticalVelocityRange*(lbl_8034B5C8*(f32)rand())+info->baseVerticalVelocity;
            lateralVelocity=deltaX*info->lateralVelocityScale; particle->velocity.z=lateralRandom*lateralVelocity+deltaZ;
        }
        break;
    case 255:
        if (actor->textureList) texListRelease(actor->textureList,0);
        if (actor->flag) { actor->flag=0; sndStopHandle(actor->soundHandle); }
        mapReleaseTaskRecordAndCollider(task); return;
    }
    if (info->surfaceKind==8) {
        if (actor->mode) {
            actor->mode=0;
            if (!actor->flag) { actor->flag=1; actor->soundHandle=sndPlaySequence(8,5,8); }
        } else if (actor->flag) { actor->flag=0; sndStopHandle(actor->soundHandle); }
    }
}

void fldTouchParticleUpdate(UnkTask *task)
{
    Particle *particle=task->unk24;
    if (task->unk8->unk18&0x40) { task->unk18|=0x40; return; }
    switch (task->unk19[0]) {
    case 0:
        particle->render.position.x+=particle->velocity.x; particle->render.position.y+=particle->velocity.y;
        particle->render.position.z+=particle->velocity.z;
        particle->render.rotation.x+=particle->angularVelocity.x; particle->render.rotation.y+=particle->angularVelocity.y; particle->render.rotation.z+=particle->angularVelocity.z;
        particle->velocity.y-=particle->gravity; particle->velocity.x*=particle->horizontalDrag; particle->velocity.z*=particle->horizontalDrag;
        drawTransformedObject(&particle->render); --particle->remainingFrames;
        if ((s32)particle->remainingFrames<=0) task->unk19[0]=255;
        break;
    case 255: task->unk18|=0x40; break;
    }
}
