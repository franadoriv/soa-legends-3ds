#include "game/shop/wshop_discovery_wanted.h"
#include "game/system/game_state.h"

#pragma dont_inline off

typedef WshopMenuWork Work;
typedef WshopMenuChild Child;
typedef WshopMenuAnimation Animation;
typedef wshopDiscoveryEntryView Entry;
typedef wshopWantedSpriteView Sprite;

const wshopWantedPosterLayoutData wshopWantedPosterLayout={
    {{0,0,0,0,1,0,0,0,1,0,0,0,0,0,1}},
    {{0,3,4,11,12,13}},{{2,5,10,14}}
};
const char wshopWantedPosterPathFormat[]="/field/wanted%02d";
mldContainer *wshopWantedPosterTexture;
s16 wshopWantedDetailsOffsetX,wshopWantedPosterOffsetX;

extern wshopWantedProgressView lbl_80310A1C;
extern u32 lbl_80310B3C[854];
extern u16 lbl_803473BC;
extern u8 lbl_803473BE;
extern s32 lbl_803475D8;
extern WshopInputView *lbl_80311A60[6];
extern const wshopDiscoveryTierView lbl_802ED258[];
extern const wshopDiscoveryRewardTextView lbl_802ED218[];
extern const wshopDiscoveryInfoTextView lbl_802EE040[];
extern void *lbl_803471A8;
extern mldContainer *lbl_803471B4;
extern const char wshopWantedPosterTextureSuffixA[6],wshopWantedPosterTextureSuffixB[6];
extern Child *wshopCreateHelpPanel(UnkTask *,f32),*wshopCreateBountyDetailsPanel(UnkTask *,f32);
extern Child *wshopCreateSpecialEntryList(UnkTask *,s32),*wshopCreateBountyList(UnkTask *,s32),*wshopCreateTransactionTotalsPanel(UnkTask *,s32),*wshopCreateEntryStatusBanner(UnkTask *);
extern Child *wshopCreatePurchaseResultNamePanel(UnkTask *),*wshopCreatePurchaseResultBackdrop(UnkTask *);
extern void menuAnimSetMoveTarget(Animation *,u16,s32,f32,f32),menuAnimSetMoveTargetX(Animation *,u16,s32,f32);
extern void menuAnimSetMoveTargetY(Animation *,u16,s32,f32),animSetStateAndDelay(Animation *,u16,u16);
extern s32 menuAnimIsActive(Animation *);
extern void finishAllChildAnimations(UnkTask *),menuDestroyChildAtIndex(UnkTask *,u16);
extern void *fn_801E1A74(s32,u32);
extern void memFree(void *);
extern s32 wshopAppendUnreportedDiscoveries(UnkTask *,Entry *,s32,s32);
extern void wshopBuildDiscoveryInfoList(UnkTask *,u8);
extern u32 wshopGetDiscoveryTransactionAmount(u16,u16);
extern void wshopSetHelpText(const u8 *),payoutPendingCurrencyStep(UnkTask *),wshopDrawHelpContinueArrow(Child *);
extern u32 sndPlaySequence(s32,s32,s32);
extern void texListRelease(mldFileTextureList *,s32),texLoadTexList(mldFileTextureList *);
extern void wshopReleaseWantedResources(void),wshopLoadWantedResources(void);
extern s32 sprintf(char *,const char *,...);
extern char *strcat(char *,const char *);
extern Sprite *spriteImageArchiveGetImage(void *,s32);
extern void spriteDrawImageQuadsFineDepthDefaultTexture(Sprite *,s32,s32,s32,f32,f32,f32,f32);
extern void spriteDrawImageTilesWithState(Sprite *,s32,s32,mldFileTextureList *,f32,f32,f32,f32,f32,f32);
extern void wshopDrawBountyStatusText(s32,s32,s32),wshopDrawBountyNameAndReward(s32,s32,s32,s32,s32);
extern void drawTextureRect(s32,s32,s32,s32,mldFileTextureList *,s32,f32,f32);

#define W ((Work *)task->unk24)
#define INVENTORY (((wshopDiscoveryMenuTaskView *)task)->fields.discoveryList)
#define CHILD(index) (W->children[index])
#define ANIM(index) (CHILD(index)->primaryAnimation)
#define BUTTONS (lbl_80311A60[0]->unk8)
#define INPUT(key) inputGetButtonPressWithRepeat(0,key)
#define CURRENT(child) (&INVENTORY->entries[(u8)(child)->grid->pageOrElementIndex*6+(u8)(child)->grid->selectedRow])
#define VISIBLE(index,value) (CHILD(index)->panelState->hidden=(value))
#define COMMAND(index,command,delay) animSetStateAndDelay(ANIM(index),command,delay)
#define SLIDE(index,x,mode,delay) do { menuAnimSetMoveTargetX(ANIM(index),6,mode,x); COMMAND(index,15,delay); } while(0)
#define SLIDE_Y(index,y,mode,delay) do { menuAnimSetMoveTargetY(ANIM(index),6,mode,y); COMMAND(index,15,delay); } while(0)
#define SLIDE_XY(index,x,y,mode,delay) do { menuAnimSetMoveTarget(ANIM(index),6,mode,x,y); COMMAND(index,15,delay); } while(0)
#define BROWSE_CURSOR() (CHILD(8)->cursor->state=(INVENTORY->pageCount>1))
static inline s32 bit_value(u32 index)
{
    return (lbl_80310B3C[index>>5]&(1U<<(index&31)))!=0;
}
static inline s8 rank_for(s16 discoveryIndex,u8 progress)
{
    if(discoveryIndex==-1 || progress>=24) return -1;
    if(progress>=lbl_802ED258[discoveryIndex].tier2ProgressThreshold) return 2;
    if(progress>=lbl_802ED258[discoveryIndex].tier1ProgressThreshold) return 1;
    return 0;
}
#define BIT(index) bit_value((u32)(index))
#define SET_BIT(index) (lbl_80310B3C[(u32)(index)>>5]|=1U<<((u32)(index)&31))
#define RANK(discoveryIndex,progress) rank_for((s16)(discoveryIndex),(u8)(progress))
#define REWARD_TEXT(discoveryIndex) ((s16)(discoveryIndex)==-1 || BIT((s16)(discoveryIndex)+0xC62) ? 0 : \
    (BIT((s16)(discoveryIndex)+0xBAE) ? lbl_802ED218[lbl_803473BC].knownDiscoveryText : \
    (RANK(discoveryIndex,lbl_803473BE)==0 ? lbl_802ED218[lbl_803473BC].unavailableDiscoveryText : \
    ((RANK(discoveryIndex,lbl_803473BE)==1 || RANK(discoveryIndex,lbl_803473BE)==2) ? lbl_802ED218[lbl_803473BC].availableDiscoveryText : 0))))
#define BUY_TEXT(discoveryIndex) ((s16)(discoveryIndex)==-1 ? 0 : \
    (BIT((s16)(discoveryIndex)+0xC62) ? lbl_802EE040[(s16)(discoveryIndex)].knownInfoText : \
    (!BIT((s16)(discoveryIndex)+0xC08) ? 0 : (RANK(discoveryIndex,lbl_803473BE)==2 ? lbl_802EE040[(s16)(discoveryIndex)].knownInfoText : \
    (RANK(discoveryIndex,lbl_803473BE)==1 ? lbl_802EE040[(s16)(discoveryIndex)].tier1InfoText : 0)))))
#define BANNER_KIND(discoveryIndex) ((s16)(discoveryIndex)==-1 ? -1 : (BIT((s16)(discoveryIndex)+0xBAE) ? 1 : (BIT((s16)(discoveryIndex)+0xC62) ? 0 : -1)))
#define UPDATE_BANNER(discoveryIndex) do { \
    Child *card=CHILD(16); Animation *animation=card->primaryAnimation; s8 kind; \
    if(animation->x==-8.0f) { \
        kind=BANNER_KIND(discoveryIndex); \
        if(kind==-1) { menuAnimSetMoveTargetX(animation,3,-1,-260.0f); animSetStateAndDelay(card->primaryAnimation,15,0); } \
        else animation->unk56=kind; \
    } else { \
        kind=BANNER_KIND(discoveryIndex); \
        if(kind!=-1) { animation->unk56=kind; menuAnimSetMoveTargetX(card->primaryAnimation,3,-1,-8.0f); animSetStateAndDelay(card->primaryAnimation,15,0); } \
    } \
} while(0)
#define MAKE_REWARD_LIST() do { \
    Entry *sortedEntries=fn_801E1A74(1,90*sizeof(Entry)); Entry *entryCursor=sortedEntries; s32 entryCount,entryIndex; \
    s16 emptyDiscoveryIndex=-1; s8 emptyInfoTier=-1,disabled=0; u16 journalOrder=0; \
    for(entryIndex=0;entryIndex<90;entryIndex++,entryCursor++) { \
        INVENTORY->entries[entryIndex].discoveryIndex=emptyDiscoveryIndex; entryCursor->discoveryIndex=emptyDiscoveryIndex; \
        INVENTORY->entries[entryIndex].infoTier=emptyInfoTier; entryCursor->infoTier=emptyInfoTier; \
        INVENTORY->entries[entryIndex].disabled=disabled; entryCursor->disabled=disabled; \
        INVENTORY->entries[entryIndex].journalOrder=journalOrder; entryCursor->journalOrder=journalOrder; \
    } \
    entryCount=wshopAppendUnreportedDiscoveries(task,sortedEntries,0,0); INVENTORY->entryCount=entryCount; \
    INVENTORY->pageCount=entryCount/6+(entryCount%6!=0); memFree(sortedEntries); \
} while(0)
/* The scan bound follows the changing column, including its 16-bit wrap. */
#define SCAN_BACK() do { \
    for(entryIndex=0;entryIndex<6-grid->grid->selectedRow;entryIndex++) { \
        if(CURRENT(grid)->discoveryIndex!=-1) break; grid->grid->selectedRow--; \
    } \
} while(0)
#define NAVIGATE(reward) do { \
    if(INPUT(4)) { \
        if((reward) && INVENTORY->entryCount==0) goto finish; \
        if(grid->grid->selectedRow==0) { grid->grid->selectedRow=5; SCAN_BACK(); } else grid->grid->selectedRow--; \
    } else if(INPUT(5)) { \
        if((reward) && INVENTORY->entryCount==0) goto finish; \
        grid->grid->selectedRow++; if(grid->grid->selectedRow==6) grid->grid->selectedRow=0; \
        if(CURRENT(grid)->discoveryIndex==-1) grid->grid->selectedRow=0; \
    } else if(INPUT(6)) { \
        if((reward) ? INVENTORY->entryCount==0 : INVENTORY->entryCount<=6) goto finish; \
        pageBefore=(reward)?previousPage:grid->grid->pageOrElementIndex; \
        if(grid->grid->pageOrElementIndex==0) grid->grid->pageOrElementIndex=INVENTORY->pageCount; grid->grid->pageOrElementIndex--; \
        if(pageBefore!=grid->grid->pageOrElementIndex) CHILD(8)->cursor->pulseAngle=0; \
        if(CURRENT(grid)->discoveryIndex==-1) { SCAN_BACK(); } \
    } else if(INPUT(7)) { \
        if((reward) ? INVENTORY->entryCount==0 : INVENTORY->entryCount<=6) goto finish; \
        pageBefore=(reward)?previousPage:grid->grid->pageOrElementIndex; \
        grid->grid->pageOrElementIndex++; if(grid->grid->pageOrElementIndex==INVENTORY->pageCount) grid->grid->pageOrElementIndex=0; \
        if(pageBefore!=grid->grid->pageOrElementIndex) CHILD(8)->cursor->pulseAngle=0; \
        if(CURRENT(grid)->discoveryIndex==-1) { SCAN_BACK(); } \
    } else goto finish; \
    wshopUpdateListCursorPosition(grid); \
} while(0)
#define CLOSE_BASE(state) do { \
    W->submenuState=state; SLIDE_XY(7,640.0f,480.0f,5,0); SLIDE(8,648.0f,-1,0); SLIDE(16,-260.0f,-1,6); \
} while(0)
#define RELEASE_BASE() do { menuDestroyChildAtIndex(task,7); menuDestroyChildAtIndex(task,8); menuDestroyChildAtIndex(task,2); menuDestroyChildAtIndex(task,16); } while(0)

/* NON_MATCHING: wshopReportDiscoveryUpdate - record-loop unrolling, navigation registers, and description branches differ */
void wshopReportDiscoveryUpdate(UnkTask *task)
{
    Child *grid;
    Entry *entry;
    u16 previousPage,previousRow,pageBefore;
    s32 entryIndex;
    if(lbl_803475D8!=0) W->submenuState=10;
    switch(W->submenuState) {
    case 0:
        W->unk36=0; VISIBLE(3,1); VISIBLE(5,1);
        CHILD(7)=wshopCreateHelpPanel(task,-4450.0f); CHILD(8)=wshopCreateSpecialEntryList(task,1);
        CHILD(2)=wshopCreateTransactionTotalsPanel(task,1); CHILD(16)=wshopCreateEntryStatusBanner(task);
        MAKE_REWARD_LIST(); BROWSE_CURSOR();
        SLIDE_XY(7,24.0f,384.0f,4,0); SLIDE(8,240.0f,-1,2);
        W->submenuState=1; break;
    case 1:
        if(menuAnimIsActive(ANIM(7))!=0 || menuAnimIsActive(ANIM(8))!=0) {
            if(!(BUTTONS&0x100)) break; finishAllChildAnimations(task);
        }
        W->submenuState=2; break;
    case 2:
        grid=CHILD(8); previousPage=grid->grid->pageOrElementIndex; previousRow=grid->grid->selectedRow;
        if(BUTTONS&0x200) {
exit_requested:
            CLOSE_BASE(9); break;
        }
        if(BUTTONS&0x100) {
            if(INVENTORY->entryCount==0) goto exit_requested;
            entry=CURRENT(grid); W->pendingMoney=wshopGetDiscoveryTransactionAmount((u16)entry->discoveryIndex,1);
            W->resultingMoney=((u32)gameState.money)+W->pendingMoney;
            /* The preview limit differs from the payout helper. */
            if(W->resultingMoney>=99999999U) W->resultingMoney=999999999U;
            W->selectedItemOrEntryId=entry->discoveryIndex; wshopSetMoneyTransferStep(task); VISIBLE(2,0);
            SLIDE(2,-8.0f,4,1); W->submenuState=3; wshopReplaceSound(2);
            CHILD(8)->cursor->state=0; break;
        }
        NAVIGATE(1);
        if(previousPage!=grid->grid->pageOrElementIndex || previousRow!=grid->grid->selectedRow) wshopPlaySound(4);
        break;
    case 3:
        if(menuAnimIsActive(ANIM(2))==0) W->submenuState=7;
        else if(BUTTONS&0x100) { finishAllChildAnimations(task); W->submenuState=7; }
        break;
    case 7:
        if(BUTTONS&0x100) {
            W->submenuState=5; wshopPlaySound(2); wshopReplaceSound(25);
            wshopSetHelpText(REWARD_TEXT((s16)W->selectedItemOrEntryId));
        } else if(BUTTONS&0x200) { SLIDE(2,-240.0f,5,0); W->submenuState=4; }
        break;
    case 4:
        if(menuAnimIsActive(ANIM(2))==0) { W->submenuState=2; BROWSE_CURSOR(); }
        else if(BUTTONS&0x200) { finishAllChildAnimations(task); W->submenuState=2; BROWSE_CURSOR(); }
        break;
    case 5:
        payoutPendingCurrencyStep(task);
        if(W->pendingMoney==0) { W->submenuState=6; wshopReplaceSound(24); }
        break;
    case 6:
        if(BUTTONS&0x100) {
            SLIDE(2,-240.0f,4,0);
            SET_BIT(CURRENT(CHILD(8))->discoveryIndex+0xC62);
            MAKE_REWARD_LIST(); BROWSE_CURSOR();
            grid=CHILD(8);
            if(CURRENT(grid)->discoveryIndex==-1) {
                if(grid->grid->selectedRow==0) {
                    if(grid->grid->pageOrElementIndex!=0) grid->grid->pageOrElementIndex--;
                } else grid->grid->selectedRow--;
            }
            wshopUpdateListCursorPosition(CHILD(8)); W->moneyTransferStep=0; W->submenuState=8; wshopSetHelpText(0);
        }
        wshopDrawHelpContinueArrow(CHILD(7)); break;
    case 8: W->submenuState=2; break;
    case 9:
        if(BUTTONS&0x200) { finishAllChildAnimations(task); W->submenuState=10; }
        else if(menuAnimIsActive(ANIM(7))==0) W->submenuState=10;
        break;
    case 10:
        RELEASE_BASE(); VISIBLE(3,0); VISIBLE(5,0); task->unk19[0]=5; break;
    }
finish:
    return;
}

/* NON_MATCHING: wshopBuyDiscoveryInfoUpdate - inlined progress/bit queries and shared description/banner paths differ */
void wshopBuyDiscoveryInfoUpdate(UnkTask *task)
{
    Child *grid;
    Entry *entry;
    u16 previousPage,pageBefore,purchasedDiscoveryIndex;
    s16 discoveryIndex;
    u8 progress;
    s32 entryIndex;
    if(lbl_803475D8!=0) W->submenuState=12;
    switch(W->submenuState) {
    case 0:
        W->unk36=0; wshopBuildDiscoveryInfoList(task,W->unk36);
        VISIBLE(4,1); VISIBLE(5,1);
        CHILD(7)=wshopCreateHelpPanel(task,-4450.0f); CHILD(8)=wshopCreateSpecialEntryList(task,0);
        CHILD(2)=wshopCreateTransactionTotalsPanel(task,0); CHILD(16)=wshopCreateEntryStatusBanner(task);
        if(INVENTORY->entryCount>=7) CHILD(8)->cursor->state=1;
        VISIBLE(2,1); SLIDE_XY(7,24.0f,384.0f,4,0); SLIDE(8,240.0f,-1,2);
        W->submenuState=1; break;
    case 1:
        if(menuAnimIsActive(ANIM(7))!=0 || menuAnimIsActive(ANIM(8))!=0) {
            if(!(BUTTONS&0x100)) break; finishAllChildAnimations(task);
        }
        W->submenuState=2;
        discoveryIndex=CURRENT(CHILD(8))->discoveryIndex;
        wshopSetHelpText(BUY_TEXT(discoveryIndex)); UPDATE_BANNER(discoveryIndex); break;
    case 2:
        grid=CHILD(8);
        if(INVENTORY->entryCount==0) {
            if(BUTTONS&0x300) goto exit_requested;
            break;
        }
        if(BUTTONS&0x200) {
exit_requested:
            CLOSE_BASE(11); break;
        }
        if(BUTTONS&0x100) {
            entry=CURRENT(grid);
            if(entry->disabled!=0) { wshopReplaceSound(3); break; }
            W->pendingMoney=wshopGetDiscoveryTransactionAmount((u16)entry->discoveryIndex,0);
            if(W->pendingMoney==0) { wshopReplaceSound(3); break; }
            W->resultingMoney=((u32)gameState.money)-W->pendingMoney;
            W->selectedItemOrEntryId=entry->discoveryIndex; wshopSetMoneyTransferStep(task); VISIBLE(2,0);
            SLIDE(2,-8.0f,4,1); W->submenuState=3; wshopReplaceSound(2);
            CHILD(8)->cursor->state=0; break;
        }
        NAVIGATE(0);
        discoveryIndex=CURRENT(grid)->discoveryIndex;
        wshopSetHelpText(BUY_TEXT(discoveryIndex)); UPDATE_BANNER(discoveryIndex); wshopPlaySound(4); break;
    case 3:
        if(menuAnimIsActive(ANIM(2))==0) W->submenuState=4;
        else if(BUTTONS&0x100) { finishAllChildAnimations(task); W->submenuState=4; }
        break;
    case 4:
        if(BUTTONS&0x100) {
            W->submenuState=6; wshopPlaySound(2); wshopReplaceSound(25);
        } else if(BUTTONS&0x200) { SLIDE(2,-240.0f,5,0); W->submenuState=5; }
        break;
    case 5:
        if(menuAnimIsActive(ANIM(2))==0) {
            VISIBLE(2,1); W->submenuState=2;
            if(INVENTORY->entryCount>=7) CHILD(8)->cursor->state=1;
        } else if(BUTTONS&0x200) {
            finishAllChildAnimations(task); VISIBLE(2,1); W->submenuState=2;
            if(INVENTORY->entryCount>=7) CHILD(8)->cursor->state=1;
        }
        break;
    case 6:
        if(BUTTONS&0x100) {
            gameState.money-=W->pendingMoney; W->pendingMoney=0;
        } else if(W->pendingMoney<=W->moneyTransferStep) {
            gameState.money-=W->pendingMoney; W->pendingMoney=0;
        } else {
            W->pendingMoney-=W->moneyTransferStep; gameState.money-=W->moneyTransferStep;
        }
        if(W->pendingMoney!=0) break;
        W->submenuState=7; wshopReplaceSound(24);
        purchasedDiscoveryIndex=W->selectedItemOrEntryId; progress=lbl_803473BE;
        SET_BIT((u32)purchasedDiscoveryIndex+0xC08);
        if(RANK(purchasedDiscoveryIndex,progress)==1) SET_BIT((u32)purchasedDiscoveryIndex+0x8A2);
        wshopBuildDiscoveryInfoList(task,W->unk36);
        discoveryIndex=CURRENT(CHILD(8))->discoveryIndex;
        UPDATE_BANNER(discoveryIndex);
        SLIDE(8,648.0f,-1,0); SLIDE(2,-240.0f,4,0); SLIDE(0,-260.0f,4,0);
        CHILD(14)=wshopCreatePurchaseResultNamePanel(task); SLIDE(14,-8.0f,-1,0);
        CHILD(15)=wshopCreatePurchaseResultBackdrop(task); SLIDE(15,320.0f,-1,2);
        wshopSetHelpText(BUY_TEXT(discoveryIndex)); break;
    case 7:
        if(menuAnimIsActive(ANIM(15))!=0 && !(BUTTONS&0x100)) break;
        finishAllChildAnimations(task); W->submenuState=8; VISIBLE(2,1); break;
    case 8:
        if(BUTTONS&0x100) {
            SLIDE(8,240.0f,-1,0); SLIDE(0,-8.0f,5,0);
            menuAnimSetMoveTargetX(ANIM(14),6,-1,-348.0f); COMMAND(14,5,2);
            SLIDE(15,640.0f,-1,0); W->submenuState=10;
        }
        wshopDrawHelpContinueArrow(CHILD(7)); break;
    case 9: break;
    case 10:
        if(menuAnimIsActive(ANIM(15))!=0) {
            if(!(BUTTONS&0x100)) break; finishAllChildAnimations(task);
        }
        menuDestroyChildAtIndex(task,14); menuDestroyChildAtIndex(task,15); W->submenuState=2;
        if(INVENTORY->entryCount>=7) CHILD(8)->cursor->state=1;
        discoveryIndex=CURRENT(CHILD(8))->discoveryIndex;
        wshopSetHelpText(BUY_TEXT(discoveryIndex)); UPDATE_BANNER(discoveryIndex); break;
    case 11:
        if(BUTTONS&0x200) { finishAllChildAnimations(task); W->submenuState=12; }
        else if(menuAnimIsActive(ANIM(7))==0) W->submenuState=12;
        break;
    case 12:
        RELEASE_BASE(); VISIBLE(4,0); VISIBLE(5,0); task->unk19[0]=5; break;
    }
finish:
    return;
}

#define RELEASE_WANTED() do { \
    texListRelease(wshopWantedPosterTexture->records->textures,1); memFree(wshopWantedPosterTexture); wshopWantedPosterTexture=0; \
} while(0)
#define LOAD_WANTED() do { \
    sprintf(posterPath,wshopWantedPosterPathFormat,W->quantityOrEntryIndex+1); \
    if(lbl_80310A1C.bountyStatuses[W->quantityOrEntryIndex]<3) strcat(posterPath,wshopWantedPosterTextureSuffixA); else strcat(posterPath,wshopWantedPosterTextureSuffixB); \
    wshopWantedPosterTexture=mldLoadFile(posterPath); texLoadTexList(wshopWantedPosterTexture->records->textures); \
} while(0)
#define DRAW_WANTED(count) wshopDrawWantedPoster(wshopWantedPosterOffsetX,wshopWantedDetailsOffsetX,W->quantityOrEntryIndex,count,1.0f)

/* NON_MATCHING: wshopWantedPosterBrowseUpdate - selected-index load scheduling and signed sliding-coordinate registers differ after permuter and manual probes */
void wshopWantedPosterBrowseUpdate(UnkTask *task)
{
    char posterPath[32];
    s32 availablePosterCount,bountyIndex;
    WshopInputView *input;
    s16 selectedBountyIndex;
    u32 buttons;
    if(lbl_803475D8!=0) W->submenuState=10;
    availablePosterCount=0;
    for(bountyIndex=0;bountyIndex<8;bountyIndex++) if(lbl_80310A1C.bountyStatuses[bountyIndex]!=0) availablePosterCount++;
    selectedBountyIndex=W->quantityOrEntryIndex;
    switch(W->submenuState) {
    case 0:
        W->unk36=0; W->submenuState=1; wshopWantedPosterOffsetX=640; wshopWantedDetailsOffsetX=-640;
        sndPlaySequence(2,1,4); break;
    case 1:
        DRAW_WANTED(0);
        wshopWantedPosterOffsetX-=96; wshopWantedDetailsOffsetX+=96;
        if(wshopWantedPosterOffsetX<=0) wshopWantedPosterOffsetX=0;
        if(wshopWantedDetailsOffsetX>=0) wshopWantedDetailsOffsetX=0;
        if(wshopWantedPosterOffsetX==0 && wshopWantedDetailsOffsetX==0) W->submenuState=2;
        break;
    case 2:
        wshopDrawWantedPoster(0,0,selectedBountyIndex,availablePosterCount,1.0f);
        input=lbl_80311A60[0];
        SET_BIT(W->quantityOrEntryIndex+0xAC8);
        buttons=input->unk8;
        if((buttons&0x40) && availablePosterCount>1) {
            W->submenuState=3; wshopWantedPosterOffsetX=0; sndPlaySequence(2,1,4);
        } else if((buttons&0x20) && availablePosterCount>1) {
            W->submenuState=4; wshopWantedPosterOffsetX=0; sndPlaySequence(2,1,4);
        } else if(buttons&0x200) { W->submenuState=9; sndPlaySequence(2,1,4); }
        break;
    case 9:
        DRAW_WANTED(0);
        wshopWantedPosterOffsetX+=96; wshopWantedDetailsOffsetX-=96;
        if(wshopWantedPosterOffsetX>=640) wshopWantedPosterOffsetX=640;
        if(wshopWantedDetailsOffsetX<=-640) wshopWantedDetailsOffsetX=-640;
        if(wshopWantedPosterOffsetX==640 && wshopWantedDetailsOffsetX==-640) W->submenuState=10;
        break;
    case 10:
        task->unk19[0]=10; W->submenuState=0; SLIDE(0,-8.0f,4,0); SLIDE_Y(5,100.0f,-1,1);
        RELEASE_WANTED(); wshopReleaseWantedResources(); break;
    case 3:
        wshopWantedPosterOffsetX+=96; wshopWantedDetailsOffsetX-=96;
        DRAW_WANTED(0);
        if(wshopWantedDetailsOffsetX<=-640) wshopWantedDetailsOffsetX=-640;
        if(wshopWantedPosterOffsetX<736) break;
        wshopWantedPosterOffsetX=640;
        do { W->quantityOrEntryIndex--; if(W->quantityOrEntryIndex<0) W->quantityOrEntryIndex=7; } while(lbl_80310A1C.bountyStatuses[W->quantityOrEntryIndex]==0);
        W->submenuState=5; break;
    case 4:
        wshopWantedPosterOffsetX+=96; wshopWantedDetailsOffsetX-=96;
        DRAW_WANTED(0);
        if(wshopWantedDetailsOffsetX<=-640) wshopWantedDetailsOffsetX=-640;
        if(wshopWantedPosterOffsetX<736) break;
        wshopWantedPosterOffsetX=640;
        do { W->quantityOrEntryIndex++; if(W->quantityOrEntryIndex>7) W->quantityOrEntryIndex=0; } while(lbl_80310A1C.bountyStatuses[W->quantityOrEntryIndex]==0);
        W->submenuState=5; break;
    case 5:
        RELEASE_WANTED(); LOAD_WANTED();
        wshopWantedPosterOffsetX=640; W->submenuState=6; sndPlaySequence(2,1,4);
    case 6:
        DRAW_WANTED(0);
        wshopWantedDetailsOffsetX+=96; wshopWantedPosterOffsetX-=96;
        if(wshopWantedDetailsOffsetX>=0) wshopWantedDetailsOffsetX=0;
        if(wshopWantedPosterOffsetX<=0) { wshopWantedPosterOffsetX=0; W->submenuState=2; }
        break;
    case 7: case 8: break;

    }
}

__declspec(section ".sdata2") const char wshopWantedPosterTextureSuffixA[]="a.mld";
__declspec(section ".sdata2") const char wshopWantedPosterTextureSuffixB[]="b.mld";

/* NON_MATCHING: wshopDrawWantedPoster - local table/coordinate registers and shared visibility branches differ */
void wshopDrawWantedPoster(s32 posterOffsetX,s32 detailsOffsetX,s32 bountyIndex,s32 availablePosterCount,f32 alpha)
{
    wshopWantedSpriteKinds flags=wshopWantedPosterLayout.flags;
    wshopWantedPosterSpriteIds top=wshopWantedPosterLayout.top;
    wshopWantedDetailsSpriteIds bottom=wshopWantedPosterLayout.bottom;
    f32 savedTextPriority,depth=-2.0f,portraitTop,portraitBottom;
    s16 posterX=(s16)posterOffsetX,detailsX=(s16)detailsOffsetX;
    const s32 *spriteIds;
    s32 translatedX;
    Sprite *sprite;
    s32 spriteIndex,imageIndex;
    savedTextPriority=textGetPriority(); textPushColor(); textSetColor(0xFF201008);
    spriteIds=top.values;
    for(spriteIndex=0;spriteIndex<6;spriteIndex++,spriteIds++) {
        sprite=spriteImageArchiveGetImage(lbl_803471A8,*spriteIds); imageIndex=*spriteIds;
        translatedX=(s32)sprite->x+posterX; sprite->x=(f32)translatedX;
        if(flags.values[imageIndex]==0) {
            if(availablePosterCount>1 || (imageIndex!=12 && imageIndex!=13)) spriteDrawImageQuadsFineDepthDefaultTexture(sprite,0,0,1,depth,0.0f,1.0f,alpha);
        } else spriteDrawImageTilesWithState(sprite,0,0,lbl_803471B4->records->textures,1.0f,1.0f,depth,0.0f,1.0f,alpha);
        translatedX=(s32)sprite->x-posterX; sprite->x=(f32)translatedX;
        depth+=0.010000001f;
    }
    wshopDrawBountyStatusText((s16)(posterX+308),(s16)((s32)sprite->y+26),(s16)bountyIndex);
    portraitTop=38.0f+sprite->y; portraitBottom=256.0f+portraitTop;
    drawTextureRect((s16)(posterX+37),(s32)portraitTop,(s16)(posterX+293),(s32)portraitBottom,wshopWantedPosterTexture->records->textures,0,1.0f,depth);
    depth+=0.010000001f;
    spriteIds=bottom.values;
    for(spriteIndex=0;spriteIndex<4;spriteIndex++,spriteIds++) {
        sprite=spriteImageArchiveGetImage(lbl_803471A8,*spriteIds); imageIndex=*spriteIds;
        translatedX=(s32)sprite->x+detailsX; sprite->x=(f32)translatedX;
        sprite->y+=12.0f;
        if(flags.values[imageIndex]==0) spriteDrawImageQuadsFineDepthDefaultTexture(sprite,0,0,1,depth,0.0f,1.0f,alpha);
        else {
            sprite->uv[sprite->quads[10].uvIndex].record.u1=0.59f;
            spriteDrawImageTilesWithState(sprite,0,0,lbl_803471B4->records->textures,1.0f,1.0f,depth,0.0f,1.0f,alpha);
        }
        translatedX=(s32)sprite->x-detailsX; sprite->x=(f32)translatedX;
        sprite->y-=12.0f;
        depth+=0.010000001f;
    }
    wshopDrawBountyNameAndReward((s16)(detailsX+16),(s16)((s16)(s32)sprite->y+13),
        (s16)(detailsX+346),(s16)((s16)(s32)sprite->y+13),(s16)bountyIndex);
    textSetPriority(-27.5f); textPopColor(1); textSetPriority(savedTextPriority);
}

void wshopSetWantedSpriteRightU(Sprite *sprite,s32 quadIndex)
{
    s32 uvIndex=sprite->quads[quadIndex].uvIndex;
    f32 rightU=0.59f;
    wshopWantedSpriteUvView *uv=&sprite->uv[uvIndex];
    uv->record.u1=rightU;
}

__declspec(section ".sdata2") const struct { f32 targetY; u32 unk4; } wshopWantedBrowseMenuOptionPosition={80.0f,0};

/* NON_MATCHING: wshopWantedSelectUpdate - shared wait tails and selection/animation registers differ */
void wshopWantedSelectUpdate(UnkTask *task)
{
    char posterPath[32];
    Child *grid;
    u32 state;
    if(lbl_803475D8!=0) W->submenuState=10;
    state=W->submenuState;
    switch(state) {
    case 0:
        W->unk36=0; VISIBLE(3,1); VISIBLE(4,1); VISIBLE(6,1);
        CHILD(7)=wshopCreateBountyDetailsPanel(task,-4450.0f); CHILD(8)=wshopCreateBountyList(task,1);
        SLIDE_XY(7,24.0f,384.0f,4,0); SLIDE(8,240.0f,-1,2);
        W->submenuState=2; CHILD(8)->grid->selectedRow=W->quantityOrEntryIndex; ANIM(7)->unk56=W->quantityOrEntryIndex;
        break;
    case 1: case 3: case 4: case 5: case 6: case 7: case 8: break;
    case 2:
        grid=CHILD(8);
        if(BUTTONS&0x200) { W->submenuState=9; SLIDE_XY(7,640.0f,480.0f,5,0); SLIDE(8,648.0f,-1,0); break; }
        if(INPUT(4)) {
            if(grid->grid->selectedRow==0) grid->grid->selectedRow=7; else grid->grid->selectedRow--;
            sndPlaySequence(2,1,4); break;
        } else if(INPUT(5)) {
            if(grid->grid->selectedRow==7) grid->grid->selectedRow=0; else grid->grid->selectedRow++;
            sndPlaySequence(2,1,4); break;
        }
        if(BUTTONS&0x100) {
            if(lbl_80310A1C.bountyStatuses[grid->grid->selectedRow]==0) { sndPlaySequence(0,1,3); break; }
            W->quantityOrEntryIndex=grid->grid->selectedRow; W->submenuState=11;
            SLIDE_XY(7,640.0f,480.0f,5,0); SLIDE(8,648.0f,-1,0);
            SLIDE(0,-260.0f,5,0); COMMAND(5,21,0); SLIDE_Y(5,wshopWantedBrowseMenuOptionPosition.targetY,-1,2);
        }
        break;
    case 9:
        if(BUTTONS&0x200) { finishAllChildAnimations(task); W->submenuState=10; }
        else if(menuAnimIsActive(ANIM(7))==0) W->submenuState=10;
        break;
    case 10:
        menuDestroyChildAtIndex(task,7); menuDestroyChildAtIndex(task,8);
        VISIBLE(3,0); VISIBLE(4,0); VISIBLE(6,0); W->quantityOrEntryIndex=0; task->unk19[0]=5;
        break;
    case 11:
        if(BUTTONS&0x100) { finishAllChildAnimations(task); W->submenuState=12; COMMAND(5,20,0); }
        else if(menuAnimIsActive(ANIM(7))==0) { W->submenuState=12; COMMAND(5,20,0); }
        break;
    case 12:
        menuDestroyChildAtIndex(task,7); menuDestroyChildAtIndex(task,8); task->unk19[0]=11; W->submenuState=0;
        LOAD_WANTED(); wshopLoadWantedResources(); break;
    }
}

#pragma dont_inline reset
