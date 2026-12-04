#include "game/status_menu/status_menu_inventory_selection.h"
#include "game/system/game_state.h"

#pragma dont_inline on

typedef statusMenuEquipmentContextView Context;
typedef statusMenuSelectionStateView Menu;
typedef statusMenuListQueryView Result;
typedef statusMenuWidgetStorageView Widget;
typedef statusMenuAnimationStorage Animation;
typedef worldMapSpriteImageView Sprite;

extern Context lbl_80306F88;
extern Menu lbl_80307638[22];
extern UnkTask *lbl_8034710C;
extern void *lbl_80347154;
extern s32 lbl_80347110;
extern worldMapImageArchiveView *lbl_803470F0;
extern s32 inputGetButtonPressWithRepeat(void *,s32),statusMenuHasActiveWidgetAnimation(void);
extern void statusMenuFinishWidgetAnimations(void),statusMenuSetCurrentMenu(s32),statusMenuFinishAnimationsAndHideWidgets(void),statusMenuPlaySound(s32);
extern void statusMenuSetHelpText(s32);
extern s32 statusMenuGetSelectedEntryEnabled(Result *);
extern s8 countSetBits(u32);
extern s32 statusMenuCountListPageEntries(s32,s32,s32,s32),statusMenuGetListPageCount(s32,s32,s32,s32);
extern void statusMenuQueryListPage(Result *,s32,s32,s32,s32),statusMenuSetControlFlags(Menu *,s32,s32,s32,s32,s32);
extern s32 menuFindNextEnabledItem(u32,s32,s32,s32,s32);
extern void statusMenuToggleItemSortOrder(s32),inventoryToggleAndSortGroup(s32,s32);
extern void menuAnimSetMoveTarget(Animation *,u16,s32,f32,f32),animSetStateAndDelay(Animation *,u16,u16);
extern void menuAnimSetExpanded(Animation *);
extern void statusMenuSetWidgetTargetPosition(Animation *,f32,f32),statusMenuSetWidgetPosition(Animation *,f32,f32);
extern Sprite *spriteImageArchiveGetImage(worldMapImageArchiveView *,s32);
extern void mapEnqueueDrawRequest(Sprite *,s32,f32,f32,f32);

#define C lbl_80306F88
#define S lbl_80307638
#define M (*(Menu **)lbl_8034710C->unk24)
#define W(index) ((Widget *)C.widgetTasks[index]->unk24)
#define A(index) (&W(index)->transform.animation)
#define ACTOR (gameState.party[S[1].selectionIndex])
#define INPUT(code) inputGetButtonPressWithRepeat(lbl_80347154,code)
#define MOVE(animation,mode,x,y,delay) do { \
    menuAnimSetMoveTarget(animation,6,mode,x,y); animSetStateAndDelay(animation,15,delay); \
} while(0)
#define BOTH(animation,x,y) do { statusMenuSetWidgetTargetPosition(animation,x,y); statusMenuSetWidgetPosition(animation,x,y); } while(0)
#define ENTER_MENU(index) do { C.menuPhases[index]=0; lbl_80347110=index; statusMenuSetCurrentMenu(index); } while(0)

s32 statusMenuUpdateInventorySelection(void)
{
    Menu *menu=M;
    Context *context=&C;
    Animation *animation,*actionAnimation;
    s32 inputResult;
    switch(context->menuPhases[7]) {
    case 0:
        statusMenuInitInventoryCategories(); statusMenuShowInventoryWidgets(); statusMenuResetInventoryListPositions(); statusMenuSlideInInventoryWidgets();
        context->menuPhases[7]=2; break;
    case 1:
        statusMenuShowInventoryWidgets(); W(97)->visible=1; statusMenuResetInventorySummaryPositions();
        animation=A(S[1].selectionIndex); MOVE(animation,4,-8.0f,61.0f,0);
        animation=A(S[3].selectionIndex+31); MOVE(animation,4,-8.0f,125.0f,1);
        menu->inputState=1; statusMenuSetControlFlags(menu,1,0,0,0,1);
        context->menuPhases[7]=2; break;
    case 2:
        if(statusMenuHasActiveWidgetAnimation()==0) context->menuPhases[7]=3;
        else if(INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); context->menuPhases[7]=3; }
        break;
    case 3:
        inputResult=statusMenuHandleInventorySelectionInput(); statusMenuDrawInventoryNavigationArrows();
        switch(inputResult) {
        case -1: context->menuPhases[7]=24; break;
        case 0: break;
        case 1: context->menuPhases[7]=12; break;
        }
        break;
    case 12:
        animation=A(S[1].selectionIndex); MOVE(animation,5,-348.0f,61.0f,0);
        actionAnimation=A(S[3].selectionIndex+31); MOVE(actionAnimation,5,-348.0f,125.0f,1);
        context->menuPhases[7]=18; break;
    case 18:
        if(statusMenuHasActiveWidgetAnimation()==0) { ENTER_MENU(6); }
        else if(INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); ENTER_MENU(6); }
        break;
    case 24: statusMenuSlideOutInventoryWidgets(); context->menuPhases[7]=19; break;
    case 19:
        if(statusMenuHasActiveWidgetAnimation()==0) { ENTER_MENU(3); }
        else if(INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); ENTER_MENU(3); }
        break;
    case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11:
    case 13: case 14: case 15: case 16: case 17: case 20: case 21: case 22: case 23:
        break;
    }
    return 0;
}

/* NON_MATCHING: statusMenuDrawInventoryNavigationArrows - cursor/context registers and initial query argument loads differ */
void statusMenuDrawInventoryNavigationArrows(void)
{
    Widget *listHeader=W(51);
    Context *context=&C;
    Menu *menuStates=S;
    Sprite *sprite;
    f32 arrowX;
    Menu *menu=M;
    switch(menu->inputState) {
    case 0:
        if((s8)countSetBits(menu->enabledCategoryMask)>1) {
            arrowX=(5.0f+listHeader->transform.position.x)+(f32)(menu->categoryIndex*48);
            sprite=spriteImageArchiveGetImage(lbl_803470F0,68);
            sprite->positionX=arrowX; sprite->positionY=179.0f;
            mapEnqueueDrawRequest(sprite,0,-3100.0f,1.0f,context->unk354);
            arrowX=(47.0f+listHeader->transform.position.x)+(f32)(menu->categoryIndex*48);
            sprite=spriteImageArchiveGetImage(lbl_803470F0,67);
            sprite->positionX=arrowX; sprite->positionY=179.0f;
            mapEnqueueDrawRequest(sprite,0,-3100.0f,1.0f,context->unk354);
        }
        break;
    case 1:
        if(statusMenuGetListPageCount(gameState.party[menuStates[1].selectionIndex],(s8)menu->categoryIndex,0,(s8)menu->pageIndex)>1) {
            sprite=spriteImageArchiveGetImage(lbl_803470F0,98);
            sprite->positionX=24.0f+listHeader->transform.position.x;
            sprite->positionY=156.0f+listHeader->transform.position.y;
            mapEnqueueDrawRequest(sprite,0,-3100.0f,1.0f,context->pageArrowAlpha);
            sprite=spriteImageArchiveGetImage(lbl_803470F0,99);
            sprite->positionX=272.0f+listHeader->transform.position.x;
            sprite->positionY=156.0f+listHeader->transform.position.y;
            mapEnqueueDrawRequest(sprite,0,-3100.0f,1.0f,context->pageArrowAlpha);
        }
        break;
    }
}

/* NON_MATCHING: statusMenuHandleInventorySelectionInput - initial base/query registers and signed argument load scheduling remain after bounded permuter and cast probes */
s32 statusMenuHandleInventorySelectionInput(void)
{
    Result result;
    Menu *menuStates=S;
    s8 *party=gameState.party;
    Menu *menu=M;
    s32 characterIndex=party[menuStates[1].selectionIndex];
    s32 entryCount=statusMenuCountListPageEntries(characterIndex,(s8)menu->categoryIndex,0,(s8)menu->pageIndex);
    s32 pageCount=statusMenuGetListPageCount(characterIndex,(s8)menu->categoryIndex,0,(s8)menu->pageIndex);
    s32 categoryWidgetIndex;
    if(INPUT(9)) { statusMenuToggleInventoryCategorySortOrder(); statusMenuPlaySound(0); }
    switch(menu->inputState) {
    case 1:
        statusMenuQueryListPage(&result,(char)party[menuStates[1].selectionIndex],menu->categoryIndex,menu->pageIndex,0);
        statusMenuSetHelpText(result.rows[menu->selectionIndex].helpText);
        W(97)->visible=1; statusMenuSetControlFlags(menu,1,0,0,0,1);
        if(INPUT(5)) {
            menu->previousSelectionIndex=menu->selectionIndex; menu->selectionIndex++;
            if(menu->selectionIndex>=entryCount) {
                W(97)->visible=0; menu->selectionIndex=0; statusMenuPlaySound(0);
                menu->inputState=0; return 0;
            }
            goto row_changed;
        } else if(INPUT(4)) {
            menu->previousSelectionIndex=menu->selectionIndex; menu->selectionIndex--;
            if(menu->selectionIndex<0) {
                W(97)->visible=0; menu->selectionIndex=entryCount-1; statusMenuPlaySound(0);
                menu->inputState=0; return 0;
            }
            goto row_changed;
        } else if(INPUT(7)) {
            menu->previousPageIndex=menu->pageIndex; menu->pageIndex++;
            if(menu->pageIndex>=pageCount) menu->pageIndex=0;
            goto page_changed;
        } else if(INPUT(6)) {
            menu->previousPageIndex=menu->pageIndex; menu->pageIndex--;
            if(menu->pageIndex<0) menu->pageIndex=pageCount-1;
            goto page_changed;
        } else if(INPUT(2)) {
            if(statusMenuGetSelectedEntryEnabled(&result)==1) { statusMenuPlaySound(4); return 1; }
            statusMenuPlaySound(3); goto done;
        } else if(INPUT(1)) {
            statusMenuPlaySound(5); menu->inputState=0; return 0;
        }
        goto done;
    case 0:
        statusMenuSetHelpText(0); W(97)->visible=0; menu->inputState=0;
        statusMenuSetControlFlags(menu,0,1,0,0,0);
        if(INPUT(7)) {
            menu->previousCategoryIndex=menu->categoryIndex;
            menu->categoryIndex=menuFindNextEnabledItem(menu->enabledCategoryMask,1,menu->categoryIndex,0,7);
            goto category_changed;
        } else if(INPUT(6)) {
            menu->previousCategoryIndex=menu->categoryIndex;
            menu->categoryIndex=menuFindNextEnabledItem(menu->enabledCategoryMask,-1,menu->categoryIndex,0,7);
            goto category_changed;
        } else if(INPUT(2)) {
            statusMenuPlaySound(2); menu->inputState=1; return 0;
        } else if(INPUT(1)) { statusMenuPlaySound(5); return -1; }
        else if(INPUT(4)) {
            statusMenuPlaySound(0); menu->inputState=1;
            menu->selectionIndex=statusMenuCountListPageEntries((char)party[menuStates[1].selectionIndex],(s8)menu->categoryIndex,0,(s8)menu->pageIndex)-1;
            return 0;
        } else if(INPUT(5)) { statusMenuPlaySound(0); menu->inputState=1; menu->selectionIndex=0; return 0; }
        goto done;
    /* Other phases still take the changed-row sound path. */
    default: goto row_changed;
    }
row_changed:
    if(menu->previousSelectionIndex!=menu->selectionIndex) statusMenuPlaySound(0);
    goto done;
page_changed:
    if(menu->previousPageIndex!=menu->pageIndex) { statusMenuPlaySound(0); menu->selectionIndex=0; menu->previousSelectionIndex=0; }
    goto done;
category_changed:
    if(menu->previousCategoryIndex!=menu->categoryIndex) {
        statusMenuPlaySound(0); menu->selectionIndex=0; menu->previousSelectionIndex=0; menu->pageIndex=0; menu->previousPageIndex=0;
        categoryWidgetIndex=menu->previousCategoryIndex+52;
        W(categoryWidgetIndex)->depth-=150.0f; W(categoryWidgetIndex)->depth-=150.0f;
        categoryWidgetIndex=menu->categoryIndex+52;
        W(categoryWidgetIndex)->depth+=150.0f; W(categoryWidgetIndex)->depth+=150.0f;
    }
done:
    return 0;
}

void statusMenuToggleInventoryCategorySortOrder(void)
{
    Menu *menu=M;
    switch(menu->categoryIndex) {
    case 0: statusMenuToggleItemSortOrder(3); break;
    case 1: statusMenuToggleItemSortOrder(0); break;
    case 2: statusMenuToggleItemSortOrder(1); break;
    case 3: statusMenuToggleItemSortOrder(2); break;
    case 4: inventoryToggleAndSortGroup(5,1); inventoryToggleAndSortGroup(6,0); inventoryToggleAndSortGroup(7,0); break;
    case 5: statusMenuToggleItemSortOrder(4); break;
    }
}

#pragma dont_inline off
static inline Widget *widget_at(s32 widgetIndex)
{
    return (Widget *)C.widgetTasks[widgetIndex]->unk24;
}
#undef W
#define W(index) widget_at(index)

void statusMenuSlideOutInventoryWidgets(void)
{
    Menu *menu=M;
    s32 categoryIndex;
    Animation *animation;
    animation=&((Widget *)C.widgetTasks[S[3].selectionIndex+31]->unk24)->transform.animation;
    MOVE(animation,5,-348.0f,125.0f,0);
    animation=A(51); MOVE(animation,-1,668.0f,204.0f,0);
    for(categoryIndex=0;categoryIndex<6;categoryIndex++) if(menu->enabledCategoryMask&(1U<<categoryIndex)) {
        animation=A(52+categoryIndex); MOVE(animation,-1,668.0f,204.0f,0);
    }
    animation=A(96); MOVE(animation,-1,632.0f,480.0f,0);
}

void statusMenuSlideInInventoryWidgets(void)
{
    Animation *animation;
    s32 categoryIndex;
    Menu *menu=M;
    {
        Animation *headerAnimation=A(51); MOVE(headerAnimation,4,328.0f,204.0f,0);
    }
    for(categoryIndex=0;categoryIndex<6;categoryIndex++) if(menu->enabledCategoryMask&(1U<<categoryIndex)) {
        animation=A(52+categoryIndex); MOVE(animation,-1,328.0f,204.0f,0);
    }
    animation=A(96); MOVE(animation,-1,24.0f,384.0f,0);
}

void statusMenuResetInventorySummaryPositions(void)
{
    Animation *animation;
    animation=A(S[1].selectionIndex); menuAnimSetExpanded(animation); BOTH(animation,-348.0f,61.0f);
    animation=&((Widget *)C.widgetTasks[S[3].selectionIndex+31]->unk24)->transform.animation;
    menuAnimSetExpanded(animation); BOTH(animation,-348.0f,125.0f);
}

void statusMenuResetInventoryListPositions(void)
{
    s32 listWidgetIndex;
    Animation *animation;
    for(listWidgetIndex=0;listWidgetIndex<7;listWidgetIndex++) { animation=A(51+listWidgetIndex); BOTH(animation,668.0f,204.0f); }
    animation=A(97); BOTH(animation,328.0f,204.0f);
    animation=A(96); BOTH(animation,632.0f,480.0f);
}

void statusMenuShowInventoryWidgets(void)
{
    Menu *menu=M;
    s32 categoryIndex;
    statusMenuFinishAnimationsAndHideWidgets();
    W(S[1].selectionIndex)->visible=1;
    ((Widget *)C.widgetTasks[S[3].selectionIndex+31]->unk24)->visible=1;
    W(51)->visible=1;
    for(categoryIndex=0;categoryIndex<6;categoryIndex++) if(menu->enabledCategoryMask&(1U<<categoryIndex)) W(52+categoryIndex)->visible=1;
    W(96)->visible=1; W(97)->visible=0;
}

void statusMenuInitInventoryCategories(void)
{
    Result result;
    UnkTask **widgetTasks;
    Context *context;
    s32 firstCategory,characterIndex;
    Menu *menu=M;
    s32 categoryIndex;
    u32 availableCategoryMask;
    s32 selectedCategoryWidget;
    menu->categoryIndex=0; menu->enabledCategoryMask=0; menu->pageIndex=0;
    characterIndex=ACTOR;
    statusMenuQueryListPage(&result,characterIndex,menu->categoryIndex,menu->pageIndex,0);
    context=&C; widgetTasks=context->widgetTasks; firstCategory=0;
    ((Widget *)widgetTasks[52]->unk24)->depth=-4000.0f; ((Widget *)widgetTasks[53]->unk24)->depth=-4000.0f; ((Widget *)widgetTasks[54]->unk24)->depth=-4000.0f;
    ((Widget *)widgetTasks[55]->unk24)->depth=-4000.0f; ((Widget *)widgetTasks[56]->unk24)->depth=-4000.0f; ((Widget *)widgetTasks[57]->unk24)->depth=-4000.0f;
    for(;firstCategory<6;firstCategory++) {
        statusMenuQueryListPage(&result,characterIndex,firstCategory,0,0);
        if(result.categoryIndex!=-1) { menu->categoryIndex=firstCategory; menu->pageIndex=0; break; }
    }
    selectedCategoryWidget=menu->categoryIndex+52; availableCategoryMask=0; categoryIndex=0;
    ((Widget *)widgetTasks[selectedCategoryWidget]->unk24)->depth+=150.0f;
    ((Widget *)widgetTasks[selectedCategoryWidget]->unk24)->depth+=150.0f;
    /* Keep the last search result, including the all-unavailable case. */
    menu->unk4C=(s8)result.listMode;
    for(;categoryIndex<6;categoryIndex++) {
        statusMenuQueryListPage(&result,characterIndex,categoryIndex,0,0);
        if(result.categoryIndex!=-1) availableCategoryMask|=1U<<categoryIndex;
    }
    menu->enabledCategoryMask=availableCategoryMask; menu->inputState=0;
    statusMenuSetControlFlags(menu,0,1,0,0,0); statusMenuSetHelpText(0);
}

#pragma dont_inline reset
