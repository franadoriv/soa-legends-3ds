#ifndef GAME_SHIP_BATTLE_SB_COMMAND_SIMULATION_H
#define GAME_SHIP_BATTLE_SB_COMMAND_SIMULATION_H

#include "types.h"

/* [V] Access widths, allocation/copy sizes and strides checked throughout
 * 80143200-80146BF4. [I] Original names and unlisted meanings are unknown. */
typedef struct sbCommandInventoryEntry { s16 itemId; s8 quantity,unk3; } sbCommandInventoryEntry;
typedef struct sbCommandWeapon {
    u8 unk0[0x12]; s8 mode,attribute; s16 power,powerDelta,accuracy,accuracyDelta;
    s8 unk1C,spiritCost; u8 unk1E[4];
} sbCommandWeapon;
typedef struct sbCommandShipStats {
    u8 unk0[0x11]; s8 definitionIndex; u8 unk12[2]; s32 maxHp,currentHp;
    s16 physicalDefense,physicalDefenseDelta,magicDefense,magicDefenseDelta,speed,speedDelta; u8 unk28[0x18];
    s16 evasion,evasionDelta,magicPowerBonus; u8 unk46[0xA]; s16 attackDefenseBoostTurns,speedBoostTurns,weakenTurns,magicBlockTurns;
    u8 unk58[4]; u32 usedCrewAbilities; u16 unk60; sbCommandWeapon weapons[5];
} sbCommandShipStats;
typedef struct sbCommandPartyMember { u8 unk0[0xD]; s8 maxMp,currentMp; u8 unkF[0xD]; } sbCommandPartyMember;
typedef struct sbCommandInventory {
    s8 party[4]; s16 unk4,maxSpirit,currentSpirit,unkA,spiritRecovery;
    sbCommandInventoryEntry items[80],specialItems[30]; sbCommandPartyMember members[4];
    u16 unk236; sbCommandShipStats shipStats;
} sbCommandInventory;
typedef struct sbPhaseCommand {
    s8 kind,side,actorIndex,actorDefinitionIndex,unk4,mode; s16 actionIndex; s8 endPhase,attribute;
    s16 unkA,parameterId,executionFlags,startingSpirit,remainingSpirit,effectId; s8 statusBefore,statusAfter;
} sbPhaseCommand;
typedef struct sbCommandPhase {
    s16 firstSide,outcome,initiativeRule,enemyHitChance,playerHitChance,enemyDamageScale,playerDamageScale;
    sbPhaseCommand playerCommand,enemyCommand;
} sbCommandPhase;
typedef struct sbCommandResult {
    s8 kind,side,actorIndex,actorDefinitionIndex,mode,actionIndex,attribute,hitStatus; s16 parameterId,effectId; s32 damage;
} sbCommandResult;
typedef struct sbCommandResultGroup {
    s16 resultCount,spiritDelta; u32 unk4; s32 hpRecovery,damage; sbCommandResult results[8];
} sbCommandResultGroup;
typedef struct sbCommandDropPair { s16 unk0,unk2; } sbCommandDropPair;
typedef struct sbCommandSimulation {
    s16 playerStatusFlags,enemyStatusFlags,outcome; sbCommandDropPair rewardItems[4]; u16 unk16;
    s32 rewardExperience,rewardMoney; sbCommandShipStats *playerStats,*enemyStats;
    s8 phaseCount; u8 turnFlags[2],unk2B; sbCommandPhase phaseRows[4];
    sbCommandResultGroup playerResults[8],enemyResults[8],exchangeResults;
} sbCommandSimulation;
typedef struct sbEnemyRuleAction { s16 kind,actionIndex,parameterId,endPhaseOffset; } sbEnemyRuleAction;
typedef struct sbEnemyCommandRule { s16 conditionKind,conditionValue; sbEnemyRuleAction passAction,failAction; } sbEnemyCommandRule;
typedef struct sbEnemyCommandRuleRow { sbEnemyCommandRule phases[4]; } sbEnemyCommandRuleRow;

#ifdef __MWERKS__
typedef char sbCommandShipStatsSize[sizeof(sbCommandShipStats)==0x10C ? 1 : -1];
typedef char sbCommandWeaponSize[sizeof(sbCommandWeapon)==0x22 ? 1 : -1];
typedef char sbCommandPartyMemberSize[sizeof(sbCommandPartyMember)==0x1C ? 1 : -1];
typedef char sbCommandInventorySize[sizeof(sbCommandInventory)==0x344 ? 1 : -1];
typedef char sbPhaseCommandSize[sizeof(sbPhaseCommand)==0x18 ? 1 : -1];
typedef char sbCommandPhaseSize[sizeof(sbCommandPhase)==0x3E ? 1 : -1];
typedef char sbCommandResultSize[sizeof(sbCommandResult)==0x10 ? 1 : -1];
typedef char sbCommandResultGroupSize[sizeof(sbCommandResultGroup)==0x90 ? 1 : -1];
typedef char sbCommandSimulationSize[sizeof(sbCommandSimulation)==0xAB4 ? 1 : -1];
typedef char sbEnemyCommandRuleRowSize[sizeof(sbEnemyCommandRuleRow)==0x50 ? 1 : -1];
#endif

s32 sbDropCheckPlayerHpAtLeast70Percent(void),sbDropCheckOneInTwo(void),sbDropCheckOneInFive(void),sbDropCheckOneInTen(void),sbDropCheckOneInHundred(void),sbDropCheckAlways(void);
void sbResolveEnemyPhaseCommand(s32),sbResolveEnemyWeaponTarget(sbPhaseCommand *,s32,s32),sbBuildEnemyPhaseCommand(sbPhaseCommand *,s32),sbResolvePlayerPhaseCommand(s32),sbResolvePlayerWeaponTarget(sbPhaseCommand *,s32,s32);
s32 sbApplyPhaseStatChanges(s32,s32);
void sbBuildPlayerPhaseCommand(sbPhaseCommand *,s32),sbAdvanceCommandResultBanks(void),sbAdvanceTurnStatus(void),sbTickShipStatusDurations(sbCommandShipStats *,s32),sbResolveExchangeAction(s32,s32),fn_80144E5C(void),sbCommitSimulationResults(void),sbAllocateCommandSimulation(void),sbBuildExchangeResultGroup(s32,s32),sbBuildOrderedExchangeResults(s32,s32);
sbEnemyRuleAction *sbSelectEnemyRuleAction(s32,s32);
s32 sbIsShipStatusActive(s32,s32,s32),sbRollEscapeCheck(sbCommandResult *,sbCommandShipStats *,sbCommandShipStats *),sbRollWeaponHit(sbCommandResult *,s32),sbRollWeaponCritical(sbCommandResult *,s32);
void sbDispatchCommandEffect(sbCommandResult *,s32),sbEffectRestoreMemberMp(sbCommandResult *,s32),sbEffectDoubleSpiritRecovery(sbCommandResult *,s32),sbEffectHalveSpiritDelta(sbCommandResult *,s32),fn_8014644C(sbCommandResult *,s32),sbEffectSetInitiativeFlag(sbCommandResult *,s32),sbEffectSetMagicFilter(sbCommandResult *,s32),sbEffectBlockWeaponDamage(sbCommandResult *,s32),sbEffectBoostStatsForTurn(sbCommandResult *,s32),sbEffectAccumulateDamage(sbCommandResult *,s32);

#endif
