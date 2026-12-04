#include "game/status_menu/status_menu_equipment_slots.h"
#include "game/system/game_state.h"

#pragma dont_inline on

typedef statusMenuSelectionStateView Menu;
typedef statusMenuContextView Context;
typedef statusMenuWidgetStorageView Widget;
typedef statusMenuAnimationStorage Animation;
typedef statusMenuEquipmentCharacterView Person;
typedef statusMenuEquipmentSlotDetailConfig Config;
typedef worldMapSpriteImageView Sprite;

#ifdef __MWERKS__
typedef char statusMenuEquipmentSlotMenuTableSize[sizeof(Menu)*22==0xA50?1:-1];
#endif

extern Context lbl_80306F88;
extern Menu lbl_80307638[22];
extern UnkTask *lbl_8034710C;
extern s32 lbl_80347110;
extern void *lbl_80347154;
extern worldMapImageArchiveView *lbl_803470F0;
extern s32 inputGetButtonPressWithRepeat(void *,s32),statusMenuHasActiveWidgetAnimation(void);
extern void statusMenuFinishWidgetAnimations(void),statusMenuSetCurrentMenu(s32),statusMenuSetHelpText(void *);
extern void *itemGetHelpText(s16);
extern void statusMenuSetControlFlags(Menu *,s32,s32,s32,s32,s32);
extern void statusMenuSetComparisonCharacter(s32),statusMenuLoadItemDetailCache(s8,s32,s8),statusMenuFinishAnimationsAndHideWidgets(void);
extern void statusMenuInitEquipmentDetailConfig(Config *,s8,s8,s8,f32);
extern void menuAnimSetMoveTarget(Animation *,u16,s32,f32,f32),animSetStateAndDelay(Animation *,u16,u16);
extern void animationFinishImmediately(Animation *),menuAnimSetExpanded(Animation *),menuAnimSetCollapsed(Animation *);
extern void statusMenuSetWidgetTargetPosition(Animation *,f32,f32),statusMenuSetWidgetPosition(Animation *,f32,f32);
extern Sprite *spriteImageArchiveGetImage(worldMapImageArchiveView *,s32);
extern void mapEnqueueDrawRequest(Sprite *,s32,f32,f32,f32),statusMenuPlaySound(s32);
extern s32 menuFindNextEnabledItem(u32,s32,s32,s32,s32);

#define C lbl_80306F88
#define S lbl_80307638
#define M (*(Menu **)lbl_8034710C->unk24)
#define W(i) ((Widget *)C.widgetTasks[i]->unk24)
#define A(i) (&W(i)->transform.animation)
#define INPUT(code) inputGetButtonPressWithRepeat(lbl_80347154,code)
#define MOVE(anim,mode,x,y,command,delay) do { \
    menuAnimSetMoveTarget(anim,6,mode,x,y); animSetStateAndDelay(anim,command,delay); \
} while(0)
#define EQUIP_SWITCH(index,person,value,slot) do { \
    switch(index) { \
    case 0: value=(person)->weaponId; slot=0; break; \
    case 1: value=(person)->armorId; slot=1; break; \
    case 2: value=(person)->accessoryId; slot=2; break; \
    } \
} while(0)
#define ITEM_SWITCH(index,person,value) do { \
    switch(index) { \
    case 0: value=(person)->weaponId; break; \
    case 1: value=(person)->armorId; break; \
    case 2: value=(person)->accessoryId; break; \
    } \
} while(0)
#define ENTER_MENU(index,field) do { \
    C.field=0; lbl_80347110=index; statusMenuSetCurrentMenu(index); \
} while(0)

/* NON_MATCHING: statusMenuUpdateEquipmentSlotSelection - mask, equipment and arrow-work register allocation retains an extra zero initialization */
s32 statusMenuUpdateEquipmentSlotSelection(void)
{
    Menu *states=S;
    Context *context=&C;
    Menu *menu=M;
    s32 characterId,itemId,cacheIndex,slotIndex;
    u32 partySlotMask;
    Person *character;
    Config *detailConfig;
    switch(context->menuPhases[8]) {
    case 0:
        menu->secondaryIndex=states[1].selectionIndex;
        menu->previousSecondaryIndex=states[1].selectionIndex;
        partySlotMask=0;
        menu->enabledSecondaryMask=partySlotMask;
        slotIndex=0;
        while(slotIndex<context->partyCount) { partySlotMask|=1U<<slotIndex; slotIndex++; }
        menu->enabledSecondaryMask=partySlotMask;
        statusMenuSetControlFlags(menu,1,0,0,1,0);
        statusMenuSetHelpText(0);
        statusMenuShowEquipmentSlotWidgets(); statusMenuResetEquipmentSlotWidgetPositions(); statusMenuAnimateEquipmentSlotEntry();
        characterId=gameState.party[states[1].selectionIndex];
        statusMenuSetComparisonCharacter(characterId);
        character=(Person *)(&gameState.characters[characterId]);
        for(slotIndex=0;slotIndex<3;slotIndex++) {
            detailConfig=(Config *)W(90+slotIndex)->config;
            EQUIP_SWITCH(slotIndex,character,itemId,cacheIndex);
            statusMenuLoadItemDetailCache((s8)cacheIndex,itemId,(s8)(slotIndex+1));
            statusMenuInitEquipmentDetailConfig(detailConfig,(s8)slotIndex,(s8)cacheIndex,(s8)(slotIndex+1),1.0f);
        }
        ITEM_SWITCH(menu->selectionIndex,character,itemId);
        if(itemId!=-1) statusMenuSetHelpText(itemGetHelpText((s16)itemId));
        else statusMenuSetHelpText(0);
        context->menuPhases[8]=2;
        break;
    case 2:
        if(statusMenuHasActiveWidgetAnimation()==0) context->menuPhases[8]=3;
        else if(INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); context->menuPhases[8]=3; }
        break;
    case 3: {
        s32 inputResult=statusMenuPollEquipmentSlotInput();
        Context *drawContext=&C;
        Sprite *sprite;
        Widget *characterWidget;
        if(drawContext->partyCount>1) {
            characterWidget=W(states[1].selectionIndex);
            sprite=spriteImageArchiveGetImage(lbl_803470F0,69);
            sprite->positionX=24.0f+characterWidget->transform.position.x;
            sprite->positionY=-16.0f+characterWidget->transform.position.y;
            mapEnqueueDrawRequest(sprite,0,-5850.0f,1.0f,drawContext->partyArrowAlpha);
            sprite=spriteImageArchiveGetImage(lbl_803470F0,70);
            sprite->positionX=272.0f+characterWidget->transform.position.x;
            sprite->positionY=-16.0f+characterWidget->transform.position.y;
            mapEnqueueDrawRequest(sprite,0,-5850.0f,1.0f,drawContext->partyArrowAlpha);
        }
        switch(inputResult) {
        case -1: context->menuPhases[8]=24; break;
        case 0: break;
        case 1: context->menuPhases[8]=12; break;
        }
        break;
    }
    case 12:
        statusMenuAnimateEquipmentSlotConfirm(); context->menuPhases[8]=18;
        break;
    case 18:
        if(statusMenuHasActiveWidgetAnimation()==0) { ENTER_MENU(9,menuPhases[9]); }
        else if(INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); ENTER_MENU(9,menuPhases[9]); }
        break;
    case 24:
        statusMenuAnimateEquipmentSlotCancel(); context->menuPhases[8]=19;
        break;
    case 19:
        if(statusMenuHasActiveWidgetAnimation()==0) { ENTER_MENU(3,menuPhases[3]); }
        else if(INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); ENTER_MENU(3,menuPhases[3]); }
        break;
    case 1: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11:
    case 13: case 14: case 15: case 16: case 17: case 20: case 21: case 22: case 23:
        break;
    }
    return 0;
}

/* NON_MATCHING: statusMenuPollEquipmentSlotInput - input branch layout and typed task-array anchor use different loads and registers */
s32 statusMenuPollEquipmentSlotInput(void)
{
    s32 characterId=gameState.party[S[1].selectionIndex];
    Menu *menu=M;
    Person *character;
    s32 itemId;
    statusMenuSetComparisonCharacter(characterId);
    character=(Person *)(&gameState.characters[characterId]);
    ITEM_SWITCH(menu->selectionIndex,character,itemId);
    if(itemId!=-1) statusMenuSetHelpText(itemGetHelpText((s16)itemId));
    else statusMenuSetHelpText(0);
    switch(menu->inputState) {
    case 6: statusMenuUpdateEquipmentSlotCharacterSwitch(); break;
    default:
        if(INPUT(5)) {
            menu->previousSelectionIndex=menu->selectionIndex; menu->selectionIndex++;
            if(menu->selectionIndex>=3) menu->selectionIndex=0;
        } else if(INPUT(4)) {
            menu->previousSelectionIndex=menu->selectionIndex; menu->selectionIndex--;
            if(menu->selectionIndex<0) menu->selectionIndex=2;
        } else if(INPUT(2)) { statusMenuPlaySound(2); return 1; }
        else if(INPUT(1)) { statusMenuPlaySound(5); return -1; }
        else if(INPUT(17)) {
            menu->previousSecondaryIndex=menu->secondaryIndex;
            menu->secondaryIndex=menuFindNextEnabledItem(menu->enabledSecondaryMask,-1,menu->secondaryIndex,0,7);
            goto page;
        } else if(INPUT(16)) {
            menu->previousSecondaryIndex=menu->secondaryIndex;
            menu->secondaryIndex=menuFindNextEnabledItem(menu->enabledSecondaryMask,1,menu->secondaryIndex,0,7);
            goto page;
        } else break;
        animSetStateAndDelay(A(90+menu->selectionIndex),21,0);
        statusMenuPlaySound(4);
        animSetStateAndDelay(A(90+menu->previousSelectionIndex),20,0);
        break;
    }
    return 0;
page:
    menu->inputState=6;
    return 0;
}

void statusMenuUpdateEquipmentSlotCharacterSwitch(void)
{
    Menu *menu=M;
    switch(menu->transitionState) {
    case 0:
        statusMenuSlideEquipmentSlotCharacterPanels((s8)menu->pageIndex,1); menu->transitionState++; break;
    case 1:
        if(statusMenuHasActiveWidgetAnimation()==0) { statusMenuRefreshEquipmentSlotCharacter(); menu->transitionState++; }
        else if(INPUT(17)||INPUT(16)) { statusMenuFinishWidgetAnimations(); statusMenuRefreshEquipmentSlotCharacter(); menu->transitionState++; }
        break;
    case 2:
        statusMenuSlideEquipmentSlotCharacterPanels((s8)menu->pageIndex,0); menu->transitionState++; break;
    case 3:
        if(statusMenuHasActiveWidgetAnimation()==0) menu->transitionState++;
        else if(INPUT(17)||INPUT(16)) { statusMenuFinishWidgetAnimations(); menu->transitionState++; }
        break;
    case 4:
        menu->transitionState=0; menu->inputState=2; break;
    }
}

/* NON_MATCHING: statusMenuRefreshEquipmentSlotCharacter - selector and state/player base registers differ after bounded permutation and three local lifetime probes */
void statusMenuRefreshEquipmentSlotCharacter(void)
{
    s32 itemId,cacheIndex;
    Menu *menu=M;
    Menu *states=S;
    s32 partySlot=menu->secondaryIndex;
    s32 characterId=gameState.party[partySlot];
    Person *character;
    s32 slotIndex;
    Animation *animation;
    states[1].selectionIndex=partySlot;
    animation=A(partySlot);
    statusMenuSetWidgetTargetPosition(animation,-348.0f,61.0f);
    statusMenuSetWidgetPosition(animation,-348.0f,61.0f);
    menuAnimSetExpanded(animation);
    character=(Person *)(&gameState.characters[characterId]);
    for(slotIndex=0;slotIndex<3;slotIndex++) {
        EQUIP_SWITCH(slotIndex,character,itemId,cacheIndex);
        statusMenuLoadItemDetailCache((s8)cacheIndex,itemId,(s8)(slotIndex+1));
    }
}

/* [V] The complete reference overwrites incoming r3 before using it. */
/* NON_MATCHING: statusMenuSlideEquipmentSlotCharacterPanels - row animation and vertical-offset lifetimes use different registers */
void statusMenuSlideEquipmentSlotCharacterPanels(s8 unused,s8 mode)
{
    Animation *helpTextAnimation;
    s32 rowMoveMode,rowOffsetY,slotIndex;
    Menu *menu=M;
    Animation *animation;
    f32 characterX,characterY,helpTextX,helpTextY,rowX,comparisonY;
    switch(mode) {
    case 0:
        animation=A(menu->secondaryIndex); characterX=-8.0f; characterY=61.0f; helpTextX=24.0f;
        helpTextY=384.0f; rowX=328.0f; comparisonY=194.0f; rowMoveMode=4; break;
    case 1:
        animation=A(menu->previousSecondaryIndex); characterX=-348.0f; characterY=61.0f; helpTextX=632.0f;
        helpTextY=480.0f; rowX=668.0f; comparisonY=194.0f; rowMoveMode=5; break;
    }
    animationFinishImmediately(animation); MOVE(animation,-1,characterX,characterY,15,0);
    animation=A(104);
    animationFinishImmediately(animation); MOVE(animation,-1,characterX,comparisonY,15,1);
    for(slotIndex=0,rowOffsetY=0;slotIndex<3;slotIndex++,rowOffsetY+=88) {
        animation=A(90+slotIndex);
        animationFinishImmediately(animation); MOVE(animation,rowMoveMode,rowX,characterY+(f32)rowOffsetY,15,(u16)slotIndex);
    }
    helpTextAnimation=A(96);
    animationFinishImmediately(helpTextAnimation); MOVE(helpTextAnimation,-1,helpTextX,helpTextY,15,0);
}

/* NON_MATCHING: statusMenuAnimateEquipmentSlotCancel - selection counter and loop animation registers differ after bounded permutation and three local lifetime probes */
void statusMenuAnimateEquipmentSlotCancel(void)
{
    s32 rowY;
    Animation *helpTextAnimation;
    s32 slotIndex;
    {
        Animation *animation=A(34);
        MOVE(animation,-1,-348.0f,125.0f,15,0);
    }
    {
        Animation *animation=A(104);
        MOVE(animation,-1,-348.0f,194.0f,15,1);
    }
    for(slotIndex=0,rowY=61;slotIndex<3;slotIndex++,rowY+=88) {
        Animation *animation=A(90+slotIndex); MOVE(animation,5,668.0f,(f32)rowY,15,(u16)slotIndex);
    }
    helpTextAnimation=A(96); MOVE(helpTextAnimation,-1,632.0f,480.0f,15,0);
}

void statusMenuAnimateEquipmentSlotConfirm(void)
{
    s32 rowY;
    Animation *helpTextAnimation;
    s32 slotIndex;
    for(slotIndex=0,rowY=61;slotIndex<3;slotIndex++,rowY+=88) {
        Animation *animation=A(90+slotIndex); MOVE(animation,5,668.0f,(f32)rowY,15,(u16)slotIndex);
    }
    helpTextAnimation=A(96); MOVE(helpTextAnimation,-1,632.0f,480.0f,15,0);
}

void statusMenuAnimateEquipmentSlotEntry(void)
{
    s32 rowY;
    Animation *helpTextAnimation;
    Animation *rowAnimation;
    s32 slotIndex;
    Menu *menu=M;
    {
        Animation *animation=A(104); MOVE(animation,-1,-8.0f,194.0f,10,0);
    }
    for(slotIndex=0,rowY=61;slotIndex<3;slotIndex++,rowY+=88) {
        rowAnimation=A(90+slotIndex);
        menuAnimSetMoveTarget(rowAnimation,6,4,328.0f,(f32)rowY);
        if(slotIndex==menu->selectionIndex) animSetStateAndDelay(rowAnimation,10,(u16)slotIndex);
        else animSetStateAndDelay(rowAnimation,15,(u16)(slotIndex+1));
    }
    helpTextAnimation=A(96); MOVE(helpTextAnimation,-1,24.0f,384.0f,15,0);
}

/* NON_MATCHING: statusMenuResetEquipmentSlotWidgetPositions - row and container coordinate counters use different registers */
void statusMenuResetEquipmentSlotWidgetPositions(void)
{
    s32 widgetOffset,widgetY;
    Animation *animation;
    f32 positionY;
    for(widgetOffset=0,widgetY=61;widgetOffset<3;widgetOffset++,widgetY+=88) {
        animation=A(90+widgetOffset); positionY=(f32)widgetY;
        menuAnimSetCollapsed(animation);
        statusMenuSetWidgetTargetPosition(animation,668.0f,positionY);
        statusMenuSetWidgetPosition(animation,668.0f,positionY);
    }
    for(widgetOffset=0,widgetY=194;widgetOffset<2;widgetOffset++,widgetY+=64) {
        animation=A(104+widgetOffset); positionY=(f32)widgetY;
        menuAnimSetCollapsed(animation);
        statusMenuSetWidgetTargetPosition(animation,-348.0f,positionY);
        statusMenuSetWidgetPosition(animation,-348.0f,positionY);
    }
    animation=A(96);
    statusMenuSetWidgetTargetPosition(animation,632.0f,480.0f);
    statusMenuSetWidgetPosition(animation,632.0f,480.0f);
}

void statusMenuShowEquipmentSlotWidgets(void)
{
    Menu *states=S;
    s32 partySlot;
    statusMenuFinishAnimationsAndHideWidgets();
    W(S[1].selectionIndex)->visible=1;
    for(partySlot=0;partySlot<C.partyCount;partySlot++) W(partySlot)->visible=1;
    W(states[3].selectionIndex+31)->visible=1;
    W(104)->visible=1; W(105)->visible=1;
    W(90)->visible=1; W(91)->visible=1; W(92)->visible=1; W(96)->visible=1;
}

/* [V] Assigned trailing zero scalar after the 125.0f literal. */
const f32 lbl_8034AEC4=0.0f;
