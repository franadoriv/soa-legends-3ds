#ifndef GAME_BATTLE_B_SPIRIT_H
#define GAME_BATTLE_B_SPIRIT_H

#include "game/battle/b_turn_queue.h"

/* [V] Target accesses use a0x78-byte stride and signed16 fields.
 * [V] Word fields0x18/0x60-0x74 are also checked in adjacent8006F020.
 * [I] Padding and the state prefix describe only observed accesses. */
typedef struct bRoundSpiritCharacterView {
    u8 unk0[6];
    s16 spiritGain;
    u8 unk8[0x10];
    u32 experienceRemaining;
    u8 unk1C[0x44];
    u32 skill0ExperienceRemaining, skill1ExperienceRemaining, skill2ExperienceRemaining, skill3ExperienceRemaining, skill4ExperienceRemaining, skill5ExperienceRemaining;
} bRoundSpiritCharacterView;

typedef struct bRoundSpiritEncounterView {
    u8 unk0[6];
    s16 maximumSpirit;
    s16 currentSpirit;
    s16 availableSpirit;
} bRoundSpiritEncounterView;

extern s16 lbl_80309DCC[12];
extern bRoundSpiritCharacterView lbl_8030B4D4[];
extern bRoundSpiritEncounterView *lbl_80347390;

void bRestorePartySpiritForRound(void);

#endif
