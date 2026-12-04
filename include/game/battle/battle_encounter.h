#ifndef GAME_BATTLE_BATTLE_ENCOUNTER_H
#define GAME_BATTLE_BATTLE_ENCOUNTER_H

#include "game/file.h"

/* [V] Access widths, array strides and fields checked against all three
 * reference functions. [I] Descriptive names and incomplete external layouts. */
typedef struct battleEncounterChoice {
    u16 formationIndex;
    u16 weight;
} battleEncounterChoice;

typedef struct battleEncounterGroup {
    u16 stageResourceId;
    u16 encounterRate;
    battleEncounterChoice choices[32];
} battleEncounterGroup;

typedef struct battleEncounterResourceBankView {
    s16 fileCount;
    u8 fileNameStorage[0x402];
    void *loadedData[32];
    fioLoadHandle *loadRequests[32];
} battleEncounterResourceBankView;

typedef struct battleEncounterRequestView {
    s16 eventEncounterId;
    u16 formationIndex;
    s16 stageResourceId;
    u8 unk6[0xD2];
} battleEncounterRequestView;

typedef struct battleEncounterFlagView {
    u8 unk0[0x80];
    u32 flags80;
    u32 flags84;
    u32 flags88;
} battleEncounterFlagView;

typedef struct battleEncounterSceneView {
    s32 previousSceneNumber;
    s32 sceneNumber;
    s8 sceneSuffix;
    u8 unk9[0xB];
} battleEncounterSceneView;

typedef struct battleEncounterRateSettingsView {
    u8 unk0[0x2D9];
    s8 encounterRateScale;
    u8 unk2DA[0x46];
} battleEncounterRateSettingsView;

typedef struct battleEncounterVariantView {
    u8 unk0[6];
    s8 sceneVariant;
    u8 unk7[0x119];
} battleEncounterVariantView;

/* [V] The reference addresses these external formats through one base.
 * No diagnostic or filename text is owned by this unit. */
typedef struct battleEncounterTextPoolView {
    u8 unk0[0x20];
    char groupPathFormat[0x10];
    char parameterPathFormat[0x14];
    char worldGroupPathFormat[0x10];
    char worldParameterPathFormat[0x10];
    char missingParametersMessage[0x1C];
    char missingGroupsMessage[0x20];
} battleEncounterTextPoolView;

s32 battleUpdateFieldEncounter(void);
void battleReleaseFieldEncounterResources(void);
void battleLoadEncountTables(void);

#endif
