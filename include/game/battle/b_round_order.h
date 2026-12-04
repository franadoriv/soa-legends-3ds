#ifndef GAME_BATTLE_B_ROUND_ORDER_H
#define GAME_BATTLE_B_ROUND_ORDER_H

#include "game/battle/b_ai_rules.h"
#include "game/battle/battle_setup.h"

/* [V] Widths and strides checked against the full 80070C18-800715F0
 * reference. [I] Historical names and qualifiers are unknown. */
typedef struct bRoundActorStatsView {
    s16 hpRegeneration;
    u8 unk2[0xE];
    u32 actionHistoryFlags;
    u8 unk14[8];
    u32 statusFlags;
    u32 equipmentStatusFlags;
    s16 unk24;
    s16 unk26;
    u8 unk28[0x18];
    s16 effectMultipliers[16];
    u8 unk60[0x28];
    s16 turnSpeed;
    u8 unk8A[0x74];
    u8 currentMp;
    u8 unkFF[0xB];
    s16 equipmentHpRegeneration;
} bRoundActorStatsView;

typedef struct bRoundCommandView {
    s32 commandKind;
    s8 targetSlot;
    u8 targetSelector;
    s16 actionId;
    u8 unk8[8];
    s32 roundStartCommandKind;
    s8 roundStartTargetSlot;
    u8 unk15;
    s16 roundStartActionId;
    u8 unk18[2];
    s16 roundStartItemId;
    s8 roundStartItemTargetSlot;
    u8 unk1D[3];
} bRoundCommandView;

typedef struct bRoundTurnRank {
    s8 actorSlot;
    u8 unk1[3];
    s32 priority;
    u32 unk8;
} bRoundTurnRank;

typedef struct bRoundActorIdentityView {
    u8 unk0[2];
    s16 actorId;
} bRoundActorIdentityView;

typedef struct bRoundLearnedAbilitiesView {
    u8 unk0[0x30];
    u8 learnedSkillBits32To39;
    u8 learnedSkillBits40To47;
    u8 learnedSkillBits48To55;
    u8 unk33[0x29];
} bRoundLearnedAbilitiesView;

typedef struct bRoundConsumableItemView {
    u8 unk0[0x14];
    s8 consumptionChance;
    u8 unk15[0xF];
} bRoundConsumableItemView;

typedef char bRoundCommandSizeCheck[sizeof(bRoundCommandView) == 0x20 ? 1 : -1];
typedef char bRoundTurnRankSizeCheck[sizeof(bRoundTurnRank) == 0xC ? 1 : -1];
typedef char bRoundLearnedAbilitiesSizeCheck[sizeof(bRoundLearnedAbilitiesView) == 0x5C ? 1 : -1];
typedef char bRoundConsumableItemSizeCheck[sizeof(bRoundConsumableItemView) == 0x24 ? 1 : -1];

extern bRoundTurnRank bRoundTurnRanks[12];

void bPrepareRoundTurnOrder(void);

#endif
