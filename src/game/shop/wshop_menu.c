/* UNIT_STATUS: Matching */
#include "game/shop/wshop_menu.h"

#pragma dont_inline on

typedef WshopMenuChild Child;

const char wshopSpriteResourcePath[]="/field/shop_hrse.mll";

extern s32 lbl_80347508;
extern u8 lbl_803473BF;
extern UnkTask *lbl_803471B8;
extern u32 lbl_803473C0;
extern void wshopResetButtonRepeat(void),fadeStartOut(f32),fadeStartIn(f32),menuBeginDrawing(void);
extern void sndScaleAllSequenceVolumes(s8),taskSetPriorityLimit(s32),menuLoadSpriteResources(const char *),menuLoadAuxBank(void);
extern void sndPauseAllActiveSeqs(void),sndApplyStoredSeqVolumes(void),sndResumePausedSequences(void),menuEndDrawing(void),menuReleaseSpriteResources(void),releaseAuxBank(void);
extern Child *wshopCreateTitlePanel(UnkTask *),*wshopCreateCurrencyPanel(UnkTask *),*wshopCreateMenuOption(UnkTask *,u16,f32);
extern void wshopRefreshDiscoveryTradeFlags(void),wshopDiscoverySelectUpdate(UnkTask *),wshopBuySellSelectUpdate(UnkTask *),shopSellMenuUpdate(UnkTask *);
extern void wshopBuyDiscoveryInfoUpdate(UnkTask *),wshopReportDiscoveryUpdate(UnkTask *),wshopWantedSelectUpdate(UnkTask *),wshopWantedPosterBrowseUpdate(UnkTask *);
extern void menuDestroyChildAtIndex(UnkTask *,u16);

#define W ((WshopMenuTaskWorkView *)task->unk24)
#define STATE (task->unk19[0])
#define CHILD(index) (W->prefix.children[index])

void wshopMenuTask(UnkTask *task)
{
    u32 childIndex; Child *child; UnkTask *background;
    switch(STATE) {
    case 0: case 254:
        STATE=1; wshopResetButtonRepeat(); fadeStartOut(8.0f); sndScaleAllSequenceVolumes(-31); break;
    case 1:
        if(lbl_80347508==0) { menuBeginDrawing(); STATE=2; }
        break;
    case 2: taskSetPriorityLimit(task->unk14); STATE=3; break;
    case 3:
        menuLoadSpriteResources(wshopSpriteResourcePath); menuLoadAuxBank();
        ((WshopMenuTaskView *)task)->fields.unk1C=0;
        W->fields.unk12C=0; W->prefix.pendingMoney=0; W->prefix.resultingMoney=0;
        background=wshopCreateBackdrop(task); W->fields.backdropTask=background;
        sndPauseAllActiveSeqs(); fadeStartIn(8.0f); STATE=4; break;
    case 4:
        if(lbl_80347508!=0) break;
        switch(lbl_803473BF) {
        case 0:
            STATE=5;
            child=wshopCreateTitlePanel(task); CHILD(0)=child;
            child=wshopCreateCurrencyPanel(task); CHILD(1)=child;
            child=wshopCreateMenuOption(task,0,148.0f); CHILD(3)=child;
            child=wshopCreateMenuOption(task,1,212.0f); CHILD(4)=child;
            child=wshopCreateMenuOption(task,2,276.0f); CHILD(5)=child;
            W->prefix.menuSelection=0; W->prefix.menuState=0; W->prefix.selectedItemOrEntryId=80; break;
        case 1:
            STATE=5;
            child=wshopCreateTitlePanel(task); CHILD(0)=child;
            child=wshopCreateCurrencyPanel(task); CHILD(1)=child;
            child=wshopCreateMenuOption(task,3,148.0f); CHILD(3)=child;
            child=wshopCreateMenuOption(task,4,212.0f); CHILD(4)=child;
            child=wshopCreateMenuOption(task,5,276.0f); CHILD(5)=child;
            child=wshopCreateMenuOption(task,2,340.0f); CHILD(6)=child;
            W->prefix.menuSelection=0; W->prefix.menuState=0; W->prefix.selectedItemOrEntryId=80;
            wshopRefreshDiscoveryTradeFlags(); break;
        case 2: STATE=12; break;
        }
        break;
    case 5:
        if(lbl_803473BF==0) wshopBuySellSelectUpdate(task);
        else if(lbl_803473BF==1) wshopDiscoverySelectUpdate(task);
        break;
    case 6: shopBuyMenuUpdate(task); break;
    case 7: shopSellMenuUpdate(task); break;
    case 8: wshopBuyDiscoveryInfoUpdate(task); break;
    case 9: wshopReportDiscoveryUpdate(task); break;
    case 10: wshopWantedSelectUpdate(task); break;
    case 11: wshopWantedPosterBrowseUpdate(task); break;
    case 12:
        fadeStartOut(8.0f);
        for(childIndex=0;childIndex<19;childIndex++) menuDestroyChildAtIndex(task,(u16)childIndex);
        STATE=13; break;
    case 13:
        if(lbl_80347508!=0) break;
        for(childIndex=0;childIndex<19;childIndex++) menuDestroyChildAtIndex(task,(u16)childIndex);
        W->fields.backdropTask->unk18|=0x40; W->fields.backdropTask=0;
        menuEndDrawing(); sndApplyStoredSeqVolumes(); menuReleaseSpriteResources(); releaseAuxBank();
        taskSetPriorityLimit(0x7FFFFFFF); fadeStartIn(8.0f); STATE=255; break;
    case 255:
        sndResumePausedSequences();
        if(lbl_80347508==0) { task->unk18|=0x40; lbl_803471B8=0; lbl_803473C0=0; }
        break;
    }
}

const f32 lbl_8034BB84=0.0f;

#pragma dont_inline reset
