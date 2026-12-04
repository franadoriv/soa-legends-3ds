#include "game/status_menu/status_menu_ship_equipment_and_abilities.h"
#include "game/system/game_state.h"

#pragma dont_inline on

typedef StatusMenuState Menu;
typedef StatusMenuAnimation Animation;
typedef StatusMenuSpriteView Sprite;
typedef StatusMenuEquipmentAbilityWidgetView Widget;
typedef StatusMenuAbilityListQuery Result;
typedef StatusMenuUpgradeCounterConfig Command;

extern StatusMenuEquipmentAbilityContext lbl_80306F88;
extern Menu lbl_80307638[22];
extern UnkTask *lbl_8034710C;
extern s32 lbl_80347110,lbl_80347154;
extern void *lbl_803470F0;
extern const char lbl_802E9640[];

extern Sprite *spriteImageArchiveGetImage(void *,s32);
extern void mapEnqueueDrawRequest(Sprite *,s32,f32,f32,f32);
extern void animationFinishImmediately(Animation *),menuAnimSetCollapsed(Animation *),menuAnimSetExpanded(Animation *);
extern void animSetStateAndDelay(Animation *,u16,u16),menuAnimSetMoveTarget(Animation *,u16,s32,f32,f32);
extern u32 statusMenuPlaySound(s32);
extern s32 itemGetHelpText(s16);
extern void characterUnlockTierAbilities(s8),inventorySpendAbilityUpgradeItems(s8);
extern u8 inventoryGetAbilityUpgradeItemCount(void);
extern void statusMenuInitDisplayList(void *,s32,s32,s32,s32);

#define C lbl_80306F88
#define S lbl_80307638
#define CURRENT (((StatusMenuParentWork *)lbl_8034710C->unk24)->unk0)
#define W(index) ((Widget *)C.tasks[index]->unk24)
#define A(index) (&W(index)->animation)
#define INPUT(key) inputGetButtonPressWithRepeat(lbl_80347154,key)
#define RESULT(out,characterIndex,category,page) \
    statusMenuQueryListPage((StatusMenuListQuery *)(out),characterIndex,category,page,2)
#define MOVE(anim,mode,x,y,command,delay) do { \
    menuAnimSetMoveTarget(anim,6,mode,x,y); animSetStateAndDelay(anim,command,delay); \
} while(0)
#define BOTH(anim,x,y) do { statusMenuSetWidgetTargetPosition(anim,x,y); statusMenuSetWidgetPosition(anim,x,y); } while(0)
/* [V] 801959F4 resets the menu modes to zero; 8017EAEC/8017D250
 * install mask 3, and 8017E5FC/8017CD88 select its bits through 8019A21C.
 * The ship menus therefore reach these switches only with mode 0 or 1.
 * No value is synthesized for the original register-live-in paths. */
#define SHIP_GROUP(mode,firstWidget,entryCount,firstRow) \
    switch(mode) { \
    case 0: firstWidget=122; entryCount=5; firstRow=0; break; \
    case 1: firstWidget=127; entryCount=3; firstRow=0; break; \
    }

/* NON_MATCHING: statusMenuDrawShipSlotCategoryMarkers - pass 1: root-pointer scheduling corrected in form 2; strict match verified, marker retained for handoff. */
void statusMenuDrawShipSlotCategoryMarkers(void)
{
    Animation *animation;
    Sprite *sprite;
    f32 y;
    StatusMenuEquipmentAbilityContext *root=&C;
    switch(CURRENT->unk24) {
    case 0: y=0.0f; animation=&((Widget *)root->tasks[122]->unk24)->animation; break;
    case 1: y=0.0f; animation=&((Widget *)root->tasks[127]->unk24)->animation; break;
    }
    sprite=spriteImageArchiveGetImage(lbl_803470F0,98);
    sprite->unk14=24.0f+animation->unk4;
    sprite->unk18=(f32)(-16.0f+animation->unk8)+y;
    mapEnqueueDrawRequest(sprite,0,-5850.0f,1.0f,root->unk350);
    sprite=spriteImageArchiveGetImage(lbl_803470F0,99);
    sprite->unk14=272.0f+animation->unk4;
    sprite->unk18=(f32)(-16.0f+animation->unk8)+y;
    mapEnqueueDrawRequest(sprite,0,-5850.0f,1.0f,root->unk350);
}

/* NON_MATCHING: statusMenuHandleShipSlotInput - pass 1: structured navigation loops and typed arrays change control flow and registers. */
s32 statusMenuHandleShipSlotInput(void)
{
    Menu *menu=CURRENT;
    s16 item;
    s32 firstWidget,entryCount,firstRow,entryIndex,y;
    Animation *animation;
    switch(menu->unk24) {
    case 0: item=C.ship->cannons[menu->unk4]; break;
    case 1: item=C.ship->accessories[menu->unk4]; break;
    }
    if(item!=-1) statusMenuSetHelpText(itemGetHelpText(item));
    else statusMenuSetHelpText(0);
    if(INPUT(5)) {
        menu->unk8=menu->unk4;
        menu->unk4=menuFindNextEnabledItem(menu->unkC,1,menu->unk4,0,7);
        goto selection;
    }
    if(INPUT(4)) {
        menu->unk8=menu->unk4;
        menu->unk4=menuFindNextEnabledItem(menu->unkC,-1,menu->unk4,0,7);
selection:
        switch(menu->unk24) { case 0: firstWidget=122; break; case 1: firstWidget=127; break; }
        animation=A(firstWidget+menu->unk4); animationFinishImmediately(animation); animSetStateAndDelay(animation,21,0);
        statusMenuPlaySound(4);
        animation=A(firstWidget+menu->unk8); animationFinishImmediately(animation); animSetStateAndDelay(animation,20,0);
        return 0;
    }
    if(INPUT(7)) {
        menu->unk28=menu->unk24;
        menu->unk24=menuFindNextEnabledItem(menu->unk2C,1,menu->unk24,0,7);
        S[4].unk28=menu->unk28; S[4].unk24=menu->unk24;
        goto category;
    }
    if(INPUT(6)) {
        menu->unk28=menu->unk24;
        menu->unk24=menuFindNextEnabledItem(menu->unk2C,-1,menu->unk24,0,7);
        S[4].unk28=menu->unk28; S[4].unk24=menu->unk24;
category:
        SHIP_GROUP(menu->unk24,firstWidget,entryCount,firstRow);
        for(entryIndex=0,y=61;entryIndex<entryCount;entryIndex++,y+=64) {
            animation=A(firstWidget+entryIndex); animationFinishImmediately(animation);
            menuAnimSetMoveTarget(animation,6,-1,328.0f,(f32)y); menuAnimSetCollapsed(animation);
            if(entryIndex==0) animSetStateAndDelay(animation,10,0); else animSetStateAndDelay(animation,15,0);
            W(firstWidget+entryIndex)->depth+=150.0f;
        }
        switch(menu->unk28) {
        case 0: entryCount=5; menu->unkC=7; firstWidget=122; break;
        case 1: entryCount=3; menu->unkC=31; firstWidget=127; break;
        }
        for(entryIndex=0,y=61;entryIndex<entryCount;entryIndex++,y+=64) {
            animation=A(firstWidget+entryIndex); animationFinishImmediately(animation);
            menuAnimSetMoveTarget(animation,6,-1,668.0f,(f32)y);
            if(entryIndex==menu->unk4) animSetStateAndDelay(animation,5,0); else animSetStateAndDelay(animation,15,0);
            W(firstWidget+entryIndex)->depth-=150.0f;
        }
        menu->unk4=0; menu->unk8=0; statusMenuPlaySound(4); return 0;
    }
    if(INPUT(2)) { statusMenuPlaySound(2); return 1; }
    if(INPUT(1)) return -1;
    return 0;
}

#define RESET_SHIP_DEPTH() do { \
    W(122)->depth=-6190.0f; W(123)->depth=-6190.0f; \
    W(124)->depth=-6190.0f; W(125)->depth=-6190.0f; \
    W(126)->depth=-6190.0f; W(127)->depth=-6190.0f; \
    W(128)->depth=-6190.0f; W(129)->depth=-6190.0f; \
} while(0)

void statusMenuInitShipSlotSelection(void)
{
    Menu *menus=S;
    Menu *menu=CURRENT;
    switch(menus[4].unk24) {
    case 0: menu->unkC=31; menu->unk4=0; break;
    case 1: menu->unkC=7; menu->unk4=0; break;
    }
    menu->unk2C=3; menu->unk24=menus[4].unk24;
    statusMenuSetControlFlags(menu,1,0,0,0,1); statusMenuSetHelpText(0);
    RESET_SHIP_DEPTH();
}

void statusMenuSlideShipSlotsOutForItemSelection(void)
{
    s32 entryIndex;
    s32 firstWidget,entryCount,firstRow;
    Animation *animation;
    SHIP_GROUP(CURRENT->unk24,firstWidget,entryCount,firstRow);
    for(entryIndex=0;entryIndex<entryCount;entryIndex++) {
        animation=A(firstWidget+entryIndex); MOVE(animation,-1,668.0f,(f32)((firstRow+entryIndex)*64+61),15,0);
        W(firstWidget+entryIndex)->depth-=150.0f;
    }
    animation=A(110); MOVE(animation,5,-348.0f,189.0f,15,0);
    animation=A(111); MOVE(animation,5,-348.0f,253.0f,15,1);
    animation=A(96); MOVE(animation,-1,632.0f,480.0f,15,0);
}

void statusMenuSlideShipSlotsInFromItemSelection(void)
{
    s32 entryIndex;
    s32 firstWidget,entryCount,firstRow;
    Menu *menu=CURRENT;
    Animation *animation;
    animation=A(4); MOVE(animation,-1,-8.0f,61.0f,15,0);
    animation=A(120+S[4].unk4); MOVE(animation,-1,-8.0f,125.0f,15,1);
    animation=A(110); MOVE(animation,-1,-8.0f,189.0f,10,2);
    animation=A(111); MOVE(animation,-1,-8.0f,253.0f,10,3);
    SHIP_GROUP(menu->unk24,firstWidget,entryCount,firstRow);
    for(entryIndex=0;entryIndex<entryCount;entryIndex++) {
        animation=A(firstWidget+entryIndex); menuAnimSetMoveTarget(animation,6,4,328.0f,(f32)((firstRow+entryIndex)*64+61));
        if(entryIndex==menu->unk4) animSetStateAndDelay(animation,10,(u16)(entryIndex+firstRow));
        else animSetStateAndDelay(animation,15,(u16)(entryIndex+firstRow));
        W(firstWidget+entryIndex)->depth+=150.0f;
    }
    animation=A(96); MOVE(animation,-1,24.0f,384.0f,15,0);
}

void statusMenuSlideShipSlotSelectionOut(void)
{
    Menu *menu=CURRENT;
    s32 firstWidget,entryCount,firstRow,entryIndex;
    Animation *animation;
    animation=A(4); MOVE(animation,-1,-348.0f,61.0f,15,0);
    animation=A(120+S[4].unk4); MOVE(animation,-1,-348.0f,125.0f,15,1);
    animation=A(110); MOVE(animation,-1,-348.0f,189.0f,15,2);
    animation=A(111); MOVE(animation,-1,-348.0f,253.0f,15,3);
    SHIP_GROUP(menu->unk24,firstWidget,entryCount,firstRow);
    for(entryIndex=0;entryIndex<entryCount;entryIndex++) {
        animation=A(firstWidget+entryIndex); MOVE(animation,5,668.0f,(f32)((firstRow+entryIndex)*64+61),15,(u16)(entryIndex+firstRow));
        W(firstWidget+entryIndex)->depth-=150.0f;
    }
    animation=A(96); MOVE(animation,-1,632.0f,480.0f,15,0);
}

void statusMenuSlideShipSlotsInFromCategorySelection(void)
{
    s32 entryIndex;
    s32 firstWidget,entryCount,firstRow;
    Menu *menu=CURRENT;
    Animation *animation;
    animation=A(4); MOVE(animation,-1,-8.0f,61.0f,15,0);
    animation=A(120+S[4].unk4); MOVE(animation,-1,-8.0f,125.0f,10,1);
    animation=A(110); MOVE(animation,-1,-8.0f,189.0f,10,2);
    animation=A(111); MOVE(animation,-1,-8.0f,253.0f,10,3);
    SHIP_GROUP(menu->unk24,firstWidget,entryCount,firstRow);
    for(entryIndex=0;entryIndex<entryCount;entryIndex++) {
        animation=A(firstWidget+entryIndex); menuAnimSetMoveTarget(animation,6,4,328.0f,(f32)((firstRow+entryIndex)*64+61));
        if(entryIndex==menu->unk4) animSetStateAndDelay(animation,10,(u16)(entryIndex+firstRow));
        else animSetStateAndDelay(animation,15,(u16)(entryIndex+firstRow));
        W(firstWidget+entryIndex)->depth+=150.0f;
    }
    animation=A(96); MOVE(animation,-1,24.0f,384.0f,15,0);
}

#define SHIP_POSITIONS(selectedX) do { \
    s32 entryIndex,y; Animation *animation; \
    animation=A(S[1].unk4); BOTH(animation,-8.0f,61.0f); \
    animation=A(120+S[4].unk4); BOTH(animation,selectedX,125.0f); \
    animation=A(110); BOTH(animation,-348.0f,189.0f); \
    animation=A(111); BOTH(animation,-348.0f,253.0f); \
    for(entryIndex=0,y=61;entryIndex<5;entryIndex++,y+=64) { \
        animation=A(122+entryIndex); menuAnimSetCollapsed(animation); BOTH(animation,668.0f,(f32)y); \
    } \
    for(entryIndex=5;entryIndex<8;entryIndex++) { \
        f32 rowY=(f32)((entryIndex-5)*64+61); animation=A(122+entryIndex); \
        menuAnimSetCollapsed(animation); BOTH(animation,668.0f,rowY); \
    } \
    animation=A(96); BOTH(animation,632.0f,480.0f); \
} while(0)

/* NON_MATCHING: statusMenuPositionShipSlotsForItemReturn - pass 1: typed widget arrays change loop registers. */
void statusMenuPositionShipSlotsForItemReturn(void) { SHIP_POSITIONS(-8.0f); }

/* NON_MATCHING: statusMenuPositionShipSlotsForCategoryEntry - pass 1: typed widget arrays change loop registers. */
void statusMenuPositionShipSlotsForCategoryEntry(void) { SHIP_POSITIONS(-348.0f); }

/* NON_MATCHING: statusMenuShowShipSlotWidgets - pass 1: typed widget loop is a strict match; marker retained for handoff. */
void statusMenuShowShipSlotWidgets(void)
{
    s32 entryIndex; Animation *animation;
    statusMenuFinishAnimationsAndHideWidgets(); W(4)->visible=1; W(120+S[4].unk4)->visible=1;
    W(110)->visible=1; W(111)->visible=1;
    for(entryIndex=0;entryIndex<8;entryIndex++) {
        W(122+entryIndex)->visible=1; animation=A(122+entryIndex);
        statusMenuSetWidgetFadeEnabled(animation,1); statusMenuSetWidgetOpacity(animation,0.7f);
    }
    W(96)->visible=1;
}

/* NON_MATCHING: statusMenuUpdateShipEquipmentCategorySelection - pass 1: simplified identical transition cases change switch scheduling. */
s32 statusMenuUpdateShipEquipmentCategorySelection(void)
{
    s32 result;
    switch(C.states[4]) {
    case 0:
        statusMenuInitShipEquipmentCategorySelection(); statusMenuShowShipEquipmentCategoryWidgets(); statusMenuPositionShipEquipmentCategoryWidgets(); statusMenuSlideShipEquipmentCategoriesIn();
        C.states[4]=2; break;
    case 2:
        if(statusMenuHasActiveWidgetAnimation()==0) C.states[4]=3;
        else if(INPUT(2) || INPUT(1)) { statusMenuFinishWidgetAnimations(); C.states[4]=3; }
        break;
    case 3:
        result=statusMenuHandleShipEquipmentCategoryInput(); statusMenuDrawShipEquipmentCategoryMarkers();
        switch(result) { case 0: break; case -1: C.states[4]=24; break; case 1: C.states[4]=12; break; }
        break;
    case 12: statusMenuSlideShipCategoriesOutForSlotSelection(); C.states[4]=18; break;
    case 18:
        if(statusMenuHasActiveWidgetAnimation()==0) {
            lbl_80347110=11; C.states[11]=0; statusMenuSetCurrentMenu(11);
        } else if(INPUT(2) || INPUT(1)) {
            statusMenuFinishWidgetAnimations(); lbl_80347110=11; C.states[11]=0; statusMenuSetCurrentMenu(11);
        }
        break;
    case 24: statusMenuSlideShipEquipmentCategoriesOut(); C.states[4]=19; break;
    case 19:
        if(statusMenuHasActiveWidgetAnimation()==0) {
            C.states[1]=0; lbl_80347110=1; statusMenuSetCurrentMenu(1);
        } else if(INPUT(2) || INPUT(1)) {
            statusMenuFinishWidgetAnimations(); C.states[1]=0; lbl_80347110=1; statusMenuSetCurrentMenu(1);
        }
        break;
    }
    return 0;
}

void statusMenuDrawShipEquipmentCategoryMarkers(void)
{
    /* [V] Original float slots, checked in this unit's .sdata2. */
    extern const f32 lbl_8034B108,lbl_8034B10C,lbl_8034B110;
    extern const f32 lbl_8034B114,lbl_8034B118,lbl_8034B11C;
    Animation *animation; Sprite *sprite; f32 y,coordinate;
    StatusMenuEquipmentAbilityContext *root=&C;
    switch(CURRENT->unk24) {
    case 0: y=lbl_8034B108; animation=&((Widget *)root->tasks[122]->unk24)->animation; break;
    case 1: y=lbl_8034B108; animation=&((Widget *)root->tasks[127]->unk24)->animation; break;
    }
    sprite=spriteImageArchiveGetImage(lbl_803470F0,98);
    sprite->unk14=lbl_8034B10C+animation->unk24;
    coordinate=lbl_8034B110+animation->unk28;
    coordinate+=y;
    sprite->unk18=coordinate;
    mapEnqueueDrawRequest(sprite,0,lbl_8034B114,lbl_8034B118,root->unk350);
    sprite=spriteImageArchiveGetImage(lbl_803470F0,99);
    sprite->unk14=lbl_8034B11C+animation->unk24;
    coordinate=lbl_8034B110+animation->unk28;
    coordinate+=y;
    sprite->unk18=coordinate;
    mapEnqueueDrawRequest(sprite,0,lbl_8034B114,lbl_8034B118,root->unk350);
}

/* NON_MATCHING: statusMenuHandleShipEquipmentCategoryInput - Separate category switch loops retain register and literal-pool differences. */
s32 statusMenuHandleShipEquipmentCategoryInput(void)
{
    Menu *menu=CURRENT;
    s32 entryIndex;
    Animation *animation;
    if(menu->unk6C==6) return 0;
    if(INPUT(5)) {
        menu->unk8=menu->unk4; menu->unk4=menuFindNextEnabledItem(menu->unkC,1,menu->unk4,0,7);
        goto selection;
    }
    if(INPUT(4)) {
        menu->unk8=menu->unk4; menu->unk4=menuFindNextEnabledItem(menu->unkC,-1,menu->unk4,0,7);
selection:
        if(menu->unk4!=menu->unk8) {
            animSetStateAndDelay(A(120+menu->unk4),21,0); statusMenuPlaySound(4);
            animSetStateAndDelay(A(120+menu->unk8),20,0);
        }
        return 0;
    }
    if(INPUT(7)) {
        menu->unk28=menu->unk24; menu->unk24=menuFindNextEnabledItem(menu->unk2C,1,menu->unk24,0,7);
        goto category;
    }
    if(INPUT(6)) {
        menu->unk28=menu->unk24; menu->unk24=menuFindNextEnabledItem(menu->unk2C,-1,menu->unk24,0,7);
category:
        switch(menu->unk24) {
        case 0:
            for(entryIndex=0;entryIndex<5;entryIndex++) {
                animation=A(122+entryIndex); animationFinishImmediately(animation); menuAnimSetExpanded(animation);
                MOVE(animation,-1,328.0f,(f32)((entryIndex+1)*64+61),5,0);
                W(122+entryIndex)->depth+=150.0f;
            }
            break;
        case 1:
            for(entryIndex=0;entryIndex<3;entryIndex++) {
                animation=A(127+entryIndex); animationFinishImmediately(animation); menuAnimSetExpanded(animation);
                MOVE(animation,-1,328.0f,(f32)((entryIndex+1)*64+61),5,0);
                W(127+entryIndex)->depth+=150.0f;
            }
            break;
        }
        switch(menu->unk28) {
        case 0:
            for(entryIndex=0;entryIndex<5;entryIndex++) {
                animation=A(122+entryIndex); animationFinishImmediately(animation);
                MOVE(animation,-1,668.0f,(f32)((entryIndex+1)*64+61),10,0);
                W(122+entryIndex)->depth-=150.0f;
            }
            break;
        case 1:
            for(entryIndex=0;entryIndex<3;entryIndex++) {
                animation=A(127+entryIndex); animationFinishImmediately(animation);
                MOVE(animation,-1,668.0f,(f32)((entryIndex+1)*64+61),10,0);
                W(127+entryIndex)->depth-=150.0f;
            }
            break;
        }
        statusMenuPlaySound(4); return 0;
    }
    if(INPUT(2)) { statusMenuPlaySound(2); return 1; }
    if(INPUT(1)) { statusMenuPlaySound(5); return -1; }
    return 0;
}

void statusMenuInitShipEquipmentCategorySelection(void)
{
    /* [V] Original pool entry: -6190.0f (0xC5C17000). */
    extern const f32 lbl_8034B138;
    Menu *menu=CURRENT;
    menu->unk4=0; menu->unk8=0;
    if(fn_801953B0()==1) menu->unkC=3; else menu->unkC=1;
    menu->unk2C=3; statusMenuSetControlFlags(menu,1,0,0,0,1);
    W(122)->depth=lbl_8034B138; W(123)->depth=lbl_8034B138;
    W(124)->depth=lbl_8034B138; W(125)->depth=lbl_8034B138;
    W(126)->depth=lbl_8034B138; W(127)->depth=lbl_8034B138;
    W(128)->depth=lbl_8034B138; W(129)->depth=lbl_8034B138;
}

/* NON_MATCHING: statusMenuSlideShipCategoriesOutForSlotSelection - pass 1: typed loops change category animation scheduling. */
void statusMenuSlideShipCategoriesOutForSlotSelection(void)
{
    Menu *menu=CURRENT; s32 entryIndex,firstWidget,entryCount,firstRow; Animation *animation;
    animation=A(4); MOVE(animation,-1,-8.0f,61.0f,15,0);
    for(entryIndex=0;entryIndex<2;entryIndex++) if(menu->unkC&(1U<<entryIndex)) {
        animation=A(120+entryIndex);
        if(entryIndex==menu->unk4) { MOVE(animation,-1,-8.0f,125.0f,15,(u16)(entryIndex+2)); }
        else { MOVE(animation,-1,-348.0f,(f32)((entryIndex+1)*64+61),15,(u16)(entryIndex+2)); }
    }
    animation=A(108); MOVE(animation,-1,668.0f,61.0f,15,0);
    SHIP_GROUP(menu->unk24,firstWidget,entryCount,firstRow); firstRow=1;
    for(entryIndex=0;entryIndex<entryCount;entryIndex++) {
        animation=A(firstWidget+entryIndex); menuAnimSetCollapsed(animation);
        MOVE(animation,5,668.0f,(f32)((firstRow+entryIndex)*64+61),15,(u16)(entryIndex+firstRow));
        W(firstWidget+entryIndex)->depth-=150.0f;
    }
}

/* NON_MATCHING: statusMenuSlideShipEquipmentCategoriesOut - pass 1: typed loops change category animation scheduling. */
void statusMenuSlideShipEquipmentCategoriesOut(void)
{
    Menu *menu=CURRENT; s32 entryIndex,firstWidget,entryCount,firstRow; Animation *animation;
    animation=A(4); MOVE(animation,-1,-348.0f,61.0f,15,0);
    for(entryIndex=0;entryIndex<2;entryIndex++) if(menu->unkC&(1U<<entryIndex)) {
        animation=A(120+entryIndex); MOVE(animation,-1,-348.0f,(f32)((entryIndex+1)*64+61),15,(u16)(entryIndex+2));
    }
    animation=A(108); MOVE(animation,-1,668.0f,61.0f,15,0);
    SHIP_GROUP(menu->unk24,firstWidget,entryCount,firstRow); firstRow=1;
    for(entryIndex=0;entryIndex<entryCount;entryIndex++) {
        animation=A(firstWidget+entryIndex); menuAnimSetCollapsed(animation);
        MOVE(animation,5,668.0f,(f32)((firstRow+entryIndex)*64+61),15,(u16)(entryIndex+firstRow));
        W(firstWidget+entryIndex)->depth+=150.0f;
    }
}

/* NON_MATCHING: statusMenuSlideShipEquipmentCategoriesIn - pass 1: typed loops change category animation scheduling. */
void statusMenuSlideShipEquipmentCategoriesIn(void)
{
    Menu *menu=CURRENT; s32 entryIndex,firstWidget,entryCount,firstRow; Animation *animation;
    animation=A(4); MOVE(animation,-1,-8.0f,61.0f,15,0);
    for(entryIndex=0;entryIndex<2;entryIndex++) if(menu->unkC&(1U<<entryIndex)) {
        animation=A(120+entryIndex); menuAnimSetMoveTarget(animation,6,-1,-8.0f,(f32)((entryIndex+1)*64+61));
        if(menu->unk4==entryIndex) animSetStateAndDelay(animation,10,(u16)(entryIndex+1));
        else animSetStateAndDelay(animation,15,(u16)(entryIndex+4));
    }
    animation=A(108); MOVE(animation,-1,328.0f,61.0f,15,0);
    SHIP_GROUP(menu->unk24,firstWidget,entryCount,firstRow); firstRow=1;
    for(entryIndex=0;entryIndex<entryCount;entryIndex++) {
        animation=A(firstWidget+entryIndex); menuAnimSetCollapsed(animation);
        MOVE(animation,4,328.0f,(f32)((firstRow+entryIndex)*64+61),15,(u16)(entryIndex+firstRow));
        W(firstWidget+entryIndex)->depth+=150.0f;
    }
    animation=A(96); MOVE(animation,-1,24.0f,384.0f,15,0);
}

/* NON_MATCHING: statusMenuPositionShipEquipmentCategoryWidgets - loop registers match after declaration reorder; 17 repeated literal-pool relocation rows remain. */
void statusMenuPositionShipEquipmentCategoryWidgets(void)
{
    s32 entryIndex; Menu *menu=CURRENT; f32 y; Animation *animation;
    animation=A(S[1].unk4); BOTH(animation,-8.0f,61.0f);
    for(entryIndex=0;entryIndex<2;entryIndex++) if(menu->unkC&(1U<<entryIndex)) {
        animation=A(120+entryIndex); y=(f32)((entryIndex+1)*64+61); BOTH(animation,-348.0f,y);
    }
    animation=A(108); BOTH(animation,668.0f,61.0f);
    for(entryIndex=0;entryIndex<5;entryIndex++) { animation=A(122+entryIndex); y=(f32)((entryIndex+1)*64+61); BOTH(animation,668.0f,y); }
    for(entryIndex=5;entryIndex<8;entryIndex++) { animation=A(122+entryIndex); y=(f32)((entryIndex-4)*64+61); BOTH(animation,668.0f,y); }
}

/* NON_MATCHING: statusMenuShowShipEquipmentCategoryWidgets - pass 1: typed widget arrays change loop registers and literal relocations. */
void statusMenuShowShipEquipmentCategoryWidgets(void)
{
    Menu *menu=CURRENT; s32 entryIndex; Animation *animation;
    statusMenuFinishAnimationsAndHideWidgets(); W(4)->visible=1;
    if(menu->unkC&1) W(120)->visible=1;
    if(menu->unkC&2) W(121)->visible=1;
    W(108)->visible=1;
    for(entryIndex=0;entryIndex<8;entryIndex++) {
        W(122+entryIndex)->visible=1; animation=A(122+entryIndex);
        statusMenuSetWidgetFadeEnabled(animation,0); statusMenuSetWidgetOpacity(animation,1.0f);
    }
}

#define ACTOR (gameState.party[S[1].unk4])
/* The two labels are slices of external original text, not copied text. */
#define PROMPT_VALUES() do { \
    Command *command; Result promptResult; s8 cost; \
    command=(Command *)W(106)->config; \
    command->primaryText=lbl_802E9640; command->secondaryText=lbl_802E9640+32; \
    command->primaryValue=(s8)inventoryGetAbilityUpgradeItemCount(); \
    RESULT(&promptResult,ACTOR,0,0); command->secondaryValue=promptResult.unlockCost; command->labelSelector=0; \
    command=(Command *)W(107)->config; command->primaryText=lbl_802E9640+12; command->secondaryText=0; \
    RESULT(&promptResult,ACTOR,0,0); cost=promptResult.unlockCost; \
    command->primaryValue=(s8)inventoryGetAbilityUpgradeItemCount()-cost; command->secondaryValue=-1; command->labelSelector=1; \
    CURRENT->unk14=0; CURRENT->unk18=1; \
    menuAnimSetCollapsed(A(155)); menuAnimSetCollapsed(A(156)); \
} while(0)

/* NON_MATCHING: statusMenuUpdateAbilityUpgrade - pass 1: external switch decoded into C; compiler-generated table has different ownership and scheduling. */
s32 statusMenuUpdateAbilityUpgrade(void)
{
    Menu *menu; s32 result;
    characterUnlockTierAbilities(ACTOR);
    switch(C.states[10]) {
    case 0:
        menu=CURRENT; statusMenuInitAbilityUpgradeSelection(); menu->unk6C=2;
        statusMenuSetControlFlags(menu,1,1,0,0,0); menu->unk14=0; menu->unk18=1; menu->unk70=0;
        statusMenuSetHelpText(0); statusMenuShowAbilityUpgradeWidgets(); statusMenuPositionAbilityUpgradeWidgets(); statusMenuSlideAbilityUpgradeIn(); C.states[10]=2;
        break;
    case 2:
        if(statusMenuHasActiveWidgetAnimation()==0) C.states[10]=3;
        else if(INPUT(2) || INPUT(1)) { statusMenuFinishWidgetAnimations(); C.states[10]=3; }
        break;
    case 3:
        result=statusMenuHandleAbilityUpgradeInput(); statusMenuDrawAbilityUpgradeNavigationMarkers();
        if(result==-1) C.states[10]=24;
        break;
    case 24: W(100)->visible=0; statusMenuSlideAbilityUpgradeOut(); C.states[10]=19; break;
    case 19:
        if(statusMenuHasActiveWidgetAnimation()==0) {
            C.states[3]=0; lbl_80347110=3; statusMenuSetCurrentMenu(3);
        } else if(INPUT(2) || INPUT(1)) {
            statusMenuFinishWidgetAnimations(); C.states[3]=0; lbl_80347110=3; statusMenuSetCurrentMenu(3);
        }
        break;
    }
    return 0;
}

/* NON_MATCHING: statusMenuDrawAbilityUpgradeNavigationMarkers - pass 1: typed sprite accesses use different repeated literal relocations. */
void statusMenuDrawAbilityUpgradeNavigationMarkers(void)
{
    Menu *menu=CURRENT; Widget *widget; Sprite *sprite; f32 x;
    StatusMenuEquipmentAbilityContext *root=&C;
    if(root->partyCount>1) {
        widget=(Widget *)root->tasks[S[1].unk4]->unk24;
        sprite=spriteImageArchiveGetImage(lbl_803470F0,69);
        sprite->unk14=24.0f+widget->animation.unk24;
        sprite->unk18=-16.0f+widget->animation.unk28;
        mapEnqueueDrawRequest(sprite,0,-5850.0f,1.0f,root->unk34C);
        sprite=spriteImageArchiveGetImage(lbl_803470F0,70);
        sprite->unk14=272.0f+widget->animation.unk24;
        sprite->unk18=-16.0f+widget->animation.unk28;
        mapEnqueueDrawRequest(sprite,0,-5850.0f,1.0f,root->unk34C);
    }
    if(countSetBits(menu->unk1C)>1) {
        widget=W(72); x=5.0f+widget->animation.unk24;
        sprite=spriteImageArchiveGetImage(lbl_803470F0,68); sprite->unk14=x; sprite->unk18=179.0f;
        mapEnqueueDrawRequest(sprite,0,-4000.0f,1.0f,root->unk354);
        x=47.0f+widget->animation.unk24;
        sprite=spriteImageArchiveGetImage(lbl_803470F0,67); sprite->unk14=x; sprite->unk18=179.0f;
        mapEnqueueDrawRequest(sprite,0,-4000.0f,1.0f,root->unk354);
    }
}

/* NON_MATCHING: statusMenuHandleAbilityUpgradeInput - pass 1: typed result lifetimes and structured input branches change stack and register allocation. */
s32 statusMenuHandleAbilityUpgradeInput(void)
{
    Result result;
    s8 characterIndex=ACTOR;
    Menu *menu=CURRENT,*description;
    Command *command;
    StatusMenuAbilityCharacterView *person;
    s32 entryCount,entryIndex;
    RESULT(&result,characterIndex,0,0);
    for(entryCount=0;entryCount<6;entryCount++) if((s8)result.rows[entryCount].unk0==0) break;
    W(100)->visible=1;
    description=CURRENT;
    RESULT(&result,ACTOR,0,0);
    statusMenuSetHelpText(result.rows[description->unk4].unk10);
    switch(menu->unk6C) {
    case 6: W(100)->visible=0; statusMenuUpdateAbilityUpgradeCharacterTransition(); break;
    case 3: statusMenuUpdateAbilityUpgradePromptTransition(0); break;
    case 4: statusMenuUpdateAbilityUpgradePromptTransition(1); break;
    case 5:
        if(INPUT(2)) {
            menu->unk6C=4;
            if(menu->unk14!=0) statusMenuPlaySound(5);
            else {
                RESULT(&result,ACTOR,0,0); inventorySpendAbilityUpgradeItems(result.unlockCost);
                RESULT(&result,ACTOR,0,0);
                person=(StatusMenuAbilityCharacterView *)(&gameState.characters[characterIndex]);
                /* lha + extsb, then sth: retain exactly the low halfword. */
                person->tier=(s16)(u16)((s32)person->tier+result.unlockCost);
                command=(Command *)W(106)->config;
                command->primaryText=lbl_802E9640; command->secondaryText=lbl_802E9640+32;
                command->primaryValue=(s8)inventoryGetAbilityUpgradeItemCount();
                RESULT(&result,ACTOR,0,0); command->secondaryValue=result.unlockCost; command->labelSelector=0;
                characterUnlockTierAbilities(characterIndex); statusMenuPlaySound(23);
            }
        } else if(INPUT(1)) menu->unk6C=4;
        else if(INPUT(4)) {
            if(menu->unk14!=0) { menu->unk14=0; menu->unk18=1; goto prompt; }
        } else if(INPUT(5) && menu->unk14!=1) {
            menu->unk14=1; menu->unk18=0;
prompt:
            animSetStateAndDelay(A(155+menu->unk14),21,0); statusMenuPlaySound(4);
            animSetStateAndDelay(A(155+menu->unk18),20,0);
        }
        break;
    default:
        if(INPUT(5)) {
            menu->unk8=menu->unk4; menu->unk4=(s32)((u32)menu->unk4+1U);
            if(menu->unk4>=entryCount) menu->unk4=0;
            goto selection;
        }
        if(INPUT(4)) {
            menu->unk8=menu->unk4; menu->unk4=(s32)((u32)menu->unk4-1U);
            if(menu->unk4<0) { menu->unk4=entryCount-1; if(menu->unk4<0) menu->unk4=0; }
selection:
            if(menu->unk8!=menu->unk4) statusMenuPlaySound(0);
        } else if(INPUT(16)) {
            menu->unk28=menu->unk24; menu->unk24=menuFindNextEnabledItem(menu->unk2C,1,menu->unk24,0,7);
            menu->unk6C=6;
        } else if(INPUT(17)) {
            menu->unk28=menu->unk24; menu->unk24=menuFindNextEnabledItem(menu->unk2C,-1,menu->unk24,0,7);
            menu->unk6C=6;
        } else if(INPUT(2)) {
            RESULT(&result,ACTOR,0,0);
            if(menu->unk4==result.nextUnlockRow) {
                RESULT(&result,ACTOR,0,0); entryIndex=result.unlockCost;
                if(entryIndex<=(s8)inventoryGetAbilityUpgradeItemCount()) {
                    menu->unk6C=3; PROMPT_VALUES(); statusMenuPlaySound(2);
                } else statusMenuPlaySound(3);
            } else statusMenuPlaySound(3);
        } else if(INPUT(1)) return -1;
        break;
    }
    return 0;
}

/* NON_MATCHING: statusMenuUpdateAbilityUpgradePromptTransition - pass 1: typed state progression is a strict match; marker retained for handoff. */
void statusMenuUpdateAbilityUpgradePromptTransition(s8 mode)
{
    Menu *menu=CURRENT;
    switch(menu->unk70) {
    case 0: statusMenuSlideAbilityUpgradePrompt((s8)menu->unk44,mode); menu->unk70++; break;
    case 1:
        if(statusMenuHasActiveWidgetAnimation()==0) menu->unk70++;
        else if(INPUT(17) || INPUT(16)) { statusMenuFinishWidgetAnimations(); menu->unk70++; }
        break;
    case 2:
        menu->unk70=0;
        switch(mode) { case 0: menu->unk6C=5; break; case 1: menu->unk6C=2; break; }
        break;
    }
}

/* NON_MATCHING: statusMenuSlideAbilityUpgradePrompt - pass 1: explicit two-argument ABI and typed animation fields change registers and pool slots. */
void statusMenuSlideAbilityUpgradePrompt(s8 page,s8 mode)
{
    s32 transition; u16 firstCommand,lastCommand; f32 x,y; Animation *animation;
    /* [V] page in r3 is unused; mode in r4 comes from literal 0/1 at F9D8. */
    switch(mode) {
    case 0: x=-8.0f; firstCommand=10; y=253.0f; lastCommand=15; transition=4; break;
    case 1: x=-348.0f; firstCommand=15; y=253.0f; lastCommand=15; transition=5; break;
    }
    animation=A(155); animationFinishImmediately(animation);
    MOVE(animation,transition,x-60.0f,y,firstCommand,2);
    animation=A(156); animationFinishImmediately(animation);
    MOVE(animation,-1,x-60.0f,64.0f+y,lastCommand,2);
}

/* NON_MATCHING: statusMenuUpdateAbilityUpgradeCharacterTransition - pass 1: structured state progression is a strict match; marker retained for handoff. */
void statusMenuUpdateAbilityUpgradeCharacterTransition(void)
{
    Menu *menu=CURRENT;
    switch(menu->unk70) {
    case 0: statusMenuSlideAbilityUpgradeCharacterPanels((s8)menu->unk44,1); menu->unk70++; break;
    case 1:
        if(statusMenuHasActiveWidgetAnimation()==0) { statusMenuRefreshAbilityUpgradeCharacter(); menu->unk70++; }
        else if(INPUT(17) || INPUT(16)) { statusMenuFinishWidgetAnimations(); statusMenuRefreshAbilityUpgradeCharacter(); menu->unk70++; }
        break;
    case 2: statusMenuSlideAbilityUpgradeCharacterPanels((s8)menu->unk44,0); menu->unk70++; break;
    case 3:
        if(statusMenuHasActiveWidgetAnimation()==0) menu->unk70++;
        else if(INPUT(17) || INPUT(16)) { statusMenuFinishWidgetAnimations(); menu->unk70++; }
        break;
    case 4: menu->unk70=0; menu->unk6C=2; break;
    }
}

/* NON_MATCHING: statusMenuRefreshAbilityUpgradeCharacter - pass 1: typed results and prompt metadata change stack lifetimes and register allocation. */
void statusMenuRefreshAbilityUpgradeCharacter(void)
{
    Menu *menu=CURRENT; s8 characterIndex; s32 entryIndex; Animation *animation; Result result;
    S[1].unk4=menu->unk24; characterIndex=ACTOR;
    animation=A(menu->unk24); BOTH(animation,-348.0f,61.0f); menuAnimSetExpanded(animation);
    for(entryIndex=0;entryIndex<7;entryIndex++) { animation=A(72+entryIndex); BOTH(animation,668.0f,204.0f); }
    statusMenuInitAbilityUpgradeSelection(); statusMenuShowAbilityUpgradeWidgets();
    for(entryIndex=0;entryIndex<7;entryIndex++) statusMenuInitDisplayList(W(72+entryIndex)->config,characterIndex,(s8)(entryIndex-1),2,0);
    RESULT(&result,ACTOR,0,menu->unk44); statusMenuSetHelpText(result.rows[menu->unk4].unk10);
    PROMPT_VALUES();
}

void statusMenuSlideAbilityUpgradeCharacterPanels(s8 page,s8 mode)
{
    /* [V] Original coordinate slots, checked in this unit's .sdata2. */
    extern const f32 lbl_8034B174,lbl_8034B17C,lbl_8034B188,lbl_8034B18C;
    extern const f32 lbl_8034B190,lbl_8034B194,lbl_8034B150,lbl_8034B198;
    extern const f32 lbl_8034B19C,lbl_8034B1A0;
    Menu *menu=CURRENT; s32 transition,entryIndex; Animation *selected,*animation;
    f32 listX,listY,actorX,actorY,detailX,detailY;
    /* [V] r3/page is overwritten before use; both callers supply literal mode 0/1. */
    switch(mode) {
    case 0:
        listX=lbl_8034B194; listY=lbl_8034B190; actorX=lbl_8034B174; transition=4;
        actorY=lbl_8034B188; detailX=lbl_8034B150; detailY=lbl_8034B198; selected=A(menu->unk24); break;
    case 1:
        listX=lbl_8034B18C; listY=lbl_8034B190; actorX=lbl_8034B17C; transition=5;
        actorY=lbl_8034B188; detailX=lbl_8034B19C; detailY=lbl_8034B1A0; selected=A(menu->unk28); break;
    }
    animationFinishImmediately(selected); MOVE(selected,transition,actorX,actorY,15,2);
    animation=A(72); MOVE(animation,transition,listX,listY,15,0);
    for(entryIndex=0;entryIndex<6;entryIndex++) { animation=A(73+entryIndex); MOVE(animation,-1,listX,listY,15,0); }
    animation=A(96); animationFinishImmediately(animation); MOVE(animation,transition,detailX,detailY,15,3);
}

void statusMenuSlideAbilityUpgradeOut(void)
{
    /* [V] Original coordinate slots, checked in this unit's .sdata2. */
    extern const f32 lbl_8034B17C,lbl_8034B1A4,lbl_8034B1A8,lbl_8034B1AC,lbl_8034B178;
    extern const f32 lbl_8034B1B0,lbl_8034B18C,lbl_8034B190,lbl_8034B19C,lbl_8034B1A0;
    s32 entryIndex; Animation *animation;
    animation=A(33); MOVE(animation,5,lbl_8034B17C,lbl_8034B1A4,15,0);
    animation=A(106); MOVE(animation,5,lbl_8034B17C,lbl_8034B1A8,15,1);
    animation=A(155); MOVE(animation,-1,lbl_8034B1AC,lbl_8034B178,15,1);
    animation=A(156); MOVE(animation,-1,lbl_8034B1AC,lbl_8034B1B0,15,1);
    for(entryIndex=0;entryIndex<7;entryIndex++) { animation=A(72+entryIndex); MOVE(animation,-1,lbl_8034B18C,lbl_8034B190,15,0); }
    animation=A(96); MOVE(animation,-1,lbl_8034B19C,lbl_8034B1A0,15,0);
}

void statusMenuSlideAbilityUpgradeIn(void)
{
    /* [V] Original coordinate slots, checked in this unit's .sdata2. */
    extern const f32 lbl_8034B174,lbl_8034B1A8,lbl_8034B194;
    extern const f32 lbl_8034B190,lbl_8034B150,lbl_8034B198;
    s32 entryIndex; Animation *animation;
    animation=A(106); MOVE(animation,4,lbl_8034B174,lbl_8034B1A8,10,0);
    for(entryIndex=0;entryIndex<7;entryIndex++) { animation=A(72+entryIndex); MOVE(animation,-1,lbl_8034B194,lbl_8034B190,15,0); }
    animation=A(96); MOVE(animation,-1,lbl_8034B150,lbl_8034B198,15,0);
}

void statusMenuPositionAbilityUpgradeWidgets(void)
{
    /* [V] Original coordinate slots, checked in this unit's .sdata2. */
    extern const f32 lbl_8034B17C,lbl_8034B1A8,lbl_8034B1AC,lbl_8034B178;
    extern const f32 lbl_8034B1B0,lbl_8034B18C,lbl_8034B190,lbl_8034B19C,lbl_8034B1A0;
    s32 entryIndex; Animation *animation;
    animation=A(106); BOTH(animation,lbl_8034B17C,lbl_8034B1A8);
    animation=A(155); BOTH(animation,lbl_8034B1AC,lbl_8034B178);
    animation=A(156); BOTH(animation,lbl_8034B1AC,lbl_8034B1B0);
    for(entryIndex=0;entryIndex<7;entryIndex++) { animation=A(72+entryIndex); BOTH(animation,lbl_8034B18C,lbl_8034B190); }
    animation=A(96); BOTH(animation,lbl_8034B19C,lbl_8034B1A0);
}

/* NON_MATCHING: statusMenuShowAbilityUpgradeWidgets - pass 1: compiler unrolls the typed visibility loop to a strict match; marker retained for handoff. */
void statusMenuShowAbilityUpgradeWidgets(void)
{
    Menu *menu=CURRENT; s32 entryIndex;
    statusMenuFinishAnimationsAndHideWidgets(); W(S[1].unk4)->visible=1;
    for(entryIndex=0;entryIndex<C.partyCount;entryIndex++) W(entryIndex)->visible=1;
    W(33)->visible=1; W(106)->visible=1; W(155)->visible=1; W(156)->visible=1; W(72)->visible=1;
    for(entryIndex=0;entryIndex<6;entryIndex++) if(menu->unk1C&(1U<<entryIndex)) W(73+entryIndex)->visible=1;
    W(96)->visible=1; W(100)->visible=0;
}

/* NON_MATCHING: statusMenuInitAbilityUpgradeSelection - pass 1: typed results and bounded mask loop change stack layout and unrolling. */
void statusMenuInitAbilityUpgradeSelection(void)
{
    Menu *menu=CURRENT; s8 characterIndex=ACTOR; s32 entryIndex; u32 mask; Result result;
    for(entryIndex=0;entryIndex<6;entryIndex++) statusMenuInitDisplayList(W(73+entryIndex)->config,characterIndex,(s8)entryIndex,2,0);
    PROMPT_VALUES();
    menu->unk44=0; menu->unk4=0; characterIndex=ACTOR;
    RESULT(&result,characterIndex,0,menu->unk44);
    W(73)->depth=-4000.0f; W(74)->depth=-4000.0f; W(75)->depth=-4000.0f;
    W(76)->depth=-4000.0f; W(77)->depth=-4000.0f; W(78)->depth=-4000.0f;
    for(entryIndex=0;entryIndex<6;entryIndex++) {
        RESULT(&result,characterIndex,entryIndex,0);
        if(result.category!=-1) { menu->unk44=0; break; }
    }
    W(73)->depth+=150.0f;
    W(73)->depth+=150.0f;
    menu->unk4C=result.listMode;
    mask=0;
    for(entryIndex=0;entryIndex<6;entryIndex++) { RESULT(&result,characterIndex,entryIndex,0); if(result.category!=-1) mask|=1U<<entryIndex; }
    menu->unk1C=mask; menu->unk24=S[1].unk4; menu->unk28=S[1].unk4; menu->unk2C=0;
    /* [V] For a positive signed-byte entryCount, the reference ORs slw(1,entryIndex).
     * The firstRow 32 iterations saturate the word; later slw results cannot
     * add any bits. This bound also keeps every C shift defined. */
    mask=0;
    for(entryIndex=0;entryIndex<C.partyCount && entryIndex<32;entryIndex++) mask|=1U<<entryIndex;
    menu->unk2C=mask;
}

s32 statusMenuGetNextAbilityUpgradeRow(void)
{
    u8 characterIndex;
    Result result;
    characterIndex=ACTOR;
    RESULT(&result,(s8)characterIndex,0,0); return result.nextUnlockRow;
}

s32 statusMenuGetAbilityUpgradeCost(void)
{
    u8 characterIndex;
    Result result;
    characterIndex=ACTOR;
    RESULT(&result,(s8)characterIndex,0,0); return result.unlockCost;
}

#pragma dont_inline reset
