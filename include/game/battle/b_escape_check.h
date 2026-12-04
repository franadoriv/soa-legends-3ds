#ifndef GAME_BATTLE_B_ESCAPE_CHECK_H
#define GAME_BATTLE_B_ESCAPE_CHECK_H

#include "types.h"

/* [V] Offsets, signed loads and record strides checked in 80010340-80010584.
 * [I] Partial views and field names do not recover historical declarations. */
typedef struct bEscapeActorStatsView {
    u8 unk0[8]; s16 counterattackGain; u8 unkA[0xA];
    s32 currentHp, maximumHp; u32 statusFlags;
    u8 unk20[0x68]; s16 unk88; u8 unk8A[0x2A]; s16 counterattackChance;
} bEscapeActorStatsView;
typedef struct bEscapeCharacterRecordView {
    u8 unk0[0xB]; s8 level; u8 unkC[0x50];
} bEscapeCharacterRecordView;
typedef struct bEscapeEncounterStateView {
    u8 escapeDifficulty, unk1; s8 partyEscapeChanceOverride, enemyEscapeChanceOverride;
} bEscapeEncounterStateView;
typedef struct bEscapeRankBonusView {
    u8 unk0[0x20]; s16 escapeChanceBonus;
} bEscapeRankBonusView;

s32 bRollEscapeSuccess(s32);

#endif
