#include "game/status_menu/status_menu_options_journal.h"

/* [V] Complete preserved flank after isolating two unwritten-query-byte blockers. */

#pragma dont_inline on

typedef StatusMenuState Menu;
typedef StatusMenuWidget Widget;
typedef StatusMenuAnimation Animation;
typedef StatusMenuSpriteView Sprite;
typedef StatusMenuListQuery Result;
typedef statusMenuSelectionContext Context;

extern Context lbl_80306F88;
extern Menu lbl_80307638[22];
extern UnkTask *lbl_8034710C;
extern s32 lbl_80347110,lbl_80347128,lbl_80347154;
extern void *lbl_803470F0,*lbl_803470F4;
extern StatusMenuListRow lbl_802E9908[];
extern s32 (*lbl_802E9418[4])(void);
extern void (*lbl_802E9428[4])(void);
extern s32 (*lbl_803467A8[2])(void);
extern s32 inputGetButtonPressWithRepeat(s32,s32);
extern void statusMenuPlaySound(s32),statusMenuRefreshOptionSelections(void),statusMenuApplySoundOption(void);
extern void menuAnimSetMoveTarget(Animation *,u16,s32,f32,f32),animSetStateAndDelay(Animation *,u16,u16);
extern void menuAnimSetCollapsed(Animation *);
extern Sprite *spriteImageArchiveGetImage(void *,s32);
extern void mapEnqueueDrawRequest(Sprite *,s32,f32,f32,f32);
extern void spriteDrawImageQuadsWithStateDefaultTexture(Sprite *,f32,f32,f32,f32,s32,s32,s32);
extern s32 statusMenuGetShipEquipmentPageCount(void),statusMenuGetSelectedShipEquipmentItem(void),itemGetHelpText(s32);
extern void statusMenuRecalcShipStats(void),statusMenuInitDisplayList(void *,s32,s32,s32,s32);
extern s32 statusMenuHandleShipSlotInput(void);
extern void statusMenuDrawShipSlotCategoryMarkers(void),statusMenuInitShipSlotSelection(void),statusMenuSlideShipSlotsOutForItemSelection(void),statusMenuSlideShipSlotsInFromItemSelection(void);
extern void statusMenuSlideShipSlotSelectionOut(void),statusMenuSlideShipSlotsInFromCategorySelection(void),statusMenuPositionShipSlotsForItemReturn(void),statusMenuPositionShipSlotsForCategoryEntry(void),statusMenuShowShipSlotWidgets(void);

#define C lbl_80306F88
#define S lbl_80307638
#define M (((StatusMenuParentWork *)lbl_8034710C->unk24)->unk0)
#define W(index) ((Widget *)C.tasks[index]->unk24)
#define A(index) (&W(index)->unk8)
#define INPUT(button) inputGetButtonPressWithRepeat(lbl_80347154,button)
#define MOVE(animation,mode,x,y,command,delay) do { \
    menuAnimSetMoveTarget(animation,6,mode,x,y); \
    animSetStateAndDelay(animation,command,(u16)(delay)); \
} while(0)
#define BOTH(animation,x,y) do { \
    statusMenuSetWidgetTargetPosition(animation,x,y); statusMenuSetWidgetPosition(animation,x,y); \
} while(0)
#define ENTER(index,initial) do { \
    C.states[index]=initial; lbl_80347110=index; statusMenuSetCurrentMenu(index); \
} while(0)
/* Keep the separate fadds rounding before conversion of the wrapped mulli. */
#define DRAW_OPTION_CURSOR() do { \
    menu=M; widget=W(145+menu->unk4); depth=5.0f+widget->unk74.unk0; \
    sprite=spriteImageArchiveGetImage(lbl_803470F4,73); \
    sprite->unk14=(146.0f+widget->unk8.unk24)+(f32)(s32)((u32)menu->unk44*112U); \
    sprite->unk18=17.0f+widget->unk8.unk28; \
    mapEnqueueDrawRequest(sprite,2,depth,1.0f,M->unk74); \
} while(0)


/* NON_MATCHING: statusMenuUpdateOptions - pass 2: cursor widget uses r30 instead of r28 in states 12 and 18; all eight remaining differing rows are register operands. */
s32 statusMenuUpdateOptions(void)
{
    Menu *menu;
    Widget *widget;
    Sprite *sprite;
    f32 depth;
    s32 inputResult;
    statusMenuSetHelpText(lbl_802E9908[M->unk4].unk10);
    switch(C.states[18]) {
    case 0:
        statusMenuRefreshOptionSelections(); statusMenuFinishAnimationsAndHideWidgets();
        widget=W(29); widget->unk0=1;
        W(145)->unk0=1; W(146)->unk0=1; W(147)->unk0=1; W(96)->unk0=1;
        statusMenuPositionOptionsForEntry(); statusMenuSlideOptionsIn(); statusMenuInitOptionsAvailability(); C.states[18]=2;
        break;
    case 2:
        if(statusMenuHasActiveWidgetAnimation()==0) C.states[18]=3;
        else if(INPUT(2)!=0 || INPUT(1)!=0) { statusMenuFinishWidgetAnimations(); C.states[18]=3; }
        break;
    case 3:
        inputResult=statusMenuHandleOptionsInput(); DRAW_OPTION_CURSOR();
        switch(inputResult) { case -1: C.states[18]=24; break; case 1: C.states[18]=12; break; }
        break;
    case 12:
        DRAW_OPTION_CURSOR(); C.states[18]=18;
        break;
    case 18:
        DRAW_OPTION_CURSOR();
        if(statusMenuHasActiveWidgetAnimation()==0) {
            lbl_802E9428[M->unk4](); statusMenuRefreshOptionSelections(); C.states[18]=3;
        } else if(INPUT(2)!=0 || INPUT(1)!=0) {
            statusMenuFinishWidgetAnimations(); lbl_802E9428[M->unk4](); statusMenuRefreshOptionSelections(); C.states[18]=3;
        }
        break;
    case 24:
        statusMenuSlideOptionsOut(); C.states[18]=19; break;
    case 19:
        if(statusMenuHasActiveWidgetAnimation()==0) { ENTER(2,0); statusMenuApplySoundOption(); }
        else if(INPUT(2)!=0 || INPUT(1)!=0) { statusMenuFinishWidgetAnimations(); ENTER(2,0); statusMenuApplySoundOption(); }
        break;
    }
    return 0;
}

/* NON_MATCHING: statusMenuHandleOptionsInput - pass 1: input-branch joins and menu pointer allocation differ. */
s32 statusMenuHandleOptionsInput(void)
{
    Menu *menu=M;
    if(INPUT(5)!=0) {
        menu->unk8=menu->unk4; menu->unk4=menuFindNextEnabledItem(menu->unkC,1,menu->unk4,0,7);
        goto row_changed;
    }
    if(INPUT(4)!=0) {
        menu->unk8=menu->unk4; menu->unk4=menuFindNextEnabledItem(menu->unkC,-1,menu->unk4,0,7);
        goto row_changed;
    }
    if(INPUT(7)!=0) {
        menu->unk48=menu->unk44; menu->unk44=1;
        if(menu->unk48!=menu->unk44) statusMenuPlaySound(0);
    } else if(INPUT(6)!=0) {
        menu->unk48=menu->unk44; menu->unk44=0;
        if(menu->unk48!=menu->unk44) statusMenuPlaySound(0);
    } else if(INPUT(2)!=0) { statusMenuPlaySound(2); return 1; }
    else if(INPUT(1)!=0) { statusMenuPlaySound(5); return -1; }
    return 0;
row_changed:
    statusMenuSetHelpText(lbl_802E9908[menu->unk4].unk10); statusMenuPlaySound(0); return 0;
}

/* NON_MATCHING: statusMenuInitOptionsAvailability - pass 1: dead first-selection local and callback-loop registers differ. */
void statusMenuInitOptionsAvailability(void)
{
    s32 (* *availabilityCallback)(void)=lbl_802E9418;
    s32 enabledRows=0,firstEnabledRow=-1,optionIndex;
    Menu *menu=M;
    for(optionIndex=0;optionIndex<3;optionIndex++,availabilityCallback++) {
        if((*availabilityCallback)()!=0) { enabledRows|=1U<<optionIndex; if(firstEnabledRow!=-1) firstEnabledRow=optionIndex; }
    }
    menu->unkC=enabledRows; menu->unk4C=0;
    statusMenuSetControlFlags(menu,1,0,0,0,1); statusMenuSetHelpText(0);
}

/* NON_MATCHING: statusMenuSlideOptionsOut - pass 1: task-array cursor allocation and private literal relocations differ. */
void statusMenuSlideOptionsOut(void)
{
    Animation *animation=A(29);
    UnkTask **taskCursor=C.tasks;
    s32 (**availabilityCallback)(void)=lbl_802E9418;
    s32 optionIndex;
    MOVE(animation,-1,-348.0f,61.0f,15,0);
    for(optionIndex=0;optionIndex<3;optionIndex++,taskCursor++,availabilityCallback++) {
        animation=&((Widget *)taskCursor[145]->unk24)->unk8;
        menuAnimSetMoveTarget(animation,6,5,-398.0f,(f32)(((optionIndex+1)<<6)+61));
        if((*availabilityCallback)()==1) animSetStateAndDelay(animation,10,0);
        else animSetStateAndDelay(animation,15,0);
    }
    animation=A(96); MOVE(animation,-1,632.0f,480.0f,15,0);
}

/* NON_MATCHING: statusMenuSlideOptionsIn - pass 1: task-array cursor allocation and private literal relocations differ. */
void statusMenuSlideOptionsIn(void)
{
    Animation *animation=A(145);
    UnkTask **taskCursor=C.tasks;
    s32 (**availabilityCallback)(void)=lbl_802E9418;
    s32 optionIndex;
    MOVE(animation,4,-8.0f,61.0f,15,0);
    for(optionIndex=0;optionIndex<3;optionIndex++,taskCursor++,availabilityCallback++) {
        animation=&((Widget *)taskCursor[145]->unk24)->unk8;
        menuAnimSetMoveTarget(animation,6,-1,-8.0f,(f32)(((optionIndex+1)<<6)+61));
        if((*availabilityCallback)()==1) animSetStateAndDelay(animation,10,0);
        else animSetStateAndDelay(animation,15,0);
    }
    animation=A(96); MOVE(animation,-1,24.0f,384.0f,15,0);
}

/* NON_MATCHING: statusMenuPositionOptionsForEntry - pass 1: animation pointer lifetimes, task-array cursor and pool layout differ. */
void statusMenuPositionOptionsForEntry(void)
{
    Animation *animation=A(29);
    UnkTask **taskCursor=C.tasks;
    f32 rowY;
    s32 optionIndex;
    BOTH(animation,-8.0f,61.0f);
    for(optionIndex=0;optionIndex<3;optionIndex++,taskCursor++) {
        animation=&((Widget *)taskCursor[145]->unk24)->unk8;
        rowY=(f32)(((optionIndex+1)<<6)+61);
        menuAnimSetCollapsed(animation); BOTH(animation,-398.0f,rowY);
    }
    animation=A(96); BOTH(animation,632.0f,480.0f);
}

/* NON_MATCHING: statusMenuUpdateJournalCategorySelection - pass 1: state-switch joins, selected-row temporaries and pool layout differ. */
s32 statusMenuUpdateJournalCategorySelection(void)
{
    Menu *menu;
    Animation *animation;
    UnkTask **taskCursor;
    s32 categoryIndex,inputResult;
    switch(C.states[15]) {
    case 0:
        statusMenuFinishAnimationsAndHideWidgets(); W(26)->unk0=1; W(135)->unk0=1; W(136)->unk0=1;
        W(135)->unk74.unk0=-5290.0f; W(136)->unk74.unk0=-5140.0f;
        statusMenuPositionJournalCategoriesForEntry(); menu=M; taskCursor=C.tasks;
        for(categoryIndex=0;categoryIndex<2;categoryIndex++,taskCursor++) {
            animation=&((Widget *)taskCursor[135]->unk24)->unk8;
            menuAnimSetMoveTarget(animation,6,4,-8.0f,(f32)(((categoryIndex+1)<<6)+61));
            if(menu->unk4==categoryIndex) animSetStateAndDelay(animation,10,(u16)categoryIndex);
            else animSetStateAndDelay(animation,15,(u16)(categoryIndex+1));
        }
        statusMenuInitJournalCategoryAvailability(); C.states[15]=2; break;
    case 1:
        statusMenuFinishAnimationsAndHideWidgets(); W(26)->unk0=1; W(135)->unk0=1; W(136)->unk0=1;
        W(135)->unk74.unk0=-5290.0f; W(136)->unk74.unk0=-5140.0f;
        statusMenuPositionJournalCategoriesForListReturn(); statusMenuSlideJournalCategoriesIn(); statusMenuInitJournalCategoryAvailability(); C.states[15]=2; break;
    case 2:
        if(statusMenuHasActiveWidgetAnimation()==0) C.states[15]=3;
        else if(INPUT(2)!=0 || INPUT(1)!=0) { statusMenuFinishWidgetAnimations(); C.states[15]=3; }
        break;
    case 3:
        inputResult=statusMenuHandleJournalCategoryInput();
        switch(inputResult) { case -1: C.states[15]=24; break; case 1: C.states[15]=12; break; }
        break;
    case 12:
        statusMenuSlideJournalCategoriesForListEntry(); C.states[15]=18; break;
    case 18:
        if(statusMenuHasActiveWidgetAnimation()==0) {
            switch(M->unk4) { case 0: case 1: ENTER(16,0); break; default: ENTER(2,0); break; }
        } else if(INPUT(2)!=0 || INPUT(1)!=0) {
            statusMenuFinishWidgetAnimations();
            switch(M->unk4) { case 0: case 1: ENTER(16,0); break; default: ENTER(2,0); break; }
        }
        break;
    case 24:
        statusMenuSlideJournalCategoriesOut(); C.states[15]=19; break;
    case 19:
        if(statusMenuHasActiveWidgetAnimation()==0) { ENTER(2,0); }
        else if(INPUT(2)!=0 || INPUT(1)!=0) { statusMenuFinishWidgetAnimations(); ENTER(2,0); }
        break;
    }
    return 0;
}

/* NON_MATCHING: statusMenuHandleJournalCategoryInput - pass 1: selected/previous task address scheduling and input joins differ. */
s32 statusMenuHandleJournalCategoryInput(void)
{
    Menu *menu=M;
    UnkTask **taskCursor;
    if(INPUT(5)!=0) {
        menu->unk8=menu->unk4; menu->unk4=menuFindNextEnabledItem(menu->unkC,1,menu->unk4,0,7);
        goto row_changed;
    }
    if(INPUT(4)!=0) {
        menu->unk8=menu->unk4; menu->unk4=menuFindNextEnabledItem(menu->unkC,-1,menu->unk4,0,7);
        goto row_changed;
    }
    if(INPUT(2)!=0) { statusMenuPlaySound(2); return 1; }
    if(INPUT(1)!=0) { statusMenuPlaySound(5); return -1; }
    return 0;
row_changed:
    taskCursor=C.tasks;
    animSetStateAndDelay(&((Widget *)taskCursor[135+menu->unk4]->unk24)->unk8,21,0);
    statusMenuPlaySound(4);
    animSetStateAndDelay(&((Widget *)taskCursor[135+menu->unk8]->unk24)->unk8,20,0);
    return 0;
}

void statusMenuInitJournalCategoryAvailability(void)
{
    s32 (**availabilityCallback)(void);
    s32 categoryIndex,firstEnabledRow,enabledRows;
    Menu *menu;
    enabledRows=0; firstEnabledRow=-1; categoryIndex=0; availabilityCallback=lbl_803467A8; menu=M;
    for(;categoryIndex<2;categoryIndex++,availabilityCallback++) {
        if((*availabilityCallback)()!=0) { enabledRows|=1U<<categoryIndex; if(firstEnabledRow!=-1) firstEnabledRow=categoryIndex; }
    }
    menu->unkC=enabledRows; menu->unk4C=0; statusMenuSetControlFlags(menu,1,0,0,0,1);
}

/* NON_MATCHING: statusMenuSlideJournalCategoriesIn - pass 1: menu/task cursor allocation and private pool relocations differ. */
void statusMenuSlideJournalCategoriesIn(void)
{
    Menu *menu=M;
    Animation *animation=A(26);
    UnkTask **taskCursor=C.tasks;
    s32 categoryIndex;
    MOVE(animation,-1,-8.0f,61.0f,15,0);
    for(categoryIndex=0;categoryIndex<2;categoryIndex++,taskCursor++) {
        animation=&((Widget *)taskCursor[135]->unk24)->unk8;
        menuAnimSetMoveTarget(animation,6,4,-8.0f,(f32)(((categoryIndex+1)<<6)+61));
        if(menu->unk4==categoryIndex) animSetStateAndDelay(animation,10,(u16)categoryIndex);
        else animSetStateAndDelay(animation,15,(u16)categoryIndex);
    }
}

/* NON_MATCHING: statusMenuSlideJournalCategoriesOut - pass 1: identical selected/unselected commands merge; cursor allocation differs. */
void statusMenuSlideJournalCategoriesOut(void)
{
    Menu *menu=M;
    Animation *animation=A(26);
    UnkTask **taskCursor=C.tasks;
    s32 categoryIndex;
    MOVE(animation,-1,-348.0f,61.0f,15,0);
    for(categoryIndex=0;categoryIndex<2;categoryIndex++,taskCursor++) {
        animation=&((Widget *)taskCursor[135]->unk24)->unk8;
        menuAnimSetMoveTarget(animation,6,5,-348.0f,(f32)(((categoryIndex+1)<<6)+61));
        if(menu->unk4==categoryIndex) animSetStateAndDelay(animation,15,(u16)categoryIndex);
        else animSetStateAndDelay(animation,15,(u16)categoryIndex);
    }
}

/* NON_MATCHING: statusMenuSlideJournalCategoriesForListEntry - pass 1: selected-row branch allocation and literal relocations differ. */
void statusMenuSlideJournalCategoriesForListEntry(void)
{
    Menu *menu=M;
    Animation *animation=A(26);
    UnkTask **taskCursor=C.tasks;
    f32 rowY;
    s32 categoryIndex;
    MOVE(animation,-1,-348.0f,61.0f,15,0);
    for(categoryIndex=0;categoryIndex<2;categoryIndex++,taskCursor++) {
        animation=&((Widget *)taskCursor[135]->unk24)->unk8;
        rowY=(f32)(((categoryIndex+1)<<6)+61);
        if(categoryIndex==menu->unk4) { MOVE(animation,4,-8.0f,61.0f,15,categoryIndex); }
        else { MOVE(animation,5,-348.0f,rowY,15,categoryIndex); }
    }
}

/* NON_MATCHING: statusMenuPositionJournalCategoriesForListReturn - pass 1: task cursor and animation/y live ranges differ. */
void statusMenuPositionJournalCategoriesForListReturn(void)
{
    Animation *animation=A(26);
    UnkTask **taskCursor=C.tasks;
    f32 rowY;
    s32 categoryIndex;
    BOTH(animation,-348.0f,61.0f);
    for(categoryIndex=0;categoryIndex<2;categoryIndex++,taskCursor++) {
        animation=&((Widget *)taskCursor[135]->unk24)->unk8;
        rowY=(f32)(((categoryIndex+1)<<6)+61); menuAnimSetCollapsed(animation); BOTH(animation,-348.0f,rowY);
    }
}

/* NON_MATCHING: statusMenuPositionJournalCategoriesForEntry - pass 1: task cursor and animation/y live ranges differ. */
void statusMenuPositionJournalCategoriesForEntry(void)
{
    Animation *animation=A(26);
    UnkTask **taskCursor=C.tasks;
    f32 rowY;
    s32 categoryIndex;
    BOTH(animation,-8.0f,61.0f);
    for(categoryIndex=0;categoryIndex<2;categoryIndex++,taskCursor++) {
        animation=&((Widget *)taskCursor[135]->unk24)->unk8;
        rowY=(f32)(((categoryIndex+1)<<6)+61); menuAnimSetCollapsed(animation); BOTH(animation,-348.0f,rowY);
    }
}
