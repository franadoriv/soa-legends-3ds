#ifndef GAME_BATTLE_B_ACTOR_RANDOM_PLACEMENT_H
#define GAME_BATTLE_B_ACTOR_RANDOM_PLACEMENT_H

#include "game/task.h"

/* [V] Field widths and strides checked against the complete unit assembly.
 * [I] Partial views and descriptive names do not recover original types. */
typedef struct bPlacementActorView {
    u8 unk0[0xAC];
    u8 width, height;
    s16 terrainFlags;
} bPlacementActorView;

typedef struct bPlacementPosition {
    u8 unk0;
    s8 x, y;
    u8 unk3;
    f32 worldX, worldY;
    u32 flags;
} bPlacementPosition;

typedef struct bPlacementTableView {
    u8 unk0[0x18];
    bPlacementPosition entries[12];
} bPlacementTableView;

typedef struct bPlacementActionView {
    u8 unk0[4];
    s8 target;
    u8 unk5;
    s16 action;
    u8 unk8[5];
    u8 unkD, unkE;
    u8 unkF;
    u32 unk10;
    u8 unk14, unk15;
    s16 unk16;
    u8 unk18, unk19;
    s16 unk1A;
    u8 unk1C[4];
} bPlacementActionView;

typedef struct bPlacementCommandStateView {
    u8 unk0[4];
    s8 target;
    u8 unk5;
    s16 action;
    u8 unk8[8];
} bPlacementCommandStateView;

typedef struct bPlacementActorWork {
    s16 actor, resource;
    u32 flags;
    bPlacementActorView *definition;
    s8 x, y;
    u8 unkE, unkF;
    u32 savedCallback;
    u8 unk14[0x28];
    s32 unk3C;
    u8 unk40[0x94];
} bPlacementActorWork;

typedef struct bFormationPlacement {
    u8 actor;
    s8 x, y;
} bFormationPlacement;

typedef struct bFormationRosterView {
    u8 unk0[2];
    bFormationPlacement entries[12];
} bFormationRosterView;

typedef struct bPlacementMapView {
    u8 unk0[0x24];
    u8 *terrain;
} bPlacementMapView;

typedef struct bItemUseDefinitionView {
    u8 unk0[0x13];
    u8 targetMode, chance;
    u8 unk15[0xF];
} bItemUseDefinitionView;

typedef struct bActorPlacementState {
    u8 unk0[8];
    s16 unk8;
} bActorPlacementState;

typedef char bPlacementPositionSizeCheck[sizeof(bPlacementPosition) == 0x10 ? 1 : -1];
typedef char bPlacementActionViewSizeCheck[sizeof(bPlacementActionView) == 0x20 ? 1 : -1];
typedef char bPlacementCommandStateViewSizeCheck[sizeof(bPlacementCommandStateView) == 0x10 ? 1 : -1];
typedef char bPlacementActorWorkSizeCheck[sizeof(bPlacementActorWork) == 0xD4 ? 1 : -1];
typedef char bFormationPlacementSizeCheck[sizeof(bFormationPlacement) == 3 ? 1 : -1];
typedef char bItemUseDefinitionViewSizeCheck[sizeof(bItemUseDefinitionView) == 0x24 ? 1 : -1];

void bPlaceActorRandomlyOnGrid(s32);
void bBuildBorderedTerrainGrid(void);
void bCreateActorTaskAtGridPosition(s16);
void bPlaceEncounterActorsOnGrid(void);
void bSetupEncounterActorTasks(void);
void bPartyActorUseItem(UnkTask *);
void bPartyActorRunCrewSpecial(UnkTask *);

#endif
