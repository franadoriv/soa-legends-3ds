#include "game/battle/b_effect_tasks.h"

__declspec(section ".sdata2") extern const f32 bEffectParticleFullTurnDegrees[1];
__declspec(section ".sdata2") extern const f32 bEffectScaleBounceTimeStep[2];

/* [V] Offset access widths follow the reference, including signed byte IDs,
 * halfword counters and separate task state/flags bytes. */
#define A(p, n) ((u8 *)(p) + (n))
#define B(p, n) (*(u8 *)A(p, n))
#define C(p, n) (*(s8 *)A(p, n))
#define H(p, n) (*(s16 *)A(p, n))
#define UH(p, n) (*(u16 *)A(p, n))
#define W(p, n) (*(u32 *)A(p, n))
#define F(p, n) (*(f32 *)A(p, n))
#define P(p, n) (*(void **)A(p, n))
#define T(p, n) (*(UnkTask **)A(p, n))
#define STATE(t) ((t)->unk19[0])
#define ACTOR(t) P((t)->unk24, 0x4C)

extern u8 lbl_8030A10C[];
extern UnkTask *lbl_80309E24[];
extern UnkTask *lbl_80347394;
extern u32 lbl_803472F4;
extern s16 lbl_80347378;
extern s32 rand(void);
extern s32 fn_800154BC(UnkTask *);
extern s32 bActorAreaContainsId(UnkTask *, s16, s16, s16, s16, s16, f32);
extern s32 isOnOpposingSide(u8, UnkTask *);
extern s32 bActorIsTargetId(u8, UnkTask *);
extern s32 bEffectCheckRestoreAbort(void *, u8 *);
extern s16 bSoundGetSequenceId(s16);
extern u32 sndPlaySequence(s32, s8, s8);
extern void sndStopHandle(u32);
extern void sndSetHandleVolume(u32, s32);
extern s32 sndIsHandleActive(u32);
extern UnkTask *bActorGetTargetTask(UnkTask *);
extern s32 bActorIsActionMotionAtStart(UnkTask *, s16, s16);
extern s8 bActorModelFileNameToPartyIndex(void *);
extern void memFree(void *);
extern void memAllocFilled(void *, s32, s32);
extern void bRetainMldFileId(s32);
extern s32 bFreeMldFileId(s32);
extern void bEffectCreatePlacementMatrix(s32, UnkTask *, s16, void *);
extern void bEffectFreePlacementMatrix(s32, UnkTask *, s16, void *);
extern void vecCalcRotatedOffset(void *, s32, f32, f32, f32);
extern void taskLocalToWorldPoint(const void *, void *, UnkTask *);
extern void transformPointByMatrix(const void *, void *, void *);
extern f32 njSin(s32);
extern void drawStateInitDefault(void *);
extern s32 drawStatePush(void *);
extern void fn_80299040(void *);
extern void texSelectIndexClamped(void *, s16);
extern void drawQueueBeginPrimitiveList(void);
extern void fn_80296EEC(s32, s32, s32);
extern void fn_80296B60(s16, u32, s32);
extern void fn_80296918(void *, s16, f32, f32);
extern void fn_80296B34(void);
extern void fn_802A8F40(s32);
extern void drawQueueTryInsertDisplayList(s32, f32);
extern void drawStatePop(s32);
extern void fn_80017778(void);
extern void bActorGetOriginalActionKey(UnkTask *, void *, void *);
extern void *fn_801E1C7C(u32);
extern s32 bAddGetMotMat(void *, void *, s32, u8);
extern void vecCopy(const void *, void *);
extern void vecCalcWedgeEdgeXZ(void *, f32);
extern s32 bActorGridContainsPosition(void *);
extern s8 bActorGridCollectTriangleIds(void *, void *, void *, s8 *);
extern void bActorStartTargetHitReaction(UnkTask *);
extern void bActorApplyActionWithTemporaryKey(UnkTask *, s16, s16, s32);
extern void drawLineColored(void *, void *, void *, void *);
extern void bActorFlushPendingActionCompletion(void *);
extern void bDelGetMotMatByNodeIndex(void *, void *, u16);
extern s32 texEnsureScreenCapture(s32);
extern void mldGetRecordMotion(void *, void *, s32, s16);
extern void drawModelOrTexturedQuad(void *);
extern void bEnqueueDrawCallback(void (*)(void *), void *, s32);
extern void texReleaseScreenCapture(void);
extern void bActorLocalToNodeWorldPoint(const void *, void *, UnkTask *);
extern void bActorLocalToNodeWorldPointXZ(const void *, void *, UnkTask *);
extern void calcArcPointBetweenPoints(void *, void *, void *, f32, f32);
extern s32 drawGetPrimitiveFlags(void);
extern void drawSetPrimitiveFlags(s32);
extern s16 animLookupFrameIndex(s16, void *, s16, s16);
extern s8 bEffectGetSpriteDepthLayer(u32);
extern void spriteDrawObjectQuad(s32, void *, s16, void *, s16, s8, f32);
extern void bActorRestoreStatusPanel(u8, s16);
extern void bActorSetStatusPanelVisibility(u8, s32);
extern void bActorRequestStatusPanelFade(s8, s16, s16, s32);
extern void bActorSetPartyBusyMask(void);
extern void bActorApplyPendingStatusPanelFeedback(UnkTask *, s32, s16);
extern void bActorClearPartyBusyMask(void);
extern s16 bStatusPanelGetAnimationState(s8);
extern void bActorSetStatusPanelDisplayMode(u8, s32);
extern void copyAngles(const void *, void *);
extern void vecBetweenPoints(const void *, const void *, void *);
extern void vecAddAssign(const void *, void *);
extern u16 oscillatorCountSettleSteps(void *);
extern void oscillatorSampleDampedDisplacement(void *, s16, f32 *);
extern s8 bActorCollectOpponentsInGridArea(UnkTask *, s16 *, s8, s8, void *, s32);
extern UnkTask *bActorGetTaskByIdOrDefault(s8);
extern s32 bActorPlayMotionByAction(UnkTask *, s16, s16);

__declspec(section ".rodata") extern const f32 bEffectMatrixBindDebugOrigin[4];

static inline void finish(UnkTask *task)
{
    task->unk18 |= 0x40;
    W(lbl_8030A10C, 0x1C4)--;
}

/* NON_MATCHING: bEffectRangeFadeTask - Candidate loop registers and switch layout differ after register-qualifier and wide-counter probes; persistent candidate state and both fade paths were reviewed. */
void bEffectRangeFadeTask(UnkTask *task)
{
    void *rangeFadeWork = task->unk24;
    void *ownerActor = ACTOR(T(rangeFadeWork, 4));
    void *candidateActor;
    s16 targetCount = 0, actorSlot, targetIndex;
    s32 acceptTarget = 0;
    f32 alphaStep = 0.0f;
    switch (STATE(task)) {
    case 0:
        for (actorSlot = 0; actorSlot < 12; actorSlot++) {
            if (lbl_80309E24[actorSlot] == 0 || fn_800154BC(lbl_80309E24[actorSlot]) != 0) continue;
            candidateActor = ACTOR(lbl_80309E24[actorSlot]);
            switch (UH(P(rangeFadeWork, 0x20), 0x1C)) {
            case 0:
                acceptTarget = bActorAreaContainsId(T(rangeFadeWork, 4), C(candidateActor, 0), H(P(rangeFadeWork, 0x20), 0x1E), 0, 0, 0, 0.0f);
                break;
            case 1:
                acceptTarget = bActorAreaContainsId(T(rangeFadeWork, 4), C(candidateActor, 0), 0, 0, 0, 3, F(P(rangeFadeWork, 0x20), 0x24));
                break;
            }
            if (acceptTarget != 0) {
                if (W(P(rangeFadeWork, 0x20), 0x10) & 0x10000000) acceptTarget = 0;
            } else {
                if (W(P(rangeFadeWork, 0x20), 0x10) & 0x10000000) acceptTarget = 1;
            }
            if (acceptTarget != 0) {
                if (!(W(P(rangeFadeWork, 0x20), 0x10) & 0x80000000) && isOnOpposingSide(B(candidateActor, 0), T(rangeFadeWork, 4)) == 0) acceptTarget = 0;
                if (!(W(P(rangeFadeWork, 0x20), 0x10) & 0x40000000) && isOnOpposingSide(B(candidateActor, 0), T(rangeFadeWork, 4)) != 0) acceptTarget = 0;
            }
            if (C(candidateActor, 0) == C(ownerActor, 0)) acceptTarget = 0;
            if (acceptTarget != 0) C(rangeFadeWork, 0x10 + targetCount++) = B(candidateActor, 0);
        }
        C(rangeFadeWork, 0x1D) = targetCount;
        STATE(task) = 1;
    case 1:
        if (UH(rangeFadeWork, 0) >= H(P(rangeFadeWork, 0x20), 0x18) && H(P(rangeFadeWork, 0x20), 0x1A) != 0) {
            if (UH(rangeFadeWork, 0) == H(P(rangeFadeWork, 0x20), 0x18)) F(rangeFadeWork, 8) = 1.0f / H(P(rangeFadeWork, 0x20), 0x1A);
            if (UH(rangeFadeWork, 0) < H(P(rangeFadeWork, 0x20), 0x18) + H(P(rangeFadeWork, 0x20), 0x1A)) alphaStep = F(rangeFadeWork, 8);
        } else if (UH(rangeFadeWork, 0) >= H(P(rangeFadeWork, 0x20), 0x14) && H(P(rangeFadeWork, 0x20), 0x16) != 0) {
            if (UH(rangeFadeWork, 0) == H(P(rangeFadeWork, 0x20), 0x14)) F(rangeFadeWork, 0xC) = -1.0f / H(P(rangeFadeWork, 0x20), 0x16);
            if (UH(rangeFadeWork, 0) < H(P(rangeFadeWork, 0x20), 0x14) + H(P(rangeFadeWork, 0x20), 0x16)) alphaStep = F(rangeFadeWork, 0xC);
        }
        if (UH(rangeFadeWork, 0) >= H(P(rangeFadeWork, 0x20), 0x14) + H(P(rangeFadeWork, 0x20), 0x16) &&
            UH(rangeFadeWork, 0) >= H(P(rangeFadeWork, 0x20), 0x18) + H(P(rangeFadeWork, 0x20), 0x1A)) {
            STATE(task) = 250;
            for (actorSlot = 0; actorSlot < 12; actorSlot++) {
                if (lbl_80309E24[actorSlot] == 0 || fn_800154BC(lbl_80309E24[actorSlot]) != 0) continue;
                candidateActor = ACTOR(lbl_80309E24[actorSlot]);
                for (targetIndex = 0; targetIndex < C(rangeFadeWork, 0x1D); targetIndex++) if (C(rangeFadeWork, 0x10 + targetIndex) == C(candidateActor, 0)) W(candidateActor, 0xF0) &= ~0x80000000;
            }
        }
        if (alphaStep != 0.0f) {
            for (actorSlot = 0; actorSlot < 12; actorSlot++) {
                if (lbl_80309E24[actorSlot] == 0 || fn_800154BC(lbl_80309E24[actorSlot]) != 0) continue;
                candidateActor = ACTOR(lbl_80309E24[actorSlot]);
                if (F(candidateActor, 0x164) > 0.0f) F(candidateActor, 0x164) = 0.0f;
                for (targetIndex = 0; targetIndex < C(rangeFadeWork, 0x1D); targetIndex++) {
                    if (C(rangeFadeWork, 0x10 + targetIndex) == C(candidateActor, 0)) {
                        F(candidateActor, 0x164) += alphaStep;
                        W(candidateActor, 0xF0) |= 0x80000000;
                    }
                }
                if (F(candidateActor, 0x164) <= -1.0f) F(candidateActor, 0x164) = -1.0f;
                else if (F(candidateActor, 0x164) > 0.0f) F(candidateActor, 0x164) = 0.0f;
            }
        }
        break;
    case 249: case 250:
        finish(task);
        return;
    }
    UH(rangeFadeWork, 0)++;
    bEffectCheckRestoreAbort(P(rangeFadeWork, 0x20), &STATE(task));
}

/* NON_MATCHING: bEffectSoundSequenceTask - Sound selector temporaries and switch layout differ after local-order and register probes; the original empty-choice uninitialized read is preserved. */
void bEffectSoundSequenceTask(UnkTask *task)
{
    void *soundWork = task->unk24;
    void *ownerActor = ACTOR(T(soundWork, 8));
    s16 sequenceChoices[3];
    s16 sequenceChoiceCount = 0, choiceIndex;
    s16 sequenceId;
    UnkTask *targetTask;
    switch (STATE(task)) {
    case 0:
        if (H(P(soundWork, 0xC), 0x18) == 1) { STATE(task) = 250; return; }
        STATE(task) = 1;
        if (H(P(soundWork, 0xC), 0x1E) == 0) H(P(soundWork, 0xC), 0x1E) = H(lbl_8030A10C, 0x70);
    case 1:
        if (UH(soundWork, 0) != H(P(soundWork, 0xC), 0x1A)) break;
        sequenceId = bSoundGetSequenceId(H(P(soundWork, 0xC), 0x20));
        switch (H(P(soundWork, 0xC), 0x18)) {
        case 6:
            if (H(P(soundWork, 0xC), 0x20) != 0) sequenceChoices[sequenceChoiceCount++] = bSoundGetSequenceId(H(P(soundWork, 0xC), 0x20));
            if (H(P(soundWork, 0xC), 0x24) != 0) sequenceChoices[sequenceChoiceCount++] = bSoundGetSequenceId(H(P(soundWork, 0xC), 0x24));
            if (H(P(soundWork, 0xC), 0x26) != 0) sequenceChoices[sequenceChoiceCount++] = bSoundGetSequenceId(H(P(soundWork, 0xC), 0x26));
            choiceIndex = sequenceChoiceCount != 0 ? rand() % sequenceChoiceCount : 0;
            /* [V] The zero-sequenceChoiceCount path also reads sequenceChoices[0] in the original. */
            W(soundWork, 4) = sndPlaySequence(H(P(soundWork, 0xC), 0x22), H(P(soundWork, 0xC), 0x1E), sequenceChoices[choiceIndex]);
            break;
        case 4: case 5: break;
        default:
            W(soundWork, 4) = sndPlaySequence(H(P(soundWork, 0xC), 0x22), H(P(soundWork, 0xC), 0x1E), sequenceId);
            break;
        }
        STATE(task) = 2;
        break;
    case 2:
        switch (H(P(soundWork, 0xC), 0x18)) {
        case 2:
            if (W(ownerActor, 0xEC) & 0x20000) { sndStopHandle(W(soundWork, 4)); STATE(task) = 250; }
            break;
        case 3:
            if (W(ownerActor, 0xF0) & 0x200000) { W(ownerActor, 0xF0) &= ~0x200000; sndStopHandle(W(soundWork, 4)); STATE(task) = 250; }
            break;
        case 5:
            if (W(ownerActor, 0xF0) & 0x100000) {
                sequenceId = bSoundGetSequenceId(H(P(soundWork, 0xC), 0x20));
                W(ownerActor, 0xF0) &= ~0x100000;
                W(soundWork, 4) = sndPlaySequence(H(P(soundWork, 0xC), 0x22), H(P(soundWork, 0xC), 0x1E), sequenceId);
                STATE(task) = 250;
            }
            break;
        case 4:
            targetTask = bActorGetTargetTask(T(soundWork, 8));
            if (bActorIsActionMotionAtStart(targetTask, 11, -1) != 0 || bActorIsActionMotionAtStart(targetTask, 32, -1) != 0) {
                sequenceId = bSoundGetSequenceId(H(P(soundWork, 0xC), 0x20));
                W(soundWork, 4) = sndPlaySequence(H(P(soundWork, 0xC), 0x22), H(P(soundWork, 0xC), 0x1E), sequenceId);
                STATE(task) = 250;
            }
            if (UH(soundWork, 0) >= H(P(soundWork, 0xC), 0x1C)) STATE(task) = 250;
            break;
        default: STATE(task) = 250; break;
        }
        if (W(soundWork, 4) != 0 && (W(ownerActor, 0xEC) & 0x100000)) sndSetHandleVolume(W(soundWork, 4), -32);
        if (STATE(task) == 250 && W(soundWork, 4) != 0 && (W(P(soundWork, 0xC), 0x10) & 0x8000)) {
            W(lbl_8030A10C, 0x6C) |= 0x200;
            STATE(task) = 3;
        }
        break;
    case 3:
        if (sndIsHandleActive(W(soundWork, 4)) != 0) { W(lbl_8030A10C, 0x6C) |= 0x200; break; }
        STATE(task) = 250;
    case 249:
        if (W(soundWork, 4) != 0) sndStopHandle(W(soundWork, 4));
    case 250:
        finish(task);
        return;
    }
    UH(soundWork, 0)++;
    if ((W(ownerActor, 0xEC) & 0x100) && bActorModelFileNameToPartyIndex(A(P(T(soundWork, 8)->unk24, 0x10), 0xC)) < 0) STATE(task) = 250;
    bEffectCheckRestoreAbort(P(soundWork, 0xC), &STATE(task));
}

void bEffectNoOpTask(UnkTask *task)
{
    finish(task);
}

void bEffectFreeAuxWorkTask(UnkTask *task)
{
    memFree(ACTOR(task));
    finish(task);
}

/* [V] An explicit one-element pool keeps 360 before the random scale. A scalar
 * declaration makes MWCC also emit a duplicate implicit constant. */
__declspec(section ".sdata2") const f32 bEffectParticleFullTurnDegrees[1] = {360.0f};

/* NON_MATCHING: bEffectParticleFieldTask - Particle-loop indexing and random conversion scheduling differ after counter-width, local-order and register probes; allocation, drawing and cleanup paths were reviewed. */
void bEffectParticleFieldTask(UnkTask *task)
{
    void *resourceWork = task->unk24;
    void *particleFieldWork = P(resourceWork, 0x4C);
    f32 spawnOffset[3];
    u32 drawState[10];
    s16 particleIndex;
    f32 spawnRadius, azimuthDegrees;
    u32 particleColor;
    switch (STATE(task)) {
    case 0:
        memAllocFilled(A(particleFieldWork, 0x20), H(P(particleFieldWork, 0x2C), 0x12E) * 12, 0);
        if (F(P(particleFieldWork, 0x2C), 0x154) != 0.0f) memAllocFilled(A(particleFieldWork, 0x24), H(P(particleFieldWork, 0x2C), 0x12E) * 4, 0);
        bRetainMldFileId(W(P(particleFieldWork, 0x2C), 8));
        bEffectCreatePlacementMatrix(W(P(particleFieldWork, 0x2C), 0x10), T(particleFieldWork, 4), H(P(particleFieldWork, 0x2C), 0x28), A(particleFieldWork, 8));
        STATE(task) = 1;
        break;
    case 1:
        if (H(particleFieldWork, 0) < H(P(particleFieldWork, 0x2C), 0x14)) break;
        STATE(task) = 2;
        if (H(P(particleFieldWork, 0x2C), 0x144) == 0 || H(P(particleFieldWork, 0x2C), 0x144) > 255) H(P(particleFieldWork, 0x2C), 0x144) = 255;
        B(particleFieldWork, 0xC) = H(P(particleFieldWork, 0x2C), 0x144);
        B(particleFieldWork, 0xD) = B(particleFieldWork, 0xC) / H(P(particleFieldWork, 0x2C), 0x18);
        if (H(P(particleFieldWork, 0x2C), 0x1A) != 0) {
            B(particleFieldWork, 0xE) = B(particleFieldWork, 0xC) / H(P(particleFieldWork, 0x2C), 0x1A);
            B(particleFieldWork, 0xC) = 0;
        }
        F(particleFieldWork, 0x28) = F(P(particleFieldWork, 0x2C), 0x1C);
        break;
    case 2:
        for (particleIndex = 0; particleIndex < H(P(particleFieldWork, 0x2C), 0x12E); particleIndex++) {
            spawnRadius = F(P(particleFieldWork, 0x2C), 0x130) * (0.000030517578125f * (f32)rand());
            azimuthDegrees = bEffectParticleFullTurnDegrees[0] * (0.000030517578125f * (f32)rand());
            vecCalcRotatedOffset(spawnOffset, 0, 0.0f, azimuthDegrees, spawnRadius);
            F(P(particleFieldWork, 0x20), particleIndex * 12) = spawnOffset[0] + F(P(particleFieldWork, 0x2C), 0x148);
            /* [V] Parameter pointer is captured before rand, as in the reference. */
            {
                void *parameters = P(particleFieldWork, 0x2C);
                f32 randomFraction = 0.000030517578125f * (f32)rand();
                F(P(particleFieldWork, 0x20), particleIndex * 12 + 4) = F(parameters, 0x138) * randomFraction + F(parameters, 0x134);
            }
            F(P(particleFieldWork, 0x20), particleIndex * 12 + 8) = spawnOffset[2] + F(P(particleFieldWork, 0x2C), 0x150);
            F(P(particleFieldWork, 0x24), particleIndex * 4) = bEffectParticleFullTurnDegrees[0] * (0.000030517578125f * (f32)rand());
            spawnOffset[0] = F(P(particleFieldWork, 0x20), particleIndex * 12);
            spawnOffset[1] = F(P(particleFieldWork, 0x20), particleIndex * 12 + 4);
            spawnOffset[2] = F(P(particleFieldWork, 0x20), particleIndex * 12 + 8);
            if (P(particleFieldWork, 8) == 0) {
                if ((W(P(particleFieldWork, 0x2C), 0x10) & 15) != 0) continue;
                taskLocalToWorldPoint(spawnOffset, A(resourceWork, 0x1C), T(particleFieldWork, 4));
            } else {
                transformPointByMatrix(spawnOffset, A(resourceWork, 0x1C), P(particleFieldWork, 8));
            }
            F(P(particleFieldWork, 0x20), particleIndex * 12) = F(resourceWork, 0x1C);
            F(P(particleFieldWork, 0x20), particleIndex * 12 + 4) = F(resourceWork, 0x20);
            F(P(particleFieldWork, 0x20), particleIndex * 12 + 8) = F(resourceWork, 0x24);
        }
        STATE(task) = 3;
    case 3:
        if (H(P(particleFieldWork, 0x2C), 0x16) >= 0 && H(particleFieldWork, 0) >= H(P(particleFieldWork, 0x2C), 0x16)) { STATE(task) = 250; break; }
        if (H(particleFieldWork, 0) >= H(P(particleFieldWork, 0x2C), 0x16) - H(P(particleFieldWork, 0x2C), 0x18)) {
            if (B(particleFieldWork, 0xC) >= B(particleFieldWork, 0xD)) B(particleFieldWork, 0xC) -= B(particleFieldWork, 0xD);
            else { B(particleFieldWork, 0xC) = 0; STATE(task) = 250; }
        }
        if (H(particleFieldWork, 0) < H(P(particleFieldWork, 0x2C), 0x14) + H(P(particleFieldWork, 0x2C), 0x1A)) {
            if (B(particleFieldWork, 0xC) + B(particleFieldWork, 0xE) < H(P(particleFieldWork, 0x2C), 0x144)) B(particleFieldWork, 0xC) += B(particleFieldWork, 0xE);
            else B(particleFieldWork, 0xC) = H(P(particleFieldWork, 0x2C), 0x144);
        }
        F(particleFieldWork, 0x28) += F(P(particleFieldWork, 0x2C), 0x24);
        if (F(particleFieldWork, 0x28) >= F(P(particleFieldWork, 0x2C), 0x20)) F(particleFieldWork, 0x28) = F(P(particleFieldWork, 0x2C), 0x20);
        if (F(P(particleFieldWork, 0x2C), 0x154) != 0.0f) {
            for (particleIndex = 0; particleIndex < H(P(particleFieldWork, 0x2C), 0x12E); particleIndex++) {
                f32 driftSine = njSin((s32)(182.04445f * F(P(particleFieldWork, 0x24), particleIndex * 4)));
                F(P(particleFieldWork, 0x20), particleIndex * 12) += F(P(particleFieldWork, 0x2C), 0x154) * driftSine;
                F(P(particleFieldWork, 0x24), particleIndex * 4) += F(P(particleFieldWork, 0x2C), 0x158);
                if (F(P(particleFieldWork, 0x24), particleIndex * 4) > bEffectParticleFullTurnDegrees[0]) F(P(particleFieldWork, 0x24), particleIndex * 4) = 0.0f;
            }
        }
        drawStateInitDefault(drawState);
        if (W(P(particleFieldWork, 0x2C), 0x10) & 0x20000000) { drawState[7] = 8; drawState[8] = 10; }
        if (drawStatePush(drawState) == 0) break;
        H(particleFieldWork, 0x1C)++;
        particleColor = 0xFFFFFF00 | B(particleFieldWork, 0xC);
        if ((u32)H(particleFieldWork, 0x1C) >= W(P(resourceWork, 8), 4)) H(particleFieldWork, 0x1C) = 0;
        fn_80299040(P(resourceWork, 8));
        texSelectIndexClamped(P(resourceWork, 8), H(particleFieldWork, 0x1C));
        drawQueueBeginPrimitiveList();
        fn_80296EEC(1, 3, 0);
        fn_80296B60(H(particleFieldWork, 0x1C), particleColor, 1);
        fn_80296918(P(particleFieldWork, 0x20), H(P(particleFieldWork, 0x2C), 0x12E), 0.01f + F(particleFieldWork, 0x28), F(particleFieldWork, 0x28));
        fn_80296B34();
        fn_80296EEC(1, 3, 1);
        fn_802A8F40(1);
        drawQueueTryInsertDisplayList(7, 100.0f);
        fn_802A8F40(0);
        drawStatePop(0);
        break;
    case 249: case 250:
        memFree(P(particleFieldWork, 0x20));
        if (P(particleFieldWork, 0x24) != 0) memFree(P(particleFieldWork, 0x24));
        bEffectFreePlacementMatrix(W(P(particleFieldWork, 0x2C), 0x10), T(particleFieldWork, 4), H(P(particleFieldWork, 0x2C), 0x28), A(particleFieldWork, 8));
        bFreeMldFileId(W(P(particleFieldWork, 0x2C), 8));
        memFree(particleFieldWork);
        finish(task);
        return;
    }
    H(particleFieldWork, 0)++;
    bEffectCheckRestoreAbort(P(particleFieldWork, 0x2C), &STATE(task));
}

/* NON_MATCHING: bEffectExpandingWedgeHitTask - Triangle stack slots and loop registers differ after local-order, wide-loop and inline-depth probes; hit filtering and pause/cleanup paths were reviewed. */
void bEffectExpandingWedgeHitTask(UnkTask *task)
{
    void *wedgeWork = task->unk24;
    void *ownerActor = ACTOR(T(wedgeWork, 4));
    s32 actionMode = 0;
    s16 insideGridPointCount, index;
    s8 hitCount, hitActorIds[16];
    f32 wedgeEdges[2][3], wedgeOrigin[3], centerLocal[3], centerWorld[3];
    u8 startColor[4], endColor[4];
    if (W(P(wedgeWork, 0x44), 0x10) & 0x400) actionMode = 1;
    switch (STATE(task)) {
    case 0:
        W(ownerActor, 0xEC) |= 0x80000;
        W(ownerActor, 0xEC) |= 0x40000;
        fn_80017778();
        bActorGetOriginalActionKey(T(wedgeWork, 4), A(wedgeWork, 0x1A), A(wedgeWork, 0x1C));
        STATE(task) = 1;
    case 1:
        if (UH(wedgeWork, 0) < H(P(wedgeWork, 0x44), 0x14)) break;
        STATE(task) = 2;
        switch (W(P(wedgeWork, 0x44), 0x10) & 15) {
        case 2:
            P(wedgeWork, 8) = fn_801E1C7C(0x40);
            bAddGetMotMat(P(wedgeWork, 8), P(ownerActor, 0x154), (u16)H(P(wedgeWork, 0x44), 0x18), 0);
            break;
        }
        vecCopy(A(P(wedgeWork, 0x44), 0x1C), A(wedgeWork, 0x20));
        vecCopy(A(P(wedgeWork, 0x44), 0x1C), A(wedgeWork, 0x2C));
        vecCalcWedgeEdgeXZ(A(wedgeWork, 0x38), F(P(wedgeWork, 0x44), 0x30));
        break;
    case 2:
        insideGridPointCount = 3;
        for (index = 0; index < 2; index++) {
            if (P(wedgeWork, 8) != 0) {
                transformPointByMatrix(A(wedgeWork, 0x20 + index * 12), wedgeEdges[index], P(wedgeWork, 8));
                transformPointByMatrix(A(P(wedgeWork, 0x44), 0x1C), wedgeOrigin, P(wedgeWork, 8));
            } else {
                taskLocalToWorldPoint(A(wedgeWork, 0x20 + index * 12), wedgeEdges[index], T(wedgeWork, 4));
                taskLocalToWorldPoint(A(P(wedgeWork, 0x44), 0x1C), wedgeOrigin, T(wedgeWork, 4));
            }
            if (bActorGridContainsPosition(wedgeEdges[index]) == 0) insideGridPointCount--;
        }
        vecCopy(A(wedgeWork, 0x20), centerLocal);
        centerLocal[0] = 0.0f;
        if (P(wedgeWork, 8) != 0) transformPointByMatrix(centerLocal, centerWorld, P(wedgeWork, 8));
        else taskLocalToWorldPoint(centerLocal, centerWorld, T(wedgeWork, 4));
        if (bActorGridContainsPosition(centerWorld) == 0) insideGridPointCount--;
        hitCount = bActorGridCollectTriangleIds(wedgeOrigin, wedgeEdges[0], wedgeEdges[1], hitActorIds);
        for (index = 0; index < hitCount; index++) {
            if (hitActorIds[index] < 0) break;
            if (hitActorIds[index] == C(ownerActor, 0) || C(wedgeWork, 0xC + hitActorIds[index]) != 0) continue;
            C(wedgeWork, 0xC + hitActorIds[index]) = 1;
            C(ownerActor, 0x5A) = hitActorIds[index];
            if (bActorIsTargetId((u8)hitActorIds[index], T(wedgeWork, 4)) != 0) {
                if (!(W(P(wedgeWork, 0x44), 0x2C) & 0x4000)) STATE(task) = 250;
                if (W(P(wedgeWork, 0x44), 0x2C) & 0x400) bActorStartTargetHitReaction(T(wedgeWork, 4));
                else {
                    W(ownerActor, 0xEC) |= 0x80;
                    bActorApplyActionWithTemporaryKey(T(wedgeWork, 4), H(wedgeWork, 0x1A), H(wedgeWork, 0x1C), actionMode);
                    W(ownerActor, 0xEC) &= ~0x80;
                }
            } else if ((W(P(wedgeWork, 0x44), 0x2C) & 0x2000) && isOnOpposingSide((u8)hitActorIds[index], T(wedgeWork, 4)) != 0) {
                if (W(P(wedgeWork, 0x44), 0x2C) & 0x400) bActorStartTargetHitReaction(T(wedgeWork, 4));
                else {
                    W(ownerActor, 0xEC) |= 0x80;
                    bActorApplyActionWithTemporaryKey(T(wedgeWork, 4), H(wedgeWork, 0x1A), H(wedgeWork, 0x1C), actionMode);
                    W(ownerActor, 0xEC) &= ~0x80;
                }
            }
            if (W(P(wedgeWork, 0x44), 0x2C) & 0x8000) STATE(task) = 250;
        }
        if ((lbl_80347394 != 0 && (W(lbl_80347394->unk24, 0x3C) & 0x40)) || (lbl_803472F4 & 0x20000000)) {
            startColor[0] = 255; startColor[1] = 255; startColor[2] = 0; startColor[3] = 0;
            endColor[0] = 255; endColor[1] = 255; endColor[2] = 0; endColor[3] = 0;
            drawLineColored(wedgeOrigin, wedgeEdges[0], startColor, endColor);
            drawLineColored(wedgeOrigin, wedgeEdges[1], startColor, endColor);
            drawLineColored(wedgeEdges[0], wedgeEdges[1], startColor, endColor);
        }
        if (UH(wedgeWork, 0) < H(P(wedgeWork, 0x44), 0x16) || H(P(wedgeWork, 0x44), 0x16) == 0) {
            F(wedgeWork, 0x20) += F(wedgeWork, 0x38) * F(P(wedgeWork, 0x44), 0x28);
            F(wedgeWork, 0x28) += F(wedgeWork, 0x40) * F(P(wedgeWork, 0x44), 0x28);
            F(wedgeWork, 0x2C) -= F(wedgeWork, 0x38) * F(P(wedgeWork, 0x44), 0x28);
            F(wedgeWork, 0x34) += F(wedgeWork, 0x40) * F(P(wedgeWork, 0x44), 0x28);
        }
        if (insideGridPointCount <= 0) STATE(task) = 250;
        break;
    case 4:
        if (W(lbl_8030A10C, 0x1CC) & 0x20) { STATE(task) = 1; UH(wedgeWork, 0) = H(P(wedgeWork, 0x44), 0x14); }
        break;
    case 250:
        bActorFlushPendingActionCompletion(ownerActor);
        if (P(wedgeWork, 8) != 0) {
            bDelGetMotMatByNodeIndex(P(wedgeWork, 8), P(ownerActor, 0x154), H(P(wedgeWork, 0x44), 0x18));
            memFree(P(wedgeWork, 8));
        }
        finish(task);
        return;
    }
    UH(wedgeWork, 0)++;
    if (H(P(wedgeWork, 0x44), 6) & 0x2000) {
        if (STATE(task) != 1) W(lbl_8030A10C, 0x1CC) |= 0x10;
        if ((W(lbl_8030A10C, 0x1CC) & 0x80) && !(W(lbl_8030A10C, 0x1CC) & 0x20) && STATE(task) == 1) STATE(task) = 4;
    }
}

/* NON_MATCHING: bEffectScreenCaptureTask - State dispatch and floating scheduling differ after register, inline-depth and helper-definition-order probes; duplicate capability checks and early returns are retained. */
void bEffectScreenCaptureTask(UnkTask *task)
{
    void *captureWork = task->unk24;
    s32 fadeActive;
    switch (STATE(task)) {
    case 0:
        bRetainMldFileId(W(P(captureWork, 0x8C), 8));
        W(captureWork, 0x28) = (s32)(182.04445f * F(P(captureWork, 0x8C), 0x20));
        W(captureWork, 0x2C) = (s32)(182.04445f * F(P(captureWork, 0x8C), 0x24));
        W(captureWork, 0x30) = (s32)(182.04445f * F(P(captureWork, 0x8C), 0x28));
        STATE(task) = 1;
        if (texEnsureScreenCapture(1) == 0 && texEnsureScreenCapture(1) == 0) { STATE(task) = 3; return; }
    case 1:
        if (H(captureWork, 0x50) != H(P(captureWork, 0x8C), 0x14)) break;
        W(lbl_8030A10C, 0x6C) |= 0x40000000;
        mldGetRecordMotion(P(P(captureWork, 0x10), 8), A(captureWork, 0xC), 0, H(captureWork, 0x16));
        F(captureWork, 0x4C) = F(P(captureWork, 0x8C), 0x2C);
        if (texEnsureScreenCapture(1) == 0 && texEnsureScreenCapture(1) == 0) { STATE(task) = 3; return; }
        STATE(task) = 2;
    case 2:
        if (H(captureWork, 0x50) == H(P(captureWork, 0x8C), 0x1C) && H(P(captureWork, 0x8C), 0x1C) != 0) W(lbl_8030A10C, 0x6C) &= ~0x40000000;
        if (H(captureWork, 0x50) >= H(P(captureWork, 0x8C), 0x14)) {
            if (P(captureWork, 0xC) != 0) {
                F(captureWork, 0x4C) += 1.0f;
                if (F(captureWork, 0x4C) >= (f32)W(P(captureWork, 0xC), 4) - 1.0f) {
                    if (W(P(captureWork, 0x8C), 0x10) & 0x8000000) F(captureWork, 0x4C) = (f32)W(P(captureWork, 0xC), 4) - 1.0f;
                    else F(captureWork, 0x4C) = 0.0f;
                }
            }
            P(captureWork, 0x64) = P(captureWork, 0xC);
            mldGetRecordMotion(P(P(captureWork, 0x10), 8), A(captureWork, 0x68), 1, H(captureWork, 0x16));
            P(captureWork, 0x60) = captureWork;
            F(captureWork, 0x6C) = F(captureWork, 0x4C);
            bEnqueueDrawCallback(drawModelOrTexturedQuad, A(captureWork, 0x60), 0);
        }
        if (H(captureWork, 0x50) >= H(P(captureWork, 0x8C), 0x16)) {
            if (H(P(captureWork, 0x8C), 0x1A) == 0) fadeActive = 0;
            else {
                F(captureWork, 0x58) -= 1.0f / H(P(captureWork, 0x8C), 0x1A);
                if (F(captureWork, 0x58) <= -1.0f) { F(captureWork, 0x58) = -1.0f; fadeActive = 0; }
                else fadeActive = 1;
            }
            if (fadeActive == 0) { W(lbl_8030A10C, 0x6C) &= ~0x40000000; STATE(task) = 250; }
            F(captureWork, 0x70) = F(captureWork, 0x58);
        }
        break;
    case 249:
        W(lbl_8030A10C, 0x6C) &= ~0x40000000;
    case 250:
        texReleaseScreenCapture();
    case 3:
        bFreeMldFileId(W(P(captureWork, 0x8C), 8));
        finish(task);
        return;
    }
    H(captureWork, 0x50)++;
    bEffectCheckRestoreAbort(P(captureWork, 0x8C), &STATE(task));
}

s32 bEffectStepFadeIn(f32 *alphaOffset, s16 fadeFrames)
{
    if (fadeFrames == 0) return 0;
    *alphaOffset += 1.0f / fadeFrames;
    if (*alphaOffset >= 0.0f) { *alphaOffset = 0.0f; return 0; }
    return 1;
}

void bEffectInitFadeIn(f32 *alphaOffset, s16 fadeFrames)
{
    if (fadeFrames != 0) *alphaOffset = -1.0f;
    else *alphaOffset = 0.0f;
}

s32 bEffectStepFadeOut(f32 *alphaOffset, s16 fadeFrames)
{
    if (fadeFrames == 0) return 0;
    *alphaOffset -= 1.0f / fadeFrames;
    if (*alphaOffset <= -1.0f) { *alphaOffset = -1.0f; return 0; }
    return 1;
}

void bEffectDriftingSpriteParticleTask(UnkTask *task)
{
    void *spriteWork = task->unk24;
    void *particleWork = P(spriteWork, 0x4C);
    f32 arcStart[3], arcEnd[3];
    f32 baseY = 0.0f, jitterSign, randomFraction;
    s32 spriteFlags, savedPrimitiveFlags;
    s8 depthLayer;
    f32 zeroValue;
    switch (STATE(task)) {
    case 0:
        bRetainMldFileId(W(P(particleWork, 0x40), 8));
        STATE(task) = 1;
        W(task->unk24, 0x50) = W(P(particleWork, 0x40), 8);
        W(task->unk24, 0x54) = -1;
    case 1:
        if (H(particleWork, 0) < H(particleWork, 2)) break;
        if (H(P(particleWork, 0x40), 0x160) == 0 || H(P(particleWork, 0x40), 0x160) > 255) H(P(particleWork, 0x40), 0x160) = 255;
        B(particleWork, 0x2C) = H(P(particleWork, 0x40), 0x160);
        B(particleWork, 0x2E) = B(particleWork, 0x2C) / H(P(particleWork, 0x40), 0x1C);
        if (H(P(particleWork, 0x40), 0x1A) != 0) {
            B(particleWork, 0x2D) = B(particleWork, 0x2C) / H(P(particleWork, 0x40), 0x1A);
            B(particleWork, 0x2C) = 0;
        }
        switch (W(P(particleWork, 0x40), 0x10) & 15) {
        case 1:
            vecCopy(A(P(particleWork, 0x40), 0x164), arcStart);
            vecCopy(A(P(particleWork, 0x40), 0x164), arcEnd);
            break;
        case 0:
            taskLocalToWorldPoint(A(P(particleWork, 0x40), 0x164), arcStart, T(particleWork, 0x24));
            taskLocalToWorldPoint(A(P(particleWork, 0x40), 0x164), arcEnd, T(particleWork, 0x24));
            break;
        case 4:
            bActorLocalToNodeWorldPoint(A(P(particleWork, 0x40), 0x164), arcStart, T(particleWork, 0x24));
            bActorLocalToNodeWorldPoint(A(P(particleWork, 0x40), 0x164), arcEnd, T(particleWork, 0x24));
            break;
        case 5:
            bActorLocalToNodeWorldPointXZ(A(P(particleWork, 0x40), 0x164), arcStart, T(particleWork, 0x24));
            bActorLocalToNodeWorldPointXZ(A(P(particleWork, 0x40), 0x164), arcEnd, T(particleWork, 0x24));
            break;
        }
        /* [V] Modes 2, 3 and 6-15 leave the stack vectors uninitialized. */
        arcStart[2] -= F(particleWork, 8); arcEnd[2] += F(particleWork, 8);
        arcStart[1] += F(particleWork, 0xC); arcEnd[1] += F(particleWork, 0xC);
        calcArcPointBetweenPoints(A(spriteWork, 0x1C), arcStart, arcEnd, F(particleWork, 0x30), F(particleWork, 0x34));
        F(particleWork, 0x34) = bEffectParticleFullTurnDegrees[0] * (0.000030517578125f * (f32)rand());
        F(particleWork, 0x38) = F(P(particleWork, 0x40), 0x2C);
        STATE(task) = 3;
        break;
    case 3:
        if (H(particleWork, 4) >= 0 && H(particleWork, 0) >= H(particleWork, 4)) { STATE(task) = 250; goto advance; }
        if (H(particleWork, 0) >= H(particleWork, 4) - H(P(particleWork, 0x40), 0x1C)) {
            if (B(particleWork, 0x2C) >= B(particleWork, 0x2E)) B(particleWork, 0x2C) -= B(particleWork, 0x2E);
            else { B(particleWork, 0x2C) = 0; STATE(task) = 250; }
        }
        if (H(particleWork, 0) < H(particleWork, 2) + H(P(particleWork, 0x40), 0x1A)) {
            if (B(particleWork, 0x2C) + B(particleWork, 0x2D) < H(P(particleWork, 0x40), 0x160)) B(particleWork, 0x2C) += B(particleWork, 0x2D);
            else B(particleWork, 0x2C) = H(P(particleWork, 0x40), 0x160);
        } else if (H(particleWork, 0) == H(particleWork, 2) + H(P(particleWork, 0x40), 0x1A)) B(particleWork, 0x2C) = H(P(particleWork, 0x40), 0x160);
        F(particleWork, 0x14) += F(particleWork, 0x1C);
        if (F(particleWork, 0x14) >= F(particleWork, 0x18)) F(particleWork, 0x14) = F(particleWork, 0x18);
        jitterSign = 1.0f;
        randomFraction = 0.000030517578125f * (f32)rand();
        if (randomFraction >= 0.5f) jitterSign *= -1.0f;
        randomFraction = 0.000030517578125f * (f32)rand();
        F(spriteWork, 0x1C) += jitterSign * (F(P(particleWork, 0x40), 0x28) * randomFraction);
        F(spriteWork, 0x20) += F(particleWork, 0x38);
        randomFraction = 0.000030517578125f * (f32)rand();
        if (randomFraction >= 0.5f) jitterSign *= -1.0f;
        randomFraction = 0.000030517578125f * (f32)rand();
        F(spriteWork, 0x24) += jitterSign * (F(P(particleWork, 0x40), 0x30) * randomFraction);
        F(particleWork, 0x38) += F(P(particleWork, 0x40), 0x24);
        zeroValue = 0.0f;
        if (F(P(particleWork, 0x40), 0x170) != zeroValue) {
            f32 wobbleSine;
            baseY = F(spriteWork, 0x20);
            wobbleSine = njSin((s32)(182.04445f * F(particleWork, 0x34)));
            F(spriteWork, 0x20) += F(P(particleWork, 0x40), 0x170) * wobbleSine;
            F(particleWork, 0x34) += F(P(particleWork, 0x40), 0x174);
            if (F(particleWork, 0x34) > bEffectParticleFullTurnDegrees[0]) F(particleWork, 0x34) = zeroValue;
        }
        spriteFlags = 0;
        if (W(task->unk24, 0x50) == 0x170175) { savedPrimitiveFlags = drawGetPrimitiveFlags(); drawSetPrimitiveFlags(0x4000); }
        H(particleWork, 0x3C) = animLookupFrameIndex(H(particleWork, 0x20), A(P(particleWork, 0x40), 0x42), H(P(particleWork, 0x40), 0x142), H(P(particleWork, 0x40), 0x144));
        if (W(P(particleWork, 0x40), 0x10) & 0x20000000) spriteFlags = 1;
        if (H(particleWork, 0x3C) < 0) H(particleWork, 0x3C) = 0;
        F(spriteWork, 0x34) = F(particleWork, 0x14);
        depthLayer = bEffectGetSpriteDepthLayer(W(P(particleWork, 0x40), 0x10));
        spriteDrawObjectQuad(spriteFlags, spriteWork, H(particleWork, 0x3C), 0, H(particleWork, 0x10), depthLayer, -1.0f + (f32)B(particleWork, 0x2C) / 255.0f);
        if (W(spriteWork, 0x50) == 0x170175) drawSetPrimitiveFlags(savedPrimitiveFlags);
        if (F(P(particleWork, 0x40), 0x170) != zeroValue) F(spriteWork, 0x20) = baseY;
advance:
        H(particleWork, 0x20)++;
        break;
    case 249: case 250:
        bFreeMldFileId(W(P(particleWork, 0x40), 8));
        memFree(particleWork);
        finish(task);
        return;
    }
    H(particleWork, 0)++;
    bEffectCheckRestoreAbort(P(particleWork, 0x40), &STATE(task));
}

/* [V] slw uses the low six bits and yields zero when bit 5 is set. */
#define ID_BIT(id) (((u32)(s32)(id) & 32) ? 0U : (1U << ((u32)(s32)(id) & 31)))

/* NON_MATCHING: bEffectStatusPanelControlTask - Mask shifts and actor-loop registers differ after wide-counter and register probes; slw edge behavior, wait states and cancellation were reviewed. */
void bEffectStatusPanelControlTask(UnkTask *task)
{
    void *panelWork = task->unk24;
    void *ownerActor = ACTOR(T(panelWork, 4));
    void *panelActor;
    s16 actorSlot;
    if (lbl_80347394 != 0 && !(W(lbl_80347394->unk24, 0x3C) & 0x10)) { STATE(task) = 250; return; }
    switch (STATE(task)) {
    case 0:
        if (!(W(P(panelWork, 8), 0x10) & 0x20000000) && !(W(P(panelWork, 8), 0x10) & 0x40000000)) {
            for (actorSlot = 0; actorSlot < 12; actorSlot++) {
                if (lbl_80309E24[actorSlot] != 0 && lbl_80309E24[actorSlot] != 0) W(ACTOR(lbl_80309E24[actorSlot]), 0xF0) |= 0x800000;
            }
        }
        STATE(task) = 2;
    case 2:
        if (W(P(panelWork, 8), 0x10) & 0x20000000) {
            panelActor = ACTOR(T(panelWork, 4));
            if (W(P(panelWork, 8), 0x10) & 0x80000000) lbl_80347378 |= ID_BIT(C(panelActor, 0));
            if (H(panelWork, 0) >= H(P(panelWork, 8), 0x14)) {
                bActorRestoreStatusPanel(B(panelActor, 0), H(P(panelWork, 8), 0x1A));
                STATE(task) = 3;
            } else bActorSetStatusPanelVisibility(B(panelActor, 0), 0);
        } else if (W(P(panelWork, 8), 0x10) & 0x40000000) {
            if (H(panelWork, 0) == H(P(panelWork, 8), 0x14)) {
                if (H(P(panelWork, 8), 0x1C) != 0) bActorRequestStatusPanelFade(C(ownerActor, 0), 2, H(P(panelWork, 8), 0x1C), 1);
                else bActorSetStatusPanelVisibility(B(ownerActor, 0), 0);
            }
        } else {
            if (H(panelWork, 0) >= H(P(panelWork, 8), 0x14) && H(panelWork, 0) <= H(P(panelWork, 8), 0x16) && (W(P(panelWork, 8), 0x10) & 0x80000000)) bActorSetPartyBusyMask();
            if (H(panelWork, 0) == H(P(panelWork, 8), 0x14)) {
                for (actorSlot = 0; actorSlot < 12; actorSlot++) {
                    if (lbl_80309E24[actorSlot] != 0 && lbl_80309E24[actorSlot] != 0 && (W(ACTOR(lbl_80309E24[actorSlot]), 0xF0) & 0x8000000)) bActorApplyPendingStatusPanelFeedback(lbl_80309E24[actorSlot], 0, H(P(panelWork, 8), 0x1A));
                }
            } else if (H(panelWork, 0) == H(P(panelWork, 8), 0x16)) {
                STATE(task) = 250;
                for (actorSlot = 0; actorSlot < 12; actorSlot++) {
                    if (lbl_80309E24[actorSlot] == 0 || lbl_80309E24[actorSlot] == 0) continue;
                    panelActor = ACTOR(lbl_80309E24[actorSlot]);
                    if (W(panelActor, 0xF0) & 0x8000000) {
                        if (H(P(panelWork, 8), 0x1C) != 0) bActorRequestStatusPanelFade(C(panelActor, 0), 2, H(P(panelWork, 8), 0x1C), 1);
                        else bActorSetStatusPanelVisibility(B(panelActor, 0), 0);
                    }
                    W(panelActor, 0xF0) &= ~0x8000000;
                }
                if (W(P(panelWork, 8), 0x10) & 0x80000000) bActorClearPartyBusyMask();
            }
        }
        break;
    case 3:
        if (W(P(panelWork, 8), 0x10) & 0x80000000) lbl_80347378 |= ID_BIT(C(ownerActor, 0));
        if (H(panelWork, 0) >= H(P(panelWork, 8), 0x16)) {
            if (H(P(panelWork, 8), 0x1C) != 0) STATE(task) = 4;
            else {
                if (W(P(panelWork, 8), 0x10) & 0x80000000) lbl_80347378 &= ~ID_BIT(C(ownerActor, 0));
                bActorSetStatusPanelVisibility(B(ownerActor, 0), 0);
                STATE(task) = 250;
            }
        }
        break;
    case 4:
        if (bStatusPanelGetAnimationState(C(ownerActor, 0)) == 3) break;
        bActorRequestStatusPanelFade(C(ownerActor, 0), 2, H(P(panelWork, 8), 0x1C), 1);
        H(panelWork, 2) = H(P(panelWork, 8), 0x1C);
        STATE(task) = 5;
    case 5:
        if (H(panelWork, 2) == 0) {
            if (W(P(panelWork, 8), 0x10) & 0x80000000) lbl_80347378 &= ~ID_BIT(C(ownerActor, 0));
            STATE(task) = 250;
        } else H(panelWork, 2)--;
        break;
    case 249:
        lbl_80347378 &= ~ID_BIT(C(ownerActor, 0));
        bActorClearPartyBusyMask();
        bActorSetStatusPanelDisplayMode(B(ownerActor, 0), 1);
        W(ownerActor, 0xF0) &= ~0x800000;
        finish(task);
        return;
    case 250:
        if (bStatusPanelGetAnimationState(C(ownerActor, 0)) == 3) return;
        bActorSetStatusPanelDisplayMode(B(ownerActor, 0), 1);
        finish(task);
        return;
    }
    H(panelWork, 0)++;
    bEffectCheckRestoreAbort(P(panelWork, 8), &STATE(task));
}

/* NON_MATCHING: bEffectTargetMatrixBindTask - Saved-transform and zero-vector stack scheduling differ after reversed-local, external-pool and register probes; restore and debug-only paths were reviewed. */
void bEffectTargetMatrixBindTask(UnkTask *task)
{
    void *bindWork = task->unk24;
    UnkTask *targetTask = bActorGetTargetTask(T(bindWork, 4));
    void *targetActor = ACTOR(targetTask);
    f32 localOrigin[3], worldOrigin[3];
    switch (STATE(task)) {
    case 0:
        bEffectCreatePlacementMatrix(W(P(bindWork, 0x24), 0x10), T(bindWork, 4), H(P(bindWork, 0x24), 0x1C), A(bindWork, 8));
        STATE(task) = 1;
        break;
    case 1:
        if (H(bindWork, 0) < H(P(bindWork, 0x24), 0x18)) break;
        if (!(W(targetActor, 0xF0) & 0x40000000)) {
            vecCopy(A(targetTask->unk24, 0x1C), A(bindWork, 0xC));
            copyAngles(A(targetTask->unk24, 0x28), A(bindWork, 0x18));
            W(targetActor, 0xF0) |= 0x40000000;
            W(bindWork, 0x28) = 1;
        } else W(bindWork, 0x28) = 0;
        W(targetActor, 0x1FC) = W(bindWork, 8);
        STATE(task) = 2;
    case 2:
        if (H(bindWork, 0) >= H(P(bindWork, 0x24), 0x1A)) {
            if (W(bindWork, 0x28) != 0) {
                vecCopy(A(bindWork, 0xC), A(T(bindWork, 4)->unk24, 0x1C));
                copyAngles(A(bindWork, 0x18), A(T(bindWork, 4)->unk24, 0x28));
                W(targetActor, 0xF0) &= ~0x40000000;
            }
            W(targetActor, 0x1FC) = 0;
            STATE(task) = 250;
        }
        if (lbl_80347394 != 0 && (W(lbl_80347394->unk24, 0x3C) & 0x40) && P(bindWork, 8) != 0) {
            localOrigin[0] = bEffectMatrixBindDebugOrigin[0]; localOrigin[1] = bEffectMatrixBindDebugOrigin[1]; localOrigin[2] = bEffectMatrixBindDebugOrigin[2];
            transformPointByMatrix(localOrigin, worldOrigin, P(bindWork, 8));
        }
        break;
    case 249: case 250:
        bEffectFreePlacementMatrix(W(P(bindWork, 0x24), 0x10), T(bindWork, 4), H(P(bindWork, 0x24), 0x1C), A(bindWork, 8));
        finish(task);
        return;
    }
    H(bindWork, 0)++;
    bEffectCheckRestoreAbort(P(bindWork, 0x24), &STATE(task));
}

/* NON_MATCHING: bEffectTargetScaleBounceTask - Scale-field load scheduling and state dispatch differ after register, inline-depth and expression-shape probes; null target and restoration paths were reviewed. */
void bEffectTargetScaleBounceTask(UnkTask *task)
{
    void *scaleWork = task->unk24;
    UnkTask *targetTask = bActorGetTargetTask(T(scaleWork, 4));
    void *targetActor;
    f32 scaleDisplacement;
    if (targetTask == 0) { STATE(task) = 250; targetActor = 0; }
    else targetActor = ACTOR(targetTask);
    switch (STATE(task)) {
    case 0:
        F(scaleWork, 0x20) = F(targetTask->unk24, 0x34) * F(P(scaleWork, 0x48), 0x24);
        F(scaleWork, 0x24) = F(targetTask->unk24, 0x38) * F(P(scaleWork, 0x48), 0x28);
        F(scaleWork, 0x28) = F(targetTask->unk24, 0x3C) * F(P(scaleWork, 0x48), 0x2C);
        vecCopy(A(targetTask->unk24, 0x34), A(scaleWork, 8));
        vecBetweenPoints(A(scaleWork, 8), A(scaleWork, 0x20), A(scaleWork, 0x14));
        F(scaleWork, 0x14) /= H(P(scaleWork, 0x48), 0x1A);
        F(scaleWork, 0x18) /= H(P(scaleWork, 0x48), 0x1A);
        F(scaleWork, 0x1C) /= H(P(scaleWork, 0x48), 0x1A);
        F(scaleWork, 0x30) = F(P(scaleWork, 0x48), 0x30);
        F(scaleWork, 0x34) = F(P(scaleWork, 0x48), 0x34);
        F(scaleWork, 0x38) = F(P(scaleWork, 0x48), 0x38);
        F(scaleWork, 0x3C) = 0.0f;
        F(scaleWork, 0x40) = bEffectScaleBounceTimeStep[0];
        UH(scaleWork, 0x44) = oscillatorCountSettleSteps(A(scaleWork, 0x30));
        if (UH(scaleWork, 0x44) > 100) UH(scaleWork, 0x44) = 100;
        STATE(task) = 1;
    case 1:
        if (H(scaleWork, 0) >= H(P(scaleWork, 0x48), 0x18) && H(scaleWork, 0) < H(P(scaleWork, 0x48), 0x18) + H(P(scaleWork, 0x48), 0x1A)) {
            vecAddAssign(A(scaleWork, 0x14), A(targetTask->unk24, 0x34));
            break;
        }
        if (H(scaleWork, 0) < H(P(scaleWork, 0x48), 0x18) + H(P(scaleWork, 0x48), 0x1A)) break;
        STATE(task) = 2;
    case 2:
        if (H(scaleWork, 0) != H(P(scaleWork, 0x48), 0x1C)) break;
        H(scaleWork, 0x2C) = 0;
        STATE(task) = 4;
    case 4:
        if (H(scaleWork, 0x2C) >= UH(scaleWork, 0x44)) STATE(task) = 5;
        else {
            oscillatorSampleDampedDisplacement(A(scaleWork, 0x30), H(scaleWork, 0x2C), &scaleDisplacement);
            F(targetTask->unk24, 0x38) = F(scaleWork, 0xC) + scaleDisplacement;
        }
        H(scaleWork, 0x2C)++;
        break;
    case 5:
        if (H(P(scaleWork, 0x48), 0x1E) < H(P(scaleWork, 0x48), 0x20) && H(scaleWork, 0) <= H(P(scaleWork, 0x48), 0x20)) break;
        vecCopy(A(scaleWork, 8), A(targetTask->unk24, 0x34));
        STATE(task) = 250;
        break;
    case 249:
        vecCopy(A(scaleWork, 8), A(targetTask->unk24, 0x34));
        W(targetActor, 0xEC) &= ~0x20000000;
    case 250:
        finish(task);
        return;
    }
    if (H(P(scaleWork, 0x48), 0x1E) < H(P(scaleWork, 0x48), 0x20)) {
        if (H(scaleWork, 0) == H(P(scaleWork, 0x48), 0x1E)) W(targetActor, 0xEC) |= 0x20000000;
        else if (H(scaleWork, 0) == H(P(scaleWork, 0x48), 0x20)) W(targetActor, 0xEC) &= ~0x20000000;
    }
    H(scaleWork, 0)++;
    bEffectCheckRestoreAbort(P(scaleWork, 0x48), &STATE(task));
}

/* NON_MATCHING: bEffectStaggeredAreaMotionTask - Delayed-action loop registers differ after narrow/wide-counter, register and inline-depth probes; negative IDs, missing targets and exhausted queues were reviewed. */
void bEffectStaggeredAreaMotionTask(UnkTask *task)
{
    void *areaMotionWork = task->unk24;
    s8 pendingCount = 0, targetIndex;
    UnkTask *targetTask;
    void *targetActor;
    switch (STATE(task)) {
    case 0:
        C(areaMotionWork, 0x34) = bActorCollectOpponentsInGridArea(T(areaMotionWork, 4), (s16 *)A(areaMotionWork, 0x14), H(P(areaMotionWork, 0x10), 0x1A), H(P(areaMotionWork, 0x10), 0x1C), A(P(areaMotionWork, 0x10), 0x20), 0);
        if (C(areaMotionWork, 0x34) == 0) { STATE(task) = 250; break; }
        STATE(task) = 1;
    case 1:
        for (targetIndex = 0; targetIndex < C(areaMotionWork, 0x34); targetIndex++) {
            void *parameters = P(areaMotionWork, 0x10);
            s32 randomValue = rand();
            H(areaMotionWork, 0x24 + targetIndex * 2) = H(parameters, 0x18) + randomValue % H(parameters, 0x16);
        }
        STATE(task) = 2;
    case 2:
        if (H(areaMotionWork, 0) < H(P(areaMotionWork, 0x10), 0x18)) break;
        for (targetIndex = 0; targetIndex < C(areaMotionWork, 0x34); targetIndex++) {
            if (H(areaMotionWork, 0x24 + targetIndex * 2) == H(areaMotionWork, 0) && H(areaMotionWork, 0x14 + targetIndex * 2) >= 0) {
                targetTask = bActorGetTaskByIdOrDefault(H(areaMotionWork, 0x14 + targetIndex * 2));
                if (targetTask != 0) {
                    targetActor = ACTOR(targetTask);
                    if (H(targetActor, 6) != 14) {
                        W(targetActor, 0xEC) |= 1;
                        if (bActorPlayMotionByAction(targetTask, H(P(areaMotionWork, 0x10), 0x14), -1) == 0) W(targetActor, 0xEC) &= ~1;
                    }
                }
                H(areaMotionWork, 0x14 + targetIndex * 2) = -1;
            }
            if (H(areaMotionWork, 0x14 + targetIndex * 2) >= 0) pendingCount++;
        }
        if (pendingCount == 0) STATE(task) = 250;
        break;
    case 249: case 250:
        finish(task);
        return;
    }
    H(areaMotionWork, 0)++;
    bEffectCheckRestoreAbort(P(areaMotionWork, 0x10), &STATE(task));
}

/* [V] Full owned .rodata, including the fourth zero word. Scalar literals and
 * integer conversion biases are emitted by MWCC into this unit's .sdata2. */
const f32 bEffectMatrixBindDebugOrigin[4] = {0.0f, 0.0f, 0.0f, 0.0f};
__declspec(section ".sdata2") const f32 bEffectScaleBounceTimeStep[2] = {0.1f, 0.0f};
