#ifndef GAME_BATTLE_B_FINA_WEAPON_MODEL_H
#define GAME_BATTLE_B_FINA_WEAPON_MODEL_H

#include "game/task.h"

/* [V] Access widths/offsets checked against all three complete bodies.
 * [I] These partial views do not recover historical declarations. */
typedef struct bFinaWeaponActorWorkView { s16 slotId, modelId; } bFinaWeaponActorWorkView;
typedef struct bFinaWeaponStatsView { u8 unk0[0xB6]; s16 weaponId; } bFinaWeaponStatsView;

typedef struct bFinaWeaponNamePoolView {
    u8 unk0[0x160];
    char invalidWeaponIdFormat[20], invalidModelIdTitle[20], resumeInstruction[28], modelFileNameFormat[12];
} bFinaWeaponNamePoolView;

typedef char bFinaWeaponActorWorkSizeCheck[sizeof(bFinaWeaponActorWorkView) == 4 ? 1 : -1];
typedef char bFinaWeaponStatsSizeCheck[sizeof(bFinaWeaponStatsView) == 0xB8 ? 1 : -1];
typedef char bFinaWeaponNamePoolSizeCheck[sizeof(bFinaWeaponNamePoolView) == 0x1B0 ? 1 : -1];

s32 bFinaWeaponMatchesResourceId(s32);
void bFinaWeaponBuildModelFileName(char *);
s32 bFinaWeaponGetModelId(s16);

#endif
