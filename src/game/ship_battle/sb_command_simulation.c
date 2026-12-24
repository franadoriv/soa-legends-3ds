#include "game/ship_battle/sb_command_simulation.h"
#include "game/system/game_state.h"
#ifdef PORT_GUEST
#include "port_cheats.h"
#endif

typedef sbCommandInventoryEntry Entry;
typedef sbCommandWeapon Skill;
typedef sbCommandShipStats Stats;
typedef sbCommandInventory Inventory;
typedef sbPhaseCommand Command;
typedef sbCommandPhase Row;
typedef sbCommandResult Result;
typedef sbCommandResultGroup Group;
typedef sbCommandSimulation Root;
typedef sbEnemyRuleAction Action;
typedef sbEnemyCommandRule Rule;
typedef sbEnemyCommandRuleRow RuleRow;
typedef struct sbCommandMagicDefinition {
    u8 unk0[0x11]; s8 attribute; u8 unk12[0x12]; s8 unk24,unk25; s16 effectId;
    s8 spiritCost,effectTurns; s16 effectAmount; u8 unk2C[4];
} sbCommandMagicDefinition;
typedef struct sbCommandAbilityDefinition {
    u8 unk0[0x12]; s8 itemEffectId,itemEffectTurns,consumeChance,unk15,crewEffectId,crewSpiritCost;
    u8 unk18[4]; s16 effectAmount; s8 attribute,usesMagicDefense; u32 unk20;
} sbCommandAbilityDefinition;
typedef struct sbCommandEnemyWeaponDefinition { s16 power,unk2,accuracy,unk6,unk8; } sbCommandEnemyWeaponDefinition;
typedef struct sbCommandEnemyDefinition {
    u8 unk0[0x20]; s16 criticalChance; u8 unk22[0x10]; sbCommandEnemyWeaponDefinition weapons[5];
    s32 rewardExperience,rewardMoney; sbCommandDropPair drops[3];
} sbCommandEnemyDefinition;
typedef struct sbCommandBattleCharacterView {
    u8 unk0[6]; s16 focusSpirit; u8 unk8[0x10]; s32 experience; u8 unk1C[0x2C];
    s16 weaponPowerBonus,magicPowerBonus,defenseBonus; u8 unk4E[0x2A];
} sbCommandBattleCharacterView;
typedef struct sbCommandBattlePartyView { sbCommandBattleCharacterView characters[6]; u32 unk2D0; s8 phaseCount; } sbCommandBattlePartyView;
typedef struct sbCommandSaveCharacterView {
    u8 unk0[0xB]; s8 level,unkC,unkD,unkE,unkF; u8 unk10[0xA];
    s16 unk1A,unk1C,unk1E; u8 unk20[4]; s32 experience; u8 unk28[0xC];
    s16 unk34,unk36,unk38,unk3A,unk3C,unk3E,criticalChance,unk42; u8 unk44[0x18];
} sbCommandSaveCharacterView;
typedef struct sbCommandPhaseFlagsView { u8 unk0[0x34]; f32 playerFirstFlags,playerSecondFlags,enemyFirstFlags,enemySecondFlags; } sbCommandPhaseFlagsView;
typedef struct sbCommandSelections { u8 unk0[0x14]; s8 commands[4][5]; } sbCommandSelections;
typedef struct sbCommandRewardCharacter {
    s8 characterId,active,unk2,level; s32 experience,battleExperience; u8 unkC[0x20];
    s16 unk2C,unk2E,unk30,unk32,unk34,unk36,unk38,unk3A,unk3C; u8 unk3E[6];
} sbCommandRewardCharacter;
typedef struct sbCommandRewardItem { s16 itemId; s8 quantity,unk3; } sbCommandRewardItem;
typedef struct sbCommandRewards {
    s32 experiencePerMember,unk4,moneyAward; sbCommandRewardItem items[3]; s16 unk18; u16 unk1A;
    void *context; sbCommandRewardCharacter characters[4];
} sbCommandRewards;

#ifdef __MWERKS__
typedef char sbCommandEnemyDefinitionSize[sizeof(sbCommandEnemyDefinition)==0x78 ? 1 : -1];
typedef char sbCommandBattleCharacterViewSize[sizeof(sbCommandBattleCharacterView)==0x78 ? 1 : -1];
typedef char sbCommandSaveCharacterViewSize[sizeof(sbCommandSaveCharacterView)==0x5C ? 1 : -1];
typedef char sbCommandRewardCharacterSize[sizeof(sbCommandRewardCharacter)==0x44 ? 1 : -1];
typedef char sbCommandMagicDefinitionSize[sizeof(sbCommandMagicDefinition)==0x30 ? 1 : -1];
typedef char sbCommandAbilityDefinitionSize[sizeof(sbCommandAbilityDefinition)==0x24 ? 1 : -1];
#endif

extern Root *lbl_8034727C;
extern s32 lbl_80347278,lbl_803472BC;
extern RuleRow *sbEnemyCommandRuleTable;
extern sbCommandPhaseFlagsView *lbl_803472A4;
extern sbCommandMagicDefinition lbl_802C4BF0[];
extern sbCommandAbilityDefinition lbl_802C7C34[],lbl_802D8A2C[],lbl_802D8E64[];
extern sbCommandEnemyDefinition lbl_802D6934[];
extern sbCommandBattlePartyView lbl_8030B4D4;
extern sbCommandRewards lbl_803082F8;
extern sbCommandSelections lbl_80308E90;
extern void *lbl_803474D8;
u32 lbl_80346F78[2];

extern s32 rand(void),sbDropCheckCrew9Active(void),sbDropCheckCrew8Active(void);
extern Inventory *sbMenuGetSnapshot(void);
extern Stats *sbMenuGetEnemyShipStats(void);
extern void *fn_801E1C7C(u32),*fn_801E1A74(s32,u32),*memZeroFill(void *,u32);
extern void memFree(void *),memCopy(void *,void *,u32),menuCommitSnapshotToSave(void),partyRecalcDerivedStats(void),inventoryAddItem(s32);
extern s32 characterSetExperienceAndLevelUp(s32,s32),sbChooseInitiative(Row *),sbCalcDamage(s32,s32,s32,s32,Result *);
extern void sbEffectRepairHp(Result *,s32),sbEffectRepairAllHp(Result *,s32),sbEffectRestoreSpirit(Result *,s32),sbEffectRestoreAllSpirit(Result *,s32),sbEffectBoostSpeed(Result *,s32),sbEffectBoostAttackDefense(Result *,s32),sbEffectWeakenStats(Result *,s32),fn_80147CC4(Result *,s32),sbEffectBlockMagic(Result *,s32);

s32 (*sbDropConditionChecks[8])(void)={sbDropCheckAlways,sbDropCheckOneInHundred,sbDropCheckOneInTen,sbDropCheckOneInFive,sbDropCheckOneInTwo,sbDropCheckPlayerHpAtLeast70Percent,sbDropCheckCrew9Active,sbDropCheckCrew8Active};

#pragma dont_inline on
#define COPY_COMMAND(out,in) do { \
    (out)->kind=(in)->kind; (out)->side=(in)->side; (out)->actorIndex=(in)->actorIndex; (out)->actorDefinitionIndex=(in)->actorDefinitionIndex; \
    (out)->mode=(in)->mode; (out)->actionIndex=(in)->actionIndex; (out)->attribute=(in)->attribute; \
    (out)->parameterId=(in)->parameterId; (out)->effectId=(in)->effectId; \
} while (0)
#define MAP_KIND(out,value) do { \
    switch (value) { case 0: (out)=4; break; case 1: (out)=5; break; case 2: (out)=6; break; case 3: (out)=3; break; default: (out)=-1; break; } \
} while (0)

/* NON_MATCHING: sbDropCheckPlayerHpAtLeast70Percent - Direct negation, explicit branches and a real inline predicate eliminate the reference's redundant word-boolean normalizations; the double-precision 0.7 comparison and returned zero/one value are preserved. */
s32 sbDropCheckPlayerHpAtLeast70Percent(void)
{
    Stats *stats=lbl_8034727C->playerStats; s32 result=(f64)stats->currentHp>=0.7*(f64)stats->maxHp; return !!result;
}
s32 sbDropCheckOneInTwo(void) { return (rand()&1)==0; }
s32 sbDropCheckOneInFive(void) { return rand()%5==0; }
s32 sbDropCheckOneInTen(void) { return rand()%10==0; }
s32 sbDropCheckOneInHundred(void) { return rand()%100==0; }
s32 sbDropCheckAlways(void) { return 1; }

/* NON_MATCHING: sbResolveEnemyPhaseCommand - Indexed/walking and for/do loops plus empty-kind cases retain branch placement and bank/loop GPRs; span, selected and self targets and all eight updates are complete. */
void sbResolveEnemyPhaseCommand(s32 phaseIndex)
{
    Command *command=&lbl_8034727C->phaseRows[phaseIndex].enemyCommand; Group *group; Result *result; s32 i;
    sbMenuGetEnemyShipStats(); group=&lbl_8034727C->playerResults[phaseIndex];
    switch (command->kind) {
    case 3: command->executionFlags|=2; break;
    case 4:
        switch (command->mode) {
        case 1: for (i=phaseIndex;i<=command->endPhase;i++) sbResolveEnemyWeaponTarget(command,i,phaseIndex); break;
        case 2: sbResolveEnemyWeaponTarget(command,command->endPhase,phaseIndex); break;
        case 0: case 3: sbResolveEnemyWeaponTarget(command,phaseIndex,phaseIndex); break;
        }
        break;
    case 5:
        result=&group->results[phaseIndex]; COPY_COMMAND(result,command); result->hitStatus=1;
        if ((lbl_8034727C->turnFlags[0]&4)!=0) {
            if (lbl_802C4BF0[command->parameterId].unk24==0) result->hitStatus=0;
        } else if ((lbl_8034727C->enemyStatusFlags&8)!=0) result->hitStatus=0;
        else if (lbl_8034727C->phaseRows[phaseIndex].enemyHitChance==255) result->hitStatus=0;
        break;
    }
    for (i=0;i<8;i++) { sbDispatchCommandEffect(&group->results[i],phaseIndex); group->damage+=group->results[i].damage; }
}

void sbResolveEnemyWeaponTarget(Command *command,s32 targetPhase,s32 sourcePhase)
{
    Result *result=&lbl_8034727C->playerResults[targetPhase].results[sourcePhase]; s32 flags;
    COPY_COMMAND(result,command);
    if (lbl_8034727C->phaseRows[sourcePhase].firstSide==2) flags=(s32)lbl_803472A4->enemyFirstFlags; else flags=(s32)lbl_803472A4->enemySecondFlags;
    switch (command->mode) {
    case 1:
        if ((flags&1)!=0) result->hitStatus=4;
        else if (sbRollWeaponHit(result,targetPhase)!=0) sbRollWeaponCritical(result,targetPhase);
        break;
    case 0:
        if ((flags&2)!=0) result->hitStatus=4;
        else if (sbRollWeaponHit(result,targetPhase)!=0) sbRollWeaponCritical(result,targetPhase);
        break;
    case 2: if (sbRollWeaponHit(result,targetPhase)!=0) sbRollWeaponCritical(result,targetPhase); break;
    case 3: default: result->hitStatus=1; break;
    }
}

void sbBuildEnemyPhaseCommand(Command *command,s32 phaseIndex)
{
    Action *action=sbSelectEnemyRuleAction(lbl_803472BC,phaseIndex); Group *group; s32 i,count;
    MAP_KIND(command->kind,action->kind);
    command->actionIndex=action->actionIndex; command->parameterId=action->parameterId;
    count=lbl_8034727C->phaseCount; command->endPhase=action->endPhaseOffset+phaseIndex; command->side=1;
    command->actorDefinitionIndex=lbl_8034727C->enemyStats->definitionIndex;
    command->mode=lbl_8034727C->enemyStats->weapons[command->actionIndex].mode;
    command->unk4=0; command->effectId=0;
    group=&lbl_8034727C->playerResults[phaseIndex];
    for (i=0;i<count;i++) { group->results[i]=group->results[i+count]; memZeroFill(&group->results[i+count],sizeof(Result)); }
    switch (command->kind) {
    case 0: case 3: break;
    case 4: command->attribute=lbl_8034727C->enemyStats->weapons[command->actionIndex].attribute; command->effectId=0x6B; break;
    case 5: command->attribute=lbl_802C4BF0[command->parameterId].attribute; command->effectId=lbl_802C4BF0[command->parameterId].effectId; break;
    default: command->attribute=6; break;
    }
}

/* NON_MATCHING: sbResolvePlayerPhaseCommand - Indexed, walked and staged entry probes retain bank/result GPRs and item-table load scheduling; resource costs, 30/80-entry consumption and all status/kind paths were reviewed. */
void sbResolvePlayerPhaseCommand(s32 phaseIndex)
{
    Command *command=&lbl_8034727C->phaseRows[phaseIndex].playerCommand; Inventory *inventory; Group *group; Result *result;
    s32 added=0,flags,selection,chance,i,j; sbCommandMagicDefinition *item; sbCommandAbilityDefinition *ability; Entry *entries;
    inventory=sbMenuGetSnapshot(); command->startingSpirit=inventory->currentSpirit; group=&lbl_8034727C->enemyResults[phaseIndex];
    switch (command->kind) {
    case 6:
        added=lbl_8030B4D4.characters[command->actorDefinitionIndex].focusSpirit*2;
        if (inventory->maxSpirit<inventory->currentSpirit+lbl_8034727C->playerResults[phaseIndex].spiritDelta+added) added=inventory->maxSpirit-inventory->currentSpirit-lbl_8034727C->playerResults[phaseIndex].spiritDelta;
        break;
    case 3: command->executionFlags|=2; break;
    case 4:
        switch (command->mode) {
        case 1: for (i=phaseIndex;i<=command->endPhase;i++) sbResolvePlayerWeaponTarget(command,i,phaseIndex); break;
        case 2: sbResolvePlayerWeaponTarget(command,command->endPhase,phaseIndex); break;
        case 0: case 3: sbResolvePlayerWeaponTarget(command,phaseIndex,phaseIndex); break;
        }
        break;
    case 0:
        sbRollEscapeCheck(&lbl_8034727C->playerResults[phaseIndex].results[phaseIndex],lbl_8034727C->playerStats,lbl_8034727C->enemyStats);
        if ((u8)lbl_8034727C->playerResults[phaseIndex].results[phaseIndex].hitStatus==1) { lbl_8034727C->outcome=2; lbl_80347278=2; }
        else { command->executionFlags|=2; for (i=phaseIndex;i<4;i++) lbl_8034727C->phaseRows[i].playerCommand.kind=3; }
        break;
    case 1: case 2: case 5: case 7:
        result=&group->results[phaseIndex]; result->hitStatus=1; COPY_COMMAND(result,command);
        if (lbl_8034727C->phaseRows[phaseIndex].firstSide==1) flags=(s32)lbl_803472A4->playerFirstFlags; else flags=(s32)lbl_803472A4->playerSecondFlags;
        switch (command->kind) {
        case 5:
            item=&lbl_802C4BF0[command->parameterId]; lbl_8034727C->playerResults[phaseIndex].spiritDelta-=item->spiritCost;
#ifdef PORT_GUEST
            if (!port_cheat(PORT_CHEAT_MAGIC))
#endif
            inventory->members[command->actorIndex].currentMp--;
            if ((flags&2)!=0 && (item->effectId==0x6A || item->effectId==0x6B || item->effectId==0x74)) { result->hitStatus=4; break; }
            if ((lbl_8034727C->turnFlags[1]&4)!=0) { if (lbl_802C4BF0[command->parameterId].unk24==0) result->hitStatus=0; }
            else if ((lbl_8034727C->playerStatusFlags&8)!=0) result->hitStatus=0;
            else if (lbl_8034727C->phaseRows[phaseIndex].playerHitChance==255) result->hitStatus=0;
            break;
        case 1:
            selection=result->parameterId-0x1E0; chance=rand()%100; ability=&lbl_802D8A2C[selection];
            if (ability->consumeChance>chance) {
                entries=inventory->specialItems;
                for (j=0;j<30;j++) if (entries[j].itemId==command->parameterId) { entries[j].quantity--; if (entries[j].quantity<=0) entries[j].itemId=-1; break; }
            }
            if ((flags&2)!=0 && ((u8)ability->itemEffectId==0x6A || (u8)ability->itemEffectId==0x6B || (u8)ability->itemEffectId==0x74)) result->hitStatus=4;
            break;
        case 2:
            selection=result->parameterId-0xF0; chance=rand()%100; ability=&lbl_802C7C34[selection];
            if (ability->consumeChance>chance) {
                entries=inventory->items;
                for (j=0;j<80;j++) if (entries[j].itemId==command->parameterId) { entries[j].quantity--; if (entries[j].quantity<=0) entries[j].itemId=-1; break; }
            }
            break;
        case 7:
            lbl_8034727C->playerResults[phaseIndex].spiritDelta-=lbl_802D8E64[command->parameterId].crewSpiritCost;
            lbl_8034727C->playerStats->usedCrewAbilities|=1<<command->parameterId;
            break;
        }
        break;
    }
    if ((lbl_8034727C->turnFlags[0]&0x20)!=0) lbl_8034727C->playerResults[phaseIndex].spiritDelta/=2;
    lbl_8034727C->playerResults[phaseIndex].spiritDelta+=added;
    lbl_8034727C->phaseRows[phaseIndex].playerCommand.remainingSpirit=lbl_8034727C->phaseRows[phaseIndex].playerCommand.startingSpirit;
    for (i=0;i<8;i++) { sbDispatchCommandEffect(&group->results[i],phaseIndex); group->damage+=group->results[i].damage; }
}

void sbResolvePlayerWeaponTarget(Command *command,s32 targetPhase,s32 sourcePhase)
{
    Result *result=&lbl_8034727C->enemyResults[targetPhase].results[sourcePhase]; s32 cost,flags;
    result->kind=command->kind; result->side=command->side; result->actorIndex=command->actorIndex; result->actorDefinitionIndex=command->actorDefinitionIndex;
    result->mode=command->mode; result->parameterId=command->parameterId; result->attribute=command->attribute; result->actionIndex=command->actionIndex; result->effectId=command->effectId;
    cost=-lbl_8034727C->playerStats->weapons[command->actionIndex].spiritCost;
    if (command->mode==2) lbl_8034727C->playerResults[sourcePhase].spiritDelta+=cost; else lbl_8034727C->playerResults[targetPhase].spiritDelta+=cost;
    if (lbl_8034727C->phaseRows[sourcePhase].firstSide==1) flags=(s32)lbl_803472A4->playerFirstFlags; else flags=(s32)lbl_803472A4->playerSecondFlags;
    switch (command->mode) {
    case 1:
        if ((flags&1)!=0) result->hitStatus=4; else if (sbRollWeaponHit(result,targetPhase)!=0) sbRollWeaponCritical(result,targetPhase); break;
    case 0:
        if ((flags&2)!=0) result->hitStatus=4; else if (sbRollWeaponHit(result,targetPhase)!=0) sbRollWeaponCritical(result,targetPhase); break;
    case 2: if (sbRollWeaponHit(result,targetPhase)!=0) sbRollWeaponCritical(result,targetPhase); break;
    case 3: result->hitStatus=1; break;
    }
}

/* NON_MATCHING: sbApplyPhaseStatChanges - Word/halfword conditions and descriptor pointers retain ship/configuration GPRs and reward-load scheduling; both directions, clamp order, escape exception and unchecked predicate lookups are preserved. */
s32 sbApplyPhaseStatChanges(s32 phaseIndex,s32 side)
{
    Stats *playerStats=lbl_8034727C->playerStats,*enemyStats=lbl_8034727C->enemyStats; Inventory *inventory; sbCommandEnemyDefinition *enemy; s32 i,condition;
    if (side==0) {
        playerStats->currentHp+=lbl_8034727C->playerResults[phaseIndex].hpRecovery; enemyStats->currentHp-=lbl_8034727C->enemyResults[phaseIndex].damage;
        inventory=sbMenuGetSnapshot(); inventory->currentSpirit+=lbl_8034727C->playerResults[phaseIndex].spiritDelta;
        if (inventory->currentSpirit>inventory->maxSpirit) inventory->currentSpirit=inventory->maxSpirit;
        if (inventory->currentSpirit<0) inventory->currentSpirit=0;
    } else { playerStats->currentHp-=lbl_8034727C->playerResults[phaseIndex].damage; enemyStats->currentHp+=lbl_8034727C->enemyResults[phaseIndex].hpRecovery; }
    if (playerStats->currentHp>playerStats->maxHp) playerStats->currentHp=playerStats->maxHp;
    if (playerStats->currentHp<=0) { playerStats->currentHp=0; lbl_8034727C->phaseRows[phaseIndex].outcome=2; lbl_80347278=3; lbl_8034727C->outcome=3; return 2; }
    if (enemyStats->currentHp>enemyStats->maxHp) enemyStats->currentHp=enemyStats->maxHp;
    if (lbl_8034727C->phaseRows[phaseIndex].playerCommand.kind!=0 && enemyStats->currentHp<=0) {
        enemy=&lbl_802D6934[lbl_8034727C->phaseRows[phaseIndex].enemyCommand.actorDefinitionIndex]; enemyStats->currentHp=0;
        lbl_8034727C->phaseRows[phaseIndex].outcome=1; lbl_8034727C->outcome=1; lbl_80347278=1;
        lbl_8034727C->rewardMoney=enemy->rewardMoney; lbl_8034727C->rewardExperience=enemy->rewardExperience;
#ifdef PORT_GUEST
        lbl_8034727C->rewardMoney*=port_cheat_rewards(); lbl_8034727C->rewardExperience*=port_cheat_rewards();
#endif
        for (i=0;i<3;i++) {
            condition=enemy->drops[i].unk0; lbl_8034727C->rewardItems[i].unk0=-1;
            if (condition!=-1 && condition<8 && sbDropConditionChecks[condition]()!=0) { lbl_8034727C->rewardItems[i].unk0=enemy->drops[i].unk2; lbl_8034727C->rewardItems[i].unk2=1; }
        }
        return 1;
    }
    return 0;
}

/* NON_MATCHING: sbBuildPlayerPhaseCommand - Indexed/walking shifts and const/nonconst selections retain selection/copy GPRs; inventory ID bases, signed versus unsigned effects and command defaults are preserved. */
void sbBuildPlayerPhaseCommand(Command *command,s32 phaseIndex)
{
    Inventory *inventory=sbMenuGetSnapshot(); s8 *selection=lbl_80308E90.commands[phaseIndex]; Group *group; s32 count,i; sbCommandAbilityDefinition *ability;
    command->kind=selection[0]; command->side=0; command->actorIndex=selection[1]; command->actorDefinitionIndex=gameState.party[command->actorIndex];
    command->actionIndex=selection[2]; command->parameterId=selection[3]; command->endPhase=selection[4];
    command->mode=lbl_8034727C->playerStats->weapons[command->actionIndex].mode; command->effectId=0;
    count=lbl_8034727C->phaseCount; group=&lbl_8034727C->playerResults[phaseIndex];
    for (i=0;i<count;i++) { group->results[i]=group->results[i+count]; memZeroFill(&group->results[i+count],sizeof(Result)); }
    group->hpRecovery=0; group->damage=0;
    switch (command->kind) {
    case 4: command->attribute=lbl_8034727C->playerStats->weapons[command->actionIndex].attribute; command->effectId=0x6B; break;
    case 5: command->attribute=lbl_802C4BF0[command->parameterId].attribute; command->effectId=lbl_802C4BF0[command->parameterId].effectId; break;
    case 1:
        command->parameterId=inventory->specialItems[command->actionIndex].itemId; ability=&lbl_802D8A2C[command->parameterId-0x1E0];
        command->attribute=ability->attribute; command->effectId=(u8)ability->itemEffectId; break;
    case 2:
        command->parameterId=inventory->items[command->actionIndex].itemId; ability=&lbl_802C7C34[command->parameterId-0xF0];
        command->attribute=ability->attribute; command->effectId=ability->itemEffectId; break;
    case 7: command->parameterId=command->actionIndex; command->attribute=lbl_802D8E64[command->parameterId].attribute; command->effectId=lbl_802D8E64[command->parameterId].crewEffectId; break;
    case 0: case 3: break;
    default: command->attribute=6; break;
    }
}

void (*sbCommandEffectHandlers[18])(Result *,s32)={sbEffectRepairHp,sbEffectRepairAllHp,sbEffectRestoreSpirit,sbEffectRestoreAllSpirit,sbEffectBoostSpeed,sbEffectBoostAttackDefense,sbEffectWeakenStats,sbEffectAccumulateDamage,sbEffectBoostStatsForTurn,sbEffectBlockWeaponDamage,sbEffectSetMagicFilter,sbEffectSetInitiativeFlag,fn_8014644C,sbEffectHalveSpiritDelta,sbEffectDoubleSpiritRecovery,fn_80147CC4,sbEffectBlockMagic,sbEffectRestoreMemberMp};

/* NON_MATCHING: sbAdvanceCommandResultBanks - Direct, pointer-local and staged aggregate copies retain count/index GPRs and zero-bank store scheduling; both complete group copies, source clears and ordered command rebuilds are preserved. */
void sbAdvanceCommandResultBanks(void)
{
    s32 count=lbl_8034727C->phaseCount,i; lbl_80346F78[0]=0;
    for (i=0;i<count;i++) {
        lbl_8034727C->playerResults[i]=lbl_8034727C->playerResults[i+count]; memZeroFill(&lbl_8034727C->playerResults[i+count],sizeof(Group));
        sbBuildPlayerPhaseCommand(&lbl_8034727C->phaseRows[i].playerCommand,i);
        lbl_8034727C->enemyResults[i]=lbl_8034727C->enemyResults[i+count]; memZeroFill(&lbl_8034727C->enemyResults[i+count],sizeof(Group));
        sbBuildEnemyPhaseCommand(&lbl_8034727C->phaseRows[i].enemyCommand,i);
    }
}

#define REDUCE_STATS(stats) do { \
    Stats *value=(stats); s32 i; \
    value->physicalDefense/=1.5; value->magicDefense/=1.5; value->evasion/=1.5; \
    for (i=0;i<5;i++) { value->weapons[i].power/=1.5; if (value->weapons[i].accuracy!=-1) value->weapons[i].accuracy/=1.5; } \
} while (0)
void sbAdvanceTurnStatus(void)
{
    Inventory *inventory=sbMenuGetSnapshot(); Stats *other=sbMenuGetEnemyShipStats(); u8 flags=lbl_8034727C->turnFlags[0];
    inventory->currentSpirit+=inventory->spiritRecovery;
    if ((flags&0x40)!=0) inventory->currentSpirit+=inventory->spiritRecovery;
#ifdef PORT_GUEST
    if (port_cheat(PORT_CHEAT_SPIRIT)) inventory->currentSpirit=inventory->maxSpirit;
#endif
    if (inventory->currentSpirit>inventory->maxSpirit) inventory->currentSpirit=inventory->maxSpirit;
    if ((lbl_8034727C->turnFlags[0]&1)!=0) REDUCE_STATS(lbl_8034727C->playerStats);
    if ((lbl_8034727C->turnFlags[1]&1)!=0) REDUCE_STATS(lbl_8034727C->enemyStats);
    sbTickShipStatusDurations(&inventory->shipStats,0); sbTickShipStatusDurations(other,1);
    lbl_8034727C->turnFlags[0]=0; lbl_8034727C->turnFlags[1]=0;
}

#define REMOVE_BONUS(value,bonus) do { (value)-=(bonus); (bonus)=0; } while (0)
#define REMOVE_SKILL_A(stats,index) REMOVE_BONUS((stats)->weapons[index].power,(stats)->weapons[index].powerDelta)
#define REMOVE_SKILL_B(stats,index) REMOVE_BONUS((stats)->weapons[index].accuracy,(stats)->weapons[index].accuracyDelta)
#define REMOVE_ALL_A(stats) do { REMOVE_SKILL_A(stats,0); REMOVE_SKILL_A(stats,1); REMOVE_SKILL_A(stats,2); REMOVE_SKILL_A(stats,3); REMOVE_SKILL_A(stats,4); } while (0)
#define REMOVE_ALL_AB(stats) do { \
    REMOVE_SKILL_A(stats,0); REMOVE_SKILL_B(stats,0); REMOVE_SKILL_A(stats,1); REMOVE_SKILL_B(stats,1); \
    REMOVE_SKILL_A(stats,2); REMOVE_SKILL_B(stats,2); REMOVE_SKILL_A(stats,3); REMOVE_SKILL_B(stats,3); REMOVE_SKILL_A(stats,4); REMOVE_SKILL_B(stats,4); \
} while (0)
void sbTickShipStatusDurations(Stats *stats,s32 side)
{
    s16 *flags=side==0 ? &lbl_8034727C->playerStatusFlags : &lbl_8034727C->enemyStatusFlags;
    if (stats->attackDefenseBoostTurns>0) {
        stats->attackDefenseBoostTurns--; if (stats->attackDefenseBoostTurns==0) { *flags&=~1; REMOVE_BONUS(stats->physicalDefense,stats->physicalDefenseDelta); REMOVE_ALL_A(stats); }
    }
    if (stats->speedBoostTurns>0) {
        stats->speedBoostTurns--; if (stats->speedBoostTurns==0) { *flags&=~2; REMOVE_BONUS(stats->speed,stats->speedDelta); }
    }
    if (stats->weakenTurns>0) {
        stats->weakenTurns--; if (stats->weakenTurns==0) {
            *flags&=~4; REMOVE_BONUS(stats->physicalDefense,stats->physicalDefenseDelta); REMOVE_BONUS(stats->magicDefense,stats->magicDefenseDelta); REMOVE_BONUS(stats->evasion,stats->evasionDelta);
            REMOVE_ALL_AB(stats);
        }
    }
    if (stats->magicBlockTurns>0) { stats->magicBlockTurns--; if (stats->magicBlockTurns==0) *flags&=~8; }
}

/* NON_MATCHING: sbResolveExchangeAction - Explicit outcomes, refreshed/cached rows and signed-kind probes retain row/index GPRs; old-row guard writes and fresh-root first-phase snapshots follow the post-callback reference accesses. */
void sbResolveExchangeAction(s32 phaseIndex,s32 secondAction)
{
    Row *row; s32 side,outcome;
    if (lbl_8034727C->outcome!=0) return;
    if (secondAction==0) {
        row=&lbl_8034727C->phaseRows[phaseIndex]; outcome=sbChooseInitiative(row); lbl_8034727C->phaseRows[phaseIndex].firstSide=outcome;
        if (row->enemyCommand.kind==3) row->enemyCommand.executionFlags|=2;
        if (row->playerCommand.kind==3) row->playerCommand.executionFlags|=2;
        row=&lbl_8034727C->phaseRows[phaseIndex];
        if (lbl_8034727C->phaseRows[phaseIndex].firstSide==1) {
            row->playerCommand.statusBefore=lbl_8034727C->playerStatusFlags; row->enemyCommand.statusBefore=lbl_8034727C->enemyStatusFlags; sbResolvePlayerPhaseCommand(phaseIndex); side=0;
        } else { row->enemyCommand.statusBefore=lbl_8034727C->enemyStatusFlags; row->playerCommand.statusBefore=lbl_8034727C->playerStatusFlags; sbResolveEnemyPhaseCommand(phaseIndex); side=1; }
        sbBuildOrderedExchangeResults(phaseIndex,0);
    } else {
        row=&lbl_8034727C->phaseRows[phaseIndex];
        if (row->firstSide==1) {
            sbResolveEnemyPhaseCommand(phaseIndex); side=1; row->enemyCommand.statusAfter=lbl_8034727C->enemyStatusFlags; row->playerCommand.statusAfter=lbl_8034727C->playerStatusFlags;
        } else { sbResolvePlayerPhaseCommand(phaseIndex); side=0; row->playerCommand.statusAfter=lbl_8034727C->playerStatusFlags; row->enemyCommand.statusAfter=lbl_8034727C->enemyStatusFlags; }
        sbBuildOrderedExchangeResults(phaseIndex,1);
    }
    sbApplyPhaseStatChanges(phaseIndex,side);
}

/* [V] The complete reference body is a single return instruction. */
void fn_80144E5C(void) {}

#define INIT_INFO(inventory) do { \
    s32 i; for (i=0;i<4;i++) { lbl_803082F8.characters[i].characterId=-1; if ((inventory)->party[i]!=-1) count++; } \
} while (0)
#define INIT_REWARD_HEAD(exp,money) do { \
    lbl_803082F8.experiencePerMember=(exp); lbl_803082F8.unk4=0; lbl_803082F8.moneyAward=(money); \
    lbl_803082F8.items[0].itemId=-1; lbl_803082F8.items[0].quantity=0; \
    lbl_803082F8.items[1].itemId=-1; lbl_803082F8.items[1].quantity=0; \
    lbl_803082F8.items[2].itemId=-1; lbl_803082F8.items[2].quantity=0; \
    lbl_803082F8.unk18=2; lbl_803082F8.context=lbl_803474D8; \
} while (0)
#define COPY_PLAYER_STATS(out,player) do { \
    (out)->unk2C=(player)->unk3A; (out)->unk2E=(player)->unk3C; (out)->unk30=(player)->unk3E; \
    (out)->unk32=(player)->criticalChance; (out)->unk34=(player)->unk42; (out)->unk36=(player)->unk1A; \
    (out)->unk3C=(player)->unkE; (out)->unk3A=(player)->unk1E; (out)->unk38=(player)->unk1C; \
} while (0)
#define PLAYER_DELTAS(out,player,old) do { \
    (out)->unk2C=(player)->unk3A-(old)->unk2C; (out)->unk2E=(player)->unk3C-(old)->unk2E; (out)->unk30=(player)->unk3E-(old)->unk30; \
    (out)->unk32=(player)->criticalChance-(old)->unk32; (out)->unk34=(player)->unk42-(old)->unk34; (out)->unk36=(player)->unk1A-(old)->unk36; \
    (out)->unk3C=(player)->unkE-(old)->unk3C; (out)->unk3A=(player)->unk1E-(old)->unk3A; (out)->unk38=(player)->unk1C-(old)->unk38; \
} while (0)
/* NON_MATCHING: sbCommitSimulationResults - Boolean/ten-sentinel duplicate searches and static-object pointer probes retain reward/player GPRs and remove unused default-branch inventory tests; callbacks, nine-field backups/deltas, quantities and cleanup are preserved. */
void sbCommitSimulationResults(void)
{
    Inventory *inventory=sbMenuGetSnapshot(); sbCommandRewardCharacter *temporary,*out,*old; sbCommandSaveCharacterView *player;
    s32 count=0,increment,i,j,id,found;
    switch (lbl_8034727C->outcome) {
    case 1:
        INIT_INFO(inventory);
        increment=lbl_8034727C->rewardExperience/count+1;
        INIT_REWARD_HEAD(increment,lbl_8034727C->rewardMoney); gameState.money+=lbl_8034727C->rewardMoney;
#ifdef PORT_GUEST
        if (gameState.money>99999999) gameState.money=99999999; /* as the other battles do: eight figures are shown */
#endif
        for (i=0;i<4;i++) {
            id=lbl_8034727C->rewardItems[i].unk0;
            if (id!=-1) {
                found=0;
                for (j=0;j<3;j++) if (lbl_803082F8.items[j].itemId==id) { lbl_803082F8.items[j].quantity+=lbl_8034727C->rewardItems[i].unk2; found=10; break; }
                if (found!=10) for (j=0;j<3;j++) if (lbl_803082F8.items[j].itemId==-1) { lbl_803082F8.items[j].itemId=id; lbl_803082F8.items[j].quantity=lbl_8034727C->rewardItems[i].unk2; break; }
            }
        }
        temporary=fn_801E1C7C(4*sizeof(sbCommandRewardCharacter)); menuCommitSnapshotToSave();
        for (i=0;i<4;i++) {
            id=gameState.party[i]; if (id==-1) break;
            out=&lbl_803082F8.characters[i]; old=&temporary[i]; player=(sbCommandSaveCharacterView *)(&gameState.characters[id]);
            out->characterId=id; out->active=1; out->level=player->level; out->experience=player->experience; out->battleExperience=lbl_8030B4D4.characters[id].experience;
            COPY_PLAYER_STATS(old,player); characterSetExperienceAndLevelUp(id,player->experience+increment); PLAYER_DELTAS(out,player,old);
        }
        memFree(temporary); partyRecalcDerivedStats();
        memCopy(gameState.inventory.groups.items,inventory->items,sizeof(inventory->items));
        memCopy(gameState.inventory.groups.shipItems,inventory->specialItems,sizeof(inventory->specialItems));
        for (i=0;i<3;i++) { id=lbl_803082F8.items[i].itemId; if (id!=-1) for (j=0;j<lbl_803082F8.items[i].quantity;j++) inventoryAddItem(id); }
        break;
    case 3: case 4: break;
    default:
        INIT_INFO(inventory); INIT_REWARD_HEAD(0,0); menuCommitSnapshotToSave();
        for (i=0;i<4;i++) {
            id=gameState.party[i]; if (id==-1) break;
            out=&lbl_803082F8.characters[i]; player=(sbCommandSaveCharacterView *)(&gameState.characters[id]);
            out->characterId=id; out->active=1; out->level=player->level; out->experience=player->experience; out->battleExperience=lbl_8030B4D4.characters[id].experience; out->level=player->level;
            out->unk2C=0; out->unk2E=0; out->unk30=0; out->unk32=0; out->unk34=0; out->unk36=0; out->unk3C=0; out->unk3A=0; out->unk38=0;
        }
        memCopy(gameState.inventory.groups.items,inventory->items,sizeof(inventory->items));
        memCopy(gameState.inventory.groups.shipItems,inventory->specialItems,sizeof(inventory->specialItems));
        break;
    }
    memFree(lbl_8034727C);
}

void sbAllocateCommandSimulation(void)
{
    Inventory *inventory; Stats *other; s32 i;
    lbl_8034727C=fn_801E1A74(1,sizeof(Root)); lbl_8034727C->phaseCount=lbl_8030B4D4.phaseCount; lbl_8034727C->outcome=0;
    lbl_8034727C->rewardExperience=0; lbl_8034727C->rewardMoney=0;
    for (i=0;i<4;i++) { lbl_8034727C->rewardItems[i].unk0=-1; lbl_8034727C->rewardItems[i].unk2=0; }
    inventory=sbMenuGetSnapshot(); other=sbMenuGetEnemyShipStats(); lbl_8034727C->playerStats=&inventory->shipStats; lbl_8034727C->enemyStats=other; lbl_80347278=0;
}

#define COPY_RESULT(out,in) do { \
    (out)->kind=(in)->kind; (out)->side=(in)->side; (out)->actorIndex=(in)->actorIndex; (out)->actorDefinitionIndex=(in)->actorDefinitionIndex; \
    (out)->mode=(in)->mode; (out)->actionIndex=(in)->actionIndex; (out)->attribute=(in)->attribute; \
    (out)->parameterId=(in)->parameterId; (out)->hitStatus=(in)->hitStatus; (out)->effectId=(in)->effectId; (out)->damage=(in)->damage; \
} while (0)
void sbBuildExchangeResultGroup(s32 phaseIndex,s32 side)
{
    Group *scratch=&lbl_8034727C->exchangeResults,*selected,*other; Command *command; Inventory *inventory; s32 count=0,i;
    if (side==0) { command=&lbl_8034727C->phaseRows[phaseIndex].playerCommand; selected=&lbl_8034727C->playerResults[phaseIndex]; other=&lbl_8034727C->enemyResults[phaseIndex]; }
    else { command=&lbl_8034727C->phaseRows[phaseIndex].enemyCommand; selected=&lbl_8034727C->enemyResults[phaseIndex]; other=&lbl_8034727C->playerResults[phaseIndex]; }
    switch (command->kind) {
    case 0: COPY_COMMAND(&scratch->results[0],command); scratch->results[0].damage=0; scratch->results[0].hitStatus=selected->results[0].hitStatus; count=1; break;
    case -1: case 3: case 6: COPY_COMMAND(&scratch->results[0],command); scratch->results[0].damage=0; count=1; break;
    case 4:
        if (command->mode==2) { COPY_COMMAND(&scratch->results[0],command); scratch->results[0].damage=0; scratch->results[0].hitStatus=3; count=1; }
        break;
    }
    for (i=0;i<8;i++) {
        if (other->results[i].kind!=0) {
            if (i==phaseIndex) {
                switch (command->kind) {
                case 3: case -1: case 6: break;
                default: COPY_RESULT(&scratch->results[count],&other->results[i]); count++; break;
                }
            } else { COPY_RESULT(&scratch->results[count],&other->results[i]); count++; }
        }
    }
    inventory=sbMenuGetSnapshot(); scratch->resultCount=count; scratch->spiritDelta=selected->spiritDelta;
    if (scratch->spiritDelta>inventory->maxSpirit-inventory->currentSpirit) scratch->spiritDelta=inventory->maxSpirit-inventory->currentSpirit;
    scratch->hpRecovery=selected->hpRecovery; scratch->damage=other->damage;
}

void sbBuildOrderedExchangeResults(s32 phaseIndex,s32 secondAction)
{
    if (secondAction==0) { if (lbl_8034727C->phaseRows[phaseIndex].firstSide==1) sbBuildExchangeResultGroup(phaseIndex,0); else sbBuildExchangeResultGroup(phaseIndex,1); }
    else { if (lbl_8034727C->phaseRows[phaseIndex].firstSide==1) sbBuildExchangeResultGroup(phaseIndex,1); else sbBuildExchangeResultGroup(phaseIndex,0); }
}

#define COUNT_ACTIONS(count,limit) do { \
    s32 i; Command *command; (count)=0; \
    for (i=0;i<=(limit);i++) { \
        command=&lbl_8034727C->phaseRows[i].playerCommand; \
        if (command->effectId==0x6B) { \
            if ((u8)command->kind==4) { \
                switch (command->mode) { \
                case 0: case 3: if (i==(limit)) (count)++; break; \
                case 1: if (command->endPhase>=(limit)) (count)++; break; \
                case 2: if (command->endPhase==(limit)) (count)++; break; \
                } \
            } else if (i==(limit)) (count)++; \
        } \
    } \
} while (0)
/* NON_MATCHING: sbSelectEnemyRuleAction - Switch/formula kind mapping and indexed/typed-row count loops retain condition/count GPRs and relative addressing; the nonadvancing sentinel scan and inclusive command predicates are preserved. */
Action *sbSelectEnemyRuleAction(s32 ruleRowIndex,s32 phaseIndex)
{
    Rule *rule=&sbEnemyCommandRuleTable[ruleRowIndex].phases[phaseIndex]; s32 pass=0,value,i,kind,count;
    /* [V] The sentinel scan repeatedly examines the first rule, without
     * advancing its pointer; a sentinel selects row zero at this phaseIndex. */
    for (i=0;i<=ruleRowIndex;i++) if (sbEnemyCommandRuleTable[0].phases[0].conditionKind==-2) { rule=&sbEnemyCommandRuleTable[0].phases[phaseIndex]; break; }
    value=rule->conditionValue;
    switch (rule->conditionKind) {
    case -1: pass=1; break;
    case 0: if ((lbl_8034727C->playerStats->currentHp*100)/lbl_8034727C->playerStats->maxHp<=value) pass=1; break;
    case 1: if ((lbl_8034727C->enemyStats->currentHp*100)/lbl_8034727C->enemyStats->maxHp<=value) pass=1; break;
    case 2: if (sbMenuGetSnapshot()->currentSpirit<=value) pass=1; break;
    case 3: if (rand()%100<=value) pass=1; break;
    case 4: MAP_KIND(kind,value); if (phaseIndex!=0 && lbl_8034727C->phaseRows[phaseIndex-1].enemyCommand.kind==kind) pass=1; break;
    case 5: MAP_KIND(kind,value); if (lbl_8034727C->phaseRows[phaseIndex].playerCommand.kind==kind) pass=1; break;
    case 6: for (i=0;i<lbl_8034727C->phaseCount;i++) if (lbl_8034727C->phaseRows[i].playerCommand.effectId==0x68) { pass=1; break; } break;
    case 7: for (i=0;i<lbl_8034727C->phaseCount;i++) if ((u8)lbl_8034727C->phaseRows[i].playerCommand.mode==3) { pass=1; break; } break;
    case 8: COUNT_ACTIONS(count,phaseIndex); if (count>=3) pass=1; break;
    case 9:
        if ((u8)lbl_8034727C->phaseRows[phaseIndex].playerCommand.mode==3) pass=1;
        else { COUNT_ACTIONS(count,phaseIndex); if (count>=2) pass=1; }
        break;
    }
    if (pass==1) return &rule->passAction;
    return &rule->failAction;
}

s32 sbIsShipStatusActive(s32 side,s32 enemyIndex,s32 kind)
{
    Stats *stats; s32 result=0;
    if (side==0) stats=&sbMenuGetSnapshot()->shipStats; else stats=&sbMenuGetEnemyShipStats()[enemyIndex];
    switch (kind) {
    case 2: if (stats->speedBoostTurns>0) result=1; break;
    case 3: if (stats->attackDefenseBoostTurns>0) result=1; break;
    case 8: if (stats->weakenTurns>0) result=1; break;
    case 12: if (stats->magicBlockTurns>0) result=1; break;
    }
    return result;
}
s32 sbRollEscapeCheck(Result *result,Stats *escapingShip,Stats *pursuingShip)
{
    s32 threshold=80-pursuingShip->speed+escapingShip->speed;
    if (threshold>=rand()%100) { result->hitStatus=1; return 1; }
    result->hitStatus=0; return 0;
}
/* NON_MATCHING: sbRollWeaponHit - Compound/staged arithmetic and inverted predicates retain stat/skill lookup GPRs and load order; the -1 bypass, signed half/divide-by-ten and strict random comparison are preserved. */
s32 sbRollWeaponHit(Result *result,s32 phaseIndex)
{
    s32 accuracy,defense,chance,threshold;
    if (result->side==0) {
        defense=lbl_8034727C->enemyStats->evasion; accuracy=lbl_8034727C->playerStats->weapons[result->actionIndex].accuracy; threshold=lbl_8034727C->phaseRows[phaseIndex].playerHitChance;
    } else {
        defense=lbl_8034727C->playerStats->evasion; accuracy=lbl_802D6934[result->actorDefinitionIndex].weapons[result->actionIndex].accuracy; threshold=lbl_8034727C->phaseRows[phaseIndex].enemyHitChance;
    }
    if (accuracy==-1) { result->hitStatus=1; return 1; }
    threshold*=((100-accuracy+defense)/2); chance=rand()%100;
    if (chance>threshold/10) { result->hitStatus=1; return 1; }
    result->hitStatus=0; return 0;
}
#define CRITICAL(result,chance,threshold) do { \
    (chance)=rand()%100; \
    if ((result)->side==0) (threshold)=gameState.characters[(result)->actorDefinitionIndex].stats[3]; \
    else (threshold)=lbl_802D6934[(result)->actorDefinitionIndex].criticalChance; \
} while (0)
s32 sbRollWeaponCritical(Result *result,s32 unused)
{
    s32 chance,threshold; CRITICAL(result,chance,threshold);
    if (chance<=threshold) { result->hitStatus=2; return 1; }
    return 0;
}

/* NON_MATCHING: sbDispatchCommandEffect - Combined/early range guards and normalizer branches retain flag/dispatch GPRs; remaps, distinct hit/critical paths, no-dispatch exits and all eighteen callback slots are preserved. */
void sbDispatchCommandEffect(Result *result,s32 phaseIndex)
{
    s32 effect=result->effectId,flags,chance,threshold; s16 *conditions;
    if (effect==0x23) effect=0x67;
    if (effect==0x30) effect=0x75;
    if (effect>=100 && effect<118) {
        switch (result->kind) {
        case 5:
            conditions=result->side==0 ? &lbl_8034727C->playerStatusFlags : &lbl_8034727C->enemyStatusFlags;
            if ((*conditions&8)!=0) { result->hitStatus=0; return; }
            break;
        case 4:
            if (result->mode==1 || result->mode==2) {
                if (result->side==0) {
                    if (lbl_8034727C->phaseRows[phaseIndex].firstSide==1) flags=(s32)lbl_803472A4->playerFirstFlags; else flags=(s32)lbl_803472A4->playerSecondFlags;
                } else {
                    if (lbl_8034727C->phaseRows[phaseIndex].firstSide==2) flags=(s32)lbl_803472A4->enemyFirstFlags; else flags=(s32)lbl_803472A4->enemySecondFlags;
                }
                if (result->mode==2) {
                    if (sbRollWeaponHit(result,phaseIndex)!=0) { CRITICAL(result,chance,threshold); if (chance<=threshold) result->hitStatus=2; }
                } else {
                    if ((flags&1)!=0) { result->hitStatus=4; return; }
                    if (sbRollWeaponHit(result,phaseIndex)!=0) { CRITICAL(result,chance,threshold); if (chance<=threshold) result->hitStatus=2; }
                }
            }
            break;
        }
        sbCommandEffectHandlers[effect-100](result,phaseIndex);
    }
}

void sbEffectRestoreMemberMp(Result *result,s32 unused)
{
    Inventory *inventory=sbMenuGetSnapshot(); sbCommandPartyMember *slot=&inventory->members[result->actorIndex]; s32 increment;
    /* [V] Other kinds leave the increment uninitialized in the reference. */
    switch (result->kind) {
    case 5: increment=lbl_802C4BF0[result->parameterId].effectAmount; break;
    case 1: increment=lbl_802D8A2C[result->parameterId-0x1E0].effectAmount; break;
    case 2: increment=lbl_802C7C34[result->parameterId-0xF0].effectAmount; break;
    case 7: increment=lbl_802D8E64[result->parameterId].effectAmount; break;
    }
    slot->currentMp+=increment; if (slot->currentMp>slot->maxMp) slot->currentMp=slot->maxMp;
}

#define SET_SIDE_FLAG(result,flag) do { \
    if ((result)->side==0) lbl_8034727C->turnFlags[0]|=(flag); else lbl_8034727C->turnFlags[1]|=(flag); \
} while (0)
void sbEffectDoubleSpiritRecovery(Result *result,s32 unused) { SET_SIDE_FLAG(result,0x40); }
void sbEffectHalveSpiritDelta(Result *result,s32 unused) { SET_SIDE_FLAG(result,0x20); }
void fn_8014644C(Result *result,s32 unused) { SET_SIDE_FLAG(result,0x10); }
void sbEffectSetInitiativeFlag(Result *result,s32 unused) { SET_SIDE_FLAG(result,8); }
void sbEffectSetMagicFilter(Result *result,s32 unused)
{
    if (result->hitStatus==0) return;
    if (result->hitStatus==4) return; SET_SIDE_FLAG(result,4);
}
void sbEffectBlockWeaponDamage(Result *result,s32 unused)
{
    if (result->hitStatus==0) return;
    if (result->hitStatus==4) return; SET_SIDE_FLAG(result,2);
}

#define ADD_HALF(value) ((value)+=(value)/2)
#define ADD_SKILL_HALF(stats,index) do { ADD_HALF((stats)->weapons[index].power); ADD_HALF((stats)->weapons[index].accuracy); } while (0)
#define APPLY_HALF(stats) do { \
    ADD_HALF((stats)->physicalDefense); ADD_HALF((stats)->magicDefense); ADD_HALF((stats)->evasion); \
    ADD_SKILL_HALF(stats,0); ADD_SKILL_HALF(stats,1); ADD_SKILL_HALF(stats,2); ADD_SKILL_HALF(stats,3); ADD_SKILL_HALF(stats,4); \
} while (0)
void sbEffectBoostStatsForTurn(Result *result,s32 unused)
{
    Stats *stats; result->hitStatus=0;
    if (result->side==0) {
        if ((lbl_8034727C->turnFlags[0]&1)!=0) return;
        lbl_8034727C->turnFlags[0]|=1; stats=lbl_8034727C->playerStats; result->hitStatus=1; APPLY_HALF(stats);
    } else {
        if ((lbl_8034727C->turnFlags[1]&1)!=0) return;
        lbl_8034727C->turnFlags[1]|=1; stats=lbl_8034727C->enemyStats; result->hitStatus=1; APPLY_HALF(stats);
    }
}

/* NON_MATCHING: sbEffectAccumulateDamage - Declaration order, const stat views and conditional defenses retain power/defense GPRs and table scheduling; guards, budget writes, bonuses, critical override and indeterminate unhandled-kind arguments follow the full reference. */
void sbEffectAccumulateDamage(Result *result,s32 phaseIndex)
{
    Stats *attacker,*defender; s32 opponent,power,defense,attribute; sbCommandAbilityDefinition *ability; sbCommandMagicDefinition *item;
    sbMenuGetSnapshot();
    if (result->side==0) { attacker=lbl_8034727C->playerStats; defender=lbl_8034727C->enemyStats; opponent=lbl_8034727C->phaseRows[phaseIndex].enemyCommand.actorDefinitionIndex; }
    else { attacker=lbl_8034727C->enemyStats; defender=lbl_8034727C->playerStats; opponent=lbl_8034727C->phaseRows[phaseIndex].playerCommand.actorDefinitionIndex; }
    /* [V] Kinds outside the listed cases still call the calculator with
     * indeterminate power/defense/attribute values in the reference. */
    switch (result->kind) {
    case 4:
        if (result->hitStatus==0 || result->hitStatus==4) return;
        if (result->side==0) {
            if ((u8)result->mode==1 && lbl_8034727C->phaseRows[phaseIndex].playerCommand.remainingSpirit<attacker->weapons[result->actionIndex].spiritCost) { result->hitStatus=4; return; }
            if (result->mode!=2) lbl_8034727C->phaseRows[phaseIndex].playerCommand.remainingSpirit-=attacker->weapons[result->actionIndex].spiritCost;
            if ((lbl_8034727C->turnFlags[1]&2)!=0) return;
            power=attacker->weapons[result->actionIndex].power;
            if (result->mode!=1 && result->mode!=2) power+=lbl_8030B4D4.characters[result->actorDefinitionIndex].weaponPowerBonus;
            attribute=result->attribute; defense=defender->physicalDefense;
        } else {
            if ((lbl_8034727C->turnFlags[0]&2)!=0) return;
            defense=defender->physicalDefense; attribute=result->attribute;
            power=lbl_802D6934[result->actorDefinitionIndex].weapons[result->actionIndex].power; defense+=lbl_8030B4D4.characters[opponent].defenseBonus;
        }
        if ((u8)result->hitStatus==2) defense=0;
        break;
    case 5:
        if (result->hitStatus==0 || result->hitStatus==4) return;
        item=&lbl_802C4BF0[result->parameterId]; attribute=item->attribute; power=item->effectAmount; defense=defender->magicDefense;
        if (result->side==0) power+=lbl_8030B4D4.characters[result->actorDefinitionIndex].magicPowerBonus;
        else { power+=attacker->magicPowerBonus; defense+=lbl_8030B4D4.characters[opponent].defenseBonus; }
        break;
    case 1:
        if ((u8)result->hitStatus==4) return;
        ability=&lbl_802D8A2C[result->parameterId-0x1E0]; attribute=ability->attribute; power=ability->effectAmount;
        if (ability->usesMagicDefense!=0) defense=defender->magicDefense; else defense=defender->physicalDefense;
        break;
    case 7:
        ability=&lbl_802D8E64[result->parameterId]; attribute=ability->attribute; power=ability->effectAmount;
        if (ability->usesMagicDefense!=0) defense=defender->magicDefense; else defense=defender->physicalDefense;
        break;
    case 2:
        if ((u8)result->hitStatus==4) return;
        ability=&lbl_802C7C34[result->parameterId-0xF0]; attribute=ability->attribute; power=ability->effectAmount;
        if (ability->usesMagicDefense!=0) defense=defender->magicDefense; else defense=defender->physicalDefense;
        break;
    }
    result->damage+=10*sbCalcDamage(power,defense,attribute,phaseIndex,result);
}
