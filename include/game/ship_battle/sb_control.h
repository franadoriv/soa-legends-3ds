#ifndef GAME_SHIP_BATTLE_SB_CONTROL_H
#define GAME_SHIP_BATTLE_SB_CONTROL_H

#include "types.h"
#include "game/task.h"
#include "game/ship_battle/sb_command_simulation.h"
#include "game/script/scpt_ship_battle.h"

/* [V] Access widths and strides checked against 80146BF4-801491CC.
 * [I] These are partial layouts; historical type and field names are unknown. */
typedef struct sbShipStats {
    u8 unk0[0x14]; s32 maxHp, currentHp;
    s16 physicalDefense, physicalDefenseDelta, magicDefense, magicDefenseDelta, speed, speedDelta;
    s16 resistance[6]; u8 unk34[0xC];
    s16 evasion, evasionDelta, unk44; u8 unk46[0xA];
    s16 attackDefenseBoostTurns, speedBoostTurns, weakenTurns, magicBlockTurns;
    u8 unk58[0xA]; sbCommandWeapon weapons[5];
} sbShipStats;

typedef struct sbPlayerInventory {
    u8 unk0[6]; s16 maxSpirit, currentSpirit; u8 unkA[0x22E];
    sbShipStats shipStats;
} sbPlayerInventory;

typedef struct sbCombatState {
    s16 flags[2]; u8 unk4[0x1C]; sbShipStats *playerStats, *enemyStats;
    u8 unk28, unk29, unk2A, unk2B; sbCommandPhase phaseRows[4];
    sbCommandResultGroup playerResults[8], enemyResults[8];
} sbCombatState;

typedef struct sbTaskDefinition { u8 unk0[0x24]; char name[1]; } sbTaskDefinition;
typedef struct sbShipPathState { u8 unk0[0x84]; UnkTask *pathTask; } sbShipPathState;
typedef struct sbActorWork {
    u8 unk0[0xE8]; void *motion; u8 unkEC[0x8E]; u16 objectId;
    u8 unk17C[0x4C]; sbTaskDefinition *definition;
    u8 unk1CC[0x18]; sbShipPathState *pathState;
} sbActorWork;
typedef struct sbCameraControl { UnkTask *parentTask, *rootTask; s32 motionEnabled; } sbCameraControl;
typedef struct sbShipRegistryEntry {
    UnkTask *task; s32 unk4, currentHp, unkC, statsIndex;
} sbShipRegistryEntry;
typedef struct sbScenePhase {
    s32 phaseIndex, durationFrames, startFrame, unkC, unk10, unk14, unk18, initiativeRule, enemyShipId;
    u32 enemyHitChance, enemyDamageScale, playerHitChance, playerDamageScale; f32 unk34, unk38, unk3C, unk40;
    u16 unk44, menuOptionsIndex; s32 enemyCommandKind, enemyCommandMode, enemyCommandParameter, enemyCommandEnd;
} sbScenePhase;
typedef struct sbSceneSchedule {
    s32 phaseCount, totalFrames; sbScenePhase *phases;
} sbSceneSchedule;
typedef struct sbMenuOption { s16 type, value; } sbMenuOption;
typedef struct sbEntryNode sbEntryNode;
struct sbEntryNode {
    u32 unk0; sbEntryNode *firstChild, *parent, *lastChild, *nextSibling, *previousSibling;
};

#ifdef __MWERKS__
typedef char sbShipStatsSize[sizeof(sbShipStats) == 0x10C ? 1 : -1];
typedef char sbPlayerInventorySize[sizeof(sbPlayerInventory) == 0x344 ? 1 : -1];
typedef char sbCombatStateSize[sizeof(sbCombatState) == 0xA24 ? 1 : -1];
typedef char sbActorWorkSize[sizeof(sbActorWork) == 0x1E8 ? 1 : -1];
typedef char sbShipRegistryEntrySize[sizeof(sbShipRegistryEntry) == 0x14 ? 1 : -1];
typedef char sbScenePhaseSize[sizeof(sbScenePhase) == 0x58 ? 1 : -1];
typedef char sbSceneScheduleSize[sizeof(sbSceneSchedule) == 0xC ? 1 : -1];
typedef char sbEntryNodeSize[sizeof(sbEntryNode) == 0x18 ? 1 : -1];
#endif

s32 sbCalcDamage(s32, s32, s32, s32, sbCommandResult *);
void sbEffectRestoreAllSpirit(sbCommandResult *, s32);
void sbEffectRestoreSpirit(sbCommandResult *, s32);
void sbEffectRepairHp(sbCommandResult *, s32);
void sbEffectRepairAllHp(sbCommandResult *, s32);
void sbEffectBlockMagic(sbCommandResult *, s32);
void sbEffectBoostAttackDefense(sbCommandResult *, s32);
void sbEffectBoostSpeed(sbCommandResult *, s32);
void sbEffectWeakenStats(sbCommandResult *, s32);
void fn_80147CC4(sbCommandResult *, s32);
s32 sbChooseInitiative(sbCommandPhase *);
void sbSetMenuRows(s32, s32);
void fn_80147DC8(s32, s32);
void sbExitToScript(char *);
void sbReturnToFieldScript(void);
void sbEnterBattleScript(char *);
void fn_80147EA4(s32);
void fn_80147EA8(s32);
void sbGetInfo(u32);
s32 sbGetActionInfoCode(s32, u32);
void sbDisableCameraMotion(void);
void sbEnableCameraMotion(void);
void sbExportFrameToScript(void);
void fn_80148188(s32);
void fn_8014818C(u16, s32);
void sbStopClock(void);
void sbRunClock(void);
void sbBeginCommandMenu(void);
void sbSetCameraRootTasks(u32, u32);
void sbSetShipOrCameraPath(u16, u32);
void sbSetMenuOptions(scptSbMenuOptionOperands *);
void sbApplyPendingScene(void);
void sbSetCurrentScene(s32);
void SbCommandEnemy(s32, s32, s32, s32, s32);
void SbScene(scptSbSceneOperands *);
void sbSceneTableEnd(s32);
void sbSceneTableStart(s32);
void sbFreeMenuOptions(void);
void sbInitSceneControl(void);
void sbEntryNodeReset(sbEntryNode *);
void sbEntryNodeDetachFromParent(sbEntryNode *);
void sbEntryNodeDestroyRecursive(sbEntryNode *);
void sbFreeEntryNodeRoots(void);
void sbInitEntryNodeRoots(void);
void sbPruneOrphanedEntryNodes(void);

#endif
