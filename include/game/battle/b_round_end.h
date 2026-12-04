#ifndef GAME_BATTLE_B_ROUND_END_H
#define GAME_BATTLE_B_ROUND_END_H

#include "game/battle/b_turn_completion.h"

/* [V] Widths/strides checked against the complete bUpdateRoundEnd reference,
 * 2026-11-10. [I] Prefix views/padding describe observed accesses;
 * historical declarations are unknown. */
typedef struct bRoundEndEnemyDefinitionView {
    u8 unk0[0x60];
    s16 primaryStat2;
} bRoundEndEnemyDefinitionView;

typedef struct bRoundEndActorStatsView {
    s16 hpRegeneration;
    u8 unk2[2];
    /* [I] Volatile retains the separate countdown store and reload. */
    volatile s8 statusRoundsRemaining;
    u8 unk5[3];
    s16 counterattackGain;
    s16 counterattackGainModifier;
    u8 unkC[8];
    s32 currentHp;
    s32 maximumHp;
    /* [I] Volatile retains the original's separate flag accesses. */
    volatile u32 statusFlags;
    u8 unk20[0x20];
    s16 effectMultipliers[16];
    u8 unk60[0x54];
    s16 counterattackChance;
    u8 unkB6[0x12];
    s16 baseEffectMultipliers[16];
    u8 unkE8[0x16];
    s8 currentMp;
    s8 maximumMp;
    u8 weaponElement;
    u8 unk101[9];
    s16 equipmentHpRegeneration;
    s16 equipmentSpiritGain;
    u8 unk10E[2];
    bRoundEndEnemyDefinitionView *definition;
} bRoundEndActorStatsView;

typedef struct bRoundEndActorWorkView {
    u8 unk0[4];
    u32 flags;
    u8 unk8[0x30];
    volatile s32 unk38;
    volatile s32 damageAmount;
} bRoundEndActorWorkView;

typedef struct bRoundEndSpiritView {
    u8 unk0[8];
    s16 currentSpirit;
    s16 availableSpirit;
} bRoundEndSpiritView;

typedef struct bRoundEndPendingDefeatState {
    s32 actorMask;
    u32 unk4; /* [V] The owning unit does not access this word; meaning unknown. */
} bRoundEndPendingDefeatState;

extern s16 lbl_80309DCC[12];
extern u32 bRoundEndDefeatCountdown;
extern bRoundEndPendingDefeatState bRoundEndPendingDefeats;
extern s32 lbl_80347328;
extern s32 lbl_8034732C;
extern s32 lbl_80347330;
extern u8 lbl_80347340;
extern u32 lbl_80347344;
extern UnkTask *lbl_8034736C;

void bUpdateRoundEnd(void);

#endif
