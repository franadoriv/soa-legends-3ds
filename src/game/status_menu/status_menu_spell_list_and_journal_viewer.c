#include "game/status_menu/status_menu_spell_list_and_journal_viewer.h"
#include "game/system/game_state.h"

#pragma dont_inline on

typedef statusMenuSelectionStateView Menu;
typedef statusMenuListQueryView Result;
typedef statusMenuWidgetStorageView Widget;
typedef statusMenuAnimationStorage Animation;
typedef statusMenuContextView Context;
typedef statusMenuJournalCommandView Command;
typedef worldMapSpriteImageView Sprite;

extern Context lbl_80306F88;
extern Menu lbl_80307638[17];
extern UnkTask *lbl_8034710C;
extern s32 lbl_80347110;
extern void *lbl_80347154;
extern worldMapImageArchiveView *lbl_803470F0;
extern s32 inputGetButtonPressWithRepeat(void *,s32),statusMenuHasActiveWidgetAnimation(void);
extern void statusMenuFinishWidgetAnimations(void),statusMenuSetCurrentMenu(s32),statusMenuSetHelpText(s32);
extern void statusMenuSetControlFlags(Menu *,s32,s32,s32,s32,s32);
extern void menuAnimSetMoveTarget(Animation *,u16,s32,f32,f32),animSetStateAndDelay(Animation *,u16,u16);
extern void animationFinishImmediately(Animation *),menuAnimSetExpanded(Animation *),menuAnimSetCollapsed(Animation *);
extern void statusMenuSetWidgetTargetPosition(Animation *,f32,f32),statusMenuSetWidgetPosition(Animation *,f32,f32);
extern Sprite *spriteImageArchiveGetImage(worldMapImageArchiveView *,s32);
extern void mapEnqueueDrawRequest(Sprite *,s32,f32,f32,f32);
extern s8 countSetBits(u32);
extern s32 statusMenuCountListPageEntries(s32,s32,s32,s32),statusMenuGetSelectedEntryEnabled(Result *);
extern void statusMenuQueryListPage(Result *,s32,s32,s32,s32),statusMenuPlaySound(s32);
extern s32 menuFindNextEnabledItem(u32,s32,s32,s32,s32);
extern void statusMenuInitDisplayList(void *,s32,s32,s32,s32),statusMenuFinishAnimationsAndHideWidgets(void);
extern s32 actorHasAnyLearnedSkill(s32),statusMenuGetJournalHeaderWidgetId(void),statusMenuGetJournalDetailWidgetId(void);
extern s32 statusMenuGetJournalListMenuId(void),statusMenuGetJournalResourceSlot(void),statusMenuHasMultipleUnlockedJournalEntries(void);
extern void statusMenuReleaseModelSlot(s32),statusMenuStepUnlockedJournalEntry(Command *),statusMenuStepUnlockedDiscoveryEntry(Command *);
extern void statusMenuFormatJournalModelFileName(char *,s32),statusMenuRequestModelSlot(char *,s8);
extern s32 statusMenuPollModelSlot(s32);

extern const f32 statusMenuJournalViewerHeaderDepth,statusMenuJournalViewerHeaderX,statusMenuJournalViewerHeaderY,statusMenuJournalViewerHiddenX,statusMenuJournalViewerY,statusMenuJournalViewerVisibleX,statusMenuJournalViewerLeftArrowOffsetX,statusMenuJournalViewerArrowOffsetY,statusMenuJournalViewerArrowDepth,statusMenuJournalViewerArrowBrightness,statusMenuJournalViewerRightArrowOffsetX,lbl_8034AFFC;

Command statusMenuPendingJournalNavigation;

#define C lbl_80306F88
#define M (*(Menu **)lbl_8034710C->unk24)
#define S lbl_80307638
#define W(i) ((Widget *)C.widgetTasks[i]->unk24)
#define A(i) (&W(i)->transform.animation)
#define INPUT(code) inputGetButtonPressWithRepeat(lbl_80347154,code)
#define MOVE(anim,x,y,mode,delay) do { \
    menuAnimSetMoveTarget(anim,6,mode,x,y); animSetStateAndDelay(anim,15,delay); \
} while (0)

s32 statusMenuUpdateSpellList(void)
{
    Context *context=&C;
    Menu *menu;
    Animation *animation;
    s32 result;
    switch (context->menuPhases[5]) {
    case 0:
        menu=M; statusMenuInitSpellListSelection(); menu->inputState=2;
        statusMenuSetControlFlags(menu,1,1,0,0,0); statusMenuSetHelpText(0);
        statusMenuShowSpellListWidgets(); statusMenuResetSpellListPanels(); statusMenuSlideInSpellList();
        context->menuPhases[5]=2; break;
    case 1:
        menu=M; statusMenuInitSpellListSelection(); menu->inputState=2;
        statusMenuSetControlFlags(menu,1,1,0,0,0); statusMenuSetHelpText(0);
        statusMenuShowSpellListWidgets(); W(98)->visible=1; statusMenuResetSpellListLeftPanels();
        animation=A(S[1].selectionIndex); MOVE(animation,-8.0f,61.0f,4,0);
        animation=A(31+S[3].selectionIndex); MOVE(animation,-8.0f,125.0f,4,1);
        context->menuPhases[5]=2; break;
    case 2:
        if (!statusMenuHasActiveWidgetAnimation()) context->menuPhases[5]=3;
        else if (INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); context->menuPhases[5]=3; }
        break;
    case 3:
        result=statusMenuHandleSpellListInput(); statusMenuDrawSpellListArrows();
        switch (result) {
        case -1: context->menuPhases[5]=24; break;
        case 0: break;
        case 1: context->menuPhases[5]=12; break;
        }
        break;
    case 12:
        animation=A(S[1].selectionIndex); MOVE(animation,-348.0f,61.0f,5,0);
        animation=A(31+S[3].selectionIndex); MOVE(animation,-348.0f,125.0f,5,1);
        context->menuPhases[5]=18; break;
    case 18:
        if (!statusMenuHasActiveWidgetAnimation()) {
            C.menuPhases[6]=0; lbl_80347110=6; statusMenuSetCurrentMenu(6);
        } else if (INPUT(2)||INPUT(1)) {
            statusMenuFinishWidgetAnimations(); C.menuPhases[6]=0; lbl_80347110=6; statusMenuSetCurrentMenu(6);
        }
        break;
    case 24:
        W(98)->visible=0; statusMenuSlideOutSpellList(); context->menuPhases[5]=19; break;
    case 19:
        if (!statusMenuHasActiveWidgetAnimation()) {
            C.menuPhases[3]=0; lbl_80347110=3; statusMenuSetCurrentMenu(3);
        } else if (INPUT(2)||INPUT(1)) {
            statusMenuFinishWidgetAnimations(); C.menuPhases[3]=0; lbl_80347110=3; statusMenuSetCurrentMenu(3);
        }
        break;
    }
    return 0;
}

void statusMenuDrawSpellListArrows(void)
{
    Context *context=&C;
    Menu *selection=S;
    Menu *menu=M;
    Widget *widget;
    Sprite *sprite;
    f32 x;
    if (context->partyCount>1) {
        widget=W(selection[1].selectionIndex);
        sprite=spriteImageArchiveGetImage(lbl_803470F0,69);
        sprite->positionX=24.0f+widget->transform.position.x;
        sprite->positionY=-16.0f+widget->transform.position.y;
        mapEnqueueDrawRequest(sprite,0,-3100.0f,1.0f,context->partyArrowAlpha);
        sprite=spriteImageArchiveGetImage(lbl_803470F0,70);
        sprite->positionX=272.0f+widget->transform.position.x;
        sprite->positionY=-16.0f+widget->transform.position.y;
        mapEnqueueDrawRequest(sprite,0,-3100.0f,1.0f,context->partyArrowAlpha);
    }
    if ((s8)countSetBits(menu->enabledCategoryMask)>1) {
        widget=W(58);
        x=5.0f+widget->transform.position.x+(f32)(menu->categoryIndex*48);
        sprite=spriteImageArchiveGetImage(lbl_803470F0,68);
        sprite->positionX=x; sprite->positionY=179.0f;
        mapEnqueueDrawRequest(sprite,0,-3100.0f,1.0f,context->listArrowAlpha);
        x=47.0f+widget->transform.position.x+(f32)(menu->categoryIndex*48);
        sprite=spriteImageArchiveGetImage(lbl_803470F0,67);
        sprite->positionX=x; sprite->positionY=179.0f;
        mapEnqueueDrawRequest(sprite,0,-3100.0f,1.0f,context->listArrowAlpha);
    }
}

s32 statusMenuHandleSpellListInput(void)
{
    Menu *menu=M;
    s32 count,index;
    Result result;
    u8 actor;
    count=statusMenuCountListPageEntries(gameState.party[S[1].selectionIndex],(s8)menu->categoryIndex,1,(s8)menu->pageIndex);
    W(98)->visible=1;
    statusMenuSetControlFlags(menu,1,1,0,0,0);
    actor=gameState.party[S[1].selectionIndex];
    statusMenuQueryListPage(&result,(s8)actor,menu->categoryIndex,menu->pageIndex,1);
    statusMenuSetHelpText(result.rows[menu->selectionIndex].helpText);
    switch (menu->inputState) {
    case 6: W(98)->visible=0; statusMenuUpdateSpellCasterTransition(); menu->selectionIndex=0; goto done;
    }
    if (INPUT(5)) {
        menu->previousSelectionIndex=menu->selectionIndex; menu->selectionIndex++;
        if (menu->selectionIndex>=count) menu->selectionIndex=0;
        goto row_changed;
    } else if (INPUT(4)) {
        menu->previousSelectionIndex=menu->selectionIndex; menu->selectionIndex--;
        if (menu->selectionIndex<0) menu->selectionIndex=count-1;
        goto row_changed;
    } else if (INPUT(7)) {
        menu->previousCategoryIndex=menu->categoryIndex;
        menu->categoryIndex=menuFindNextEnabledItem(menu->enabledCategoryMask,1,menu->categoryIndex,0,7);
        goto column_changed;
    } else if (INPUT(6)) {
        menu->previousCategoryIndex=menu->categoryIndex;
        menu->categoryIndex=menuFindNextEnabledItem(menu->enabledCategoryMask,-1,menu->categoryIndex,0,7);
        goto column_changed;
    } else if (INPUT(16)) {
        menu->previousSecondaryIndex=menu->secondaryIndex;
        menu->secondaryIndex=menuFindNextEnabledItem(menu->enabledSecondaryMask,1,menu->secondaryIndex,0,7);
        goto target_changed;
    } else if (INPUT(17)) {
        menu->previousSecondaryIndex=menu->secondaryIndex;
        menu->secondaryIndex=menuFindNextEnabledItem(menu->enabledSecondaryMask,-1,menu->secondaryIndex,0,7);
        goto target_changed;
    } else if (INPUT(2)) {
        if (statusMenuGetSelectedEntryEnabled(&result)==1) { statusMenuPlaySound(2); return 1; }
        statusMenuPlaySound(3);
    } else if (INPUT(1)) { statusMenuPlaySound(5); return -1; }
    goto done;
row_changed:
    if (menu->previousSelectionIndex!=menu->selectionIndex) statusMenuPlaySound(0);
    goto done;
column_changed:
    if (menu->previousCategoryIndex!=menu->categoryIndex) {
        statusMenuPlaySound(0); menu->selectionIndex=0; menu->previousSelectionIndex=0;
        index=menu->previousCategoryIndex+59;
        W(index)->depth-=150.0f; W(index)->depth-=150.0f;
        index=menu->categoryIndex+59;
        W(index)->depth+=150.0f; W(index)->depth+=150.0f;
    }
    goto done;
target_changed:
    menu->inputState=6;
done:
    return 0;
}

void statusMenuUpdateSpellCasterTransition(void)
{
    Menu *menu=M;
    switch (menu->transitionState) {
    case 0: statusMenuAnimateSpellCasterTransition((s8)menu->pageIndex,1); menu->transitionState++; break;
    case 1:
        if (!statusMenuHasActiveWidgetAnimation()) { statusMenuRefreshSpellCaster(); menu->transitionState++; }
        else if (INPUT(17)||INPUT(16)) { statusMenuFinishWidgetAnimations(); statusMenuRefreshSpellCaster(); menu->transitionState++; }
        break;
    case 2: statusMenuAnimateSpellCasterTransition((s8)menu->pageIndex,0); menu->transitionState++; break;
    case 3:
        if (!statusMenuHasActiveWidgetAnimation()) menu->transitionState++;
        else if (INPUT(17)||INPUT(16)) { statusMenuFinishWidgetAnimations(); menu->transitionState++; }
        break;
    case 4: menu->transitionState=0; menu->inputState=2; break;
    }
}

/* NON_MATCHING: statusMenuRefreshSpellCaster - The seven-widget position loop is strength-reduced to pointer traversal instead of recomputing the task index; actor/menu locals receive different GPRs. Both complete loops and all ten call sites are retained. */
void statusMenuRefreshSpellCaster(void)
{
    s8 *actors=gameState.party;
    Menu *selection=S;
    Menu *menu=M;
    s32 actor=actors[menu->secondaryIndex];
    s32 widgetIndex;
    s32 categorySlot;
    Animation *animation;
    Result result;
    selection[1].selectionIndex=menu->secondaryIndex;
    animation=A(menu->secondaryIndex);
    statusMenuSetWidgetTargetPosition(animation,-348.0f,61.0f); statusMenuSetWidgetPosition(animation,-348.0f,61.0f);
    menuAnimSetExpanded(animation);
    for (widgetIndex=58;widgetIndex<65;widgetIndex++) {
        animation=A(widgetIndex);
        statusMenuSetWidgetTargetPosition(animation,668.0f,204.0f); statusMenuSetWidgetPosition(animation,668.0f,204.0f);
    }
    statusMenuInitSpellListSelection(); statusMenuShowSpellListWidgets();
    for (categorySlot=0;categorySlot<7;categorySlot++) statusMenuInitDisplayList(W(categorySlot+58)->config,actor,(s8)(categorySlot-1),1,0);
    statusMenuQueryListPage(&result,actors[selection[1].selectionIndex],menu->categoryIndex,menu->pageIndex,1);
    statusMenuSetHelpText(result.rows[menu->selectionIndex].helpText);
}

void statusMenuAnimateSpellCasterTransition(s8 unusedPageIndex,s8 slideOut)
{
    Menu *menu=M;
    f32 listX,listY,actorX,actorY,helpX,helpY;
    s32 animationMode,categoryIndex;
    Animation *animation;
    /* [V] Both calls in 80178A60 pass 0 or 1. The reference leaves these
     * locals undefined for other modes; no additional fallback is invented. */
    switch (slideOut) {
    case 0:
        animation=A(menu->secondaryIndex); listX=328.0f; listY=204.0f;
        actorX=-8.0f; actorY=61.0f; helpX=24.0f; helpY=384.0f; animationMode=4; break;
    case 1:
        animation=A(menu->previousSecondaryIndex); listX=668.0f; listY=204.0f;
        actorX=-348.0f; actorY=61.0f; helpX=632.0f; helpY=480.0f; animationMode=5; break;
    }
    animationFinishImmediately(animation); MOVE(animation,actorX,actorY,animationMode,2);
    animation=A(58); MOVE(animation,listX,listY,animationMode,0);
    for (categoryIndex=0;categoryIndex<6;categoryIndex++) { animation=A(categoryIndex+59); MOVE(animation,listX,listY,-1,0); }
    animation=A(96); animationFinishImmediately(animation); MOVE(animation,helpX,helpY,animationMode,3);
}

void statusMenuSlideOutSpellList(void)
{
    s32 categoryIndex;
    Animation *animation;
    Menu *menu=M;
    animation=A(31+S[3].selectionIndex); MOVE(animation,-348.0f,125.0f,5,0);
    animation=A(58); MOVE(animation,668.0f,204.0f,-1,0);
    for (categoryIndex=0;categoryIndex<6;categoryIndex++) if (menu->enabledCategoryMask&(1<<categoryIndex)) {
        animation=A(categoryIndex+59); MOVE(animation,668.0f,204.0f,-1,0);
    }
    animation=A(96); MOVE(animation,632.0f,480.0f,-1,0);
}

void statusMenuSlideInSpellList(void)
{
    s32 categoryIndex;
    Animation *animation;
    Menu *menu=M;
    menu->selectionIndex=0; menu->previousSelectionIndex=0;
    animation=A(58); MOVE(animation,328.0f,204.0f,4,0);
    for (categoryIndex=0;categoryIndex<6;categoryIndex++) if (menu->enabledCategoryMask&(1<<categoryIndex)) {
        animation=A(categoryIndex+59); MOVE(animation,328.0f,204.0f,-1,0);
    }
    animation=A(96); MOVE(animation,24.0f,384.0f,-1,0);
}

void statusMenuResetSpellListLeftPanels(void)
{
    Animation *animation=A(S[1].selectionIndex);
    menuAnimSetExpanded(animation);
    statusMenuSetWidgetTargetPosition(animation,-348.0f,61.0f); statusMenuSetWidgetPosition(animation,-348.0f,61.0f);
    animation=A(31+S[3].selectionIndex);
    menuAnimSetExpanded(animation);
    statusMenuSetWidgetTargetPosition(animation,-348.0f,125.0f); statusMenuSetWidgetPosition(animation,-348.0f,125.0f);
}

void statusMenuResetSpellListPanels(void)
{
    s32 listIndex;
    Animation *animation;
    for (listIndex=0;listIndex<7;listIndex++) {
        animation=A(listIndex+58);
        statusMenuSetWidgetTargetPosition(animation,668.0f,204.0f); statusMenuSetWidgetPosition(animation,668.0f,204.0f);
    }
    animation=A(98);
    statusMenuSetWidgetTargetPosition(animation,328.0f,204.0f); statusMenuSetWidgetPosition(animation,328.0f,204.0f);
    animation=A(96);
    statusMenuSetWidgetTargetPosition(animation,632.0f,480.0f); statusMenuSetWidgetPosition(animation,632.0f,480.0f);
}

void statusMenuShowSpellListWidgets(void)
{
    Menu *selection=S;
    Menu *menu=M;
    s32 widgetIndex;
    statusMenuFinishAnimationsAndHideWidgets(); W(S[1].selectionIndex)->visible=1;
    for (widgetIndex=0;widgetIndex<C.partyCount;widgetIndex++) W(widgetIndex)->visible=1;
    W(31+selection[3].selectionIndex)->visible=1; W(58)->visible=1;
    for (widgetIndex=0;widgetIndex<6;widgetIndex++) if (menu->enabledCategoryMask&(1<<widgetIndex)) W(widgetIndex+59)->visible=1;
    W(96)->visible=1; W(98)->visible=0;
}

/* NON_MATCHING: statusMenuInitSpellListSelection - Actor and category-mask locals use swapped GPRs after a timed permuter run and three source-shape probes. Both six-category scans, the signed party bound and the two separate depth additions follow the reference. */
void statusMenuInitSpellListSelection(void)
{
    Menu *selection=S;
    s32 actor;
    s32 index,categoryMask,selectedWidgetIndex,casterMask;
    UnkTask **tasks;
    Result result;
    Menu *menu=M;
    menu->categoryIndex=0; menu->enabledCategoryMask=0; menu->pageIndex=0;
    actor=gameState.party[selection[1].selectionIndex];
    statusMenuQueryListPage(&result,actor,menu->categoryIndex,menu->pageIndex,1);
    for (index=0;index<6;index++) {
        tasks=C.widgetTasks;
        ((Widget *)tasks[index+59]->unk24)->depth=-4000.0f;
    }
    for (index=0;index<6;index++) {
        statusMenuQueryListPage(&result,actor,index,0,1);
        if (result.categoryIndex!=-1) { menu->categoryIndex=index; menu->pageIndex=0; break; }
    }
    selectedWidgetIndex=menu->categoryIndex+59;
    ((Widget *)tasks[selectedWidgetIndex]->unk24)->depth+=150.0f;
    ((Widget *)tasks[selectedWidgetIndex]->unk24)->depth+=150.0f;
    menu->unk4C=result.listMode;
    categoryMask=0;
    for (index=0;index<6;index++) {
        statusMenuQueryListPage(&result,actor,index,0,1);
        if (result.categoryIndex!=-1) categoryMask|=1<<index;
    }
    menu->enabledCategoryMask=categoryMask;
    menu->secondaryIndex=selection[1].selectionIndex; menu->previousSecondaryIndex=selection[1].selectionIndex; menu->enabledSecondaryMask=0;
    casterMask=0;
    for (index=0;index<C.partyCount;index++) if (actorHasAnyLearnedSkill(gameState.party[index])) casterMask|=1<<index;
    menu->enabledSecondaryMask=casterMask;
}

__declspec(section ".data") const u32 gap_05_802E93AC_data=0;

#define FINISH_MENU() do { \
    C.menuPhases[statusMenuGetJournalListMenuId()]=1; lbl_80347110=statusMenuGetJournalListMenuId(); \
    statusMenuSetCurrentMenu(statusMenuGetJournalListMenuId()); statusMenuReleaseModelSlot(statusMenuGetJournalResourceSlot()); \
} while (0)

s32 statusMenuUpdateJournalViewer(void)
{
    Context *context=&C;
    Animation *animation;
    Menu *menu;
    switch (context->menuPhases[17]) {
    case 0:
        statusMenuFinishAnimationsAndHideWidgets(); W(statusMenuGetJournalHeaderWidgetId())->visible=1;
        W(statusMenuGetJournalHeaderWidgetId())->depth=statusMenuJournalViewerHeaderDepth; W(statusMenuGetJournalDetailWidgetId())->visible=1;
        animation=A(statusMenuGetJournalHeaderWidgetId());
        statusMenuSetWidgetTargetPosition(animation,statusMenuJournalViewerHeaderX,statusMenuJournalViewerHeaderY);
        statusMenuSetWidgetPosition(animation,statusMenuJournalViewerHeaderX,statusMenuJournalViewerHeaderY);
        animation=A(statusMenuGetJournalDetailWidgetId()); menuAnimSetCollapsed(animation);
        statusMenuSetWidgetTargetPosition(animation,statusMenuJournalViewerHiddenX,statusMenuJournalViewerY); statusMenuSetWidgetPosition(animation,statusMenuJournalViewerHiddenX,statusMenuJournalViewerY);
        animation=A(statusMenuGetJournalDetailWidgetId()); MOVE(animation,statusMenuJournalViewerVisibleX,statusMenuJournalViewerY,4,0);
        menu=M; menu->enabledSelectionMask=0; menu->unk4C=0;
        statusMenuSetControlFlags(menu,1,0,0,0,1); menu->inputState=6; context->menuPhases[17]=2; break;
    case 2:
        if (!statusMenuHasActiveWidgetAnimation()) context->menuPhases[17]=3;
        else if (INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); context->menuPhases[17]=3; }
        break;
    case 3:
        switch (statusMenuHandleJournalViewerInput()) {
        case -1: context->menuPhases[17]=24; break;
        case 0: break;
        case 1: context->menuPhases[17]=12; break;
        }
        break;
    case 12:
        animation=A(statusMenuGetJournalDetailWidgetId()); MOVE(animation,statusMenuJournalViewerHiddenX,statusMenuJournalViewerY,5,0);
        context->menuPhases[17]=18; break;
    case 18:
        if (!statusMenuHasActiveWidgetAnimation()) { FINISH_MENU(); }
        else if (INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); FINISH_MENU(); }
        break;
    case 24:
        animation=A(statusMenuGetJournalDetailWidgetId()); MOVE(animation,statusMenuJournalViewerHiddenX,statusMenuJournalViewerY,5,0);
        context->menuPhases[17]=19; break;
    case 19:
        if (!statusMenuHasActiveWidgetAnimation()) { FINISH_MENU(); }
        else if (INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); FINISH_MENU(); }
        break;
    }
    return 0;
}

/* NON_MATCHING: statusMenuHandleJournalViewerInput - Saved/restored records and animation pointers use different GPRs; context address scheduling and equality operand order differ. Command fields, selector calls and the two distinct state-update orders agree. */
s32 statusMenuHandleJournalViewerInput(void)
{
    Command command;
    char name[32];
    char skippedName[32];
    Menu *menu=M;
    Menu *record=&S[statusMenuGetJournalListMenuId()];
    Animation *animation;
    s32 selected;
    switch (menu->inputState) {
    case 6:
        if (statusMenuHasMultipleUnlockedJournalEntries()) {
            Context *context=&C;
            Widget *widget=(Widget *)context->widgetTasks[statusMenuGetJournalDetailWidgetId()]->unk24;
            Sprite *sprite;
            sprite=spriteImageArchiveGetImage(lbl_803470F0,69);
            sprite->positionX=statusMenuJournalViewerLeftArrowOffsetX+widget->transform.position.x;
            sprite->positionY=statusMenuJournalViewerArrowOffsetY+widget->transform.position.y;
            mapEnqueueDrawRequest(sprite,0,statusMenuJournalViewerArrowDepth,statusMenuJournalViewerArrowBrightness,context->detailArrowAlpha);
            sprite=spriteImageArchiveGetImage(lbl_803470F0,70);
            sprite->positionX=statusMenuJournalViewerRightArrowOffsetX+widget->transform.position.x;
            sprite->positionY=statusMenuJournalViewerArrowOffsetY+widget->transform.position.y;
            mapEnqueueDrawRequest(sprite,0,statusMenuJournalViewerArrowDepth,statusMenuJournalViewerArrowBrightness,context->detailArrowAlpha);
        }
        if (INPUT(16)) {
            command.column=record->pageIndex; command.row=record->selectionIndex;
            command.direction=1; command.recordIndex=-1;
            command.journalKind=statusMenuGetJournalResourceSlot(); command.found=0;
            switch (command.journalKind) {
            case 0: statusMenuStepUnlockedJournalEntry(&command); break;
            case 1: statusMenuStepUnlockedDiscoveryEntry(&command); break;
            }
            goto command_ready;
        } else if (INPUT(17)) {
            command.column=record->pageIndex; command.row=record->selectionIndex;
            command.direction=-1; command.recordIndex=-1;
            command.journalKind=statusMenuGetJournalResourceSlot(); command.found=0;
            switch (command.journalKind) {
            case 0: statusMenuStepUnlockedJournalEntry(&command); break;
            case 1: statusMenuStepUnlockedDiscoveryEntry(&command); break;
            }
            goto command_ready;
        } else if (INPUT(2)) { statusMenuPlaySound(2); return 1; }
        else if (INPUT(1)) return -1;
        break;
    case 3:
        if (!statusMenuHasActiveWidgetAnimation()) {
            Menu *restored;
            menu->inputState=4; restored=&S[statusMenuGetJournalListMenuId()];
            statusMenuReleaseModelSlot(statusMenuGetJournalResourceSlot());
            restored->pageIndex=statusMenuPendingJournalNavigation.column; restored->selectionIndex=statusMenuPendingJournalNavigation.row;
            statusMenuFormatJournalModelFileName(name,statusMenuPendingJournalNavigation.recordIndex);
            statusMenuRequestModelSlot(name,(s8)statusMenuGetJournalResourceSlot());
        } else if (INPUT(17)||INPUT(16)) {
            Menu *restored;
            statusMenuFinishWidgetAnimations(); restored=&S[statusMenuGetJournalListMenuId()];
            statusMenuReleaseModelSlot(statusMenuGetJournalResourceSlot());
            restored->pageIndex=statusMenuPendingJournalNavigation.column; restored->selectionIndex=statusMenuPendingJournalNavigation.row;
            statusMenuFormatJournalModelFileName(skippedName,statusMenuPendingJournalNavigation.recordIndex);
            statusMenuRequestModelSlot(skippedName,(s8)statusMenuGetJournalResourceSlot()); menu->inputState=4;
        }
        break;
    case 4:
        selected=statusMenuPollModelSlot(statusMenuGetJournalResourceSlot());
        if (selected==statusMenuGetJournalResourceSlot()) {
            Animation *restoredAnimation=A(statusMenuGetJournalDetailWidgetId());
            MOVE(restoredAnimation,statusMenuJournalViewerVisibleX,statusMenuJournalViewerY,4,0); menu->inputState=5;
        }
        break;
    case 5:
        if (!statusMenuHasActiveWidgetAnimation()) menu->inputState=6;
        else if (INPUT(17)||INPUT(16)) { statusMenuFinishWidgetAnimations(); menu->inputState=6; }
        break;
    }
    goto done;
command_ready:
    if (command.found==1) {
        animation=A(statusMenuGetJournalDetailWidgetId()); MOVE(animation,statusMenuJournalViewerHiddenX,statusMenuJournalViewerY,4,1);
        menu->inputState=3;
        statusMenuPendingJournalNavigation.column=command.column; statusMenuPendingJournalNavigation.row=command.row;
        statusMenuPendingJournalNavigation.direction=command.direction; statusMenuPendingJournalNavigation.recordIndex=command.recordIndex;
        statusMenuPendingJournalNavigation.journalKind=command.journalKind; statusMenuPendingJournalNavigation.found=command.found;
    }
done:
    return 0;
}

/* [V] Distinct numeric scalars preserve the repeated values and final
 * alignment word of the second reference pool. Definitions follow consumers
 * so the compiler does not fold them into another anonymous scalar pool. */
__declspec(section ".sdata2") const f32 statusMenuJournalViewerHeaderDepth=-5290.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalViewerHeaderX=-8.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalViewerHeaderY=61.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalViewerHiddenX=656.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalViewerY=123.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalViewerVisibleX=16.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalViewerLeftArrowOffsetX=32.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalViewerArrowOffsetY=-16.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalViewerArrowDepth=-3850.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalViewerArrowBrightness=1.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalViewerRightArrowOffsetX=568.0f;
__declspec(section ".sdata2") const f32 lbl_8034AFFC=0.0f;
