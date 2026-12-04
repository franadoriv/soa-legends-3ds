#include "game/status_menu/status_menu_ship_equipment_slot_selection.h"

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


s32 statusMenuUpdateShipEquipmentSlotSelection(void)
{
    statusMenuShipEquipmentView *ship=C.ship;
    s32 equippedItemId,navigationResult;
    Menu *slotMenu=M;
    switch(C.states[11]) {
    case 0:
        statusMenuInitShipSlotSelection(); statusMenuShowShipSlotWidgets(); statusMenuPositionShipSlotsForCategoryEntry(); statusMenuSlideShipSlotsInFromCategorySelection(); C.states[11]=2;
        switch(slotMenu->unk24) {
        case 0: equippedItemId=ship->equipment[slotMenu->unk4]; break;
        case 1: equippedItemId=ship->accessories[slotMenu->unk4]; break;
        }
        if(equippedItemId!=-1) statusMenuSetHelpText(itemGetHelpText((s16)equippedItemId)); else statusMenuSetHelpText(0);
        break;
    case 1:
        statusMenuInitShipSlotSelection(); statusMenuShowShipSlotWidgets(); statusMenuPositionShipSlotsForItemReturn(); statusMenuSlideShipSlotsInFromItemSelection(); C.states[11]=2;
        switch(slotMenu->unk24) {
        case 0: equippedItemId=ship->equipment[slotMenu->unk4]; break;
        case 1: equippedItemId=ship->accessories[slotMenu->unk4]; break;
        }
        if(equippedItemId!=-1) statusMenuSetHelpText(itemGetHelpText((s16)equippedItemId)); else statusMenuSetHelpText(0);
        break;
    case 2:
        if(statusMenuHasActiveWidgetAnimation()==0) C.states[11]=3;
        else if(INPUT(2)!=0 || INPUT(1)!=0) { statusMenuFinishWidgetAnimations(); C.states[11]=3; }
        break;
    case 3:
        navigationResult=statusMenuHandleShipSlotInput(); statusMenuDrawShipSlotCategoryMarkers();
        switch(navigationResult) { case -1: C.states[11]=24; break; case 1: C.states[11]=12; break; }
        break;
    case 12:
        statusMenuSlideShipSlotsOutForItemSelection(); C.states[11]=18; break;
    case 18:
        if(statusMenuHasActiveWidgetAnimation()==0) { ENTER(12,0); }
        else if(INPUT(2)!=0 || INPUT(1)!=0) { statusMenuFinishWidgetAnimations(); ENTER(12,0); }
        break;
    case 24:
        statusMenuSlideShipSlotSelectionOut(); C.states[11]=19; break;
    case 19:
        if(statusMenuHasActiveWidgetAnimation()==0) { ENTER(1,0); }
        else if(INPUT(2)!=0 || INPUT(1)!=0) { statusMenuFinishWidgetAnimations(); ENTER(1,0); }
        break;
    }
    return 0;
}
