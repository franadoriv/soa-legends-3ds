#ifndef GAME_BATTLE_BATTLE_ENCOUNTER_SELECTION_H
#define GAME_BATTLE_BATTLE_ENCOUNTER_SELECTION_H

#include "types.h"

/* [V] Field widths and layouts checked in battleSelectEncounterTables. Unused fields and
 * the original type names remain unknown. */
typedef struct battleEncounterSceneState {
    s32 previousSceneNumber;
    s32 sceneNumber;
    u8 unk8[0xC];
} battleEncounterSceneState;

typedef struct battleEncounterTableOffsetEntry {
    u8 unk0[0x1C];
    u32 relativeOffset;
} battleEncounterTableOffsetEntry;

typedef struct battleEncounterGroupHeader {
    u8 resourceIdBytes[2];
    u16 encounterRate;
} battleEncounterGroupHeader;

void battleRequestEncounter(s32 useRequestedGroup, s32 groupIndex, s32 resourceId, s32 transitionId);
s32 battleSelectEncounterTables(void);

#endif
