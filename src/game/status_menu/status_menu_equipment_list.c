#include "game/status_menu/status_menu_equipment_list.h"
#include "game/system/game_state.h"

#pragma dont_inline on

typedef statusMenuEquipmentContextView Context;
typedef statusMenuSelectionStateView Menu;
typedef statusMenuListQueryView Result;
typedef statusMenuWidgetStorageView Widget;
typedef statusMenuAnimationStorage Animation;
typedef statusMenuEquipmentCharacterView Person;
typedef worldMapSpriteImageView Sprite;

extern Context lbl_80306F88;
extern Menu lbl_80307638[22];
extern UnkTask *lbl_8034710C;
extern void *lbl_80347154;
extern s32 lbl_80347110,lbl_80347128;
extern worldMapImageArchiveView *lbl_803470F0;
extern s32 inputGetButtonPressWithRepeat(void *,s32),statusMenuHasActiveWidgetAnimation(void);
extern void statusMenuFinishWidgetAnimations(void),statusMenuSetCurrentMenu(s32),statusMenuFinishAnimationsAndHideWidgets(void),statusMenuPlaySound(s32);
extern void statusMenuSetHelpText(s32),statusMenuRefreshEquipmentComparisonCache(void),partyRecalcDerivedStats(void);
extern void statusMenuQueryListPage(Result *,s32,s32,s32,s32);
extern s32 statusMenuCountListPageEntries(s32,s32,s32,s32),statusMenuGetListPageCount(s32,s32,s32,s32),fn_80195B34(s32);
extern void statusMenuSetControlFlags(Menu *,s32,s32,s32,s32,s32);
extern void statusMenuInitDisplayList(statusMenuEquipmentDisplayListConfig *,s32,s32,s32,s32);
extern void statusMenuInitWeaponElementSelector(statusMenuEquipmentElementSelectorConfig *,Menu *);
extern s32 statusMenuGetAvailableWeaponElementMask(void);
extern s32 menuFindNextEnabledItem(u32,s32,s32,s32,s32);
extern void menuAnimSetMoveTarget(Animation *,u16,s32,f32,f32),animSetStateAndDelay(Animation *,u16,u16);
extern void statusMenuSetWidgetTargetPosition(Animation *,f32,f32),statusMenuSetWidgetPosition(Animation *,f32,f32);
extern Sprite *spriteImageArchiveGetImage(worldMapImageArchiveView *,s32);
extern void spriteDrawImageQuadsWithStateDefaultTexture(Sprite *,f32,f32,f32,f32,s32,s32,s32);

extern const f32 statusMenuEquipmentListLeftHiddenX,statusMenuEquipmentListElementPanelY,statusMenuEquipmentListLeftPanelVisibleX,statusMenuEquipmentListDetailY,statusMenuEquipmentListActionHeaderY;
extern const f32 statusMenuEquipmentListLeftInsetX,statusMenuEquipmentListPageArrowOffsetY,statusMenuEquipmentListPageArrowDepth,statusMenuEquipmentListPageArrowAngle,statusMenuEquipmentListPageArrowBrightness,statusMenuEquipmentListRightArrowOffsetX;
extern const f32 statusMenuEquipmentListVisibleX,statusMenuEquipmentListY,statusMenuEquipmentListHelpVisibleY,statusMenuEquipmentListCharacterPanelY,statusMenuEquipmentListRightHiddenX,statusMenuEquipmentListAvailabilityY;
extern const f32 statusMenuEquipmentListHelpHiddenX,statusMenuEquipmentListHelpHiddenY,statusMenuEquipmentListBaseDepth,statusMenuEquipmentListSelectedDepthStepWithPadding[2];

#define C lbl_80306F88
#define S lbl_80307638
#define M (*(Menu **)lbl_8034710C->unk24)
#define W(index) ((Widget *)C.widgetTasks[index]->unk24)
#define A(index) (&W(index)->transform.animation)
#define ACTOR (gameState.party[S[1].selectionIndex])
#define INPUT(code) inputGetButtonPressWithRepeat(lbl_80347154,code)
#define MOVE(animation,mode,x,y,command,delay) do { \
    menuAnimSetMoveTarget(animation,6,mode,x,y); animSetStateAndDelay(animation,command,delay); \
} while(0)
#define BOTH(animation,x,y) do { statusMenuSetWidgetTargetPosition(animation,x,y); statusMenuSetWidgetPosition(animation,x,y); } while(0)
#define ENTER_MENU(index) do { C.menuPhases[index]=0; lbl_80347110=index; statusMenuSetCurrentMenu(index); } while(0)

#pragma dont_inline off
static inline Widget *widget_at(s32 index)
{
    return (Widget *)C.widgetTasks[index]->unk24;
}
#pragma dont_inline on

/* NON_MATCHING: statusMenuApplyEquipmentListSelection - Item-width, cached-characterId and declaration-order probes retain character/itemId/animation registers; category reload, weapon confirmation and both unequip paths were reviewed. */
void statusMenuApplyEquipmentListSelection(void)
{
    Result pageResult;
    Menu *menuStates=S;
    Menu *menu=M;
    Person *character=(Person *)(&gameState.characters[gameState.party[menuStates[1].selectionIndex]]);
    Animation *animation;
    s32 itemId;
    statusMenuQueryListPage(&pageResult,gameState.party[menuStates[1].selectionIndex],menuStates[8].selectionIndex+1,menu->pageIndex,3);
    itemId=pageResult.rows[menu->selectionIndex].entryId;
    switch(menuStates[8].selectionIndex+1) {
    case 1:
        if(menu->inputState==1) {
            lbl_80347128=1;
            animation=A(105); MOVE(animation,4,statusMenuEquipmentListLeftHiddenX,statusMenuEquipmentListElementPanelY,10,0);
            animation=A(95); MOVE(animation,-1,statusMenuEquipmentListLeftPanelVisibleX,statusMenuEquipmentListElementPanelY,10,0);
            menu->inputState=6; statusMenuPlaySound(2);
        } else {
            if(lbl_80347128==1) {
                character->weaponId=(s16)itemId; character->weaponElement=(s8)fn_80195B34(menu->categoryIndex);
                partyRecalcDerivedStats(); statusMenuPlaySound(22);
            }
            animation=A(95); MOVE(animation,4,statusMenuEquipmentListLeftHiddenX,statusMenuEquipmentListElementPanelY,10,0);
            animation=A(105); MOVE(animation,-1,statusMenuEquipmentListLeftPanelVisibleX,statusMenuEquipmentListElementPanelY,10,0);
            menu->inputState=6; lbl_80347128=0;
        }
        break;
    case 2:
        if(itemId==character->armorId) itemId=-1;
        character->armorId=(s16)itemId; partyRecalcDerivedStats();
        if(itemId==-1) statusMenuPlaySound(2); else statusMenuPlaySound(22);
        break;
    case 3:
        if(itemId==character->accessoryId) itemId=-1;
        character->accessoryId=(s16)itemId; partyRecalcDerivedStats();
        if(itemId==-1) statusMenuPlaySound(2); else statusMenuPlaySound(22);
        break;
    }
}

/* NON_MATCHING: statusMenuUpdateEquipmentList - Staged category/roster and pointer-lifetime probes retain record/task registers and root-address scheduling; all25 state routes and both initialization branches were reviewed. */
s32 statusMenuUpdateEquipmentList(void)
{
    Context *context=&C;
    Menu *menuStates=S;
    Menu *menu=M;
    Result pageResult;
    Animation *animation;
    s32 characterId,inputResult,index;
    s8 *partyRoster;
    switch(context->menuPhases[9]) {
    case 0: case 1:
        statusMenuInitEquipmentListSelection(); statusMenuShowEquipmentListWidgets();
        index=menuStates[8].selectionIndex; partyRoster=gameState.party;
        statusMenuInitDisplayList(W(index+67)->config,partyRoster[menuStates[1].selectionIndex],(s8)(index+1),3,0);
        statusMenuInitWeaponElementSelector(W(95)->config,menu);
        characterId=partyRoster[menuStates[1].selectionIndex];
        statusMenuQueryListPage(&pageResult,characterId,menuStates[8].selectionIndex+1,menu->pageIndex,3);
        statusMenuSetHelpText(pageResult.rows[menu->selectionIndex].helpText); statusMenuRefreshEquipmentComparisonCache();
        if(statusMenuCountListPageEntries(characterId,(s8)(menuStates[8].selectionIndex+1),3,0)>0) {
            statusMenuResetEquipmentListWidgetPositions(); statusMenuAnimateEquipmentListEntrance(); context->menuPhases[9]=2;
        } else { statusMenuResetEquipmentListWidgetPositions(); statusMenuAnimateEmptyEquipmentListEntrance(); context->menuPhases[9]=2; }
        break;
    case 2:
        if(statusMenuHasActiveWidgetAnimation()==0) context->menuPhases[9]=3;
        else if(INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); context->menuPhases[9]=3; }
        break;
    case 3:
        inputResult=statusMenuHandleEquipmentListInput(); statusMenuDrawEquipmentListPageArrows();
        switch(inputResult) {
        case -1: W(99)->visible=0; context->menuPhases[9]=24; break;
        case 0: break;
        case 1: context->menuPhases[9]=12; break;
        }
        break;
    case 12:
        animation=A(menuStates[1].selectionIndex); MOVE(animation,4,statusMenuEquipmentListLeftHiddenX,statusMenuEquipmentListDetailY,15,0);
        animation=A(menuStates[3].selectionIndex+31); MOVE(animation,4,statusMenuEquipmentListLeftHiddenX,statusMenuEquipmentListActionHeaderY,15,1);
        context->menuPhases[9]=18; break;
    case 18:
        if(statusMenuHasActiveWidgetAnimation()==0) { ENTER_MENU(6); }
        else if(INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); ENTER_MENU(6); }
        break;
    case 24: statusMenuAnimateEquipmentListExit(); context->menuPhases[9]=19; break;
    case 19:
        if(statusMenuHasActiveWidgetAnimation()==0) { ENTER_MENU(8); }
        else if(INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); ENTER_MENU(8); }
        break;
    case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11:
    case 13: case 14: case 15: case 16: case 17: case 20: case 21: case 22: case 23:
        break;
    }
    return 0;
}

#pragma dont_inline off
/* NON_MATCHING: statusMenuDrawEquipmentListPageArrows - GPR/FPR argument-order, const/mutable cursor, staged signed-byte and inline-accessor probes retain initial menu/player load order and swapped cursor/context registers; both complete draws were reviewed. */
void statusMenuDrawEquipmentListPageArrows(void)
{
    Widget *listHeader=widget_at(65);
    Context *context=&C;
    Menu *menuStates=S;
    Menu *menu=M;
    Sprite *sprite;
    s8 characterId,equipmentCategory,pageIndex;
    characterId=ACTOR; equipmentCategory=(s8)(menuStates[8].selectionIndex+1); pageIndex=(s8)menu->pageIndex;
    if(statusMenuGetListPageCount(characterId,equipmentCategory,3,pageIndex)>1) {
        sprite=spriteImageArchiveGetImage(lbl_803470F0,98);
        sprite->positionX=statusMenuEquipmentListLeftInsetX+listHeader->transform.position.x;
        sprite->positionY=statusMenuEquipmentListPageArrowOffsetY+listHeader->transform.position.y;
        spriteDrawImageQuadsWithStateDefaultTexture(sprite,statusMenuEquipmentListPageArrowDepth,statusMenuEquipmentListPageArrowAngle,statusMenuEquipmentListPageArrowBrightness,context->pageArrowAlpha,0,0,1);
        sprite=spriteImageArchiveGetImage(lbl_803470F0,99);
        sprite->positionX=statusMenuEquipmentListRightArrowOffsetX+listHeader->transform.position.x;
        sprite->positionY=statusMenuEquipmentListPageArrowOffsetY+listHeader->transform.position.y;
        spriteDrawImageQuadsWithStateDefaultTexture(sprite,statusMenuEquipmentListPageArrowDepth,statusMenuEquipmentListPageArrowAngle,statusMenuEquipmentListPageArrowBrightness,context->pageArrowAlpha,0,0,1);
    }
}

#pragma dont_inline on

/* NON_MATCHING: statusMenuHandleEquipmentListInput - Count/roster declaration and common-return forms retain query-argument and navigation registers; all three active phases, wrap rules, sounds and cancellation paths were reviewed. */
s32 statusMenuHandleEquipmentListInput(void)
{
    Result pageResult;
    s32 pageCount,entryCount;
    Menu *menuStates=S;
    s8 *partyRoster=gameState.party;
    Menu *menu=M;
    s32 characterId=partyRoster[menuStates[1].selectionIndex];
    entryCount=statusMenuCountListPageEntries(characterId,(s8)(menuStates[8].selectionIndex+1),3,(s8)menu->pageIndex);
    pageCount=statusMenuGetListPageCount(characterId,(s8)(menuStates[8].selectionIndex+1),3,(s8)menu->pageIndex);
    if(entryCount<=0) { W(99)->visible=0; menu->selectionIndex=0; }
    else W(99)->visible=1;
    statusMenuQueryListPage(&pageResult,partyRoster[menuStates[1].selectionIndex],menuStates[8].selectionIndex+1,menu->pageIndex,3);
    statusMenuSetHelpText(pageResult.rows[menu->selectionIndex].helpText);
    if(entryCount<=0) {
        if(INPUT(1)) { statusMenuPlaySound(5); return -1; }
        goto done;
    }
    switch(menu->inputState) {
    case 1:
        menu->inputState=1; statusMenuSetControlFlags(menu,1,0,0,0,1);
        if(INPUT(5)) {
            menu->previousSelectionIndex=menu->selectionIndex; menu->selectionIndex++;
            if(menu->selectionIndex>=entryCount) menu->selectionIndex=0;
            if(menu->previousSelectionIndex!=menu->selectionIndex) goto refresh;
        } else if(INPUT(4)) {
            menu->previousSelectionIndex=menu->selectionIndex; menu->selectionIndex--;
            if(menu->selectionIndex<0) menu->selectionIndex=entryCount-1;
            if(menu->previousSelectionIndex!=menu->selectionIndex) goto refresh;
        } else if(INPUT(7)) {
            menu->previousPageIndex=menu->pageIndex; menu->pageIndex++;
            if(menu->pageIndex>=pageCount) menu->pageIndex=0;
            if(menu->previousPageIndex!=menu->pageIndex) goto page_refresh;
        } else if(INPUT(6)) {
            menu->previousPageIndex=menu->pageIndex; menu->pageIndex--;
            if(menu->pageIndex<0) menu->pageIndex=pageCount-1;
            if(menu->previousPageIndex!=menu->pageIndex) goto page_refresh;
        } else if(INPUT(2)) {
            if(menuStates[8].selectionIndex==0) lbl_80347128=1; else lbl_80347128=0;
            goto apply;
        } else if(INPUT(1)) { statusMenuPlaySound(5); return -1; }
        break;
    case 0:
        menu->inputState=0; statusMenuSetControlFlags(menu,0,1,0,0,0);
        if(INPUT(7)) {
            menu->previousCategoryIndex=menu->categoryIndex;
            menu->categoryIndex=menuFindNextEnabledItem(menu->enabledCategoryMask,1,menu->categoryIndex,0,7);
            if(menu->previousCategoryIndex!=menu->categoryIndex) goto refresh;
        } else if(INPUT(6)) {
            menu->previousCategoryIndex=menu->categoryIndex;
            menu->categoryIndex=menuFindNextEnabledItem(menu->enabledCategoryMask,-1,menu->categoryIndex,0,7);
            if(menu->previousCategoryIndex!=menu->categoryIndex) goto refresh;
        } else if(INPUT(2)) { lbl_80347128=1; goto apply; }
        else if(INPUT(1)) { lbl_80347128=0; goto apply; }
        break;
    case 6:
        if(statusMenuHasActiveWidgetAnimation()==0) {
            if(lbl_80347128==1) menu->inputState=0; else menu->inputState=1;
        } else if(INPUT(2)||INPUT(1)) {
            statusMenuFinishWidgetAnimations(); if(lbl_80347128==1) menu->inputState=0; else menu->inputState=1;
        }
        break;
    }
    goto done;
refresh:
    statusMenuRefreshEquipmentComparisonCache(); statusMenuPlaySound(0); goto done;
page_refresh:
    menu->selectionIndex=0; statusMenuRefreshEquipmentComparisonCache(); statusMenuPlaySound(0); goto done;
apply:
    statusMenuApplyEquipmentListSelection();
done:
    return 0;
}

#pragma dont_inline off
static inline s32 test_mask(u32 mask,u32 bit)
{
    return (mask&(1U<<bit))!=0;
}

#undef W
#define W(index) widget_at(index)

void statusMenuAnimateEmptyEquipmentListEntrance(void)
{
    Animation *animation;
    animation=&widget_at(93)->transform.animation; MOVE(animation,4,statusMenuEquipmentListVisibleX,statusMenuEquipmentListDetailY,15,0);
    animation=&widget_at(65)->transform.animation; MOVE(animation,4,statusMenuEquipmentListVisibleX,statusMenuEquipmentListY,15,1);
    animation=&widget_at(S[8].selectionIndex+67)->transform.animation; MOVE(animation,-1,statusMenuEquipmentListVisibleX,statusMenuEquipmentListY,15,1);
    animation=&widget_at(96)->transform.animation; MOVE(animation,-1,statusMenuEquipmentListLeftInsetX,statusMenuEquipmentListHelpVisibleY,15,0);
}

void statusMenuAnimateEquipmentListExit(void)
{
    Animation *animation;
    animation=&widget_at(104)->transform.animation; MOVE(animation,4,statusMenuEquipmentListLeftHiddenX,statusMenuEquipmentListCharacterPanelY,10,1);
    animation=&widget_at(105)->transform.animation; MOVE(animation,4,statusMenuEquipmentListLeftHiddenX,statusMenuEquipmentListElementPanelY,10,2);
    animation=&widget_at(93)->transform.animation; MOVE(animation,4,statusMenuEquipmentListRightHiddenX,statusMenuEquipmentListDetailY,15,0);
    animation=&widget_at(94)->transform.animation; MOVE(animation,-1,statusMenuEquipmentListRightHiddenX,statusMenuEquipmentListAvailabilityY,15,0);
    animation=&widget_at(65)->transform.animation; MOVE(animation,-1,statusMenuEquipmentListRightHiddenX,statusMenuEquipmentListY,15,1);
    animation=&widget_at(S[8].selectionIndex+67)->transform.animation; MOVE(animation,-1,statusMenuEquipmentListRightHiddenX,statusMenuEquipmentListY,15,1);
    animation=&widget_at(96)->transform.animation; MOVE(animation,-1,statusMenuEquipmentListHelpHiddenX,statusMenuEquipmentListHelpHiddenY,15,0);
}

void statusMenuAnimateEquipmentListEntrance(void)
{
    Animation *animation;
    animation=&widget_at(93)->transform.animation; MOVE(animation,4,statusMenuEquipmentListVisibleX,statusMenuEquipmentListDetailY,15,0);
    animation=&widget_at(94)->transform.animation; MOVE(animation,-1,statusMenuEquipmentListVisibleX,statusMenuEquipmentListAvailabilityY,15,0);
    animation=&widget_at(65)->transform.animation; MOVE(animation,4,statusMenuEquipmentListVisibleX,statusMenuEquipmentListY,15,1);
    animation=&widget_at(S[8].selectionIndex+67)->transform.animation; MOVE(animation,-1,statusMenuEquipmentListVisibleX,statusMenuEquipmentListY,15,1);
    animation=&widget_at(96)->transform.animation; MOVE(animation,-1,statusMenuEquipmentListLeftInsetX,statusMenuEquipmentListHelpVisibleY,15,0);
    animation=&widget_at(105)->transform.animation; MOVE(animation,-1,statusMenuEquipmentListLeftPanelVisibleX,statusMenuEquipmentListElementPanelY,10,1);
}

void statusMenuResetEquipmentListWidgetPositions(void)
{
    Animation *animation;
    animation=&widget_at(105)->transform.animation; BOTH(animation,statusMenuEquipmentListLeftHiddenX,statusMenuEquipmentListElementPanelY);
    animation=&widget_at(95)->transform.animation; BOTH(animation,statusMenuEquipmentListLeftHiddenX,statusMenuEquipmentListElementPanelY);
    animation=&widget_at(93)->transform.animation; BOTH(animation,statusMenuEquipmentListRightHiddenX,statusMenuEquipmentListDetailY);
    animation=&widget_at(94)->transform.animation; BOTH(animation,statusMenuEquipmentListRightHiddenX,statusMenuEquipmentListAvailabilityY);
    animation=&widget_at(65)->transform.animation; BOTH(animation,statusMenuEquipmentListRightHiddenX,statusMenuEquipmentListY);
    animation=&widget_at(S[8].selectionIndex+67)->transform.animation; BOTH(animation,statusMenuEquipmentListRightHiddenX,statusMenuEquipmentListY);
    animation=&widget_at(99)->transform.animation; BOTH(animation,statusMenuEquipmentListVisibleX,statusMenuEquipmentListY);
    animation=&widget_at(96)->transform.animation; BOTH(animation,statusMenuEquipmentListHelpHiddenX,statusMenuEquipmentListHelpHiddenY);
}

void statusMenuShowEquipmentListWidgets(void)
{
    Menu *menu=M;
    Menu *menuStates;
    statusMenuFinishAnimationsAndHideWidgets(); menuStates=S;
    W(menuStates[1].selectionIndex)->visible=1; ((Widget *)C.widgetTasks[menuStates[3].selectionIndex+31]->unk24)->visible=1;
    W(104)->visible=1; W(105)->visible=1; W(95)->visible=1; W(93)->visible=1;
    W(94)->visible=1; W(65)->visible=1; W(menuStates[8].selectionIndex+67)->visible=1; W(96)->visible=1;
    W(99)->visible=0; menu->inputState=1;
}

/* NON_MATCHING: statusMenuInitEquipmentListSelection - Direct/inline predicate, switch, task-anchor and compound-depth forms retain initial task/roster registers and scheduling; the unused six-bit scan and two successive depth additions are preserved. */
void statusMenuInitEquipmentListSelection(void)
{
    Result pageResult;
    UnkTask **widgetTasks=C.widgetTasks;
    Menu *menuStates=S;
    Menu *menu=M;
    s32 elementIndex,index;
    s8 *partyRoster;
    W(66)->depth=statusMenuEquipmentListBaseDepth; ((Widget *)widgetTasks[67]->unk24)->depth=statusMenuEquipmentListBaseDepth;
    ((Widget *)widgetTasks[68]->unk24)->depth=statusMenuEquipmentListBaseDepth; ((Widget *)widgetTasks[69]->unk24)->depth=statusMenuEquipmentListBaseDepth;
    ((Widget *)widgetTasks[70]->unk24)->depth=statusMenuEquipmentListBaseDepth; ((Widget *)widgetTasks[71]->unk24)->depth=statusMenuEquipmentListBaseDepth;
    menu->selectionIndex=0; index=menuStates[8].selectionIndex+67;
    ((Widget *)widgetTasks[index]->unk24)->depth+=statusMenuEquipmentListSelectedDepthStepWithPadding[0];
    ((Widget *)widgetTasks[index]->unk24)->depth+=statusMenuEquipmentListSelectedDepthStepWithPadding[0];
    menu->enabledCategoryMask=statusMenuGetAvailableWeaponElementMask();
    /* [V] This scan's resulting index is unused in the complete reference. */
    for(elementIndex=0;elementIndex<6;elementIndex++) switch(test_mask(menu->enabledCategoryMask,elementIndex)) { case 1: goto scan_done; }
scan_done:
    partyRoster=gameState.party;
    menu->categoryIndex=((s8)gameState.characters[partyRoster[menuStates[1].selectionIndex]].weaponElement); menu->pageIndex=0;
    statusMenuQueryListPage(&pageResult,partyRoster[menuStates[1].selectionIndex],menuStates[8].selectionIndex+1,menu->pageIndex,3);
    menu->unk4C=(s8)pageResult.listMode;
    statusMenuSetControlFlags(menu,1,0,0,0,1);
    lbl_80347128=0; statusMenuSetHelpText(0);
}

#pragma dont_inline on

/* [V] Typed scalars own the complete 88-byte numeric pool and zero tail. */
__declspec(section ".sdata2") const f32 statusMenuEquipmentListLeftHiddenX=-348.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListElementPanelY=258.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListLeftPanelVisibleX=-8.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListDetailY=61.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListActionHeaderY=125.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListLeftInsetX=24.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListPageArrowOffsetY=156.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListPageArrowDepth=-3100.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListPageArrowAngle=0.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListPageArrowBrightness=1.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListRightArrowOffsetX=272.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListVisibleX=328.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListY=204.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListHelpVisibleY=384.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListCharacterPanelY=194.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListRightHiddenX=668.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListAvailabilityY=143.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListHelpHiddenX=632.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListHelpHiddenY=480.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListBaseDepth=-4000.0f;
__declspec(section ".sdata2") const f32 statusMenuEquipmentListSelectedDepthStepWithPadding[2]={150.0f,0.0f};
