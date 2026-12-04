#include "game/shop/wshop_utils.h"
#include "game/system/game_state.h"

/* [V] Full reference 801C0814-801C3050, owned control tables/diagnostics
 * 802C3A68-802C3B70, fallback text 802EE634 and the two zero-state banks.
 * [I] Original declarations remain unknown. */
typedef WshopInventoryEntry Entry;
typedef WshopCharacterView Person;
typedef WshopCharacterStatsView BattleActor;
typedef WshopMemberStatus Actor;
typedef WshopWork Work;
typedef WshopItemDescriptor Descriptor;
typedef WshopMemberStatValues ActorValues;
typedef WshopMemberComparison ActorCompare;
typedef WshopShipStatValues ShipValues;
typedef WshopShipComparison ShipCompare;

const u32 wshopButtonMasks[18] = {
    0,0x200,0x100,0x1000,8,4,1,2,0x10,0x800,0x400,0,0,0,0,0,0x20,0x40
};
const s8 wshopSoundTable[28][2] = {
    {5,0},{5,1},{6,2},{7,3},{2,4},{2,5},{2,6},{2,7},{2,8},{2,9},
    {2,10},{4,11},{4,12},{15,13},{4,14},{4,15},{4,16},{3,17},
    {3,18},{2,19},{3,20},{3,21},{3,22},{3,23},{4,24},{4,25},{3,26},{0,0}
};
const char wshopPlayerStatusIndexError[] = "WshopGetPlayerStatusS WorkNumber Error: %s";
const char wshopShipPreviewIndexError[] = "WshopEquipMakeParametaS WorkNumber Error: %s";
const char wshopMemberPreviewIndexError[] = "WshopEquipMakeParameta WorkNumber Error: %s";
char wshopEmptyEquipmentLabel[] = "Nothing Equipped";
u16 wshopButtonRepeatTimers[18];
u32 wshopSoundHandles[2];

extern WshopTaskView *lbl_803471B8;
extern WshopInputView *lbl_80311A60[];
extern WshopBattleView lbl_8030B4D4;
extern WshopCannonDefinitionView lbl_802D7E4C[];
extern WshopShipAccessoryDefinitionView lbl_802D83EC[];
extern void sndStopHandle(u32);
extern u32 sndPlaySequence(s32,s8,s8);
extern void debugPrintf(const char *,...);
extern s32 itemGetCategory(s32),inventoryGetItemCount(s32),inventoryGetCategoryEntryCount(s32);
extern void setCharacterEquipment0AndRecalc(s32,s32),characterSetEquipment1(s32,s32),charSetEquipment2(s32,s32);
extern s32 itemGetEquipAvailability(s32,s32),itemGetEffectValue(s32,s32);
extern void shipRecalcStats(void);
extern void *itemGetName(s32);

#define UNK_SHOP (lbl_803471B8->work)
#define WSHOP_UTILS_BANK(category,bank,count) do { \
    switch (category) { \
    case 0: (bank)=(void *)gameState.inventory.groups.weapons; (count)=80; break; \
    case 1: (bank)=(void *)gameState.inventory.groups.armor; (count)=80; break; \
    case 2: (bank)=(void *)gameState.inventory.groups.accessories; (count)=80; break; \
    case 3: (bank)=(void *)gameState.inventory.groups.items; (count)=80; break; \
    case 4: (bank)=(void *)gameState.inventory.groups.keyItems; (count)=80; break; \
    case 5: (bank)=(void *)gameState.inventory.groups.shipWeapons; (count)=40; break; \
    case 6: (bank)=(void *)gameState.inventory.groups.shipAccessories; (count)=40; break; \
    case 7: (bank)=(void *)gameState.inventory.groups.shipItems; (count)=30; break; \
    } \
} while (0)

#pragma dont_inline on

void wshopSetMoneyTransferStep(UnkTask *task)
{
    Work *work = task->unk24;
    u32 moneyRemaining=work->moneyRemaining;
    if (moneyRemaining > 1000000) work->moneyTransferStep = 100000;
    else if (moneyRemaining > 100000) work->moneyTransferStep = 10000;
    else if (moneyRemaining > 10000) work->moneyTransferStep = 1000;
    else if (moneyRemaining > 1000) work->moneyTransferStep = 100;
    else if (moneyRemaining > 100) work->moneyTransferStep = 10;
    else if (moneyRemaining > 50) work->moneyTransferStep = 5;
    else work->moneyTransferStep = 1;
}

void wshopReplaceSound(s16 index)
{
    u32 handle;
    if (wshopSoundHandles[0] != 0) {
        if (wshopSoundHandles[0] != 0) sndStopHandle(wshopSoundHandles[0]);
        wshopSoundHandles[0] = 0;
    }
    if (index >= 27 || index == -1) handle = 0;
    else handle = sndPlaySequence(wshopSoundTable[index][0],1,wshopSoundTable[index][1]);
    wshopSoundHandles[0] = handle;
}

u32 wshopPlaySound(s16 index)
{
    if (index >= 27 || index == -1) return 0;
    return sndPlaySequence(wshopSoundTable[index][0],1,wshopSoundTable[index][1]);
}

void wshopResetButtonRepeat(void)
{
    s32 i;
    for (i=0;i<18;i++) wshopButtonRepeatTimers[i]=0;
}

s32 inputGetButtonPressWithRepeat(s32 input,s32 index)
{
    WshopInputView *state;
    u32 mask;
    switch (index) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7:
    case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15: case 16: case 17:
        state=lbl_80311A60[input];
        mask=wshopButtonMasks[index];
        if (state->unk0 & mask) {
            if (state->unk8 & mask) { wshopButtonRepeatTimers[index]=10; return 1; }
            if (wshopButtonRepeatTimers[index]!=0) { wshopButtonRepeatTimers[index]--; return 0; }
            wshopButtonRepeatTimers[index]=2;
            return 1;
        }
        wshopButtonRepeatTimers[index]=0;
    }
    return 0;
}

void wshopEquipMemberItem(s16 item,u8 index)
{
    s32 value=item;
    switch (itemGetCategory(value)) {
    case 0: setCharacterEquipment0AndRecalc(UNK_SHOP->members[index].characterId,value); break;
    case 1: characterSetEquipment1(UNK_SHOP->members[index].characterId,value); break;
    case 2: charSetEquipment2(UNK_SHOP->members[index].characterId,value); break;
    }
}

s32 wshopSlotHasEquippedItem(s16 item,u8 index)
{
    Work *work=UNK_SHOP;
    if ((s16)item==work->members[index].weapon) return 1;
    if ((s16)item==work->members[index].armor) return 1;
    if ((s16)item==work->members[index].accessory) return 1;
    if ((s16)item==work->cannons[index].item) return 1;
    return (s16)item==work->shipAccessories[index];
}

u8 wshopFindEquippableMember(s32 item)
{
    u32 i=0;
    do {
        if (itemGetEquipAvailability(UNK_SHOP->members[i].characterId,item)!=0) return i;
        i++;
    } while (i<UNK_SHOP->memberCount);
    return 0;
}

/* NON_MATCHING: wshopCountEquippableMembers - the original retains a multiply of the initially zero count when setting up the scan stride */
u8 wshopCountEquippableMembers(s32 item)
{
    u32 i=0,count=0;
    do {
        if (itemGetEquipAvailability(UNK_SHOP->members[i].characterId,item)!=0) count++;
        i++;
    } while (i<UNK_SHOP->memberCount);
    return count;
}

/* NON_MATCHING: wshopGetAvailableItemCount - party scan counters, record bases and equipment-count branch registers differ */
u8 wshopGetAvailableItemCount(s32 item)
{
    s32 amount,used,i;
    u32 count;
    if ((s16)item==-1) return 0;
    amount=(s8)inventoryGetItemCount(item);
    switch (itemGetCategory(item)) {
    case 0:
        used=0;
        count=(s8)lbl_8030B4D4.memberCount;
        for (i=0;(u32)i<count;i++)
            if (gameState.characters[gameState.party[i]].weaponId==(s16)item) used++;
        amount-=used;
        break;
    case 1:
        used=0;
        count=(s8)lbl_8030B4D4.memberCount;
        for (i=0;(u32)i<count;i++)
            if (gameState.characters[gameState.party[i]].armorId==(s16)item) used++;
        amount-=used;
        break;
    case 2:
        used=0;
        count=(s8)lbl_8030B4D4.memberCount;
        for (i=0;(u32)i<count;i++)
            if (gameState.characters[gameState.party[i]].accessoryId==(s16)item) used++;
        amount-=used;
        break;
    case 5:
        /* [V] The original checks only the first four of five module slots. */
        if (amount==0) break;
        if (UNK_SHOP->cannons[0].item==(s16)item) amount--;
        if (amount==0) break;
        if (UNK_SHOP->cannons[1].item==(s16)item) amount--;
        if (amount==0) break;
        if (UNK_SHOP->cannons[2].item==(s16)item) amount--;
        if (amount==0) break;
        if (UNK_SHOP->cannons[3].item==(s16)item) amount--;
        break;
    case 6:
        if (amount==0) break;
        if (UNK_SHOP->shipAccessories[0]==(s16)item) amount--;
        if (amount==0) break;
        if (UNK_SHOP->shipAccessories[1]==(s16)item) amount--;
        if (amount==0) break;
        if (UNK_SHOP->shipAccessories[2]==(s16)item) amount--;
        break;
    }
    return amount;
}

void wshopRefreshAvailableItemCount(s32 item) { UNK_SHOP->availableCount=wshopGetAvailableItemCount(item); }

void itemRemoveFromInventory(s32 item,s32 quantity)
{
    Entry *entry;
    s32 i;
    Entry *bank;
    s32 count;
    WSHOP_UTILS_BANK(itemGetCategory(item),bank,count);
    entry=bank; i=0;
    do {
        if ((s16)item==entry->item) {
            bank[i].count-=quantity;
            if ((s8)bank[i].count<=0) { bank[i].item=-1; bank[i].count=0; }
            break;
        }
        entry++; i++;
    } while (i<count);
}

void itemAddToInventory(s32 item,s32 quantity)
{
    Entry *bank,*entry;
    s32 bankCapacity,count,i;
    count=(s8)inventoryGetCategoryEntryCount(item);
    WSHOP_UTILS_BANK(itemGetCategory(item),bank,bankCapacity);
    entry=bank; i=0;
    do {
        if ((s16)item==entry->item) {
            bank[i].count+=quantity;
            if ((s8)bank[i].count>=99) bank[i].count=99;
            return;
        }
        i++; entry++;
    } while (i<count);
    i=0; entry=bank;
    do {
        if (entry->item==-1) { bank[i].item=item; bank[i].count=quantity; break; }
        i++; entry++;
    } while (i<count);
}

void wshopLoadPartyAndShipStatus(void)
{
    u32 i=0;
    UNK_SHOP->memberCount=lbl_8030B4D4.memberCount;
    UNK_SHOP->members[0].characterId=UNK_SHOP->members[1].characterId=UNK_SHOP->members[2].characterId=UNK_SHOP->members[3].characterId=-1;
    while (i<UNK_SHOP->memberCount) { WshopGetPlayerStatusS(i); i++; }
    wshopRefreshShipStatus();
}

void WshopGetPlayerStatusS(u8 index)
{
    Person *person;
    BattleActor *stats;
    s32 id;
    u8 value;
    /* [V] This diagnostic keeps the original format and integer argument. */
    if (index>=4) debugPrintf(wshopPlayerStatusIndexError,index);
    value=gameState.party[index];
    id=(s8)value;
    UNK_SHOP->members[index].characterId=value;
    person=(Person *)(&gameState.characters[id]);
    stats=&lbl_8030B4D4.characterStats[id];
    UNK_SHOP->members[index].character=person;
    UNK_SHOP->members[index].level=person->level;
    UNK_SHOP->members[index].currentMP=person->currentMP;
    UNK_SHOP->members[index].maximumMP=person->maximumMP;
    UNK_SHOP->members[index].currentHP=person->currentHP;
    UNK_SHOP->members[index].maximumHP=person->maximumHP;
    UNK_SHOP->members[index].weaponElement=person->weaponElement;
    UNK_SHOP->members[index].weapon=person->weapon;
    UNK_SHOP->members[index].armor=person->armor;
    UNK_SHOP->members[index].accessory=person->accessory;
    UNK_SHOP->members[index].stats[0]=stats->unk52;
    UNK_SHOP->members[index].stats[1]=stats->unk54;
    UNK_SHOP->members[index].stats[2]=stats->unk4A;
    UNK_SHOP->members[index].stats[3]=stats->unk56;
    UNK_SHOP->members[index].stats[4]=stats->unk58;
    UNK_SHOP->members[index].stats[5]=(u16)stats->unk5A;
    UNK_SHOP->members[index].stats[6]=stats->unk50;
}

/* NON_MATCHING: wshopGetShipSlotEquipStatus - mask normalization, signed index/identity conversions and category-range branch placement differ */
s16 wshopGetShipSlotEquipStatus(s32 slot,s32 item)
{
    s32 category=itemGetCategory(item);
    s32 ship;
    WshopCannonDefinitionView *definition;
    inventoryGetItemCount(item);
    ship=gameState.ship.id;
    switch (category) {
    case 5:
        if (ship==-1) return 2;
        definition=&lbl_802D7E4C[(s16)(item-400)];
        if ((1<<(5-ship)) & definition->shipMask) {
            if ((s16)slot==4) { if (definition->cannonType.u==3) return 1; }
            else if (definition->cannonType.u!=3) return gameState.ship.cannons[(s16)slot]==(s16)item;
        }
        break;
    case 6:
        if (ship==-1) return 2;
        if ((1<<(5-ship)) & lbl_802D83EC[(s16)(item-440)].shipMask)
            return gameState.ship.accessories[(s16)slot]==(s16)item;
        break;
    case 3: case 4: break;
    }
    return 2;
}

s32 wshopGetCannonType(s32 item)
{
    if (itemGetCategory(item)!=5) return -1;
    return lbl_802D7E4C[(s16)item-400].cannonType.s;
}

#define WSHOP_UTILS_SHIP_STATS(out,index) do { \
    (out)->stats[0]=UNK_SHOP->cannons[index].unk4; \
    (out)->stats[3]=UNK_SHOP->cannons[index].unk6; \
    (out)->stats[6]=UNK_SHOP->cannons[index].unk8; \
    (out)->stats[5]=UNK_SHOP->cannons[index].unk9; \
    (out)->stats[4]=UNK_SHOP->unk112; \
    (out)->stats[1]=UNK_SHOP->unkCE; (out)->stats[2]=UNK_SHOP->unkD0; \
    (out)->stats[7]=UNK_SHOP->unk114; (out)->stats[8]=UNK_SHOP->unk116; \
} while (0)
#define WSHOP_UTILS_SHIP_ACCESSORY_STATS(out) do { \
    (out)->stats[0]=(out)->stats[3]=(out)->stats[6]=(out)->stats[5]=0; \
    (out)->stats[4]=UNK_SHOP->unk112; \
    (out)->stats[1]=UNK_SHOP->unkCE; (out)->stats[2]=UNK_SHOP->unkD0; \
    (out)->stats[7]=UNK_SHOP->unk114; (out)->stats[8]=UNK_SHOP->unk116; \
} while (0)
#define WSHOP_UTILS_COLOR(out,before,after) do { \
    s32 newValue=(after),oldValue=(before); u32 result; \
    if (oldValue==newValue) result=0xFF201008; \
    else if (oldValue<newValue) result=0xFF00A000; \
    else result=0xFFA00000; \
    (out)=result; \
} while (0)

/* NON_MATCHING: WshopEquipMakeParametaS - work-number, panel and saved-equipment registers and comparison operand scheduling differ */
void WshopEquipMakeParametaS(s32 item,s32 index)
{
    ShipCompare *panel;
    s16 previousItem;
    u32 slotIndex=(u16)index;
    u8 slotByte;
    s32 category;
    if ((u16)index>=4) debugPrintf(wshopShipPreviewIndexError,(u16)index);
    panel=&lbl_803471B8->comparisons->shipSlots[slotIndex];
    if ((s16)item==-1) category=-1;
    else category=itemGetCategory(item);
    switch (category) {
    case 5:
        previousItem=UNK_SHOP->cannons[slotIndex].item;
        wshopFillShipItemDescriptor(&panel->equippedItem,previousItem);
        slotByte=index;
        WSHOP_UTILS_SHIP_STATS(&panel->before,slotByte);
        gameState.ship.cannons[slotIndex]=item;
        shipRecalcStats();
        wshopRefreshShipStatus();
        wshopFillShipItemDescriptor(&panel->candidateItem,item);
        WSHOP_UTILS_SHIP_STATS(&panel->after,slotByte);
        gameState.ship.cannons[slotIndex]=previousItem;
        shipRecalcStats();
        wshopRefreshShipStatus();
        break;
    case 6:
        previousItem=UNK_SHOP->shipAccessories[slotIndex];
        wshopFillShipItemDescriptor(&panel->equippedItem,previousItem);
        WSHOP_UTILS_SHIP_ACCESSORY_STATS(&panel->before);
        gameState.ship.accessories[slotIndex]=item;
        shipRecalcStats();
        wshopRefreshShipStatus();
        wshopFillShipItemDescriptor(&panel->candidateItem,item);
        WSHOP_UTILS_SHIP_ACCESSORY_STATS(&panel->after);
        gameState.ship.accessories[slotIndex]=previousItem;
        shipRecalcStats();
        wshopRefreshShipStatus();
        break;
    default:
        wshopFillShipItemDescriptor(&panel->equippedItem,-1);
        wshopFillShipItemDescriptor(&panel->candidateItem,-1);
        break;
    }
    WSHOP_UTILS_COLOR(panel->before.colors[0],panel->before.stats[0],panel->after.stats[0]);
    WSHOP_UTILS_COLOR(panel->before.colors[1],panel->before.stats[1],panel->after.stats[1]);
    WSHOP_UTILS_COLOR(panel->before.colors[2],panel->before.stats[2],panel->after.stats[2]);
    WSHOP_UTILS_COLOR(panel->before.colors[3],panel->before.stats[3],panel->after.stats[3]);
    WSHOP_UTILS_COLOR(panel->before.colors[4],panel->before.stats[4],panel->after.stats[4]);
    WSHOP_UTILS_COLOR(panel->before.colors[5],panel->after.stats[5],panel->before.stats[5]);
    WSHOP_UTILS_COLOR(panel->before.colors[6],panel->before.stats[6],panel->after.stats[6]);
    WSHOP_UTILS_COLOR(panel->before.colors[7],panel->before.stats[7],panel->after.stats[7]);
    WSHOP_UTILS_COLOR(panel->before.colors[8],panel->before.stats[8],panel->after.stats[8]);
    WSHOP_UTILS_COLOR(panel->after.colors[0],panel->after.stats[0],panel->before.stats[0]);
    WSHOP_UTILS_COLOR(panel->after.colors[1],panel->after.stats[1],panel->before.stats[1]);
    WSHOP_UTILS_COLOR(panel->after.colors[2],panel->after.stats[2],panel->before.stats[2]);
    WSHOP_UTILS_COLOR(panel->after.colors[3],panel->after.stats[3],panel->before.stats[3]);
    WSHOP_UTILS_COLOR(panel->after.colors[4],panel->after.stats[4],panel->before.stats[4]);
    WSHOP_UTILS_COLOR(panel->after.colors[5],panel->before.stats[5],panel->after.stats[5]);
    WSHOP_UTILS_COLOR(panel->after.colors[6],panel->after.stats[6],panel->before.stats[6]);
    WSHOP_UTILS_COLOR(panel->after.colors[7],panel->after.stats[7],panel->before.stats[7]);
    WSHOP_UTILS_COLOR(panel->after.colors[8],panel->after.stats[8],panel->before.stats[8]);
}

void wshopRefreshShipStatus(void)
{
    WshopShipView *ship=(WshopShipView *)(&gameState.ship);
    WshopShipStatsView *stats=&lbl_8030B4D4.shipStats;
    s32 i;
    UNK_SHOP->shipId=ship->shipId;
    UNK_SHOP->unkC8=ship->unk2;
    UNK_SHOP->unkD4=ship->unk14;
    for (i=0;i<5;i++) {
        UNK_SHOP->cannons[i].item=ship->cannons[i];
        UNK_SHOP->cannons[i].unk2=0;
        UNK_SHOP->cannons[i].unk4=stats->cannons[i].unk0;
        UNK_SHOP->cannons[i].unk6=stats->cannons[i].unk2;
        UNK_SHOP->cannons[i].unk8=stats->cannons[i].unk4;
        UNK_SHOP->cannons[i].unk9=stats->cannons[i].unk5;
    }
    UNK_SHOP->shipAccessories[0]=ship->accessories[0];
    UNK_SHOP->shipAccessories[1]=ship->accessories[1];
    UNK_SHOP->shipAccessories[2]=ship->accessories[2];
    UNK_SHOP->unkCE=stats->unk4;
    UNK_SHOP->unkD0=stats->unk6;
    UNK_SHOP->unk112=stats->unk1A;
    UNK_SHOP->unk114=stats->unk8;
    UNK_SHOP->unk116=stats->unk1C;
}

#define WSHOP_UTILS_ACTOR_STATS(out,index) do { \
    (out)->stats[0]=UNK_SHOP->members[index].stats[0]; \
    (out)->stats[1]=UNK_SHOP->members[index].stats[1]; \
    (out)->stats[2]=UNK_SHOP->members[index].stats[2]; \
    (out)->stats[3]=UNK_SHOP->members[index].stats[3]; \
    (out)->stats[4]=UNK_SHOP->members[index].stats[4]; \
    (out)->stats[5]=UNK_SHOP->members[index].stats[5]; \
    (out)->stats[6]=UNK_SHOP->members[index].stats[6]; \
} while (0)

#define WSHOP_UTILS_PREVIEW(equip,apply,withElement) do { \
    wshopFillMemberItemDescriptor(&panel->candidateItem,-1); \
    previousItem=UNK_SHOP->members[slotIndex].equip; \
    wshopFillMemberItemDescriptor(&panel->equippedItem,previousItem); \
    panel->before.item=previousItem; \
    WSHOP_UTILS_ACTOR_STATS(&panel->before,slotIndex); \
    if (withElement) \
        panel->before.weaponElement=((s8)gameState.characters[(u16)(s16)UNK_SHOP->members[(u8)index].characterId].weaponElement); \
    else panel->before.weaponElement=-1; \
    if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)!=0 || (s16)item==-1) { \
        apply(UNK_SHOP->members[slotIndex].characterId,item); \
        WshopGetPlayerStatusS(index); \
        panel->after.item=item; \
        WSHOP_UTILS_ACTOR_STATS(&panel->after,slotIndex); \
        panel->after.weaponElement=-1; \
        apply(UNK_SHOP->members[slotIndex].characterId,previousItem); \
        WshopGetPlayerStatusS(index); \
        if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)!=0) \
            wshopFillMemberItemDescriptor(&panel->candidateItem,item); \
    } \
} while (0)

#define WSHOP_UTILS_ACTOR_COLOR(out,before,after) do { \
    s32 newValue=(after),oldValue=(before); u32 result; \
    if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)==0) result=0x40201008; \
    else if (oldValue==newValue) result=0xFF201008; \
    else if (oldValue<newValue) result=0xFF00A000; \
    else result=0xFFA00000; \
    (out)=result; \
} while (0)

/* NON_MATCHING: WshopEquipMakeParameta - the element-preview lookup uses different scratch registers after a bounded permuter run and three manual probes */
void WshopEquipMakeParameta(s32 item,s32 index)
{
    ActorCompare *panel;
    u32 slotIndex;
    s32 previousItem;
    s32 category;
    if ((u16)index>=4) debugPrintf(wshopMemberPreviewIndexError,(u16)index);
    slotIndex=(u16)index;
    panel=&lbl_803471B8->comparisons->members[slotIndex];
    panel->memberIndex=index;
    if ((s16)item==-1) category=-1;
    else category=itemGetCategory(item);
    switch (category) {
    case 0:
        WSHOP_UTILS_PREVIEW(weapon,setCharacterEquipment0AndRecalc,1);
        break;
    case 1:
        WSHOP_UTILS_PREVIEW(armor,characterSetEquipment1,0);
        break;
    case 2:
        WSHOP_UTILS_PREVIEW(accessory,charSetEquipment2,0);
        break;
    case 5:
    case 6:
        break;
    default:
        wshopFillMemberItemDescriptor(&panel->candidateItem,-1);
        wshopFillMemberItemDescriptor(&panel->equippedItem,-1);
        break;
    }
    {
        s32 oldValue,newValue;
        u32 result;
        newValue=panel->after.stats[0];
        oldValue=panel->before.stats[0];
        if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)==0) result=0x40201008;
        else if (oldValue==newValue) result=0xFF201008;
        else if (oldValue<newValue) result=0xFF00A000;
        else result=0xFFA00000;
        panel->before.colors[0]=result;
    }
    {
        s32 oldValue,newValue;
        u32 result;
        newValue=panel->after.stats[1];
        oldValue=panel->before.stats[1];
        if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)==0) result=0x40201008;
        else if (oldValue==newValue) result=0xFF201008;
        else if (oldValue<newValue) result=0xFF00A000;
        else result=0xFFA00000;
        panel->before.colors[1]=result;
    }
    {
        s32 oldValue,newValue;
        u32 result;
        newValue=panel->after.stats[2];
        oldValue=panel->before.stats[2];
        if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)==0) result=0x40201008;
        else if (oldValue==newValue) result=0xFF201008;
        else if (oldValue<newValue) result=0xFF00A000;
        else result=0xFFA00000;
        panel->before.colors[2]=result;
    }
    {
        s32 oldValue,newValue;
        u32 result;
        newValue=panel->after.stats[3];
        oldValue=panel->before.stats[3];
        if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)==0) result=0x40201008;
        else if (oldValue==newValue) result=0xFF201008;
        else if (oldValue<newValue) result=0xFF00A000;
        else result=0xFFA00000;
        panel->before.colors[3]=result;
    }
    {
        s32 oldValue,newValue;
        u32 result;
        newValue=panel->after.stats[4];
        oldValue=panel->before.stats[4];
        if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)==0) result=0x40201008;
        else if (oldValue==newValue) result=0xFF201008;
        else if (oldValue<newValue) result=0xFF00A000;
        else result=0xFFA00000;
        panel->before.colors[4]=result;
    }
    {
        s32 oldValue,newValue;
        u32 result;
        newValue=panel->after.stats[5];
        oldValue=panel->before.stats[5];
        if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)==0) result=0x40201008;
        else if (oldValue==newValue) result=0xFF201008;
        else if (oldValue<newValue) result=0xFF00A000;
        else result=0xFFA00000;
        panel->before.colors[5]=result;
    }
    {
        s32 oldValue,newValue;
        u32 result;
        newValue=panel->after.stats[6];
        oldValue=panel->before.stats[6];
        if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)==0) result=0x40201008;
        else if (oldValue==newValue) result=0xFF201008;
        else if (oldValue<newValue) result=0xFF00A000;
        else result=0xFFA00000;
        panel->before.colors[6]=result;
    }
    {
        s32 oldValue,newValue;
        u32 result;
        newValue=panel->before.stats[0];
        oldValue=panel->after.stats[0];
        if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)==0) result=0x40201008;
        else if (oldValue==newValue) result=0xFF201008;
        else if (oldValue<newValue) result=0xFF00A000;
        else result=0xFFA00000;
        panel->after.colors[0]=result;
    }
    {
        s32 oldValue,newValue;
        u32 result;
        newValue=panel->before.stats[1];
        oldValue=panel->after.stats[1];
        if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)==0) result=0x40201008;
        else if (oldValue==newValue) result=0xFF201008;
        else if (oldValue<newValue) result=0xFF00A000;
        else result=0xFFA00000;
        panel->after.colors[1]=result;
    }
    {
        s32 oldValue,newValue;
        u32 result;
        newValue=panel->before.stats[2];
        oldValue=panel->after.stats[2];
        if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)==0) result=0x40201008;
        else if (oldValue==newValue) result=0xFF201008;
        else if (oldValue<newValue) result=0xFF00A000;
        else result=0xFFA00000;
        panel->after.colors[2]=result;
    }
    {
        s32 oldValue,newValue;
        u32 result;
        newValue=panel->before.stats[3];
        oldValue=panel->after.stats[3];
        if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)==0) result=0x40201008;
        else if (oldValue==newValue) result=0xFF201008;
        else if (oldValue<newValue) result=0xFF00A000;
        else result=0xFFA00000;
        panel->after.colors[3]=result;
    }
    {
        s32 oldValue,newValue;
        u32 result;
        newValue=panel->before.stats[4];
        oldValue=panel->after.stats[4];
        if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)==0) result=0x40201008;
        else if (oldValue==newValue) result=0xFF201008;
        else if (oldValue<newValue) result=0xFF00A000;
        else result=0xFFA00000;
        panel->after.colors[4]=result;
    }
    {
        s32 oldValue,newValue;
        u32 result;
        newValue=panel->before.stats[5];
        oldValue=panel->after.stats[5];
        if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)==0) result=0x40201008;
        else if (oldValue==newValue) result=0xFF201008;
        else if (oldValue<newValue) result=0xFF00A000;
        else result=0xFFA00000;
        panel->after.colors[5]=result;
    }
    {
        s32 oldValue,newValue;
        u32 result;
        newValue=panel->before.stats[6];
        oldValue=panel->after.stats[6];
        if (itemGetEquipAvailability(UNK_SHOP->members[slotIndex].characterId,item)==0) result=0x40201008;
        else if (oldValue==newValue) result=0xFF201008;
        else if (oldValue<newValue) result=0xFF00A000;
        else result=0xFFA00000;
        panel->after.colors[6]=result;
    }
}

/* NON_MATCHING: wshopSetMemberWeaponElement - staged work and player-index views allocate the three table/index registers differently */
void wshopSetMemberWeaponElement(u8 index,s8 value)
{
    u32 slot=index;
    Work *work=UNK_SHOP;
    Person *base=(Person *)(gameState.characters);
    s32 id=work->members[slot].characterId;
    base[(u16)id].weaponElement=value;
}

/* NON_MATCHING: wshopGetMemberWeaponElement - staged work and player-index views allocate the three table/index registers differently */
u8 wshopGetMemberWeaponElement(u8 index)
{
    u32 slot=index;
    Work *work=UNK_SHOP;
    Person *base=(Person *)(gameState.characters);
    s32 id=work->members[slot].characterId;
    return base[(u16)id].weaponElement;
}

void *itemGetDisplayName(s32 item)
{
    if ((s16)item!=-1) return itemGetName(item);
    return wshopEmptyEquipmentLabel;
}

/* NON_MATCHING: wshopFillShipItemDescriptor - descriptor case placement and the two cached signed table-byte loads use different registers/address forms */
s32 wshopFillShipItemDescriptor(Descriptor *out,s32 item)
{
    s32 category;
    s8 first,second;
    WshopCannonDefinitionView *definition;
    if ((s16)item==-1) goto empty;
    category=itemGetCategory(item);
    switch (category) {
    default:
    case 4:
empty:
        /* [V] The empty path leaves unk4 and the last stat cell untouched. */
        out->category=-1;
        out->item=item;
        out->stats[0]=out->stats[1]=out->stats[2]=out->stats[3]=out->stats[4]=out->stats[5]=out->stats[6]=out->stats[7]=0;
        return 0;
    case 5:
    case 6:
        out->category=category; out->item=item;
        out->stats[0]=itemGetEffectValue(item,16);
        out->stats[3]=itemGetEffectValue(item,19);
        out->stats[1]=itemGetEffectValue(item,2);
        out->stats[2]=itemGetEffectValue(item,3);
        out->stats[4]=itemGetEffectValue(item,6);
        definition=&lbl_802D7E4C[(s16)item-400];
        first=definition->unk19; second=definition->unk18;
        out->stats[5]=first; out->stats[6]=second;
        out->stats[7]=itemGetEffectValue(item,4);
        out->stats[8]=0;
        break;
    case 0:
    case 1:
    case 2:
    case 3:
    case 7:
        out->category=category; out->item=item;
        break;
    }
    return 1;
}

s32 wshopFillMemberItemDescriptor(Descriptor *out,s32 item)
{
    s32 category;
    if ((s16)item==-1) goto empty;
    category=itemGetCategory(item);
    switch (category) {
    default:
    case 4:
empty:
        /* [V] The last two stat cells retain their incoming values here. */
        out->category=-1; out->item=item; out->unk4=-1;
        out->stats[0]=out->stats[1]=out->stats[2]=out->stats[3]=out->stats[4]=out->stats[5]=out->stats[6]=0;
        return 0;
    case 0:
    case 1:
    case 2:
        out->category=category; out->item=item; out->unk4=-1;
        out->stats[0]=itemGetEffectValue(item,16);
        out->stats[1]=itemGetEffectValue(item,17);
        out->stats[2]=itemGetEffectValue(item,1);
        out->stats[3]=itemGetEffectValue(item,18);
        out->stats[4]=itemGetEffectValue(item,19);
        out->stats[5]=itemGetEffectValue(item,20);
        out->stats[6]=itemGetEffectValue(item,4);
        break;
    case 3:
        out->category=category; out->item=item;
        break;
    case 5:
    case 6:
        out->category=category; out->item=item;
        break;
    case 7:
        out->category=category; out->item=item;
        break;
    }
    return 1;
}

#pragma dont_inline off
static inline s32 wshopUtilsActive(WshopAnimationView *animation)
{
    if (animation==0) return 0;
    if (animation->state==0) return 0;
    return 1;
}

s32 wshopAnyChildAnimationActive(UnkTask *task)
{
    Work *work;
    WshopChildView *child;
    WshopAnimationView *firstAnimation;
    s32 i;
    for (i=0;i<19;i++) {
        work=task->unk24;
        child=work->children[i];
        if (child!=0) {
            firstAnimation=child->firstAnimation;
            if (firstAnimation!=0 && wshopUtilsActive(firstAnimation)) return 1;
            if (child->secondAnimation!=0 && wshopUtilsActive(child->secondAnimation)) return 1;
        }
    }
    return 0;
}
