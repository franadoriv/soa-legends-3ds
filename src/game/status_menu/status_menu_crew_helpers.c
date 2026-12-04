#include "game/status_menu/status_menu_crew_helpers.h"
#include "game/system/mll_and_crew_flags.h"
#include "game/system/game_state.h"

#pragma dont_inline on

extern StatusMenuState lbl_80307638[22];
extern StatusMenuGameModeView lbl_80310A1C;
extern UnkTask *lbl_8034710C;
extern u32 lbl_80310B3C[];
extern statusMenuCrewRoleLabel lbl_802E98A0[];
extern statusMenuCrewDefinitionView lbl_802D8E64[];
extern s32 lbl_802F7298[];
extern s32 shipCrewGetModifierValue(s32,s32);
extern void shipRecalcStats(void),menuBuildEquipmentItemList(StatusMenuListQuery *);


/* ORIGINAL_BUG: statusMenuGetSelectedJournalIndex - modes other than 0 and 1 use journalMenu and entriesPerPage without assigning them. */
s32 statusMenuGetSelectedJournalIndex(void)
{
    StatusMenuState *journalMenu;
    s32 entriesPerPage;
    switch(lbl_80307638[15].unk4) {
    case 0: journalMenu=&lbl_80307638[16]; entriesPerPage=6; break;
    case 1: entriesPerPage=8; journalMenu=&lbl_80307638[16]; break;
    }
    return (u32)journalMenu->unk4+(u32)journalMenu->unk44*(u32)entriesPerPage;
}

s32 statusMenuGetCrewModifierValue(s32 crewId,s32 modifierKind) { return shipCrewGetModifierValue(crewId,modifierKind); }

s32 statusMenuGetReserveCrewInPair(s32 pairIndex)
{
    u32 firstCrewId=(u32)pairIndex*2;
    if(shipCrewIsRecruited((s8)firstCrewId)==0) return -1;
    if(shipCrewIsRecruited((s8)(firstCrewId+1))==0) return -1;
    if(shipCrewIsActive((s8)firstCrewId)==0) return firstCrewId;
    return firstCrewId+1;
}

/* NON_MATCHING: statusMenuGetPrimaryCrewInPair - pass 1: conditional result register allocation differs. */
s32 statusMenuGetPrimaryCrewInPair(s32 pairIndex)
{
    u32 firstCrewId=(u32)pairIndex*2;
    s32 crewId;
    if(shipCrewIsRecruited((s8)firstCrewId)==0) {
        crewId=-1;
        if(shipCrewIsRecruited((s8)(firstCrewId+1))!=0) return firstCrewId+1;
        return crewId;
    }
    if(shipCrewIsRecruited((s8)(firstCrewId+1))==0) return firstCrewId;
    crewId=firstCrewId;
    if(shipCrewIsActive((s8)firstCrewId)==0) crewId=firstCrewId+1;
    return crewId;
}

/* NON_MATCHING: statusMenuIsCrewActive - pass 1: epilogue load scheduling differs. */
s32 statusMenuIsCrewActive(s32 crewId)
{
    s32 crewIndex=0;
    do {
        if(shipCrewIsRecruited((s8)crewIndex)==1) shipCrewIsActive((s8)crewIndex);
        crewIndex++;
    } while(crewIndex<22);
    return shipCrewIsActive((s8)crewId)==1;
}

/* NON_MATCHING: statusMenuFillCrewSelectionStates - pass 1: loop value register allocation differs. */
void statusMenuFillCrewSelectionStates(s8 *selectionStates)
{
    s32 crewIndex=0;
    s8 selectionState;
    do {
        if(shipCrewIsRecruited((s8)crewIndex)==1) {
            if(shipCrewIsActive((s8)crewIndex)==1) selectionState=1;
            else selectionState=0;
        } else selectionState=-1;
        crewIndex++;
        *selectionStates=selectionState;
        selectionStates++;
    } while(crewIndex<22);
}

statusMenuCrewRoleLabel *statusMenuGetCrewRoleLabel(s32 roleIndex) { return &lbl_802E98A0[(s8)roleIndex]; }

s32 statusMenuGetCrewRole(s32 crewId)
{
    u8 roleIndex=(u8)lbl_802D8E64[(s8)crewId].roleIndex;
    return (s8)roleIndex;
}

s32 statusMenuGetCrewHelpText(s32 crewId) { return lbl_802F7298[(s8)crewId]; }

statusMenuCrewDefinitionView *statusMenuGetCrewDefinition(s32 crewId) { return &lbl_802D8E64[(s8)crewId]; }

void statusMenuSetCrewGridEntry(statusMenuCrewGridRow *crewGrid,u32 row,u32 column,s32 crewId)
{
    crewGrid[row].cells[column]=crewId;
}

u32 statusMenuCrewGridHasEntry(statusMenuCrewGridRow *crewGrid,u32 row,u32 column)
{
    u32 crewId=crewGrid[row].cells[column];
    return ((0xFFFFFFFFU-crewId)|(crewId+1U))>>31;
}

s32 statusMenuIsDiscoveryListEnabled(void) { return 1; }

s32 statusMenuIsJournalListEnabled(void) { return 1; }

s32 statusMenuIsExtrasBackEnabled(void) { return 1; }

s32 statusMenuIsExtrasMenuEnabled(void) { return 1; }

s32 statusMenuIsOptionsMenuEnabled(void) { return 1; }

/* NON_MATCHING: statusMenuCountViewedWantedPosters - pass 1: structured eight-bit count has different unrolling. */
s32 statusMenuCountViewedWantedPosters(void)
{
    s32 viewedCount=0;
    u32 posterIndex;
    for(posterIndex=0;posterIndex<8;posterIndex++) {
        u32 viewedFlag=posterIndex+0xAC8;
        if(lbl_80310B3C[viewedFlag>>5]&(1U<<(viewedFlag&31))) viewedCount++;
    }
    return viewedCount;
}

s32 statusMenuIsCrewMenuEnabled(void)
{
    s32 crewIndex=0,enabled;
    for(;crewIndex<22;crewIndex++) if(shipCrewIsRecruited((s8)crewIndex)==1) break;
    if(crewIndex==22) return 0;
    switch(lbl_80310A1C.unk6) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 7: case 12:
        enabled=0; break;
    default:
        if(gameState.party[0]!=0) enabled=0;
        else enabled=1;
        break;
    }
    return enabled==1;
}

s32 statusMenuIsJournalMenuEnabled(void) { return 1; }
