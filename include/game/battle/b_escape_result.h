#ifndef GAME_BATTLE_B_ESCAPE_RESULT_H
#define GAME_BATTLE_B_ESCAPE_RESULT_H

#include "types.h"
#include "game/system/game_state.h"

/* [V] Access widths/offsets and strides checked in the complete
 * 8006F020/8006F4B0 references and their record services.
 * [I] Address views and padding describe observed storage, not recovered
 * historical declarations or the number of records in the shared root. */
typedef struct bResultCharacterRecordView {
    u8 characterName[0xB];
    u8 level;
    u8 unkC[2];
    s8 maximumMp;
    u8 unkF[0xB];
    s16 maximumHp;
    s16 initialSpirit;
    s16 maximumSpirit;
    u8 unk20[4];
    s32 experience;
    u8 unk28[4];
    u8 learnedAbilityBits[5];
    u8 unk31[3];
    u8 skillLevels[6];
    s16 primaryStat0;
    s16 primaryStat1;
    s16 primaryStat2;
    s16 primaryStat3;
    s16 primaryStat4;
    s32 skillExperience[6];
} bResultCharacterRecordView;


typedef struct bResultCharacterPropertiesView {
    u8 unk0[6];
    s16 initialSpirit;
    u8 unk8[0x10];
    s32 experienceRemaining;
    u8 unk1C[0x44];
    s32 skillExperienceRemaining[6];
} bResultCharacterPropertiesView;

typedef struct bResultActorView {
    u8 unk0[0x1C];
    /* [I] volatile retains discarded/repeated loads observed in the binary;
     * a historical volatile qualifier is not established. */
    volatile u32 statusFlags;
    u8 unk20[0xE0];
    u8 weaponElement;
    u8 unk101[3];
} bResultActorView;

typedef struct bResultCharacter {
    s8 characterId;
    u8 active;
    u8 weaponElement;
    u8 level;
    s32 experience;
    s32 experienceRemaining;
    u8 skillLevels[6];
    u8 unk12[2];
    s32 skillExperienceRemaining[6];
    s16 primaryStat0Gain;
    s16 primaryStat1Gain;
    s16 primaryStat2Gain;
    s16 primaryStat3Gain;
    s16 primaryStat4Gain;
    s16 maximumHpGain;
    s16 initialSpiritGain;
    s16 maximumSpiritGain;
    s16 maximumMpGain;
    u8 learnedAbilityBits[5];
    u8 unk43;
} bResultCharacter;

typedef struct bResultItem {
    s16 itemId;
    s8 quantity;
    u8 unk3;
} bResultItem;

typedef struct bResultSummary {
    s32 experiencePerMember;
    s32 skillExperienceAward;
    s32 moneyAward;
    bResultItem items[3];
    s16 flags;
    u8 unk1A[2];
    u32 progressionTablesAddress;
    bResultCharacter characters[4];
} bResultSummary;

typedef struct bResultEnemyPairView {
    u8 unk0[2];
    u8 firstEnemyId;
    u8 unk3[2];
    u8 secondEnemyId;
} bResultEnemyPairView;

typedef struct bResultEnemyRosterView {
    u8 unk0[0xC];
    bResultEnemyPairView enemyPairs[4];
} bResultEnemyRosterView;

typedef struct bResultEncounterStateView {
    u8 unk0[4];
    s8 defeatOutcome;
    u8 unk5[7];
    s16 defeatedEnemyCount;
    u8 unkE[0x2A];
    u8 consumableItems[0x140];
} bResultEncounterStateView;

typedef struct bResultGameFlagsView {
    u8 unk0[0xC8];
    u32 unkC8;
} bResultGameFlagsView;

extern bResultSummary lbl_803082F8;
extern bResultActorView *lbl_80309DE4[12];
extern bResultCharacterPropertiesView lbl_8030B4D4[];
extern bResultGameFlagsView lbl_80310B3C;
extern s16 lbl_8034736A;
extern s32 lbl_80347370;
extern s32 lbl_8034737C;
extern bResultEnemyRosterView *lbl_80347384;
extern bResultEncounterStateView *lbl_80347390;
extern u32 lbl_803474D8;

void bFinalizePartyEscape(void);

#endif
