#ifndef GAME_BATTLE_B_ENCOUNTER_ACTORS_H
#define GAME_BATTLE_B_ENCOUNTER_ACTORS_H

#include "game/task.h"

/* [V] Field widths and strides checked against the complete unit assembly.
 * [I] Partial views and descriptive names do not recover original types. */
typedef struct bPlacementActorStatsView {
    u8 unk0[0xAC];
    u8 width, height;
    s16 terrainFlags;
} bPlacementActorStatsView;

typedef struct bEncounterActorPosition {
    u8 unk0;
    s8 x, y;
    u8 unk3;
    f32 worldX, worldY;
    u32 flags;
} bEncounterActorPosition;

typedef struct bEncounterPositionTableView {
    u8 unk0[0x18];
    bEncounterActorPosition entries[12];
} bEncounterPositionTableView;

typedef struct bPartyActionSelectionView {
    u8 unk0[4];
    s8 target;
    u8 unk5;
    s16 action;
    u8 unk8[5];
    u8 reservedCost, itemConsumedRandomly;
    u8 unkF;
    u32 unk10;
    u8 unk14, unk15;
    s16 unk16;
    u8 unk18, unk19;
    s16 unk1A;
    u8 unk1C[4];
} bPartyActionSelectionView;

typedef struct bPartyActionPlaybackView {
    u8 unk0[4];
    s8 target;
    u8 unk5;
    s16 action;
    u8 unk8[8];
} bPartyActionPlaybackView;

typedef struct bPartyActionTaskWorkView {
    s16 actor, resource;
    u32 flags;
    bPlacementActorStatsView *definition;
    s8 x, y;
    u8 unkE, unkF;
    u32 unk10;
    u8 unk14[0x28];
    s32 pendingEffectAmount;
    u8 unk40[0x94];
} bPartyActionTaskWorkView;

typedef struct bEncounterSlotPlacement {
    u8 actor;
    s8 x, y;
} bEncounterSlotPlacement;

typedef struct bEncounterPlacementRosterView {
    u8 unk0[2];
    bEncounterSlotPlacement entries[12];
} bEncounterPlacementRosterView;

typedef struct bPlacementTerrainMapView {
    u8 unk0[0x24];
    u8 *terrain;
} bPlacementTerrainMapView;

typedef struct bConsumableItemActionView {
    u8 unk0[0x13];
    u8 targetMode, chance;
    u8 unk15[0xF];
} bConsumableItemActionView;

typedef struct bPartyActionSpiritView {
    u8 unk0[8];
    s16 currentSpirit;
} bPartyActionSpiritView;

typedef char bEncounterActorPositionSizeCheck[sizeof(bEncounterActorPosition) == 0x10 ? 1 : -1];
typedef char bPartyActionSelectionSizeCheck[sizeof(bPartyActionSelectionView) == 0x20 ? 1 : -1];
typedef char bPartyActionPlaybackSizeCheck[sizeof(bPartyActionPlaybackView) == 0x10 ? 1 : -1];
typedef char bPartyActionTaskWorkSizeCheck[sizeof(bPartyActionTaskWorkView) == 0xD4 ? 1 : -1];
typedef char bEncounterSlotPlacementSizeCheck[sizeof(bEncounterSlotPlacement) == 3 ? 1 : -1];
typedef char bConsumableItemActionSizeCheck[sizeof(bConsumableItemActionView) == 0x24 ? 1 : -1];

void bBuildBorderedTerrainGrid(void);
void bCreateActorTaskAtGridPosition(s16);
void bPlaceEncounterActorsOnGrid(void);
void bSetupEncounterActorTasks(void);
void bPartyActorUseItem(UnkTask *);
void bPartyActorRunCrewSpecial(UnkTask *);

#endif
