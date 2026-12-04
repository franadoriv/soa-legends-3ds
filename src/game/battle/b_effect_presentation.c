#include "game/battle/b_effect_presentation.h"

#define A(p, n) ((u8 *)(p) + (n))
#define B(p, n) (*(u8 *)A(p, n))
#define C(p, n) (*(s8 *)A(p, n))
#define H(p, n) (*(s16 *)A(p, n))
#define W(p, n) (*(u32 *)A(p, n))
#define F(p, n) (*(f32 *)A(p, n))
#define P(p, n) (*(void **)A(p, n))
#define T(p, n) (*(UnkTask **)A(p, n))
#define STATE(t) ((t)->unk19[0])
#define ACTOR(t) P((t)->unk24, 0x4C)

extern u8 lbl_8030A10C[], lbl_80309EC8[], lbl_80309E5C[], padButtonRepeatStates[], lbl_80309174[];
extern UnkTask *lbl_80309E24[], *lbl_80347394;
extern u32 lbl_803472F4;
extern s32 lbl_80347508, lbl_8034737C;
extern f32 lbl_80347510;
extern s8 lbl_80347334;
__declspec(section ".rodata") extern const f32 bEffectArrangementZeroVector[3], bCameraOrbitZeroVector[3];
extern s32 rand(void);
extern void *memset(void *, s32, u32);
extern f64 atan2(f64, f64);
extern void fadeInitTasks(void);
extern void fadeStartOut(f32);
extern void fadeStartIn(f32);
extern void fadeRequestTaskStop(void);
extern void bRetainMldFileId(s32);
extern s32 bFreeMldFileId(s32);
extern UnkTask *bActorGetTargetTask(UnkTask *);
extern void bEffectCreatePlacementMatrix(s32, UnkTask *, s16, void *);
extern void bEffectFreePlacementMatrix(s32, UnkTask *, s16, void *);
extern void bCameraApplyActorProximityFade(s16, s32);
extern void bCameraResetActorFadeById(s16, s32);
extern void bCameraUnregisterSlot(s32, void *);
extern void bCameraSetSlot(s32, void *);
extern s32 bEffectCheckRestoreAbort(void *, u8 *);
extern f32 vecDistanceXZ(const void *, const void *);
extern void bActorGetTaskPosition(UnkTask *, void *);
extern void bActorCalcRadialWorldPosition(void *, s8, f32, f32);
extern void transformPointByMatrix(const void *, void *, void *);
extern void taskLocalToWorldPoint(const void *, void *, UnkTask *);
extern void vecAnglesFromPoints(void *, const void *, const void *);
extern void vecCopy(const void *, void *);
extern void vecAddAssign(const void *, void *);
extern f32 njSin(s32);
extern void bEnqueueDrawCallback(void (*)(void *), void *, s32);
extern void bEnableCaptureBlend(void);
extern void fn_80299040(void *);
extern void drawStateInitDefault(void *);
extern void bModelForceAlphaBlendDrawState(void *, void *);
extern void bModelReplaceDiffuseOnlyMaterialColors(void *, u32, s32, s32);
extern void fn_8029D008(u32);
extern void njPushMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern s32 drawStatePush(void *);
extern void njTranslate(s32, f32, f32, f32);
extern void njRotateXYZ(s32, s32, s32, s32);
extern void njScale(s32, f32, f32, f32);
extern s32 bIsCaptureBlendEnabled(void);
extern void bDrawCaptureBlendObjectMotion(void *, void *, f32);
extern void drawObjectMotionShapeLinks(void *, void *, void *, u8, f32);
extern void drawObjectMotionLinkDuplicate(void *, void *, u8, f32);
extern void drawObjectMotionShape(void *, void *, void *, u8, f32);
extern void drawObjectMotionWrappedAngles(void *, void *, u8, f32);
extern void drawObjectMotion(void *, void *, u8, f32);
extern void drawStatePop(void *);
extern void njPopMatrixEx(void);
extern s32 bEffectEnsureScreenCapture(void);
extern void drawScreenCaptureEffect(void *);
extern void texReleaseScreenCapture(void);
extern void padRefreshEffectRumbleAvailability(void);
extern s32 bActorIsActionMotionAtStart(UnkTask *, s16, s16);
extern s32 oscillatorStep(void *, s16, f32 *, f32 *, f32 *, f32 *);
extern void padQueueRumbleRequest(void *);
extern void nodeCloneTree(void *, void *);
extern void nodeCopyFlagsByMask(void *, void *, s16, void *, s32);
extern void memFree(void *);
extern void mldGetRecordMotion(void *, void *, s32, s16);
extern void nodeFindLastModelNode(void *, void *);
extern void modelSetTextureWrapFlags(void *, s32);
extern u8 trackAdvanceVec3Keyframes(void *);
extern void bActorCalcSceneLineNodeOffsetPosition(const void *, void *, UnkTask *);
extern void modelScrollStripUv(void *, s16 *, s32);
extern void bEffectOverrideResourceObjectFlags(s32, UnkTask *);
extern s8 bEffectGetSpriteDepthLayer(u32);
extern void spriteDrawObjectQuad(s32, void *, s16, void *, s16, s8, f32);
extern void bEffectApplyDrawState(void *, u32, void *, f32);
extern void drawSetObjectFlags(u32);
extern void bEffectCopyCompanionTextureHandle(void *);
extern void texSetTextureListIfNotEmpty(void *);
extern void drawTransformedObjectFacing(void *, s16, void *, void *, void *, s32, f32);
extern void nodeSwapOrRestoreChunkLists(void *, void *, s32, void *);
extern s32 bActorTestStatusFlags(u8, s32);
extern void bActorSelectTextureVariant(UnkTask *, s32);
extern s32 bActorIsSelectedForAction(s8, UnkTask *);
extern s32 bSceneControlIsSlotFree(s16);
extern s32 bSceneControlGetPauseState(s16);
extern void bSceneControlSetPauseState(s16, s32);
extern void bLightSetDefaultDirection(void *);
extern void *bSceneControlGetParams(s16);
extern void bLightInitVectorRamp(void *, void *, void *, void *, s16, s32);
extern void bLightApplySceneControl(void *);
extern s32 isOnOpposingSide(u8, UnkTask *);
extern UnkTask *bActorGetTaskByIdOrDefault(s8);
extern void vecCalcRotatedOffset(void *, s32, f32, f32, f32);
extern s16 nodeAccessMaterialColors(void *, void *, s32, s32);
extern void memAllocFilled(void *, s32, s32);
extern void nodeModifyStripFlags(void *, s32, s32);
extern void nodeReplaceMaterialColors(void *, s32, s32, s32, s32, s32);

static inline void finish(UnkTask *task)
{
    task->unk18 |= 0x40;
    W(lbl_8030A10C, 0x1C4)--;
}

void bEffectTimedScreenFadeTask(UnkTask *task)
{
    void *work = task->unk24;
    switch (STATE(task)) {
    case 0:
        if (H(work, 4) < H(P(work, 8), 0x14)) break;
        fadeInitTasks();
        fadeStartOut(7.5f);
        lbl_80347508 = 1;
        lbl_80347510 = 0.0f;
        if (lbl_80347394 == 0) { STATE(task) = 250; break; }
        STATE(task) = 2;
        break;
    case 2:
        if (H(work, 4) < H(P(work, 8), 0x16)) break;
        fadeStartIn(30.0f);
        lbl_80347508 = 1;
        lbl_80347510 = 0.0f;
        STATE(task) = 250;
        break;
    case 3:
        if (lbl_80347508 != 0) break;
        fadeRequestTaskStop();
        STATE(task) = 250;
        break;
    case 250: finish(task); return;
    }
    H(work, 4)++;
}

void bCameraTimedRequestShotTask(UnkTask *task)
{
    void *work = task->unk24;
    void *actor = ACTOR(T(work, 0x78));
    if (W(actor, 0xEC) & 0x400000) STATE(task) = 250;
    else bActorGetTargetTask(T(work, 0x78));
    switch (STATE(task)) {
    case 0:
        if ((lbl_80347394 != 0 && (W(lbl_80347394->unk24, 0x3C) & 0x80)) || (lbl_803472F4 & 0x40000000)) { STATE(task) = 3; return; }
        if ((W(P(work, 0xB4), 0x10) & 0x80000000) && lbl_80347394 == 0) bRetainMldFileId(1);
        STATE(task) = 2;
        if (W(P(work, 0xB4), 0x10) & 0x80000) {
            bEffectCreatePlacementMatrix(2, T(work, 0x78), H(P(work, 0xB4), 0x64), A(work, 0x7C));
            break;
        }
    case 2:
        if (H(work, 0x70) >= H(P(work, 0xB4), 0x14) && (W(P(work, 0xB4), 0x10) & 0x80000000) && lbl_80347394 == 0) W(lbl_80309EC8, 0x48) |= 0x40000000;
        if (H(P(work, 0xB4), 0x14) < H(P(work, 0xB4), 0x16) && H(work, 0x70) >= H(P(work, 0xB4), 0x16)) { STATE(task) = 250; return; }
        if (W(work, 0x68) & 0x20000000) { STATE(task) = 250; return; }
        switch (H(P(work, 0xB4), 0x78)) {
        case 0: bCameraUpdateRequestPointPairShot(work); break;
        case 1: bCameraUpdateRequestOrbitShot(work); break;
        }
        if (!(W(P(work, 0xB4), 0x10) & 0x8000)) {
            bCameraApplyActorProximityFade(B(actor, 0), -1);
            bCameraResetActorFadeById(C(actor, 0), 0);
        } else bCameraApplyActorProximityFade(-1, -1);
        break;
    case 249: case 250:
        bEffectFreePlacementMatrix(2, T(work, 0x78), H(P(work, 0xB4), 0x64), A(work, 0x7C));
        bCameraUnregisterSlot(1, work);
        if ((W(P(work, 0xB4), 0x10) & 0x80000000) && lbl_80347394 == 0) bFreeMldFileId(1);
        finish(task);
        return;
    case 3: finish(task); return;
    }
    if (H(P(work, 0xB4), 0x14) < H(P(work, 0xB4), 0x16) && H(work, 0x70) >= H(P(work, 0xB4), 0x16)) { STATE(task) = 250; return; }
    if (W(work, 0x68) & 0x20000000) { STATE(task) = 250; return; }
    switch (STATE(task)) {
    case 0: case 1: break;
    default: H(work, 0x70)++; break;
    }
    bEffectCheckRestoreAbort(P(work, 0xB4), &STATE(task));
}

/* NON_MATCHING: bCameraUpdateRequestOrbitShot - Orbit-vector stack slots and floating temporaries differ after reversed-local, register and inline-depth probes; radius, height, random direction and attachment paths were reviewed. */
void bCameraUpdateRequestOrbitShot(void *work)
{
    f32 origin[3], actorPosition[3];
    void *actor = ACTOR(T(work, 0x78));
    origin[0] = bCameraOrbitZeroVector[0]; origin[1] = bCameraOrbitZeroVector[1]; origin[2] = bCameraOrbitZeroVector[2];
    switch (H(work, 0x72)) {
    case 0:
        if (H(work, 0x70) < H(P(work, 0xB4), 0x14)) return;
        bCameraSetSlot(1, work);
        F(work, 0x80) = vecDistanceXZ(origin, A(P(work, 0xB4), 0x1C));
        if (W(P(work, 0xB4), 0x10) & 0x40000) {
            F(work, 0x84) = vecDistanceXZ(origin, A(P(work, 0xB4), 0x34));
            F(work, 0x8C) = (F(work, 0x84) - F(work, 0x80)) / H(P(work, 0xB4), 0x18);
        }
        if (W(P(work, 0xB4), 0x10) & 0x4000) F(work, 0x94) = (F(P(work, 0xB4), 0x38) - F(P(work, 0xB4), 0x20)) / H(P(work, 0xB4), 0x18);
        if (W(P(work, 0xB4), 0x10) & 0x20000) {
            F(work, 0xAC) = (F(P(work, 0xB4), 0x44) - F(P(work, 0xB4), 0x2C)) / H(P(work, 0xB4), 0x18);
            bActorGetTaskPosition(T(work, 0x78), actorPosition);
            F(work, 0x38) = actorPosition[0]; F(work, 0x40) = actorPosition[2];
            F(work, 0x3C) = F(P(work, 0xB4), 0x2C);
        }
        if (F(P(work, 0xB4), 0x4C) != 0.0f) F(work, 0x90) = F(P(work, 0xB4), 0x4C);
        F(work, 0x98) = F(P(work, 0xB4), 0x74);
        if ((W(P(work, 0xB4), 0x10) & 0x2000) && rand() % 2 != 0) F(work, 0x98) = -1.0f * F(P(work, 0xB4), 0x74);
        F(work, 0x88) = F(work, 0x80);
        H(work, 0x72) = 1;
    case 1:
        bActorCalcRadialWorldPosition(A(work, 0x20), C(actor, 0), F(work, 0x90), F(work, 0x88));
        F(work, 0x24) = F(P(work, 0xB4), 0x20);
        if (W(P(work, 0xB4), 0x10) & 0x4000) F(work, 0x24) += F(work, 0x94) * (f32)(H(work, 0x70) - H(P(work, 0xB4), 0x14));
        if ((W(P(work, 0xB4), 0x10) & 0x80000) && P(work, 0x7C) != 0) transformPointByMatrix(A(P(work, 0xB4), 0x68), A(work, 0x38), P(work, 0x7C));
        else if (W(P(work, 0xB4), 0x10) & 0x20000) {
            if (H(work, 0x70) < H(P(work, 0xB4), 0x14) + H(P(work, 0xB4), 0x18)) F(work, 0x3C) += F(work, 0xAC);
        } else {
            taskLocalToWorldPoint(A(P(work, 0xB4), 0x28), A(work, 0x38), T(work, 0x78));
            bActorGetTaskPosition(T(work, 0x78), actorPosition);
            F(work, 0x38) = actorPosition[0]; F(work, 0x40) = actorPosition[2];
        }
        vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
        if (H(work, 0x70) < H(P(work, 0xB4), 0x14) + H(P(work, 0xB4), 0x18) && (W(P(work, 0xB4), 0x10) & 0x40000)) F(work, 0x88) += F(work, 0x8C);
        F(work, 0x90) += F(work, 0x98);
        break;
    }
}

void bCameraUpdateRequestPointPairShot(void *work)
{
    void *eyePoint, *targetPoint;
    switch (H(work, 0x72)) {
    case 0:
        if (H(work, 0x70) < H(P(work, 0xB4), 0x14)) return;
        bCameraSetSlot(1, work);
        H(work, 0x72) = 1;
        if (W(P(work, 0xB4), 0x10) & 0x2000) C(work, 0x74) = rand() % 3;
    case 1:
        if (W(P(work, 0xB4), 0x10) & 0x2000) {
            switch (C(work, 0x74)) {
            case 0: eyePoint = A(P(work, 0xB4), 0x1C); targetPoint = A(P(work, 0xB4), 0x28); break;
            case 1: eyePoint = A(P(work, 0xB4), 0x34); targetPoint = A(P(work, 0xB4), 0x40); break;
            case 2: eyePoint = A(P(work, 0xB4), 0x4C); targetPoint = A(P(work, 0xB4), 0x58); break;
            }
        } else { eyePoint = A(P(work, 0xB4), 0x1C); targetPoint = A(P(work, 0xB4), 0x28); }
        /* [V] Out-of-range random-selector bytes retain uninitialized pointers. */
        if (W(P(work, 0xB4), 0x10) & 0x10000) {
            vecCopy(eyePoint, A(work, 0x20)); vecCopy(targetPoint, A(work, 0x38));
        } else {
            taskLocalToWorldPoint(eyePoint, A(work, 0x20), T(work, 0x78));
            if ((W(P(work, 0xB4), 0x10) & 0x80000) && P(work, 0x7C) != 0) transformPointByMatrix(A(P(work, 0xB4), 0x68), A(work, 0x38), P(work, 0x7C));
            else taskLocalToWorldPoint(targetPoint, A(work, 0x38), T(work, 0x78));
        }
        vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
        break;
    }
}

void bEffectActorDrawOverrideTask(UnkTask *task)
{
    void *work = task->unk24;
    void *actor = ACTOR(T(work, 4));
    s32 angle;
    switch (STATE(task)) {
    case 0:
        T(work, 8) = T(work, 4);
        W(work, 0x1C) = (u32)(s32)H(P(work, 0x20), 0x26) << 11;
        W(work, 0x1C) |= (u32)(s32)H(P(work, 0x20), 0x28) << 8;
        F(work, 0x18) = F(P(work, 0x20), 0x1C);
        B(work, 0xD) = H(P(work, 0x20), 0x20);
        W(work, 0x10) = W(P(work, 0x20), 0x10);
        STATE(task) = 1;
    case 1:
        if (H(work, 0) < H(P(work, 0x20), 0x14)) break;
        STATE(task) = 2;
        W(actor, 0x50) |= 0x2000000;
        break;
    case 2:
        if (H(P(work, 0x20), 0x2A) != 0 && H(work, 0) >= H(P(work, 0x20), 0x2A) && F(work, 0x18) >= 0.0f) F(work, 0x18) = 0.0f;
        else {
            angle = (s32)(182.04445f * (f32)H(work, 0));
            F(work, 0x18) = 1.0f - njSin((s32)(1.5f * ((f32)angle * F(P(work, 0x20), 0x18))));
            if (F(work, 0x18) > 0.0f) {
                if (H(P(work, 0x20), 0x2A) != 0 && H(work, 0) >= H(P(work, 0x20), 0x2A)) F(work, 0x18) = 0.0f;
                else F(work, 0x18) *= -1.0f;
            }
        }
        W(actor, 0x50) |= 0x2000000;
        B(work, 0xC) = B(actor, 0x296);
        if (H(P(work, 0x20), 0x22) > H(P(work, 0x20), 0x14) && H(work, 0) >= H(P(work, 0x20), 0x22)) B(work, 0xD) = H(P(work, 0x20), 0x24);
        if (H(work, 0) >= H(P(work, 0x20), 0x16) && H(P(work, 0x20), 0x16) < 900) {
            W(actor, 0x50) &= ~0x2000000;
            F(actor, 0x164) = 0.0f;
            STATE(task) = 250;
        }
        bEnqueueDrawCallback(bEffectDrawActorMotionOverride, A(work, 8), 0);
        if (lbl_8034737C == 4 && H(actor, 2) == 157) bEnableCaptureBlend();
        break;
    case 249:
        W(actor, 0x50) &= ~0x2000000;
    case 250: finish(task); return;
    }
    H(work, 0)++;
    bEffectCheckRestoreAbort(P(work, 0x20), &STATE(task));
}

/* NON_MATCHING: bEffectDrawActorMotionOverride - Model/work/draw-mode register allocation and byte-load scheduling differ after declaration-order and register probes; negative modes, alpha wrapping and all draw cases were reviewed. */
void bEffectDrawActorMotionOverride(void *drawRequest)
{
    UnkTask *task;
    void *work, *actor, *model;
    u32 drawState[10];
    f32 motionFrame;
    u8 alpha, drawMode;
    if (C(drawRequest, 4) < 0) return;
    task = T(drawRequest, 0);
    work = task->unk24;
    actor = P(work, 0x4C);
    fn_80299040(P(work, 8));
    motionFrame = F(actor, 0x68);
    model = P(task->unk24, 0);
    drawStateInitDefault(drawState);
    if (!(W(drawRequest, 8) & 0x8000)) {
        bModelForceAlphaBlendDrawState(P(actor, 0x154), drawState);
        F(drawState, 0xC) = F(drawRequest, 0x10);
    } else {
        alpha = 255 - (s32)(255.0f * F(drawRequest, 0x10));
        if (alpha >= 255) alpha = 254;
        bModelReplaceDiffuseOnlyMaterialColors(model, 0xFFFFFF00 | alpha, -1, 0);
    }
    drawState[0] |= 0x8000;
    drawMode = B(drawRequest, 5);
    fn_8029D008(W(drawRequest, 0x14));
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
    if (drawStatePush(drawState) != 0) {
        njTranslate(0, F(work, 0x1C), F(work, 0x20), F(work, 0x24));
        njRotateXYZ(0, W(work, 0x28), W(work, 0x2C), W(work, 0x30));
        njScale(0, F(work, 0x34), F(work, 0x38), F(work, 0x3C));
        if (bIsCaptureBlendEnabled() != 0) bDrawCaptureBlendObjectMotion(model, P(actor, 0x5C), motionFrame);
        else {
            switch (C(drawRequest, 4)) {
            case 0: drawObjectMotionShapeLinks(model, A(actor, 0x74), A(actor, 0x84), drawMode, motionFrame); break;
            case 1: drawObjectMotionLinkDuplicate(model, A(actor, 0x74), drawMode, motionFrame); break;
            case 2: drawObjectMotionShape(model, P(actor, 0x5C), P(actor, 0x60), drawMode, motionFrame); break;
            case 4: drawObjectMotionWrappedAngles(model, P(actor, 0x5C), drawMode, motionFrame); break;
            case 3: drawObjectMotion(model, P(actor, 0x5C), drawMode, motionFrame); break;
            }
        }
        drawStatePop(drawState);
    }
    njPopMatrixEx();
}

void bEffectScreenCaptureTransformTask(UnkTask *task)
{
    void *work = task->unk24;
    f32 sine;
    switch (STATE(task)) {
    case 0:
        F(work, 0x20) = F(P(work, 0x3C), 0x28);
        H(work, 0x34) = H(P(work, 0x3C), 0x20);
        H(work, 0x36) = H(P(work, 0x3C), 0x22);
        H(work, 0x38) = H(P(work, 0x3C), 0x24);
        F(work, 0x30) = F(P(work, 0x3C), 0x38);
        STATE(task) = 1;
        if (bEffectEnsureScreenCapture() == 0) { STATE(task) = 3; return; }
    case 1:
        if (H(work, 0) < H(P(work, 0x3C), 0x14)) break;
        if (!(W(lbl_8030A10C, 0x6C) & 0x40000000)) {
            if (bEffectEnsureScreenCapture() == 0) { STATE(task) = 3; return; }
            STATE(task) = 2;
            W(lbl_8030A10C, 0x6C) |= 0x40000000;
        } else STATE(task) = 2;
    case 2:
        F(work, 0x24) = H(P(work, 0x3C), 0x30);
        F(work, 0x28) = H(P(work, 0x3C), 0x32);
        if (H(P(work, 0x3C), 0x34) != 0) {
            sine = njSin((s32)(182.04445f * (F(P(work, 0x3C), 0x2C) * (f32)H(work, 0))));
            F(work, 0x24) += (f32)H(P(work, 0x3C), 0x34) * sine;
        }
        if (H(P(work, 0x3C), 0x36) != 0) {
            sine = njSin((s32)(182.04445f * (F(P(work, 0x3C), 0x2C) * (f32)H(work, 0))));
            F(work, 0x28) += (f32)H(P(work, 0x3C), 0x36) * sine;
        }
        if (H(work, 0) == H(P(work, 0x3C), 0x1C) && F(P(work, 0x3C), 0x38) != F(P(work, 0x3C), 0x40) && F(P(work, 0x3C), 0x3C)) F(work, 0x30) = F(P(work, 0x3C), 0x40);
        if (H(work, 0) >= H(P(work, 0x3C), 0x1C) && H(work, 0) < H(P(work, 0x3C), 0x1E)) F(work, 0x30) += F(P(work, 0x3C), 0x3C);
        if (!(W(lbl_8030A10C, 0x6C) & 0x40000000)) { STATE(task) = 250; break; }
        if (H(work, 0) >= H(P(work, 0x3C), 0x16) && H(P(work, 0x3C), 0x16) < 900) STATE(task) = 250;
        bEnqueueDrawCallback(drawScreenCaptureEffect, A(work, 0x10), 0);
        break;
    case 249: case 250:
        if (W(P(work, 0x3C), 0x10) & 0x8000) { W(lbl_8030A10C, 0x6C) &= ~0x40000000; texReleaseScreenCapture(); }
    case 3: finish(task); return;
    }
    H(work, 0)++;
    bEffectCheckRestoreAbort(P(work, 0x3C), &STATE(task));
}

/* NON_MATCHING: bEffectRumbleTask - Byte-record stores and switch dispatch differ after mode-width, register and inline-depth probes; warm-up, signed magnitude, expiry double submission and cancellation were reviewed. */
void bEffectRumbleTask(UnkTask *task)
{
    void *work = task->unk24;
    u32 rumbleRequest[2];
    f32 strength;
    s32 startReady = 0;
    s16 warmupStep, rumbleMode;
    UnkTask *targetTask;
    rumbleRequest[0] = W(work, 0x30); rumbleRequest[1] = W(work, 0x34);
    switch (STATE(task)) {
    case 0:
        if (W(lbl_8030A10C, 0x6C) & 0x10000) { STATE(task) = 250; return; }
        padRefreshEffectRumbleAvailability();
        STATE(task) = 1;
    case 1:
        if (W(P(work, 0x38), 0x10) & 0x8000) {
            targetTask = bActorGetTargetTask(T(work, 4));
            if (bActorIsActionMotionAtStart(targetTask, 11, -1) != 0 || bActorIsActionMotionAtStart(targetTask, 32, -1) != 0 || bActorIsActionMotionAtStart(targetTask, 12, -1) != 0) startReady = 1;
        } else if (H(work, 0) >= H(P(work, 0x38), 0x20)) startReady = 1;
        if (startReady != 0) {
            F(work, 0xC) = F(P(work, 0x38), 0x28);
            F(work, 0x18) = F(P(work, 0x38), 0x34);
            F(work, 0x10) = F(P(work, 0x38), 0x2C);
            F(work, 0x14) = F(P(work, 0x38), 0x30);
            if (!(W(P(work, 0x38), 0x10) & 0x2000)) F(work, 0x1C) = F(P(work, 0x38), 0x38);
            H(work, 8) = H(P(work, 0x38), 0x1A);
            H(work, 0) = 0;
            rumbleMode = H(P(work, 0x38), 0x22);
            if (H(P(work, 0x38), 0x1C) != 0 && (rumbleMode == 0 || rumbleMode == 1 || rumbleMode == 4 || rumbleMode == 5)) {
                strength = 0.0f;
                for (warmupStep = 0; warmupStep < H(P(work, 0x38), 0x1C); warmupStep++) oscillatorStep(A(work, 0xC), warmupStep, (f32 *)A(work, 0x24), (f32 *)A(work, 0x28), (f32 *)A(work, 0x2C), &strength);
                if (warmupStep != 0) H(work, 0) = 1;
            }
            STATE(task) = 2;
        } else H(work, 0)++;
        break;
    case 2:
        if (H(work, 0) >= H(P(work, 0x38), 0x1E) - H(P(work, 0x38), 0x1C)) {
            STATE(task) = 250;
            B(rumbleRequest, 1) = B(rumbleRequest, 2) = B(rumbleRequest, 4) = 0;
            padQueueRumbleRequest(rumbleRequest);
        } else {
            rumbleMode = H(P(work, 0x38), 0x22);
            if (rumbleMode == 0 || rumbleMode == 1 || rumbleMode == 4 || rumbleMode == 5) {
                strength = C(rumbleRequest, 2);
                if (oscillatorStep(A(work, 0xC), H(work, 0), (f32 *)A(work, 0x24), (f32 *)A(work, 0x28), (f32 *)A(work, 0x2C), &strength) == 0) {
                    B(rumbleRequest, 2) = B(rumbleRequest, 1) = B(rumbleRequest, 4) = 0;
                    STATE(task) = 250;
                } else {
                    B(rumbleRequest, 1) = B(rumbleRequest, 4) = 0;
                    rumbleMode = H(P(work, 0x38), 0x22);
                    B(rumbleRequest, 2) = (s32)strength;
                    if ((rumbleMode == 1 || rumbleMode == 5) && C(rumbleRequest, 2) < 0) B(rumbleRequest, 2) = -B(rumbleRequest, 2);
                    if (H(P(work, 0x38), 0x22) < 4) B(rumbleRequest, 1) = 1;
                }
            } else {
                B(rumbleRequest, 2) = (s32)F(P(work, 0x38), 0x30);
                B(rumbleRequest, 4) = H(P(work, 0x38), 0x24);
                rumbleMode = H(P(work, 0x38), 0x22);
                switch (rumbleMode) {
                case 2: case 6: B(rumbleRequest, 1) = rumbleMode < 4 ? 9 : 8; break;
                case 3: case 7: B(rumbleRequest, 1) = rumbleMode < 4 ? 0x81 : 0x80; break;
                }
                STATE(task) = 3;
            }
        }
        B(rumbleRequest, 3) = H(P(work, 0x38), 0x18);
        W(work, 0x30) = rumbleRequest[0]; W(work, 0x34) = rumbleRequest[1];
        padQueueRumbleRequest(rumbleRequest);
        goto tick;
    case 3:
        if (H(work, 0) >= H(P(work, 0x38), 0x1E) - H(P(work, 0x38), 0x1C)) {
            STATE(task) = 250;
            B(rumbleRequest, 1) = B(rumbleRequest, 2) = B(rumbleRequest, 4) = 0;
            padQueueRumbleRequest(rumbleRequest);
        }
tick:
        H(work, 8)--;
        if (H(work, 8) <= 0) { H(work, 0)++; H(work, 8) = H(P(work, 0x38), 0x1A); }
        break;
    case 249:
        B(rumbleRequest, 1) = B(rumbleRequest, 2) = B(rumbleRequest, 4) = 0;
        padQueueRumbleRequest(rumbleRequest);
    case 250: finish(task); return;
    }
    bEffectCheckRestoreAbort(P(work, 0x38), &STATE(task));
}

/* NON_MATCHING: bEffectHighShadowTask - Attachment-loop registers and mode dispatch differ after narrow/wide-counter, register and inline-depth probes; mode changes, early return and resource cleanup were reviewed. */
void bEffectHighShadowTask(UnkTask *task)
{
    void *work = task->unk24;
    void *actor = ACTOR(T(work, 8));
    f32 attachmentPoints[2][3];
    s16 attachmentIndex;
    if ((W(actor, 0xEC) & 0x400000) && !(W(actor, 0x50) & 0x80000)) STATE(task) = 250;
    switch (STATE(task)) {
    case 0:
        B(work, 0x14) = B(actor, 0);
        if (H(P(work, 0x38), 0x44) >= 0 && H(P(work, 0x38), 0x44) < 2) {
            for (attachmentIndex = 0; attachmentIndex < 2; attachmentIndex++) if (H(P(work, 0x38), 0x28 + attachmentIndex * 2) != 0) bEffectCreatePlacementMatrix(2, T(work, 8), H(P(work, 0x38), 0x28 + attachmentIndex * 2), A(work, 0xC + attachmentIndex * 4));
        }
        F(work, 4) = F(P(work, 0x38), 0x48);
        F(actor, 0x264) = F(P(work, 0x38), 0x48);
        F(work, 4) = F(P(work, 0x38), 0x48);
        vecCopy(A(P(work, 0x38), 0x1C), A(actor, 0x274));
        nodeCloneTree(P(T(work, 8)->unk24, 0), A(work, 0x34));
        W(actor, 0x290) = W(work, 0x34);
        nodeCopyFlagsByMask(P(T(work, 8)->unk24, 0), P(work, 0x34), H(T(work, 8)->unk24, 0x14), A(P(work, 0x38), 0x6C), 0x1E0);
        STATE(task) = 1;
        break;
    case 1:
        if (H(work, 0) < H(P(work, 0x38), 0x18)) break;
        B(actor, 0x28C) = H(P(work, 0x38), 0x44);
        H(work, 0x30) = H(P(work, 0x38), 0x44);
        switch (B(actor, 0x28C)) {
        case 0: case 1:
            for (attachmentIndex = 0; attachmentIndex < 2; attachmentIndex++) {
                if (P(work, 0xC + attachmentIndex * 4) != 0) transformPointByMatrix(A(P(work, 0x38), 0x2C + attachmentIndex * 12), attachmentPoints[attachmentIndex], P(work, 0xC + attachmentIndex * 4));
                else vecCopy(A(P(work, 0x38), 0x2C + attachmentIndex * 12), attachmentPoints[attachmentIndex]);
                attachmentPoints[attachmentIndex][1] = F(P(work, 0x38), 0x30);
            }
            vecAnglesFromPoints(A(work, 0x18), attachmentPoints[0], attachmentPoints[1]);
            W(work, 0x1C) -= W(T(work, 8)->unk24, 0x2C);
            W(work, 0x20) = B(actor, 0x28C) == 0 ? 0x4000 : -0x4000;
            F(work, 0x24) = 0.0f; F(work, 0x28) = 1.0f; F(work, 0x2C) = 1.0f;
            break;
        case 3:
            W(work, 0x18) = 0x4000;
            F(work, 0x24) = 1.0f; F(work, 0x28) = 1.0f; F(work, 0x2C) = 0.0f;
            break;
        case 4:
            W(work, 0x18) = -0x4000;
            F(work, 0x24) = 1.0f; F(work, 0x28) = 1.0f; F(work, 0x2C) = 0.0f;
            break;
        case 2:
            F(work, 0x24) = 1.0f; F(work, 0x28) = 0.0f; F(work, 0x2C) = 1.0f;
            break;
        }
        vecAddAssign(A(P(work, 0x38), 0x4C), A(work, 0x24));
        STATE(task) = 2;
    case 2:
        W(actor, 0x50) |= 0x4000000;
        if (H(work, 0) >= H(P(work, 0x38), 0x1A) && H(P(work, 0x38), 0x1A) > H(P(work, 0x38), 0x18)) STATE(task) = 250;
        if (F(P(work, 0x38), 0x48) != F(work, 4)) {
            F(actor, 0x264) = F(P(work, 0x38), 0x48);
            F(work, 4) = F(P(work, 0x38), 0x48);
        }
        if (B(actor, 0x28C) != H(work, 0x30)) {
            if (B(actor, 0x28C) < 2) {
                for (attachmentIndex = 0; attachmentIndex < 2; attachmentIndex++) {
                    if (P(work, 0xC + attachmentIndex * 4) == 0 && H(P(work, 0x38), 0x28 + attachmentIndex * 2) != 0) bEffectCreatePlacementMatrix(2, T(work, 8), H(P(work, 0x38), 0x28 + attachmentIndex * 2), A(work, 0xC + attachmentIndex * 4));
                }
            }
            STATE(task) = 1;
            H(work, 0x30) = B(actor, 0x28C);
            return;
        }
        switch (B(actor, 0x28C)) {
        case 0: case 1:
            F(work, 0x24) = 0.0f; F(work, 0x28) = 1.0f; F(work, 0x2C) = 1.0f;
            break;
        case 3:
            W(work, 0x18) = 0x4000;
            F(work, 0x24) = 1.0f; F(work, 0x28) = 1.0f; F(work, 0x2C) = 0.0f;
            break;
        case 4:
            W(work, 0x18) = -0x4000;
            F(work, 0x24) = 1.0f; F(work, 0x28) = 1.0f; F(work, 0x2C) = 0.0f;
            break;
        case 2:
            F(work, 0x24) = 1.0f; F(work, 0x28) = 0.0f; F(work, 0x2C) = 1.0f;
            break;
        }
        vecAddAssign(A(P(work, 0x38), 0x4C), A(work, 0x24));
        vecCopy(A(work, 0x24), A(actor, 0x268));
        vecCopy(A(P(work, 0x38), 0x1C), A(actor, 0x274));
        W(actor, 0x280) = W(work, 0x18); W(actor, 0x284) = W(work, 0x1C); W(actor, 0x288) = W(work, 0x20);
        H(work, 0x30) = B(actor, 0x28C);
        break;
    case 249: case 250:
        for (attachmentIndex = 0; attachmentIndex < 2; attachmentIndex++) if (P(work, 0xC + attachmentIndex * 4) != 0) bEffectFreePlacementMatrix(2, T(work, 8), H(P(work, 0x38), 0x28 + attachmentIndex * 2), A(work, 0xC + attachmentIndex * 4));
        if (P(work, 0x34) != 0) {
            if (W(actor, 0x290) == W(work, 0x34)) W(actor, 0x290) = 0;
            memFree(P(work, 0x34));
        }
        W(actor, 0x50) &= ~0x4000000;
        finish(task);
        return;
    }
    H(work, 0)++;
    bEffectCheckRestoreAbort(P(work, 0x38), &STATE(task));
}

/* NON_MATCHING: bEffectTimedModelOrSpriteTask - Resource-ID switch and temporary scheduling differ after register and inline-depth probes; every ID branch, fade, transform, render restoration and cleanup path was reviewed. */
void bEffectTimedModelOrSpriteTask(UnkTask *task)
{
    void *work = task->unk24;
    void *effectWork = P(work, 0x4C);
    u32 drawState[10];
    void *motion;
    s16 uvScrollStep[2];
    s32 flags = 0;
    u8 savedDrawMode;
    s8 spriteDepthLayer;
    f32 savedPositionY;
    switch (STATE(task)) {
    case 0:
        bRetainMldFileId(W(P(effectWork, 0x68), 8));
        if ((W(P(effectWork, 0x68), 0x10) & 0x8000) && !(W(P(effectWork, 0x68), 0x10) & 0x4000000) && P(work, 0) != 0) W(effectWork, 0x6C) = W(P(P(work, 8), 0), 8);
        STATE(task) = 1;
        W(task->unk24, 0x50) = W(P(effectWork, 0x68), 8);
        W(task->unk24, 0x54) = -1;
    case 1:
        if (H(effectWork, 0) >= H(P(effectWork, 0x68), 0x14)) {
            bEffectCreatePlacementMatrix(W(P(effectWork, 0x68), 0x10), T(effectWork, 4), H(P(effectWork, 0x68), 0x1E), A(effectWork, 8));
            W(work, 0x28) = (s32)(182.04445f * F(P(effectWork, 0x68), 0x2C));
            W(work, 0x2C) = (s32)(182.04445f * F(P(effectWork, 0x68), 0x30));
            W(work, 0x30) = (s32)(182.04445f * F(P(effectWork, 0x68), 0x34));
            if (H(effectWork, 0) >= H(P(effectWork, 0x68), 0x18) && H(P(effectWork, 0x68), 0x1A) != 0) F(effectWork, 0xC) = -1.0f + 1.0f / H(P(effectWork, 0x68), 0x1A);
            else F(effectWork, 0xC) = -1.0f;
            vecCopy(A(P(effectWork, 0x68), 0x60), A(work, 0x34));
            H(effectWork, 0x18) = H(P(effectWork, 0x68), 0x5E);
            H(effectWork, 0x1A) = H(P(effectWork, 0x68), 0x7A);
            mldGetRecordMotion(P(P(work, 0x10), 8), A(work, 0xC), 0, H(work, 0x16));
            P(effectWork, 0x2C) = P(work, 0xC);
            F(effectWork, 0x40) = F(P(effectWork, 0x68), 0x80);
            if (H(P(effectWork, 0x68), 0x7C) != 0 || H(P(effectWork, 0x68), 0x7E) != 0) {
                nodeFindLastModelNode(P(work, 0), A(effectWork, 0x28));
                modelSetTextureWrapFlags(P(work, 0), 0);
            }
            vecCopy(A(P(effectWork, 0x68), 0x20), A(effectWork, 0x1C));
            if (H(P(effectWork, 0x68), 0x8A) >= H(P(effectWork, 0x68), 0x8C)) H(P(effectWork, 0x68), 0x8C) = H(P(effectWork, 0x68), 0x16);
            STATE(task) = 3;
        }
        if (W(work, 0x50) == 0x1972B || W(work, 0x50) == 0x1970F) H(P(effectWork, 0x68), 6) |= 0x2000;
        break;
    case 3:
        vecCopy(A(effectWork, 0x1C), A(effectWork, 0x54));
        if (((W(P(effectWork, 0x68), 0x10) & 0x4000000) || P(work, 0) == 0) && P(work, 0xC) != 0) {
            if (trackAdvanceVec3Keyframes(A(effectWork, 0x2C)) == 1 && !(W(P(effectWork, 0x68), 0x10) & 0x8000000)) { F(effectWork, 0x44) = 0.0f; W(effectWork, 0x38) = 0; }
            vecCopy(A(effectWork, 0x48), A(effectWork, 0x1C));
            vecAddAssign(A(effectWork, 0x54), A(effectWork, 0x1C));
        }
        if (H(effectWork, 0) >= H(P(effectWork, 0x68), 0x18) && F(effectWork, 0xC) < 0.0f && H(effectWork, 0) < H(P(effectWork, 0x68), 0x16)) {
            F(effectWork, 0xC) += 1.0f / H(P(effectWork, 0x68), 0x1A);
            if (F(effectWork, 0xC) > 0.0f) F(effectWork, 0xC) = 0.0f;
        }
        if (H(effectWork, 0) >= H(P(effectWork, 0x68), 0x16) && H(P(effectWork, 0x68), 0x14) < H(P(effectWork, 0x68), 0x16)) {
            if (H(P(effectWork, 0x68), 0x1C) != 0) {
                F(effectWork, 0xC) -= 1.0f / H(P(effectWork, 0x68), 0x1C);
                if (F(effectWork, 0xC) <= -1.0f) { F(effectWork, 0xC) = -1.0f; STATE(task) = 250; }
            } else STATE(task) = 250;
        }
        if (P(effectWork, 8) == 0) {
            switch (W(P(effectWork, 0x68), 0x10) & 15) {
            case 3: bActorCalcSceneLineNodeOffsetPosition(A(effectWork, 0x1C), A(work, 0x1C), T(effectWork, 4)); break;
            case 0: taskLocalToWorldPoint(A(effectWork, 0x1C), A(work, 0x1C), T(effectWork, 4)); break;
            case 1: vecCopy(A(effectWork, 0x1C), A(work, 0x1C)); break;
            }
        } else vecCopy(A(effectWork, 0x1C), A(work, 0x1C));
        vecCopy(A(effectWork, 0x54), A(effectWork, 0x1C));
        if ((W(P(effectWork, 0x68), 0x10) & 15) != 3 && H(effectWork, 0) >= H(P(effectWork, 0x68), 0x8A) && H(effectWork, 0) < H(P(effectWork, 0x68), 0x8C)) {
            F(effectWork, 0x1C) += F(P(effectWork, 0x68), 0x38);
            F(effectWork, 0x20) += F(P(effectWork, 0x68), 0x3C);
            F(effectWork, 0x24) += F(P(effectWork, 0x68), 0x40);
        }
        if (H(P(effectWork, 0x68), 0x84) == H(P(effectWork, 0x68), 0x86) ||
            (H(effectWork, 0) < H(P(effectWork, 0x68), 0x86) && H(effectWork, 0) >= H(P(effectWork, 0x68), 0x84))) {
            W(work, 0x28) += (s32)(182.04445f * F(P(effectWork, 0x68), 0x44));
            W(work, 0x2C) += (s32)(182.04445f * F(P(effectWork, 0x68), 0x48));
            W(work, 0x30) += (s32)(182.04445f * F(P(effectWork, 0x68), 0x4C));
        }
        if (H(effectWork, 0x18) > 0 && H(effectWork, 0) >= H(P(effectWork, 0x68), 0x5C)) {
            F(work, 0x34) += F(P(effectWork, 0x68), 0x50);
            F(work, 0x38) += F(P(effectWork, 0x68), 0x54);
            F(work, 0x3C) += F(P(effectWork, 0x68), 0x58);
            H(effectWork, 0x18)--;
        }
        if (H(effectWork, 0x1A) > 0 && H(effectWork, 0) >= H(P(effectWork, 0x68), 0x78)) {
            F(work, 0x34) += F(P(effectWork, 0x68), 0x6C);
            F(work, 0x38) += F(P(effectWork, 0x68), 0x70);
            F(work, 0x3C) += F(P(effectWork, 0x68), 0x74);
            H(effectWork, 0x1A)--;
        }
        if (F(work, 0x34) < 0.0f) F(work, 0x34) = 0.0f;
        if (F(work, 0x38) < 0.0f) F(work, 0x38) = 0.0f;
        if (F(work, 0x3C) < 0.0f) F(work, 0x3C) = 0.0f;
        H(effectWork, 0x10) = -1;
        if (P(work, 0xC) != 0 && !(W(P(work, 0x10), 0x3C) & 0x40000000)) {
            F(effectWork, 0x14) += F(P(effectWork, 0x68), 0x80);
            if (F(effectWork, 0x14) >= (f32)W(P(work, 0xC), 4) - 1.0f) {
                if (W(P(effectWork, 0x68), 0x10) & 0x8000000) F(effectWork, 0x14) = (f32)W(P(work, 0xC), 4) - 1.0f;
                else F(effectWork, 0x14) = 0.0f;
            }
        }
        if (H(P(effectWork, 0x68), 0x7C) != 0 || H(P(effectWork, 0x68), 0x7E) != 0) {
            if (W(effectWork, 0x64) != 0 || !(W(P(work, 0x10), 0x3C) & 0x80000000)) {
                if (W(effectWork, 0x64) == 0 && (W(P(effectWork, 0x68), 0x10) & 0x20)) { W(effectWork, 0x64) = 1; W(P(work, 0x10), 0x3C) |= 0x80000000; }
                uvScrollStep[0] = H(P(effectWork, 0x68), 0x7C); uvScrollStep[1] = H(P(effectWork, 0x68), 0x7E);
                modelScrollStripUv(P(effectWork, 0x28), uvScrollStep, 0);
            }
        }
        bEffectOverrideResourceObjectFlags(1, task);
        if ((W(P(effectWork, 0x68), 0x10) & 0x4000000) || P(work, 0) == 0) {
            flags = (W(P(effectWork, 0x68), 0x10) & 0x20000000) != 0;
            if (H(effectWork, 0x10) < 0) H(effectWork, 0x10) = 0;
            spriteDepthLayer = bEffectGetSpriteDepthLayer(W(P(effectWork, 0x68), 0x10));
            spriteDrawObjectQuad(flags, work, H(effectWork, 0x10), P(effectWork, 8), H(P(effectWork, 0x68), 0x88), spriteDepthLayer, F(effectWork, 0xC));
        } else {
            drawStateInitDefault(drawState);
            savedDrawMode = B(work, 0x44);
            bEffectApplyDrawState(drawState, W(P(effectWork, 0x68), 0x10), A(work, 0x44), F(effectWork, 0xC));
            switch (W(work, 0x50)) {
            case 0x19908: case 0x198FC: case 0x199D3: case 0x19D6F:
            case 0x4F5880: case 0x4F58F0: case 0x4F5954: case 0x4F59AC: case 0x4F5A1C: case 0x4F5A79:
                B(work, 0x44) = 0;
                break;
            case 0x1912C: case 0x19578: case 0x19579: case 0x1957A: case 0x1958E: case 0x19643:
            case 0x19783: case 0x19834: case 0x19835: case 0x19866: case 0x19913: case 0x19964:
            case 0x19C31: case 0x19C80: case 0x19C87: case 0x19CED: case 0x16EC73: case 0x16EC88:
                drawState[2] |= 0x800;
                break;
            }
            if (drawStatePush(drawState) != 0) {
                if (W(work, 0x50) >= 0x927C0 && W(work, 0x50) <= 0x92838) { savedPositionY = F(work, 0x20); flags = 1; F(work, 0x20) = savedPositionY + 0.2f; }
                if (H(lbl_80309174, (s32)lbl_80347334 * 32 + 6) == 27 && lbl_80347334 == 4) {
                    if (W(task->unk24, 0x50) == 0x19838) { savedPositionY = F(work, 0x20); flags = 1; F(work, 0x20) = savedPositionY - 0.4f; }
                    if (W(task->unk24, 0x50) == 0x19835) drawSetObjectFlags(0x20004000);
                }
                if (W(P(effectWork, 0x68), 0x10) & 0x8000) bEffectCopyCompanionTextureHandle(P(work, 8));
                texSetTextureListIfNotEmpty(P(work, 8));
                motion = 0;
                mldGetRecordMotion(P(P(work, 0x10), 8), &motion, 1, H(work, 0x16));
                drawTransformedObjectFacing(work, H(effectWork, 0x10), P(effectWork, 8), P(work, 0xC), motion, (W(P(effectWork, 0x68), 0x10) & 0x2000) != 0, F(effectWork, 0x14));
                drawStatePop(0);
                if (flags != 0) F(work, 0x20) = savedPositionY;
            }
            B(work, 0x44) = savedDrawMode;
        }
        bEffectOverrideResourceObjectFlags(0, task);
        H(effectWork, 2)++;
        break;
    case 249: case 250:
        if ((W(P(effectWork, 0x68), 0x10) & 0x8000) && !(W(P(effectWork, 0x68), 0x10) & 0x4000000) && P(work, 0) != 0) W(P(P(work, 8), 0), 8) = W(effectWork, 0x6C);
        if (W(effectWork, 0x64) != 0) W(P(work, 0x10), 0x3C) &= ~0x80000000;
        bFreeMldFileId(W(P(effectWork, 0x68), 8));
        bEffectFreePlacementMatrix(W(P(effectWork, 0x68), 0x10), T(effectWork, 4), H(P(effectWork, 0x68), 0x1E), A(effectWork, 8));
        memFree(effectWork);
        finish(task);
        return;
    }
    H(effectWork, 0)++;
    bEffectCheckRestoreAbort(P(effectWork, 0x68), &STATE(task));
}

/* NON_MATCHING: bEffectActorGeometryOverrideTask - Pause-state switch and work-pointer registers differ after register, dispatch-shape and inline-depth probes; resource swap, wait and restoration paths were reviewed. */
void bEffectActorGeometryOverrideTask(UnkTask *task)
{
    void *work = task->unk24;
    void *effectWork = P(work, 0x4C);
    void *actor = ACTOR(T(effectWork, 0x10));
    switch (STATE(task)) {
    case 0: STATE(task) = 1;
    case 1:
        if (H(effectWork, 0) < H(P(effectWork, 0x14), 0x14)) break;
        STATE(task) = 2;
        B(work, 0x44) = 4;
        P(effectWork, 0xC) = P(T(effectWork, 0x10)->unk24, 8);
        B(effectWork, 2) = B(T(effectWork, 0x10)->unk24, 0x44);
        nodeCloneTree(P(work, 0), A(effectWork, 8));
        nodeSwapOrRestoreChunkLists(P(effectWork, 8), P(actor, 0x154), 0, A(effectWork, 4));
        P(T(effectWork, 0x10)->unk24, 8) = P(work, 8);
        B(T(effectWork, 0x10)->unk24, 0x44) = 4;
    case 2:
        if (lbl_80347394 != 0) {
            if (W(padButtonRepeatStates, 0x78) & 0x20) STATE(task) = 250;
        } else if (bActorTestStatusFlags(B(actor, 0), 0x10) == 0) STATE(task) = 250;
        break;
    case 3:
        if (W(lbl_8030A10C, 0x1CC) & 0x40) { STATE(task) = 1; H(effectWork, 0) = H(P(effectWork, 0x14), 0x14); }
        break;
    case 250:
        P(T(effectWork, 0x10)->unk24, 8) = P(effectWork, 0xC);
        bActorSelectTextureVariant(T(effectWork, 0x10), -1);
        B(T(effectWork, 0x10)->unk24, 0x44) = B(effectWork, 2);
        nodeSwapOrRestoreChunkLists(P(effectWork, 8), P(actor, 0x154), 2, A(effectWork, 4));
        memFree(P(effectWork, 4)); memFree(P(effectWork, 8)); memFree(effectWork);
        finish(task);
        return;
    }
    H(effectWork, 0)++;
    if (H(P(effectWork, 0x14), 6) & 0x2000) {
        switch (STATE(task)) {
        case 2:
            if (bActorIsSelectedForAction(C(actor, 0), T(effectWork, 0x10)) == 0) break;
        default: W(lbl_8030A10C, 0x1CC) |= 0x10; break;
        case 1: break;
        }
        if ((W(lbl_8030A10C, 0x1CC) & 0x80) && !(W(lbl_8030A10C, 0x1CC) & 0x40) && STATE(task) == 1) STATE(task) = 3;
    }
}

/* [V] Three scalar channels are advanced in this order for each component. */
#define ADVANCE_CHANNELS(p, n) \
    F(p, 0x2C + (n)) += F(p, 8 + (n)); \
    F(p, 0x38 + (n)) += F(p, 0x14 + (n)); \
    F(p, 0x44 + (n)) += F(p, 0x20 + (n))
#define CLAMP_CHANNEL(p, value, delta, target) \
    if (F(p, delta) > 0.0f) { \
        if (F(p, value) > F(p, target)) F(p, value) = F(p, target); \
    } else if (F(p, delta) < 0.0f) { \
        if (F(p, value) < F(p, target)) F(p, value) = F(p, target); \
    }

/* NON_MATCHING: bEffectStageLightSequenceTask - Camera phase dispatch and interpolation setup differ after narrow/wide-phase, register and inline-depth probes; zero-duration transitions, final clamps and cancellation were reviewed. */
void bEffectStageLightSequenceTask(UnkTask *task)
{
    void *work = task->unk24;
    void *lightParams, *phaseRequest;
    s16 lightSlotId = H(P(work, 0xF0), 0x24);
    s16 phaseIndex, componentIndex, duration;
    f32 sine, colorOffset;
    switch (STATE(task)) {
    case 0:
        if (H(work, 0) < H(P(work, 0xF0), 0x14)) break;
        if (bSceneControlIsSlotFree(lightSlotId) == 0) {
            W(lbl_80309E5C, 8) |= 0x2000000;
            if (lightSlotId != 0) { STATE(task) = 250; return; }
            if (H(work, 0xE4) == 0) {
                W(work, 0xEC) = bSceneControlGetPauseState(lightSlotId);
                W(work, 0xE8) = 1;
                bSceneControlSetPauseState(lightSlotId, 1);
            }
            bLightSetDefaultDirection(A(work, 0x74));
            lightParams = bSceneControlGetParams(lightSlotId);
            if (H(work, 0xE4) == 0) {
                vecCopy(A(lightParams, 0x3C), A(work, 0x5C));
                vecCopy(A(lightParams, 0x30), A(work, 0x50));
                vecCopy(A(lightParams, 0xC), A(work, 0x68));
            }
            if (H(P(work, 0xF0), 0x1C) != 0 && H(work, 0xE4) == 0) {
                bLightInitVectorRamp(lightParams, A(work, 0x14), A(work, 0x38), A(P(work, 0xF0), 0x4C + H(work, 0xE4) * 12), H(P(work, 0xF0), 0x1C), 0);
                bLightInitVectorRamp(lightParams, A(work, 8), A(work, 0x2C), A(P(work, 0xF0), 0x28 + H(work, 0xE4) * 12), H(P(work, 0xF0), 0x1C), 1);
                bLightInitVectorRamp(lightParams, A(work, 0x20), A(work, 0x44), A(work, 0x74), H(P(work, 0xF0), 0x1C), 2);
            } else {
                F(work, 0x2C) = F(P(work, 0xF0), 0x28 + H(work, 0xE4) * 12);
                F(work, 0x38) = F(P(work, 0xF0), 0x4C + H(work, 0xE4) * 12);
                F(work, 0x44) = F(work, 0x74);
                F(work, 0x30) = F(P(work, 0xF0), 0x2C + H(work, 0xE4) * 12);
                F(work, 0x3C) = F(P(work, 0xF0), 0x50 + H(work, 0xE4) * 12);
                F(work, 0x48) = F(work, 0x78);
                F(work, 0x34) = F(P(work, 0xF0), 0x30 + H(work, 0xE4) * 12);
                F(work, 0x40) = F(P(work, 0xF0), 0x54 + H(work, 0xE4) * 12);
                F(work, 0x4C) = F(work, 0x7C);
            }
        }
        STATE(task) = 2;
        break;
    case 2:
        if (H(work, 0xE4) == 0 && H(work, 0) < H(P(work, 0xF0), 0x14) + H(P(work, 0xF0), 0x1C)) {
            ADVANCE_CHANNELS(work, 0); ADVANCE_CHANNELS(work, 4); ADVANCE_CHANNELS(work, 8);
        }
        phaseIndex = H(work, 0xE4);
        phaseRequest = A(P(work, 0xF0), phaseIndex * 2);
        if (H(work, 0) >= H(phaseRequest, 0x16) + H(phaseRequest, 0x1E)) {
            H(work, 0xE4)++;
            if (H(work, 0xE4) >= H(P(work, 0xF0), 0x9A)) {
                if (W(work, 0xE8) != 0) bSceneControlSetPauseState(lightSlotId, W(work, 0xEC));
                STATE(task) = 250;
            } else STATE(task) = 0;
        } else if (H(work, 0) == H(phaseRequest, 0x16)) {
            lightParams = bSceneControlGetParams(lightSlotId);
            duration = H(A(P(work, 0xF0), H(work, 0xE4) * 2), 0x1E);
            if (duration != 0) {
                if (bSceneControlIsSlotFree(lightSlotId) == 0) {
                    if (H(P(work, 0xF0), 0x9A) == 0 || H(work, 0xE4) == H(P(work, 0xF0), 0x9A) - 1) {
                        bLightInitVectorRamp(lightParams, A(work, 0x14), A(work, 0x38), A(work, 0x5C), H(A(P(work, 0xF0), H(work, 0xE4) * 2), 0x1E), 4);
                        bLightInitVectorRamp(lightParams, A(work, 8), A(work, 0x2C), A(work, 0x50), H(A(P(work, 0xF0), H(work, 0xE4) * 2), 0x1E), 4);
                        bLightInitVectorRamp(lightParams, A(work, 0x20), A(work, 0x44), A(work, 0x68), H(A(P(work, 0xF0), H(work, 0xE4) * 2), 0x1E), 4);
                    } else {
                        bLightInitVectorRamp(lightParams, A(work, 0x14), A(work, 0x38), A(P(work, 0xF0), 0x4C + (H(work, 0xE4) + 1) * 12), H(A(P(work, 0xF0), H(work, 0xE4) * 2), 0x1E), 4);
                        bLightInitVectorRamp(lightParams, A(work, 8), A(work, 0x2C), A(P(work, 0xF0), 0x28 + (H(work, 0xE4) + 1) * 12), H(A(P(work, 0xF0), H(work, 0xE4) * 2), 0x1E), 4);
                        bLightInitVectorRamp(lightParams, A(work, 0x20), A(work, 0x44), A(work, 0x44), H(A(P(work, 0xF0), H(work, 0xE4) * 2), 0x1E), 4);
                    }
                }
            } else {
                H(work, 0xE4)++;
                STATE(task) = H(work, 0xE4) >= H(P(work, 0xF0), 0x9A) ? 250 : 0;
            }
        } else if (H(work, 0) > H(phaseRequest, 0x16)) {
            for (componentIndex = 0; componentIndex < 3; componentIndex++) {
                void *componentWork = A(work, componentIndex * 4);
                ADVANCE_CHANNELS(componentWork, 0);
                if (H(P(work, 0xF0), 0x9A) - 1 == H(work, 0xE4)) {
                    CLAMP_CHANNEL(componentWork, 0x2C, 8, 0x50);
                    CLAMP_CHANNEL(componentWork, 0x38, 0x14, 0x5C);
                    CLAMP_CHANNEL(componentWork, 0x44, 0x20, 0x68);
                }
            }
        }
        W(work, 0x84) = 0;
        B(work, 0x80) = 4;
        H(work, 0x88) = H(P(work, 0xF0), 0x24);
        vecCopy(A(work, 0x38), A(work, 0xBC));
        vecCopy(A(work, 0x2C), A(work, 0xB0));
        vecCopy(A(work, 0x44), A(work, 0x8C));
        duration = H(A(P(work, 0xF0), H(work, 0xE4) * 2), 0x94);
        if (duration == 0 || H(work, 2) % duration == 0) W(work, 0x84) |= 0x40000000;
        phaseRequest = A(P(work, 0xF0), H(work, 0xE4) * 2);
        if (H(work, 0) >= H(phaseRequest, 0x70) && H(work, 0) < H(phaseRequest, 0x76)) {
            sine = njSin((s32)(182.04445f * (f32)(H(phaseRequest, 0x8E) + H(work, 2) * H(phaseRequest, 0x88))));
            colorOffset = F(P(work, 0xF0), 0x7C + H(work, 0xE4) * 4) * sine;
            F(work, 0xBC) += colorOffset; F(work, 0xC0) += colorOffset; F(work, 0xC4) += colorOffset;
            F(work, 0xB0) += colorOffset; F(work, 0xB4) += colorOffset; F(work, 0xB8) += colorOffset;
        }
        bLightApplySceneControl(A(work, 0x80));
        H(work, 2)++;
        break;
    case 249:
        if (W(work, 0xE8) != 0) bSceneControlSetPauseState(lightSlotId, W(work, 0xEC));
    case 250: case 3:
        W(lbl_80309E5C, 8) &= ~0x2000000;
        finish(task);
        return;
    }
    H(work, 0)++;
    bEffectCheckRestoreAbort(P(work, 0xF0), &STATE(task));
}

/* NON_MATCHING: bEffectArrangeActorsInOriginRingTask - Candidate and transform-loop registers differ after narrow/wide-index, register and inline-depth probes; zero/one counts and the original compact-save/fixed-index-restore behavior were reviewed. */
void bEffectArrangeActorsInOriginRingTask(UnkTask *task)
{
    f32 ringPosition[3];
    void *work = task->unk24;
    void *actor = ACTOR(T(work, 4)), *candidateActor;
    UnkTask *targetTask;
    s16 actorCount = 0, actorIndex, savedYawIndex;
    f32 angleStepDegrees;
    ringPosition[0] = bEffectArrangementZeroVector[0]; ringPosition[1] = bEffectArrangementZeroVector[1]; ringPosition[2] = bEffectArrangementZeroVector[2];
    switch (STATE(task)) {
    case 0:
        bRetainMldFileId(1);
        for (actorIndex = 0; actorIndex < 8; actorIndex++) C(work, 9 + actorIndex) = -1;
        for (actorIndex = 0; actorIndex < 12; actorIndex++) {
            if (lbl_80309E24[actorIndex] != 0) {
                candidateActor = ACTOR(lbl_80309E24[actorIndex]);
                if (W(P(work, 0xA4), 0x14) & 0x40000000) {
                    if (isOnOpposingSide(B(candidateActor, 0), T(work, 4)) != 0) C(work, 9 + actorCount++) = B(candidateActor, 0);
                } else {
                    if (isOnOpposingSide(B(candidateActor, 0), T(work, 4)) == 0 && !(W(P(candidateActor, 0xDC), H(candidateActor, 0xE4) * 24 + 8) & 0x1000000)) C(work, 9 + actorCount++) = B(candidateActor, 0);
                }
            }
            if (actorCount >= 8) break;
        }
        C(work, 8) = actorCount;
        STATE(task) = 1;
        break;
    case 1:
        if (H(work, 0) < H(P(work, 0xA4), 0x18)) break;
        if (!(W(P(work, 0xA4), 0x14) & 0x40000000) && (W(P(work, 0xA4), 0x14) & 0x8000000)) angleStepDegrees = 360.0f / (C(work, 8) - 1);
        else angleStepDegrees = 360.0f / C(work, 8);
        savedYawIndex = 0;
        actorCount = 0;
        for (actorIndex = 0; actorIndex < 8; actorIndex++) {
            if (C(work, 9 + actorIndex) < 0) continue;
            targetTask = bActorGetTaskByIdOrDefault(C(work, 9 + actorIndex));
            candidateActor = ACTOR(targetTask);
            vecCopy(A(targetTask->unk24, 0x1C), A(work, 0x14 + actorIndex * 12));
            W(work, 0x80 + savedYawIndex * 4) = W(targetTask->unk24, 0x2C);
            memset(ringPosition, 0, 12);
            if (C(work, 8) > 1) {
                if (!(W(P(work, 0xA4), 0x14) & 0x40000000) && (W(P(work, 0xA4), 0x14) & 0x8000000) && C(candidateActor, 0) == C(actor, 0)) vecCopy(ringPosition, A(targetTask->unk24, 0x1C));
                else {
                    vecCalcRotatedOffset(ringPosition, 0, 0.0f, (f32)actorCount * angleStepDegrees + F(P(work, 0xA4), 0x20), F(P(work, 0xA4), 0x1C));
                    vecCopy(ringPosition, A(targetTask->unk24, 0x1C));
                    actorCount++;
                }
            } else vecCopy(ringPosition, A(targetTask->unk24, 0x1C));
            if (W(P(work, 0xA4), 0x14) & 0x20000000) W(targetTask->unk24, 0x2C) = -(s32)(10430.381f * (f32)atan2(ringPosition[0], -ringPosition[2]));
            else W(targetTask->unk24, 0x2C) = 0;
            W(candidateActor, 0xF0) |= 0x40000000;
            F(candidateActor, 0x164) = 0.0f;
            savedYawIndex++;
        }
        STATE(task) = 2;
    case 2:
        if (H(work, 0) != H(P(work, 0xA4), 0x1A)) break;
        for (actorIndex = 0; actorIndex < 8; actorIndex++) {
            if (C(work, 9 + actorIndex) < 0) continue;
            targetTask = bActorGetTaskByIdOrDefault(C(work, 9 + actorIndex));
            candidateActor = ACTOR(targetTask);
            vecCopy(A(work, 0x14 + actorIndex * 12), A(targetTask->unk24, 0x1C));
            W(targetTask->unk24, 0x2C) = W(work, 0x80 + actorIndex * 4);
            W(candidateActor, 0xF0) &= ~0x40000000;
        }
        STATE(task) = 250;
        break;
    case 249: case 250:
        bFreeMldFileId(1);
        finish(task);
        return;
    }
    H(work, 0)++;
    bEffectCheckRestoreAbort(P(work, 0xA4), &STATE(task));
}

void bEffectActorNodeTransparencyTask(UnkTask *task)
{
    bEffectActorNodeTransparencyWork *work = task->unk24;
    void *modelNode = A(P(ACTOR(work->owner), 0x154), H(work->request, 0x18) * 0x34);
    switch (STATE(task)) {
    case 0:
        work->diffuseColorCount = nodeAccessMaterialColors(modelNode, 0, 0, 0);
        work->ambientColorCount += nodeAccessMaterialColors(modelNode, 0, 1, 0);
        if (work->diffuseColorCount + work->ambientColorCount == 0) { STATE(task) = 250; return; }
        memAllocFilled(&work->savedColors, (work->diffuseColorCount + work->ambientColorCount) * 4, 0);
        nodeAccessMaterialColors(modelNode, work->savedColors, 0, 0);
        nodeAccessMaterialColors(modelNode, A(work->savedColors, work->diffuseColorCount * 4), 1, 0);
        STATE(task) = 1;
        break;
    case 1:
        if (work->frame < H(work->request, 0x14)) break;
        nodeModifyStripFlags(modelNode, 0x800, 0);
        nodeReplaceMaterialColors(modelNode, -256, 0, 1, 0, 0);
        nodeReplaceMaterialColors(modelNode, -256, 0, 1, 1, 0);
        STATE(task) = 2;
        break;
    case 2:
        if (work->frame < H(work->request, 0x16)) break;
        nodeAccessMaterialColors(modelNode, work->savedColors, 0, 1);
        nodeAccessMaterialColors(modelNode, A(work->savedColors, work->diffuseColorCount * 4), 1, 1);
        STATE(task) = 250;
        break;
    case 249:
        nodeAccessMaterialColors(modelNode, work->savedColors, 0, 1);
        nodeAccessMaterialColors(modelNode, A(work->savedColors, work->diffuseColorCount * 4), 1, 1);
    case 250:
        if (work->savedColors != 0) memFree(work->savedColors);
        finish(task);
        return;
    }
    work->frame++;
    bEffectCheckRestoreAbort(work->request, &STATE(task));
}

/* [V] Both assigned vectors are zero-filled, with no string literals. */
const f32 bEffectArrangementZeroVector[3] = {0.0f, 0.0f, 0.0f};
const f32 bCameraOrbitZeroVector[3] = {0.0f, 0.0f, 0.0f};
