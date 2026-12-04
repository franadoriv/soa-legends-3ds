#include "game/status_menu/status_menu_ship_equipment_list.h"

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


/* NON_MATCHING: statusMenuEquipSelectedShipItem - pass 1: typed equipment-array addressing and query-result registers differ. */
void statusMenuEquipSelectedShipItem(void)
{
    statusMenuShipEquipmentView *boat=C.ship;
    s32 selectedItem=statusMenuGetSelectedShipEquipmentItem();
    s32 equipmentSlot=S[11].unk4;
    switch(S[11].unk24) {
    case 0:
        boat->equipment[equipmentSlot]=(s16)selectedItem; statusMenuPlaySound(22); break;
    case 1:
        if(boat->accessories[equipmentSlot]==selectedItem) { boat->accessories[equipmentSlot]=-1; statusMenuPlaySound(2); }
        else { boat->accessories[equipmentSlot]=(s16)selectedItem; statusMenuPlaySound(22); }
        break;
    }
    statusMenuRecalcShipStats();
}

/* NON_MATCHING: statusMenuDrawShipEquipmentListPageArrows - pass 1: sprite-call float scheduling and literal relocations differ. */
void statusMenuDrawShipEquipmentListPageArrows(void)
{
    Widget *listWidget=W(79);
    Sprite *pageArrow;
    if(statusMenuGetShipEquipmentPageCount()>1) {
        pageArrow=spriteImageArchiveGetImage(lbl_803470F0,98);
        pageArrow->unk14=24.0f+listWidget->unk8.unk24; pageArrow->unk18=156.0f+listWidget->unk8.unk28;
        spriteDrawImageQuadsWithStateDefaultTexture(pageArrow,-3100.0f,0.0f,1.0f,C.pageArrowAlpha,0,0,1);
        pageArrow=spriteImageArchiveGetImage(lbl_803470F0,99);
        pageArrow->unk14=272.0f+listWidget->unk8.unk24; pageArrow->unk18=156.0f+listWidget->unk8.unk28;
        spriteDrawImageQuadsWithStateDefaultTexture(pageArrow,-3100.0f,0.0f,1.0f,C.pageArrowAlpha,0,0,1);
    }
}

/* NON_MATCHING: statusMenuHandleShipEquipmentListInput - pass 1: input-branch joins and item/menu temporaries differ. */
s32 statusMenuHandleShipEquipmentListInput(void)
{
    Menu *itemMenu=M;
    s32 pageEntryCount=statusMenuCountListPageEntries((s8)S[11].unk4,(s8)((u32)S[11].unk24+6U),4,(s8)itemMenu->unk44);
    s32 selectedItem;
    if(pageEntryCount<=0) { W(101)->unk0=0; itemMenu->unk4=0; } else W(101)->unk0=1;
    selectedItem=statusMenuGetSelectedShipEquipmentItem();
    if(selectedItem!=-1) statusMenuSetHelpText(itemGetHelpText((s16)selectedItem)); else statusMenuSetHelpText(0);
    if(INPUT(5)!=0) {
        itemMenu->unk8=itemMenu->unk4; itemMenu->unk4=menuFindNextEnabledItem(itemMenu->unkC,1,itemMenu->unk4,0,7);
        if(itemMenu->unk8!=itemMenu->unk4) goto changed;
    } else if(INPUT(4)!=0) {
        itemMenu->unk8=itemMenu->unk4; itemMenu->unk4=menuFindNextEnabledItem(itemMenu->unkC,-1,itemMenu->unk4,0,7);
        if(itemMenu->unk8!=itemMenu->unk4) goto changed;
    } else if(INPUT(7)!=0) {
        itemMenu->unk48=itemMenu->unk44; itemMenu->unk44=menuFindNextEnabledItem(itemMenu->unk4C,1,itemMenu->unk44,0,7);
        if(itemMenu->unk48!=itemMenu->unk44) itemMenu->unk4=0;
        goto changed;
    } else if(INPUT(6)!=0) {
        itemMenu->unk48=itemMenu->unk44; itemMenu->unk44=menuFindNextEnabledItem(itemMenu->unk4C,-1,itemMenu->unk44,0,7);
        if(itemMenu->unk48!=itemMenu->unk44) itemMenu->unk4=0;
        goto changed;
    } else if(INPUT(2)!=0) { if(pageEntryCount>0) statusMenuEquipSelectedShipItem(); }
    else if(INPUT(1)!=0) { statusMenuPlaySound(5); return -1; }
    return 0;
changed:
    fn_8019540C(); statusMenuPlaySound(0); return 0;
}

/* NON_MATCHING: statusMenuSlideShipEquipmentListOut - pass 2: seven-task loop registers and cursor setup still differ after permuter and three manual probes. */
void statusMenuSlideShipEquipmentListOut(void)
{
    s32 widgetIndex;
    Animation *animation;
    u8 *taskCursor;
    s32 firstWidget;
    switch(S[11].unk24) { case 0: firstWidget=112; break; case 1: firstWidget=114; break; }
    for(widgetIndex=0;widgetIndex<2;widgetIndex++) {
        animation=A(firstWidget+widgetIndex); MOVE(animation,5,-348.0f,(f32)(((widgetIndex+2)<<6)+61),10,widgetIndex);
    }
    switch(S[11].unk24) { case 0: firstWidget=116; break; case 1: firstWidget=117; break; }
    animation=A(firstWidget); MOVE(animation,-1,668.0f,61.0f,15,0);
    taskCursor=(u8 *)&C;
    for(widgetIndex=0;widgetIndex<7;widgetIndex++,taskCursor+=sizeof(UnkTask *)) {
        animation=&((Widget *)(*(UnkTask **)(taskCursor+0x14C))->unk24)->unk8; MOVE(animation,-1,668.0f,204.0f,15,0);
    }
    animation=A(96); MOVE(animation,-1,632.0f,480.0f,15,0);
}

/* NON_MATCHING: statusMenuSlideShipEquipmentListIn - pass 2: seven-task loop registers and cursor setup still differ after permuter setup failure and two manual probes. */
void statusMenuSlideShipEquipmentListIn(void)
{
    s32 widgetIndex;
    Animation *animation;
    s32 firstWidget;
    u8 *taskCursor;
    switch(S[11].unk24) { case 0: firstWidget=112; break; case 1: firstWidget=114; break; }
    for(widgetIndex=0;widgetIndex<2;widgetIndex++) {
        animation=A(firstWidget+widgetIndex); MOVE(animation,4,-8.0f,(f32)(((widgetIndex+2)<<6)+61),10,widgetIndex);
    }
    switch(S[11].unk24) { case 0: firstWidget=116; break; case 1: firstWidget=117; break; }
    animation=A(firstWidget); MOVE(animation,4,328.0f,61.0f,15,0);
    taskCursor=(u8 *)&C;
    for(widgetIndex=0;widgetIndex<7;widgetIndex++,taskCursor+=sizeof(UnkTask *)) {
        animation=&((Widget *)(*(UnkTask **)(taskCursor+0x14C))->unk24)->unk8; MOVE(animation,-1,328.0f,204.0f,15,0);
    }
    animation=A(96); MOVE(animation,-1,24.0f,384.0f,15,0);
}

/* NON_MATCHING: statusMenuPositionShipEquipmentListForEntry - pass 1: independent animation-loop cursors and duplicated literal pools differ. */
void statusMenuPositionShipEquipmentListForEntry(void)
{
    Animation *animation;
    UnkTask **taskCursor;
    f32 rowY;
    s32 widgetIndex;
    for(widgetIndex=0;widgetIndex<2;widgetIndex++) {
        animation=A(112+widgetIndex); rowY=(f32)(((widgetIndex+2)<<6)+61); BOTH(animation,-348.0f,rowY);
    }
    for(widgetIndex=0;widgetIndex<2;widgetIndex++) {
        animation=A(114+widgetIndex); rowY=(f32)(((widgetIndex+2)<<6)+61); BOTH(animation,-348.0f,rowY);
    }
    for(widgetIndex=0;widgetIndex<2;widgetIndex++) { animation=A(116+widgetIndex); BOTH(animation,668.0f,61.0f); }
    taskCursor=C.tasks;
    for(widgetIndex=0;widgetIndex<7;widgetIndex++,taskCursor++) {
        animation=&((Widget *)taskCursor[79]->unk24)->unk8; BOTH(animation,668.0f,204.0f);
    }
    animation=A(101); BOTH(animation,328.0f,204.0f);
    animation=A(96); BOTH(animation,632.0f,480.0f);
}

/* NON_MATCHING: statusMenuShowShipEquipmentListWidgets - pass 1: ordered widget stores, task cursor and menu pointer allocation differ. */
void statusMenuShowShipEquipmentListWidgets(void)
{
    Menu *itemMenu=M;
    Animation *animation;
    UnkTask **taskCursor;
    s32 widgetIndex;
    statusMenuFinishAnimationsAndHideWidgets();
    W(4)->unk0=1; W(120+S[4].unk4)->unk0=1;
    W(112)->unk0=1; W(113)->unk0=1; W(116)->unk0=1; W(114)->unk0=1; W(115)->unk0=1; W(117)->unk0=1;
    itemMenu->unk24=S[4].unk24;
    if(statusMenuCountListPageEntries((s8)S[11].unk4,(s8)((u32)S[11].unk24+6U),4,(s8)itemMenu->unk44)<=0) {
        W(113)->unk0=0; W(115)->unk0=0;
    }
    taskCursor=C.tasks;
    for(widgetIndex=0;widgetIndex<7;widgetIndex++,taskCursor++) {
        ((Widget *)taskCursor[79]->unk24)->unk0=0;
        animation=&((Widget *)taskCursor[79]->unk24)->unk8;
        statusMenuSetWidgetFadeEnabled(animation,0); statusMenuSetWidgetOpacity(animation,1.0f);
    }
    W(79)->unk0=1; W(84)->unk0=1; W(96)->unk0=1; W(101)->unk0=0;
}
