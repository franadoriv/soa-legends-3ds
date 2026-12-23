#include "game/ship_battle/sb_exchange_presentation.h"
#include "game/ship_battle/sb_status_panel_and_impact.h"
#ifdef PORT_GUEST
#include "port_naval.h"
extern const char *itemGetName(s16);
#endif

typedef sbCommandResultGroup Group;
typedef sbCommandResult Result;
typedef sbCommandSimulation Root;
typedef sbCommandShipStats Stats;
typedef sbCommandInventory Inventory;
typedef sbPhaseCommand Command;
typedef sbShipActorControl Control;
typedef sbActorWeaponCommand Entry;
typedef sbShipEntry Ship;
typedef sbExchangePhaseView Phase;
typedef mldLinkedDrawWorkView Work;
typedef sbShipWeaponNamesView NameStats;

extern Root *lbl_8034727C;
extern Phase *lbl_803472A4;
extern void *lbl_803472A8;
extern s32 lbl_803472AC,lbl_803472B0,lbl_803472B4,lbl_803472B8,lbl_80347288,lbl_8034729C,lbl_803472D0;
extern f32 lbl_803472DC,lbl_803472E0;
typedef struct sbStatusPanelShipRecordView { UnkTask *shipTask; u32 unk4,unk8,unkC; s32 enemyStatsIndex; } Record;
extern Record lbl_80308EF8[];
extern sbExchangeScriptStatusView lbl_80310A1C;
extern sbExchangeDisplayFlagsView lbl_80310B3C;
extern sbRuleFileSceneKeyView lbl_80311AC0;
extern const char *lbl_8034746C;
extern sbSpellNameView lbl_802C4BF0[];
extern sbActionNameView lbl_802D8E64[],lbl_802D8A2C[],lbl_802C7C34[];
extern Stats *sbMenuGetEnemyShipStats(void);
extern Inventory *sbMenuGetSnapshot(void);
extern void sbHudResultsSetHidden(s32),sbHudResultsSetRowHidden(s8,s32),sbHudResultsSetRowText(s8,char *),sbHudResultsSetRowIndicatorMode(s8,s32),sbHudResultsSetRowValue(s32,s32);
extern void debugPrintf(const char *,...);
extern UnkTask *mldFindTaskById(s32);
extern s32 msgWindowIsActive(void),sbSpiritGaugeIsAnimating(void);
extern void sbSpiritGaugeSetMaximum(s32),sbSpiritGaugeSetCurrent(s32),sbSpiritGaugeSetTarget(s32),sbSpiritGaugeStartValueAnimation(void),sbSpiritGaugeSetHidden(s32),fn_80156584(void);
extern void memCopy(void *,const void *,u32),memFree(void *);
extern s32 strcmp(const char *,const char *),sprintf(char *,const char *,...);
extern s32 dvdFileExists(const char *);
extern void *akFioLoadFile(const char *);
extern void actorRecordModelWithMotionOffset(Work *),actorDrawAndStepSequenceMotion(Work *),actorDrawAndStepMotion(Work *),actorDrawMotion(Work *),actorDrawAndStepSequence(Work *),actorDrawStaticModel(Work *);

/* [V] These bounded short literals are used by name comparisons and command labels. */
const char sbMagicLabelCrystali[9]="Crystali";
const char sbMagicLabelCrystales[10]="Crystales";
const char sbMagicLabelCrystalum[10]="Crystalum";
const char sbMagicLabelCrystalen[10]="Crystalen";
const char sbMagicLabelElectres[9]="Electres";
const char sbMagicLabelElectrum[9]="Electrum";
const char sbMagicLabelElectrulen[11]="Electrulen";
const char sbMagicItemLabelPyroBomb[10]="Pyro Bomb";
const char sbMagicItemLabelFrostBomb[11]="Frost Bomb";
const char sbMagicItemLabelSilencerBomb[14]="Silencer Bomb";
const char sbMagicItemLabelThunderBomb[13]="Thunder Bomb";
const char sbMagicItemLabelElectroBomb[13]="Electro Bomb";
const char sbMagicItemLabelWaveBomb[10]="Wave Bomb";
const char sbAwaitingOrdersLabel[16]="Awaiting Orders";
const char sbTargetLostLabel[12]="Target Lost";
const char sbAssessingDamageLabel[17]="Assessing Damage";
const char sbHullRamLabel[9]="Hull Ram";
const char sbFistOfGrendelLabel[16]="Fist of Grendel";
const char sbBoulderThrowLabel[14]="Boulder Throw";
const char sbTakingAimLabel[11]="Taking Aim";
const char sbPreparingAttackLabel[17]="Preparing Attack";
const char sbEvasiveActionLabel[15]="Evasive Action";
const char sbResultHitModeErrorFormat[18]="hit_flag Error %d";
const char sbExchangeShipTaskErrorFormat[28]="Search Ship's Task Error %d";
const char sbEnemyCommandRulePathFormat[14]="%sr%03d%c.tec";

__declspec(section ".sdata2") const char sbMagicLabelPyri[8]="Pyri";
__declspec(section ".sdata2") const char sbMagicLabelPyres[8]="Pyres";
__declspec(section ".sdata2") const char sbMagicLabelPyrum[8]="Pyrum";
__declspec(section ".sdata2") const char sbMagicLabelPyrulen[8]="Pyrulen";
__declspec(section ".sdata2") const char sbMagicLabelSylenis[8]="Sylenis";
__declspec(section ".sdata2") const char sbMagicLabelElectri[8]="Electri";
__declspec(section ".sdata2") const char sbMagicLabelDriln[8]="Driln";
__declspec(section ".sdata2") const char sbMagicLabelDrilnos[8]="Drilnos";
__declspec(section ".sdata2") const char sbMagicLabelWevli[8]="Wevli";
__declspec(section ".sdata2") const char sbMagicLabelWevles[8]="Wevles";
__declspec(section ".sdata2") const char sbMagicLabelWevlum[8]="Wevlum";
__declspec(section ".sdata2") const char sbMagicLabelWevlen[8]="Wevlen";
__declspec(section ".sdata2") const char sbRedRayLabel[8]="Red Ray";
__declspec(section ".sdata2") const char sbStompLabel[8]="Stomp";
__declspec(section ".sdata2") const char sbFleeLabel[8]="Flee";
__declspec(section ".sdata2") const char sbFocusLabel[8]="Focus";

sbActionNameBankSet sbActionNameBanks={
    {0,1,2,3},
    {sbMagicLabelPyri,sbMagicLabelPyres,sbMagicLabelPyrum,sbMagicLabelPyrulen,sbMagicLabelCrystali,sbMagicLabelCrystales,sbMagicLabelCrystalum,sbMagicLabelCrystalen,
     sbMagicLabelSylenis,sbMagicLabelElectri,sbMagicLabelElectres,sbMagicLabelElectrum,sbMagicLabelElectrulen,sbMagicLabelDriln,sbMagicLabelDrilnos,
     sbMagicLabelWevli,sbMagicLabelWevles,sbMagicLabelWevlum,sbMagicLabelWevlen,sbMagicItemLabelPyroBomb,sbMagicItemLabelFrostBomb,sbMagicItemLabelSilencerBomb,sbMagicItemLabelThunderBomb,sbMagicItemLabelElectroBomb,sbMagicItemLabelWaveBomb},
    {sbAwaitingOrdersLabel,sbTargetLostLabel,sbAssessingDamageLabel,sbHullRamLabel,sbRedRayLabel,sbFistOfGrendelLabel,sbBoulderThrowLabel,sbStompLabel,sbFleeLabel},
    {sbFocusLabel,sbTakingAimLabel,sbPreparingAttackLabel}
};
s32 sbInitiativeRuleMap[3]={0,1,2};
s8 sbSpecialActionKinds[16]={20,1,1,1,10,19,16,11,24,26,17,23,1,22,21,0};
sbItemActionNameMap sbItemActionAndCommandNameMap={{7,8,9,10,14,15,1,11,12,13,24,20,17,26,23,21,22,0,0,0},{sbFleeLabel,0,0,sbEvasiveActionLabel,0,0,0,0,0}};

char sbResultRowTextBuffers[4][24];
Group sbExchangeResultGroups[2];
__declspec(section ".sdata") s32 sbSpiritGaugeAnimating;
__declspec(section ".sdata") s32 sbResultValuesRevealed;
__declspec(section ".sdata") s32 sbResultRowsVisible;
__declspec(section ".sdata") s32 sbTargetHpUpdateApplied;
__declspec(section ".sdata") void *sbEnemyCommandRuleTable;
__declspec(section ".sdata") s32 sbExchangeResultsPrepared;
__declspec(section ".sdata") Control *sbActionOrderControls[2];
__declspec(section ".sdata") UnkTask *sbActionOrderShipTasks[2];
__declspec(section ".sdata") s32 sbSecondActingSide;
__declspec(section ".sdata") s32 sbFirstActingSide;
__declspec(section ".sdata") s32 sbEnemyResultGroupIndex;
__declspec(section ".sdata") s32 sbPlayerResultGroupIndex;

#define ITEM_KIND(id) ((u32)((id)-490)<17 ? sbItemActionAndCommandNameMap.magicItemActionKinds[(id)-490] : 1)
#define ABILITY_KIND(id) ((u32)((id)-7)<15 ? sbSpecialActionKinds[(id)-7] : 1)
#define FLAGS lbl_80310B3C
#define STATUS lbl_80310A1C
#define ROW (lbl_8034727C->phaseRows[lbl_803472B4])
#define SIDE_COMMAND(side) ((side)==0 ? &ROW.playerCommand : &ROW.enemyCommand)
#define COMMAND_KIND(side) ((side)==0 ? ROW.playerCommand.kind : ROW.enemyCommand.kind)
#define COMMAND_STATE(side) ((side)==0 ? ROW.playerCommand.mode : ROW.enemyCommand.mode)
#define COMMAND_VALUE(side) ((side)==0 ? ROW.playerCommand.actionIndex : ROW.enemyCommand.actionIndex)
#define SHIP_FLAGS(ship) ((ship)->state.flags)
#define HP(ship) ((ship)->state.currentHp)
#define MAX_HP(ship) ((ship)->state.maxHp)
#define ACTOR(ship) ((ship)->state.statsIndex)

#pragma dont_inline off
static inline s32 sbFindMagicActionNameIndex(const char *name)
{
    u32 nameIndex; const char **cursor=sbActionNameBanks.magicActionNames;
    for(nameIndex=0;nameIndex<25;nameIndex++,cursor++) if(strcmp(*cursor,name)==0) return nameIndex;
    return -1;
}
#pragma dont_inline on
#pragma dont_inline on




















#define ENTRY_STYLE(entry,result) do { \
    if((result)->hitStatus==1) { (entry)->unkC=3; (entry)->unk10=1; STATUS.unk10E=1; } \
    else if((result)->hitStatus==2) { (entry)->unkC=6; (entry)->unk10=1; STATUS.unk10E=1; } \
    else { (entry)->unkC=7; (entry)->unk10=0; } \
} while(0)
#define FIND_NAME(out,name) ((out)=sbFindMagicActionNameIndex(name))

#define PREPARE_MP() do { \
    if(sbExchangeResultGroups[sbPlayerResultGroupIndex].spiritDelta==0 && COMMAND_KIND(sbFirstActingSide)!=6) started=0; \
    else { \
        sbSpiritGaugeSetMaximum(sbMenuGetSnapshot()->maxSpirit); \
        oldSpirit=ROW.playerCommand.startingSpirit; sbSpiritGaugeSetCurrent(oldSpirit); \
        spiritDelta=lbl_8034727C->playerResults[lbl_803472B4].spiritDelta; sbSpiritGaugeSetTarget(oldSpirit+spiritDelta); \
        if(spiritDelta!=0 || COMMAND_KIND(sbFirstActingSide)==6) { sbSpiritGaugeStartValueAnimation(); sbSpiritGaugeSetHidden(0); started=1; } \
        else started=0; \
    } \
    sbSpiritGaugeAnimating=started; STATUS.actionPhase=1; \
} while(0)



#define CONTROL_ACTIVE(control) ((control)->weapons[0].unk14!=0 || (control)->weapons[1].unk14!=0 || (control)->weapons[2].unk14!=0 || (control)->weapons[3].unk14!=0)



















extern mldLinkedDrawCallback mldLinkedActorDrawCallbacks[6];

/* NON_MATCHING: sbSetExchangeResultRows - reverse HUD index and text/result cursor register lifetimes differ */
void sbSetExchangeResultRows(s32 enabled,s32 side,Group *group,s32 revealValues)
{
    s32 resultIndex,hudRow=side*4+group->resultCount-1,displayMode;
    Result *result=group->results; char *text=sbResultRowTextBuffers[0];
    for(resultIndex=0;resultIndex<group->resultCount;result++,hudRow--,text+=24,resultIndex++) {
        if (enabled==1) {
            sbHudResultsSetHidden(0);
            centerStringInBuffer(16,text,(char *)sbGetResultActionName(side,result));
            sbHudResultsSetRowHidden((s8)hudRow,0); sbHudResultsSetRowText((s8)hudRow,text);
            displayMode=sbGetResultRowDisplayMode((s8)hudRow,group,result);
            if (((s8)displayMode==2 || (s8)displayMode==0) && revealValues==0) displayMode=-1;
            sbHudResultsSetRowIndicatorMode((s8)hudRow,displayMode);
        } else { sbHudResultsSetHidden(1); sbHudResultsSetRowHidden((s8)hudRow,1); }
    }
}

/* NON_MATCHING: sbGetResultRowDisplayMode - signed command/status predicate registers and range-test lowering differ */
s32 sbGetResultRowDisplayMode(s32 hudRow,Group *group,Result *result)
{
    s32 actionKind;
    if (result->kind==4) {
        if (result->hitStatus==0) return 0;
        if (result->hitStatus==4) return 1;
        if (result->hitStatus!=3) { sbHudResultsSetRowValue(hudRow,result->damage); return 2; }
        if (result->mode!=2) debugPrintf(sbResultHitModeErrorFormat,result->mode);
        return -1;
    }
    if (result->kind==5) {
        actionKind=sbGetSpellActionKind(result->parameterId);
        if (actionKind==1) {
            if (result->hitStatus==0) return 0;
            if (result->hitStatus==4) return 1;
            if (result->parameterId==4 || result->parameterId==5 || result->parameterId==2) return -1;
            sbHudResultsSetRowValue(hudRow,result->damage); return 2;
        }
        if ((u32)(actionKind-11)<=1 || actionKind==13) {
            if (result->hitStatus==0) return 0;
            if (result->hitStatus==4) return 1;
            return -1;
        }
        sbHudResultsSetRowValue(hudRow,group->hpRecovery); return 3;
    }
    if (result->kind==1) {
        actionKind=sbGetMagicItemSpellId(result->parameterId);
        if (actionKind!=-1 || result->parameterId==480 || (u16)(result->parameterId-481)<=1 || result->parameterId==483) {
            if (result->hitStatus==0) return 0;
            if (result->hitStatus==4) return 1;
            sbHudResultsSetRowValue(hudRow,result->damage); return 2;
        }
        actionKind=ITEM_KIND(result->parameterId);
        if (actionKind==7 || (u32)(actionKind-8)<=1 || actionKind==10) { sbHudResultsSetRowValue(hudRow,group->hpRecovery); return 3; }
        if (((u32)(actionKind-11)<=1 || actionKind==13) && result->hitStatus==0) return 0;
        return -1;
    }
    if (result->kind==2) return -1;
    if (result->kind==7) {
        actionKind=ABILITY_KIND(result->parameterId);
        if (actionKind==10) { sbHudResultsSetRowValue(hudRow,group->hpRecovery); return 3; }
        if (actionKind==11 && result->hitStatus==0) return 0;
        return -1;
    }
    return -1;
}

/* NON_MATCHING: centerStringInBuffer - copy index and destination registers remain exchanged after one permuter run and three local-shape attempts */
void centerStringInBuffer(s32 width,char *out,char *text)
{
    char *scan=text;
    s32 length=0,i;
    struct { s32 padding,index; } cursor;
    char *destination;
    for (length=0;length<width+1;length++,scan++) { if (*scan==0) break; }
    cursor.padding=(width-length)/2;
    for(i=0;i<cursor.padding;i++) out[i]=' ';
    cursor.index=i; destination=out+i;
    while(cursor.index<width && *text!=0) { *destination=*text; cursor.index++; destination++; text++; }
    out[cursor.index]=0;
}

/* NON_MATCHING: sbGetResultActionName - typed name-bank bases, clamped short indices and cached return registers differ */
const char *sbGetResultActionName(s32 side,Result *result)
{
    NameStats *enemyWeaponNames=(NameStats *)sbMenuGetEnemyShipStats(); Inventory *snapshot=sbMenuGetSnapshot();
    s32 commandKind=result->kind; s16 labelIndex; const char *actionName;
#ifdef PORT_GUEST
    /* A match's ships bear guns of their captains' choice, several of a kind: each by its own name. */
    if (commandKind==4 && result->parameterId>=400 && port_naval_scene()) return itemGetName(result->parameterId);
#endif
    if (commandKind==-1) commandKind=8;
    actionName=sbItemActionAndCommandNameMap.fixedCommandNames[commandKind];
    if (actionName==0) {
        if (commandKind==4) {
            if (side==1) actionName=enemyWeaponNames[result->actorIndex].weaponNames[result->actionIndex].text;
            else actionName=((NameStats *)&snapshot->shipStats)->weaponNames[result->actionIndex].text;
        } else if (commandKind==5) actionName=lbl_802C4BF0[result->parameterId].text;
        else if (commandKind==7) actionName=lbl_802D8E64[result->parameterId].text;
        else if (commandKind==1) actionName=lbl_802D8A2C[result->parameterId-480].text;
        else if (commandKind==2) actionName=lbl_802C7C34[result->parameterId-240].text;
        else if (commandKind==6) {
            labelIndex=result->parameterId; if ((s16)labelIndex<0) labelIndex=0; else if ((u32)labelIndex>=3) labelIndex=2;
            actionName=sbActionNameBanks.focusActionNames[(s16)labelIndex];
        } else if (commandKind==8) {
            labelIndex=result->parameterId; if ((s16)labelIndex<0) labelIndex=0; else if ((u32)labelIndex>=9) labelIndex=8;
            STATUS.statusActionId=result->parameterId; actionName=sbActionNameBanks.statusActionNames[(s16)labelIndex];
        }
    }
    return actionName;
}

/* NON_MATCHING: sbApplyTargetHpAndConditions - status-mask comparison and signed damage-mode branch registers differ */
void sbApplyTargetHpAndConditions(s32 side)
{
    Group *group=&sbExchangeResultGroups[1];
    u16 clearMask=0,buffMask=0,conditionMask=0;
    s32 hpDelta,panelMode,panelIndex,statusActive;
    Ship *ship; Stats *stats;
#ifdef PORT_GUEST
    if(port_naval_scene()) navalSetStates(side);
#endif
    if (sbExchangeResultGroups[0].results[0].side==side) group=&sbExchangeResultGroups[0];
    if (side==0) {
        hpDelta=-group->damage; ship=shipFindById(lbl_803472AC); stats=&sbMenuGetEnemyShipStats()[ACTOR(ship)];
        statusActive=sbIsShipStatusActive(1,sbActionNameBanks.enemyStatsIndices[ACTOR(ship)],2);
        if(statusActive!=0) buffMask=(u16)(clearMask|0x400); if(statusActive==0) clearMask|=0x400;
        statusActive=sbIsShipStatusActive(1,sbActionNameBanks.enemyStatsIndices[ACTOR(ship)],3);
        if(statusActive!=0) buffMask|=0x200; if(statusActive==0) clearMask|=0x200;
        statusActive=sbIsShipStatusActive(1,sbActionNameBanks.enemyStatsIndices[ACTOR(ship)],8);
        if(statusActive!=0) conditionMask|=0x80; if(statusActive==0) clearMask|=0x80;
        statusActive=sbIsShipStatusActive(1,sbActionNameBanks.enemyStatsIndices[ACTOR(ship)],12);
        if(statusActive!=0) conditionMask|=0x20; if(statusActive==0) clearMask|=0x80;
        panelIndex=1;
    } else {
        hpDelta=-group->damage; ship=shipFindById(lbl_803472B0); stats=&sbMenuGetSnapshot()->shipStats;
        statusActive=sbIsShipStatusActive(0,0,2); if(statusActive!=0) buffMask=(u16)(clearMask|0x400); if(statusActive==0) clearMask|=0x400;
        statusActive=sbIsShipStatusActive(0,0,3); if(statusActive!=0) buffMask|=0x200; if(statusActive==0) clearMask|=0x200;
        statusActive=sbIsShipStatusActive(0,0,8); if(statusActive!=0) conditionMask|=0x80; if(statusActive==0) clearMask|=0x80;
        statusActive=sbIsShipStatusActive(0,0,12); if(statusActive!=0) conditionMask|=0x20; if(statusActive==0) clearMask|=0x20;
        panelIndex=0;
    }
    HP(ship)+=hpDelta; if(HP(ship)<0) HP(ship)=0;
    if(HP(ship)<=0 || stats->currentHp<=0) stats->currentHp=0;
    if(hpDelta>=0 && conditionMask==(SHIP_FLAGS(ship)&0xA0)) return;
    if(hpDelta<0 && conditionMask!=(SHIP_FLAGS(ship)&0xA0)) panelMode=4;
    else if(hpDelta<0 && conditionMask==(SHIP_FLAGS(ship)&0xA0)) panelMode=3;
    else if(hpDelta>=0 && conditionMask!=(SHIP_FLAGS(ship)&0xA0)) panelMode=5;
    else panelMode=1;
    if ((conditionMask&0x80)!=0 && (conditionMask&0x80)!=(SHIP_FLAGS(ship)&0x80)) {
        sbStatusPanelAddConditions((s16)panelIndex,0x80); sbStatusPanelClearConditions((s16)panelIndex,clearMask,0);
        SHIP_FLAGS(ship)&=buffMask; SHIP_FLAGS(ship)|=conditionMask;
    } else if ((conditionMask&0x20)!=0 && (conditionMask&0x20)!=(SHIP_FLAGS(ship)&0x20)) {
        sbStatusPanelAddConditions((s16)panelIndex,0x20); sbStatusPanelClearConditions((s16)panelIndex,clearMask,0);
        SHIP_FLAGS(ship)&=buffMask; SHIP_FLAGS(ship)|=conditionMask;
    } else {
        sbStatusPanelClearConditions((s16)panelIndex,clearMask,0); SHIP_FLAGS(ship)&=buffMask; SHIP_FLAGS(ship)|=conditionMask;
        sbStatusPanelAddConditions((s16)panelIndex,SHIP_FLAGS(ship));
    }
    if (!(FLAGS.hudSuppressionFlags&0x40000000)) {
        sbStatusPanelSetMode((s16)panelIndex,(s16)panelMode); sbStatusPanelApplyHpDelta((s16)panelIndex,hpDelta);
        sbStatusPanelShow((s16)panelIndex); sbStatusPanelStartFade((s16)panelIndex,2,10,60);
    }
}

/* NON_MATCHING: sbApplyActingShipRecoveryAndBuffs - buff-mask comparison and recovery-mode register scheduling differ */
void sbApplyActingShipRecoveryAndBuffs(s32 side)
{
    u16 clearMask=0,conditionMask=0,buffMask=0;
    s32 hpDelta,panelMode,panelIndex,statusActive; Ship *ship;
#ifdef PORT_GUEST
    if(port_naval_scene()) navalSetStates(side);
#endif
    if (side==0) {
        hpDelta=lbl_8034727C->playerResults[lbl_803472B4].hpRecovery; ship=shipFindById(lbl_803472B0); sbMenuGetSnapshot();
        statusActive=sbIsShipStatusActive(0,0,2); if(statusActive!=0) buffMask=(u16)(clearMask|0x400); if(statusActive==0) clearMask|=0x400;
        statusActive=sbIsShipStatusActive(0,0,3); if(statusActive!=0) buffMask|=0x200; if(statusActive==0) clearMask|=0x200;
        statusActive=sbIsShipStatusActive(0,0,8); if(statusActive!=0) conditionMask|=0x80; if(statusActive==0) clearMask|=0x80;
        statusActive=sbIsShipStatusActive(0,0,12); if(statusActive!=0) conditionMask|=0x20; if(statusActive==0) clearMask|=0x20;
        panelIndex=0;
    } else {
        hpDelta=lbl_8034727C->enemyResults[lbl_803472B4].hpRecovery; ship=shipFindById(lbl_803472AC); sbMenuGetEnemyShipStats();
        statusActive=sbIsShipStatusActive(1,sbActionNameBanks.enemyStatsIndices[ACTOR(ship)],2);
        if(statusActive!=0) buffMask=(u16)(clearMask|0x400); if(statusActive==0) clearMask|=0x400;
        statusActive=sbIsShipStatusActive(1,sbActionNameBanks.enemyStatsIndices[ACTOR(ship)],3);
        if(statusActive!=0) buffMask|=0x200; if(statusActive==0) clearMask|=0x200;
        statusActive=sbIsShipStatusActive(1,sbActionNameBanks.enemyStatsIndices[ACTOR(ship)],8);
        if(statusActive!=0) conditionMask|=0x80; if(statusActive==0) clearMask|=0x80;
        statusActive=sbIsShipStatusActive(1,sbActionNameBanks.enemyStatsIndices[ACTOR(ship)],12);
        if(statusActive!=0) conditionMask|=0x20; if(statusActive==0) clearMask|=0x20;
        panelIndex=1;
    }
    HP(ship)+=hpDelta; if (HP(ship)>MAX_HP(ship)) HP(ship)=MAX_HP(ship);
    if(hpDelta<=0 && buffMask==(SHIP_FLAGS(ship)&0x600)) return;
    if(hpDelta>0 && buffMask!=(SHIP_FLAGS(ship)&0x600)) panelMode=4;
    else if(hpDelta>0 && buffMask==(SHIP_FLAGS(ship)&0x600)) panelMode=3;
    else if(hpDelta<=0 && buffMask!=(SHIP_FLAGS(ship)&0x600)) panelMode=5;
    else panelMode=1;
    if ((buffMask&0x400)!=0 && (buffMask&0x400)!=(SHIP_FLAGS(ship)&0x400)) {
        sbStatusPanelAddConditions((s16)panelIndex,0x400); sbStatusPanelClearConditions((s16)panelIndex,clearMask,0);
        SHIP_FLAGS(ship)&=conditionMask; SHIP_FLAGS(ship)|=buffMask;
    } else if ((buffMask&0x200)!=0 && (buffMask&0x200)!=(SHIP_FLAGS(ship)&0x200)) {
        sbStatusPanelAddConditions((s16)panelIndex,0x200); sbStatusPanelClearConditions((s16)panelIndex,clearMask,0);
        SHIP_FLAGS(ship)&=conditionMask; SHIP_FLAGS(ship)|=buffMask;
    } else {
        sbStatusPanelClearConditions((s16)panelIndex,clearMask,0); SHIP_FLAGS(ship)&=conditionMask; SHIP_FLAGS(ship)|=buffMask;
        sbStatusPanelAddConditions((s16)panelIndex,SHIP_FLAGS(ship));
    }
    if (!(FLAGS.hudSuppressionFlags&0x40000000)) {
        sbStatusPanelSetMode((s16)panelIndex,(s16)panelMode); sbStatusPanelApplyHpDelta((s16)panelIndex,hpDelta);
        sbStatusPanelShow((s16)panelIndex); sbStatusPanelStartFade((s16)panelIndex,2,10,60);
    }
}

/* NON_MATCHING: sbRestoreActionSideStatusFlags - signed command-byte and packed-mask register allocation differ */
void sbRestoreActionSideStatusFlags(s32 side)
{
    s8 statusFlags; u16 shipFlags=0; Ship *ship;
    if (side==0) statusFlags=ROW.playerCommand.statusBefore; else statusFlags=ROW.enemyCommand.statusBefore;
    if (side==0) ship=shipFindById(lbl_803472B0); else ship=shipFindById(lbl_803472AC);
    if (statusFlags&2) shipFlags|=0x400;
    if (statusFlags&1) shipFlags|=0x200;
    if (statusFlags&4) shipFlags|=0x80;
    if (statusFlags&8) shipFlags|=0x20;
    SHIP_FLAGS(ship)=shipFlags;
}

void sbHideAllShipStatusPanels(void)
{
    s32 panelIndex;
    for (panelIndex=0;panelIndex<lbl_8034729C;panelIndex++) sbStatusPanelHide((s16)panelIndex);
}

/* NON_MATCHING: sbShowEnemyShipStatusPanels - record/count and compacted UI-index register lifetimes differ */
void sbShowEnemyShipStatusPanels(void)
{
    s32 shipIndex,enemyPanelIndex=0,panelIndex; u16 flags; Record *record=lbl_80308EF8;
    for(shipIndex=0;shipIndex<lbl_8034729C;record++,shipIndex++) {
        flags=0;
        if (((Work *)record->shipTask->unk24)->objectId==0) {
            sbIsShipStatusActive(0,0,2); sbIsShipStatusActive(0,0,3); sbIsShipStatusActive(0,0,8); sbIsShipStatusActive(0,0,12);
        } else {
            if (sbIsShipStatusActive(1,sbActionNameBanks.enemyStatsIndices[record->enemyStatsIndex],2)!=0) flags|=0x400;
            if (sbIsShipStatusActive(1,sbActionNameBanks.enemyStatsIndices[record->enemyStatsIndex],3)!=0) flags|=0x200;
            if (sbIsShipStatusActive(1,sbActionNameBanks.enemyStatsIndices[record->enemyStatsIndex],8)!=0) flags|=0x80;
            if (sbIsShipStatusActive(1,sbActionNameBanks.enemyStatsIndices[record->enemyStatsIndex],12)!=0) flags|=0x20;
            panelIndex=enemyPanelIndex+1; enemyPanelIndex++; sbStatusPanelAddConditions((s16)panelIndex,flags); sbStatusPanelSetMode((s16)enemyPanelIndex,1); sbStatusPanelShow((s16)enemyPanelIndex);
        }
    }
}

void sbUpdateExchangePresentation(void)
{
    s32 phaseEvent;
    if (lbl_803472A8==0 || 0.0f==lbl_803472DC) { if(msgWindowIsActive()==1) sbHudResultsSetHidden(1); }
    else { phaseEvent=sbStepExchangeTimeline((s32)lbl_803472E0); if(phaseEvent!=0) sbHandleExchangePhaseEvent(phaseEvent); }
}

s32 sbGetMagicItemSpellId(u32 magicItemId)
{
    s32 spellId=-1;
    if (magicItemId==484) spellId=23; else if (magicItemId==485) spellId=26; else if (magicItemId==486) spellId=2;
    else if (magicItemId==487) spellId=32; else if (magicItemId==488) spellId=4; else if (magicItemId==489) spellId=20;
    return spellId;
}

s32 sbGetSpellActionKind(s32 spellId)
{
    s32 actionKind=1;
    if(spellId==6) actionKind=7; else if(spellId==7) actionKind=8; else if(spellId==8) actionKind=9; else if(spellId==9) actionKind=10;
    else if(spellId==0) actionKind=11; else if(spellId==1) actionKind=12; else if(spellId==13) actionKind=13;
    return actionKind;
}

/* NON_MATCHING: sbBeginResultAnimations - reverse result cursor, cached entry bank and switch-local registers differ */
void sbBeginResultAnimations(Control *state,Group *group)
{
    s32 resultIndex,actionKind; Result *result; Entry *entries=state->weapons;
    state->state=1; state->command=1; state->stateVariant=6;
    for(resultIndex=group->resultCount-1,result=group->results+resultIndex;resultIndex>=0;resultIndex--,result--) {
        switch(result->kind) {
        case 4:
            if(result->mode==0 || result->mode==1) {
                if((u8)result->hitStatus!=4) entries[result->mode!=0].phase=2;
            } else if(result->mode==2) {
                if((u8)result->hitStatus==3) entries[2].phase=2;
                else entries[3].phase=3;
            }
            break;
        case 5:
            state->state=sbGetSpellActionKind(result->parameterId); state->command=1; state->stateVariant=result->attribute;
            if(state->state==1 && (u8)result->hitStatus!=4 && result->hitStatus!=0) entries[0].phase=2;
            break;
        case 3: state->state=2; break;
        case 6: state->state=1; break;
        case 1:
            state->state=ITEM_KIND(result->parameterId); state->command=1; state->stateVariant=result->attribute;
            if(state->state==1 && (u8)result->hitStatus!=4) entries[0].phase=2;
            break;
        case 2:
            actionKind=15;
            if((u32)result->parameterId==244) actionKind=18;
            else if((u32)result->parameterId==245) actionKind=19;
            else if((u32)result->parameterId==246) actionKind=15;
            state->state=actionKind; state->command=1; state->stateVariant=result->attribute;
            break;
        case 7:
            state->state=ABILITY_KIND(result->parameterId); state->command=1; state->stateVariant=result->attribute;
            break;
        }
    }
}

#pragma dont_inline off
/* NON_MATCHING: sbBeginCommandAnimations - inlined name-search and reverse command-switch register lifetimes differ */
void sbBeginCommandAnimations(Control *state,Group *group)
{
    s32 resultIndex,spellId; Result *result; Entry *entry;
    state->state=1; state->command=1; state->stateVariant=6; STATUS.unk10E=0;
    for(resultIndex=group->resultCount-1,result=&group->results[resultIndex];resultIndex>=0;resultIndex--,result--) {
        switch(result->kind) {
        case 4:
            if(result->mode==0 || result->mode==1) {
                if((u8)result->hitStatus!=4) {
                    entry=&state->weapons[result->mode!=0];
                    if(entry->unk10!=1) {
                        entry->phase=1; entry->presentationIndex=-1; entry->unk8=6; ENTRY_STYLE(entry,result);
                    }
                }
            } else if(result->mode==2) {
                if((u8)result->hitStatus==3) {
                    entry=&state->weapons[2]; entry->phase=1; entry->presentationIndex=-1; entry->unk8=6; entry->unkC=7; entry->unk10=0;
                } else {
                    entry=&state->weapons[3];
                    if(entry->unk10!=1) {
                        entry->phase=0; entry->presentationIndex=-1; entry->unk8=6; ENTRY_STYLE(entry,result);
                    }
                }
            }
            break;
        case 5:
            state->state=4; state->command=sbGetSpellActionKind(result->parameterId); state->stateVariant=result->attribute;
            if(result->side==0) STATUS.playerSpellId=result->parameterId; else STATUS.enemySpellId=result->parameterId;
            if((u8)result->hitStatus!=4 && result->hitStatus!=0 && state->command==1) {
                entry=&state->weapons[0]; entry->phase=1;
                FIND_NAME(entry->presentationIndex,lbl_802C4BF0[result->parameterId].text);
                if(entry->presentationIndex==-1) { spellId=sbGetMagicItemSpellId(result->parameterId); FIND_NAME(entry->presentationIndex,lbl_802C4BF0[spellId].text); }
                entry->unk8=result->attribute; ENTRY_STYLE(entry,result);
            }
            break;
        case 3: state->command=2; break;
        case 6: state->state=3; break;
        case 1:
            state->state=5; state->command=ITEM_KIND(result->parameterId); state->stateVariant=result->attribute;
            if((u8)result->hitStatus!=4 && state->command==1) {
                entry=&state->weapons[0]; entry->phase=1;
                FIND_NAME(entry->presentationIndex,lbl_802C4BF0[result->parameterId].text);
                if(entry->presentationIndex==-1) { spellId=sbGetMagicItemSpellId(result->parameterId); FIND_NAME(entry->presentationIndex,lbl_802C4BF0[spellId].text); }
                entry->unk8=result->attribute; ENTRY_STYLE(entry,result);
            }
            break;
        case 2:
            state->state=5; spellId=15;
            if((u32)result->parameterId==244) spellId=18;
            else if((u32)result->parameterId==245) spellId=19;
            else if((u32)result->parameterId==246) spellId=15;
            state->command=spellId; state->stateVariant=result->attribute;
            break;
        case 7:
            state->state=6; state->command=ABILITY_KIND(result->parameterId); state->stateVariant=result->attribute;
            break;
        }
    }
}
#pragma dont_inline on

/* NON_MATCHING: sbHandleExchangePhaseEvent - control-reset loop, repeated side-field selection and saved MP/event registers differ */
void sbHandleExchangePhaseEvent(s32 event)
{
    Control *states[2],*state;
    UnkTask *task; Entry *entry;
    s32 actionIndex,entryIndex,oldSpirit,spiritDelta,started,actingSide,playerGroupIndex,gaugeActive;
    switch(event) {
    case 1:
        sbSpiritGaugeAnimating=0; STATUS.actionPhase=0;
        task=mldFindTaskById(lbl_803472A4->enemyShipId);
        if(task==0) debugPrintf(sbExchangeShipTaskErrorFormat,lbl_803472A4->enemyShipId);
        states[0]=((Work *)task->unk24)->shipControl;
        task=mldFindTaskById(0);
        if(task==0) debugPrintf(sbExchangeShipTaskErrorFormat,0);
        states[1]=((Work *)task->unk24)->shipControl;
        for(actionIndex=0;actionIndex<2;actionIndex++) {
            state=states[actionIndex]; state->state=1; state->command=1; state->stateVariant=0;
            for(entryIndex=0;entryIndex<4;entryIndex++) {
                entry=&states[actionIndex]->weapons[entryIndex]; entry->phase=0; entry->unk8=0; entry->presentationIndex=0;
                entry->unkC=0; entry->unk10=0; entry->unk14=0; entry->shotCount=0;
            }
        }
        break;
    case 2:
        if(sbPlayerResultGroupIndex==0) { PREPARE_MP(); } else STATUS.actionPhase=3;
        actingSide=sbFirstActingSide;
        if(COMMAND_STATE(actingSide)==3) if(COMMAND_KIND(actingSide)==4) {
            STATUS.specialWeaponIndex=COMMAND_VALUE(actingSide);
            if(sbPlayerResultGroupIndex==0) STATUS.specialWeaponPhase=1; else STATUS.specialWeaponPhase=3;
        }
        sbBeginCommandAnimations(sbActionOrderControls[0],&sbExchangeResultGroups[0]);
        break;
    case 3:
        playerGroupIndex=sbPlayerResultGroupIndex;
        if(playerGroupIndex==0) STATUS.actionPhase=2; else STATUS.actionPhase=4;
        actingSide=sbFirstActingSide;
        if(COMMAND_STATE(actingSide)==3) if(COMMAND_KIND(actingSide)==4) {
            if(playerGroupIndex==0) STATUS.specialWeaponPhase=2; else STATUS.specialWeaponPhase=4;
        }
        sbBeginResultAnimations(sbActionOrderControls[0],&sbExchangeResultGroups[0]);
        break;
    case 4:
        if(sbPlayerResultGroupIndex==1) { PREPARE_MP(); } else STATUS.actionPhase=3;
        actingSide=sbSecondActingSide;
        if(COMMAND_STATE(actingSide)==3) if(COMMAND_KIND(actingSide)==4) {
            STATUS.specialWeaponIndex=COMMAND_VALUE(actingSide);
            if(sbPlayerResultGroupIndex==1) STATUS.specialWeaponPhase=1; else STATUS.specialWeaponPhase=3;
        }
        sbBeginCommandAnimations(sbActionOrderControls[1],&sbExchangeResultGroups[1]);
        break;
    case 5:
        playerGroupIndex=sbPlayerResultGroupIndex;
        if(playerGroupIndex==1) STATUS.actionPhase=2; else STATUS.actionPhase=4;
        actingSide=sbSecondActingSide;
        if(COMMAND_STATE(actingSide)==3) if(COMMAND_KIND(actingSide)==4) {
            if(playerGroupIndex==1) STATUS.specialWeaponPhase=2; else STATUS.specialWeaponPhase=4;
        }
        sbBeginResultAnimations(sbActionOrderControls[1],&sbExchangeResultGroups[1]);
        break;
    }
    if(sbSpiritGaugeAnimating==1) {
        gaugeActive=sbSpiritGaugeIsAnimating(); if(gaugeActive==0) sbSpiritGaugeSetHidden(1); sbSpiritGaugeAnimating=gaugeActive;
    }
}

/* NON_MATCHING: sbStepExchangeTimeline - frame-window predicate lowering, bank-pointer lifetimes and timing-expression registers differ */
s32 sbStepExchangeTimeline(s32 frame)
{
    s32 event=0;
    if(frame>=lbl_803472A4->startFrame && frame<lbl_803472A4->firstCommandStartFrame) {
        if(frame==lbl_803472A4->startFrame) event=1;
        if(lbl_80347288==1 && sbExchangeResultsPrepared==0) {
            sbPrepareExchangeResults(); sbExchangeResultsPrepared=1; fn_80156584();
        }
    } else if(frame>=lbl_803472A4->firstCommandStartFrame && frame<lbl_803472A4->firstResultStartFrame) {
        sbTargetHpUpdateApplied=0; sbResultRowsVisible=0; sbResultValuesRevealed=0;
        if(frame==lbl_803472A4->firstCommandStartFrame) event=2;
    } else if(frame>=lbl_803472A4->firstResultStartFrame && frame<lbl_803472A4->secondCommandStartFrame) {
        if(frame>=lbl_803472A4->firstResultStartFrame && frame<lbl_803472A4->firstResultStartFrame+60 && msgWindowIsActive()!=1) {
            if(CONTROL_ACTIVE(sbActionOrderControls[1]) || (FLAGS.resultSkipFlags&1) || frame>=lbl_803472A4->firstResultStartFrame+30) sbResultValuesRevealed=1;
            sbSetExchangeResultRows(1,sbFirstActingSide,&sbExchangeResultGroups[0],sbResultValuesRevealed); sbResultRowsVisible=1;
        } else if(sbResultRowsVisible==1) {
            sbSetExchangeResultRows(0,sbFirstActingSide,&sbExchangeResultGroups[0],0); sbResultRowsVisible=0;
        }
        if(((f32)frame>=((f32)lbl_803472A4->secondCommandStartFrame-lbl_803472DC)-10.0f && sbExchangeResultGroups[0].damage!=0) ||
            CONTROL_ACTIVE(sbActionOrderControls[0]) || (FLAGS.resultSkipFlags&1)) {
            if(sbTargetHpUpdateApplied==0) {
                FLAGS.resultSkipFlags&=~1U;
                if(sbFirstActingSide==0) STATUS.actionPhase=6; else STATUS.actionPhase=5;
                sbApplyTargetHpAndConditions(sbFirstActingSide); sbTargetHpUpdateApplied=1;
            }
        }
        if(frame==lbl_803472A4->firstResultStartFrame) sbApplyActingShipRecoveryAndBuffs(sbFirstActingSide);
        if(frame==lbl_803472A4->firstResultStartFrame) event=3;
    } else if(frame>=lbl_803472A4->secondCommandStartFrame && frame<lbl_803472A4->secondResultStartFrame) {
        if(frame==lbl_803472A4->secondResultStartFrame-1) { sbStatusPanelHide(0); sbStatusPanelHide(1); }
        sbTargetHpUpdateApplied=0; sbResultRowsVisible=0; sbResultValuesRevealed=0;
        if(frame==lbl_803472A4->secondCommandStartFrame) event=4;
    } else if(frame>=lbl_803472A4->secondResultStartFrame && frame<lbl_803472A4->startFrame+lbl_803472A4->durationFrames-2) {
        if(frame>=lbl_803472A4->secondResultStartFrame && frame<lbl_803472A4->secondResultStartFrame+60 && msgWindowIsActive()!=1) {
            if(CONTROL_ACTIVE(sbActionOrderControls[1]) || (FLAGS.resultSkipFlags&1) || frame>=lbl_803472A4->secondResultStartFrame+30) sbResultValuesRevealed=1;
            sbSetExchangeResultRows(1,sbSecondActingSide,&sbExchangeResultGroups[1],sbResultValuesRevealed); sbResultRowsVisible=1;
        } else if(sbResultRowsVisible==1) {
            sbSetExchangeResultRows(0,sbSecondActingSide,&sbExchangeResultGroups[1],0); sbResultRowsVisible=0;
        }
        if(((f32)frame>=((f32)(lbl_803472A4->startFrame+lbl_803472A4->durationFrames)-10.0f)-lbl_803472DC && sbExchangeResultGroups[1].damage!=0) ||
            CONTROL_ACTIVE(sbActionOrderControls[1]) || (FLAGS.resultSkipFlags&1)) {
            if(sbTargetHpUpdateApplied==0) {
                FLAGS.resultSkipFlags&=~1U;
                if(sbSecondActingSide==0) STATUS.actionPhase=6; else STATUS.actionPhase=5;
                sbApplyTargetHpAndConditions(sbSecondActingSide); sbTargetHpUpdateApplied=1;
            }
        }
        if(frame==lbl_803472A4->secondResultStartFrame) sbApplyActingShipRecoveryAndBuffs(sbSecondActingSide);
        if(frame==lbl_803472A4->secondResultStartFrame) event=5;
    } else if((f32)frame==(f32)(lbl_803472A4->startFrame+lbl_803472A4->durationFrames)-1.0f) sbExchangeResultsPrepared=0;
    return event;
}

/* NON_MATCHING: sbPrepareExchangeResults - placeholder-scan cursor and count registers, found-slot branches and owner-task reloads differ */
void sbPrepareExchangeResults(void)
{
    s32 firstShipId,secondShipId,resultIndex,damageHundreds,resultCount; Result *result,*results; Group *selected; UnkTask *task;
#ifdef PORT_GUEST
    if(port_naval_scene()) navalSetResults(); else {
#endif
    sbResolveExchangeAction(lbl_803472B4,0); memCopy(&sbExchangeResultGroups[0],&lbl_8034727C->exchangeResults,sizeof(Group));
    sbResolveExchangeAction(lbl_803472B4,1); memCopy(&sbExchangeResultGroups[1],&lbl_8034727C->exchangeResults,sizeof(Group));
#ifdef PORT_GUEST
    }
#endif
    sbRestoreActionSideStatusFlags(0); sbRestoreActionSideStatusFlags(1);
    if(sbExchangeResultGroups[0].results[0].side==0) {
        sbPlayerResultGroupIndex=0; sbEnemyResultGroupIndex=1; sbFirstActingSide=0; sbSecondActingSide=1;
        firstShipId=0; secondShipId=lbl_803472A4->enemyShipId; lbl_803472B8=0;
    } else {
        sbPlayerResultGroupIndex=1; sbEnemyResultGroupIndex=0; sbFirstActingSide=1; sbSecondActingSide=0;
        firstShipId=lbl_803472A4->enemyShipId; secondShipId=0; lbl_803472B8=1;
    }
    selected=&sbExchangeResultGroups[sbPlayerResultGroupIndex]; results=selected->results; result=results; resultCount=selected->resultCount;
    for(resultIndex=0;resultIndex<resultCount;resultIndex++,result++) {
        if(result->kind==0) {
            if(results[resultIndex].hitStatus!=0) { STATUS.unk10D=1; results[resultIndex].kind=8; }
            else results[resultIndex].kind=8;
            break;
        }
    }
    damageHundreds=sbExchangeResultGroups[sbPlayerResultGroupIndex].damage/100;
    if(damageHundreds>255) damageHundreds=255; STATUS.playerDamageHundreds=damageHundreds;
    damageHundreds=sbExchangeResultGroups[sbEnemyResultGroupIndex].damage/100;
    if(damageHundreds>255) damageHundreds=255; STATUS.enemyDamageHundreds=damageHundreds;
    task=mldFindTaskById(firstShipId); sbActionOrderShipTasks[0]=task;
    if(task==0) debugPrintf(sbExchangeShipTaskErrorFormat,firstShipId);
    sbActionOrderControls[0]=((Work *)sbActionOrderShipTasks[0]->unk24)->shipControl;
    task=mldFindTaskById(secondShipId); sbActionOrderShipTasks[1]=task;
    if(task==0) debugPrintf(sbExchangeShipTaskErrorFormat,secondShipId);
    sbActionOrderControls[1]=((Work *)sbActionOrderShipTasks[1]->unk24)->shipControl;
    sbActionOrderControls[0]->peerTask=sbActionOrderShipTasks[1]; sbActionOrderControls[1]->peerTask=sbActionOrderShipTasks[0];
}

s32 sbGetPhaseCommandMode(s32 side,s32 round)
{
    if(side==0) return lbl_8034727C->phaseRows[round].playerCommand.mode;
    return lbl_8034727C->phaseRows[round].enemyCommand.mode;
}

s32 sbGetPhaseCommandKind(s32 side,s32 round)
{
    if(side==0) return lbl_8034727C->phaseRows[round].playerCommand.kind;
    return lbl_8034727C->phaseRows[round].enemyCommand.kind;
}

void sbCopyScenePhasesToCommands(void)
{
    Phase *phase=lbl_803472A4; Ship *ship; s32 phaseIndex;
    for(phaseIndex=0;phaseIndex<lbl_803472D0;phase++,phaseIndex++) {
        ship=shipFindById(phase->enemyShipId);
        lbl_8034727C->phaseRows[phaseIndex].enemyCommand.actorIndex=sbActionNameBanks.enemyStatsIndices[ACTOR(ship)];
        lbl_8034727C->phaseRows[phaseIndex].initiativeRule=sbInitiativeRuleMap[phase->initiativeRule];
        lbl_8034727C->phaseRows[phaseIndex].enemyHitChance=phase->enemyHitChance;
        lbl_8034727C->phaseRows[phaseIndex].playerHitChance=phase->playerHitChance;
        lbl_8034727C->phaseRows[phaseIndex].enemyDamageScale=phase->enemyDamageScale;
        lbl_8034727C->phaseRows[phaseIndex].playerDamageScale=phase->playerDamageScale;
        if(phase->enemyCommandKind!=-1) {
            lbl_8034727C->phaseRows[phaseIndex].enemyCommand.kind=phase->enemyCommandKind;
            lbl_8034727C->phaseRows[phaseIndex].enemyCommand.actionIndex=phase->enemyCommandMode;
            lbl_8034727C->phaseRows[phaseIndex].enemyCommand.parameterId=phase->enemyCommandParameter;
            lbl_8034727C->phaseRows[phaseIndex].enemyCommand.endPhase=phase->enemyCommandEnd;
        }
    }
}

void sbPrepareSceneCommands(void)
{
    sbCopyScenePhasesToCommands();
#ifdef PORT_GUEST
    if(port_naval_scene()) { navalSetCommands(); return; }
#endif
    sbAdvanceCommandResultBanks();
}

void sbFreeEnemyCommandRules(void) { memFree(sbEnemyCommandRuleTable); sbEnemyCommandRuleTable=0; }

void sbLoadEnemyCommandRules(void)
{
    char path[32];
    sprintf(path,sbEnemyCommandRulePathFormat,lbl_8034746C,lbl_80311AC0.sceneNumber,lbl_80311AC0.sceneVariant);
    if(dvdFileExists(path)==1) sbEnemyCommandRuleTable=akFioLoadFile(path);
}

void sbFinalizeBattleResults(void)
{
#ifdef PORT_GUEST
    if(port_naval_scene()) { navalForgetBattle(); return; }
#endif
    sbCommitSimulationResults();
}

void sbInitExchangeSimulation(void) { sbExchangeResultsPrepared=0; sbAllocateCommandSimulation(); }

s32 mldDrawLinkedActorWithPoseOffset(Work *work)
{
    if(work!=0 && work->drawParent!=0 && work->drawParent->actorWork!=0) { actorRecordModelWithMotionOffset(work->drawParent->actorWork); return 1; }
    return 0;
}

s32 mldDrawAndStepLinkedActorSequenceMotion(Work *work)
{
    if(work!=0 && work->drawParent!=0 && work->drawParent->actorWork!=0) { actorDrawAndStepSequenceMotion(work->drawParent->actorWork); return 1; }
    return 0;
}

s32 mldDrawAndStepLinkedActorMotion(Work *work)
{
    if(work!=0 && work->drawParent!=0 && work->drawParent->actorWork!=0) { actorDrawAndStepMotion(work->drawParent->actorWork); return 1; }
    return 0;
}

s32 mldDrawLinkedActorMotion(Work *work)
{
    if(work!=0 && work->drawParent!=0 && work->drawParent->actorWork!=0) { actorDrawMotion(work->drawParent->actorWork); return 1; }
    return 0;
}

s32 mldDrawAndStepLinkedActorSequence(Work *work)
{
    if(work!=0 && work->drawParent!=0 && work->drawParent->actorWork!=0) { actorDrawAndStepSequence(work->drawParent->actorWork); return 1; }
    return 0;
}

s32 mldDrawLinkedActorStaticModel(Work *work)
{
    if(work!=0 && work->drawParent!=0 && work->drawParent->actorWork!=0) { actorDrawStaticModel(work->drawParent->actorWork); return 1; }
    return 0;
}

void mldSetLinkedActorDrawMode(Work *work,s32 drawMode)
{
    mldLinkedDrawParentView *parent=work->drawParent;
    mldLinkedDrawCallback callback;
    if(parent!=0) {
        if(drawMode<6) {
            if(drawMode<0) callback=0; else callback=mldLinkedActorDrawCallbacks[drawMode];
            parent->drawCallback=callback;
        }
    }
}

mldLinkedDrawCallback mldLinkedActorDrawCallbacks[6]={mldDrawLinkedActorStaticModel,mldDrawAndStepLinkedActorSequence,mldDrawLinkedActorMotion,mldDrawAndStepLinkedActorMotion,mldDrawAndStepLinkedActorSequenceMotion,mldDrawLinkedActorWithPoseOffset};

#pragma dont_inline reset
