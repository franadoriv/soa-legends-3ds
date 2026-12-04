#ifndef GAME_BATTLE_BATTLE_SETUP_H
#define GAME_BATTLE_BATTLE_SETUP_H

#include "game/task.h"
#include "game/system/character_record.h"

/* [V] Field widths, offsets and array strides follow all eight full bodies.
 * [I] These partial storage views do not recover historical type names. */
typedef struct battleEffectBonus { s8 kind; u8 unk1; s16 value; } battleEffectBonus;
typedef struct battleWeaponStats {
    u8 unk0[0x18]; s16 attackPower, accuracy; battleEffectBonus effect;
} battleWeaponStats;
typedef struct battleCharacterBase {
    u8 unk0[0xD]; u8 gridWidth, gridHeight; u8 unkF[9]; s16 traitFlags;
    u8 unk1A[0xA]; s16 unk24; u8 unk26[0xA]; f32 unk30;
    s16 elementMultipliers[6], effectMultipliers[16]; u8 unk60[0x38];
} battleCharacterBase;
typedef struct battleEnemyTemplate {
    u8 unk0[0x15]; u8 gridWidth, gridHeight; u8 unk17[3]; s16 traitFlags, unk1C;
    u8 unk1E[6]; u32 maximumHp; f32 unk28; s16 elementMultipliers[6], effectMultipliers[16];
    u8 unk58[4]; s16 primaryStats[5], combatStats[6];
} battleEnemyTemplate;
typedef struct battleActorStats {
    s16 unk0, unk2; u8 unk4, unk5, unk6, unk7; s16 unk8, unkA, unkC, unkE;
    u32 unk10, currentHp, maximumHp, statusFlags, equipmentStatusFlags; u8 unk24[4];
    s16 elementMultipliers[6], elementMultiplierChanges[6], effectMultipliers[16], effectMultiplierChanges[16], primaryStats[5], primaryStatChanges[5];
    s16 combatStats[6], combatStatChanges[6]; u8 gridWidth, gridHeight; s16 traitFlags; f32 unkB0;
    s16 unkB4, weaponId; u8 unkB8, unkB9; s16 unkBA;
    s16 baseElementMultipliers[6], baseEffectMultipliers[16], basePrimaryStats[5], baseCombatStats[6];
    u8 currentMp, maximumMp, weaponElement, unk101; s16 armorId, accessoryId;
    u8 unk106, unk107; s16 unk108, unk10A, unk10C; u8 unk10E[2]; void *definition;
} battleActorStats;
typedef struct battleCharacterProperties {
    s16 unk0; u8 unk2; u8 unk3[3]; s16 spiritGain; u8 unk8[2];
    s16 unkA, unkC, unkE; u8 unk10[4]; u32 equipmentStatusFlags; u8 unk18[4];
    s16 elementMultipliers[6], effectMultipliers[16], primaryStats[5], combatStats[6]; u8 unk5E[0x1A];
} battleCharacterProperties;
typedef struct battlePartyProperties {
    battleCharacterProperties characters[6]; s16 maximumSpirit, initialSpirit;
    u8 unk2D4[2]; s8 unk2D6; u8 unk2D7, unk2D8;
} battlePartyProperties;
typedef struct battleInventoryEntry { s16 itemId; s8 count; u8 unk3; } battleInventoryEntry;
typedef struct battleEncounterState {
    u8 unk0, unk1; s8 unk2, unk3; u8 unk4, unk5; s16 maximumSpirit, currentSpirit, availableSpirit, unkC;
    s16 unkE[8][2]; u8 unk2E[2]; u32 unk30, unk34;
    battleInventoryEntry consumableItems[80];
} battleEncounterState;
typedef struct battleEncounterSlot { s8 actorId, unk1, unk2; } battleEncounterSlot;
typedef struct battleEncounterRoster {
    s8 unk0, unk1; battleEncounterSlot slots[12];
} battleEncounterRoster;
typedef struct battleEventEncounter { u8 unk0, unk1[33]; s8 unk22, unk23, unk24; } battleEventEncounter;
typedef struct battleEventFile { u8 unk0[0x640]; battleEventEncounter encounters[200]; } battleEventFile;
typedef struct battleTemplateFileEntry { s32 templateId; u32 templateOffset; } battleTemplateFileEntry;
typedef struct battleEncounterDefinition { s8 unk0, unk1, enemyIds[8]; } battleEncounterDefinition;
typedef union battleEncounterFile {
    battleTemplateFileEntry templates[200];
    struct { u8 unk0[0x2A0]; battleEncounterDefinition encounters[200]; } setup;
} battleEncounterFile;
typedef struct battleEnemyTemplateChunk { battleEnemyTemplate enemyTemplate; u8 unk74[0x238]; } battleEnemyTemplateChunk;

typedef char battleActorSizeCheck[sizeof(battleActorStats) == 0x114 ? 1 : -1];
typedef char battleCharacterBaseSizeCheck[sizeof(battleCharacterBase) == 0x98 ? 1 : -1];
typedef char battleCharacterPropertiesSizeCheck[sizeof(battleCharacterProperties) == 0x78 ? 1 : -1];
typedef char battleEnemyTemplateChunkSizeCheck[sizeof(battleEnemyTemplateChunk) == 0x2AC ? 1 : -1];
typedef char battleEncounterStateSizeCheck[sizeof(battleEncounterState) == 0x178 ? 1 : -1];
typedef char battleEncounterRosterSizeCheck[sizeof(battleEncounterRoster) == 0x26 ? 1 : -1];
typedef char battleEventEncounterSizeCheck[sizeof(battleEventEncounter) == 0x25 ? 1 : -1];

void equipRecalcCharacterStats(s32);
void battleInitEnemyActor(battleActorStats *, battleEnemyTemplate *);
void battleInitPartyActor(s8, battleActorStats *);
void battleSetupEncounter(void);
battleEnemyTemplate *battleGetEnemyTemplate(u8);
s32 battlePartySuppressesSpirit(void);
void battleConsumeItem(s16);
void battleAddItem(s16);

#endif
