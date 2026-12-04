#ifndef GAME_BATTLE_B_CREW_ACTION_H
#define GAME_BATTLE_B_CREW_ACTION_H

#include "game/task.h"
#include "game/model/mld_model_roots.h"

/* [V] Access widths and offsets checked in the seven complete reference bodies.
 * [I] These partial layouts do not recover historical source declarations. */
typedef struct bCrewActionActorView {
    s8 slotId;
    u8 unk1[0x17];
    s16 forcedActionKind, forcedActionSubtype;
    u8 unk1C[0xD0];
    u32 actionFlags;
    u8 unkF0[0x64];
    void *modelNodes, *modelNodesCopy;
    u8 unk15C[8];
    f32 alphaOffset;
    u8 unk168[0x130];
    void *commandNodes;
} bCrewActionActorView;

typedef struct bCrewActionActorWorkView {
    u8 unk0[0x10];
    mldResource *resource;
    s16 unk14;
    u8 unk16[0x36];
    bCrewActionActorView *actor;
} bCrewActionActorWorkView;

typedef struct bCrewActionTaskWork {
    u32 unk0;
    s16 frame;
    u8 crewGroupMask;
    s8 crewIndex;
    s8 crewActionIndices[22];
    u8 unk1E[0xA];
    s32 primarySequenceHandle, secondarySequenceHandle;
    UnkTask *owner;
    bCrewActionActorWorkView *requestView;
} bCrewActionTaskWork;

s32 bActorLoadExternalMotionModel(s16, s16, s16, void *);
void bActorBuildExternalMotionModelName(s16, s16, s16, char *);
void bCrewActionInstallPendingSoundBanks(bCrewActionTaskWork *);
void bCrewActionQueueFiles(s32 *, s8 *, s8);
void bCrewActionTask(UnkTask *);
void bCrewActionBuildActiveIndexList(s8 *);
void bCrewActionResetSideAlphaOffsets(UnkTask *, s8);

#endif
