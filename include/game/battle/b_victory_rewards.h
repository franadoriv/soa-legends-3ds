#ifndef GAME_BATTLE_B_VICTORY_REWARDS_H
#define GAME_BATTLE_B_VICTORY_REWARDS_H

#include "game/battle/b_escape_result.h"
#include "game/battle/b_turn_completion.h"

/* [V] Field widths checked against the complete bApplyVictoryRewards reference,
 * 2026-11-10. [I] Names, padding and historical types are unknown. */
typedef struct bResultsEnemyDrop {
    s16 quantity;
    s16 itemId;
} bResultsEnemyDrop;

typedef struct bResultsEncounterStateView {
    u8 unk0;
    s8 skillExperienceReward;
    u8 unk2[0xA];
    s16 defeatedEnemyCount;
    bResultsEnemyDrop enemyDrops[8];
    u8 unk2E[2];
    s32 experienceReward;
    s32 goldReward;
    u8 consumableItems[0x140];
} bResultsEncounterStateView;

typedef struct bResultsEncounterConfigView {
    s16 eventId;
    u8 unk2[0xD6];
} bResultsEncounterConfigView;

extern bResultsEncounterConfigView lbl_803097F0;
extern s16 bVictoryReadyCountdown;

void bApplyVictoryRewards(void);

#endif
