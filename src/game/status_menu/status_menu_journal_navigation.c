#include "game/status_menu/status_menu_journal_navigation.h"

extern statusMenuJournalTextEntry lbl_802EBA00[];
extern statusMenuDiscoveryDefinitionView lbl_802ED258[];
typedef struct statusMenuJournalKindView { u8 unk0[0x70C]; s32 journalKind; } statusMenuJournalKindView;
extern statusMenuJournalKindView lbl_80307638;
extern u32 lbl_80310B3C[];

#define FLAG(bit) ((lbl_80310B3C[(u32)(bit)>>5] & (1U<<((u32)(bit)&31)))!=0)

/* NON_MATCHING: statusMenuFindDiscoveryIndexByJournalOrder - pass 1: pointer search unrolling differs. */
s32 statusMenuFindDiscoveryIndexByJournalOrder(s32 journalOrder)
{
    statusMenuDiscoveryDefinitionView *discovery=lbl_802ED258;
    s32 recordIndex;
    for(recordIndex=0;recordIndex<88;recordIndex++,discovery++) if(journalOrder==discovery->journalOrder) return recordIndex;
    return 0;
}

/* NON_MATCHING: statusMenuHasMultipleUnlockedJournalEntries - Switch dispatch and repeated inlined lookup scheduling remain different. */
s32 statusMenuHasMultipleUnlockedJournalEntries(void)
{
    s32 journalKind=0,foundUnlockedEntry,entryIndex;
    switch(lbl_80307638.journalKind) {
    case 0:
        break;
    case 1:
        journalKind=1;
        break;
    }
    foundUnlockedEntry=0;
    switch(journalKind) {
    case 0:
        for(entryIndex=0;entryIndex<24;entryIndex++) {
            if(FLAG(lbl_802EBA00[entryIndex].unlockFlag)) {
                if(foundUnlockedEntry==1) return 1;
                foundUnlockedEntry=1;
            }
        }
        break;
    case 1:
        for(entryIndex=0;entryIndex<88;entryIndex++) {
            if(FLAG(statusMenuFindDiscoveryIndexByJournalOrder(entryIndex)+0xB54)) {
                if(foundUnlockedEntry==1) return 1;
                foundUnlockedEntry=1;
            }
        }
        break;
    }
    return 0;
}

/* NON_MATCHING: statusMenuStepUnlockedJournalEntry - pass 1: four bounded searches use structured loops instead of the original counter allocation. */
void statusMenuStepUnlockedJournalEntry(statusMenuJournalNavigation *selection)
{
    s32 rowsPerColumn=8,entryCount=88,currentDisplayIndex,displayIndex;
    if(selection->journalKind==0) rowsPerColumn=6;
    if(selection->journalKind==0) entryCount=24;
    selection->found=0;
    currentDisplayIndex=(u32)selection->row+(u32)selection->column*(u32)rowsPerColumn;
    if(selection->direction==-1) {
        for(displayIndex=(u32)currentDisplayIndex-1;displayIndex>=0;displayIndex--) {
            if(FLAG(lbl_802EBA00[displayIndex].unlockFlag)) {
                selection->found=1; selection->recordIndex=displayIndex; break;
            }
        }
        if(selection->found!=1) {
            for(displayIndex=entryCount-1;displayIndex>currentDisplayIndex;displayIndex--) {
                if(FLAG(lbl_802EBA00[displayIndex].unlockFlag)) {
                    selection->found=1; selection->recordIndex=displayIndex; break;
                }
            }
        }
    } else {
        for(displayIndex=(u32)currentDisplayIndex+1;displayIndex<entryCount;displayIndex=(u32)displayIndex+1) {
            if(FLAG(lbl_802EBA00[displayIndex].unlockFlag)) {
                selection->found=1; selection->recordIndex=displayIndex; break;
            }
        }
        if(selection->found!=1) {
            for(displayIndex=0;displayIndex<currentDisplayIndex;displayIndex++) {
                if(FLAG(lbl_802EBA00[displayIndex].unlockFlag)) {
                    selection->found=1; selection->recordIndex=displayIndex; break;
                }
            }
        }
    }
    /* rowsPerColumn is always 6 or 8: divw cannot divide by zero or overflow. */
    if(selection->found==1) {
        selection->column=selection->recordIndex/rowsPerColumn;
        selection->row=selection->recordIndex%rowsPerColumn;
    }
}

/* NON_MATCHING: statusMenuStepUnlockedDiscoveryEntry - pass 1: repeated permutation lookups are expressed as calls within structured searches. */
void statusMenuStepUnlockedDiscoveryEntry(statusMenuJournalNavigation *selection)
{
    s32 rowsPerColumn=8,entryCount=88,currentDisplayIndex,displayIndex;
    if(selection->journalKind==0) rowsPerColumn=6;
    if(selection->journalKind==0) entryCount=24;
    selection->found=0;
    currentDisplayIndex=(u32)selection->row+(u32)selection->column*(u32)rowsPerColumn;
    if(selection->direction==-1) {
        for(displayIndex=(u32)currentDisplayIndex-1;displayIndex>=0;displayIndex--) {
            if(FLAG(statusMenuFindDiscoveryIndexByJournalOrder(displayIndex)+0xB54)) {
                selection->found=1; selection->recordIndex=statusMenuFindDiscoveryIndexByJournalOrder(displayIndex); break;
            }
        }
        if(selection->found!=1) {
            for(displayIndex=entryCount-1;displayIndex>currentDisplayIndex;displayIndex--) {
                if(FLAG(statusMenuFindDiscoveryIndexByJournalOrder(displayIndex)+0xB54)) {
                    selection->found=1; selection->recordIndex=statusMenuFindDiscoveryIndexByJournalOrder(displayIndex); break;
                }
            }
        }
    } else {
        for(displayIndex=(u32)currentDisplayIndex+1;displayIndex<entryCount;displayIndex=(u32)displayIndex+1) {
            if(FLAG(statusMenuFindDiscoveryIndexByJournalOrder(displayIndex)+0xB54)) {
                selection->found=1; selection->recordIndex=statusMenuFindDiscoveryIndexByJournalOrder(displayIndex); break;
            }
        }
        if(selection->found!=1) {
            for(displayIndex=0;displayIndex<currentDisplayIndex;displayIndex++) {
                if(FLAG(statusMenuFindDiscoveryIndexByJournalOrder(displayIndex)+0xB54)) {
                    selection->found=1; selection->recordIndex=statusMenuFindDiscoveryIndexByJournalOrder(displayIndex); break;
                }
            }
        }
    }
    /* The original converts displayIndex, not the mapped recordIndex. */
    if(selection->found==1) {
        selection->column=displayIndex/rowsPerColumn;
        selection->row=displayIndex%rowsPerColumn;
    }
}
