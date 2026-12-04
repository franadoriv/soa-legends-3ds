#ifndef GAME_BATTLE_B_FULL_HP_REVIVAL_H
#define GAME_BATTLE_B_FULL_HP_REVIVAL_H

#include "game/battle/b_hp_mp_recovery.h"

/* [V] Word loads, output widths and selection strides follow the full body. */
typedef struct bFullHpRevivalActorView { u8 unk0[0x14]; u32 currentHp, maximumHp; } bFullHpRevivalActorView;
typedef struct bFullHpRevivalSelectionView { u8 unk0[8]; u8 hitResult; u8 unk9[23]; } bFullHpRevivalSelectionView;
typedef struct bFullHpRevivalStateView { u8 unk0[8]; u8 hitResult; u8 unk9[7]; } bFullHpRevivalStateView;
typedef bQueuedActionEffectWorkView bFullHpRevivalWorkView;

typedef char bFullHpRevivalSelectionSizeCheck[sizeof(bFullHpRevivalSelectionView) == 32 ? 1 : -1];
typedef char bFullHpRevivalStateSizeCheck[sizeof(bFullHpRevivalStateView) == 16 ? 1 : -1];

void bQueueFullHpRevival(s32, s16, s32, s8);

#endif
