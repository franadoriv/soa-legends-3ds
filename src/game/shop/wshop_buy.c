#include "game/shop/wshop_buy.h"
#include "game/graphics/text_font.h"
#include "game/memory.h"
#include "game/system/task_scheduler.h"
#include "game/system/game_state.h"

#pragma dont_inline on

typedef WshopMenuWork Work;
typedef WshopMenuChild Child;
typedef WshopMenuAnimation Animation;
typedef WshopEquipRowLayout Layout;
typedef WshopBuyEntry Entry;

extern WshopBuyBattleView lbl_8030B4D4;
extern WshopTaskView *lbl_803471B8;
extern WshopStockView lbl_802EC0A0[];
extern u16 lbl_803473BC;
extern struct { WshopInputView *unk0; } lbl_80311A60;
extern struct { u8 unk0[6]; s8 unk6; } lbl_80310A1C;
extern const Layout wshopEquipPreviewRowLayout[4];
extern void finishAllChildAnimations(UnkTask *),menuDestroyChildAtIndex(UnkTask *,u16);
extern s32 menuAnimIsActive(Animation *);
extern void menuAnimSetMoveTarget(Animation *,u16,s32,f32,f32),menuAnimSetMoveTargetX(Animation *,u16,s32,f32);
extern void animSetStateAndDelay(Animation *,u16,u16);
extern s32 itemGetCategory(s32),inventoryGetItemCount(s32),itemGetPrice(s32),inventoryGetOwnedItemMask(void);
extern s32 itemGetEquipAvailability(s32,s32);
extern const u8 *itemGetHelpText(s32);
extern void characterSetEquipment1(s32,s32),charSetEquipment2(s32,s32);
extern void shipFillStatsWithActiveCrew(WshopShipStatsView *,WshopShipView *);
extern Child *wshopCreateHelpPanel(UnkTask *,f32),*wshopCreateBuyItemList(UnkTask *),*wshopCreateItemComparisonPanel(UnkTask *);
extern Child *wshopCreateTransactionTotalsPanel(UnkTask *,s32),*wshopCreateItemQuantityPanel(UnkTask *),*wshopCreateEmptyMemberPanel(UnkTask *);
extern Child *wshopCreateEquipmentComparisonPair(UnkTask *,s32,s32),*wshopCreateMemberStatusPanel(UnkTask *,s32,s32);
extern Child *wshopCreateElementSelector(UnkTask *),*wshopCreateMemberStatusPanelWithBrightness(UnkTask *,u16,s32,f32);
extern Child *wshopCreateShipSlotPanel(UnkTask *,u16,s32,f32);
extern void wshopSetHelpText(const u8 *),wshopBackdropTask(UnkTask *);
extern void wshopSlideInItemComparison(Child *,u16),wshopSetComparisonItem(Child *,u16);

extern const u8 wshopQuantityPrefix[4];

#define W ((Work *)task->unk24)
#define INVENTORY (((WshopBuyTaskView *)task)->fields.buyList)
#define CHILD(i) (W->children[i])
#define ANIM(i) (CHILD(i)->primaryAnimation)
#define GRID (CHILD(8)->grid)
#define SHOP lbl_803471B8
#define INPUT(key) inputGetButtonPressWithRepeat(0,key)
#define BUTTONS (lbl_80311A60.unk0->unk8)
#define ENTRY_AT(row,column) (&INVENTORY->entries[(u8)(row)*6+(u8)(column)])
#define CURRENT(child) ENTRY_AT((child)->grid->pageOrElementIndex,(child)->grid->selectedRow)
#define VISIBLE(index,value) (CHILD(index)->panelState->hidden=(value))
#define COMMAND(index,command,delay) animSetStateAndDelay(ANIM(index),command,delay)
#define SLIDE(index,x,mode,delay) do { \
    menuAnimSetMoveTargetX(ANIM(index),6,mode,x); COMMAND(index,15,delay); \
} while(0)
#define SLIDE_SECOND(index,x,mode,delay) do { \
    menuAnimSetMoveTargetX(CHILD(index)->secondaryAnimation,6,mode,x); animSetStateAndDelay(CHILD(index)->secondaryAnimation,15,delay); \
} while(0)
#define SLIDE_XY(index,x,y,mode,delay) do { \
    menuAnimSetMoveTarget(ANIM(index),6,mode,x,y); COMMAND(index,15,delay); \
} while(0)
#define BROWSE_CURSOR() (CHILD(8)->cursor->state=(INVENTORY->pageCount>1))
#define GRID_POSITION(child) do { \
    (child)->grid->cursorY=(f32)((child)->grid->selectedRow*24); (child)->grid->cursorX=0.0f; \
} while(0)
#define DRAW_QUANTITY(index,vertical) do { \
    Animation *animation; s16 x,y; f32 oldDepth=textGetPriority(); \
    textPushColor(); textSetColor(0xFF2222F0); \
    textSetPriority(-27.5f+ANIM(index)->priority); \
    animation=ANIM(index); \
    x=(s16)(s32)(336.0f+(animation->x+animation->offsetX)); \
    y=(s16)(s32)((vertical)+(animation->y-animation->offsetY)); \
    textQueueString(x,y,wshopQuantityPrefix); \
    animation=ANIM(index); \
    x=(s16)(s32)(360.0f+(animation->x+animation->offsetX)); \
    y=(s16)(s32)((vertical)+(animation->y-animation->offsetY)); \
    textQueueDecimalNumber(x,y,W->quantityOrEntryIndex,0xC002); \
    textPopColor(1); textSetPriority(oldDepth); \
} while(0)
#define UPDATE_COST() do { \
    u32 price=(u16)itemGetPrice((s16)W->selectedItemOrEntryId); s32 remaining; \
    W->pendingMoney=price*W->quantityOrEntryIndex; remaining=(s32)(((u32)gameState.money)-W->pendingMoney); \
    W->resultingMoney=remaining<0?0:remaining; \
} while(0)
#define SHOW_BASE() do { VISIBLE(0,1); VISIBLE(3,1); VISIBLE(1,1); VISIBLE(2,1); VISIBLE(8,1); VISIBLE(7,1); } while(0)
#define OPEN_PREVIEW() do { \
    SLIDE(0,-260.0f,5,0); SLIDE(3,-260.0f,5,2); SLIDE(1,-260.0f,5,4); SLIDE(2,-240.0f,5,6); \
    SLIDE(8,648.0f,-1,0); SLIDE_XY(7,640.0f,480.0f,-1,2); \
    VISIBLE(9,1); W->submenuState=8; \
} while(0)
#define PREVIEW_SIDES_OUT() do { \
    SLIDE(10,648.0f,-1,6); SLIDE_SECOND(10,648.0f,-1,4); \
    SLIDE(11,648.0f,-1,2); SLIDE_SECOND(11,648.0f,-1,0); \
} while(0)
#define PREVIEW_SIDES_IN() do { \
    SLIDE(10,328.0f,-1,0); SLIDE_SECOND(10,328.0f,-1,2); \
    SLIDE(11,328.0f,-1,4); SLIDE_SECOND(11,328.0f,-1,6); \
} while(0)
#define HIGHLIGHT_ROWS() do { \
    animSetStateAndDelay(ANIM(14),(u16)(W->selectedEquipRow==0?21:20),0); \
    if(CHILD(15)!=0) animSetStateAndDelay(ANIM(15),(u16)(W->selectedEquipRow==1?21:20),0); \
    if(CHILD(16)!=0) animSetStateAndDelay(ANIM(16),(u16)(W->selectedEquipRow==2?21:20),0); \
    if(CHILD(17)!=0) animSetStateAndDelay(ANIM(17),(u16)(W->selectedEquipRow==3?21:20),0); \
    animSetStateAndDelay(ANIM(18),(u16)(W->selectedEquipRow==4?21:20),0); \
} while(0)
#define RELEASE_BASE() do { menuDestroyChildAtIndex(task,12); menuDestroyChildAtIndex(task,18); menuDestroyChildAtIndex(task,10); menuDestroyChildAtIndex(task,11); } while(0)
#define REFRESH_PERSON() do { \
    wshopLoadPartyAndShipStatus(); wshopRefreshAvailableItemCount((s16)W->selectedItemOrEntryId); \
    if(wshopUpdateMemberEquipRowBrightness(task)!=0) W->selectedEquipRow=4; \
} while(0)
#define REFRESH_SHIP() do { \
    shipFillStatsWithActiveCrew(&lbl_8030B4D4.prefix.shipStats,(WshopShipView *)&gameState.ship); wshopRefreshShipStatus(); wshopRefreshAvailableItemCount((s16)W->selectedItemOrEntryId); \
} while(0)

/* NON_MATCHING: wshopDrawTransactionQuantity - Named coordinate/pointer and inline-expression probes retain short-coordinate narrowing and quantity/animation register differences; callees consume the same signed low halfwords. */
void wshopDrawTransactionQuantity(UnkTask *task,u16 childIndex,f32 quantityY)
{
    DRAW_QUANTITY(childIndex,quantityY);
}

__declspec(section ".sdata2") const u8 wshopQuantityPrefix[4]="\x81\x7E";

/* NON_MATCHING: shopBuyMenuUpdate - Five source rounds retain register, branch-sharing and generated-table differences; all27 states, purchase/equipment paths, call ordering and fresh/captured values were reviewed. */
void shopBuyMenuUpdate(UnkTask *task)
{
    Child *grid;
    const Layout *layout;
    u16 previousRow,previousColumn,previousElement;
    u32 equippedCount;
    s32 rowIndex,memberOrSlotIndex,category,scanIndex;
    u8 previousSelection,delay;
    f32 brightness,quantityY;
    switch(W->submenuState) {
    case 0:
        wshopLoadPartyAndShipStatus(); wshopBuildBuyItemList(task); VISIBLE(4,1); VISIBLE(5,1);
        W->children[7]=wshopCreateHelpPanel(task,-4450.0f);
        W->children[8]=wshopCreateBuyItemList(task);
        W->children[9]=wshopCreateItemComparisonPanel(task);
        W->children[2]=wshopCreateTransactionTotalsPanel(task,0); VISIBLE(2,1);
        GRID->pageOrElementIndex=0; GRID->selectedRow=0; W->quantityOrEntryIndex=1; W->submenuState=1;
        GRID_POSITION(CHILD(8));
        /* fall through */
    case 1:
        SLIDE_XY(7,24.0f,384.0f,-1,0);
        wshopSetHelpText(itemGetHelpText(CURRENT(CHILD(8))->itemId));
        SLIDE(8,240.0f,-1,0);
        wshopSlideInItemComparison(CHILD(9),(u16)CURRENT(CHILD(8))->itemId);
        W->submenuState=2; break;
    case 2:
        if(menuAnimIsActive(ANIM(7))==0 || (BUTTONS&0x100)) {
            finishAllChildAnimations(task); BROWSE_CURSOR(); W->submenuState=3;
        }
        break;
    case 3:
        grid=CHILD(8); previousRow=grid->grid->pageOrElementIndex; previousColumn=grid->grid->selectedRow;
        if(INPUT(1)) {
            W->submenuState=24; CHILD(8)->cursor->state=0; wshopPlaySound(5); goto browse_position;
        } else if(INPUT(4)) {
            if(grid->grid->selectedRow==0) {
                grid->grid->selectedRow=5;
                for(scanIndex=0;scanIndex<6-grid->grid->selectedRow;scanIndex++) {
                    if(CURRENT(grid)->itemId!=-1) break;
                    grid->grid->selectedRow--;
                }
            } else grid->grid->selectedRow--;
            goto browse_changed;
        } else if(INPUT(5)) {
            grid->grid->selectedRow++;
            if(grid->grid->selectedRow==6) grid->grid->selectedRow=0;
            if(CURRENT(grid)->itemId==-1) grid->grid->selectedRow=0;
            goto browse_changed;
        } else if(INPUT(6)) {
            if(grid->grid->pageOrElementIndex==0) grid->grid->pageOrElementIndex=INVENTORY->pageCount;
            grid->grid->pageOrElementIndex--;
            if(previousRow!=grid->grid->pageOrElementIndex) CHILD(8)->cursor->pulseAngle=0;
        } else if(INPUT(7)) {
            grid->grid->pageOrElementIndex++;
            if(grid->grid->pageOrElementIndex==INVENTORY->pageCount) grid->grid->pageOrElementIndex=0;
            if(previousRow!=grid->grid->pageOrElementIndex) CHILD(8)->cursor->pulseAngle=0;
        } else goto browse_confirm;
        if(CURRENT(grid)->itemId==-1) for(scanIndex=0;scanIndex<6-grid->grid->selectedRow;scanIndex++) {
            if(CURRENT(grid)->itemId!=-1) break;
            grid->grid->selectedRow--;
        }
browse_changed:
        if(previousRow!=grid->grid->pageOrElementIndex || previousColumn!=grid->grid->selectedRow) wshopPlaySound(4);
        grid=CHILD(8); wshopSetComparisonItem(CHILD(9),(u16)CURRENT(grid)->itemId); grid->grid->pulseAngle=0;
        goto browse_position;
browse_confirm:
        if(BUTTONS&0x100) {
            if(CURRENT(CHILD(8))->unavailable==0) {
                W->selectedItemOrEntryId=(u16)CURRENT(CHILD(8))->itemId;
                wshopRefreshAvailableItemCount((s16)W->selectedItemOrEntryId); W->quantityOrEntryIndex=1; UPDATE_COST();
                SLIDE(9,-624.0f,-1,0); VISIBLE(2,0); SLIDE(2,-8.0f,-1,1);
                CHILD(8)->cursor->state=0; wshopReplaceSound(2); W->submenuState=4;
            } else wshopReplaceSound(3);
        }
browse_position:
        GRID_POSITION(CHILD(8));
        wshopSetHelpText(itemGetHelpText(CURRENT(CHILD(8))->itemId));
        break;
    case 4:
        if(menuAnimIsActive(ANIM(2))==0 && menuAnimIsActive(ANIM(9))==0) {
            W->submenuState=5; VISIBLE(9,1); GRID->highlightStyle=1;
        } else if(BUTTONS&0x100) finishAllChildAnimations(task);
        break;
    case 5:
        if(INPUT(1)) {
            W->submenuState=9; wshopPlaySound(5);
hide_confirm:
            GRID->highlightStyle=0; VISIBLE(9,0); SLIDE(9,-8.0f,-1,2); SLIDE(2,-240.0f,-1,0);
            break;
        } else if(INPUT(4)) W->quantityOrEntryIndex=(u8)itemAdjustPurchaseQuantity(8,(u8)W->quantityOrEntryIndex,W->selectedItemOrEntryId);
        else if(INPUT(5)) W->quantityOrEntryIndex=(u8)itemAdjustPurchaseQuantity(4,(u8)W->quantityOrEntryIndex,W->selectedItemOrEntryId);
        else if(INPUT(6)) W->quantityOrEntryIndex=(u8)itemAdjustPurchaseQuantity(1,(u8)W->quantityOrEntryIndex,W->selectedItemOrEntryId);
        else if(INPUT(7)) W->quantityOrEntryIndex=(u8)itemAdjustPurchaseQuantity(2,(u8)W->quantityOrEntryIndex,W->selectedItemOrEntryId);
        else if(BUTTONS&0x100) {
            W->submenuState=6; GRID->highlightStyle=255; wshopPlaySound(2); wshopReplaceSound(25);
        }
        quantityY=(f32)(GRID->selectedRow*24+12);
        DRAW_QUANTITY(8,quantityY); UPDATE_COST(); wshopSetMoneyTransferStep(task);
        break;
    case 6:
        if(BUTTONS&0x100) {
            gameState.money-=W->pendingMoney; W->pendingMoney=0;
        } else if(W->pendingMoney<=W->moneyTransferStep) {
            gameState.money-=W->pendingMoney; W->pendingMoney=0;
        } else { W->pendingMoney-=W->moneyTransferStep; gameState.money-=W->moneyTransferStep; }
        if(W->pendingMoney==0) {
            itemAddToInventory((s16)W->selectedItemOrEntryId,(u8)W->quantityOrEntryIndex); wshopBuildBuyItemList(task);
            W->submenuState=7; wshopReplaceSound(24); W->moneyTransferStep=0;
        }
        break;
    case 7:
        W->equippableMembers[3]=-1; W->equippableMembers[2]=-1; W->equippableMembers[1]=-1; W->equippableMembers[0]=-1; W->equippableMemberCount=0;
        W->children[17]=0; W->children[16]=0; W->children[15]=0; W->children[14]=0;
        wshopRefreshAvailableItemCount((s16)W->selectedItemOrEntryId);
        W->originalEquipment[0][0]=W->originalEquipment[0][1]=W->originalEquipment[0][2]=W->originalEquipment[0][3]=0;
        W->originalEquipment[1][0]=W->originalEquipment[1][1]=W->originalEquipment[1][2]=W->originalEquipment[1][3]=0;
        W->originalEquipment[2][0]=W->originalEquipment[2][1]=W->originalEquipment[2][2]=W->originalEquipment[2][3]=0;
        W->originalEquipment[3][0]=W->originalEquipment[3][1]=W->originalEquipment[3][2]=W->originalEquipment[3][3]=0;
        switch(itemGetCategory((s16)W->selectedItemOrEntryId)) {
        case 0:
            if(wshopCountEquippableMembers((s16)W->selectedItemOrEntryId)!=0) {
                W->equippableMembers[0]=wshopFindEquippableMember((s16)W->selectedItemOrEntryId);
                W->originalWeaponElement=wshopGetMemberWeaponElement((u8)W->equippableMembers[0]); W->equippableMemberCount=1; OPEN_PREVIEW();
            } else W->submenuState=10;
            break;
        case 1: case 2:
            W->selectedEquipRow=0;
            for(rowIndex=0;rowIndex<4;rowIndex++) {
                if(itemGetEquipAvailability(SHOP->work->members[rowIndex].characterId,(s16)W->selectedItemOrEntryId)!=0) {
                    W->equippableMembers[W->equippableMemberCount]=(s8)rowIndex;
                    W->originalEquipment[rowIndex][0]=SHOP->work->members[rowIndex].weapon;
                    W->originalEquipment[rowIndex][1]=SHOP->work->members[rowIndex].armor;
                    W->originalEquipment[rowIndex][2]=SHOP->work->members[rowIndex].accessory;
                    W->equippableMemberCount++;
                    if(wshopSlotHasEquippedItem((s16)W->selectedItemOrEntryId,(u8)rowIndex)!=0) W->selectedEquipRow++;
                }
            }
            if(W->selectedEquipRow==W->equippableMemberCount) W->selectedEquipRow=4;
            if(W->equippableMemberCount==0) W->submenuState=10; else { OPEN_PREVIEW(); }
            break;
        case 5: case 6:
            if((lbl_80310A1C.unk6>=0 && lbl_80310A1C.unk6<5) || lbl_80310A1C.unk6==12) W->submenuState=10;
            else if(itemGetEquipAvailability(0,(s16)W->selectedItemOrEntryId)==2 && gameState.ship.id!=-1) { OPEN_PREVIEW(); }
            else W->submenuState=10;
            break;
        case 3: case 4: case 7: W->submenuState=10; break;
        }
        break;
    case 8:
        if(menuAnimIsActive(ANIM(2))!=0) {
            if(!(BUTTONS&0x100)) break;
            finishAllChildAnimations(task);
        }
        switch(itemGetCategory((s16)W->selectedItemOrEntryId)) {
        case 0:
            SHOW_BASE(); W->selectedEquipRow=0;
            W->children[12]=wshopCreateItemQuantityPanel(task); W->children[18]=wshopCreateEmptyMemberPanel(task);
            W->children[10]=wshopCreateEquipmentComparisonPair(task,0,W->equippableMembers[0]); W->children[11]=wshopCreateEquipmentComparisonPair(task,1,W->equippableMembers[0]);
            W->children[13]=wshopCreateMemberStatusPanel(task,0,W->equippableMembers[0]); SLIDE(13,-8.0f,4,2);
            W->originalEquipment[0][0]=SHOP->work->members[W->equippableMembers[0]].weapon;
            WshopEquipMakeParameta((s16)W->selectedItemOrEntryId,W->equippableMembers[0]); W->children[14]=wshopCreateElementSelector(task);
            CHILD(14)->grid->pageOrElementIndex=wshopStepOwnedWeaponElement(0,wshopGetMemberWeaponElement((u8)W->equippableMembers[0]));
            W->equipmentChanged[W->equippableMembers[0]]=0; SLIDE(14,-8.0f,4,4);
            SLIDE(12,-8.0f,5,0); SLIDE(18,-8.0f,5,6); PREVIEW_SIDES_IN(); W->submenuState=11;
            break;
        case 1: case 2:
            SHOW_BASE(); W->children[12]=wshopCreateItemQuantityPanel(task); W->children[18]=wshopCreateEmptyMemberPanel(task);
            W->equipmentChanged[3]=0; W->equipmentChanged[2]=0; W->equipmentChanged[1]=0; W->equipmentChanged[0]=0;
            equippedCount=0; layout=wshopEquipPreviewRowLayout;
            for(rowIndex=0;rowIndex<W->equippableMemberCount;rowIndex++,layout++) {
                if(wshopSlotHasEquippedItem((s16)W->selectedItemOrEntryId,(u8)W->equippableMembers[rowIndex])!=0) { brightness=0.7f; equippedCount++; }
                else brightness=1.0f;
                WshopEquipMakeParameta((s16)W->selectedItemOrEntryId,W->equippableMembers[rowIndex]);
                W->children[layout->childIndex]=wshopCreateMemberStatusPanelWithBrightness(task,(u16)rowIndex,W->equippableMembers[rowIndex],brightness);
                SLIDE(layout->childIndex,layout->openX,4,(u16)(2+rowIndex*2));
            }
            if(equippedCount==W->equippableMemberCount) { W->selectedEquipRow=4; rowIndex=0; }
            else {
                for(rowIndex=0;rowIndex<W->equippableMemberCount;rowIndex++) if(wshopSlotHasEquippedItem((s16)W->selectedItemOrEntryId,(u8)W->equippableMembers[rowIndex])==0) break;
                W->selectedEquipRow=(u8)rowIndex;
            }
            W->children[10]=wshopCreateEquipmentComparisonPair(task,0,W->equippableMembers[rowIndex]); W->children[11]=wshopCreateEquipmentComparisonPair(task,1,W->equippableMembers[rowIndex]);
            delay=(u8)(W->equippableMemberCount*2+2); SLIDE(12,-8.0f,5,0); SLIDE(18,-8.0f,5,delay);
            PREVIEW_SIDES_IN(); W->submenuState=15;
            break;
        case 5:
            W->shipAccessoryMode=0; W->selectedEquipRow=0; W->equipmentChanged[3]=0; W->equipmentChanged[2]=0; W->equipmentChanged[1]=0; W->equipmentChanged[0]=0;
            W->children[10]=wshopCreateEquipmentComparisonPair(task,2,(u16)wshopGetCannonType((s16)W->selectedItemOrEntryId));
            W->children[11]=wshopCreateEquipmentComparisonPair(task,3,(u16)wshopGetCannonType((s16)W->selectedItemOrEntryId));
            W->originalEquipment[0][0]=SHOP->work->cannons[0].item; W->originalEquipment[0][1]=SHOP->work->cannons[1].item;
            W->originalEquipment[0][2]=SHOP->work->cannons[2].item; W->originalEquipment[0][3]=SHOP->work->cannons[3].item;
            WshopEquipMakeParametaS((s16)W->selectedItemOrEntryId,0); WshopEquipMakeParametaS((s16)W->selectedItemOrEntryId,1);
            WshopEquipMakeParametaS((s16)W->selectedItemOrEntryId,2); WshopEquipMakeParametaS((s16)W->selectedItemOrEntryId,3);
            layout=wshopEquipPreviewRowLayout;
            for(rowIndex=0;rowIndex<4;rowIndex++,layout++) {
                brightness=gameState.ship.accessories[rowIndex]==W->selectedItemOrEntryId?0.7f:1.0f;
                W->children[layout->childIndex]=wshopCreateShipSlotPanel(task,(u16)rowIndex,0,brightness);
                SLIDE(layout->childIndex,layout->openX,4,(u16)(2+rowIndex*2));
            }
            goto ship_preview_common;
        case 6:
            W->selectedEquipRow=0; W->shipAccessoryMode=1; W->equipmentChanged[3]=0; W->equipmentChanged[2]=0; W->equipmentChanged[1]=0; W->equipmentChanged[0]=0;
            W->children[10]=wshopCreateEquipmentComparisonPair(task,4,0); W->children[11]=wshopCreateEquipmentComparisonPair(task,5,0);
            W->originalEquipment[0][0]=SHOP->work->shipAccessories[0]; W->originalEquipment[0][1]=SHOP->work->shipAccessories[1]; W->originalEquipment[0][2]=SHOP->work->shipAccessories[2];
            WshopEquipMakeParametaS((s16)W->selectedItemOrEntryId,0); WshopEquipMakeParametaS((s16)W->selectedItemOrEntryId,1); WshopEquipMakeParametaS((s16)W->selectedItemOrEntryId,2);
            layout=wshopEquipPreviewRowLayout;
            for(rowIndex=0;rowIndex<3;rowIndex++,layout++) {
                brightness=gameState.ship.cannons[rowIndex]==W->selectedItemOrEntryId?0.7f:1.0f;
                W->children[layout->childIndex]=wshopCreateShipSlotPanel(task,(u16)rowIndex,1,brightness);
                SLIDE(layout->childIndex,layout->openX,4,(u16)(2+rowIndex*2));
            }
ship_preview_common:
            SHOW_BASE(); W->children[12]=wshopCreateItemQuantityPanel(task); W->children[18]=wshopCreateEmptyMemberPanel(task);
            SLIDE(12,-8.0f,5,0); SLIDE(18,-8.0f,5,(u8)(rowIndex*2+2)); PREVIEW_SIDES_IN(); W->submenuState=19;
            break;
        case 3: case 4: case 7: W->selectedEquipRow=0; W->submenuState=10; break;
        }
        if(BUTTONS&0x100) finishAllChildAnimations(task);
        break;
    case 10: W->submenuState=9; goto hide_confirm;
    case 9:
        if(INPUT(1)||(BUTTONS&0x200)) { finishAllChildAnimations(task); goto confirm_closed; }
        if(menuAnimIsActive(ANIM(2))==0 && menuAnimIsActive(ANIM(9))==0) {
confirm_closed:
            VISIBLE(2,1); W->submenuState=3; BROWSE_CURSOR();
        }
        break;
    case 11:
        if(menuAnimIsActive(ANIM(18))==0 && menuAnimIsActive(CHILD(11)->secondaryAnimation)==0) {
            goto weapon_ready;
        } else if(BUTTONS&0x100) {
            finishAllChildAnimations(task);
weapon_ready:
            W->submenuState=12; if(wshopUpdateMemberEquipRowBrightness(task)!=0) W->selectedEquipRow=4;
        }
        break;
    case 12:
        if(BUTTONS&0x200) {
            if(W->selectedEquipRow==4) break;
            CHILD(14)->cursor->state=1; W->equipmentChanged[W->equippableMembers[0]]=0;
            SHOP->comparisons->members[W->equippableMembers[0]].after.weaponElement=-1;
            wshopEquipMemberItem((u16)W->originalEquipment[0][0],(u8)W->equippableMembers[0]); wshopSetMemberWeaponElement((u8)W->equippableMembers[0],W->originalWeaponElement);
            wshopLoadPartyAndShipStatus(); wshopRefreshAvailableItemCount((s16)W->selectedItemOrEntryId); wshopUpdateMemberEquipRowBrightness(task);
        } else if(BUTTONS&0x100) {
            if(W->selectedEquipRow<4) {
                if(W->availableCount==0 || CHILD(14)->cursor->state==0) { wshopReplaceSound(3); break; }
                wshopEquipMemberItem(W->selectedItemOrEntryId,(u8)W->equippableMembers[0]);
                if((s8)inventoryGetOwnedItemMask()!=0) {
                    wshopSetMemberWeaponElement((u8)W->equippableMembers[0],(s8)CHILD(14)->grid->pageOrElementIndex);
                    SHOP->comparisons->members[W->equippableMembers[0]].after.weaponElement=CHILD(14)->grid->pageOrElementIndex; W->equipmentChanged[W->equippableMembers[0]]=1;
                } else {
                    wshopSetMemberWeaponElement((u8)W->equippableMembers[0],W->originalWeaponElement);
                    SHOP->comparisons->members[W->equippableMembers[0]].after.weaponElement=(u8)W->originalWeaponElement; W->equipmentChanged[W->equippableMembers[0]]=1;
                }
                REFRESH_PERSON(); wshopReplaceSound(22); HIGHLIGHT_ROWS(); CHILD(14)->cursor->state=0;
            } else if(W->selectedEquipRow==4) {
                wshopReplaceSound(2); SLIDE(13,-348.0f,5,4); SLIDE(14,-348.0f,5,2);
                SLIDE(12,-348.0f,5,6); SLIDE(18,-348.0f,5,0); PREVIEW_SIDES_OUT(); W->submenuState=14;
            }
        } else {
            if(wshopUpdateMemberEquipSelection(task)!=0) break;
            if(INPUT(6)) {
                if(W->selectedEquipRow!=0 || CHILD(14)->cursor->state==0 || W->originalEquipment[0][0]!=SHOP->work->members[W->equippableMembers[0]].weapon) break;
                previousElement=CHILD(14)->grid->pageOrElementIndex;
                CHILD(14)->grid->pageOrElementIndex=wshopStepOwnedWeaponElement(-1,(u8)previousElement);
                if(previousElement!=CHILD(14)->grid->pageOrElementIndex) wshopPlaySound(0);
            } else if(INPUT(7)) {
                if(W->selectedEquipRow!=0 || CHILD(14)->cursor->state==0 || W->originalEquipment[0][0]!=SHOP->work->members[W->equippableMembers[0]].weapon) break;
                previousElement=CHILD(14)->grid->pageOrElementIndex;
                CHILD(14)->grid->pageOrElementIndex=wshopStepOwnedWeaponElement(1,(u8)previousElement);
                if(previousElement!=CHILD(14)->grid->pageOrElementIndex) wshopPlaySound(0);
            }
        }
        break;
    case 14:
        if(INPUT(1)||(BUTTONS&0x100)) {
            finishAllChildAnimations(task); RELEASE_BASE(); menuDestroyChildAtIndex(task,13); menuDestroyChildAtIndex(task,14);
            wshopRestoreBuyPanels(task); finishAllChildAnimations(task); W->submenuState=3; BROWSE_CURSOR();
        } else if(menuAnimIsActive(ANIM(10))==0) {
            RELEASE_BASE(); menuDestroyChildAtIndex(task,13); menuDestroyChildAtIndex(task,14); wshopRestoreBuyPanels(task); W->submenuState=23;
        }
        break;
    case 15:
        if(menuAnimIsActive(ANIM(18))==0 && menuAnimIsActive(CHILD(11)->secondaryAnimation)==0) W->submenuState=16;
        else if(BUTTONS&0x100) { finishAllChildAnimations(task); W->submenuState=16; }
        break;
    case 16:
        if(BUTTONS&0x200) {
            if(W->selectedEquipRow==4) break;
            category=itemGetCategory((s16)W->selectedItemOrEntryId);
            if(category==1) {
                memberOrSlotIndex=W->equippableMembers[W->selectedEquipRow]; if(W->selectedItemOrEntryId==W->originalEquipment[memberOrSlotIndex][1]) break;
                W->equipmentChanged[memberOrSlotIndex]=0;
                memberOrSlotIndex=W->equippableMembers[W->selectedEquipRow]; characterSetEquipment1(SHOP->work->members[memberOrSlotIndex].characterId,W->originalEquipment[memberOrSlotIndex][1]);
            } else if(category==2) {
                memberOrSlotIndex=W->equippableMembers[W->selectedEquipRow]; if(W->selectedItemOrEntryId==W->originalEquipment[memberOrSlotIndex][2]) break;
                W->equipmentChanged[memberOrSlotIndex]=0;
                memberOrSlotIndex=W->equippableMembers[W->selectedEquipRow]; charSetEquipment2(SHOP->work->members[memberOrSlotIndex].characterId,W->originalEquipment[memberOrSlotIndex][2]);
            } else break;
person_refreshed:
            REFRESH_PERSON(); wshopUpdateMemberEquipRowBrightness(task);
        } else if(BUTTONS&0x100) {
            if(W->selectedEquipRow<4) {
                if(W->availableCount==0 || wshopSlotHasEquippedItem((s16)W->selectedItemOrEntryId,(u8)W->equippableMembers[W->selectedEquipRow])!=0) { wshopReplaceSound(3); break; }
                W->equipmentChanged[W->equippableMembers[W->selectedEquipRow]]=1;
                wshopEquipMemberItem(W->selectedItemOrEntryId,(u8)W->equippableMembers[W->selectedEquipRow]); wshopReplaceSound(22); goto person_refreshed;
            } else if(W->selectedEquipRow==4) {
                wshopReplaceSound(2); wshopUpdateMemberEquipRowBrightness(task); layout=wshopEquipPreviewRowLayout;
                scanIndex=W->equippableMemberCount*2;
                for(rowIndex=0;rowIndex<W->equippableMemberCount;rowIndex++,layout++,scanIndex-=2) SLIDE(layout->childIndex,layout->closedX,5,(u16)scanIndex);
                delay=(u8)(W->equippableMemberCount*2+2); SLIDE(12,-348.0f,5,delay); SLIDE(18,-348.0f,5,0); PREVIEW_SIDES_OUT(); W->submenuState=17;
            }
        } else if(wshopUpdateMemberEquipSelection(task)!=0) {
            if(W->selectedEquipRow==4) break;
            memberOrSlotIndex=W->equippableMembers[W->selectedEquipRow]; if(memberOrSlotIndex==-1) break;
            ANIM(11)->unk56=memberOrSlotIndex; ANIM(10)->unk56=memberOrSlotIndex;
        }
        break;
    case 17:
        if(INPUT(1)||(BUTTONS&0x100)) {
            finishAllChildAnimations(task); RELEASE_BASE(); for(rowIndex=0;rowIndex<4;rowIndex++) menuDestroyChildAtIndex(task,(u16)(14+rowIndex));
            wshopRestoreBuyPanels(task); finishAllChildAnimations(task); W->submenuState=3; BROWSE_CURSOR();
        } else if(menuAnimIsActive(ANIM(12))==0) {
            RELEASE_BASE(); for(rowIndex=0;rowIndex<4;rowIndex++) menuDestroyChildAtIndex(task,(u16)(14+rowIndex));
            wshopRestoreBuyPanels(task); W->submenuState=3; BROWSE_CURSOR();
        }
        break;
    case 18: W->submenuState=18; break; /* [V] The reference remains in state18. */
    case 19:
        wshopRefreshAvailableItemCount((s16)W->selectedItemOrEntryId);
        if(menuAnimIsActive(ANIM(18))==0 && menuAnimIsActive(CHILD(11)->secondaryAnimation)==0) {
            W->submenuState=20; if(wshopUpdateShipEquipRowBrightness(task)!=0) W->selectedEquipRow=4; wshopUpdateShipEquipRowBrightness(task); HIGHLIGHT_ROWS();
        } else if(BUTTONS&0x100) {
            finishAllChildAnimations(task); W->submenuState=20; if(wshopUpdateShipEquipRowBrightness(task)!=0) W->selectedEquipRow=4; wshopUpdateShipEquipRowBrightness(task); HIGHLIGHT_ROWS();
        }
        break;
    case 20:
        if(INPUT(1)) {
            if(W->selectedEquipRow>=4 || W->equipmentChanged[W->selectedEquipRow]==0) break;
            if(W->shipAccessoryMode==0) gameState.ship.cannons[W->selectedEquipRow]=W->originalEquipment[0][W->selectedEquipRow];
            else gameState.ship.accessories[W->selectedEquipRow]=W->originalEquipment[0][W->selectedEquipRow];
            W->equipmentChanged[W->selectedEquipRow]=0; REFRESH_SHIP(); wshopUpdateShipEquipRowBrightness(task); HIGHLIGHT_ROWS();
        } else if(BUTTONS&0x100) {
            if(W->selectedEquipRow<4) {
                if(W->shipAccessoryMode==0) {
                    if(gameState.ship.cannons[W->selectedEquipRow]==W->selectedItemOrEntryId || W->availableCount==0) { wshopReplaceSound(3); break; }
                    gameState.ship.cannons[W->selectedEquipRow]=W->selectedItemOrEntryId; W->equipmentChanged[W->selectedEquipRow]=1; wshopReplaceSound(22);
                } else {
                    if(gameState.ship.accessories[W->selectedEquipRow]==(s16)W->selectedItemOrEntryId || W->availableCount==0) { wshopReplaceSound(3); break; }
                    gameState.ship.accessories[W->selectedEquipRow]=(s16)W->selectedItemOrEntryId; W->equipmentChanged[W->selectedEquipRow]=1; wshopReplaceSound(22);
                }
                wshopReplaceSound(2); REFRESH_SHIP(); if(wshopUpdateShipEquipRowBrightness(task)!=0) W->selectedEquipRow=4;
                wshopUpdateShipEquipRowBrightness(task); HIGHLIGHT_ROWS();
            } else if(W->selectedEquipRow==4) {
                layout=wshopEquipPreviewRowLayout;
                if(W->shipAccessoryMode==0) {
                    for(rowIndex=0,scanIndex=8;rowIndex<4;rowIndex++,layout++,scanIndex-=2) SLIDE(layout->childIndex,layout->closedX,4,(u16)(scanIndex+2));
                    SLIDE(12,-348.0f,5,12); SLIDE(18,-348.0f,5,0); PREVIEW_SIDES_OUT();
                } else {
                    for(rowIndex=0,scanIndex=6;rowIndex<3;rowIndex++,layout++,scanIndex-=2) SLIDE(layout->childIndex,layout->closedX,4,(u16)(scanIndex+2));
                    SLIDE(12,-348.0f,5,10); SLIDE(18,-348.0f,5,0); PREVIEW_SIDES_OUT();
                }
                W->submenuState=21; wshopReplaceSound(2);
            }
        } else if(INPUT(4)) {
            previousSelection=W->selectedEquipRow;
            if(W->shipAccessoryMode==0) { if(W->selectedEquipRow==0) W->selectedEquipRow=4; else W->selectedEquipRow--; }
            else if(W->selectedEquipRow==0) W->selectedEquipRow=4;
            else if(W->selectedEquipRow==4) W->selectedEquipRow=2; else W->selectedEquipRow--;
            if(W->selectedEquipRow!=4) { memberOrSlotIndex=W->selectedEquipRow; ANIM(11)->unk56=memberOrSlotIndex; ANIM(10)->unk56=memberOrSlotIndex; }
            if(previousSelection!=W->selectedEquipRow) wshopPlaySound(4);
            HIGHLIGHT_ROWS();
        } else if(INPUT(5)) {
            previousSelection=W->selectedEquipRow;
            W->selectedEquipRow++;
            if(W->shipAccessoryMode==0) { if(W->selectedEquipRow==5) W->selectedEquipRow=0; }
            else if(W->selectedEquipRow==3) W->selectedEquipRow=4; else if(W->selectedEquipRow==5) W->selectedEquipRow=0;
            if(W->selectedEquipRow!=4) { memberOrSlotIndex=W->selectedEquipRow; ANIM(11)->unk56=memberOrSlotIndex; ANIM(10)->unk56=memberOrSlotIndex; }
            HIGHLIGHT_ROWS(); if(previousSelection!=W->selectedEquipRow) wshopPlaySound(4);
        }
        break;
    case 21:
        if(INPUT(1)||(BUTTONS&0x100)) finishAllChildAnimations(task);
        else if(menuAnimIsActive(ANIM(12))!=0) break;
        /* [V] The reference releases slot14 twice on this route. */
        RELEASE_BASE(); menuDestroyChildAtIndex(task,14); menuDestroyChildAtIndex(task,14); menuDestroyChildAtIndex(task,15);
        menuDestroyChildAtIndex(task,16); menuDestroyChildAtIndex(task,17); wshopRestoreBuyPanels(task); W->submenuState=23;
        break;
    case 23:
        if(menuAnimIsActive(ANIM(1))==0) { W->submenuState=3; BROWSE_CURSOR(); }
        else if((BUTTONS&0x100)||INPUT(1)) { finishAllChildAnimations(task); W->submenuState=3; BROWSE_CURSOR(); }
        break;
    case 24:
        SLIDE_XY(7,640.0f,480.0f,-1,0); SLIDE(8,648.0f,-1,0);
        SLIDE(9,-624.0f,-1,0); SLIDE_SECOND(9,-624.0f,-1,0); W->submenuState=25;
        /* fall through */
    case 25:
        if(INPUT(1)) goto shop_closed;
        if(menuAnimIsActive(ANIM(7))==0) {
shop_closed:
            menuDestroyChildAtIndex(task,7); menuDestroyChildAtIndex(task,8); menuDestroyChildAtIndex(task,9); menuDestroyChildAtIndex(task,2);
            VISIBLE(4,0); VISIBLE(5,0); W->submenuState=26;
        }
        break;
    case 26: task->unk19[0]=5; break;
    case 13: case 22: break;
    }
}

/* NON_MATCHING: wshopUpdateShipEquipRowBrightness - Initial-flag, branch and scoped-counter forms leave the initial work-load scheduling different; both complete opacity paths retain their original query counts. */
s32 wshopUpdateShipEquipRowBrightness(UnkTask *task)
{
    s32 allUnavailable=0;
    u32 slotIndex,equippedCount;
    switch(itemGetCategory((s16)W->selectedItemOrEntryId)) {
    case 5:
        equippedCount=0;
        if(W->availableCount!=0) {
            if(wshopSlotHasEquippedItem((s16)W->selectedItemOrEntryId,0)!=0) equippedCount=1;
            if(wshopSlotHasEquippedItem((s16)W->selectedItemOrEntryId,1)!=0) equippedCount++;
            if(wshopSlotHasEquippedItem((s16)W->selectedItemOrEntryId,2)!=0) equippedCount++;
            if(wshopSlotHasEquippedItem((s16)W->selectedItemOrEntryId,3)!=0) equippedCount++;
            if(equippedCount!=4) goto available_four;
        }
        allUnavailable=1; ANIM(14)->brightness=0.7f; ANIM(15)->brightness=0.7f;
        ANIM(16)->brightness=0.7f; ANIM(17)->brightness=0.7f;
        break;
available_four:
        for(slotIndex=0;slotIndex<4;slotIndex++) {
            if(wshopSlotHasEquippedItem((s16)W->selectedItemOrEntryId,(u8)slotIndex)!=0) ANIM(14+slotIndex)->brightness=0.7f;
            else ANIM(14+slotIndex)->brightness=1.0f;
        }
        break;
    case 6:
        equippedCount=0;
        if(W->availableCount!=0) {
            if(wshopSlotHasEquippedItem((s16)W->selectedItemOrEntryId,0)!=0) equippedCount=1;
            if(wshopSlotHasEquippedItem((s16)W->selectedItemOrEntryId,1)!=0) equippedCount++;
            if(wshopSlotHasEquippedItem((s16)W->selectedItemOrEntryId,2)!=0) equippedCount++;
            if(equippedCount!=3) goto available_three;
        }
        allUnavailable=1; ANIM(14)->brightness=0.7f; ANIM(15)->brightness=0.7f; ANIM(16)->brightness=0.7f;
        break;
available_three:
        for(slotIndex=0;slotIndex<3;slotIndex++) {
            if(wshopSlotHasEquippedItem((s16)W->selectedItemOrEntryId,(u8)slotIndex)!=0) ANIM(14+slotIndex)->brightness=0.7f;
            else ANIM(14+slotIndex)->brightness=1.0f;
        }
        break;
    }
    return allUnavailable;
}

/* NON_MATCHING: wshopUpdateMemberEquipRowBrightness - Counter, pointer and declaration-order forms retain actor-list/opacity loop registers and initial scheduling. */
s32 wshopUpdateMemberEquipRowBrightness(UnkTask *task)
{
    s32 allUnavailable=0;
    u32 equippedCount=0,rowIndex;
    Work *work;
    for(rowIndex=0;(work=W),rowIndex<work->equippableMemberCount;rowIndex++) {
        if(wshopSlotHasEquippedItem((s16)work->selectedItemOrEntryId,(u8)work->equippableMembers[rowIndex])!=0) {
            ANIM(14+rowIndex)->brightness=0.7f;
            equippedCount++;
            if(equippedCount==W->equippableMemberCount) allUnavailable=1;
        } else if(W->availableCount!=0) ANIM(14+rowIndex)->brightness=1.0f;
        else { ANIM(14+rowIndex)->brightness=0.7f; allUnavailable=1; }
    }
    return allUnavailable;
}

/* NON_MATCHING: wshopUpdateMemberEquipSelection - Ternary and explicit command assignments plus loop-counter forms retain cursor/command registers; null-row skipping and all five highlight updates were reviewed. */
s32 wshopUpdateMemberEquipSelection(UnkTask *task)
{
    u32 previousRow=W->selectedEquipRow;
    s32 navigationPressed=0;
    u16 animationState;
    u32 probeCount;
    if(INPUT(4)) {
        navigationPressed=1;
        if(W->selectedEquipRow==0) W->selectedEquipRow=4; else W->selectedEquipRow--;
        if(CHILD(14+W->selectedEquipRow)==0) for(probeCount=0;probeCount<5;probeCount++) {
            if(CHILD(14+W->selectedEquipRow)!=0) break;
            if(W->selectedEquipRow==0) W->selectedEquipRow=5; else W->selectedEquipRow--;
        }
    } else if(INPUT(5)) {
        navigationPressed=1; W->selectedEquipRow++;
        if(W->selectedEquipRow==5) W->selectedEquipRow=0;
        if(CHILD(14+W->selectedEquipRow)==0) for(probeCount=0;probeCount<5;probeCount++) {
            if(CHILD(14+W->selectedEquipRow)!=0) break;
            W->selectedEquipRow++; if(W->selectedEquipRow==5) W->selectedEquipRow=0;
        }
    }
    if(previousRow!=W->selectedEquipRow) wshopPlaySound(0);
    animationState=20; if(W->selectedEquipRow==0) animationState=21;
    animSetStateAndDelay(ANIM(14),animationState,0);
    if(CHILD(15)!=0) {
        animationState=20; if(W->selectedEquipRow==1) animationState=21;
        animSetStateAndDelay(ANIM(15),animationState,0);
    }
    if(CHILD(16)!=0) {
        animationState=20; if(W->selectedEquipRow==2) animationState=21;
        animSetStateAndDelay(ANIM(16),animationState,0);
    }
    if(CHILD(17)!=0) {
        animationState=20; if(W->selectedEquipRow==3) animationState=21;
        animSetStateAndDelay(ANIM(17),animationState,0);
    }
    animationState=20; if(W->selectedEquipRow==4) animationState=21;
    animSetStateAndDelay(ANIM(18),animationState,0);
    return navigationPressed;
}

void wshopRestoreBuyPanels(UnkTask *task)
{
    VISIBLE(0,0); VISIBLE(3,0); VISIBLE(1,0); VISIBLE(8,0); VISIBLE(7,0); VISIBLE(0,0);
    SLIDE(0,-8.0f,4,0);
    VISIBLE(3,0); SLIDE(3,-8.0f,4,1);
    VISIBLE(1,0); SLIDE(1,-8.0f,4,2);
    VISIBLE(8,0); SLIDE(8,240.0f,-1,0);
    VISIBLE(7,0); SLIDE_XY(7,24.0f,384.0f,-1,1);
    VISIBLE(9,0); SLIDE(9,-8.0f,-1,1);
    CHILD(9)->panelState->unk8=65535; GRID->highlightStyle=0;
}

/* NON_MATCHING: wshopBuildBuyItemList - Index-before-count initialization matches counter setup; three address/setup probes leave only the shop/player r4/r5 base-register swap. All 48 slots, signed division and both price queries were checked against the original instructions. */
void wshopBuildBuyItemList(UnkTask *task)
{
    WshopStockView *shop=&lbl_802EC0A0[lbl_803473BC];
    WshopBuyPlayerView *player=(WshopBuyPlayerView *)(&gameState);
    u32 stockIndex,itemCount;
    s16 itemId;
    s8 unavailable;
    stockIndex=0;
    itemCount=0;
    for(;stockIndex<48;stockIndex++) {
        if(shop->itemIds[stockIndex]!=-1) {
            INVENTORY->entries[stockIndex].itemId=shop->itemIds[stockIndex];
            INVENTORY->entries[stockIndex].category=(s8)itemGetCategory(shop->itemIds[stockIndex]);
            itemId=(s16)(u16)shop->itemIds[stockIndex];
            if((u16)itemGetPrice(itemId)==0) unavailable=1;
            else if((s32)player->currency/(u16)itemGetPrice(itemId)==0) unavailable=1;
            else if((s8)inventoryGetItemCount(itemId)==99) unavailable=1;
            else unavailable=0;
            INVENTORY->entries[stockIndex].unavailable=unavailable; itemCount++;
        } else {
            INVENTORY->entries[stockIndex].category=-1; INVENTORY->entries[stockIndex].itemId=-1; INVENTORY->entries[stockIndex].unavailable=-1;
        }
    }
    INVENTORY->entryCount=(u16)itemCount;
    INVENTORY->pageCount=(u16)(itemCount/6+(itemCount%6!=0));
}

/* NON_MATCHING: wshopStepOwnedWeaponElement - Five new loop, bit-width, mask-aware and declaration forms retain register/test scheduling differences; the complete six-bit mask service and all six selection probes were reviewed. */
u8 wshopStepOwnedWeaponElement(s8 step, u8 currentElement)
{
    s32 ownedElementMask = (s8)inventoryGetOwnedItemMask();
    s32 elementIndex, probeCount;
    s32 elementStep;

    if (ownedElementMask == 0) return 0;
    elementStep = step;
    elementIndex = (s8)currentElement + elementStep;
    if (elementIndex < 0) elementIndex = 5;
    if (elementIndex >= 6) elementIndex = 0;
    for (probeCount = 0; probeCount < 6; probeCount++) {
        if (elementIndex == 7) elementIndex = 0;
        /* [V] The complete inventory mask service sets only bits0..5. With the
         * reference low-six-bit shift count, all other positions miss. */
        if (((u32)elementIndex & 63) < 6 &&
            (ownedElementMask & (1U << ((u32)elementIndex & 63)))) return (u8)elementIndex;
        elementIndex += elementStep;
    }
    return currentElement;
}

u8 itemAdjustPurchaseQuantity(s32 direction,u8 quantity,u16 itemId)
{
    u32 purchaseLimit=((u32)gameState.money)/(u16)itemGetPrice((s16)itemId);
    u32 stackSpace,newQuantity;
    if(purchaseLimit==0) return 0;
    if(purchaseLimit>99) purchaseLimit=99;
    stackSpace=99-(s8)inventoryGetItemCount((s16)itemId);
    if(purchaseLimit>stackSpace) purchaseLimit=stackSpace;
    newQuantity=quantity;
    switch(direction) {
    case 4: if(newQuantity>1) newQuantity--; break;
    case 8: if(newQuantity<purchaseLimit) newQuantity++; break;
    case 1:
        if(purchaseLimit+1<10) newQuantity=1;
        else { if(newQuantity<10) newQuantity=1; else newQuantity-=10; if(newQuantity==0) newQuantity=1; }
        break;
    case 2:
        if(purchaseLimit+1<10) newQuantity=purchaseLimit;
        else { newQuantity+=10; if(newQuantity>=purchaseLimit+1) newQuantity=purchaseLimit; }
        break;
    }
    if(newQuantity!=quantity) wshopPlaySound(0);
    return (u8)newQuantity;
}

void wshopUpdateListCursorPosition(Child *list)
{
    GRID_POSITION(list);
}

UnkTask *wshopCreateBackdrop(UnkTask *parent)
{
    UnkTask *backdrop=taskCreateAfterPrevious(parent,wshopBackdropTask);
    backdrop->unk24=fn_801E1A74(1,6);
    ((WshopBackdropWork *)backdrop->unk24)->unk4=(s8)lbl_8030B4D4.fields.unk2D0;
    return backdrop;
}

__declspec(section ".rodata") const Layout wshopEquipPreviewRowLayout[4]={
    {14,0,-8.0f,-348.0f},{15,0,-8.0f,-348.0f},{16,0,-8.0f,-348.0f},{17,0,-8.0f,-348.0f}
};
