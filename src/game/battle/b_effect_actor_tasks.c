#include "game/battle/b_effect_actor_tasks.h"
#include "game/memory.h"

/* [V] Partial unit: six exact functions and sixteen marked functional bodies.
 * The temporary C-link probe fails on the external lbl_802AD3D4 pool. Keep
 * assembly fallback. .sdata2 bytes match; .sbss bytes match with alignment 8
 * instead of the reference's 4. No runtime harness is available yet. */

/* [V] Widths and offsets follow the reference instructions. These are partial
 * layouts, not recovered source types. */
#define A(p, n) ((u8 *)(p) + (n))
#define B(p, n) (*(u8 *)A(p, n))
#define C(p, n) (*(s8 *)A(p, n))
#define H(p, n) (*(s16 *)A(p, n))
#define UH(p, n) (*(u16 *)A(p, n))
#define W(p, n) (*(u32 *)A(p, n))
#define I(p, n) (*(s32 *)A(p, n))
#define F(p, n) (*(f32 *)A(p, n))
#define P(p, n) (*(void **)A(p, n))
#define T(p, n) (*(UnkTask **)A(p, n))
#define STATE(t) ((t)->unk19[0])
#define WORK(t) ((t)->unk24)
#define ACTOR(t) P(WORK(t), 0x4C)
/* [V] slw uses the low six shift bits and returns zero for counts 32..63. */
#define BIT(n) (((u32)(n) & 32) ? 0U : (1U << ((u32)(n) & 31)))

extern u8 lbl_8030A10C[];
extern UnkTask *lbl_80309E24[];
extern UnkTask *lbl_80309700[];
typedef struct bEffectActorTargetRecordView {
    u8 unk0[4];
    s8 targetId;
    u8 unk5[11];
} bEffectActorTargetRecordView;
extern bEffectActorTargetRecordView lbl_80309730[];
extern UnkTask *lbl_803475A8;
extern s32 lbl_8034733C;
/* [V] The second zero vector shares a symbol with resource-path literals.
 * Keep that symbol external; do not transcribe disc strings into source. */
/* [V] Numeric .sdata2 literals are emitted in first-use order. The section
 * audit checks all 72 bytes, including the explicit format and padding.
 * The first zero vector and all eight .sbss bytes are defined here. The
 * remaining 84 .rodata bytes stay external under the content rule. */
const f32 bEffectCameraShakeZeroPosition[3] = {0.0f, 0.0f, 0.0f};
extern const char lbl_802AD3D4[];
u32 bEffectParticleSavedDrawFlags[2];

extern void *memcpy(void *, const void *, u32);
extern void *memset(void *, s32, u32);
extern s32 rand(void);
extern char *strcpy(char *, const char *);
extern s32 sprintf(char *, const char *, ...);
extern void memAllocFilled(void *, s32, s32);
extern void vecCopy(const void *, void *);
extern void copyAngles(const void *, void *);
extern s32 isOnOpposingSide(u8, UnkTask *);
extern UnkTask *bActorGetTaskByIdOrDefault(u8);
extern void bActorPlayMotionByAction(UnkTask *, s16, s16);
extern void bCommandDispatchActionRanges(UnkTask *, s16, s16, void *, void *);
extern void bActorPlayCurrentDescriptorMotion(UnkTask *);
extern s32 bEffectCheckRestoreAbort(void *, u8 *);
extern void bRetainMldFileId(s32);
extern s32 bFreeMldFileId(s32);
extern void taskLocalToWorldPoint(const void *, void *, UnkTask *);
extern void bActorLocalToNodeWorldPoint(const void *, void *, UnkTask *);
extern void bActorLocalToNodeWorldPointXZ(const void *, void *, UnkTask *);
extern void calcArcPointBetweenPoints(void *, void *, void *, f32, f32);
extern f32 njSin(s32);
extern void drawStateInitDefault(void *);
extern s32 bEffectGetSpriteDepthLayer(u32);
extern s32 drawStatePush(void *);
extern void rotatePointAroundPivot(void *, void *, void *, void *, UnkTask *);
extern void bCameraGetPosition(void *);
extern s16 animLookupFrameIndex(s16, void *, s16, s16);
extern void spriteDrawFacingQuad(void *, s16, s32, s32);
extern void drawStatePop(s32);
extern void bEffectCreatePlacementMatrix(s32, UnkTask *, s16, void *);
extern void bEffectFreePlacementMatrix(s32, UnkTask *, s16, void *);
extern void transformPointByMatrix(void *, void *, void *);
extern UnkTask *bEffectCreateCountedTask(UnkTaskCallback);
extern s32 bStdFindActionOrCommandEntry(void *, s16, s16, s32, s32, s32, void *);
extern s32 bActorBuildModelFileName(char *, s16, s16);
extern s32 bIsMldLoadedByName(const char *);
extern void bGetResourceDirectoryForName(char *, const char *);
extern void *fioRequestLoad(const char *);
extern s32 fioIsLoadDone(void *);
extern void *fioTakeLoadedData(void *);
extern void stripFileExtension(char *);
extern s16 bActorResolveBaseModelId(s16);
extern s32 dvdFileExists(const char *);
extern void bLoadMlkAllEntries(void *);
extern s16 lbl_80347378;
extern UnkTask *lbl_80347394;
extern void bActorLoadStdFromDirectory(const char *, const char *);
extern s8 bActorFindFirstEmptyTaskSlot(void);
extern void bActorLoadStdFromCache(const char *, const char *);
extern UnkTask *bActorFindTaskById(s32);
extern s16 bGetMldFileRefCountTotal(s32);
extern s8 bActorModelFileNameToPartyIndex(void *);
extern void mldGetRecordMotion(void *, void *, s32, s16);
extern void nodeFindLastModelNode(void *, void *);
extern void modelSetTextureWrapFlags(void *, s32);
extern u8 trackAdvanceVec3Keyframes(void *);
extern void vecAddAssign(void *, void *);
extern void bActorCalcSceneLineNodeOffsetPosition(void *, void *, UnkTask *);
extern void modelScrollStripUv(void *, void *, s32);
extern void spriteDrawObjectQuad(s32, void *, s16, void *, s16, s32, f32);
extern void bEffectApplyDrawState(void *, u32, void *, f32);
extern void texSetTextureListIfNotEmpty(void *);
extern void drawTransformedObjectFacing(void *, s16, void *, void *, void *, s32, f32);
extern void nodeSetTextureWrapFlags(void *, s32);
extern s32 bActorIsTaskRegistered(s32);
extern void getGroundHeight(void *, f32, f32);
extern u32 drawGetObjectFlags(void);
extern void drawSetObjectFlags(u32);
extern void bEffectAllocNodeMatrix(void *, s32, void *);
extern void bEffectFreeNodeMatrix(void *, s32, void *);
extern void bModelReplaceDiffuseOnlyMaterialColors(void *, u32, s32, s32);
extern s32 bActorTestStatusFlags(u8, s32);
extern void bEffectInitFadeIn(void *, s16);
extern s32 bEffectStepFadeIn(f32 *, s16);
extern void nodeCopyFlagsByMask(void *, void *, s16, void *, s32);
extern s32 bShouldKeepMldFileId(s32);
extern void bActorClearTextureOverride(UnkTask *);
extern s32 bEffectEnsureScreenCapture(void);
extern void drawModelOrTexturedQuad(void *);
extern void bEnqueueDrawCallback(void (*)(void *), void *, u32);
extern void texReleaseScreenCapture(void);
extern UnkTask *bActorGetTargetTask(UnkTask *);
extern u16 oscillatorCountSettleSteps(void *);
extern void oscillatorSampleDampedDisplacement(void *, s16, void *);
extern void bCameraSetNonzeroPositionOffsets(void *);
extern void bCameraSetNonzeroRotationOffsets(void *);
extern s16 bActorFindDescriptorIndex(void *, s16, s16);
extern void sndStartPreparedStream(void *);
extern s32 sndIsHandleActive(void *);
extern void sndStopHandle(void *);
extern void vecCalcRotatedOffset(void *, s32, f32, f32, f32);
extern void vecAnglesFromPointsReversed(void *, void *, void *);
extern s32 bInputHistoryMatchesPattern(s32);
extern void nodeHideInBothArrays(void *, void *, s32);
extern void sndPlaySequence(s32, s32, s32);
extern void bClearInputHistory(void);

static inline void finish(UnkTask *task)
{
    task->unk18 |= 0x40;
    W(lbl_8030A10C, 0x1C4)--;
}

/* NON_MATCHING: bEffectSameSideOriginArrangementTask - Indexed and pointer-walk registry probes and parameter reloads retain different loop allocation; packed save writes and indexed restores follow the reference. */
void bEffectSameSideOriginArrangementTask(UnkTask *task)
{
    void *arrangementWork = WORK(task);
    void *ownerActor = ACTOR(T(arrangementWork, 4));
    s16 actorIndex, actorCount;
    u8 *savedYawCursor;
    switch (STATE(task)) {
    case 0:
        C(arrangementWork, 0x48) = C(arrangementWork, 0x49) = C(arrangementWork, 0x4A) = C(arrangementWork, 0x4B) = -1;
        actorCount = 0;
        for (actorIndex = 0; actorIndex < 12; actorIndex++) {
            UnkTask *allyTask = lbl_80309E24[actorIndex];
            if (allyTask != 0 && actorCount < 4) {
                void *allyActor = ACTOR(allyTask);
                if (isOnOpposingSide(B(allyActor, 0), T(arrangementWork, 4)) == 0) {
                    B(arrangementWork, 0x48 + actorCount++) = B(allyActor, 0);
                }
            }
            if (actorCount >= 8) break;
        }
        STATE(task) = 1;
        break;
    case 1:
        if (H(arrangementWork, 0) < H(P(arrangementWork, 0x4C), 0x64)) break;
        savedYawCursor = A(arrangementWork, 0x38);
        for (actorIndex = 0; actorIndex < 4; actorIndex++) {
            if (C(arrangementWork, 0x48 + actorIndex) >= 0) {
                UnkTask *allyTask = bActorGetTaskByIdOrDefault(B(arrangementWork, 0x48 + actorIndex));
                void *allyActor = ACTOR(allyTask);
                vecCopy(A(WORK(allyTask), 0x1C), A(arrangementWork, 8 + actorIndex * 12));
                F(savedYawCursor, 0) = I(WORK(allyTask), 0x2C);
                F(WORK(allyTask), 0x1C) = 0.0f;
                F(WORK(allyTask), 0x20) = 0.0f;
                F(WORK(allyTask), 0x24) = 0.0f;
                W(WORK(allyTask), 0x2C) = 0;
                W(allyActor, 0xF0) |= 0x40000000;
                if (C(arrangementWork, 0x48 + actorIndex) != C(ownerActor, 0)) {
                    bActorPlayMotionByAction(allyTask, H(P(arrangementWork, 0x4C), 0x54), H(P(arrangementWork, 0x4C), 0x5C));
                    bCommandDispatchActionRanges(allyTask, H(P(arrangementWork, 0x4C), 0x54), H(P(arrangementWork, 0x4C), 0x5C),
                                P(P(WORK(allyTask), 0x10), 0x30), P(allyActor, 0x298));
                }
                savedYawCursor += 4;
            }
        }
        STATE(task) = 2;
        /* fall through */
    case 2:
        if (H(arrangementWork, 0) != H(P(arrangementWork, 0x4C), 0x66)) break;
        for (actorIndex = 0; actorIndex < 4; actorIndex++) {
            if (C(arrangementWork, 0x48 + actorIndex) >= 0) {
                UnkTask *allyTask = bActorGetTaskByIdOrDefault(B(arrangementWork, 0x48 + actorIndex));
                void *allyActor = ACTOR(allyTask);
                vecCopy(A(arrangementWork, 8 + actorIndex * 12), A(WORK(allyTask), 0x1C));
                I(WORK(allyTask), 0x2C) = (s32)F(arrangementWork, 0x38 + actorIndex * 4);
                W(allyActor, 0xF0) &= ~0x40000000;
                if (C(arrangementWork, 0x48 + actorIndex) != C(ownerActor, 0)) bActorPlayCurrentDescriptorMotion(allyTask);
            }
        }
        STATE(task) = 250;
        break;
    case 249: case 250:
        finish(task);
        return;
    }
    H(arrangementWork, 0)++;
    bEffectCheckRestoreAbort(P(arrangementWork, 0x4C), &STATE(task));
}

/* NON_MATCHING: bEffectSmokeSpriteParticleTask - Scalar-array and vector-aggregate probes retain different draw-record scheduling and temporaries; the duplicate lifetime test, fused arithmetic and random-call order are preserved. */
void bEffectSmokeSpriteParticleTask(UnkTask *task)
{
    void *modelWork = WORK(task);
    void *particleWork = P(modelWork, 0x4C);
    f32 arcStart[3], arcEnd[3], spritePosition[3];
    u8 drawState[0x28], sprite[0x50];
    f32 savedPositionY = 0.0f, jitterSign;
    s32 depthLayer, vertexIndex;
    switch (STATE(task)) {
    case 0:
        bRetainMldFileId(I(P(particleWork, 0x54), 8));
        STATE(task) = 1;
        W(WORK(task), 0x50) = W(P(particleWork, 0x54), 8);
        I(WORK(task), 0x54) = -1;
        /* fall through */
    case 1:
        if (H(particleWork, 4) < H(particleWork, 0)) break;
        if (H(P(particleWork, 0x54), 0x160) == 0 || H(P(particleWork, 0x54), 0x160) > 255) H(P(particleWork, 0x54), 0x160) = 255;
        B(particleWork, 0x38) = H(P(particleWork, 0x54), 0x160);
        B(particleWork, 0x3A) = B(particleWork, 0x38) / H(P(particleWork, 0x54), 0x1C);
        if (H(P(particleWork, 0x54), 0x1A) != 0) {
            B(particleWork, 0x39) = B(particleWork, 0x38) / H(P(particleWork, 0x54), 0x1A);
            B(particleWork, 0x38) = 0;
        }
        switch (W(P(particleWork, 0x54), 0x10) & 15) {
        case 1:
            vecCopy(A(P(particleWork, 0x54), 0x164), &arcStart);
            vecCopy(A(P(particleWork, 0x54), 0x164), &arcEnd);
            break;
        case 0: taskLocalToWorldPoint(A(P(particleWork, 0x54), 0x164), &arcStart, T(particleWork, 0x34)); goto copy_v;
        case 4: bActorLocalToNodeWorldPoint(A(P(particleWork, 0x54), 0x164), &arcStart, T(particleWork, 0x34)); goto copy_v;
        case 5: bActorLocalToNodeWorldPointXZ(A(P(particleWork, 0x54), 0x164), &arcStart, T(particleWork, 0x34)); goto copy_v;
        default:
            vecCopy(A(particleWork, 0x24), &arcStart);
        copy_v:
            vecCopy(&arcStart, &arcEnd);
            break;
        }
        vecCopy(&arcStart, A(particleWork, 0x44));
        F(particleWork, 0x48) += F(particleWork, 0xC);
        arcStart[2] -= F(particleWork, 8);
        arcEnd[2] += F(particleWork, 8);
        arcStart[1] += F(particleWork, 0xC);
        arcEnd[1] += F(particleWork, 0xC);
        calcArcPointBetweenPoints(A(modelWork, 0x1C), &arcStart, &arcEnd, F(particleWork, 0x20), F(particleWork, 0x3C));
        F(particleWork, 0x3C) = 360.0f * (0.000030517578125f * (f32)rand());
        F(particleWork, 0x40) = F(P(particleWork, 0x54), 0x2C);
        STATE(task) = 3;
        break;
    case 3:
        if (H(particleWork, 2) >= 0 && H(particleWork, 4) >= H(particleWork, 2)) { STATE(task) = 250; break; }
        if (H(particleWork, 2) >= 0 && H(particleWork, 4) >= H(particleWork, 2)) { STATE(task) = 250; goto next_frame; }
        if (H(particleWork, 4) >= H(particleWork, 2) - H(P(particleWork, 0x54), 0x1C)) {
            if (B(particleWork, 0x38) >= B(particleWork, 0x3A)) B(particleWork, 0x38) -= B(particleWork, 0x3A);
            else { B(particleWork, 0x38) = 0; STATE(task) = 250; }
        }
        if (H(particleWork, 4) < H(particleWork, 0) + H(P(particleWork, 0x54), 0x1A)) {
            s32 alpha = B(particleWork, 0x38) + B(particleWork, 0x39);
            B(particleWork, 0x38) = alpha < H(P(particleWork, 0x54), 0x160) ? alpha : H(P(particleWork, 0x54), 0x160);
        }
        F(particleWork, 0x14) += F(particleWork, 0x1C);
        if (F(particleWork, 0x14) >= F(particleWork, 0x18)) F(particleWork, 0x14) = F(particleWork, 0x18);
        jitterSign = 1.0f;
        if (0.000030517578125f * (f32)rand() >= 0.5f) jitterSign *= -1.0f;
        F(modelWork, 0x1C) = jitterSign * (F(P(particleWork, 0x54), 0x28) * (0.000030517578125f * (f32)rand())) + F(modelWork, 0x1C);
        F(modelWork, 0x20) += F(particleWork, 0x40);
        if (0.000030517578125f * (f32)rand() >= 0.5f) jitterSign *= -1.0f;
        F(modelWork, 0x24) = jitterSign * (F(P(particleWork, 0x54), 0x30) * (0.000030517578125f * (f32)rand())) + F(modelWork, 0x24);
        F(particleWork, 0x40) += F(P(particleWork, 0x54), 0x24);
        if (F(P(particleWork, 0x54), 0x170) != 0.0f) {
            savedPositionY = F(modelWork, 0x20);
            F(modelWork, 0x20) = F(P(particleWork, 0x54), 0x170) * njSin((s32)(182.04444885253906f * F(particleWork, 0x3C))) + F(modelWork, 0x20);
            F(particleWork, 0x3C) += F(P(particleWork, 0x54), 0x174);
            if (F(particleWork, 0x3C) > 360.0f) F(particleWork, 0x3C) = 0.0f;
        }
        drawStateInitDefault(drawState);
        if (W(P(particleWork, 0x54), 0x10) & 0x20000000) { W(drawState, 0x1C) = 8; W(drawState, 0x20) = 10; }
        depthLayer = bEffectGetSpriteDepthLayer(W(P(particleWork, 0x54), 0x10));
        if (drawStatePush(drawState) != 0) {
            memset(sprite, 0, 0x50);
            W(sprite, 0x38) = 0;
            F(sprite, 0x28) = F(sprite, 0x2C) = F(particleWork, 0x14);
            P(sprite, 0x4C) = P(modelWork, 8);
            H(sprite, 0x34) = H(particleWork, 0x50);
            if ((u32)(s32)H(sprite, 0x34) >= W(P(modelWork, 8), 4)) H(sprite, 0x34) = 0;
            vecCopy(A(modelWork, 0x1C), &spritePosition);
            rotatePointAroundPivot(&spritePosition, A(particleWork, 0x44), A(P(particleWork, 0x54), 0x178), A(sprite, 4), T(particleWork, 0x34));
            bCameraGetPosition(A(sprite, 0x10));
            for (vertexIndex = 0; vertexIndex < 4; vertexIndex++) {
                W(sprite, 0x3C + vertexIndex * 4) = 0xFFFFFFFF;
                B(sprite, 0x3C + vertexIndex * 4) = B(particleWork, 0x38);
            }
            H(particleWork, 0x50) = animLookupFrameIndex(H(particleWork, 0x30), A(P(particleWork, 0x54), 0x42), H(P(particleWork, 0x54), 0x142), H(P(particleWork, 0x54), 0x144));
            spriteDrawFacingQuad(sprite, H(particleWork, 0x10), 0, depthLayer);
            drawStatePop(0);
        }
        if (F(P(particleWork, 0x54), 0x170) != 0.0f) F(modelWork, 0x20) = savedPositionY;
    next_frame:
        H(particleWork, 0x30)++;
        break;
    case 249: case 250:
        bFreeMldFileId(I(P(particleWork, 0x54), 8));
        memFree(particleWork);
        finish(task);
        return;
    }
    H(particleWork, 4)++;
    bEffectCheckRestoreAbort(P(particleWork, 0x54), &STATE(task));
}

/* NON_MATCHING: bEffectSmokeSpriteEmitterTask - Parameter reload and scalar-array/vector probes retain different child-emission allocation and scheduling; signed bounds, random samples and zero-delay adjustment are preserved. */
void bEffectSmokeSpriteEmitterTask(UnkTask *task)
{
    void *modelWork = WORK(task), *emitterWork = P(modelWork, 0x4C);
    s16 emissionIndex, particleIndex;
    f32 localOrigin[3], spawnPosition[3];
    f32 randomRadiusOffset, randomHeightOffset, randomArcFraction, randomScale, randomAngleDegrees;
    u8 spriteKind;
    switch (STATE(task)) {
    case 0:
        bRetainMldFileId(I(P(emitterWork, 0x10), 8));
        bEffectCreatePlacementMatrix(I(P(emitterWork, 0x10), 0x10), T(emitterWork, 8), H(P(emitterWork, 0x10), 0x184), A(emitterWork, 0xC));
        memAllocFilled(A(emitterWork, 4), H(P(emitterWork, 0x10), 0x146) * 2, 0);
        for (emissionIndex = 0; emissionIndex < H(P(emitterWork, 0x10), 0x146); emissionIndex++) {
            H(P(emitterWork, 4), emissionIndex * 2) = H(P(emitterWork, 0x10), 0x16) == 0 ? H(P(emitterWork, 0x10), 0x14) : H(P(emitterWork, 0x10), 0x14) + rand() % H(P(emitterWork, 0x10), 0x16);
            if (H(P(emitterWork, 4), emissionIndex * 2) == 0) H(P(emitterWork, 4), emissionIndex * 2) = 1;
        }
        H(emitterWork, 2) = H(P(emitterWork, 0x10), 0x146);
        STATE(task) = 1;
        W(WORK(task), 0x50) = W(P(emitterWork, 0x10), 8);
        I(WORK(task), 0x54) = -1;
        break;
    case 1:
        for (emissionIndex = 0; emissionIndex < H(P(emitterWork, 0x10), 0x146); emissionIndex++) {
            if (H(emitterWork, 0) != H(P(emitterWork, 4), emissionIndex * 2)) continue;
            H(P(emitterWork, 4), emissionIndex * 2) = -1;
            H(emitterWork, 2)--;
            localOrigin[0] = localOrigin[1] = localOrigin[2] = 0.0f;
            if (P(emitterWork, 0xC) != 0) transformPointByMatrix(&localOrigin, &spawnPosition, P(emitterWork, 0xC));
            else vecCopy(&localOrigin, &spawnPosition);
            randomRadiusOffset = F(P(emitterWork, 0x10), 0x150) * (0.000030517578125f * (f32)rand());
            randomHeightOffset = F(P(emitterWork, 0x10), 0x154) * (0.000030517578125f * (f32)rand());
            randomArcFraction = 0.000030517578125f * (f32)rand();
            randomScale = 0.000030517578125f * (f32)rand();
            randomAngleDegrees = 0.000030517578125f * (f32)rand();
            if (randomScale < 0.8f) randomScale = 0.8f;
            spriteKind = H(P(emitterWork, 0x10), 0x40) == 8 ? rand() % 4 : H(P(emitterWork, 0x10), 0x40);
            randomAngleDegrees *= 360.0f;
            for (particleIndex = 0; particleIndex < H(P(emitterWork, 0x10), 0x1E); particleIndex++) {
                UnkTask *particleTask = bEffectCreateCountedTask(bEffectSmokeSpriteParticleTask);
                void *particleWork;
                memAllocFilled(&particleTask->unk24, 0x58, 0);
                memcpy(WORK(particleTask), modelWork, 0x4C);
                memAllocFilled(A(WORK(particleTask), 0x4C), 0x58, 0);
                particleWork = ACTOR(particleTask);
                P(particleWork, 0x54) = P(emitterWork, 0x10);
                P(particleWork, 0x34) = P(emitterWork, 8);
                vecCopy(&spawnPosition, A(particleWork, 0x24));
                H(particleWork, 0) = H(P(emitterWork, 0x10), 0x20) * particleIndex;
                H(particleWork, 2) = H(P(emitterWork, 0x10), 0x18) + H(P(emitterWork, 0x10), 0x20) * particleIndex - H(emitterWork, 0);
                F(particleWork, 8) = F(P(emitterWork, 0x10), 0x148) + randomRadiusOffset;
                F(particleWork, 0xC) = F(P(emitterWork, 0x10), 0x14C) + randomHeightOffset;
                F(particleWork, 0x20) = F(P(emitterWork, 0x10), 0x158) - F(P(emitterWork, 0x10), 0x15C);
                if (F(particleWork, 0x20) < 0.0f) F(particleWork, 0x20) *= -1.0f;
                F(particleWork, 0x20) *= randomArcFraction;
                F(particleWork, 0x20) += F(P(emitterWork, 0x10), 0x158) < F(P(emitterWork, 0x10), 0x15C) ? F(P(emitterWork, 0x10), 0x158) : F(P(emitterWork, 0x10), 0x15C);
                F(particleWork, 0x3C) = randomAngleDegrees;
                H(particleWork, 0x10) = spriteKind;
                F(particleWork, 0x14) = F(P(emitterWork, 0x10), 0x34) * randomScale;
                F(particleWork, 0x18) = F(P(emitterWork, 0x10), 0x38) * randomScale;
                F(particleWork, 0x1C) = F(P(emitterWork, 0x10), 0x3C) * randomScale;
            }
        }
        if (H(emitterWork, 2) <= 0) STATE(task) = 250;
        break;
    case 249: case 250:
        bFreeMldFileId(I(P(emitterWork, 0x10), 8));
        bEffectFreePlacementMatrix(I(P(emitterWork, 0x10), 0x10), T(emitterWork, 8), H(P(emitterWork, 0x10), 0x184), A(emitterWork, 0xC));
        if (P(emitterWork, 4) != 0) memFree(P(emitterWork, 4));
        memFree(emitterWork);
        finish(task);
        return;
    }
    H(emitterWork, 0)++;
    bEffectCheckRestoreAbort(P(emitterWork, 0x10), &STATE(task));
}

const char bEffectResourcePathJoinFormat[5] = "%s%s";

s32 bEffectTryPreloadTargetResources(UnkTask *task)
{
    void *actorWork = WORK(task), *actorState = P(actorWork, 0x4C);
    s32 unusedEntryResult;
    char modelFileName[0x1C];
    s8 targetActorId;
    UnkTask *targetTask, *preloadTask;
    if (bStdFindActionOrCommandEntry(P(P(actorWork, 0x10), 0x30), H(actorState, 6), H(actorState, 8), 0x49, 3, 2, &unusedEntryResult) != 0) {
        targetActorId = lbl_80309730[C(actorState, 0)].targetId;
        targetTask = lbl_80309700[targetActorId];
        if (targetTask != 0) bActorBuildModelFileName(modelFileName, H(WORK(targetTask), 2), H(WORK(targetTask), 0));
        if (bIsMldLoadedByName(modelFileName) != 0) return 0;
        preloadTask = taskCreateAfterCurrent(lbl_803475A8, bEffectPreloadTargetResourcesTask);
        memAllocFilled(&preloadTask->unk24, 0x18, 0);
        strcpy(WORK(preloadTask), modelFileName);
        H(WORK(preloadTask), 0x10) = targetActorId;
        W(lbl_8030A10C, 0x6C) |= 0x80000000;
        return 1;
    }
    return 0;
}

/* NON_MATCHING: bEffectPreloadTargetResourcesTask - A shared external pool base improves scheduling, but resource-pool relocations and early-exit layout still differ; every asynchronous stage and absent-entry path is implemented. */
void bEffectPreloadTargetResourcesTask(UnkTask *task)
{
    void *preloadWork = WORK(task);
    const char *resourcePathPool = lbl_802AD3D4;
    char modelDirectory[0x10], resourceName[0x40], resourcePath[0x50];
    UnkTask *targetTask;
    switch (STATE(task)) {
    case 0:
        if (lbl_80309700[H(preloadWork, 0x10)] == 0) { STATE(task) = 6; break; }
        bGetResourceDirectoryForName(modelDirectory, preloadWork);
        sprintf(resourcePath, bEffectResourcePathJoinFormat, modelDirectory, preloadWork);
        P(preloadWork, 0x14) = fioRequestLoad(resourcePath);
        STATE(task) = 1;
        break;
    case 1:
        if (fioIsLoadDone(P(preloadWork, 0x14)) != 1) break;
        P(lbl_8030A10C, 0xF8) = fioTakeLoadedData(P(preloadWork, 0x14));
        strcpy(resourceName, preloadWork);
        stripFileExtension(resourceName);
        sprintf(resourcePath, resourcePathPool + 0xC, resourceName);
        P(preloadWork, 0x14) = fioRequestLoad(resourcePath);
        STATE(task) = 2;
        break;
    case 2:
        if (fioIsLoadDone(P(preloadWork, 0x14)) != 1) break;
        P(lbl_8030A10C, 0xFC) = fioTakeLoadedData(P(preloadWork, 0x14));
        strcpy(resourceName, preloadWork);
        stripFileExtension(resourceName);
        sprintf(resourcePath, resourcePathPool + 0x1C, resourceName);
        P(preloadWork, 0x14) = fioRequestLoad(resourcePath);
        STATE(task) = 3;
        break;
    case 3:
        if (fioIsLoadDone(P(preloadWork, 0x14)) != 1) break;
        P(lbl_8030A10C, 0x100) = fioTakeLoadedData(P(preloadWork, 0x14));
        targetTask = lbl_80309700[H(preloadWork, 0x10)];
        if (targetTask == 0) { STATE(task) = 6; break; }
        sprintf(resourceName, resourcePathPool + 0x2C, (s16)bActorResolveBaseModelId(H(WORK(targetTask), 2)));
        sprintf(resourcePath, resourcePathPool + 0x3C, resourceName);
        if (dvdFileExists(resourcePath) == 0) { STATE(task) = 5; break; }
        P(preloadWork, 0x14) = fioRequestLoad(resourcePath);
        STATE(task) = 4;
        break;
    case 4:
        if (fioIsLoadDone(P(preloadWork, 0x14)) != 1) break;
        P(lbl_8030A10C, 0x104) = fioTakeLoadedData(P(preloadWork, 0x14));
        bLoadMlkAllEntries(P(lbl_8030A10C, 0x104));
        memFree(P(lbl_8030A10C, 0x104));
        STATE(task) = 5;
        break;
    case 5: case 6:
        W(lbl_8030A10C, 0x6C) &= ~0x80000000;
        task->unk18 |= 0x40;
        break;
    }
}

/* NON_MATCHING: bEffectCallActorTask - Named-pool and typed-registry probes leave switch and relocation differences; explicit slw-compatible masks also preserve negative actor-ID shift behavior. */
void bEffectCallActorTask(UnkTask *task)
{
    void *callWork = WORK(task), *ownerActor;
    const char *resourcePathPool = lbl_802AD3D4;
    UnkTask *calledActorTask;
    char modelDirectory[0x10], resourceName[0x40], resourcePath[0x50];
    switch (STATE(task)) {
    case 0:
        ownerActor = ACTOR(T(callWork, 4));
        B(callWork, 1) = B(ownerActor, 0);
        if (P(ownerActor, 0x1DC) != 0) {
            lbl_80347378 |= BIT(C(ownerActor, 0));
            B(callWork, 0) = lbl_80309730[C(ownerActor, 0)].targetId;
            calledActorTask = lbl_80309700[C(callWork, 0)];
            if (calledActorTask != 0) bActorBuildModelFileName((char *)A(callWork, 0xA), H(WORK(calledActorTask), 2), H(WORK(calledActorTask), 0));
        } else {
            bActorBuildModelFileName((char *)A(callWork, 0xA), H(P(callWork, 0x20), 0x18), H(P(callWork, 0x20), 0x16));
        }
        STATE(task) = bIsMldLoadedByName((char *)A(callWork, 0xA)) != 0 || lbl_80347394 != 0 ? 3 : 12;
        break;
    case 3:
        if (H(callWork, 8) < H(P(callWork, 0x20), 0x14)) break;
        if (lbl_80347394 != 0) {
            void *loaderWork = WORK(lbl_80347394);
            if (H(loaderWork, 0x22) < 8) {
                bActorLoadStdFromDirectory(resourcePathPool + 0x48, (char *)A(callWork, 0xA));
                H(loaderWork, 0x22) = bActorFindFirstEmptyTaskSlot();
                B(callWork, 0) = H(loaderWork, 0x22) - 1;
                STATE(task) = 1;
            } else STATE(task) = 250;
            break;
        }
        calledActorTask = lbl_80309700[C(callWork, 0)];
        if (calledActorTask == 0) { STATE(task) = 250; break; }
        if (bActorBuildModelFileName((char *)A(callWork, 0xA), H(WORK(calledActorTask), 2), H(WORK(calledActorTask), 0)) != 0) {
            T(lbl_8030A10C, 8) = calledActorTask;
            bActorLoadStdFromCache(resourcePathPool + 0x48, (char *)A(callWork, 0xA));
        }
        STATE(task) = 4;
        break;
    case 6:
        if (H(callWork, 8) < H(P(callWork, 0x20), 0x14)) break;
        if (lbl_80309700[C(callWork, 0)] == 0) { STATE(task) = 250; break; }
        bGetResourceDirectoryForName(modelDirectory, (char *)A(callWork, 0xA));
        sprintf(resourcePath, bEffectResourcePathJoinFormat, modelDirectory, A(callWork, 0xA));
        P(callWork, 0x1C) = fioRequestLoad(resourcePath);
        STATE(task) = 7;
        break;
    case 7:
        if (fioIsLoadDone(P(callWork, 0x1C)) != 1) break;
        P(lbl_8030A10C, 0xF8) = fioTakeLoadedData(P(callWork, 0x1C));
        strcpy(resourceName, (char *)A(callWork, 0xA));
        stripFileExtension(resourceName);
        sprintf(resourcePath, resourcePathPool + 0xC, resourceName);
        P(callWork, 0x1C) = fioRequestLoad(resourcePath);
        STATE(task) = 8;
        break;
    case 8:
        if (fioIsLoadDone(P(callWork, 0x1C)) != 1) break;
        P(lbl_8030A10C, 0xFC) = fioTakeLoadedData(P(callWork, 0x1C));
        strcpy(resourceName, (char *)A(callWork, 0xA));
        stripFileExtension(resourceName);
        sprintf(resourcePath, resourcePathPool + 0x1C, resourceName);
        P(callWork, 0x1C) = fioRequestLoad(resourcePath);
        STATE(task) = 9;
        break;
    case 9:
        if (fioIsLoadDone(P(callWork, 0x1C)) != 1) break;
        P(lbl_8030A10C, 0x100) = fioTakeLoadedData(P(callWork, 0x1C));
        calledActorTask = lbl_80309700[C(callWork, 0)];
        if (calledActorTask == 0) { STATE(task) = 250; break; }
        sprintf(resourceName, resourcePathPool + 0x2C, (s16)bActorResolveBaseModelId(H(WORK(calledActorTask), 2)));
        sprintf(resourcePath, resourcePathPool + 0x3C, resourceName);
        if (dvdFileExists(resourcePath) == 0) { STATE(task) = 11; break; }
        P(callWork, 0x1C) = fioRequestLoad(resourcePath);
        STATE(task) = 10;
        break;
    case 10:
        if (fioIsLoadDone(P(callWork, 0x1C)) != 1) break;
        P(lbl_8030A10C, 0x104) = fioTakeLoadedData(P(callWork, 0x1C));
        bLoadMlkAllEntries(P(lbl_8030A10C, 0x104));
        memFree(P(lbl_8030A10C, 0x104));
        STATE(task) = 11;
        break;
    case 11:
        calledActorTask = lbl_80309700[C(callWork, 0)];
        if (calledActorTask == 0) { STATE(task) = 250; break; }
        T(lbl_8030A10C, 8) = calledActorTask;
        bActorLoadStdFromCache(resourcePathPool + 0x48, (char *)A(callWork, 0xA));
        STATE(task) = 4;
        break;
    case 12:
        if (H(callWork, 8) >= H(P(callWork, 0x20), 0x14)) STATE(task) = 11;
        break;
    case 4:
        STATE(task) = 1;
        break;
    case 1:
        calledActorTask = bActorFindTaskById(B(callWork, 0));
        if (calledActorTask != 0) bCommandDispatchActionRanges(calledActorTask, 30, 40, P(lbl_8030A10C, 0x10), P(lbl_8030A10C, 0x184));
        STATE(task) = lbl_80347394 != 0 ? 250 : 5;
        break;
    case 5:
        if ((s16)bGetMldFileRefCountTotal(1) == 0) {
            lbl_80347378 &= ~BIT(C(callWork, 1));
            STATE(task) = 250;
        }
        break;
    case 250:
        finish(task);
        return;
    }
    H(callWork, 8)++;
}

/* NON_MATCHING: bEffectPlacedModelOrSpriteTask - Parameter reload and scalar/loop rotation probes retain different motion/draw temporaries and scheduling; fade cutoff, motion state and both rendering paths were reviewed. */
void bEffectPlacedModelOrSpriteTask(UnkTask *task)
{
    void *modelWork = WORK(task), *effectWork = P(modelWork, 0x4C);
    void *ownerActor = ACTOR(T(effectWork, 4));
    s32 drawEnabled = 1, spriteKind;
    f32 alphaDelta, lastMotionFrame;
    u8 drawState[0x28], savedDrawFlags;
    s16 uvStep[2];
    void *shapeMotion;
    if ((W(ownerActor, 0xEC) & 0x100) && bActorModelFileNameToPartyIndex(A(P(WORK(T(effectWork, 4)), 0x10), 0xC)) < 0 && STATE(task) != 5) STATE(task) = 4;
    switch (STATE(task)) {
    case 0:
        STATE(task) = 1;
        /* fall through */
    case 1:
        if (H(effectWork, 0) < H(P(effectWork, 0x68), 0x14)) break;
        bEffectCreatePlacementMatrix(I(P(effectWork, 0x68), 0x10), T(effectWork, 4), H(P(effectWork, 0x68), 0x1E), A(effectWork, 8));
        I(modelWork, 0x28) = (s32)(182.04444885253906f * F(P(effectWork, 0x68), 0x2C));
        I(modelWork, 0x2C) = (s32)(182.04444885253906f * F(P(effectWork, 0x68), 0x30));
        I(modelWork, 0x30) = (s32)(182.04444885253906f * F(P(effectWork, 0x68), 0x34));
        F(effectWork, 0xC) = H(effectWork, 0) >= H(P(effectWork, 0x68), 0x18) && H(P(effectWork, 0x68), 0x1A) != 0 ? -1.0f + 1.0f / (f32)H(P(effectWork, 0x68), 0x1A) : -1.0f;
        vecCopy(A(P(effectWork, 0x68), 0x164), A(modelWork, 0x34));
        H(effectWork, 0x18) = H(P(effectWork, 0x68), 0x162);
        H(effectWork, 0x1A) = H(P(effectWork, 0x68), 0x17E);
        mldGetRecordMotion(P(P(modelWork, 0x10), 8), A(modelWork, 0xC), 0, H(modelWork, 0x16));
        P(effectWork, 0x2C) = P(modelWork, 0xC);
        F(effectWork, 0x40) = F(P(effectWork, 0x68), 0x184);
        if (H(P(effectWork, 0x68), 0x180) != 0 || H(P(effectWork, 0x68), 0x182) != 0) {
            nodeFindLastModelNode(P(modelWork, 0), A(effectWork, 0x28));
            modelSetTextureWrapFlags(P(modelWork, 0), 0);
        }
        vecCopy(A(P(effectWork, 0x68), 0x20), A(effectWork, 0x1C));
        if (H(P(effectWork, 0x68), 0x18E) >= H(P(effectWork, 0x68), 0x190)) H(P(effectWork, 0x68), 0x190) = H(P(effectWork, 0x68), 0x16);
        STATE(task) = 3;
        break;
    case 3: case 4:
        alphaDelta = F(effectWork, 0xC) > F(ownerActor, 0x164) ? F(ownerActor, 0x164) : F(effectWork, 0xC);
        if (STATE(task) == 4 && alphaDelta <= -0.8f) { STATE(task) = 5; return; }
        if (H(ownerActor, 6) == 30) {
            if (H(ownerActor, 8) == 2) {
                if (W(ownerActor, 0xF0) & 0x10000000) {
                    if (H(effectWork, 2) > 0) drawEnabled = 0;
                    else H(effectWork, 2)++;
                }
            } else if (H(ownerActor, 8) == 3 || H(ownerActor, 8) == 4) { H(effectWork, 2) = 0; drawEnabled = 0; }
        }
        vecCopy(A(effectWork, 0x1C), A(effectWork, 0x54));
        if ((W(P(effectWork, 0x68), 0x10) & 0x04000000) || P(modelWork, 0) == 0) {
            if (P(modelWork, 0xC) != 0) {
                if (trackAdvanceVec3Keyframes(A(effectWork, 0x2C)) == 1 && !(W(P(effectWork, 0x68), 0x10) & 0x08000000)) {
                    F(effectWork, 0x44) = 0.0f;
                    W(effectWork, 0x38) = 0;
                }
                vecCopy(A(effectWork, 0x48), A(effectWork, 0x1C));
                vecAddAssign(A(effectWork, 0x54), A(effectWork, 0x1C));
            }
        }
        if (H(effectWork, 0) >= H(P(effectWork, 0x68), 0x18) && F(effectWork, 0xC) < 0.0f && H(effectWork, 0) < H(P(effectWork, 0x68), 0x16)) {
            F(effectWork, 0xC) += 1.0f / (f32)H(P(effectWork, 0x68), 0x1A);
            if (F(effectWork, 0xC) > 0.0f) F(effectWork, 0xC) = 0.0f;
        }
        switch (W(P(effectWork, 0x68), 0x10) & 15) {
        case 3: bActorCalcSceneLineNodeOffsetPosition(A(P(effectWork, 0x68), 0x20), A(modelWork, 0x1C), T(effectWork, 4)); break;
        case 0:
            taskLocalToWorldPoint(A(P(effectWork, 0x68), 0x20), A(modelWork, 0x1C), T(effectWork, 4));
            W(effectWork, 8) = 0;
            break;
        default: vecCopy(A(effectWork, 0x1C), A(modelWork, 0x1C)); break;
        }
        vecCopy(A(effectWork, 0x54), A(effectWork, 0x1C));
        if ((W(P(effectWork, 0x68), 0x10) & 15) != 3 && H(effectWork, 0) >= H(P(effectWork, 0x68), 0x18E) && H(effectWork, 0) < H(P(effectWork, 0x68), 0x190)) {
            F(effectWork, 0x1C) += F(P(effectWork, 0x68), 0x13C);
            F(effectWork, 0x20) += F(P(effectWork, 0x68), 0x140);
            F(effectWork, 0x24) += F(P(effectWork, 0x68), 0x144);
        }
        if (H(P(effectWork, 0x68), 0x188) == H(P(effectWork, 0x68), 0x18A) || (H(P(effectWork, 0x68), 0x18A) > H(effectWork, 0) && H(P(effectWork, 0x68), 0x188) <= H(effectWork, 0))) {
            I(modelWork, 0x28) += (s32)(182.04444885253906f * F(P(effectWork, 0x68), 0x148));
            I(modelWork, 0x2C) += (s32)(182.04444885253906f * F(P(effectWork, 0x68), 0x14C));
            I(modelWork, 0x30) += (s32)(182.04444885253906f * F(P(effectWork, 0x68), 0x150));
        }
        if (H(effectWork, 0x18) > 0 && H(effectWork, 0) >= H(P(effectWork, 0x68), 0x160)) {
            F(modelWork, 0x34) += F(P(effectWork, 0x68), 0x154);
            F(modelWork, 0x38) += F(P(effectWork, 0x68), 0x158);
            F(modelWork, 0x3C) += F(P(effectWork, 0x68), 0x15C);
            H(effectWork, 0x18)--;
        }
        if (H(effectWork, 0x1A) > 0 && H(effectWork, 0) >= H(P(effectWork, 0x68), 0x17C)) {
            F(modelWork, 0x34) += F(P(effectWork, 0x68), 0x170);
            F(modelWork, 0x38) += F(P(effectWork, 0x68), 0x174);
            F(modelWork, 0x3C) += F(P(effectWork, 0x68), 0x178);
            H(effectWork, 0x1A)--;
        }
        if (F(modelWork, 0x34) < 0.0f) F(modelWork, 0x34) = 0.0f;
        if (F(modelWork, 0x38) < 0.0f) F(modelWork, 0x38) = 0.0f;
        if (F(modelWork, 0x3C) < 0.0f) F(modelWork, 0x3C) = 0.0f;
        H(effectWork, 0x10) = animLookupFrameIndex(H(effectWork, 0), A(P(effectWork, 0x68), 0x38), H(P(effectWork, 0x68), 0x138), H(P(effectWork, 0x68), 0x13A));
        if (P(modelWork, 0xC) != 0 && !(W(P(modelWork, 0x10), 0x3C) & 0x40000000)) {
            F(effectWork, 0x14) += F(P(effectWork, 0x68), 0x184);
            lastMotionFrame = (f32)W(P(modelWork, 0xC), 4) - 1.0f;
            if (F(effectWork, 0x14) >= lastMotionFrame) F(effectWork, 0x14) = W(P(effectWork, 0x68), 0x10) & 0x08000000 ? lastMotionFrame : 0.0f;
        }
        if (H(P(effectWork, 0x68), 0x180) != 0 || H(P(effectWork, 0x68), 0x182) != 0) {
            if (I(effectWork, 0x64) != 0 || !(W(P(modelWork, 0x10), 0x3C) & 0x80000000)) {
                if (I(effectWork, 0x64) == 0 && (W(P(effectWork, 0x68), 0x10) & 0x20)) {
                    W(effectWork, 0x64) = 1;
                    W(P(modelWork, 0x10), 0x3C) |= 0x80000000;
                }
                uvStep[0] = H(P(effectWork, 0x68), 0x180); uvStep[1] = H(P(effectWork, 0x68), 0x182);
                modelScrollStripUv(P(effectWork, 0x28), uvStep, 0);
            }
        }
        if ((W(P(effectWork, 0x68), 0x10) & 0x04000000) || P(modelWork, 0) == 0) {
            spriteKind = (W(P(effectWork, 0x68), 0x10) & 0x20000000) != 0;
            if (H(effectWork, 0x10) < 0) H(effectWork, 0x10) = 0;
            if (drawEnabled) spriteDrawObjectQuad(spriteKind, modelWork, H(effectWork, 0x10), P(effectWork, 8), H(P(effectWork, 0x68), 0x18C), bEffectGetSpriteDepthLayer(W(P(effectWork, 0x68), 0x10)), alphaDelta);
        } else {
            drawStateInitDefault(drawState);
            savedDrawFlags = B(modelWork, 0x44);
            bEffectApplyDrawState(drawState, W(P(effectWork, 0x68), 0x10), A(modelWork, 0x44), alphaDelta);
            if (drawStatePush(drawState) != 0) {
                texSetTextureListIfNotEmpty(P(modelWork, 8));
                shapeMotion = 0;
                mldGetRecordMotion(P(P(modelWork, 0x10), 8), &shapeMotion, 1, H(modelWork, 0x16));
                if (drawEnabled) drawTransformedObjectFacing(modelWork, H(effectWork, 0x10), P(effectWork, 8), P(modelWork, 0xC), shapeMotion, (W(P(effectWork, 0x68), 0x10) & 0x2000) != 0, F(effectWork, 0x14));
                drawStatePop(0);
            }
            B(modelWork, 0x44) = savedDrawFlags;
        }
        break;
    case 5:
        if (I(effectWork, 0x64) != 0) W(P(modelWork, 0x10), 0x3C) &= ~0x80000000;
        bEffectFreePlacementMatrix(I(P(effectWork, 0x68), 0x10), T(effectWork, 4), H(P(effectWork, 0x68), 0x1E), A(effectWork, 8));
        memFree(effectWork);
        finish(task);
        return;
    }
    H(effectWork, 0)++;
}

void bEffectActorNodeUvScrollTask(UnkTask *task)
{
    void *effectWork = WORK(task), *ownerActor;
    s16 uvStep[2];
    switch (STATE(task)) {
    case 0:
        ownerActor = ACTOR(T(effectWork, 4));
        P(effectWork, 8) = A(P(ownerActor, 0x154), H(P(effectWork, 0xC), 0x18) * 0x34);
        nodeSetTextureWrapFlags(P(effectWork, 8), 0);
        B(effectWork, 0) = B(ownerActor, 0);
        STATE(task) = 1;
        /* fall through */
    case 1:
        if (bActorIsTaskRegistered(C(effectWork, 0)) == 0) { STATE(task) = 250; break; }
        uvStep[0] = H(P(effectWork, 0xC), 0x1A); uvStep[1] = H(P(effectWork, 0xC), 0x1C);
        modelScrollStripUv(P(effectWork, 8), uvStep, 0);
        break;
    case 249: case 250:
        finish(task);
        return;
    }
    bEffectCheckRestoreAbort(P(effectWork, 0xC), &STATE(task));
}

/* NON_MATCHING: bEffectSpinningModelParticleTask - Explicit bounce branches improve the ternary form, but address temporaries, floating-point register allocation and scheduling still differ; random-axis selection and state restoration are preserved. */
void bEffectSpinningModelParticleTask(UnkTask *task)
{
    void *modelWork = WORK(task), *particleWork = P(modelWork, 0x4C);
    u8 drawState[0x28], savedDrawFlags;
    f32 rotationStepDegrees = 0.0f;
    s32 rotationAxis;
    switch (STATE(task)) {
    case 0:
        bRetainMldFileId(I(particleWork, 0x1DC));
        F(modelWork, 0x34) = F(particleWork, 0x34);
        F(modelWork, 0x38) = F(particleWork, 0x34);
        F(modelWork, 0x3C) = F(particleWork, 0x34);
        I(modelWork, 0x28) += (s32)(182.04444885253906f * F(particleWork, 0x98));
        I(modelWork, 0x2C) += (s32)(182.04444885253906f * F(particleWork, 0x9C));
        I(modelWork, 0x30) += (s32)(182.04444885253906f * F(particleWork, 0xA0));
        STATE(task) = 1;
        W(WORK(task), 0x50) = W(particleWork, 0x1DC);
        I(WORK(task), 0x54) = -1;
        /* fall through */
    case 1:
        if (H(particleWork, 0) < H(particleWork, 2)) break;
        STATE(task) = 2;
        vecCopy(A(particleWork, 0x14), A(particleWork, 0x20));
        /* fall through */
    case 2:
        I(modelWork, 0x28) += (s32)(182.04444885253906f * F(particleWork, 0x98));
        I(modelWork, 0x2C) += (s32)(182.04444885253906f * F(particleWork, 0x9C));
        I(modelWork, 0x30) += (s32)(182.04444885253906f * F(particleWork, 0xA0));
        F(particleWork, 8) += F(particleWork, 0x20);
        F(particleWork, 0xC) += F(particleWork, 0x24);
        F(particleWork, 0x10) += F(particleWork, 0x28);
        F(particleWork, 0x20) *= F(particleWork, 0x30);
        F(particleWork, 0x24) += F(particleWork, 0x2C);
        F(particleWork, 0x28) *= F(particleWork, 0x30);
        if (H(particleWork, 0) >= H(particleWork, 4)) {
            if (B(particleWork, 0x48) <= B(particleWork, 0x49)) { B(particleWork, 0x48) = 0; STATE(task) = 250; }
            else B(particleWork, 0x48) -= B(particleWork, 0x49);
        }
        if (W(particleWork, 0x40) & 0x80000000) {
            getGroundHeight(A(modelWork, 0x20), F(particleWork, 8), F(particleWork, 0x10));
            if (F(modelWork, 0x20) >= F(particleWork, 0xC)) {
                F(particleWork, 0xC) = F(modelWork, 0x20);
                if (F(particleWork, 0x18) < 0.0f) {
                    if (F(particleWork, 0x50) != 0.0f) F(particleWork, 0x24) *= F(particleWork, 0x50);
                    else F(particleWork, 0x24) *= F(particleWork, 0x30);
                } else {
                    if (F(particleWork, 0x50) != 0.0f) F(particleWork, 0x24) = F(particleWork, 0x18) * F(particleWork, 0x50);
                    else F(particleWork, 0x24) = F(particleWork, 0x18) * F(particleWork, 0x30);
                }
                if (F(particleWork, 0x24) < 0.0f) F(particleWork, 0x24) *= -1.0f;
                F(particleWork, 0xC) = 0.0f;
                H(particleWork, 0x4A)++;
            }
            if (W(particleWork, 0x40) & 0x00400000) {
                if (F(particleWork, 0x98) != 0.0f) { rotationStepDegrees = F(particleWork, 0x98); F(particleWork, 0x98) = 0.0f; }
                else if (F(particleWork, 0x9C) != 0.0f) { rotationStepDegrees = F(particleWork, 0x9C); F(particleWork, 0x9C) = 0.0f; }
                else if (F(particleWork, 0xA0) != 0.0f) { rotationStepDegrees = F(particleWork, 0xA0); F(particleWork, 0xA0) = 0.0f; }
                rotationAxis = rand() % 3;
                switch (rotationAxis) {
                case 0: F(particleWork, 0x98) = rotationStepDegrees; break;
                case 1: F(particleWork, 0x9C) = rotationStepDegrees; break;
                case 2: F(particleWork, 0xA0) = rotationStepDegrees; break;
                }
            }
        }
        vecCopy(A(particleWork, 8), A(modelWork, 0x1C));
        if (W(WORK(task), 0x50) == 0x1D3C61) { bEffectParticleSavedDrawFlags[0] = drawGetObjectFlags(); drawSetObjectFlags(0x01004000); }
        drawStateInitDefault(drawState);
        savedDrawFlags = B(modelWork, 0x44);
        bEffectApplyDrawState(drawState, W(particleWork, 0x44), A(modelWork, 0x44), -1.0f + (f32)B(particleWork, 0x48) / 255.0f);
        if (drawStatePush(drawState) != 0) {
            texSetTextureListIfNotEmpty(P(modelWork, 8));
            drawTransformedObjectFacing(modelWork, -1, 0, 0, 0, 0, 0.0f);
            drawStatePop(0);
        }
        B(modelWork, 0x44) = savedDrawFlags;
        if (W(WORK(task), 0x50) == 0x1D3C61) drawSetObjectFlags(bEffectParticleSavedDrawFlags[0]);
        break;
    case 249: case 250:
        bFreeMldFileId(I(particleWork, 0x1DC));
        memFree(particleWork);
        finish(task);
        return;
    }
    H(particleWork, 0)++;
    if ((W(particleWork, 0x40) & 0x20000000) && H(particleWork, 0x4A) >= H(particleWork, 0x4C)) H(particleWork, 0) = H(particleWork, 4);
    bEffectCheckRestoreAbort(A(particleWork, 0x1E0), &STATE(task));
}

void bEffectActorIdMotionBindTask(UnkTask *task)
{
    void *modelWork = WORK(task), *bindingWork = P(modelWork, 0x4C);
    void *boundActor = 0;
    UnkTask *boundActorTask = bActorFindTaskById((s8)H(P(bindingWork, 0x34), 0x18));
    u8 drawState[0x28];
    if (boundActorTask != 0) boundActor = ACTOR(boundActorTask);
    switch (STATE(task)) {
    case 0:
        if (boundActorTask == 0) { STATE(task) = 3; return; }
        bRetainMldFileId(I(P(bindingWork, 0x34), 8));
        bEffectAllocNodeMatrix(P(modelWork, 0), 0, A(bindingWork, 8));
        mldGetRecordMotion(P(P(modelWork, 0x10), 8), A(modelWork, 0xC), 0, H(modelWork, 0x16));
        vecCopy(A(P(bindingWork, 0x34), 0x1C), A(modelWork, 0x1C));
        I(modelWork, 0x28) = (s32)(182.04444885253906f * F(P(bindingWork, 0x34), 0x28));
        I(modelWork, 0x2C) = (s32)(182.04444885253906f * F(P(bindingWork, 0x34), 0x2C));
        I(modelWork, 0x30) = (s32)(182.04444885253906f * F(P(bindingWork, 0x34), 0x30));
        STATE(task) = 1;
        W(WORK(task), 0x50) = W(P(bindingWork, 0x34), 8);
        I(WORK(task), 0x54) = -1;
        break;
    case 1:
        if (boundActorTask == 0) { STATE(task) = 250; return; }
        if (H(bindingWork, 0) < H(P(bindingWork, 0x34), 0x38)) break;
        if (!(W(boundActor, 0xF0) & 0x40000000)) {
            vecCopy(A(WORK(boundActorTask), 0x1C), A(bindingWork, 0x1C));
            copyAngles(A(WORK(boundActorTask), 0x28), A(bindingWork, 0x28));
            W(boundActor, 0xF0) |= 0x40000000;
            W(bindingWork, 0x38) = 1;
        } else W(bindingWork, 0x38) = 0;
        P(boundActor, 0x1FC) = P(bindingWork, 8);
        STATE(task) = 2;
        /* fall through */
    case 2:
        if (boundActorTask == 0) { STATE(task) = 250; return; }
        if (P(modelWork, 0xC) != 0) {
            F(bindingWork, 0xC) += F(P(bindingWork, 0x34), 0x34);
            if (F(bindingWork, 0xC) >= (f32)W(P(modelWork, 0xC), 4) - 1.0f) {
                if (W(P(bindingWork, 0x34), 0x10) & 0x08000000) F(bindingWork, 0xC) = (f32)W(P(modelWork, 0xC), 4) - 1.0f;
                else F(bindingWork, 0xC) = 0.0f;
            }
        }
        if (H(bindingWork, 0) < H(P(bindingWork, 0x34), 0x3A)) break;
        W(boundActor, 0x1FC) = 0;
        if (I(bindingWork, 0x38) != 0) {
            vecCopy(A(bindingWork, 0x1C), A(WORK(boundActorTask), 0x1C));
            copyAngles(A(bindingWork, 0x28), A(WORK(boundActorTask), 0x28));
            W(boundActor, 0xF0) &= ~0x40000000;
        }
        STATE(task) = 250;
        break;
    case 249:
        if (boundActor != 0) W(boundActor, 0x1FC) = 0;
        /* fall through */
    case 250:
        bFreeMldFileId(I(P(bindingWork, 0x34), 8));
        bEffectFreeNodeMatrix(P(modelWork, 0), 0, A(bindingWork, 8));
        memFree(bindingWork);
        finish(task);
        return;
    case 3:
        memFree(bindingWork);
        finish(task);
        return;
    }
    drawStateInitDefault(drawState);
    if (drawStatePush(drawState) != 0) {
        texSetTextureListIfNotEmpty(P(modelWork, 8));
        drawTransformedObjectFacing(modelWork, -1, 0, P(modelWork, 0xC), 0, 0, F(bindingWork, 0xC));
        drawStatePop(0);
    }
    H(bindingWork, 0)++;
    bEffectCheckRestoreAbort(P(bindingWork, 0x34), &STATE(task));
}

/* NON_MATCHING: bEffectActorMaterialAlphaTask - Signed 16-bit, unsigned 16-bit and 32-bit quotient probes retain a different quotient/accumulator register assignment; fade-out branches and the 16-bit comparison are preserved. */
void bEffectActorMaterialAlphaTask(UnkTask *task)
{
    void *fadeWork = WORK(task), *ownerActor = ACTOR(T(fadeWork, 0x50));
    s32 alphaStep;
    switch (STATE(task)) {
    case 0:
        if (H(fadeWork, 0x4C) >= H(P(fadeWork, 0x54), 0x14)) {
            alphaStep = H(P(fadeWork, 0x54), 0x18);
            if ((s16)alphaStep != 0) {
                alphaStep = B(P(fadeWork, 0x54), 0x1C) / (s16)alphaStep;
                if ((u16)(B(fadeWork, 0x4E) + (u16)alphaStep) >= B(P(fadeWork, 0x54), 0x1C)) { B(fadeWork, 0x4E) = B(P(fadeWork, 0x54), 0x1C); STATE(task) = 1; }
                else B(fadeWork, 0x4E) += (u8)alphaStep;
                if (B(fadeWork, 0x4E) >= B(P(fadeWork, 0x54), 0x1C)) STATE(task) = 1;
            } else { STATE(task) = 1; B(fadeWork, 0x4E) = B(P(fadeWork, 0x54), 0x1C); }
        }
        if (B(fadeWork, 0x4E) > 254) B(fadeWork, 0x4E) = 254;
        bModelReplaceDiffuseOnlyMaterialColors(P(WORK(T(fadeWork, 0x50)), 0), 0xFFFFFF00 | B(fadeWork, 0x4E), -1, 0);
        B(WORK(T(fadeWork, 0x50)), 0x44) = 4;
        break;
    case 1:
        if (bActorTestStatusFlags(B(ownerActor, 0), 0x10) != 0) break;
        bModelReplaceDiffuseOnlyMaterialColors(P(WORK(T(fadeWork, 0x50)), 0), 0xFFFFFF00, -1, 0);
        B(WORK(T(fadeWork, 0x50)), 0x44) = 0;
        STATE(task) = 3;
        break;
    case 2:
        if (B(fadeWork, 0x4E) > 10) B(fadeWork, 0x4E) -= 10;
        else B(fadeWork, 0x4E) = 0;
        if (B(fadeWork, 0x4E) == 0) {
            B(fadeWork, 0x4E) = 0;
            B(WORK(T(fadeWork, 0x50)), 0x44) = 0;
            STATE(task) = 3;
        }
        bModelReplaceDiffuseOnlyMaterialColors(P(WORK(T(fadeWork, 0x50)), 0), 0xFFFFFF00 | B(fadeWork, 0x4E), -1, 0);
        break;
    case 3:
        finish(task);
        return;
    }
    H(fadeWork, 0x4C)++;
}

/* NON_MATCHING: bEffectActorTextureCopyFadeTask - Explicit descriptor-word copies improve memcpy probes, but allocation and scheduling differ; published pointers, motion submission and delayed cleanup follow the reference. */
void bEffectActorTextureCopyFadeTask(UnkTask *task)
{
    void *textureCopyWork = WORK(task), *actorWork = WORK(T(textureCopyWork, 4)), *actorState = P(actorWork, 0x4C);
    s16 textureIndex;
    if ((W(actorState, 0xEC) & 0x100) && bActorModelFileNameToPartyIndex(A(P(actorWork, 0x10), 0xC)) < 0) STATE(task) = 4;
    switch (STATE(task)) {
    case 0:
        bRetainMldFileId(I(P(textureCopyWork, 0x60), 8));
        STATE(task) = 1;
        /* fall through */
    case 1:
        if (H(textureCopyWork, 0) < H(P(textureCopyWork, 0x60), 0x14)) break;
        if (P(actorState, 0x1F4) == 0) {
            memAllocFilled(A(actorState, 0x1F4), 8, 0);
            W(P(actorState, 0x1F4), 0) = W(P(actorWork, 8), 0);
            W(P(actorState, 0x1F4), 4) = W(P(actorWork, 8), 4);
            memAllocFilled(P(actorState, 0x1F4), W(P(actorWork, 8), 4) * 12, 0);
            memcpy(P(P(actorState, 0x1F4), 0), P(P(actorWork, 8), 0), W(P(actorWork, 8), 4) * 12);
            for (textureIndex = 0; (u32)(s32)textureIndex < W(P(actorWork, 8), 4); textureIndex++) {
                void *textureEntry = A(P(P(actorState, 0x1F4), 0), textureIndex * 12);
                void *replacementTextureEntry = P(P(textureCopyWork, 0x1C), 0);
                W(textureEntry, 0) = W(replacementTextureEntry, 0);
                W(textureEntry, 4) = W(replacementTextureEntry, 4);
                W(textureEntry, 8) = W(replacementTextureEntry, 8);
            }
        }
        F(textureCopyWork, 8) = -1.0f + (f32)B(P(textureCopyWork, 0x60), 0x1C) / 255.0f;
        bEffectInitFadeIn(A(textureCopyWork, 8), H(P(textureCopyWork, 0x60), 0x4E));
        STATE(task) = 2;
        if (W(P(textureCopyWork, 0x60), 0x10) & 0x80000000) F(textureCopyWork, 0xC) = F(actorState, 0x68);
        nodeCopyFlagsByMask(P(P(actorWork, 0x10), 0x2C), P(actorState, 0x158), H(actorWork, 0x14), A(P(textureCopyWork, 0x60), 0x2C), 0x100);
        /* fall through */
    case 2:
        if (H(textureCopyWork, 0) < H(P(textureCopyWork, 0x60), 0x14) + H(P(textureCopyWork, 0x60), 0x4E)) bEffectStepFadeIn(&F(textureCopyWork, 8), H(P(textureCopyWork, 0x60), 0x4E));
        F(actorState, 0x160) = F(textureCopyWork, 8);
        W(actorState, 0xF0) |= 0x1000;
        if (F(textureCopyWork, 8) == 0.0f) { W(actorState, 0xF0) &= ~0x1000; W(actorState, 0xEC) |= 0x400; W(actorState, 0xF0) |= 0x800; }
        if (F(textureCopyWork, 8) >= 0.0f) STATE(task) = 3;
        if (bShouldKeepMldFileId(I(P(textureCopyWork, 0x60), 8)) != 0 && F(textureCopyWork, 8) >= 0.0f) bFreeMldFileId(I(P(textureCopyWork, 0x60), 8));
        break;
    case 3:
        if (bActorTestStatusFlags(B(actorState, 0), 0x4000) == 0) {
            if (lbl_8034733C != 4 || H(actorState, 6) == 14) STATE(task) = 4;
        }
        if (lbl_8034733C == 7) STATE(task) = 4;
        break;
    case 4:
        bActorClearTextureOverride(T(textureCopyWork, 4));
        STATE(task) = 250;
        /* fall through */
    case 250:
        finish(task);
        return;
    }
    H(textureCopyWork, 0)++;
}

/* NON_MATCHING: bEffectScreenBlurTask - Explicit resource-ID branches and scalar callback-record stores retain different scheduling and registers; early returns and distinct release paths are preserved. */
void bEffectScreenBlurTask(UnkTask *task)
{
    void *modelWork = 0;
    void *blurWork = WORK(task);
    if (P(blurWork, 0) != 0) modelWork = blurWork;
    switch (STATE(task)) {
    case 0:
        if (I(P(blurWork, 0xB4), 8) != 0) bRetainMldFileId(I(P(blurWork, 0xB4), 8));
        else bRetainMldFileId(1);
        if (modelWork != 0) {
            I(modelWork, 0x28) = (s32)(182.04444885253906f * F(P(blurWork, 0xB4), 0x30));
            I(modelWork, 0x2C) = (s32)(182.04444885253906f * F(P(blurWork, 0xB4), 0x34));
            I(modelWork, 0x30) = (s32)(182.04444885253906f * F(P(blurWork, 0xB4), 0x38));
        }
        STATE(task) = 1;
        if (bEffectEnsureScreenCapture() == 0) { STATE(task) = 3; return; }
        /* fall through */
    case 1:
        if (H(blurWork, 0x50) != H(P(blurWork, 0xB4), 0x18)) break;
        if (bEffectEnsureScreenCapture() == 0) { STATE(task) = 3; return; }
        W(lbl_8030A10C, 0x6C) |= 0x40000000;
        W(blurWork, 0x60) = 0;
        P(blurWork, 0x5C) = modelWork;
        F(blurWork, 0x6C) = 0.0f;
        F(blurWork, 0x78) = F(blurWork, 0x74) = F(blurWork, 0x70) = 1.0f;
        bEnqueueDrawCallback(drawModelOrTexturedQuad, A(blurWork, 0x5C), 0);
        W(blurWork, 0x8C) = 0;
        P(blurWork, 0x88) = modelWork;
        F(blurWork, 0x98) = F(P(blurWork, 0xB4), 0x2C);
        if (F(blurWork, 0x98) < -1.0f) F(blurWork, 0x98) = -1.0f;
        if (F(blurWork, 0x98) > 0.0f) F(blurWork, 0x98) = 0.0f;
        F(blurWork, 0x9C) = 1.0f + F(P(blurWork, 0xB4), 0x20);
        F(blurWork, 0xA0) = 1.0f + F(P(blurWork, 0xB4), 0x24);
        F(blurWork, 0xA4) = 1.0f;
        STATE(task) = 2;
        F(blurWork, 0x58) = H(P(blurWork, 0xB4), 0x1E) != 0 ? F(P(blurWork, 0xB4), 0x28) : F(P(blurWork, 0xB4), 0x2C);
        break;
    case 2:
        if (H(blurWork, 0x50) == H(P(blurWork, 0xB4), 0x1E) && H(P(blurWork, 0xB4), 0x1E) != 0) W(lbl_8030A10C, 0x6C) &= ~0x40000000;
        if (H(blurWork, 0x50) >= H(P(blurWork, 0xB4), 0x18)) {
            bEnqueueDrawCallback(drawModelOrTexturedQuad, A(blurWork, 0x88), 0x80000000);
            if (W(lbl_8030A10C, 0x6C) & 0x40000000) bEnqueueDrawCallback(drawModelOrTexturedQuad, A(blurWork, 0x5C), 0);
        }
        if (H(blurWork, 0x50) >= H(P(blurWork, 0xB4), 0x1A) + (s16)(s32)(-1.0f * (1.0f / F(blurWork, 0x58)))) {
            W(lbl_8030A10C, 0x6C) &= ~0x40000000;
            STATE(task) = 4;
        }
        if (H(blurWork, 0x50) >= H(P(blurWork, 0xB4), 0x1A)) {
            F(blurWork, 0x98) += F(blurWork, 0x58);
            if (F(blurWork, 0x98) < -1.0f) F(blurWork, 0x98) = -1.0f;
            if (F(blurWork, 0x98) > 0.0f) F(blurWork, 0x98) = 0.0f;
        }
        break;
    case 249:
        W(lbl_8030A10C, 0x6C) &= ~0x40000000;
        /* fall through */
    case 4:
        texReleaseScreenCapture();
        /* fall through */
    case 3:
        if (I(P(blurWork, 0xB4), 8) != 0) bFreeMldFileId(I(P(blurWork, 0xB4), 8));
        else bFreeMldFileId(1);
        if (W(P(blurWork, 0xB4), 0x10) & 0x8000) W(lbl_8030A10C, 0x6C) |= 0x800;
        finish(task);
        return;
    case 5:
        texReleaseScreenCapture();
        if (W(P(blurWork, 0xB4), 0x10) & 0x8000) W(lbl_8030A10C, 0x6C) |= 0x800;
        finish(task);
        return;
    }
    H(blurWork, 0x50)++;
    bEffectCheckRestoreAbort(P(blurWork, 0xB4), &STATE(task));
}

void bEffectResourceMotionPauseTask(UnkTask *task)
{
    void *pauseWork = WORK(task);
    switch (STATE(task)) {
    case 0:
        bRetainMldFileId(I(pauseWork, 0x5C));
        STATE(task) = 1;
        /* fall through */
    case 1:
        if (H(pauseWork, 0) < H(pauseWork, 0x68)) break;
        W(P(pauseWork, 0x18), 0x3C) |= 0x40000000;
        STATE(task) = 2;
        /* fall through */
    case 2:
        if (H(pauseWork, 0) < H(pauseWork, 0x6A)) break;
        W(P(pauseWork, 0x18), 0x3C) &= ~0x40000000;
        STATE(task) = 250;
        break;
    case 249:
        W(P(pauseWork, 0x18), 0x3C) &= ~0x40000000;
        /* fall through */
    case 250:
        bFreeMldFileId(I(pauseWork, 0x5C));
        finish(task);
        return;
    }
    H(pauseWork, 0)++;
    bEffectCheckRestoreAbort(A(pauseWork, 0x54), &STATE(task));
}

void bEffectTargetMotionBindTask(UnkTask *task)
{
    void *modelWork, *bindingWork, *targetActor = 0;
    UnkTask *targetTask;
    u8 drawState[0x28];

    modelWork = WORK(task);
    bindingWork = P(modelWork, 0x4C);
    targetTask = bActorGetTargetTask(T(bindingWork, 4));
    if (targetTask != 0) targetActor = ACTOR(targetTask);
    switch (STATE(task)) {
    case 0:
        if (targetTask == 0) { STATE(task) = 3; return; }
        bRetainMldFileId(I(P(bindingWork, 0x34), 8));
        bEffectAllocNodeMatrix(P(modelWork, 0), 0, A(bindingWork, 8));
        mldGetRecordMotion(P(P(modelWork, 0x10), 8), A(modelWork, 0xC), 0, H(modelWork, 0x16));
        vecCopy(A(P(bindingWork, 0x34), 0x18), A(bindingWork, 0x10));
        STATE(task) = 1;
        W(WORK(task), 0x50) = W(P(bindingWork, 0x34), 8);
        I(WORK(task), 0x54) = -1;
        break;
    case 1:
        if (targetTask == 0) { STATE(task) = 250; return; }
        if (H(bindingWork, 0) < H(P(bindingWork, 0x34), 0x28)) break;
        if (!(W(targetActor, 0xF0) & 0x40000000)) {
            vecCopy(A(WORK(targetTask), 0x1C), A(bindingWork, 0x1C));
            copyAngles(A(WORK(targetTask), 0x28), A(bindingWork, 0x28));
            W(targetActor, 0xF0) |= 0x40000000;
            W(bindingWork, 0x38) = 1;
        } else W(bindingWork, 0x38) = 0;
        P(targetActor, 0x1FC) = P(bindingWork, 8);
        STATE(task) = 2;
        /* fall through */
    case 2:
        if (targetTask == 0) { STATE(task) = 250; return; }
        vecCopy(A(bindingWork, 0x10), A(modelWork, 0x1C));
        if (P(modelWork, 0xC) != 0) {
            F(bindingWork, 0xC) += F(P(bindingWork, 0x34), 0x24);
            if (F(bindingWork, 0xC) >= (f32)W(P(modelWork, 0xC), 4) - 1.0f) {
                if (W(P(bindingWork, 0x34), 0x10) & 0x08000000) F(bindingWork, 0xC) = (f32)W(P(modelWork, 0xC), 4) - 1.0f;
                else F(bindingWork, 0xC) = 0.0f;
            }
        }
        if (H(bindingWork, 0) < H(P(bindingWork, 0x34), 0x2A)) break;
        W(targetActor, 0x1FC) = 0;
        if (I(bindingWork, 0x38) != 0) {
            vecCopy(A(bindingWork, 0x1C), A(WORK(targetTask), 0x1C));
            copyAngles(A(bindingWork, 0x28), A(WORK(targetTask), 0x28));
            W(targetActor, 0xF0) &= ~0x40000000;
        }
        STATE(task) = 250;
        break;
    case 249:
        if (targetActor != 0) W(targetActor, 0x1FC) = 0;
        /* fall through */
    case 250:
        bFreeMldFileId(I(P(bindingWork, 0x34), 8));
        bEffectFreeNodeMatrix(P(modelWork, 0), 0, A(bindingWork, 8));
        memFree(bindingWork);
        finish(task);
        return;
    case 3:
        memFree(bindingWork);
        finish(task);
        return;
    }
    drawStateInitDefault(drawState);
    if (drawStatePush(drawState) != 0) {
        texSetTextureListIfNotEmpty(P(modelWork, 8));
        drawTransformedObjectFacing(modelWork, -1, 0, P(modelWork, 0xC), 0, 0, F(bindingWork, 0xC));
        drawStatePop(0);
    }
    H(bindingWork, 0)++;
    bEffectCheckRestoreAbort(P(bindingWork, 0x34), &STATE(task));
}

/* NON_MATCHING: bEffectDampedCameraShakeTask - Aggregate and memcpy vector-initialization probes retain different load scheduling; the external second vector shares its symbol with resource strings. */
void bEffectDampedCameraShakeTask(UnkTask *task)
{
    void *shakeWork = WORK(task);
    bEffectVector3 positionOffsets = *(const bEffectVector3 *)bEffectCameraShakeZeroPosition;
    bEffectVector3 rotationOffsets = *(const bEffectVector3 *)lbl_802AD3D4;
    f32 displacement;
    switch (STATE(task)) {
    case 0:
        F(shakeWork, 0xC) = F(P(shakeWork, 0x24), 0x1C);
        F(shakeWork, 0x10) = F(P(shakeWork, 0x24), 0x20);
        F(shakeWork, 0x14) = F(P(shakeWork, 0x24), 0x24);
        F(shakeWork, 0x18) = 0.0f;
        F(shakeWork, 0x1C) = 0.1f;
        UH(shakeWork, 0x20) = oscillatorCountSettleSteps(A(shakeWork, 0xC));
        if (UH(shakeWork, 0x20) > 300) UH(shakeWork, 0x20) = 300;
        STATE(task) = 1;
        /* fall through */
    case 1:
        if (H(shakeWork, 0) >= H(P(shakeWork, 0x24), 0x18)) {
            if (H(shakeWork, 8) >= UH(shakeWork, 0x20)) STATE(task) = 250;
            else {
                oscillatorSampleDampedDisplacement(A(shakeWork, 0xC), H(shakeWork, 8), &displacement);
                if (W(P(shakeWork, 0x24), 0x14) & 0x40000000) positionOffsets.x = displacement;
                if (W(P(shakeWork, 0x24), 0x14) & 0x80000000) positionOffsets.y = displacement;
                if (W(P(shakeWork, 0x24), 0x14) & 0x20000000) positionOffsets.z = displacement;
                bCameraSetNonzeroPositionOffsets(&positionOffsets);
                if (W(P(shakeWork, 0x24), 0x14) & 0x08000000) rotationOffsets.x = displacement;
                if (W(P(shakeWork, 0x24), 0x14) & 0x10000000) rotationOffsets.y = displacement;
                if (W(P(shakeWork, 0x24), 0x14) & 0x04000000) rotationOffsets.z = displacement;
                bCameraSetNonzeroRotationOffsets(&rotationOffsets);
            }
            H(shakeWork, 8)++;
        }
        if (H(P(shakeWork, 0x24), 0x18) < H(P(shakeWork, 0x24), 0x1A) && H(shakeWork, 0) >= H(P(shakeWork, 0x24), 0x1A)) STATE(task) = 250;
        break;
    case 249: case 250:
        bCameraSetNonzeroPositionOffsets(&positionOffsets);
        finish(task);
        return;
    }
    H(shakeWork, 0)++;
    bEffectCheckRestoreAbort(P(shakeWork, 0x24), &STATE(task));
}

void bEffectIdleMotionOverrideTask(UnkTask *task)
{
    void *overrideWork = WORK(task), *actorWork = WORK(T(overrideWork, 4)), *actorState = P(actorWork, 0x4C);
    s16 descriptorIndex;
    switch (STATE(task)) {
    case 0:
        descriptorIndex = bActorFindDescriptorIndex(actorWork, H(P(overrideWork, 0xC), 0x14), H(P(overrideWork, 0xC), 0x16));
        if (descriptorIndex >= 0) {
        if (W(P(overrideWork, 0xC), 0x10) & 0x80000000) W(actorState, 0xF0) |= 0x00040000;
        if (W(P(overrideWork, 0xC), 0x10) & 0x40000000) W(actorState, 0xF0) |= 0x00020000;
        H(actorState, 0x204) = descriptorIndex;
        } else { STATE(task) = 250; break; }
        if (lbl_8034733C == 5) STATE(task) = 1;
        break;
    case 1:
        if (W(actorState, 0x50) & 0x40000000) { STATE(task) = 250; break; }
        if (bActorTestStatusFlags(B(actorState, 0), 2) != 0 || (W(actorState, 0xF0) & 0x00080000)) break;
        if (W(actorState, 0xF0) & 0x04000000) { STATE(task) = 250; break; }
        W(actorState, 0xF0) &= ~0x00040000;
        W(actorState, 0xF0) &= ~0x00020000;
        H(actorState, 0x204) = 0;
        switch (H(actorState, 6)) {
        case 32: case 11: break;
        default: bActorPlayCurrentDescriptorMotion(T(overrideWork, 4)); break;
        }
        STATE(task) = 250;
        break;
    case 250:
        finish(task);
        break;
    }
}

/* NON_MATCHING: bEffectRandomActorPlacementTask - Typed vector indexing and byte-offset angle indexing leave one add operand-order difference after pointer and field probes; signed-byte random indexing is preserved. */
void bEffectRandomActorPlacementTask(UnkTask *task)
{
    void *placementWork = WORK(task), *actorWork = WORK(T(placementWork, 4)), *actorState = P(actorWork, 0x4C);
    s8 positionIndex;
    switch (STATE(task)) {
    case 0:
        switch (UH(P(placementWork, 0x8), 0x10)) {
        case 0:
            W(actorState, 0xF0) |= 0x40000000;
            positionIndex = rand() % UH(P(placementWork, 0x8), 0x12);
            vecCopy(&((bEffectRandomActorPlacementParams *)P(placementWork, 8))->positions[positionIndex], A(WORK(T(placementWork, 4)), 0x1C));
            I(WORK(T(placementWork, 4)), 0x2C) = (s32)(182.04444885253906f * F(P(placementWork, 8), 0x44 + positionIndex * 4));
            break;
        case 1:
            W(actorState, 0xF0) &= ~0x40000000;
            vecCopy(A(actorState, 0x110), A(WORK(T(placementWork, 4)), 0x1C));
            W(WORK(T(placementWork, 4)), 0x2C) = 0;
            break;
        }
        STATE(task) = 250;
        break;
    case 250:
        finish(task);
        break;
    }
}

/* NON_MATCHING: bEffectPreparedActorStreamTask - Indexed and pointer-walk slot-search probes retain different switch allocation and scheduling; failed selection, completion and cancellation preserve distinct release behavior. */
void bEffectPreparedActorStreamTask(UnkTask *task)
{
    void *streamWork = WORK(task), *ownerActor = ACTOR(T(streamWork, 4)), *streamSlot;
    s8 streamSlotIndex = -1, slotIndex;
    s32 slotMatchesActor = 0;
    if (STATE(task) == 0) {
        for (streamSlot = A(lbl_8030A10C, 0xCC), slotIndex = 0; slotIndex < 2; streamSlot = A(streamSlot, 16), slotIndex++) {
            if (C(ownerActor, 0) == C(streamSlot, 4) && P(streamSlot, 0) != 0) {
                if (B(streamSlot, 5) == 5) {
                    if (H(ownerActor, 6) == 1) slotMatchesActor = 1;
                } else if (H(streamSlot, 6) == H(ownerActor, 6) || (H(ownerActor, 6) == 23 && H(streamSlot, 6) == 16)) slotMatchesActor = 1;
                if (slotMatchesActor != 0) { streamSlotIndex = slotIndex; break; }
            }
        }
        if (streamSlotIndex < 0) STATE(task) = 4;
        else H(streamWork, 2) = streamSlotIndex;
    }
    switch (STATE(task)) {
    case 0:
        bRetainMldFileId(1);
        STATE(task) = 1;
        /* fall through */
    case 1:
        if (H(streamWork, 0) < H(P(streamWork, 0x8), 0x1C)) break;
        sndStartPreparedStream(P(lbl_8030A10C, 0xCC + H(streamWork, 2) * 16));
        STATE(task) = 3;
        break;
    case 3:
        if (sndIsHandleActive(P(lbl_8030A10C, 0xCC + H(streamWork, 2) * 16)) != 0) break;
        P(lbl_8030A10C, 0xCC + H(streamWork, 2) * 16) = 0;
        C(lbl_8030A10C, 0xD0 + H(streamWork, 2) * 16) = -1;
        STATE(task) = 250;
        break;
    case 249:
        streamSlot = A(lbl_8030A10C, 0xCC + H(streamWork, 2) * 16);
        if (sndIsHandleActive(P(streamSlot, 0)) != 0) sndStopHandle(P(lbl_8030A10C, 0xCC + H(streamWork, 2) * 16));
        P(lbl_8030A10C, 0xCC + H(streamWork, 2) * 16) = 0;
        C(lbl_8030A10C, 0xD0 + H(streamWork, 2) * 16) = -1;
        /* fall through */
    case 250:
        bFreeMldFileId(1);
        /* fall through */
    case 4:
        finish(task);
        return;
    }
    H(streamWork, 0)++;
    bEffectCheckRestoreAbort(P(streamWork, 8), &STATE(task));
}

/* NON_MATCHING: bEffectArrangeActorsInRingTask - Indexed/pointer registry and parameter-reload probes retain different actor/save-loop allocation; packed saves, indexed restores, optional facing and both faction filters are preserved. */
void bEffectArrangeActorsInRingTask(UnkTask *task)
{
    void *arrangementWork = WORK(task), *ownerActor = ACTOR(T(arrangementWork, 4));
    UnkTask *otherActorTask, *centerTask;
    void *otherActor;
    bEffectVector3 centerPosition, localOffset, worldPosition;
    bEffectAngles3 facingAngles;
    s16 actorIndex, actorCount = 0;
    s32 centerYaw;
    u8 *savedYawCursor;
    f32 angleStepDegrees;
    switch (STATE(task)) {
    case 0:
        C(arrangementWork, 8) = C(arrangementWork, 9) = C(arrangementWork, 0xA) = C(arrangementWork, 0xB) = -1;
        C(arrangementWork, 0xC) = C(arrangementWork, 0xD) = C(arrangementWork, 0xE) = C(arrangementWork, 0xF) = -1;
        for (actorIndex = 0; actorIndex < 12; actorIndex++) {
            otherActorTask = lbl_80309E24[actorIndex];
            if (otherActorTask != 0) {
                otherActor = ACTOR(otherActorTask);
                if (C(ownerActor, 0) != C(otherActor, 0)) {
                    if (W(P(arrangementWork, 0x90), 0x14) & 0x40000000) {
                        if (isOnOpposingSide(B(otherActor, 0), T(arrangementWork, 4)) != 0) B(arrangementWork, 8 + actorCount++) = B(otherActor, 0);
                    } else {
                        if (isOnOpposingSide(B(otherActor, 0), T(arrangementWork, 4)) == 0) B(arrangementWork, 8 + actorCount++) = B(otherActor, 0);
                    }
                }
            }
            if (actorCount >= 8) break;
        }
        STATE(task) = 1;
        break;
    case 1:
        if (H(arrangementWork, 0) < H(P(arrangementWork, 0x90), 0x18)) break;
        angleStepDegrees = 360.0f / (f32)C(P(arrangementWork, 0x90), 0x24);
        centerTask = W(P(arrangementWork, 0x90), 0x14) & 0x80000000 ? bActorGetTargetTask(T(arrangementWork, 4)) : T(arrangementWork, 4);
        vecCopy(A(WORK(centerTask), 0x1C), &centerPosition);
        centerYaw = I(WORK(centerTask), 0x2C);
        savedYawCursor = A(arrangementWork, 0x70);
        for (actorIndex = 0; actorIndex < 8; actorIndex++) {
            if (C(arrangementWork, 8 + actorIndex) < 0) continue;
            otherActorTask = bActorGetTaskByIdOrDefault(B(arrangementWork, 8 + actorIndex));
            otherActor = ACTOR(otherActorTask);
            vecCopy(A(WORK(otherActorTask), 0x1C), A(arrangementWork, 0x10 + actorIndex * 12));
            W(savedYawCursor, 0) = W(WORK(otherActorTask), 0x2C);
            vecCalcRotatedOffset(&localOffset, 0, 0.0f, (f32)actorIndex * angleStepDegrees + F(P(arrangementWork, 0x90), 0x20), F(P(arrangementWork, 0x90), 0x1C));
            taskLocalToWorldPoint(&localOffset, &worldPosition, centerTask);
            vecCopy(&worldPosition, A(WORK(otherActorTask), 0x1C));
            if (W(P(arrangementWork, 0x90), 0x14) & 0x20000000) {
                vecAnglesFromPointsReversed(&facingAngles, &worldPosition, &centerPosition);
                I(WORK(otherActorTask), 0x2C) = facingAngles.y;
            } else I(WORK(otherActorTask), 0x2C) = centerYaw;
            savedYawCursor += 4;
            W(otherActor, 0xF0) |= 0x40000000;
        }
        STATE(task) = 2;
        /* fall through */
    case 2:
        if (H(arrangementWork, 0) != H(P(arrangementWork, 0x90), 0x1A)) break;
        for (actorIndex = 0; actorIndex < 8; actorIndex++) {
            if (C(arrangementWork, 8 + actorIndex) < 0) continue;
            otherActorTask = bActorGetTaskByIdOrDefault(B(arrangementWork, 8 + actorIndex));
            otherActor = ACTOR(otherActorTask);
            vecCopy(A(arrangementWork, 0x10 + actorIndex * 12), A(WORK(otherActorTask), 0x1C));
            W(WORK(otherActorTask), 0x2C) = W(arrangementWork, 0x70 + actorIndex * 4);
            W(otherActor, 0xF0) &= ~0x40000000;
        }
        STATE(task) = 250;
        break;
    case 249: case 250:
        finish(task);
        return;
    }
    H(arrangementWork, 0)++;
    bEffectCheckRestoreAbort(P(arrangementWork, 0x90), &STATE(task));
}

void bActorCheckInputModelNodeHide(u8 actorId)
{
    UnkTask *actorTask = bActorGetTaskByIdOrDefault(actorId);
    void *actorState = ACTOR(actorTask);
    s8 partyIndex = bActorModelFileNameToPartyIndex(A(P(WORK(actorTask), 0x10), 0xC));
    if (partyIndex < 0) return;
    switch (partyIndex) {
    case 0:
        if (!(W(actorState, 0x50) & 0x8000) && bInputHistoryMatchesPattern(0) != 0) {
            nodeHideInBothArrays(P(P(WORK(actorTask), 0x10), 0x2C), P(actorState, 0x154), 0x50);
            W(actorState, 0x50) |= 0x8000;
            sndPlaySequence(0, 3, 6);
            bClearInputHistory();
        }
        break;
    }
}

void fn_8005CBA4(UnkTask *task)
{
    void *flagWork = WORK(task);
    switch (STATE(task)) {
    case 0:
        if (H(flagWork, 4) < H(P(flagWork, 8), 0x14)) break;
        W(lbl_8030A10C, 0x6C) |= 0x100;
        STATE(task) = 1;
        break;
    case 1:
        if (H(flagWork, 4) < H(P(flagWork, 8), 0x16)) break;
        W(lbl_8030A10C, 0x6C) &= ~0x100;
        STATE(task) = 250;
        break;
    case 249:
        W(lbl_8030A10C, 0x6C) &= ~0x100;
        /* fall through */
    case 250:
        finish(task);
        return;
    }
    H(flagWork, 4)++;
    bEffectCheckRestoreAbort(P(flagWork, 8), &STATE(task));
}
