#include "game/status_menu/status_menu_init_ship_equipment_item_selection.h"

#pragma dont_inline on

extern statusMenuSelectionContext lbl_80306F88;
extern StatusMenuState lbl_80307638[22];
extern UnkTask *lbl_8034710C;
extern s32 lbl_80347128;

#define C lbl_80306F88
#define S lbl_80307638
#define W(index) ((StatusMenuWidget *)C.tasks[index]->unk24)

/* [V] The assigned numeric tail includes the zero alignment word. */
const f32 statusMenuShipEquipmentListDepth[1]={-4000.0f};
const f32 statusMenuShipEquipmentListDepthStep[2]={150.0f,0.0f};

/* ORIGINAL_BUG: statusMenuInitShipEquipmentItemSelection - query failure leaves pageQuery.unk9 unwritten; its signed byte is read and the resulting page mask is published. */
/* NON_MATCHING: statusMenuInitShipEquipmentItemSelection - two source forms tried; listState/menuStates pointers and query temporaries still use different registers. */
void statusMenuInitShipEquipmentItemSelection(void)
{
    StatusMenuListQuery pageQuery;
    StatusMenuState *menuStates=S;
    StatusMenuState *listState=((StatusMenuParentWork *)lbl_8034710C->unk24)->unk0;
    StatusMenuWidget *listWidget;
    s32 equipmentSlot,entryCount,maskBit;

    W(80)->unk74.unk0=statusMenuShipEquipmentListDepth[0];
    W(81)->unk74.unk0=statusMenuShipEquipmentListDepth[0];
    W(82)->unk74.unk0=statusMenuShipEquipmentListDepth[0];
    W(83)->unk74.unk0=statusMenuShipEquipmentListDepth[0];
    W(84)->unk74.unk0=statusMenuShipEquipmentListDepth[0];
    W(85)->unk74.unk0=statusMenuShipEquipmentListDepth[0];
    listState->unk4=0;
    listWidget=W(84);
    listWidget->unk74.unk0+=statusMenuShipEquipmentListDepthStep[0];
    listWidget=W(84);
    listWidget->unk74.unk0+=statusMenuShipEquipmentListDepthStep[0];
    listState->unk24=menuStates[4].unk24;
    equipmentSlot=menuStates[11].unk4;
    statusMenuQueryListPage(&pageQuery,(s8)equipmentSlot,(s32)((u32)menuStates[11].unk24+6U),listState->unk44,4);
    listState->unk44=0;
    listState->unk4C=0;
    for(maskBit=0;maskBit<pageQuery.unk9;maskBit++) listState->unk4C|=1U<<maskBit;
    listState->unk4=0;
    listState->unkC=0;
    entryCount=statusMenuCountListPageEntries((s8)equipmentSlot,(s8)((u32)menuStates[11].unk24+6U),4,(s8)listState->unk44);
    for(maskBit=0;maskBit<entryCount;maskBit++) listState->unkC|=1U<<maskBit;
    statusMenuSetControlFlags(listState,1,0,0,0,1);
    lbl_80347128=0;
    statusMenuSetHelpText(0);
}
