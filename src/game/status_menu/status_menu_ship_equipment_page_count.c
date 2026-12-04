#include "game/status_menu/status_menu_ship_equipment_page_count.h"

#pragma dont_inline on

extern StatusMenuState lbl_80307638[22];
extern UnkTask *lbl_8034710C;
extern void menuBuildEquipmentItemList(StatusMenuListQuery *);

/* ORIGINAL_BUG: statusMenuGetShipEquipmentPageCount - menuBuildEquipmentItemList leaves equipmentQuery.unk9 unwritten when no item suits the query; that stack residue is returned. */
/* NON_MATCHING: statusMenuGetShipEquipmentPageCount - two forms tried; the staged query arguments are stored in the original order but held in different registers (base r4 for r6). */
s32 statusMenuGetShipEquipmentPageCount(void)
{
    StatusMenuListQuery equipmentQuery;
    StatusMenuState *currentMenu=((StatusMenuParentWork *)lbl_8034710C->unk24)->unk0;
    s32 equipmentSlot=(s8)lbl_80307638[11].unk4;
    s32 equipmentCategory=lbl_80307638[11].unk24+6;
    u8 pageIndex=currentMenu->unk44;
    equipmentQuery.unk0=equipmentSlot;
    equipmentQuery.unk4=equipmentCategory;
    equipmentQuery.unk8=pageIndex;
    menuBuildEquipmentItemList(&equipmentQuery);
    return equipmentQuery.unk9;
}
