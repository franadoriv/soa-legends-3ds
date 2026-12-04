#include "game/status_menu/status_menu_helpers.h"
#include "game/system/game_state.h"

extern statusMenuHelperContextView lbl_80306F88;
extern statusMenuRumbleProbeView lbl_80307628;
extern statusMenuJournalAndOptionsView lbl_80307638;
extern statusMenuProgressFlagsView lbl_80310B3C;
extern UnkTask *lbl_8034710C;
extern s8 lbl_80347134[5];
extern statusMenuOptionSelections lbl_80347148;
extern s32 lbl_8034713C,lbl_80347140,lbl_80347144;
extern statusMenuJournalTextEntry lbl_802EBA00[];
extern statusMenuDiscoveryDefinitionView lbl_802ED258[];
extern void debugPrintf(const char *,...);
extern const u8 *playerGetRankRecord(s32);
extern void inventorySortGroup(s32,s32);
extern s32 shipCrewBuildActiveRoster(s8 *),shipCalcMaxHp(void *,s8 *);
extern s32 padHasRumbleMotor(s32);
extern void padRumbleStop(s32),sndOutputMode(s32),OSSetSoundMode(u32);
extern u32 OSGetSoundMode(void);
extern s32 sprintf(char *,const char *,...);

const char statusMenuVmExplorationUnavailableMessage[19]="Nothing VM Tanken.";
const char statusMenuVmOptionUnavailableMessage[12]="What is VM?";
const char statusMenuJournalModelFileFormat[15]="ts0007%02d.mld";
const char statusMenuDiscoveryModelFileFormat[15]="hakken%02d.mld";
s32 statusMenuItemSortOrder=1;
statusMenuShipSortState statusMenuShipEquipmentSortState={1,0};

#define FLAGS (lbl_80310B3C.fields.options)
#define MODE (lbl_80307638.journalKind)
#pragma dont_inline off
static inline s32 find_record(s32 key)
{
    s32 recordIndex;
    for (recordIndex=0;recordIndex<88;recordIndex++) if (key==lbl_802ED258[recordIndex].journalOrder) return recordIndex;
    if (recordIndex==88) return 0;
    return recordIndex;
}
static inline s32 statusMenuProbeRumbleMotor(void)
{
    s32 result=padHasRumbleMotor(0);
    s32 hasMotor=(result==1);
    lbl_80307628.rumbleMotorProbe=result;
    return hasMotor;
}
static inline s32 test_flag(u32 bit)
{
    return (lbl_80310B3C.words[bit>>5]&(1U<<(bit&31)))!=0;
}

/* [V] Diagnostic-only and constant-return bodies below are complete reference behavior. */
s32 statusMenuGetVmExplorationResult(void) { debugPrintf(statusMenuVmExplorationUnavailableMessage); return 0; }
u16 fn_80193F58(void) { return ((statusMenuHelperWork *)lbl_80306F88.vmResultsWidget->unk24)->unkBC->unk4->unk18; }
s32 fn_80193F78(void) { return 1; }
const u8 *statusMenuGetPlayerRankLabel(void) { return playerGetRankRecord(gameState.rankScore); }
char *statusMenuGetCompanionName(void) { return gameState.companionName; }
void inventoryToggleAndSortGroup(s32 group,s32 toggleOrder)
{
    if (toggleOrder!=0) statusMenuShipEquipmentSortState.sortOrder=!statusMenuShipEquipmentSortState.sortOrder;
    inventorySortGroup(group,statusMenuShipEquipmentSortState.sortOrder);
}
void statusMenuToggleItemSortOrder(s32 group) { statusMenuItemSortOrder=!statusMenuItemSortOrder; inventorySortGroup(group,statusMenuItemSortOrder); }
s32 shipGetCurrentMaxHp(void)
{
    void *ship=lbl_80306F88.ship; s8 crewRoster[22];
    shipCrewBuildActiveRoster(crewRoster); return shipCalcMaxHp(ship,crewRoster);
}
s32 statusMenuIsVmOptionAvailable(void) { debugPrintf(statusMenuVmOptionUnavailableMessage); debugPrintf(statusMenuVmOptionUnavailableMessage); return 0; }
/* NON_MATCHING: statusMenuIsRumbleOptionAvailable - hasMotor-result switch uses the opposite branch polarity and reversed constant-return blocks */
s32 statusMenuIsRumbleOptionAvailable(void)
{
    switch (statusMenuProbeRumbleMotor()) { default: return 0; case 1: return 1; }
}
s32 statusMenuIsInvertLookOptionAvailable(void) { return 1; }
s32 statusMenuIsSoundOptionAvailable(void) { return 1; }
void statusMenuSetVmOption(void) { if (lbl_80307638.optionChoice==0) FLAGS|=0x20; else FLAGS&=~0x20U; }
/* NON_MATCHING: statusMenuSetRumbleOption - cached flag/bit registers and timer-command store scheduling differ */
void statusMenuSetRumbleOption(void)
{
    if (lbl_80307638.optionChoice==0) {
        s32 rumbleEnabled; u32 flags;
        flags=FLAGS; rumbleEnabled=(flags>>4)&1;
        if (rumbleEnabled==0) {
            FLAGS=flags|0x10;
            if (lbl_80307628.rumbleMotorProbe!=0) lbl_80347140=0;
            if (lbl_8034713C!=0) padRumbleStop(lbl_80347140);
            lbl_8034713C=15;
            lbl_80347134[0]=1; lbl_80347134[1]=1; lbl_80347134[2]=7; lbl_80347134[3]=15; lbl_80347134[4]=0;
        }
    } else FLAGS&=~0x10U;
}
void statusMenuSetInvertLookOption(void) { if (lbl_80307638.optionChoice==0) FLAGS&=~8U; else FLAGS|=8; }
void statusMenuSetSoundOption(void) { lbl_80347144=lbl_80307638.optionChoice; }
void statusMenuApplySoundOption(void) { sndOutputMode(!lbl_80347144); OSSetSoundMode(!lbl_80347144); }
/* NON_MATCHING: statusMenuRefreshOptionSelections - cached option-word and boolean-extraction registers differ */
void statusMenuRefreshOptionSelections(void)
{
    u32 flags=FLAGS;
    lbl_80347148.fields.monoSound=lbl_80347144!=0;
    if ((flags>>3)&1) lbl_80347148.fields.invertLook=1; else lbl_80347148.fields.invertLook=0;
    if (flags&0x10) lbl_80347148.fields.rumbleDisabled=0; else lbl_80347148.fields.rumbleDisabled=1;
    if (flags&0x20) lbl_80347148.fields.vmOption=1; else lbl_80347148.fields.vmOption=0;
}
void statusMenuInitSoundOptionFromSystem(void)
{
    if (OSGetSoundMode()==1) { lbl_80347148.fields.monoSound=0; lbl_80347144=0; }
    else { lbl_80347148.fields.monoSound=1; lbl_80347144=1; }
}
s32 statusMenuGetOptionSelection(s8 index) { return lbl_80347148.values[index]; }

s32 statusMenuGetJournalResourceSlot(void) { s32 result=0; switch(MODE) { case 0: result=0; break; case 1: result=1; break; } return result; }
s32 statusMenuGetJournalListMenuId(void) { s32 result=16; switch(MODE) { case 0: result=16; break; case 1: result=16; break; } return result; }
s32 statusMenuGetJournalRowCount(void) { s32 result=6; switch(MODE) { case 0: result=6; break; case 1: result=8; break; } return result; }
s32 statusMenuGetJournalDetailWidgetId(void) { s32 result=142; switch(MODE) { case 0: result=142; break; case 1: result=144; break; } return result; }
s32 statusMenuGetJournalListWidgetId(void) { s32 result=141; switch(MODE) { case 0: result=141; break; case 1: result=143; break; } return result; }
s32 statusMenuGetJournalHeaderWidgetId(void) { s32 result=135; switch(MODE) { case 0: result=135; break; case 1: result=136; break; } return result; }
s32 statusMenuGetJournalKind(void) { return MODE; }
s32 statusMenuFormatJournalModelFileName(char *out,s32 index)
{
    switch (MODE) {
    case 0: return (s8)sprintf(out,statusMenuJournalModelFileFormat,index);
    case 1: return (s8)sprintf(out,statusMenuDiscoveryModelFileFormat,index);
    }
    return (s32)out;
}
/* ORIGINAL_BUG: statusMenuFormatSelectedJournalModelFileName - modes other than 0 and 1 return result without assigning it. */
/* NON_MATCHING: statusMenuFormatSelectedJournalModelFileName - inlined 88-entry lookup registers and not-found convergence layout differ */
s32 statusMenuFormatSelectedJournalModelFileName(char *out)
{
    statusMenuJournalSelectionView *journalMenu=((statusMenuJournalParentView *)lbl_8034710C->unk24)->menu;
    s32 index,key,result;
    switch (MODE) {
    case 0: result=(s8)sprintf(out,statusMenuJournalModelFileFormat,journalMenu->row+journalMenu->column*6); break;
    case 1:
        key=journalMenu->row+journalMenu->column*8; index=find_record(key);
        result=(s8)sprintf(out,statusMenuDiscoveryModelFileFormat,index); break;
    }
    return result;
}
/* NON_MATCHING: statusMenuIsJournalEntryUnlocked - inlined bit predicate and both independent 88-entry lookup registers differ */
s32 statusMenuIsJournalEntryUnlocked(s32 column,s32 row,s32 rowsPerColumn)
{
    s32 key; u32 bit;
    switch (MODE) {
    case 0:
        bit=lbl_802EBA00[row+column*rowsPerColumn].unlockFlag;
        switch (test_flag(bit)) { case 0: return 0; default: return 1; }
    case 1:
        key=row+column*rowsPerColumn;
        if (lbl_80310B3C.words[(u32)(find_record(key)+0xB54)>>5]&(1U<<((find_record(key)+0xB54)&31))) return 1; else return 0;
    }
    /* [V] Unsupported modes return the unchanged first argument. */
    return column;
}

#pragma dont_inline reset
