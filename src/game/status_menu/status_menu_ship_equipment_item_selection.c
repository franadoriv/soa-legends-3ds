#include "game/status_menu/status_menu_ship_equipment_item_selection.h"
#include "game/status_menu/status_menu_display_widgets.h"
#include "game/status_menu/status_menu_crew_helpers.h"
#include "game/model/actor_draw.h"
#include "game/shop/wshop_utils.h"

#pragma dont_inline on

extern statusMenuSelectionContext lbl_80306F88;
extern StatusMenuState lbl_80307638[22];
extern UnkTask *lbl_8034710C;
extern s32 lbl_80347110,lbl_80347154;

#define C lbl_80306F88
#define S lbl_80307638
#define W(index) ((StatusMenuWidget *)C.tasks[index]->unk24)
#define INPUT(button) inputGetButtonPressWithRepeat(lbl_80347154,button)

/* ORIGINAL_BUG: statusMenuUpdateShipEquipmentItemSelection - query failure leaves pageQuery.unk9 unwritten; its signed byte is read to build the page mask. */
/* NON_MATCHING: statusMenuUpdateShipEquipmentItemSelection - the cached equipmentSlot is narrowed before both query calls, and the widget argument uses r6 instead of r8. */
s32 statusMenuUpdateShipEquipmentItemSelection(void)
{
    StatusMenuListQuery pageQuery;
    StatusMenuState *listState=((StatusMenuParentWork *)lbl_8034710C->unk24)->unk0;
    s32 equipmentSlot=S[11].unk4;
    s32 entryCount,maskBit,itemId,inputResult;

    statusMenuQueryListPage(&pageQuery,(s8)equipmentSlot,(s32)((u32)S[11].unk24+6U),listState->unk44,4);
    listState->unk4C=0;
    for(maskBit=0;maskBit<pageQuery.unk9;maskBit++) listState->unk4C|=1U<<maskBit;
    listState->unkC=0;
    entryCount=statusMenuCountListPageEntries((s8)equipmentSlot,(s8)((u32)S[11].unk24+6U),4,(s8)listState->unk44);
    for(maskBit=0;maskBit<entryCount;maskBit++) listState->unkC|=1U<<maskBit;

    switch(C.states[12]) {
    case 0:
        statusMenuInitShipEquipmentItemSelection();
        statusMenuShowShipEquipmentListWidgets();
        statusMenuPositionShipEquipmentListForEntry();
        statusMenuSlideShipEquipmentListIn();
        statusMenuInitDisplayList(W(84)->unkBC,(s8)S[11].unk4,(s8)((u32)S[11].unk24+6U),4,(s8)listState->unk44);
        itemId=statusMenuGetSelectedShipEquipmentItem();
        if(itemId!=-1) statusMenuSetHelpText((s32)itemGetHelpText((s16)itemId));
        else statusMenuSetHelpText(0);
        C.states[12]=2;
        break;
    case 2:
        if(statusMenuHasActiveWidgetAnimation()==0) C.states[12]=3;
        else if(INPUT(2)!=0 || INPUT(1)!=0) {
            statusMenuFinishWidgetAnimations();
            C.states[12]=3;
        }
        break;
    case 3:
        inputResult=statusMenuHandleShipEquipmentListInput();
        statusMenuDrawShipEquipmentListPageArrows();
        switch(inputResult) {
        case -1:
            C.states[12]=24;
            W(101)->unk0=0;
            break;
        case 1:
            C.states[12]=12;
            break;
        }
        break;
    case 12:
        C.states[12]=18;
        break;
    case 18:
        if(statusMenuHasActiveWidgetAnimation()==0) {
            C.states[12]=0;
            lbl_80347110=12;
            statusMenuSetCurrentMenu(12);
        } else if(INPUT(2)!=0 || INPUT(1)!=0) {
            statusMenuFinishWidgetAnimations();
            C.states[12]=0;
            lbl_80347110=12;
            statusMenuSetCurrentMenu(12);
        }
        break;
    case 24:
        statusMenuSlideShipEquipmentListOut();
        C.states[12]=19;
        break;
    case 19:
        if(statusMenuHasActiveWidgetAnimation()==0) {
            C.states[11]=1;
            lbl_80347110=11;
            statusMenuSetCurrentMenu(11);
        } else if(INPUT(2)!=0 || INPUT(1)!=0) {
            statusMenuFinishWidgetAnimations();
            C.states[11]=1;
            lbl_80347110=11;
            statusMenuSetCurrentMenu(11);
        }
        break;
    }
    return 0;
}
