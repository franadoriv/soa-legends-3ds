#ifndef GAME_BATTLE_B_PRESENTATION_H
#define GAME_BATTLE_B_PRESENTATION_H

#include "game/task.h"

/* [V] Partial layouts from the accesses in 80014784-80015A58.
 * [I] Offset names and types do not recover historical declarations. */
typedef struct bVec3 { f32 x, y, z; } bVec3;
typedef struct bAngles { s32 pitch, yaw, roll; } bAngles;
typedef struct bCameraView {
    bVec3 viewPosition, viewDirection;
    s16 viewRoll;
    u8 unk1A[6];
    bVec3 position;
    bAngles angles;
    bVec3 target, unk44;
    u8 unk50[0x18];
    u32 flags;
} bCameraView;
typedef struct bCameraTaskWork {
    bCameraView view;
    void *cameraState;
} bCameraTaskWork;
typedef struct bTextureEntry {
    s8 *name;
    u32 attributes, textureHandle;
} bTextureEntry;
typedef struct bTextureList {
    bTextureEntry *entries;
    u32 count;
} bTextureList;
typedef struct bMotionParameter {
    u8 unk0[0xE];
    s16 textureVariant;
    u8 unk10[8];
} bMotionParameter;
typedef struct bActorView {
    s8 slotId;
    u8 unk1[5];
    s16 actionKind;
    u8 unk8[0x3C];
    u32 statusSnapshot;
    s8 linkedActorId;
    u8 unk49[7];
    u32 flags;
    u8 unk54[0x88];
    bMotionParameter *motionParameters;
    s16 unkE0, unkE2, motionIndex;
    u8 unkE6[6];
    u32 motionFlags;
    u8 unkF0[0x44];
    s32 actionComplete;
    u8 unk138[0xA4];
    UnkTask *actionTask;
    u8 unk1E0[0xB4];
    s16 textureVariant;
} bActorView;
typedef struct bModelResourceView {
    u8 unk0[0xC];
    s8 fileName[0x24];
} bModelResourceView;
typedef struct bActorTaskView {
    u8 unk0[8];
    bTextureList *textures;
    u8 unkC[4];
    bModelResourceView *modelResource;
    u8 unk14[0x34];
    bTextureList *textureVariants;
    bActorView *actor;
} bActorTaskView;

void bCameraCreateDefault(void);
void bCameraApplyOffsetsAndView(bCameraView *, void *);
void bCameraUpdateActiveView(void);
s32 bCameraUnregisterSlot(u8, bCameraView *);
void bCameraSetSlot(u8, bCameraView *);
void bActorClearAbsentStatusIcons(void);
u32 bActorTestStatusFlags(s8, u32);
s32 fn_80014CC0(UnkTask *);
void bActorClearPartyBusyMask(void);
void bActorSetPartyBusyMask(void);
void bActorSelectTextureVariant(UnkTask *, s16);
s32 bActorIsLinkedActionComplete(bActorView *);
s32 fn_80014F50(UnkTask *);
void bActorClearChangedStatusIconsForSide(u8);
void bActorClearChangedStatusIcons(s8);
void bActorAnimateRemovedStatusIconsForSide(u8);
void bActorSnapshotStatusFlags(void);
void bActorSnapshotStatusFlagsById(s8);
s32 bTextureListHasVariants(bTextureList *);
s32 bActionClassifySharedMotion(s16, s16);
void fn_8001545C(void);
s16 bActionLookupMotionSubtype(s16);
s32 fn_800154BC(UnkTask *);
s32 fn_8001552C(bActorView *);
void bActorCheckPendingMotionChanges(void);
void bActorSchedulePendingMotionChanges(void);
void bActorApplyPendingMotionChangesTask(UnkTask *);
s32 bActorCanApplyPendingMotionChanges(void);
s32 fn_80015828(const s8 *);
s32 bCameraSampleCharacterOrbit(s32, bVec3 *, bVec3 *, f32);

#endif
