#include "game/status_menu/status_menu_ship_helpers.h"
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


/* NON_MATCHING: statusMenuGetSelectedShipEquipmentItem - pass 1: typed result construction changes load scheduling. */
s32 statusMenuGetSelectedShipEquipmentItem(void)
{
    StatusMenuListQuery equipmentQuery;
    StatusMenuState *currentMenu=((StatusMenuParentWork *)lbl_8034710C->unk24)->unk0;
    equipmentQuery.unk0=(s8)lbl_80307638[11].unk4;
    equipmentQuery.unk4=(u32)lbl_80307638[11].unk24+6;
    equipmentQuery.unk8=currentMenu->unk44;
    menuBuildEquipmentItemList(&equipmentQuery);
    return equipmentQuery.unk10[currentMenu->unk4].unk6;
}

void statusMenuRecalcShipStats(void) { shipRecalcStats(); }

/* NON_MATCHING: statusMenuGetStatComparisonColor - pass 1: comparison result block layout differs. */
u32 statusMenuGetStatComparisonColor(s32 previewValue,s32 currentValue)
{
    if(previewValue>currentValue) return 0xFF2B5000;
    if(previewValue<currentValue) return 0xFF800000;
    return 0xFF201008;
}
