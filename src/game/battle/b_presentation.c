#include "game/battle/b_presentation.h"
#include "game/memory.h"

/* [V] Complete functional C, with assembly fallback while the four marked
 * functions differ. All owned data is defined here. */

typedef struct bCameraStateView {
    u8 unk0[0x40];
    bCameraView *overrideCamera, *defaultCamera;
    u32 flags;
    bVec3 position, target;
    bAngles angles;
    bVec3 positionOffset, rotationOffsetDegrees;
    u8 unk88[0x17C];
} bCameraStateView;
typedef struct bControlFlagsView {
    u8 unk0[0x6C];
    u32 flags;
} bControlFlagsView;
typedef struct bActorStatusView {
    u8 unk0[0x1C];
    u32 statusFlags;
} bActorStatusView;
typedef struct bPresentationRecord2 {
    u8 unk0[8];
    u8 unk8;
    u8 unk9[7];
} bPresentationRecord2;
typedef struct bMotionMapEntry { s32 sourceId, motionSubtype; } bMotionMapEntry;

extern bCameraStateView lbl_80309EC8;
extern bControlFlagsView lbl_8030A10C;
extern bActorStatusView *lbl_80309DE4[];
extern bPresentationRecord2 lbl_80309730[];
extern UnkTask *lbl_80309E24[];
extern UnkTask *lbl_803475A8;
extern u32 lbl_80347394, lbl_803472F4;
extern s32 lbl_8034733C;
extern s16 lbl_80347378;

extern void *memset(void *, s32, u32);
extern void bCameraDefaultTask(UnkTask *);
extern s32 memAllocFilled(void *, u32, u8);
extern void vecCopy(const bVec3 *, bVec3 *);
extern void copyAngles(const bAngles *, bAngles *);
extern void vecForwardFromAngles(bVec3 *, bAngles *);
extern void anglesToForwardUpVectors(bVec3 *, bVec3 *, bAngles *);
extern s16 cameraCalcRollFromDirection(bVec3 *, bVec3 *);
extern void cameraApplyView(bCameraView *);
extern void fn_80291C44(void *);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern void fn_8028BB90(bCameraView *);
extern UnkTask *bActorFindTaskById(s8);
extern UnkTask *bActorGetTaskByIdOrDefault(s32);
extern void bStatusPanelRemoveIcons(s32, u16, s32);
extern s8 fn_80017A14(bActorView *);
extern void texCopyEntryChecked(bTextureList *, u16, bTextureList *, u16);
extern s32 bIsPresentationWorkIdle(void);
extern void bActorSetStatusPanelVisibility(s8, s32);
extern void bActorSetStatusPanelDisplayMode(s8, s32);
extern void bActorResumeSavedAction(UnkTask *);
extern s32 bFindNextEligibleQueuedActor(void);
extern s8 bActorModelFileNameToPartyIndex(const s8 *);
extern void sampleClosedSplineByAngle(bVec3 *, s16, bVec3 *, f32);
extern void taskLocalToWorldPoint(bVec3 *, bVec3 *, UnkTask *);

#define WORK(task) ((bActorTaskView *)(task)->unk24)
#define ACTOR(task) (WORK(task)->actor)

/* [V] The owned tables contain integer pairs and floating-point vectors;
 * no diagnostic or game-text pool is present in this unit. */
const bMotionMapEntry bActionMotionSubtypeMap[] = {
    {240, 6}, {241, 7}, {242, 8}, {243, 9}, {244, 62}, {245, 63},
    {246, 64}, {249, 14}, {250, 15}, {251, 16}, {252, 0}, {253, 13},
    {254, 67}, {267, 23}, {268, 25}, {269, 27}, {270, 29}, {271, 21},
    {272, 22}, {273, 32}, {274, 34}, {275, 6}, {276, 8}, {277, 16},
    {278, 2}, {279, 3}, {280, 4}, {281, 12}, {282, 19}, {294, 65},
    {295, 66}, {312, 8}, {319, 6}, {320, 7}, {321, 8}, {356, 0},
    {357, 13}, {358, 7}, {527, 7}, {536, 5}, {-1, -1}
};
const bMotionMapEntry bActionSharedMotionMap[] = {
    {72, 8}, {79, 6}, {80, 7}, {81, 8}, {116, 0}, {117, 13},
    {118, 7}, {287, 7}, {296, 5}, {295, 0}, {-1, -1}
};

/* Numeric vector initializers are defined below the functions. */
extern bVec3 bCameraCharacterOrbitPoints[62];
__declspec(section ".sdata2") extern const f32 bCameraAngleConstants[2];

void bCameraCreateDefault(void)
{
    UnkTask *task;
    if (lbl_80347394 == 0) {
        task = taskCreateAfterCurrent(lbl_803475A8, bCameraDefaultTask);
        if (task != 0) {
            task->unk24 = fn_801E1C7C(0x70);
            memset(task->unk24, 0, 0x70);
            memAllocFilled(&((bCameraTaskWork *)task->unk24)->cameraState, 0x38, 0);
            bCameraSetSlot(0, task->unk24);
        }
    }
}

#pragma dont_inline on
/* NON_MATCHING: bCameraApplyOffsetsAndView - Scalar order, local-vector, nested-scope and grouped-stack probes retain different stack/register allocation and FP scheduling; GC 1.3, 2.0 and 2.7 agree. */
void bCameraApplyOffsetsAndView(bCameraView *camera, void *renderContext)
{
    bVec3 position;
    bAngles angles;
    bVec3 forward, up;
    bVec3 *upVector;
    bVec3 *positionOffset;
    bVec3 *rotationOffsetDegrees;

    vecCopy(&camera->position, &position);
    positionOffset = &lbl_80309EC8.positionOffset;
    position.y += positionOffset->y;
    position.x += positionOffset->x;
    position.z += positionOffset->z;
    vecCopy(&position, &lbl_80309EC8.position);
    vecCopy(&camera->target, &lbl_80309EC8.target);
    rotationOffsetDegrees = &lbl_80309EC8.rotationOffsetDegrees;
    angles = camera->angles;
    angles.yaw -= (s32)(bCameraAngleConstants[0] * rotationOffsetDegrees->y);
    angles.pitch -= (s32)(bCameraAngleConstants[0] * rotationOffsetDegrees->x);
    copyAngles(&angles, &lbl_80309EC8.angles);
    camera->viewPosition.x = position.x;
    camera->viewPosition.y = position.y;
    camera->viewPosition.z = position.z;
    vecForwardFromAngles(&camera->viewDirection, &angles);
    upVector = &up;
    anglesToForwardUpVectors(&forward, upVector, &angles);
    camera->viewRoll = cameraCalcRollFromDirection(&forward, upVector);
    camera->viewDirection.x = -camera->viewDirection.x;
    camera->viewDirection.y = -camera->viewDirection.y;
    camera->viewDirection.z = -camera->viewDirection.z;
    cameraApplyView(camera);
    fn_80291C44(renderContext);
    fn_80286EE8();
    fn_8028B498();
    memset(positionOffset, 0, 12);
    memset(rotationOffsetDegrees, 0, 12);
}
#pragma dont_inline off

void bCameraUpdateActiveView(void)
{
    bCameraStateView *state = &lbl_80309EC8;
    if (state->overrideCamera != 0) {
        bCameraApplyOffsetsAndView(state->overrideCamera, state);
        if (state->overrideCamera->flags & 0x04000000) {
            if (lbl_80309EC8.defaultCamera != 0) {
                *lbl_80309EC8.defaultCamera = *state->overrideCamera;
            }
        }
    } else if (state->defaultCamera != 0) {
        bCameraApplyOffsetsAndView(state->defaultCamera, state);
    }
}

s32 bCameraUnregisterSlot(u8 slot, bCameraView *camera)
{
    s32 result = 0;
    switch (slot) {
    case 0:
        if (lbl_80309EC8.defaultCamera == camera) {
            lbl_80309EC8.defaultCamera = 0;
            result = 1;
        }
        break;
    case 1:
        if (lbl_80309EC8.overrideCamera == camera) {
            lbl_80309EC8.overrideCamera = 0;
            result = 1;
        }
        break;
    }
    return result;
}

void bCameraSetSlot(u8 slot, bCameraView *camera)
{
    if (camera != 0) fn_8028BB90(camera);
    switch (slot) {
    case 0:
        if (lbl_80309EC8.defaultCamera != 0) lbl_80309EC8.defaultCamera->flags |= 0x20000000;
        lbl_80309EC8.defaultCamera = camera;
        break;
    case 1:
        if (lbl_80309EC8.overrideCamera != 0) lbl_80309EC8.overrideCamera->flags |= 0x20000000;
        lbl_80309EC8.overrideCamera = camera;
        memset(lbl_80309EC8.unk88, 0, 0x17C);
        break;
    case 2:
        if (lbl_80309EC8.overrideCamera != 0) lbl_80309EC8.overrideCamera->flags |= 0x20000000;
        break;
    }
}

void bActorClearAbsentStatusIcons(void)
{
    s8 slotId;
    for (slotId = 0; slotId < 12; slotId++) {
        UnkTask *task = bActorFindTaskById(slotId);
        if (task != 0) {
            s8 actorId = ACTOR(task)->slotId;
            u32 statusFlags = lbl_80309DE4[actorId]->statusFlags;
            u16 iconMask = 0;
            if (!(statusFlags & 0x80)) iconMask |= 1;
            if (!(statusFlags & 0x200)) iconMask |= 0x20;
            if (!(statusFlags & 0x400)) iconMask |= 8;
            if (!(statusFlags & 0x800)) iconMask |= 0x10;
            if (!(statusFlags & 0x4000)) iconMask |= 4;
            if (!(statusFlags & 0x40000)) iconMask |= 0x100;
            if (iconMask != 0) bStatusPanelRemoveIcons(actorId, iconMask, 0);
        }
    }
}

u32 bActorTestStatusFlags(s8 slotId, u32 statusMask)
{
    /* [V] The binary tests only the upper bound; negative IDs are not rejected. */
    if (slotId < 12) return lbl_80309DE4[slotId]->statusFlags & statusMask;
    return 0;
}

s32 fn_80014CC0(UnkTask *task)
{
    switch (ACTOR(task)->actionKind) {
    case 26: case 27: case 28:
        if (lbl_8034733C == 7) return 1;
        break;
    }
    return 0;
}

void bActorClearPartyBusyMask(void) { lbl_80347378 &= ~15; }
void bActorSetPartyBusyMask(void) { lbl_80347378 |= 15; }

/* NON_MATCHING: bActorSelectTextureVariant - Explicit validation and byte-stride search reproduce all branches; index/count/local-order probes retain scratch-register and final character-branch differences. */
void bActorSelectTextureVariant(UnkTask *task, s16 variantIndex)
{
    bActorTaskView *work;
    bActorView *actor;
    bTextureList *textures, *variants;
    s8 *name;
    s16 textureIndex, selectedVariant;
    u32 entryOffset, textureCount;
    s32 hasVariants;
    if (variantIndex >= 12) return;
    work = WORK(task);
    actor = work->actor;
    if (fn_80017A14(actor) == 2) return;
    variants = work->textureVariants;
    if (variants == 0) hasVariants = 0;
    else if (variants->entries == 0) hasVariants = 0;
    else if (variants->count <= 1) hasVariants = 0;
    else hasVariants = 1;
    if (!hasVariants) return;
    textures = work->textures;
    textureCount = textures->count;
    for (textureIndex = 0, entryOffset = 0; (u32)textureIndex < textureCount; entryOffset += 12, textureIndex++) {
        name = *(s8 **)((u8 *)textures->entries + entryOffset);
        if ((name[0] == 't' || name[0] == 'T') &&
            (name[1] == 'k' || name[1] == 'K' || name[1] == 'x' || name[1] == 'X')) goto found;
    }
    textureIndex = -1;
found:
    if (textureIndex < 0) return;
    if (variantIndex < 0) selectedVariant = actor->motionParameters[actor->motionIndex].textureVariant;
    else selectedVariant = variantIndex;
    if (lbl_80347394 == 0 && (s32)bActorTestStatusFlags(actor->slotId, 0x800) != 0 && selectedVariant == 0) return;
    texCopyEntryChecked(textures, (u16)textureIndex, variants, (u16)selectedVariant);
    actor->textureVariant = selectedVariant;
}

s32 bActorIsLinkedActionComplete(bActorView *actor)
{
    if (actor->linkedActorId != actor->slotId) {
        UnkTask *task;
        if (bIsPresentationWorkIdle() == 0) return 0;
        task = bActorFindTaskById(actor->linkedActorId);
        if (task != 0) return ACTOR(task)->actionComplete != 0;
        return 1;
    }
    return 1;
}

s32 fn_80014F50(UnkTask *task)
{
    switch (lbl_80309730[ACTOR(task)->slotId].unk8) {
    case 0: return 0;
    default: return 1;
    }
}

void bActorClearChangedStatusIconsForSide(u8 side)
{
    s8 firstSlot, endSlot, slotId;
    if (side != 0) { firstSlot = 4; endSlot = 12; }
    else { firstSlot = 0; endSlot = 4; }
    for (slotId = firstSlot; slotId < endSlot; slotId++) {
        UnkTask *task = bActorFindTaskById(slotId);
        if (task != 0 && !(ACTOR(task)->flags & 0x01000000)) bActorClearChangedStatusIcons(slotId);
    }
}

/* NON_MATCHING: bActorClearChangedStatusIcons - ID type, declaration-order, parameter-reuse and staged-mask probes retain different scratch registers around the ID and flag loads. */
void bActorClearChangedStatusIcons(s8 slotId)
{
    u16 iconMask = 0;
    UnkTask *task = bActorFindTaskById(slotId);
    if (task != 0) {
        bActorView *actor = ACTOR(task);
        u8 actorId = actor->slotId;
        u32 removedStatusFlags = actor->statusSnapshot & ~lbl_80309DE4[(s8)actorId]->statusFlags;
        if (removedStatusFlags & 0x80) iconMask |= 1;
        if (removedStatusFlags & 0x200) iconMask |= 0x20;
        if (removedStatusFlags & 0x400) iconMask |= 8;
        if (removedStatusFlags & 0x800) iconMask |= 0x10;
        if (removedStatusFlags & 0x4000) iconMask |= 4;
        if (removedStatusFlags & 0x1000) iconMask |= 0x40;
        if (removedStatusFlags & 0x80000) iconMask |= 0x80;
        if (removedStatusFlags & 0x40000) iconMask |= 0x100;
        if (removedStatusFlags & 0x100000) iconMask |= 0x200;
        if (removedStatusFlags & 0x200000) iconMask |= 0x400;
        if (iconMask != 0) bStatusPanelRemoveIcons((s8)actorId, iconMask, 0);
    }
}

void bActorAnimateRemovedStatusIconsForSide(u8 side)
{
    s8 firstSlot, endSlot, slotId;
    if (side != 0) { firstSlot = 4; endSlot = 12; }
    else { firstSlot = 0; endSlot = 4; }
    for (slotId = firstSlot; slotId < endSlot; slotId++) {
        UnkTask *task = bActorFindTaskById(slotId);
        if (task != 0) {
            bActorView *actor = ACTOR(task);
            u16 iconMask = 0;
            u32 statusFlags = lbl_80309DE4[actor->slotId]->statusFlags;
            actor->statusSnapshot &= 0x44E80;
            actor->statusSnapshot &= ~(statusFlags & 0x44E80);
            statusFlags = actor->statusSnapshot;
            if (statusFlags & 0x80) iconMask |= 1;
            if (statusFlags & 0x200) iconMask |= 0x20;
            if (statusFlags & 0x400) iconMask |= 8;
            if (statusFlags & 0x800) iconMask |= 0x10;
            if (statusFlags & 0x4000) iconMask |= 4;
            if (statusFlags & 0x40000) iconMask |= 0x100;
            if (iconMask != 0) {
                bActorSetStatusPanelVisibility(actor->slotId, 1);
                bActorSetStatusPanelDisplayMode(actor->slotId, 8);
                bStatusPanelRemoveIcons(actor->slotId, iconMask, 1);
            }
        }
    }
}

void bActorSnapshotStatusFlags(void)
{
    s8 slotId;
    for (slotId = 0; slotId < 12; slotId++) {
        UnkTask *task = bActorFindTaskById(slotId);
        if (task != 0 && !(ACTOR(task)->flags & 0x01000000)) {
            task = bActorFindTaskById(slotId);
            if (task != 0) {
                bActorView *actor = ACTOR(task);
                if (actor->actionTask != 0) actor->statusSnapshot = lbl_80309DE4[actor->slotId]->statusFlags;
            }
        }
    }
}

void bActorSnapshotStatusFlagsById(s8 slotId)
{
    UnkTask *task = bActorFindTaskById(slotId);
    if (task != 0) {
        bActorView *actor = ACTOR(task);
        if (actor->actionTask != 0) actor->statusSnapshot = lbl_80309DE4[actor->slotId]->statusFlags;
    }
}

s32 bTextureListHasVariants(bTextureList *list)
{
    if (list == 0) return 0;
    if (list->entries == 0) return 0;
    return list->count > 1;
}

/* NON_MATCHING: bActionClassifySharedMotion - Indexed-loop and ternary probes match the lookup instructions, but switch-tail variants retain an extra unreachable blr; GC 1.3, 2.0 and 2.7 agree. */
s32 bActionClassifySharedMotion(s16 actionKind, s16 actionSubtype)
{
    s8 mapIndex = 0;
    switch (actionKind) {
    case 29: {

        for (; bActionSharedMotionMap[mapIndex].sourceId >= 0; mapIndex++) {
            /* [V] Classification uses the first table word and returns 1 or 2. */
            if (actionSubtype == bActionSharedMotionMap[mapIndex].sourceId) return bActionSharedMotionMap[mapIndex].sourceId >= 0x127 ? 2 : 1;
        }
        break;
    }
    }
    return 0;
}

/* [V] The complete reference body is a single return instruction. */
void fn_8001545C(void) {}

s16 bActionLookupMotionSubtype(s16 actionSubtype)
{
    s8 mapIndex = 0;

    for (; bActionMotionSubtypeMap[mapIndex].sourceId >= 0; mapIndex++) {
        if (actionSubtype == bActionMotionSubtypeMap[mapIndex].sourceId - 240) return bActionMotionSubtypeMap[mapIndex].motionSubtype;
    }
    return 0;
}

s32 fn_800154BC(UnkTask *task)
{
    s8 *name;
    if (task == 0) return 0;
    name = WORK(task)->modelResource->fileName;
    if ((name[0] == 'M' || name[0] == 'm') &&
        (name[1] == 'A' || name[1] == 'a') &&
        (name[3] == '1' || name[3] == '2')) return 1;
    return 0;
}

s32 fn_8001552C(bActorView *actor)
{
    if (actor->motionFlags & 0x20) return 1;
    return (actor->motionFlags & 0x40) ? 2 : 0;
}

void bActorCheckPendingMotionChanges(void)
{
    if (!(lbl_803472F4 & 0x8000)) bActorSchedulePendingMotionChanges();
}

void bActorSchedulePendingMotionChanges(void)
{
    s8 pendingCount = 0;
    if (bActorCanApplyPendingMotionChanges() != 0) {
        s8 slotId;

        slotId = 0;

        for (; slotId < 12; slotId++) {
            UnkTask *task = lbl_80309E24[slotId];
            if (task != 0) {
                u32 motionFlags = ACTOR(task)->motionFlags;
                if ((motionFlags & 0x100000) || (motionFlags & 8)) pendingCount++;
            }
        }
        if (pendingCount != 0) {
            UnkTask *task = taskCreateAfterCurrent(lbl_803475A8, bActorApplyPendingMotionChangesTask);
            memAllocFilled(&task->unk24, 0x10, 0);
            lbl_80309EC8.flags |= 0x10000000;
        }
    }
}

void bActorApplyPendingMotionChangesTask(UnkTask *task)
{
    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        break;
    case 1: {
        s8 slotId;

        slotId = 0;

        for (; slotId < 12; slotId++) {
            UnkTask *actorTask = lbl_80309E24[slotId];
            if (actorTask != 0) {
                u32 motionFlags;
                bActorView *actor;
                actor = ACTOR(actorTask);
                motionFlags = actor->motionFlags;
                if ((motionFlags & 0x100000) || (motionFlags & 8)) {
                    actor->motionFlags &= ~0x100000;
                    actor->motionFlags &= ~8;
                    bActorResumeSavedAction(actorTask);
                }
            }
        }
        task->unk19[0] = 2;
        /* fall through */
    }
    case 2:
        task->unk18 |= 0x40;
        break;
    }
}

s32 bActorCanApplyPendingMotionChanges(void)
{
    s32 actionKind;
    bActorView *actor;
    s8 slotId;

    if (bIsPresentationWorkIdle() == 0) return 0;
    if (lbl_80347378 != 0) return 0;
    if (lbl_8030A10C.flags & 0x400) return 0;
    if (bFindNextEligibleQueuedActor() < 0) return 0;
    if (lbl_8034733C == 7) return 0;
    slotId = 0;

    for (; slotId < 12; slotId++) {
        UnkTask *task = lbl_80309E24[slotId];
        if (task != 0) {
            actor = ACTOR(task);
            actionKind = actor->actionKind;
            if (actionKind == 14 && actor->actionComplete != 1) return 0;
            if ((actor->flags & 0x40000000) && actionKind != 14) return 0;
        }
    }
    return 1;
}

s32 fn_80015828(const s8 *name)
{
    if ((name[0] == 'M' || name[0] == 'm') &&
        (name[1] == 'A' || name[1] == 'a') &&
        (name[3] == '1' || name[3] == '2')) return 1;
    return 0;
}

s32 bCameraSampleCharacterOrbit(s32 taskId, bVec3 *eyeOut, bVec3 *targetOut, f32 angleDegrees)
{
    bVec3 eye, target;
    bVec3 *orbitPoints = bCameraCharacterOrbitPoints;
    UnkTask *task = bActorGetTaskByIdOrDefault(taskId);
    s8 characterIndex = bActorModelFileNameToPartyIndex(WORK(task)->modelResource->fileName);
    if (characterIndex < 0) return 0;
    switch (characterIndex) {
    default:
        sampleClosedSplineByAngle(orbitPoints + 12, 4, &eye, angleDegrees);
        sampleClosedSplineByAngle(orbitPoints + 16, 4, &target, angleDegrees);
        break;
    case 1:
        sampleClosedSplineByAngle(orbitPoints + 20, 5, &eye, angleDegrees);
        sampleClosedSplineByAngle(orbitPoints + 25, 5, &target, angleDegrees);
        break;
    case 2:
        sampleClosedSplineByAngle(orbitPoints + 30, 4, &eye, angleDegrees);
        sampleClosedSplineByAngle(orbitPoints + 34, 4, &target, angleDegrees);
        break;
    case 3:
        sampleClosedSplineByAngle(orbitPoints + 38, 4, &eye, angleDegrees);
        sampleClosedSplineByAngle(orbitPoints + 42, 4, &target, angleDegrees);
        break;
    case 4:
        sampleClosedSplineByAngle(orbitPoints + 46, 4, &eye, angleDegrees);
        sampleClosedSplineByAngle(orbitPoints + 50, 4, &target, angleDegrees);
        break;
    case 5:
        sampleClosedSplineByAngle(orbitPoints + 54, 4, &eye, angleDegrees);
        sampleClosedSplineByAngle(orbitPoints + 58, 4, &target, angleDegrees);
        break;
    }
    taskLocalToWorldPoint(&eye, eyeOut, task);
    taskLocalToWorldPoint(&target, targetOut, task);
    return 1;
}

__declspec(section ".sdata2") const f32 bCameraAngleConstants[2] = {182.04445f, 0.0f};

bVec3 bCameraCharacterOrbitPoints[62] = {
    {3.29999995f, 8.f, 20.f},
    {-5.67000008f, 11.f, 22.1000004f},
    {-1.69957995f, 15.f, 26.3145008f},
    {16.2999992f, 5.f, 18.7999992f},
    {1.34721005f, 9.f, 23.9696293f},
    {1.24000001f, 13.f, 26.0100002f},
    {-1.60000002f, 9.f, 0.100000001f},
    {-2.23000002f, 8.52999973f, 2.61999989f},
    {-2.86689997f, 10.8100004f, 6.79300022f},
    {2.51999998f, 9.39999962f, 5.f},
    {-2.12045002f, 10.0139103f, 4.29864979f},
    {-2.6789f, 12.2695999f, 6.41356993f},
    {3.29999995f, 8.f, 20.f},
    {-14.8999996f, 5.f, 7.92000008f},
    {6.36999989f, 19.f, -20.5499992f},
    {13.1899996f, 8.f, 15.04f},
    {-1.60000002f, 9.f, 0.100000001f},
    {-0.340000004f, 11.1499996f, -4.30000019f},
    {1.76999998f, 9.09000015f, -3.3499999f},
    {-2.11999989f, 9.01000023f, 2.23000002f},
    {-5.67000008f, 11.f, 22.1000004f},
    {-5.69999981f, 12.f, 15.3800001f},
    {-8.39000034f, 3.f, -7.15999985f},
    {6.34000015f, 6.f, -20.7600002f},
    {16.5499992f, 6.f, 5.94000006f},
    {-2.23000002f, 8.52999973f, 2.61999989f},
    {-0.560000002f, 11.2700005f, -3.93000007f},
    {6.11000013f, 12.3599997f, 2.95000005f},
    {8.13000011f, 5.26999998f, -0.860000014f},
    {-2.29999995f, 10.4700003f, 0.949999988f},
    {-1.69000006f, 15.f, 26.3099995f},
    {-17.8799992f, 8.f, -0.170000002f},
    {8.28999996f, 3.f, -15.1800003f},
    {3.52999997f, 14.f, 12.1000004f},
    {-2.86999989f, 10.8100004f, 6.78999996f},
    {1.86000001f, 10.75f, -1.89999998f},
    {2.f, 10.7799997f, 2.0999999f},
    {-4.88999987f, 11.5299997f, -5.86999989f},
    {16.2999992f, 5.f, 18.7999992f},
    {-14.0100002f, 8.f, 16.4500008f},
    {-6.98999977f, 8.f, -25.2099991f},
    {21.4200001f, 16.f, 7.21999979f},
    {2.51999998f, 9.39999962f, 5.f},
    {-1.29999995f, 10.75f, 1.25f},
    {1.41999996f, 10.75f, -7.28000021f},
    {1.87f, 13.5299997f, 3.83999991f},
    {1.35000002f, 9.f, 23.9699993f},
    {-17.6000004f, 15.f, 1.27999997f},
    {-3.68000007f, 1.f, -21.2199993f},
    {22.2900009f, 13.f, 7.82999992f},
    {-2.11999989f, 10.0100002f, 4.30000019f},
    {1.65999997f, 10.8100004f, -2.11999989f},
    {2.63000011f, 8.77999973f, -3.91000009f},
    {2.51999998f, 10.5299997f, 6.11999989f},
    {1.24000001f, 13.f, 26.0100002f},
    {-25.4300003f, 7.f, -13.1199999f},
    {7.28000021f, 22.f, -23.5499992f},
    {12.6300001f, 15.f, 10.9899998f},
    {-2.68000007f, 12.2700005f, 6.40999985f},
    {-6.80000019f, 9.75f, -6.38000011f},
    {5.69999981f, 14.4799995f, -5.09000015f},
    {-4.71000004f, 14.2700005f, 1.04999995f},
};
