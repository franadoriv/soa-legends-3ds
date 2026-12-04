#include "game/battle/b_effect_visuals.h"
#include "game/memory.h"

/* [V] Offsets and widths below come from this unit's reference instructions.
 * [I] These views deliberately leave the larger engine records uninterpreted. */
#define AT(p, n) ((u8 *)(p) + (n))
#define B(p, n) (*(u8 *)AT(p, n))
#define H(p, n) (*(s16 *)AT(p, n))
#define UH(p, n) (*(u16 *)AT(p, n))
#define W(p, n) (*(s32 *)AT(p, n))
#define UW(p, n) (*(u32 *)AT(p, n))
#define F(p, n) (*(f32 *)AT(p, n))
#define P(p, n) (*(void **)AT(p, n))
#define V(p, n) ((bEffectVector3 *)AT(p, n))
#define STATE(t) ((t)->unk19[0])

extern void *memset(void *, s32, u32);
extern void *memcpy(void *, const void *, u32);
extern s32 rand(void);
extern u8 lbl_8030A10C[];
extern const char bModelPolygonAllocationError[];
typedef struct bResourceDigitCharacters { char text[11]; } bResourceDigitCharacters;
typedef struct bResourceModelGroupCharacters { char text[7]; } bResourceModelGroupCharacters;
/* [V] The three read-only objects, the vertex-stride table, and the scalar
 * section compare byte for byte with the assigned reference contributions.
 * The character switch emits the remaining 0xB8-byte .data jump table.
 * [I] Original object/symbol grouping within the scalar pool is unknown. */
const bEffectVector3 bEffectZeroVector = {0.0f, 0.0f, 0.0f};
const char bResourceNameDigits[12] = "0123456789";
const char bModelPolygonAllocationError[] = "Memory Allocate Error(bGetModelPolygonData)";
u8 bModelVertexStrideWords[20] = {4,8,3,4,4,4,4,4,4,6,7,7,7,7,7,7,4,5,5,0};
const bResourceModelGroupCharacters bResourceNameModelGroups = {"abgABG"};

extern void bRetainMldFileId(s32);
extern void bFreeMldFileId(s32);
extern s16 animLookupFrameIndex(s16, const void *, s16, s16);
extern void bEffectCheckRestoreAbort(void *, u8 *);
extern void bEffectResetStageFade(void);
extern void vecCopy(const void *, void *);
extern void vecNormalizeInPlace(void *);
extern void memAllocFilled(void *, u32, s32);
extern UnkTask *bEffectCreateCountedTask(UnkTaskCallback);
extern void bEffectPolygonFragmentTask(UnkTask *);
extern void drawStateInitDefault(void *);
extern s32 drawStatePush(void *);
extern void drawStatePop(s32);
extern s32 drawGetPrimitiveFlags(void);
extern void drawSetPrimitiveFlags(s32);
extern void drawScreenRectPacket(void *);
extern void drawTexturedWorldQuad(void *);
extern void spriteDrawSegmentQuads(void *);
extern void fn_80296E4C(u32);
extern void fn_80296DC8(u32);
extern void fn_80299040(void *);
extern void njPushMatrixEx(void);
extern void njPopMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern void njTranslate(void *, f32, f32, f32);
extern void njScale(void *, f32, f32, f32);
extern void njRotateXYZ(void *, s32, s32, s32);
extern void njUnitMatrix(void *);
extern void njTranslateV(void *, const void *);
extern void njMultiMatrix(void *, const void *);
extern void njRotateY(void *, s32);
extern void njCalcPoint(void *, const void *, void *);
extern f32 njSin(s32);
extern void nodeCopyFlagsByMask(void *, void *, s16, void *, s32);
extern void bModelForceAlphaBlendDrawState(s32, void *);
extern void renderApplyFog(void *);
extern void drawObjectMotionWrappedAngles(void *, void *, u8, f32);
extern void drawObjectMotion(void *, void *, u8, f32);
extern void bActorPopRenderParameters(void);
extern void vecCalcRibbonBendOffset(void *, const void *, const void *, f32, f32);
extern void drawSubmitTextureStrip3D(void *, s32, void *, u32, s32, s32);
extern void drawSubmitColorStrip3D(void *, u32, s32, s32);
extern s32 modelFindChunk(u8, void *, void *, void *, s32, s32, s32);
extern void modelFindNthChunkByType(u8, void *, void *, u16);
extern s32 nodeFindModelChunk(u8, void *, void *);
extern void debugPrintf(const char *, ...);

/* [V] The fade macros preserve the separate single-precision operations and
 * the zero-duration paths, including the frame on which cleanup is requested. */
#define FADE_START(w, a, p, frame) \
    if ((frame) >= H(p, 0x18) && H(p, 0x1A) != 0) \
        F(w, a) = -1.0f + 1.0f / (f32)H(p, 0x1A); \
    else F(w, a) = -1.0f
#define FADE_STEP(t, w, a, p, frame) \
    if ((frame) >= H(p, 0x18) && F(w, a) < 0.0f && (frame) < H(p, 0x16)) { \
        F(w, a) += 1.0f / (f32)H(p, 0x1A); \
        if (F(w, a) > 0.0f) F(w, a) = 0.0f; \
    } \
    if ((frame) >= H(p, 0x16) && H(p, 0x14) < H(p, 0x16)) { \
        if (H(p, 0x1C) != 0) { \
            F(w, a) -= 1.0f / (f32)H(p, 0x1C); \
            if (F(w, a) <= -1.0f) { F(w, a) = -1.0f; STATE(t) = 250; } \
        } else STATE(t) = 250; \
    }
#define FINISH(t) do { (t)->unk18 |= 0x40; W(lbl_8030A10C, 0x1C4)--; } while (0)

/* NON_MATCHING: bEffectScrollingOverlayTask - Offset-based draw records and fade branches still change register allocation and stack layout. */
void bEffectScrollingOverlayTask(UnkTask *task)
{
    void *base = task->unk24;
    void *work = P(base, 0x4C);
    void *parameters;
    u8 draw[0x34], drawState[0x28];
    s32 i, savedPrimitiveFlags;
    switch (STATE(task)) {
    case 0:
        bRetainMldFileId(W(P(work, 0x14), 8));
        STATE(task) = 1;
        W(task->unk24, 0x50) = W(P(work, 0x14), 8);
        W(task->unk24, 0x54) = -1;
    case 1:
        parameters = P(work, 0x14);
        if (H(work, 0) < H(parameters, 0x14)) break;
        FADE_START(work, 8, parameters, H(work, 0));
        STATE(task) = 2;
    case 2:
        parameters = P(work, 0x14);
        FADE_STEP(task, work, 8, parameters, H(work, 0));
        parameters = P(work, 0x14);
        H(work, 0xC) = animLookupFrameIndex(H(work, 2), AT(parameters, 0x1E), H(parameters, 0x11E), H(parameters, 0x120));
        drawStateInitDefault(drawState);
        if (UW(P(work, 0x14), 0x10) & 0x20000000) { W(drawState, 0x1C)=8; W(drawState, 0x20)=10; }
        if (drawStatePush(drawState)) {
            H(draw,0)=0; H(draw,2)=0; H(draw,4)=640; H(draw,6)=480;
            if (UW(P(work,0x14),0x10)&0x200000) { P(draw,0x30)=0; H(work,0xC)=0; }
            else { P(draw,0x30)=P(base,8); if(H(work,0xC)<0) H(work,0xC)=0; }
            H(draw,8)=H(work,0xC);
            for(i=0;i<4;i++) {
                B(draw,0x10+4*i)=(s32)(255.0f*F(work,8))+255;
                B(draw,0x11+4*i)=B(P(work,0x14),0x128);
                B(draw,0x12+4*i)=B(P(work,0x14),0x127);
                B(draw,0x13+4*i)=B(P(work,0x14),0x126);
            }
            H(work,0xE)+=H(P(work,0x14),0x122); H(work,0x10)+=H(P(work,0x14),0x124);
            if(H(work,0xE)<-255) H(work,0xE)=255;
            if(H(work,0xE)>255) H(work,0xE)=-255;
            if(H(work,0x10)<-255) H(work,0x10)=255;
            if(H(work,0x10)>255) H(work,0x10)=-255;
            H(draw,0x20)=H(work,0xE); H(draw,0x22)=H(work,0x10);
            H(draw,0x24)=H(work,0xE)+255; H(draw,0x26)=H(work,0x10);
            H(draw,0x28)=H(work,0xE)+255; H(draw,0x2A)=H(work,0x10)+255;
            H(draw,0x2C)=H(work,0xE); H(draw,0x2E)=H(work,0x10)+255;
            bEffectSetTextureWrapFlags(0); savedPrimitiveFlags=drawGetPrimitiveFlags();
            drawSetPrimitiveFlags(W(base,0x50)==0x19E15 ? 0x1000 : 0x5000);
            drawScreenRectPacket(draw); drawSetPrimitiveFlags(savedPrimitiveFlags); drawStatePop(0);
        }
        H(work,2)++;
        break;
    case 249: case 250:
        bFreeMldFileId(W(P(work,0x14),8)); memFree(work); FINISH(task); return;
    }
    H(work,0)++; bEffectCheckRestoreAbort(P(work,0x14),task->unk19);
}

/* NON_MATCHING: bParseResourceFileName - Character switch and signed-short digit loops retain different scheduling after structured loop probes. */
u8 bParseResourceFileName(const void *fileName, s32 *fileId)
{
    const s8 *text=fileName;
    bResourceDigitCharacters digits = *(const bResourceDigitCharacters *)bResourceNameDigits;
    bResourceModelGroupCharacters modelGroups = bResourceNameModelGroups;
    s32 placeValue = 1000000, decodedId = 0;
    s32 kind = -1;
    s16 characterIndex,digitIndex;
    switch (*text) {
    case 'P': case 'p': kind=3; break;
    case 'C': case 'c': return 0;
    case 'M': case 'm':
        for(characterIndex=0;characterIndex<3;characterIndex++) if(text[1]==modelGroups.text[characterIndex] || text[1]==modelGroups.text[characterIndex+3]) { decodedId=characterIndex*1000; break; }
        for(characterIndex=2,placeValue=100;characterIndex<5;characterIndex++,placeValue/=10)
            for(digitIndex=0;digitIndex<10;digitIndex++) if(digits.text[digitIndex]==text[characterIndex]) { decodedId+=placeValue*digitIndex; break; }
        decodedId+=10000000; kind=0; break;
    case 'E': case 'e':
        for(characterIndex=1;characterIndex<8;characterIndex++,placeValue/=10)
            for(digitIndex=0;digitIndex<10;digitIndex++) if(digits.text[digitIndex]==text[characterIndex]) { decodedId+=placeValue*digitIndex; break; }
        kind=1; break;
    case 'F': case 'f': kind=2; break;
    case 'D': case 'd': if(text[1]=='0') kind=2; break;
    }
    *fileId=decodedId;
    return kind;
}

/* NON_MATCHING: taskDrawModelAtPosition - Material copies and optional color paths have different stack allocation and instruction scheduling. */
void taskDrawModelAtPosition(UnkTask *task, void *textures, void *nodeMask, const void *scale,
                 const u8 *color, const void *position, s32 applySpecialColor, f32 frame, f32 alpha, f32 colorIntensity)
{
    void *base=task->unk24, *work=P(base,0x4C);
    u8 savedDrawFlags=B(base,0x44), drawState[0x28];
    if(nodeMask) nodeCopyFlagsByMask(P(P(base,0x10),0x2C),P(work,0x158),H(base,0x14),nodeMask,256);
    fn_80299040(textures); njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
    njTranslate(0,F(position,0),F(position,4),F(position,8));
    njRotateXYZ(0,W(base,0x28),W(base,0x2C),W(base,0x30));
    njScale(0,F(base,0x34)*F(scale,0),F(base,0x38)*F(scale,4),F(base,0x3C)*F(scale,8));
    if(P(work,0x5C)) {
        drawStateInitDefault(drawState); bModelForceAlphaBlendDrawState(W(work,0x154),drawState);
        if(F(drawState,0xC)>alpha) F(drawState,0xC)=alpha;
        if(color) { F(drawState,0x10)=-1.0f+color[1]/255.0f; F(drawState,0x14)=-1.0f+color[2]/255.0f; F(drawState,0x18)=-1.0f+color[3]/255.0f; }
        if(applySpecialColor) {
            *(bEffectActorDrawStateCopy *)AT(work,0x1A0)=*(bEffectActorDrawStateCopy *)AT(work,0x164);
            UW(work,0x1D4)=((u32)color[3]<<24)|((u32)color[2]<<16)|((u32)color[1]<<8)|255;
            F(work,0x1D8)=colorIntensity; W(work,0x1D0)=1; renderApplyFog(AT(work,0x1A0));
        }
        if(alpha<0.0f) { UW(drawState,8)|=0x300; B(base,0x44)=2; }
        if(drawStatePush(drawState)) {
            if ((UW(P(work,0xDC),8+H(work,0xEA)*24)|UW(P(work,0xDC),8+H(work,0xE8)*24))&0x200000)
                drawObjectMotionWrappedAngles(P(work,0x158),P(work,0x5C),B(base,0x44),frame);
            else drawObjectMotion(P(work,0x158),P(work,0x5C),B(base,0x44),frame);
            bActorPopRenderParameters();
        }
        if(alpha<0.0f) B(base,0x44)=savedDrawFlags;
    }
    njPopMatrixEx();
}

#pragma dont_inline on
/* NON_MATCHING: bEffectDrawScaledQuad - Quad construction and alpha clamp retain different loop and register scheduling. */
void bEffectDrawScaledQuad(void *parameters, const void *scale, void *textures, const void *uv, const void *corners, f32 alpha)
{
    bEffectQuadPacket draw;
    s16 alphaDelta=(s32)(255.0f*alpha), vertexAlpha, cornerIndex;
    draw.textures=textures; draw.unk38=0; draw.textureIndex=0;
    for(cornerIndex=0;cornerIndex<4;cornerIndex++) {
        draw.positions[cornerIndex].x=F(scale,0)*F(corners,cornerIndex*12);
        draw.positions[cornerIndex].y=F(scale,4)*F(corners,4+cornerIndex*12);
        draw.positions[cornerIndex].z=F(scale,8)*F(corners,8+cornerIndex*12);
        vertexAlpha=B(parameters,0x6C+cornerIndex*4)+alphaDelta;
        if(vertexAlpha<0) vertexAlpha=0; if(vertexAlpha>255) vertexAlpha=255; if(vertexAlpha>B(parameters,0x6C+cornerIndex*4)) vertexAlpha=B(parameters,0x6C+cornerIndex*4);
        draw.colors[cornerIndex].a=vertexAlpha; draw.colors[cornerIndex].r=B(parameters,0x6D+cornerIndex*4);
        draw.colors[cornerIndex].g=B(parameters,0x6E + cornerIndex*4); draw.colors[cornerIndex].b=B(parameters,0x6F+cornerIndex*4);
        draw.uv[cornerIndex][0]=H(uv,cornerIndex*4); draw.uv[cornerIndex][1]=H(uv,2+cornerIndex*4);
    }
    bEffectSetTextureWrapFlags(UW(parameters,0x80)); drawTexturedWorldQuad(&draw);
}
#pragma dont_inline reset

void bEffectSetTextureWrapFlags(u32 flags)
{
    u32 clampU=flags&0x80000000;
    u32 mirrorU;
    if(clampU && (flags&0x40000000)) fn_80296E4C(0x18000);
    else if(clampU) fn_80296E4C(0x10000);
    else if(flags&0x40000000) fn_80296E4C(0x8000);
    else fn_80296E4C(0);
    mirrorU=flags&0x20000000;
    if(mirrorU && (flags&0x10000000)) fn_80296DC8(0x60000);
    else if(mirrorU) fn_80296DC8(0x40000);
    else if(flags&0x10000000) fn_80296DC8(0x20000);
    else fn_80296DC8(0);
}

#pragma dont_inline on
/* NON_MATCHING: bEffectSpawnPolygonFragment - Embedded triangle ownership and copies use offset views; loop and structure-copy probes still differ. */
void bEffectSpawnPolygonFragment(UnkTask *task, s16 polygonIndex, s32 spinEnabled, const void *request)
{
    void *base=task->unk24,*work=P(base,0x4C);
    bEffectPolygon *poly=(bEffectPolygon *)P(work,0x24)+polygonIndex;
    UnkTask *newTask;
    void *fragmentWork,*fragmentPolygon;
    s32 vertexIndex,fileId;
    if(!poly->uv) return;
    newTask=bEffectCreateCountedTask(bEffectPolygonFragmentTask);
    memAllocFilled(&newTask->unk24,0x58,0);
    memAllocFilled(AT(newTask->unk24,0x4C),0xE8,0);
    fragmentWork=P(newTask->unk24,0x4C);
    P(fragmentWork,0x38)=P(base,8); vecCopy(&poly->position,AT(fragmentWork,8)); vecCopy(&poly->velocity,AT(fragmentWork,0x14));
    F(fragmentWork,0x2C)=F(work,0x10); F(fragmentWork,0x30)=0.9f; UW(fragmentWork,0x40)=0xB4000000;
    H(fragmentWork,0x48)=5; H(fragmentWork,2)=0; H(fragmentWork,4)=H(work,0x16);
    B(fragmentWork,0x44)=(s32)(255.0f*(1.0f+F(work,0x18)));
    *(bEffectRequestHeader *)AT(fragmentWork,0xD8)=*(const bEffectRequestHeader *)request;
    if(H(work,0x14)) B(fragmentWork,0x45)=B(fragmentWork,0x44)/H(work,0x14); else B(fragmentWork,0x45)=B(fragmentWork,0x44);
    W(fragmentWork,0x4C)=1; P(fragmentWork,0x50)=AT(fragmentWork,0x54); fragmentPolygon=P(fragmentWork,0x50);
    W(fragmentPolygon,0x10)=poly->textureIndex; W(fragmentPolygon,0x14)=poly->unk14;
    vecCopy(&poly->position,AT(fragmentPolygon,0x18)); vecCopy(&poly->velocity,AT(fragmentPolygon,0x24));
    P(fragmentPolygon,0)=AT(fragmentWork,0x90); P(fragmentPolygon,4)=AT(fragmentWork,0xB4); P(fragmentPolygon,8)=AT(fragmentWork,0xC0);
    for(vertexIndex=0;vertexIndex<3;vertexIndex++) { *V(P(fragmentPolygon,0),vertexIndex*12)=poly->vertices[vertexIndex]; UW(P(fragmentPolygon,4),vertexIndex*4)=poly->colors[vertexIndex]; UW(P(fragmentPolygon,8),vertexIndex*4)=UW(poly->uv,vertexIndex*4); }
    UW(fragmentPolygon,0xC)=poly->vertexCount; poly->vertexCount=0;
    bParseResourceFileName(AT(P(base,0x10),0xC),&fileId); W(fragmentWork,0xD0)=fileId; W(fragmentWork,0xD4)=spinEnabled;
}
#pragma dont_inline reset

/* NON_MATCHING: bEffectDrawWavyRibbon - Ribbon interpolation and four-color updates retain different loop scheduling and stack allocation. */
void bEffectDrawWavyRibbon(void *ribbon)
{
    bEffectVector3 point, bend;
    f32 angle=0.0f, angleStep=180.0f/(f32)H(ribbon,0x28);
    f32 dx=(F(ribbon,0xC)-F(ribbon,0))/(f32)(H(ribbon,0x28)-1);
    f32 dy=(F(ribbon,0x10)-F(ribbon,4))/(f32)(H(ribbon,0x28)-1);
    f32 dz=(F(ribbon,0x14)-F(ribbon,8))/(f32)(H(ribbon,0x28)-1);
    u8 drawState[0x28],draw[0x50];
    u16 segmentIndex,cornerIndex;
    *V(P(ribbon,0x44),0)=*V(ribbon,0);
    vecCopy(ribbon,&point);
    for(segmentIndex=1;segmentIndex<H(ribbon,0x28)-1;segmentIndex++) {
        point.x+=dx; point.y+=dy; point.z+=dz; angle+=angleStep;
        *V(P(ribbon,0x44),segmentIndex*12)=point;
        vecCalcRibbonBendOffset(&bend,ribbon,AT(ribbon,0xC),F(ribbon,0x24),angle);
        F(P(ribbon,0x44),segmentIndex*12+4)+=bend.y;
    }
    *V(P(ribbon,0x44),segmentIndex*12)=*V(ribbon,0xC);
    drawStateInitDefault(drawState);
    if(UW(ribbon,0x20)&0x20000000) { W(drawState,0x1C)=8; W(drawState,0x20)=10; }
    if(!drawStatePush(drawState)) return;
    memset(draw,0,sizeof(draw));
    H(draw,0x34)=H(ribbon,0x18); B(draw,0)=2; W(draw,0x38)=0;
    F(draw,0x28)=F(ribbon,0x38); F(draw,0x2C)=F(ribbon,0x3C); P(draw,0x4C)=P(ribbon,0x1C);
    for(cornerIndex=0;cornerIndex<4;cornerIndex++) { B(draw,0x3C+cornerIndex*4)=B(ribbon,0x40); B(draw,0x3D+cornerIndex*4)=255; B(draw,0x3E + cornerIndex*4)=255; B(draw,0x3F+cornerIndex*4)=255; }
    for(segmentIndex=0;segmentIndex<H(ribbon,0x28)-1;segmentIndex++) {
        njSin((s32)(182.04445f*(f32)(H(ribbon,0x42)*7+segmentIndex*27)));
        if(UW(ribbon,0x30)&0x20000000) {
            u8 alphaStep=B(ribbon,0x40)/H(ribbon,0x28);
            for(cornerIndex=0;cornerIndex<4;cornerIndex++) {
                switch(cornerIndex) {
                case 0: case 1: B(draw,0x3C+cornerIndex*4)=B(draw,0x44); break;
                case 2: if(B(draw,0x3C+cornerIndex*4)>=alphaStep) B(draw,0x3C+cornerIndex*4)-=alphaStep; break;
                case 3: B(draw,0x3C+cornerIndex*4)=B(draw,0x44); break;
                }
            }
        }
        *V(draw,4)=*V(P(ribbon,0x44),segmentIndex*12);
        if(segmentIndex) F(draw,8)=F(ribbon,0x2C)*njSin((s32)(182.04445f*(f32)(H(ribbon,0x42)+segmentIndex*UH(ribbon,0x2A))))+F(draw,8);
        *V(draw,0x10)=*V(P(ribbon,0x44),(segmentIndex+1)*12);
        if(segmentIndex<H(ribbon,0x28)-2) F(draw,0x14)=F(ribbon,0x2C)*njSin((s32)(182.04445f*(f32)(H(ribbon,0x42)+(segmentIndex+1)*UH(ribbon,0x2A))))+F(draw,0x14);
        spriteDrawSegmentQuads(draw);
    }
    bActorPopRenderParameters();
}

/* NON_MATCHING: drawPolygonsWithAlpha - Temporary vertex formats and signed-byte color loop still allocate different registers after pointer-loop probes. */
void drawPolygonsWithAlpha(bEffectPolygonSet *polygons, f32 alpha)
{
    bEffectPolygon *poly;
    void *vertices;
    u32 polygonIndex,vertexIndex;
    s8 colorIndex;
    f32 vertexAlpha=255.0f*(1.0f+alpha);
    if(!polygons->polygons) return;
    for(polygonIndex=0,poly=polygons->polygons;polygonIndex<polygons->count;polygonIndex++,poly++) {
        if(!poly->vertexCount) continue;
        for(colorIndex=0;(u32)colorIndex<poly->vertexCount;colorIndex++) B(poly->colors,colorIndex*4)=(s32)vertexAlpha;
        njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
        njTranslate(0,poly->position.x,poly->position.y,poly->position.z);
        njRotateXYZ(0,(s32)poly->rotation.x,(s32)poly->rotation.y,(s32)poly->rotation.z);
        if(poly->uv) {
            vertices=fn_801E1C7C(poly->vertexCount*24);
            for(vertexIndex=0;vertexIndex<poly->vertexCount;vertexIndex++) {
                *V(vertices,vertexIndex*24)=poly->vertices[vertexIndex];
                F(vertices,vertexIndex*24+12)=0.003921569f*(f32)poly->uv[vertexIndex][0];
                F(vertices,vertexIndex*24+16)=0.003921569f*(f32)poly->uv[vertexIndex][1];
                UW(vertices,vertexIndex*24+20)=poly->colors[vertexIndex];
            }
            drawSubmitTextureStrip3D(0,poly->textureIndex,vertices,poly->vertexCount,1,0); memFree(vertices);
        } else {
            vertices=fn_801E1C7C(poly->vertexCount*16);
            for(vertexIndex=0;vertexIndex<poly->vertexCount;vertexIndex++) { *V(vertices,vertexIndex*16)=poly->vertices[vertexIndex]; UW(vertices,vertexIndex*16+12)=poly->colors[vertexIndex]; }
            drawSubmitColorStrip3D(vertices,poly->vertexCount,1,0); memFree(vertices);
        }
        njPopMatrixEx();
    }
}

/* [V] 10.0f, placed here before the following function's 2.0f literal.
 * The word view avoids a second compiler-generated copy of this scalar. */
const u32 bEffectShatterSpinScale=0x41200000;
#pragma dont_inline on
/* NON_MATCHING: bEffectScatterPolygonVelocities - Reverse axis loops and random velocity scaling still have different register lifetimes after loop probes. */
void bEffectScatterPolygonVelocities(bEffectPolygonSet *polygons, const bEffectVector3 *origin, const void *scale, void *matrix)
{
    bEffectVector3 localOrigin,worldOrigin,scatterOrigin;
    bEffectPolygon *poly;
    u32 polygonIndex;
    s32 axis;
    f32 speedFactor;
    if(matrix) { localOrigin=*origin; njCalcPoint(matrix,&localOrigin,&worldOrigin); scatterOrigin=worldOrigin; }
    else vecCopy(origin,&scatterOrigin);
    for(polygonIndex=0,poly=polygons->polygons;polygonIndex<polygons->count;polygonIndex++,poly++) {
        for(axis=2;axis>=0;axis--) {
            if(F(scale,0)<0.0f || F(scale,4)<0.0f || F(scale,8)<0.0f)
                F(&poly->velocity,axis*4)=F(&scatterOrigin,axis*4)-F(&poly->position,axis*4);
            else F(&poly->velocity,axis*4)=F(&poly->position,axis*4)-F(&scatterOrigin,axis*4);
        }
        vecNormalizeInPlace(&poly->velocity);
        speedFactor=2.0f*(0.000030517578f*(f32)rand());
        for(axis=2;axis>=0;axis--) {
            F(&poly->velocity,axis*4)*=speedFactor;
            if(F(scale,axis*4)<0.0f) F(&poly->velocity,axis*4)*=-F(scale,axis*4);
            else F(&poly->velocity,axis*4)*=F(scale,axis*4);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void polygonsFree(bEffectPolygonSet *polygons)
{
    bEffectPolygon *poly;
    u32 polygonIndex;
    if(polygons && polygons->polygons) {
        for(polygonIndex=0,poly=polygons->polygons;polygonIndex<polygons->count;poly++,polygonIndex++) {
            if(poly->vertices) memFree(poly->vertices);
            if(poly->colors) memFree(poly->colors);
            if(poly->uv) memFree(poly->uv);
            memset(poly,0,0x3C);
        }
        memFree(polygons->polygons); memset(polygons,0,8);
    }
}
#pragma dont_inline reset

s32 bCountModelTextureChunks(void *model)
{
    void *next,*current;
    s32 count=0;
    if(modelFindChunk(8,model,&current,&next,1,0,0)) {
        count=1; current=next;
        while(modelFindChunk(8,model,&current,&next,0,0,0)) { count++; current=next; }
    }
    return count;
}

#pragma dont_inline on
/* NON_MATCHING: bCollectModelNodePolygons - Category-search registers, initialization order and masked texture temporary still schedule differently after timed permutation and declaration-order probes. */
s16 bCollectModelNodePolygons(bEffectPolygonSet *polygons, void *model, u32 *polygonCount)
{
    void *stripNext,*stripChunk,*textureChunk,*textureNext,*textureData;
    s16 textureChunkCount=0,textureChunkIndex;
    u16 type;
    u8 stripType=0x40;
    s16 textureIndex;
    bEffectPolygon *poly;
    if(modelFindChunk(8,model,&textureChunk,&textureNext,1,0,0)) {
        textureChunkCount=1; textureChunk=textureNext;
        while(modelFindChunk(8,model,&textureChunk,&textureNext,0,0,0)) { textureChunkCount++; textureChunk=textureNext; }
    }
    if(textureChunkCount==0) return 0;
    for(type=0x40;type<255;type++) if(modelFindChunk((u8)type,model,&stripChunk,&stripNext,1,0,0)) { stripType=type; break; }
    for(textureChunkIndex=0;textureChunkIndex<textureChunkCount;textureChunkIndex++) {
        textureData=0; modelFindNthChunkByType(8,model,&textureData,(u16)(textureChunkIndex+1));
        if(!textureData) textureIndex=0; else { textureData=AT(textureData,2); textureIndex=H(textureData,0)&0x1FFF; }
        poly=polygons->polygons+*polygonCount;
        if(modelFindChunk(stripType,model,&stripChunk,&stripNext,0,0,0)) {
            bGetModelPolygonData(stripChunk,poly,polygonCount,textureIndex,model); stripChunk=stripNext;
        }
    }
    return textureChunkCount;
}
#pragma dont_inline reset

#pragma dont_inline on
void bCollectModelTreePolygons(bEffectPolygonSet *polygons, void *model, u32 *polygonCount)
{
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
    njTranslate(0,F(model,8),F(model,12),F(model,16));
    njRotateXYZ(0,W(model,20),W(model,24),W(model,28));
    njScale(0,F(model,32),F(model,36),F(model,40));
    if(P(model,4)) bCollectModelNodePolygons(polygons,model,polygonCount);
    if(P(model,0x2C)) bCollectModelTreePolygons(polygons,P(model,0x2C),polygonCount);
    if(P(model,0x30)) {
        njPopMatrixEx(); bCollectModelTreePolygons(polygons,P(model,0x30),polygonCount);
        njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
    }
    njPopMatrixEx();
}
#pragma dont_inline reset

#pragma dont_inline on
s32 polygonsBuildFromModel(bEffectPolygonSet *polygons, void *model, const void *position, const void *rotation, const void *scale, void *matrix)
{
    u32 polygonCount;
    polygons->count=0; modelCountTriangles(model,&polygons->count); polygons->polygons=0;
    if((polygons->polygons=fn_801E1A74(polygons->count,0x3C))==0) for(;;) {}
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); njUnitMatrix(0);
    if(matrix) njMultiMatrix(0,matrix);
    njTranslate(0,F(position,0),F(position,4),F(position,8));
    njRotateXYZ(0,W(rotation,0),W(rotation,4),W(rotation,8));
    njScale(0,F(scale,0),F(scale,4),F(scale,8));
    polygonCount=0; bCollectModelTreePolygons(polygons,model,&polygonCount);
    if(polygonCount!=polygons->count) for(;;) {}
    njPopMatrixEx(); return 1;
}
#pragma dont_inline reset

#pragma dont_inline on
/* NON_MATCHING: modelCountTriangles - Inlined chunk-count loop and recursive traversal have different register allocation after source-shape probes. */
void modelCountTriangles(void *model, u32 *count)
{
    void *textureChunk,*textureNext,*stripChunk,*stripNext;
    s16 textureChunkCount=0,textureChunkIndex;
    u16 type;
    u8 stripType=0x40;
    if(P(model,4)) {
        if(modelFindChunk(8,model,&textureChunk,&textureNext,1,0,0)) {
            textureChunkCount=1; textureChunk=textureNext;
            while(modelFindChunk(8,model,&textureChunk,&textureNext,0,0,0)) { textureChunkCount++; textureChunk=textureNext; }
        }
        if(textureChunkCount) for(type=0x40;type<255;type++) if(modelFindChunk((u8)type,model,&stripChunk,&stripNext,1,0,0)) { stripType=type; break; }
        for(textureChunkIndex=0;textureChunkIndex<textureChunkCount;textureChunkIndex++) if(modelFindChunk(stripType,model,&stripChunk,&stripNext,0,0,0)) {
            *count+=cnkStripChunkCountTriangles(stripChunk); stripChunk=stripNext;
        }
    }
    if(P(model,0x2C)) modelCountTriangles(P(model,0x2C),count);
    if(P(model,0x30)) modelCountTriangles(P(model,0x30),count);
}
#pragma dont_inline reset

#pragma dont_inline on
/* NON_MATCHING: cnkStripChunkCountTriangles - Signed strip loop and negation retain different register allocation after switch and expression probes. */
s32 cnkStripChunkCountTriangles(const void *stripChunk)
{
    s16 stripCount=H(stripChunk,4)&0x3FFF;
    s32 chunkType=H(stripChunk,0)&255, userBytes=(u8)(H(stripChunk,4)>>14)*2;
    const u8 *cursor=AT(stripChunk,6);
    s32 triangleCount=0;
    s16 stripLength,vertexIndex;
    while(stripCount) {
        stripLength=H(cursor,0); cursor+=2;
        if(stripLength<0) stripLength=-stripLength;
        triangleCount+=stripLength-2;
        for(vertexIndex=0;vertexIndex<stripLength;vertexIndex++) {
            cursor+=2;
            switch(chunkType) { case 0x41: case 0x42: case 0x44: case 0x45: case 0x47: case 0x48: cursor+=4; break; }
            switch(chunkType) { case 0x43: case 0x44: case 0x45: cursor+=6; break; case 0x46: case 0x47: case 0x48: cursor+=4; break; }
            if(vertexIndex>=2) cursor+=userBytes;
        }
        stripCount--;
    }
    return triangleCount;
}
#pragma dont_inline reset

/* NON_MATCHING: bGetModelPolygonData - Strip decoding, centroid arithmetic and allocation-error paths use structured loops rather than the original unrolled stores. */
void bGetModelPolygonData(const void *stripChunk, bEffectPolygon *polygon, u32 *polygonCount, s16 textureIndex, void *model)
{
    s16 stripCount=H(stripChunk,4)&0x3FFF, stripLength,triangleIndex,vertexIndex;
    s32 chunkType=H(stripChunk,0)&255, userBytes=(u8)(H(stripChunk,4)>>14)*2, hasUv=0;
    const u8 *cursor=AT(stripChunk,6);
    s16 *indices;
    s16 (*uv)[2];
    bEffectVector3 point;
    while(stripCount) {
        stripLength=H(cursor,0); cursor+=2; if(stripLength<0) stripLength=-stripLength;
        memAllocFilled(&indices,stripLength*2,0); memAllocFilled(&uv,stripLength*4,0);
        for(triangleIndex=0;triangleIndex<stripLength;triangleIndex++) {
            indices[triangleIndex]=H(cursor,0); cursor+=2;
            switch(chunkType) {
            case 0x41: case 0x42: case 0x44: case 0x45: case 0x47: case 0x48:
                uv[triangleIndex][0]=H(cursor,0); uv[triangleIndex][1]=H(cursor,2); cursor+=4; hasUv=1; break;
            default: hasUv=0; break;
            }
            switch(chunkType) {
            case 0x43: case 0x44: case 0x45: cursor+=6; break;
            case 0x46: case 0x47: case 0x48: cursor+=4; break;
            }
            if(triangleIndex>=2) cursor+=userBytes;
        }
        for(triangleIndex=0;triangleIndex<stripLength-2;triangleIndex++,polygon++) {
            polygon->textureIndex=textureIndex; polygon->vertexCount=3; polygon->vertices=fn_801E1C7C(0x24);
            if(!polygon->vertices) debugPrintf(bModelPolygonAllocationError);
            for(vertexIndex=triangleIndex;vertexIndex<triangleIndex+3;vertexIndex++) { modelGetVertexPosition(model,&point,indices[vertexIndex]); njCalcPoint(0,&point,&polygon->vertices[vertexIndex-triangleIndex]); }
            polygon->position.x=polygon->position.y=polygon->position.z=0.0f;
            for(vertexIndex=0;vertexIndex<3;vertexIndex++) { polygon->position.x+=polygon->vertices[vertexIndex].x; polygon->position.y+=polygon->vertices[vertexIndex].y; polygon->position.z+=polygon->vertices[vertexIndex].z; }
            polygon->position.x/=3.0f; polygon->position.y/=3.0f; polygon->position.z/=3.0f;
            for(vertexIndex=0;vertexIndex<3;vertexIndex++) { polygon->vertices[vertexIndex].x-=polygon->position.x; polygon->vertices[vertexIndex].y-=polygon->position.y; polygon->vertices[vertexIndex].z-=polygon->position.z; }
            polygon->colors=fn_801E1C7C(12); if(!polygon->colors) debugPrintf(bModelPolygonAllocationError);
            polygon->colors[0]=polygon->colors[1]=polygon->colors[2]=0xFFFFFFFF;
            if(!hasUv) polygon->uv=0;
            else {
                polygon->uv=fn_801E1C7C(12); if(!polygon->uv) debugPrintf(bModelPolygonAllocationError);
                for(vertexIndex=triangleIndex;vertexIndex<triangleIndex+3;vertexIndex++) { polygon->uv[vertexIndex-triangleIndex][0]=uv[vertexIndex][0]; polygon->uv[vertexIndex-triangleIndex][1]=uv[vertexIndex][1]; }
            }
            (*polygonCount)++;
        }
        memFree(indices); memFree(uv); stripCount--;
    }
}

/* NON_MATCHING: modelGetVertexPosition - Eight-byte vertex header and stride traversal are preserved; cursor temporaries still schedule differently after pointer probes. */
s32 modelGetVertexPosition(void *model, bEffectVector3 *position, s16 vertexIndex)
{
    u16 chunkType,currentIndex;
    u8 *vertexData,*cursor;
    s16 vertexCount;
    u8 strideWords;
    if(!P(model,4)) return 0;
    for(chunkType=0x20;chunkType<0x38;chunkType++) if(nodeFindModelChunk((u8)chunkType,model,&vertexData)) chunkType=0x39;
    if(chunkType==0x38) return 0;
    vertexData+=2; chunkType=H(vertexData,0)&255; vertexData+=2; vertexCount=H(vertexData,0); vertexData+=2; cursor=vertexData+2;
    for(currentIndex=0;currentIndex<vertexCount;currentIndex++) {
        strideWords=bModelVertexStrideWords[chunkType-0x20];
        position->x=F(cursor,0); position->y=F(cursor,4); position->z=F(cursor,8); cursor+=12;
        if(currentIndex==vertexIndex) return 1;
        cursor+=(strideWords-3)*4;
    }
    return 0;
}

/* NON_MATCHING: bEffectCreateModelShatter - Factory copies and optional matrix construction have different register allocation after copy-loop probes. */
void bEffectCreateModelShatter(void *source, void *matrix, s16 arg, const void *velocityScale, s16 fadeFrames, s16 fadeStartFrame, s32 spinEnabled, const void *request, f32 gravity, f32 alphaOffset)
{
    UnkTask *task=bEffectCreateCountedTask(bEffectModelShatterTask);
    void *base,*work;
    bEffectVector3 position;
    memAllocFilled(&task->unk24,0x58,0); base=task->unk24; *(bEffectModelBase *)base=*(const bEffectModelBase *)source;
    memAllocFilled(AT(base,0x4C),0x44,0); work=P(base,0x4C);
    H(work,2)=arg; vecCopy(velocityScale,AT(work,4)); F(work,0x10)=gravity; H(work,0x14)=fadeFrames; F(work,0x18)=alphaOffset; H(work,0x16)=fadeStartFrame;
    W(work,0x2C)=W(request,8); *(bEffectRequestHeader *)AT(work,0x34)=*(const bEffectRequestHeader *)request;
    if(matrix) { P(work,0x28)=fn_801E1C7C(0x40); memcpy(P(work,0x28),matrix,0x40); }
    else {
        P(work,0x28)=fn_801E1C7C(0x40);
        position=*V(source,0x1C); njUnitMatrix(P(work,0x28)); njTranslateV(P(work,0x28),&position); njRotateY(P(work,0x28),W(source,0x2C));
        F(base,0x1C)=F(base,0x20)=F(base,0x24)=0.0f; W(base,0x28)=W(base,0x2C)=W(base,0x30)=0;
    }
    W(work,0x30)=spinEnabled;
}

void matrixBuildTranslateRotY(void *matrix, const bEffectVector3 *position, const void *rotation)
{
    /* [V] Preserve the reference's three interleaved float loads/stores. */
    volatile f32 positionCopy[3];
    const volatile f32 *components=(const volatile f32 *)position;
    positionCopy[0]=components[0]; positionCopy[1]=components[1]; positionCopy[2]=components[2];
    njUnitMatrix(matrix); njTranslateV(matrix,(const void *)positionCopy); njRotateY(matrix,W(rotation,4));
}

/* [V] The repeated child factories copy exactly 0x4C base bytes and 0x30
 * parameter bytes. The allocation helper clears the new work before use. */
#define CHILD_SETUP(t, src, rec, owner, matrix, lifetime, id) do { \
    void *childBase, *childWork; \
    s16 childLifetime=(lifetime); \
    void *childMatrix=(matrix), *childOwner=(owner); \
    (t)=bEffectCreateCountedTask(bEffectFadingVisualCopyTask); \
    memAllocFilled(&(t)->unk24,0x58,0); childBase=(t)->unk24; \
    *(bEffectModelBase *)childBase=*(const bEffectModelBase *)(src); memAllocFilled(AT(childBase,0x4C),0x48,0); \
    childWork=P(childBase,0x4C); *(bEffectVisualCopyParameters *)AT(childWork,0x18)=*(const bEffectVisualCopyParameters *)(rec); \
    P(childWork,0xC)=childOwner; \
    if(childMatrix) { P(childWork,0x10)=fn_801E1C7C(0x40); memcpy(P(childWork,0x10),childMatrix,0x40); } \
    H(childWork,2)=0; H(childWork,4)=childLifetime; \
    bParseResourceFileName(AT(P(childBase,0x10),0xC),&(id)); W(childWork,0x14)=(id); \
} while(0)

/* NON_MATCHING: bEffectSpawnAttachedModelCopy - Child factory branches retain different register allocation and stack placement. */
void bEffectSpawnAttachedModelCopy(UnkTask *task)
{
    void *work,*matrix;
    bEffectVisualCopyParameters record; s32 fileId,alternateFileId; UnkTask *child;
    memset(&record,0,sizeof(record)); work=P(task->unk24,0x4C);
    record.header=*(bEffectVisualCopyHeader *)AT(work,0x1C);
    vecCopy(AT(work,0x3C),&record.offset); record.alphaOffset=F(work,0x10);
    matrix=P(work,0xC);
    if(matrix) {
        record.offset.x=0.0f; record.offset.y=0.0f; record.offset.z=0.0f;
        CHILD_SETUP(child,task->unk24,&record,P(work,4),matrix,H(work,0xAA),fileId);
    } else {
        CHILD_SETUP(child,task->unk24,&record,P(work,4),P(work,8),H(work,0xAA),alternateFileId);
    }
}

/* NON_MATCHING: bEffectSpawnMovingObjectCopy - Child factory retains different register allocation after restoring aggregate copies. */
void bEffectSpawnMovingObjectCopy(UnkTask *task)
{
    void *base=task->unk24,*work=P(base,0x4C),*parameters;
    bEffectVisualCopyParameters record; s32 fileId; UnkTask *child;
    memset(&record,0,sizeof(record)); vecCopy(AT(base,0x1C),&record.offset);
    parameters=P(work,0x1C); record.header.request=*(bEffectRequestHeader *)parameters;
    CHILD_SETUP(child,task->unk24,&record,P(work,4),P(work,8),H(parameters,0x56),fileId);
}

/* NON_MATCHING: bEffectSpawnAnimatedModelCopy - Child factory retains different register allocation after restoring aggregate copies. */
void bEffectSpawnAnimatedModelCopy(UnkTask *task)
{
    void *base=task->unk24,*work=P(base,0x4C);
    bEffectVisualCopyParameters record; s32 fileId; UnkTask *child;
    record.header=*(bEffectVisualCopyHeader *)AT(work,0x1C); vecCopy(AT(work,0x40),&record.offset);
    record.alphaOffset=F(work,0xC); record.textureFrame=H(work,0x10); record.motionFrame=F(work,0x14); record.drawParameter=H(work,0x19C);
    CHILD_SETUP(child,task->unk24,&record,P(work,4),P(work,8),H(work,0x1BA),fileId);
}

extern void bEffectCreatePlacementMatrix(u32, void *, s16, void *);
extern void bEffectFreePlacementMatrix(u32, void *, s16, void *);
extern void taskLocalToWorldPoint(const void *, void *, void *);
extern void bActorCalcSceneLineNodeOffsetPosition(const void *, void *, void *);
extern void transformPointByMatrix(const void *, void *, void *);
extern void sndPlaySequence(s32, s32, s32);
extern s32 bEffectStepFadeOut(f32 *, s16);
extern void bStageStartModelFadeOut(u16);
extern void bStageStartCameraModelFadeOut(u16);
extern void bStageSetCameraFadeDisabled(s32);
extern void bStageStartModelFadeIn(u16);
extern void bStageStartCameraModelFadeIn(u16);
extern void bStageSetFogFadeEnabled(s32);
extern u16 bTextureFindTkTxIndex(void *);
extern void texCopyEntryChecked(void *, u16, void *, u16);
extern void mldGetRecordMotion(void *, void *, s32, s16);
extern void nodeFindLastModelNode(void *, void *);
extern void modelSetTextureWrapFlags(void *, s32);
extern void modelScrollStripUv(void *, void *, s32);
extern void bActorGetTargetWorldPosition(void *, void *);
extern void calcEllipsePointBetweenPoints(void *, const void *, const void *, f32, f32, f32);
extern u32 bEffectGetSpriteDepthLayer(u32);
extern void spriteDrawObjectQuad(s32, void *, s16, void *, s16, u32, f32);
extern void bEffectApplyDrawState(void *, u32, u8 *, f32);
extern void drawTransformedObjectMotionShape(void *, s16, void *, void *, void *, f32);
extern void drawTransformedObjectMotion(void *, s16, void *, void *, f32);
extern s32 bActorFindCompanionTask(void *);
extern s32 bActorGetItemModelTask(s32, void *, s16);
extern void bToggleGetMotMatCapture(void *);

/* NON_MATCHING: bEffectWavyRibbonTask - Fade, moving endpoints and ribbon packet construction retain different branch/register scheduling after loop probes. */
void bEffectWavyRibbonTask(UnkTask *task)
{
    void *base=task->unk24,*work=P(base,0x4C),*parameters;
    u8 draw[0x48];
    switch(STATE(task)) {
    case 0:
        bRetainMldFileId(W(P(work,0x3C),8)); STATE(task)=1;
        W(task->unk24,0x50)=W(P(work,0x3C),8); W(task->unk24,0x54)=-1;
    case 1:
        parameters=P(work,0x3C); if(H(work,0)<H(parameters,0x14)) break;
        bEffectCreatePlacementMatrix(UW(parameters,0x10),P(work,4),H(parameters,0x122),AT(work,8));
        parameters=P(work,0x3C); FADE_START(work,0xC,parameters,H(work,0));
        parameters=P(work,0x3C); if(H(parameters,0x16C)>=H(parameters,0x16E)) H(parameters,0x16E)=H(parameters,0x16);
        STATE(task)=3; vecCopy(AT(parameters,0x134),AT(work,0x28));
        P(work,0x38)=fn_801E1C7C(H(P(work,0x3C),0x146)*12);
        if(!P(work,0x38)) STATE(task)=250;
        break;
    case 3:
        parameters=P(work,0x3C); FADE_STEP(task,work,0xC,parameters,H(work,0));
        parameters=P(work,0x3C);
        if(!P(work,8)) taskLocalToWorldPoint(AT(parameters,0x128),AT(work,0x10),P(work,4));
        else transformPointByMatrix(AT(parameters,0x128),AT(work,0x10),P(work,8));
        taskLocalToWorldPoint(AT(work,0x28),AT(work,0x1C),P(work,4));
        parameters=P(work,0x3C);
        if(H(work,0)>=H(parameters,0x16C) && H(work,0)<H(parameters,0x16E)) {
            F(work,0x28)+=F(parameters,0x160); F(work,0x2C)+=F(P(work,0x3C),0x164); F(work,0x30)+=F(P(work,0x3C),0x168);
        }
        parameters=P(work,0x3C); H(work,0x34)=animLookupFrameIndex(H(work,2),AT(parameters,0x1E),H(parameters,0x11E),H(parameters,0x120));
        vecCopy(AT(work,0x10),draw); vecCopy(AT(work,0x1C),AT(draw,0xC));
        H(draw,0x18)=H(work,0x34); P(draw,0x1C)=P(base,8);
        parameters=P(work,0x3C); F(draw,0x24)=F(parameters,0x140); H(draw,0x28)=H(parameters,0x146); UH(draw,0x2A)=UH(parameters,0x148);
        F(draw,0x2C)=F(parameters,0x14C); W(draw,0x30)=W(parameters,0x150); W(draw,0x34)=W(parameters,0x154);
        F(draw,0x38)=F(parameters,0x158); F(draw,0x3C)=F(parameters,0x15C); W(draw,0x20)=W(parameters,0x10);
        B(draw,0x40)=(s32)(255.0f*(1.0f+F(work,0xC))); P(draw,0x44)=P(work,0x38); H(draw,0x42)=H(work,2)*H(parameters,0x170);
        bEffectDrawWavyRibbon(draw); H(work,2)++; break;
    case 249: case 250:
        bFreeMldFileId(W(P(work,0x3C),8)); if(P(work,0x38)) memFree(P(work,0x38));
        parameters=P(work,0x3C); bEffectFreePlacementMatrix(UW(parameters,0x10),P(work,4),H(parameters,0x122),AT(work,8)); memFree(work); FINISH(task); return;
    }
    H(work,0)++; bEffectCheckRestoreAbort(P(work,0x3C),task->unk19);
}

/* NON_MATCHING: bEffectScreenOverlayTask - Mutable parameter clone and gated fade/draw paths have different stack and register layout after branch-shape probes. */
void bEffectScreenOverlayTask(UnkTask *task)
{
    void *base=task->unk24,*work=P(base,0x4C),*clone=P(work,0x18),*parameters=clone?clone:P(work,0x14);
    u8 drawState[0x28],draw[0x34]; s32 i,savedPrimitiveFlags;
    switch(STATE(task)) {
    case 0:
        bRetainMldFileId(W(P(work,0x14),8)); W(task->unk24,0x50)=W(P(work,0x14),8); W(task->unk24,0x54)=-1;
        if(UW(P(work,0x14),0x10)&0x8000) { memAllocFilled(AT(work,0x18),0x128,0); memcpy(P(work,0x18),P(work,0x14),0x128); }
        STATE(task)=1;
    case 1:
        if(H(work,0)<H(parameters,0x14)) break;
        FADE_START(work,8,parameters,H(work,0)); STATE(task)=2;
        if((UW(parameters,0x10)&0x8000) && !(UW(parameters,0x10)&0x80000)) sndPlaySequence(4,1,30);
    case 2:
        if(H(work,0)>=H(parameters,0x18) && F(work,8)<0.0f && H(work,0)<H(parameters,0x16)) {
            F(work,8)+=1.0f/(f32)H(parameters,0x1A); if(F(work,8)>0.0f) F(work,8)=0.0f;
        }
        if(UW(parameters,0x10)&0x8000) { if(W(work,0x10)==0 && (UW(lbl_8030A10C,0x6C)&0x1000000)) W(work,0x10)=1; }
        else W(work,0x10)=1;
        if(W(work,0x10) && H(work,0)>=H(parameters,0x16) && H(parameters,0x14)<H(parameters,0x16)) {
            if(H(parameters,0x1C)) { F(work,8)-=1.0f/(f32)H(parameters,0x1C); if(F(work,8)<=-1.0f) { F(work,8)=-1.0f; STATE(task)=250; } }
            else STATE(task)=250;
        }
        H(work,0xC)=animLookupFrameIndex(H(work,2),AT(parameters,0x1E),H(parameters,0x11E),H(parameters,0x120));
        drawStateInitDefault(drawState); if(UW(parameters,0x10)&0x20000000) { W(drawState,0x1C)=8; W(drawState,0x20)=10; }
        if(drawStatePush(drawState)) {
            H(draw,0)=H(draw,2)=0; H(draw,4)=640; H(draw,6)=480;
            if(UW(parameters,0x10)&0x200000) { P(draw,0x30)=0; H(work,0xC)=0; }
            else { P(draw,0x30)=P(base,8); if(H(work,0xC)<0) H(work,0xC)=0; }
            H(draw,8)=H(work,0xC);
            for(i=0;i<4;i++) { B(draw,0x10+i*4)=(s32)(255.0f*F(work,8))+255; B(draw,0x11+i*4)=B(parameters,0x124); B(draw,0x12+i*4)=B(parameters,0x123); B(draw,0x13+i*4)=B(parameters,0x122); }
            H(draw,0x20)=0; H(draw,0x22)=0; H(draw,0x24)=255; H(draw,0x26)=0;
            H(draw,0x28)=255; H(draw,0x2A)=255; H(draw,0x2C)=0; H(draw,0x2E)=255;
            savedPrimitiveFlags=drawGetPrimitiveFlags(); drawSetPrimitiveFlags(0x5000); drawScreenRectPacket(draw); drawSetPrimitiveFlags(savedPrimitiveFlags); drawStatePop(0);
        }
        H(work,2)++; break;
    case 249: case 250:
        if(clone) memFree(clone); bFreeMldFileId(W(parameters,8)); memFree(work); FINISH(task); return;
    }
    H(work,0)++; bEffectCheckRestoreAbort(parameters,task->unk19);
}

/* NON_MATCHING: bEffectActorModelCopyTask - Delayed fade and alternate texture paths still schedule differently after switch and fallthrough probes. */
void bEffectActorModelCopyTask(UnkTask *task)
{
    void *work=task->unk24,*parent=P(work,4),*parentBase=P(parent,0x24),*owner=P(parentBase,0x4C),*parameters;
    s16 fadeStartFrame;
    void *textures; s32 applySpecialColor=0;
    switch(STATE(task)) {
    case 0:
        if(H(work,0)<H(work,0x10)) break;
        parameters=P(work,0x60); F(work,8)=-1.0f+(f32)B(parameters,0x1C)/255.0f;
        STATE(task)=((UW(parameters,0x10)&0x10000000) && H(parameters,0x54))?1:2;
        if(UW(parameters,0x10)&0x80000000) F(work,0xC)=F(owner,0x68);
        nodeCopyFlagsByMask(P(P(parentBase,0x10),0x2C),P(owner,0x158),H(parentBase,0x14),AT(parameters,0x2C),256);
    case 1:
        if(H(work,0)<H(work,0x10)+H(P(work,0x60),0x54)) break;
        STATE(task)=2;
    case 2:
        parameters=P(work,0x60); fadeStartFrame=H(work,0x12); if(UW(parameters,0x10)&0x10000000) fadeStartFrame+=H(parameters,0x54);
        if(H(work,0)>fadeStartFrame+H(parameters,0x18)) STATE(task)=250;
        if(H(work,0)>=fadeStartFrame && !bEffectStepFadeOut((f32 *)AT(work,8),H(parameters,0x18))) STATE(task)=250;
        parameters=P(work,0x60); if(!(UW(parameters,0x10)&0x80000000)) F(work,0xC)=F(owner,0x68);
        textures=P(owner,0x1F4); if(!textures || !(UW(parameters,0x10)&0x40000000)) textures=P(parentBase,8);
        if(UW(parameters,0x10)&0x20000000) applySpecialColor=1;
        taskDrawModelAtPosition(parent,textures,0,AT(parameters,0x20),AT(parameters,0x1C),AT(parentBase,0x1C),applySpecialColor,F(work,0xC),F(work,8),F(parameters,0x50));
        break;
    case 249: case 250: FINISH(task); return;
    }
    H(work,0)++; bEffectCheckRestoreAbort(P(work,0x60),task->unk19);
}

void bEffectSceneFadeSequenceTask(UnkTask *task)
{
    void *work=task->unk24; u32 flags; s8 suppress=0;
    if(UH(work,0x24)&0x8000) {
        flags=UW(lbl_8030A10C,0x6C);
        if((flags&0x8000000) && UH(work,0)>UH(work,0x14) && UH(work,0)>UH(work,0x18)) { task->unk18|=0x40; return; }
        if(flags&0x4000000) { task->unk18|=0x40; return; }
        if(flags&0x2000000) suppress=1;
    }
    switch(STATE(task)) {
    case 0:
        if(!suppress) {
            if(UH(work,0x14)==UH(work,0) && UH(work,0x16)) bStageStartModelFadeOut(UH(work,0x16));
            work=task->unk24;
            if(UH(work,0x18)==UH(work,0) && UH(work,0x1A)) { bStageStartCameraModelFadeOut(UH(work,0x1A)); bStageSetCameraFadeDisabled(1); }
        }
        work=task->unk24; if(UH(work,0x1C)==UH(work,0) && UH(work,0x1E)) bStageStartModelFadeIn(UH(work,0x1E));
        work=task->unk24; if(UH(work,0x20)==UH(work,0) && UH(work,0x22)) { bStageStartCameraModelFadeIn(UH(work,0x22)); bStageSetCameraFadeDisabled(0); }
        if(UH(task->unk24,0x24)&0x4000) bStageSetFogFadeEnabled(1);
        if(UH(task->unk24,0)>UH(task->unk24,0x14) && UH(task->unk24,0)>UH(task->unk24,0x18) && UH(task->unk24,0)>UH(task->unk24,0x1C)+UH(task->unk24,0x1E) && UH(task->unk24,0)>UH(task->unk24,0x20)+UH(task->unk24,0x22)) STATE(task)=250;
        break;
    case 249: bEffectResetStageFade();
    case 250:
        if(UH(task->unk24,0x24)&0x4000) bStageSetFogFadeEnabled(0);
        FINISH(task); return;
    }
    work=task->unk24; UH(work,0)++; bEffectCheckRestoreAbort(AT(task->unk24,4),task->unk19);
}

/* NON_MATCHING: texAnimTaskUpdate - Parent-state early returns and palette fallback still schedule differently after switch-shape probes. */
void texAnimTaskUpdate(UnkTask *task)
{
    void *base=task->unk24,*work=P(base,0x4C),*parentBase=P(P(work,4),0x24),*parent=P(parentBase,0x4C),*texture;
    s16 index; u16 id;
    switch(STATE(task)) {
    case 1: UW(parent,0xF0)&=~8; STATE(task)=2; break;
    case 0:
        if(UW(parent,0xF0)&8) { STATE(task)=1; return; }
        STATE(task)=2;
    case 2:
        if(UW(parent,0xF0)&8) { STATE(task)=250; return; }
        index=animLookupFrameIndex((s16)UH(work,0),AT(work,0x20),H(work,0x120),H(work,0x122));
        if(index>=0) {
            parentBase=P(P(work,4),0x24); id=bTextureFindTkTxIndex(P(parentBase,8));
            texture=P(base,8); if(!texture) texture=P(parentBase,0x48);
            if(texture) texCopyEntryChecked(P(parentBase,8),id,texture,(u16)index); else STATE(task)=250;
        }
        if(W(parent,0x70)) STATE(task)=250;
        break;
    case 249: case 250: memFree(work); FINISH(task); return;
    }
    UH(work,0)++; bEffectCheckRestoreAbort(AT(work,8),task->unk19);
}

/* [V] Position selector: mode 2 and unknown modes leave the destination alone. */
#define POSITION_SELECT(w, ptr, flags, src, dst, owner) do { \
    if(ptr) transformPointByMatrix((src),(dst),(ptr)); \
    else switch((flags)&15) { \
    case 0: taskLocalToWorldPoint((src),(dst),(owner)); break; \
    case 1: vecCopy((src),(dst)); break; \
    case 3: bActorCalcSceneLineNodeOffsetPosition((src),(dst),(owner)); break; \
    } \
} while(0)

/* NON_MATCHING: bEffectOrbitingVisualTask - Multi-stage model effect and child factory use structured conditionals and copies; register/stack layout remains different. */
void bEffectOrbitingVisualTask(UnkTask *task)
{
    void *base=task->unk24,*work=P(base,0x4C),*owner=P(P(P(work,8),0x24),0x4C),*motion;
    u8 drawState[0x28],record[0x30],savedDrawFlags;
    bEffectVector3 targetPosition;
    s16 uvStep[2]; s32 i,drawParameter; UnkTask *child;
    switch(STATE(task)) {
    case 0: STATE(task)=1;
    case 1:
        bEffectCreatePlacementMatrix(UW(work,0x3C),P(work,8),H(work,0x4C),AT(work,0xC)); STATE(task)=2; break;
    case 2:
        if(H(work,0)<H(work,0x40)) break;
        STATE(task)=3;
        POSITION_SELECT(work,P(work,0xC),UW(work,0x3C),AT(work,0x50),AT(work,0x1C),P(work,8));
        if(H(work,0)>=H(work,0x46) && H(work,0x48)) F(work,0x10)=-1.0f+1.0f/(f32)H(work,0x48); else F(work,0x10)=-1.0f;
        for(i=0;i<3;i++) W(base,0x28+i*4)=(s32)(182.04445f*F(work,0x5C+i*4));
        vecCopy(AT(work,0x68),AT(base,0x34)); mldGetRecordMotion(P(P(base,0x10),8),AT(base,0xC),0,H(base,0x16));
        if(H(work,0x18C) || H(work,0x18E)) { nodeFindLastModelNode(P(base,0),AT(work,0x28)); modelSetTextureWrapFlags(P(base,0),0); }
    case 3:
        if(H(work,0x19E)==1) UW(owner,0x1EC)|=0x80000000;
        else if(H(work,0x19E)==2) UW(owner,0x1EC)|=0x40000000;
        if(H(work,0)>=H(work,0x46) && F(work,0x10)<0.0f && F(work,4)<(f32)H(work,0x44)) {
            F(work,0x10)+=1.0f/(f32)H(work,0x48); if(F(work,0x10)>0.0f) F(work,0x10)=0.0f;
        }
        if(H(work,2)>=H(work,0x44)) {
            if(H(work,0x4A)) { F(work,0x10)-=1.0f/(f32)H(work,0x4A); if(F(work,0x10)<=-1.0f) { F(work,0x10)=-1.0f; STATE(task)=250; } }
            else STATE(task)=250;
        }
        if(H(work,0x194)==H(work,0x196) || (H(work,0x196)>H(work,0) && H(work,0x194)<=H(work,0)))
            for(i=0;i<3;i++) W(base,0x28+i*4)+=(s32)(182.04445f*F(work,0x17C+i*4));
        H(work,0x14)=animLookupFrameIndex(H(work,2),AT(work,0x74),H(work,0x174),H(work,0x176));
        if(P(base,0xC)) {
            F(work,0x18)+=F(work,0x190);
            if(F(work,0x18)>=(f32)UW(P(base,0xC),4)-1.0f) {
                if(UW(work,0x3C)&0x8000000) F(work,0x18)=(f32)UW(P(base,0xC),4)-1.0f;
                else F(work,0x18)=0.0f;
            }
        }
        if(H(work,0x18C) || H(work,0x18E)) { uvStep[0]=H(work,0x18C); uvStep[1]=H(work,0x18E); modelScrollStripUv(P(work,0x28),uvStep,0); }
        targetPosition=bEffectZeroVector;
        if(F(work,4)>=180.0f || F(work,4)<=-180.0f) { POSITION_SELECT(work,P(work,0xC),UW(work,0x3C),AT(work,0x50),AT(work,0x1C),P(work,8)); }
        bActorGetTargetWorldPosition(P(work,8),&targetPosition); calcEllipsePointBetweenPoints(AT(base,0x1C),AT(work,0x1C),&targetPosition,0.0f,F(work,4),F(work,0x188));
        if(H(work,0)>=H(work,0x42) && H(work,0)<H(work,0x44)+H(work,0x40)) F(work,4)+=F(work,0x178);
        if((UW(work,0x3C)&0x4000000) || !P(base,0)) {
            if(H(work,0x14)<0) H(work,0x14)=0;
            drawParameter=bEffectGetSpriteDepthLayer(UW(work,0x3C));
            spriteDrawObjectQuad((UW(work,0x3C)&0x20000000)?1:0,base,H(work,0x14),0,H(work,0x19C),drawParameter,F(work,0x10));
        } else {
            drawStateInitDefault(drawState); savedDrawFlags=B(base,0x44); bEffectApplyDrawState(drawState,UW(work,0x3C),AT(base,0x44),F(work,0x10));
            if(drawStatePush(drawState)) {
                fn_80299040(P(base,8)); motion=0; mldGetRecordMotion(P(P(base,0x10),8),&motion,1,H(base,0x16));
                if(motion) drawTransformedObjectMotionShape(base,H(work,0x14),0,P(base,0xC),motion,F(work,0x18));
                else drawTransformedObjectMotion(base,H(work,0x14),0,P(base,0xC),F(work,0x18));
                drawStatePop(0);
            }
            B(base,0x44)=savedDrawFlags;
        }
        if(H(work,0x198) && H(work,0)>=H(work,0x42) && H(work,0)<H(work,0x44)+H(work,0x40) && H(work,2)%H(work,0x198)==0) {
            memcpy(record,AT(work,0x2C),0x14); UW(record,0x10)=(UW(record,0x10)&~15)|1;
            vecCopy(AT(work,0x50),AT(record,0x14)); F(record,0x20)=F(work,0x10);
            H(record,0x24)=H(work,0x14); F(record,0x28)=F(work,0x18); H(record,0x2C)=H(work,0x19C);
            CHILD_SETUP(child,base,record,P(work,8),0,H(work,0x19A),drawParameter);
        }
        H(work,2)++; break;
    case 249: case 250:
        UW(owner,0xF0)|=0x200000;
        if(H(work,0x19E)==1) UW(owner,0x1EC)&=~0x80000000;
        else if(H(work,0x19E)==2) UW(owner,0x1EC)&=~0x40000000;
        bEffectFreePlacementMatrix(UW(work,0x3C),P(work,8),H(work,0x4C),AT(work,0xC)); memFree(work); FINISH(task); return;
    }
    H(work,0)++; bEffectCheckRestoreAbort(AT(work,0x2C),task->unk19);
}

/* [V] Shared arithmetic shape in AD38 and AFD8, with distinct float fields. */
#define ALPHA_TIMERS(w, target, field) do { \
    if(UH(w,0)>=H(w,0x34) && H(w,0x36)) { \
        if(UH(w,0)==H(w,0x34) && F(target,field)<0.0f) F(w,0xC)=(F(target,field)/(f32)H(w,0x36))*-1.0f; \
        if(UH(w,0)<H(w,0x34)+H(w,0x36)) { F(target,field)+=F(w,0xC); if(F(target,field)>0.0f) F(target,field)=0.0f; } \
    } \
    if(UH(w,0)>=H(w,0x30) && H(w,0x32)) { \
        if(UH(w,0)==H(w,0x30) && F(target,field)>-1.0f) F(w,0x10)=((1.0f+F(target,field))/(f32)H(w,0x32))*-1.0f; \
        if(UH(w,0)<H(w,0x30)+H(w,0x32)) { F(target,field)+=F(w,0x10); if(F(target,field)<=-1.0f) F(target,field)=-1.0f; } \
    } \
} while(0)

void bEffectActorAlphaTask(UnkTask *task)
{
    void *work=task->unk24;
    long long ownerOffset;
    void *owner;
    switch(STATE(task)) {
    case 0:
        if(bActorFindCompanionTask(AT(work,8))) { STATE(task)=1; ownerOffset=8; UW(P(P(P(work,ownerOffset),0x24),0x4C),0xF0)|=0x80000000; }
        else { STATE(task)=250; break; }
    case 1:
        owner=P(P(P(work,8),0x24),0x4C); UW(owner,0xF0)|=0x80000000;
        ALPHA_TIMERS(work,owner,0x164);
        if(UH(work,0)>=H(work,0x34)+H(work,0x36) && UH(work,0)>=H(work,0x30)+H(work,0x32)) STATE(task)=250;
        break;
    case 249: F(P(P(P(work,8),0x24),0x4C),0x164)=0.0f;
    case 250:
        owner=P(P(P(work,8),0x24),0x4C); UW(owner,0xF0)&=~0x80000000; FINISH(task); return;
    }
    UH(work,0)++; bEffectCheckRestoreAbort(AT(work,0x14),task->unk19);
}

/* NON_MATCHING: bEffectLinkedVisualAlphaAndCopiesTask - Periodic child creation and dual fade timers use different copy and branch schedules after factory-shape probes. */
void bEffectLinkedVisualAlphaAndCopiesTask(UnkTask *task)
{
    void *work=task->unk24,*owner; UnkTask *parent,*child;
    u8 record[0x30]; s32 fileId;
    switch(STATE(task)) {
    case 0:
        if(bActorGetItemModelTask(W(work,4),AT(work,8),H(work,0x38))) { STATE(task)=1; UW(P(P(P(work,8),0x24),0x4C),4)|=0x8000000; }
        else { STATE(task)=250; break; }
    case 1:
        parent=P(work,8); owner=P(parent->unk24,0x4C);
        if(UH(work,0)>=H(work,0x24) && UH(work,0)<H(work,0x26) && H(work,0x24)!=H(work,0x26) && UH(work,0)%H(work,0x28)==0) {
            memcpy(record,AT(owner,0x18),0x14); UW(record,0x10)=(UW(record,0x10)&~15)|2;
            vecCopy(AT(owner,0x30),AT(record,0x14)); F(record,0x20)=F(owner,0x10);
            CHILD_SETUP(child,parent->unk24,record,P(owner,8),P(owner,0xC),H(work,0x2A),fileId);
        }
        ALPHA_TIMERS(work,owner,0x10);
        if((UH(work,0)==H(work,0x2C) || UH(work,0)==H(work,0x2E)) && H(work,0x2C)!=H(work,0x2E)) bToggleGetMotMatCapture(P(owner,0xC));
        if(UH(work,0)>=H(work,0x26) && UH(work,0)>=H(work,0x2E) && UH(work,0)>=H(work,0x34)+H(work,0x36) && UH(work,0)>=H(work,0x30)+H(work,0x32)) STATE(task)=250;
        break;
    case 249: F(P(P(P(work,8),0x24),0x4C),0x10)=0.0f;
    case 250: UW(P(P(P(work,8),0x24),0x4C),4)&=~0x8000000; FINISH(task); return;
    }
    UH(work,0)++; bEffectCheckRestoreAbort(AT(work,0x14),task->unk19);
}

/* NON_MATCHING: bEffectFadingVisualCopyTask - Material and motion fallback paths have different stack allocation after branch and helper-inline probes. */
void bEffectFadingVisualCopyTask(UnkTask *task)
{
    void *base=task->unk24,*work=P(base,0x4C),*motion;
    u8 drawState[0x28],savedDrawFlags;
    s32 drawParameter;
    switch(STATE(task)) {
    case 0:
        bRetainMldFileId(W(work,0x14)); STATE(task)=1; W(task->unk24,0x50)=W(work,0x14); W(task->unk24,0x54)=-1;
    case 1:
        if(H(work,4)) F(work,8)=(1.0f+F(work,0x38))/(f32)H(work,4);
        STATE(task)=2;
    case 2:
        if(H(work,0)>=H(work,2)) {
            if(F(work,8)!=0.0f) {
                F(work,0x38)-=F(work,8);
                if(H(work,0)>H(work,2)+H(work,4) || F(work,0x38)<=-1.0f) { F(work,0x38)=-1.0f; STATE(task)=250; }
            } else STATE(task)=250;
        }
        if(!P(work,0x10)) {
            switch(UW(work,0x28)&15) {
            case 0: taskLocalToWorldPoint(AT(work,0x2C),AT(base,0x1C),P(work,0xC)); break;
            case 3: bActorCalcSceneLineNodeOffsetPosition(AT(work,0x2C),AT(base,0x1C),P(work,0xC)); break;
            }
        } else vecCopy(AT(work,0x2C),AT(base,0x1C));
        if((UW(work,0x28)&0x4000000) || !P(base,0)) {
            if(H(work,0x3C)<0) H(work,0x3C)=0;
            drawParameter=bEffectGetSpriteDepthLayer(UW(work,0x28));
            spriteDrawObjectQuad((UW(work,0x28)&0x20000000)?1:0,base,H(work,0x3C),P(work,0x10),H(work,0x44),drawParameter,F(work,0x38));
        } else {
            drawStateInitDefault(drawState); savedDrawFlags=B(base,0x44); bEffectApplyDrawState(drawState,UW(work,0x28),AT(base,0x44),F(work,0x38));
            if(drawStatePush(drawState)) {
                fn_80299040(P(base,8)); motion=0; mldGetRecordMotion(P(P(base,0x10),8),&motion,1,H(base,0x16));
                if(motion) drawTransformedObjectMotionShape(base,H(work,0x3C),P(work,0x10),P(base,0xC),motion,F(work,0x40));
                else if((UW(work,0x28)&0x8000) && P(work,0x10) && P(base,0xC)) drawTransformedObjectMotion(base,H(work,0x3C),P(work,0x10),0,F(work,0x40));
                else drawTransformedObjectMotion(base,H(work,0x3C),P(work,0x10),P(base,0xC),F(work,0x40));
                drawStatePop(0);
            }
            B(base,0x44)=savedDrawFlags;
        }
        break;
    case 249: case 250:
        bFreeMldFileId(W(work,0x14)); if(P(work,0x10)) memFree(P(work,0x10)); memFree(work); FINISH(task); return;
    }
    H(work,0)++; bEffectCheckRestoreAbort(AT(work,0x18),task->unk19);
}

extern void fn_80017778(UnkTask *, s32);
extern void bActorGetOriginalActionKey(UnkTask *, s16 *, s16 *);
extern void bActorApplyActionWithTemporaryKey(UnkTask *, s32, s32, s32);
extern void bAddGetMotMat(void *, s32, u16, s32);
extern void bDelGetMotMatByNodeIndex(void *, s32, u16);
extern s8 bActorGridGetIdAtPosition(const void *, s32);
extern s32 bActorGridContainsPosition(const void *);
extern void drawAxisCrossMarker(const void *, s32, s32);
extern UnkTask *lbl_80347394;
extern u32 lbl_803472F4;
extern s32 bActorIsTargetId(u8, UnkTask *);
extern s32 isOnOpposingSide(u8, UnkTask *);
extern UnkTask *bActorGetTaskByIdOrDefault(u8);
extern s32 bActorPlayMotionByAction(UnkTask *, s32, s32);
extern void bActorFlushPendingActionCompletion(void *);
extern void bGetWeaponElementColor(u8, s32, void *);
extern void drawVertexColoredQuad(void *, s16);
extern void fn_80291458(const void *, void *, void *, f32);
extern void vecPullTogether(void *, void *, f32);
extern void spriteCopyQuadUvBytes(void *, s32);
extern UnkTask *lbl_80309E24[12];

#define CONTACT_ACTION(w, owner, extra) do { \
    if(UW(w,0x58)&0x400) bActorStartTargetHitReaction(P(w,4)); \
    else { UW(owner,0xEC)|=0x80; bActorApplyActionWithTemporaryKey(P(w,4),H(w,0x1A),H(w,0x1C),(extra)); UW(owner,0xEC)&=~0x80; } \
} while(0)
#define CONTACT_TEST(t, w, owner, actor, extra) do { \
    B(w,0xC+(s8)(actor))=1; B(owner,0x5A)=(actor); \
    if(bActorIsTargetId((actor),P(w,4))) { \
        if(!(UW(w,0x58)&0x4000)) STATE(t)=250; \
        CONTACT_ACTION(w,owner,extra); W(w,0x20)=1; \
    } else if((UW(w,0x58)&0x2000) && isOnOpposingSide((actor),P(w,4))) { CONTACT_ACTION(w,owner,extra); } \
} while(0)

/* NON_MATCHING: bEffectSweptHitProbeTask - Collision probes and repeated hit actions are expressed with shared C shapes; switch and register scheduling remain different. */
void bEffectSweptHitProbeTask(UnkTask *task)
{
    void *work=task->unk24,*owner=P(P(P(work,4),0x24),0x4C);
    s32 actionExtra=(UW(work,0x34)&0x400)?1:0;
    s16 probeCount=1,inRangeCount,probeIndex;
    s8 actorId;
    bEffectVector3 localProbe,worldProbe,halfStepProbe;
    switch(STATE(task)) {
    case 0:
        UW(owner,0xEC)|=0x80000; UW(owner,0xEC)|=0x40000; fn_80017778(task,1);
        bActorGetOriginalActionKey(P(work,4),(s16 *)AT(work,0x1A),(s16 *)AT(work,0x1C)); STATE(task)=1;
    case 1:
        if(UH(work,0)<H(work,0x38)) break;
        STATE(task)=2;
        if((UW(work,0x34)&15)==2) {
            P(work,8)=fn_801E1C7C(0x40); bAddGetMotMat(P(work,8),W(owner,0x154),(u16)H(work,0x3C),0);
        }
        break;
    case 2:
        if(UW(work,0x58)&0x1000) probeCount=3; else if(UW(work,0x58)&0x800) probeCount=5;
        inRangeCount=probeCount;
        for(probeIndex=0;probeIndex<probeCount;probeIndex++) {
            vecCopy(AT(work,0x40),&localProbe);
            switch(probeIndex) {
            case 1: localProbe.x+=15.0f; break;
            case 2: localProbe.x-=15.0f; break;
            case 3: vecCopy(AT(work,0x40),&localProbe); localProbe.x-=30.0f; break;
            case 4: vecCopy(AT(work,0x40),&localProbe); localProbe.x+=30.0f; break;
            }
            if(P(work,8)) transformPointByMatrix(&localProbe,&worldProbe,P(work,8)); else taskLocalToWorldPoint(&localProbe,&worldProbe,P(work,4));
            actorId=bActorGridGetIdAtPosition(&worldProbe,0);
            if((lbl_80347394 && (UW(lbl_80347394->unk24,0x3C)&0x40)) || (lbl_803472F4&0x20000000)) drawAxisCrossMarker(&worldProbe,0,2);
            if(actorId<0) {
                vecCopy(&localProbe,&halfStepProbe);
                halfStepProbe.x=halfStepProbe.x-F(work,0x4C)*0.5f; halfStepProbe.y=halfStepProbe.y-F(work,0x50)*0.5f; halfStepProbe.z=halfStepProbe.z-F(work,0x54)*0.5f;
                if(P(work,8)) transformPointByMatrix(&halfStepProbe,&worldProbe,P(work,8)); else taskLocalToWorldPoint(&halfStepProbe,&worldProbe,P(work,4));
                actorId=bActorGridGetIdAtPosition(&worldProbe,0);
            }
            if(!bActorGridContainsPosition(&worldProbe)) inRangeCount--;
            if(actorId>=0 && actorId!=(s8)B(owner,0) && (s8)B(work,0xC+actorId)==0) {
                CONTACT_TEST(task,work,owner,actorId,actionExtra);
                if(UW(work,0x58)&0x8000) STATE(task)=250;
            }
        }
        if(UH(work,0)<H(work,0x3A) || H(work,0x3A)==0) { F(work,0x40)+=F(work,0x4C); F(work,0x44)+=F(work,0x50); F(work,0x48)+=F(work,0x54); }
        if(inRangeCount<=0) {
            if(!W(work,0x20)) {
                actorId=(s8)B(owner,4);
                if((s8)B(work,0xC+actorId)==0) { CONTACT_TEST(task,work,owner,actorId,actionExtra); }
            }
            STATE(task)=250;
        }
        break;
    case 4:
        if(UW(lbl_8030A10C,0x1CC)&0x20) { STATE(task)=1; H(work,0)=H(work,0x38); }
        break;
    case 250:
        bActorFlushPendingActionCompletion(owner);
        if(P(work,8)) { bDelGetMotMatByNodeIndex(P(work,8),W(owner,0x154),(u16)H(work,0x3C)); memFree(P(work,8)); }
        FINISH(task); return;
    }
    UH(work,0)++;
    if(H(work,0x2A)&0x2000) {
        if(STATE(task)!=1) UW(lbl_8030A10C,0x1CC)|=0x10;
        if((UW(lbl_8030A10C,0x1CC)&0x80) && !(UW(lbl_8030A10C,0x1CC)&0x20) && STATE(task)==1) STATE(task)=4;
    }
}

void bActorStartTargetHitReaction(void *source)
{
    UnkTask *target=bActorGetTaskByIdOrDefault(B(P(P(source,0x24),0x4C),0x5A));
    void *targetActor=P(target->unk24,0x4C);
    UW(targetActor,0xF0)|=0x400000; UW(targetActor,0xEC)|=1;
    if(!bActorPlayMotionByAction(target,0x20,-1) && !bActorPlayMotionByAction(target,0xB,-1)) UW(targetActor,0xEC)&=~1;
}

void bEffectActorFlagWindowTask(UnkTask *task)
{
    void *work,*owner;
    switch(STATE(task)) {
    case 0:
        work=task->unk24; if(H(work,0)<H(work,0x68)) break;
        owner=P(P(P(work,4),0x24),0x4C); UW(owner,0xEC)|=0x20000000;
        if(UW(task->unk24,0x64)&0x8000) { STATE(task)=2; return; }
        STATE(task)=1;
    case 1:
        work=task->unk24; if(H(work,0)<H(work,0x6A)) break;
        owner=P(P(P(work,4),0x24),0x4C); UW(owner,0xEC)&=~0x20000000; STATE(task)=250; break;
    case 2:
        work=task->unk24; if(H(work,0)<H(work,0x6A)) break;
        owner=P(P(P(work,4),0x24),0x4C); UW(owner,0x50)|=0x10000; STATE(task)=250; break;
    case 249:
        owner=P(P(P(task->unk24,4),0x24),0x4C); UW(owner,0xEC)&=~0x20000000;
    case 250: FINISH(task); return;
    }
    H(task->unk24,0)++; bEffectCheckRestoreAbort(AT(task->unk24,0x54),task->unk19);
}

/* NON_MATCHING: trailRibbonTaskUpdate - Trail history compaction, spline sampling and quad construction use structured loops instead of unrolled copies. */
void trailRibbonTaskUpdate(UnkTask *task)
{
    void *base=task->unk24,*work=P(base,0x4C),*owner=P(P(P(work,4),0x24),0x4C);
    bEffectVector3 edgeA,edgeZ,tip,localTip;
    bEffectVector3 *historyA,*historyZ,*copyA,*copyZ,*samplesA,*samplesZ;
    s16 i,j,historyCount;
    s32 controlPointCount;
    u32 splineParameters[2];
    f32 sampleTime;
    u8 draw[0x60],drawState[0x28],alphaStep;
    switch(STATE(task)) {
    case 0:
        if(P(base,8)) { bRetainMldFileId(W(work,0x28)); W(task->unk24,0x50)=W(work,0x28); W(task->unk24,0x54)=-1; }
        STATE(task)=1;
    case 1:
        P(work,8)=fn_801E1C7C(0x40); bAddGetMotMat(P(work,8),W(owner,0x154),(u16)H(work,0x3E),0);
        if(H(work,0x3A)>10) H(work,0x3A)=10;
        P(work,0x18)=fn_801E1C7C(H(work,0x3A)*12); P(work,0x1C)=fn_801E1C7C(H(work,0x3A)*12);
        task->unk20=-1000.0f; STATE(task)=2; break;
    case 2:
        if(H(work,0)<H(work,0x34)) break;
        transformPointByMatrix(AT(work,0x40),&edgeA,P(work,8)); transformPointByMatrix(AT(work,0x4C),&edgeZ,P(work,8));
        for(i=0;i<H(work,0x3A);i++) { *V(P(work,0x18),i*12)=edgeA; *V(P(work,0x1C),i*12)=edgeZ; }
        if(H(work,0x38)) B(work,0x14)=B(work,0x64)/H(work,0x38); else B(work,0x14)=B(work,0x64);
        STATE(task)=4; break;
    case 4:
        if(H(work,0)>=H(work,0x36)) {
            UW(work,0x10)|=0x80000000;
            if(B(work,0x64)>B(work,0x14)) B(work,0x64)-=B(work,0x14);
            else { B(work,0x64)=0; STATE(task)=250; }
        }
        if(!(UW(work,0x10)&0x80000000)) {
            transformPointByMatrix(AT(work,0x40),&edgeA,P(work,8)); transformPointByMatrix(AT(work,0x4C),&edgeZ,P(work,8));
            *V(P(work,0x18),0)=edgeA; *V(P(work,0x1C),0)=edgeZ;
        }
        if(F(work,0x58)!=0.0f || F(work,0x5C)!=0.0f || F(work,0x60)!=0.0f) { transformPointByMatrix(AT(work,0x58),&localTip,P(work,8)); tip=localTip; }
        if(H(work,0)%H(work,0x3C)==0) {
            historyCount=H(work,0x3A); historyA=P(work,0x18); historyZ=P(work,0x1C);
            for(i=1;i<historyCount;i++) if(historyA[i].x!=historyA[i-1].x || historyA[i].y!=historyA[i-1].y || historyA[i].z!=historyA[i-1].z) break;
            if(i!=1 && !(UW(work,0x10)&0x80000000)) {
                for(j=1;j<(u16)i-1;j++) { historyA[j]=historyA[0]; historyZ[j]=historyZ[0]; }
            } else if(!(UW(work,0x10)&0x80000000)) {
                for(j=historyCount-1;j>0;j--) { historyA[j]=historyA[j-1]; historyZ[j]=historyZ[j-1]; }
            }
        }
        memset(draw,0,sizeof(draw)); H(draw,0x34)=H(work,0x16); P(draw,0x5C)=P(base,8); W(draw,0x38)=0;
        for(i=0;i<4;i++) {
            B(draw,0x3C+i*4)=B(work,0x64);
            if(!(UW(work,0x30)&0x8000)) { B(draw,0x3D+i*4)=B(work,0x65); B(draw,0x3E + i*4)=B(work,0x66); B(draw,0x3F+i*4)=B(work,0x67); }
            else bGetWeaponElementColor(B(owner,0x1F1),0,AT(draw,0x3C+i*4));
        }
        drawStateInitDefault(drawState); if(UW(work,0x30)&0x20000000) { W(drawState,0x1C)=8; W(drawState,0x20)=10; }
        if(!drawStatePush(drawState)) break;
        memAllocFilled(&copyA,H(work,0x3A)*12,0); memAllocFilled(&copyZ,H(work,0x3A)*12,0);
        for(i=0;i<H(work,0x3A);i++) { copyA[i]=*V(P(work,0x18),i*12); copyZ[i]=*V(P(work,0x1C),i*12); }
        controlPointCount=H(work,0x3A); splineParameters[1]=(u32)&controlPointCount;
        memAllocFilled(&samplesA,0xF0,0); memAllocFilled(&samplesZ,0xF0,0);
        for(i=0;i<20;i++) {
            sampleTime=0.05f*(f32)i; if(sampleTime<=0.0f) sampleTime=0.01f; if(sampleTime>=1.0f) sampleTime=0.09f;
            fn_80291458(copyA,&samplesA[i],splineParameters,sampleTime); fn_80291458(copyZ,&samplesZ[i],splineParameters,sampleTime);
            if(!(UW(work,0x30)&0x800000)) vecPullTogether(&samplesA[i],&samplesZ[i],(f32)i/19.0f);
        }
        for(i=0;i<19;i++) {
            alphaStep=B(work,0x64)/20;
            for(j=0;j<4;j++) {
                switch(j) {
                case 0: case 1: B(draw,0x3C+j*4)=B(draw,0x44); break;
                case 2: if(B(draw,0x3C+j*4)>=alphaStep) B(draw,0x3C+j*4)-=alphaStep; else B(draw,0x3C+j*4)=0; break;
                case 3: B(draw,0x3C+j*4)=B(draw,0x44); break;
                }
            }
            *V(draw,4)=samplesZ[i]; *V(draw,0x10)=samplesA[i]; *V(draw,0x1C)=samplesA[i+1]; *V(draw,0x28)=samplesZ[i+1];
            drawVertexColoredQuad(draw,H(work,0x6C));
            if(i==0) {
                *V(draw,4)=*V(P(work,0x1C),0); *V(draw,0x10)=samplesZ[0]; *V(draw,0x1C)=samplesA[0]; *V(draw,0x28)=*V(P(work,0x18),0);
                drawVertexColoredQuad(draw,H(work,0x6C));
                if(F(work,0x58)!=0.0f || F(work,0x5C)!=0.0f || F(work,0x60)!=0.0f) {
                    *V(draw,4)=tip; *V(draw,0x10)=samplesA[0]; *V(draw,0x1C)=samplesZ[0]; *V(draw,0x28)=samplesZ[0]; drawVertexColoredQuad(draw,H(work,0x6C));
                }
            }
        }
        memFree(samplesA); memFree(samplesZ); memFree(copyZ); memFree(copyA); drawStatePop(0); break;
    case 249: case 250:
        if(P(base,8)) bFreeMldFileId(W(work,0x28));
        bDelGetMotMatByNodeIndex(P(work,8),W(owner,0x154),(u16)H(work,0x3E));
        memFree(P(work,0x18)); memFree(P(work,0x1C)); memFree(work); FINISH(task); return;
    }
    H(work,0)++; bEffectCheckRestoreAbort(AT(work,0x20),task->unk19);
}

/* NON_MATCHING: bEffectModelShatterTask - Polygon extraction and per-polygon motion use looped C views; matrix and random-selection schedules remain different. */
void bEffectModelShatterTask(UnkTask *task)
{
    void *base=task->unk24,*work=P(base,0x4C);
    bEffectPolygonSet *polygons=(bEffectPolygonSet *)AT(work,0x20);
    bEffectPolygon *poly;
    s32 rotation[3];
    u8 drawState[0x28];
    s16 i;
    u32 j;
    switch(STATE(task)) {
    case 0:
        bRetainMldFileId(W(work,0x2C)); STATE(task)=1; W(task->unk24,0x50)=W(work,0x2C); W(task->unk24,0x54)=-1;
    case 1:
        STATE(task)=3; if(H(work,0x14)) F(work,0x1C)=(1.0f+F(work,0x18))/(f32)H(work,0x14);
        rotation[0]=(s32)(182.04445f*(f32)W(base,0x28)); rotation[1]=(s32)(182.04445f*(f32)W(base,0x2C)); rotation[2]=(s32)(182.04445f*(f32)W(base,0x30));
        polygonsBuildFromModel(polygons,P(base,0),AT(base,0x1C),rotation,AT(base,0x34),P(work,0x28));
        bEffectScatterPolygonVelocities(polygons,V(base,0x1C),AT(work,4),P(work,0x28));
        if(P(work,0x28)) memFree(P(work,0x28));
        for(i=0;(u32)i<polygons->count;i++) if(rand()%4==0) bEffectSpawnPolygonFragment(task,i,W(work,0x30),AT(work,0x34));
        break;
    case 3:
        if(H(work,0)>=H(work,0x16)) {
            if(H(work,0x14)) { F(work,0x18)-=F(work,0x1C); if(F(work,0x18)<=-1.0f) { F(work,0x18)=-1.0f; STATE(task)=250; } }
            else STATE(task)=250;
        }
        fn_80299040(P(base,8));
        for(j=0,poly=polygons->polygons;j<polygons->count;j++,poly++) {
            poly->velocity.y+=F(work,0x10); poly->position.x+=poly->velocity.x; poly->position.y+=poly->velocity.y; poly->position.z+=poly->velocity.z;
            if(W(work,0x30)) {
                poly->rotation.x+=(f32)(s32)(182.04445f*(F(&bEffectShatterSpinScale,0)*poly->velocity.x));
                poly->rotation.y+=(f32)(s32)(182.04445f*(F(&bEffectShatterSpinScale,0)*poly->velocity.y));
                poly->rotation.z+=(f32)(s32)(182.04445f*(F(&bEffectShatterSpinScale,0)*poly->velocity.z));
            }
        }
        drawStateInitDefault(drawState); if(drawStatePush(drawState)) { drawPolygonsWithAlpha(polygons,F(work,0x18)); bActorPopRenderParameters(); }
        break;
    case 249: case 250:
        bFreeMldFileId(W(work,0x2C)); polygonsFree(polygons); memFree(work); FINISH(task); return;
    }
    H(work,0)++; bEffectCheckRestoreAbort(AT(work,0x34),task->unk19);
}

/* NON_MATCHING: bEffectTexturedQuadTask - Quad setup, optional fade suppression and UV updates have different loop and stack layouts after unrolling probes. */
void bEffectTexturedQuadTask(UnkTask *task)
{
    void *base=task->unk24,*work=P(base,0x4C),*parameters;
    u8 drawState[0x28]; s16 i;
    switch(STATE(task)) {
    case 0:
        bRetainMldFileId(W(P(work,0x50),8)); STATE(task)=1; W(task->unk24,0x50)=W(P(work,0x50),8); W(task->unk24,0x54)=-1;
    case 1:
        parameters=P(work,0x50); if(H(work,0)<H(parameters,0x14)) break;
        FADE_START(work,0xC,parameters,H(work,0)); spriteCopyQuadUvBytes(AT(work,0x10),0);
        parameters=P(work,0x50); vecCopy(AT(parameters,0x20),AT(base,0x34)); H(work,4)=H(P(work,0x50),0x3A);
        if((UW(P(work,0x50),0x10)&15)==1) {
            for(i=0;i<4;i++) vecCopy(AT(P(work,0x50),0x3C+i*12),AT(work,0x20+i*12));
        } else for(i=0;i<4;i++) taskLocalToWorldPoint(AT(P(work,0x50),0x3C+i*12),AT(work,0x20+i*12),P(work,8));
        STATE(task)=3;
    case 3:
        parameters=P(work,0x50);
        if(H(work,0)>=H(parameters,0x18) && F(work,0xC)<0.0f && H(work,0)<H(parameters,0x16)) { F(work,0xC)+=1.0f/(f32)H(parameters,0x1A); if(F(work,0xC)>0.0f) F(work,0xC)=0.0f; }
        parameters=P(work,0x50);
        if(H(work,0)>=H(parameters,0x16) && H(parameters,0x14)<H(parameters,0x16) && !(UW(parameters,0x10)&0x10000)) {
            if(H(parameters,0x1C)) { F(work,0xC)-=1.0f/(f32)H(parameters,0x1C); if(F(work,0xC)<=-1.0f) { F(work,0xC)=-1.0f; STATE(task)=250; } }
            else STATE(task)=250;
        }
        if(H(work,4)>0 && H(work,0)>=H(P(work,0x50),0x38)) {
            F(base,0x34)+=F(P(work,0x50),0x2C); F(base,0x38)+=F(P(work,0x50),0x30); F(base,0x3C)+=F(P(work,0x50),0x34); H(work,4)--;
        }
        parameters=P(work,0x50);
        if(H(parameters,0x7C) || H(parameters,0x7E)) for(i=0;i<4;i++) { H(work,0x10+i*4)+=H(P(work,0x50),0x7C); H(work,0x12+i*4)+=H(P(work,0x50),0x7E); }
        drawStateInitDefault(drawState); if(UW(P(work,0x50),0x10)&0x20000000) { W(drawState,0x1C)=8; W(drawState,0x20)=10; }
        if(drawStatePush(drawState)) { bEffectDrawScaledQuad(P(work,0x50),AT(base,0x34),P(base,8),AT(work,0x10),AT(work,0x20),F(work,0xC)); drawStatePop(0); }
        H(work,2)++; break;
    case 249: case 250:
        bFreeMldFileId(W(P(work,0x50),8)); memFree(work); FINISH(task); return;
    }
    H(work,0)++; bEffectCheckRestoreAbort(P(work,0x50),task->unk19);
}

/* NON_MATCHING: bEffectActorColorEnvelopeTask - Packed color ownership and timed intensity changes retain different register scheduling after packed-word probes. */
void bEffectActorColorEnvelopeTask(UnkTask *task)
{
    void *work=task->unk24,*owner=P(P(P(work,8),0x24),0x4C),*parameters;
    u32 color; u8 alpha; s32 alphaLimit;
    switch(STATE(task)) {
    case 0:
        bRetainMldFileId(1); STATE(task)=1; H(P(work,0xC),6)|=0x2000;
    case 1:
        parameters=P(work,0xC);
        if(H(parameters,0x24)>H(parameters,0x28)) { if(UH(work,0)<H(parameters,0x28)) break; }
        else if(UH(work,0)<H(parameters,0x24)) break;
        STATE(task)=2;
    case 2:
        parameters=P(work,0xC); W(work,4)=H(parameters,6);
        color=((u32)B(parameters,0x13)<<24)|((u32)B(parameters,0x12)<<16)|((u32)B(parameters,0x11)<<8);
        if(!(UW(work,4)&0x4000)) {
            if(!(UW(lbl_8030A10C,0x6C)&0x80000)) { UW(lbl_8030A10C,0x188)=color; UW(lbl_8030A10C,0x6C)|=0x80000; H(work,2)=1; }
            else if(UW(lbl_8030A10C,0x188)!=color) H(work,2)=3; else H(work,2)=2;
        } else H(work,2)=4;
        parameters=P(work,0xC); alpha=B(parameters,0x10); alphaLimit=(u8)(s32)(255.0f*F(owner,0x164))+255;
        if(alpha>alphaLimit) alpha=alphaLimit;
        color=((u32)B(parameters,0x13)<<24)|((u32)B(parameters,0x12)<<16)|((u32)B(parameters,0x11)<<8);
        if(H(work,2)==3 || H(work,2)==4) UW(owner,0x198)=color;
        else { UW(owner,0x198)=color|alpha; W(owner,0x194)=1; }
        F(owner,0x19C)=F(P(work,0xC),0x14); STATE(task)=3;
    case 3:
        parameters=P(work,0xC);
        if(UH(work,0)>=H(parameters,0x24) && UH(work,0)<H(parameters,0x26)) F(owner,0x19C)+=F(parameters,0x1C);
        parameters=P(work,0xC);
        if(UH(work,0)>=H(parameters,0x28) && UH(work,0)<H(parameters,0x2A)) { F(owner,0x19C)+=F(parameters,0x20); if(F(owner,0x19C)<0.0f) STATE(task)=250; }
        if(F(owner,0x19C)>F(P(work,0xC),0x18)) F(owner,0x19C)=F(P(work,0xC),0x18);
        if(F(owner,0x19C)<0.0f) F(owner,0x19C)=0.0f;
        parameters=P(work,0xC); if(UH(work,0)>H(parameters,0x26) && UH(work,0)>H(parameters,0x2A)) STATE(task)=250;
        break;
    case 249: case 250:
        bFreeMldFileId(1); if(H(work,2)==1) UW(lbl_8030A10C,0x6C)&=~0x80000;
        if(W(owner,0x194)) W(owner,0x194)=0; F(owner,0x19C)=0.0f; FINISH(task); return;
    }
    UH(work,0)++; bEffectCheckRestoreAbort(P(work,0xC),task->unk19);
}

/* NON_MATCHING: bEffectOverrideActorTexturesTask - Texture-list ownership and repeated first-entry copies use different loop/register scheduling after copy probes. */
void bEffectOverrideActorTexturesTask(UnkTask *task)
{
    void *base=task->unk24,*work=P(base,0x4C),*parentBase=P(P(work,0),0x24),*owner=P(parentBase,0x4C),*textureListCopy;
    s16 textureIndex;
    switch(STATE(task)) {
    case 0:
        bRetainMldFileId(W(P(work,4),8)); STATE(task)=1; W(task->unk24,0x50)=W(P(work,4),8); W(task->unk24,0x54)=-1;
    case 1:
        if(P(owner,0x1F4)) { STATE(task)=250; break; }
        memAllocFilled(AT(owner,0x1F4),8,0); textureListCopy=P(owner,0x1F4); memcpy(textureListCopy,P(parentBase,8),8);
        memAllocFilled(textureListCopy,UW(P(parentBase,8),4)*12,0);
        memcpy(P(P(owner,0x1F4),0),P(P(parentBase,8),0),UW(P(parentBase,8),4)*12);
        for(textureIndex=0;(u32)textureIndex<UW(P(parentBase,8),4);textureIndex++) *V(P(P(owner,0x1F4),0),textureIndex*12)=*V(P(P(base,8),0),0);
        STATE(task)=2; break;
    case 2: STATE(task)=250; break;
    case 249: case 250:
        bFreeMldFileId(W(P(work,4),8)); memFree(work); FINISH(task); return;
    }
    bEffectCheckRestoreAbort(P(work,4),task->unk19);
}

void bActorApplyActionToSide(s32 actionKind, s32 actionSubtype, UnkTask *owner, s8 opposingSide, s32 actionExtra)
{
    void *ownerActor=P(owner->unk24,0x4C),*targetActor;
    s16 actorIndex; s32 isOpponent,applyAction;
    for(actorIndex=0;actorIndex<12;actorIndex++) {
        if(!lbl_80309E24[actorIndex]) continue;
        targetActor=P(lbl_80309E24[actorIndex]->unk24,0x4C); isOpponent=isOnOpposingSide(B(targetActor,0),owner);
        if(opposingSide && isOpponent) applyAction=0;
        else if(!opposingSide && !isOpponent) applyAction=0;
        else applyAction=1;
        if(applyAction) {
            B(ownerActor,0x5A)=B(targetActor,0); UW(ownerActor,0xEC)|=0x80; bActorApplyActionWithTemporaryKey(owner,actionKind,actionSubtype,actionExtra); UW(ownerActor,0xEC)&=~0x80;
        }
    }
}

/* [V] Final four bytes of the assigned scalar pool are zero padding. */
const u32 lbl_803486FC=0;
