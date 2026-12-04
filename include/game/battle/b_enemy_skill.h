#ifndef GAME_BATTLE_B_ENEMY_SKILL_H
#define GAME_BATTLE_B_ENEMY_SKILL_H

#include "game/task.h"

/* [V] Widths, offsets and array strides checked against 80087074-80087844.
 * [I] Field names describe their uses; historical declarations are unknown. */
typedef struct bEnemySkillTaskWorkView {
    s16 actorSlot;
    s16 actorId;
    u32 actionFlags;
    u8 pad8[4];
    u8 gridX;
    u8 gridY;
    u8 padE[0x29];
    u8 resultPending;
} bEnemySkillTaskWorkView;

typedef struct bEnemySkillCommandView {
    s32 commandKind;
    s8 targetSlot;
    u8 pad5;
    s16 actionId;
    u8 pad8[0x18];
} bEnemySkillCommandView;

typedef struct bEnemySkillActionStateView {
    u8 pad0[4];
    s8 targetSlot;
    u8 pad5;
    s16 actionId;
    u8 pad8[5];
    s8 resumeTargetSlot;
    u8 padE[2];
} bEnemySkillActionStateView;

typedef struct bEnemySkillActorHistoryView {
    u8 pad0[0x10];
    u32 actionFlags;
    u8 pad14[0x10];
    s16 special;
} bEnemySkillActorHistoryView;

typedef struct bEnemySkillDefinitionView {
    u8 pad0[0x15];
    s8 effectCategory;
    s8 effectKind;
    u8 targetMode;
    u8 pad18[0xC];
} bEnemySkillDefinitionView;

typedef char bEnemySkillCommandSizeCheck[sizeof(bEnemySkillCommandView) == 0x20 ? 1 : -1];
typedef char bEnemySkillActionStateSizeCheck[sizeof(bEnemySkillActionStateView) == 0x10 ? 1 : -1];
typedef char bEnemySkillDefinitionSizeCheck[sizeof(bEnemySkillDefinitionView) == 0x24 ? 1 : -1];

void bEnemyActorAcquireResumeTarget(UnkTask *task);
void bEnemyActorExecuteSkill(UnkTask *task);

#endif
