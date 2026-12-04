#include "game/status_menu/status_menu_crew_assignment.h"

#pragma dont_inline on

typedef statusMenuSelectionStateView Menu;
typedef statusMenuContextView Context;
typedef statusMenuAnimationStorage Animation;
typedef statusMenuCrewAssignmentWidgetView Widget;
typedef statusMenuCrewPairGridConfig Config;
typedef statusMenuCrewPairGrid Grid;
typedef statusMenuShipPanelConfig Row;
typedef statusMenuPanelConfigView Display;
typedef worldMapSpriteImageView Sprite;

extern Context lbl_80306F88;
extern Menu lbl_80307638[22];
extern UnkTask *lbl_8034710C;
extern s32 lbl_80347110;
extern void *lbl_80347154;
extern worldMapImageArchiveView *lbl_803470F0;
extern s32 inputGetButtonPressWithRepeat(void *,s32),statusMenuHasActiveWidgetAnimation(void);
extern void statusMenuFinishAnimationsAndHideWidgets(void),statusMenuFinishWidgetAnimations(void),statusMenuSetCurrentMenu(s32);
extern void statusMenuSetHelpText(const void *),statusMenuPlaySound(s32);
extern const void *statusMenuGetCrewHelpText(s8);
extern s32 statusMenuGetPrimaryCrewInPair(s32),statusMenuGetReserveCrewInPair(s32);
extern void statusMenuFillCrewSelectionStates(s8 (*)[2]),statusMenuSetCrewGridEntry(Grid *,s32,s32,s32),statusMenuRecalcShipStats(void);
extern void statusMenuCopyCrewAssignmentGrid(Config *,Grid *);
extern s32 menuFindNextEnabledItem(u32,s32,s32,s32,s32);
extern void statusMenuSetControlFlags(Menu *,s32,s32,s32,s32,s32);
extern void menuAnimSetMoveTarget(Animation *,u16,s32,f32,f32),animSetStateAndDelay(Animation *,u16,u16);
extern void animationFinishImmediately(Animation *),menuAnimSetCollapsed(Animation *);
extern void statusMenuSetWidgetTargetPosition(Animation *,f32,f32),statusMenuSetWidgetPosition(Animation *,f32,f32);
extern Sprite *spriteImageArchiveGetImage(worldMapImageArchiveView *,s32);
extern void mapEnqueueDrawRequest(Sprite *,s32,f32,f32,f32);

#define C lbl_80306F88
#define S lbl_80307638
#define M (*(Menu **)lbl_8034710C->unk24)
#define W(i) ((Widget *)C.widgetTasks[i]->unk24)
#define A(i) (&W(i)->transform.animation)
#define R(i) ((Row *)W(i)->config)
#define D(i) ((Display *)W(i)->config)
#define G ((Config *)W(130)->config)
#define INPUT(code) inputGetButtonPressWithRepeat(lbl_80347154,code)
#define MOVE(anim,mode,x,y,command,delay) do { \
    menuAnimSetMoveTarget(anim,6,mode,x,y); animSetStateAndDelay(anim,command,delay); \
} while(0)
#define ARROWS(root) do { \
    Widget *work=(Widget *)(root)->widgetTasks[133]->unk24; Sprite *sprite; \
    sprite=spriteImageArchiveGetImage(lbl_803470F0,69); \
    sprite->positionX=24.0f+work->transform.position.x; \
    sprite->positionY=-16.0f+work->transform.position.y; \
    mapEnqueueDrawRequest(sprite,0,-5850.0f,1.0f,(root)->detailArrowAlpha); \
    sprite=spriteImageArchiveGetImage(lbl_803470F0,70); \
    sprite->positionX=272.0f+work->transform.position.x; \
    sprite->positionY=-16.0f+work->transform.position.y; \
    mapEnqueueDrawRequest(sprite,0,-5850.0f,1.0f,(root)->detailArrowAlpha); \
} while(0)
#define ENTER_MENU(index,field) do { C.field=0; lbl_80347110=index; statusMenuSetCurrentMenu(index); } while(0)
#define QUERY_ROWS(menu) do { \
    Display *display; Row *row=R(133); \
    row->selectedCrewId=statusMenuGetPrimaryCrewInPair((menu)->pageIndex); \
    display=D(131); display->crewId=statusMenuGetPrimaryCrewInPair((menu)->pageIndex); \
    row=R(134); row->selectedCrewId=statusMenuGetReserveCrewInPair((menu)->pageIndex); \
    display=D(132); display->crewId=statusMenuGetReserveCrewInPair((menu)->pageIndex); \
} while(0)
#define UPDATE_PAGE(states) do { \
    Menu *current=M; Config *grid=G; s32 selection; \
    QUERY_ROWS(current); \
    selection=current->pageIndex; states[13].selectionIndex=selection; \
    if(grid->pairedRowsMask&(1U<<selection)) current->enabledSelectionMask=3; \
    else current->enabledSelectionMask=1; \
    current->selectionIndex=0; current->previousSelectionIndex=0; \
} while(0)

/* NON_MATCHING: statusMenuUpdateCrewAssignment - arrow-work, context and result saved registers differ after a bounded permuter search */
s32 statusMenuUpdateCrewAssignment(void)
{
    Context *context=&C;
    s32 zero;
    s8 crewSelectionStates[11][2];
    Menu *menu;
    Sprite *arrow;
    zero=0;
    switch(context->menuPhases[14]) {
    case 0:
        statusMenuFinishAnimationsAndHideWidgets();
        W(27)->visible=1; W(27)->spriteDepth=-7990.0f;
        W(4)->visible=1; W(118)->visible=1; W(119)->visible=1;
        W(131)->visible=1; W(133)->visible=1; W(132)->visible=1; W(134)->visible=1; W(96)->visible=1;
        statusMenuSetHelpText(0); statusMenuResetCrewAssignmentPositions(); statusMenuAnimateCrewAssignmentEnter(); statusMenuInitCrewAssignmentSelection();
        context->menuPhases[14]=2; break;
    case 2:
        if(statusMenuHasActiveWidgetAnimation()==zero) context->menuPhases[14]=3;
        else if(INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); context->menuPhases[14]=3; }
        break;
    case 3: {
        s32 result=statusMenuHandleCrewAssignmentInput();
        Context *drawContext=&C;
        do {
            Widget *work=(Widget *)drawContext->widgetTasks[133]->unk24;
            Sprite *sprite;
            sprite=spriteImageArchiveGetImage(lbl_803470F0,69);
            sprite->positionX=24.0f+work->transform.position.x;
            sprite->positionY=-16.0f+work->transform.position.y;
            mapEnqueueDrawRequest(sprite,zero,-5850.0f,1.0f,drawContext->detailArrowAlpha);
            sprite=spriteImageArchiveGetImage(lbl_803470F0,70);
            sprite->positionX=272.0f+work->transform.position.x;
            sprite->positionY=-16.0f+work->transform.position.y;
            mapEnqueueDrawRequest(sprite,0,-5850.0f,1.0f,drawContext->detailArrowAlpha);
        } while(zero);
        switch(result) {
        case -1: context->menuPhases[14]=24; break;
        case 0: break;
        case 1: context->menuPhases[14]=12; break;
        }
        break;
    }
    case 12:
        do {
            Widget *work=context->widgetTasks[133]->unk24;
            Sprite *sprite;
            sprite=spriteImageArchiveGetImage(lbl_803470F0,69);
            arrow=sprite;
            sprite->positionX=24.0f+work->transform.position.x;
            arrow->positionY=-16.0f+work->transform.position.y;
            mapEnqueueDrawRequest(sprite,zero,-5850.0f,1.0f,context->detailArrowAlpha);
            sprite=spriteImageArchiveGetImage(lbl_803470F0,70);
            sprite->positionX=272.0f+work->transform.position.x;
            sprite->positionY=-16.0f+work->transform.position.y;
            mapEnqueueDrawRequest(sprite,zero,-5850.0f,1.0f,context->detailArrowAlpha);
        } while(zero);
        menu=M;
        statusMenuFillCrewSelectionStates(crewSelectionStates);
        if(crewSelectionStates[menu->pageIndex][0]!=-1) {
            if(crewSelectionStates[menu->pageIndex][zero]==zero) {
                if(crewSelectionStates[menu->pageIndex][1]==1) {
                    shipCrewSetActive(menu->pageIndex*2);
                    shipCrewClearActive(menu->pageIndex*2+1);
                }
            } else if(crewSelectionStates[menu->pageIndex][1]==0) {
                shipCrewClearActive(menu->pageIndex*2);
                shipCrewSetActive(menu->pageIndex*2+1);
            }
        }
        statusMenuRecalcShipStats(); statusMenuRebuildCrewAssignmentGrid(); context->menuPhases[14]=3;
        break;
    case 18:
        if(statusMenuHasActiveWidgetAnimation()==0) {
            do { C.menuPhases[2]=0; lbl_80347110=2; statusMenuSetCurrentMenu(2); } while(zero);
        } else if(INPUT(2)||INPUT(1)) {
            statusMenuFinishWidgetAnimations();
            do { C.menuPhases[2]=zero; lbl_80347110=2; statusMenuSetCurrentMenu(2); } while(0);
        }
        break;
    case 24:
        statusMenuAnimateCrewAssignmentExit(); context->menuPhases[14]=19; break;
    case 19:
        if(statusMenuHasActiveWidgetAnimation()==zero) {
            do { C.menuPhases[13]=0; lbl_80347110=13; statusMenuSetCurrentMenu(13); } while(zero);
        } else if(INPUT(2)||INPUT(1)) {
            statusMenuFinishWidgetAnimations();
            do { C.menuPhases[13]=zero; lbl_80347110=13; statusMenuSetCurrentMenu(13); } while(0);
        }
        break;
    case 1: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11:
    case 13: case 14: case 15: case 16: case 17: case 20: case 21: case 22: case 23:
        break;
    }
    return zero;
}

/* NON_MATCHING: statusMenuHandleCrewAssignmentInput - typed task-array addressing uses displaced loads and different input-branch layout */
s32 statusMenuHandleCrewAssignmentInput(void)
{
    UnkTask **tasks=&C.widgetTasks[133];
    Menu *menu=M;
    statusMenuSetHelpText(statusMenuGetCrewHelpText((s8)((Row *)((Widget *)tasks[(s8)menu->selectionIndex]->unk24)->config)->selectedCrewId));
    switch(menu->inputState) {
    case 6: statusMenuUpdateCrewPairTransition(); break;
    default:
        if(INPUT(5)) {
            menu->previousSelectionIndex=menu->selectionIndex;
            menu->selectionIndex=menuFindNextEnabledItem(menu->enabledSelectionMask,1,menu->selectionIndex,0,24);
            if(menu->selectionIndex!=menu->previousSelectionIndex) goto selection;
        } else if(INPUT(4)) {
            menu->previousSelectionIndex=menu->selectionIndex;
            menu->selectionIndex=menuFindNextEnabledItem(menu->enabledSelectionMask,-1,menu->selectionIndex,0,24);
            if(menu->selectionIndex!=menu->previousSelectionIndex) goto selection;
        } else if(INPUT(2)) {
            if(shipCrewIsActive((s8)((Row *)((Widget *)tasks[menu->selectionIndex]->unk24)->config)->selectedCrewId)==0) {
                statusMenuPlaySound(2); return 1;
            }
        } else if(INPUT(1)) { statusMenuPlaySound(5); return -1; }
        else if(INPUT(17)) {
            menu->previousPageIndex=menu->pageIndex;
            menu->pageIndex=menuFindNextEnabledItem(menu->unk4C,-1,menu->pageIndex,0,24); goto page;
        } else if(INPUT(16)) {
            menu->previousPageIndex=menu->pageIndex;
            menu->pageIndex=menuFindNextEnabledItem(menu->unk4C,1,menu->pageIndex,0,24); goto page;
        }
        break;
    }
    goto done;
selection:
    tasks=C.widgetTasks;
    animSetStateAndDelay(&((Widget *)tasks[131+menu->selectionIndex]->unk24)->transform.animation,21,0);
    statusMenuPlaySound(4);
    animSetStateAndDelay(&((Widget *)tasks[133+menu->selectionIndex]->unk24)->transform.animation,21,0);
    animSetStateAndDelay(&((Widget *)tasks[131+menu->previousSelectionIndex]->unk24)->transform.animation,20,0);
    animSetStateAndDelay(&((Widget *)tasks[133+menu->previousSelectionIndex]->unk24)->transform.animation,20,0);
    goto done;
page:
    menu->inputState=6;
done:
    return 0;
}

/* NON_MATCHING: statusMenuUpdateCrewPairTransition - menu-table address lifetime and saved pointer registers differ */
void statusMenuUpdateCrewPairTransition(void)
{
    Menu *states=S;
    Menu *menu=M;
    switch(menu->transitionState) {
    case 0: statusMenuAnimateCrewPairPanels((s8)menu->pageIndex,1); menu->transitionState++; break;
    case 1:
        if(statusMenuHasActiveWidgetAnimation()==0) { UPDATE_PAGE(states); menu->transitionState++; }
        else if(INPUT(17)||INPUT(16)) { statusMenuFinishWidgetAnimations(); UPDATE_PAGE(states); menu->transitionState++; }
        break;
    case 2: statusMenuAnimateCrewPairPanels((s8)menu->pageIndex,0); menu->transitionState++; break;
    case 3:
        if(statusMenuHasActiveWidgetAnimation()==0) menu->transitionState++;
        else if(INPUT(17)||INPUT(16)) { statusMenuFinishWidgetAnimations(); menu->transitionState++; }
        break;
    case 4: menu->transitionState=0; menu->inputState=2; break;
    }
}

/* [V] The complete reference overwrites incoming r3 before use. */
/* NON_MATCHING: statusMenuAnimateCrewPairPanels - equal horizontal coordinates share a saved float instead of the reference copies */
void statusMenuAnimateCrewPairPanels(s8 unusedPairIndex,s8 hidePanels)
{
    Menu *states=S;
    Config *config=G;
    Animation *animation;
    f32 activePanelsX,activeLabelY,activeStatsY,reserveLabelX,reserveLabelY,reserveStatsX,reserveStatsY,helpX,helpY;
    s32 slideMode;
    switch(hidePanels) {
    case 0:
        menuAnimSetCollapsed(A(133)); menuAnimSetCollapsed(A(131)); menuAnimSetCollapsed(A(134)); menuAnimSetCollapsed(A(132));
        activePanelsX=328.0f; activeLabelY=61.0f; reserveLabelX=328.0f; activeStatsY=119.0f; reserveStatsX=328.0f; reserveLabelY=183.0f; reserveStatsY=241.0f;
        helpX=24.0f; helpY=384.0f; slideMode=4; break;
    case 1:
        activePanelsX=668.0f; activeLabelY=61.0f; reserveLabelX=668.0f; activeStatsY=119.0f; reserveStatsX=668.0f; reserveLabelY=183.0f; reserveStatsY=241.0f;
        helpX=632.0f; helpY=480.0f; slideMode=5; break;
    }
    animation=A(133); animationFinishImmediately(animation); MOVE(animation,slideMode,activePanelsX,activeLabelY,10,1);
    animation=A(131); animationFinishImmediately(animation); MOVE(animation,-1,activePanelsX,activeStatsY,10,1);
    if(config->pairedRowsMask&(1U<<states[13].selectionIndex)) {
        animation=A(134); animationFinishImmediately(animation); MOVE(animation,slideMode,reserveLabelX,reserveLabelY,15,2);
        animation=A(132); animationFinishImmediately(animation); MOVE(animation,-1,reserveStatsX,reserveStatsY,15,2);
    }
    animation=A(96); animationFinishImmediately(animation); MOVE(animation,-1,helpX,helpY,15,1);
}

void statusMenuInitCrewAssignmentSelection(void)
{
    Menu *menu=M;
    Menu *states=S;
    Config *config=G;
    menu->enabledSelectionMask=0;
    if(config->pairedRowsMask&(1U<<states[13].selectionIndex)) menu->enabledSelectionMask=3;
    else menu->enabledSelectionMask=1;
    menu->selectionIndex=0; menu->previousSelectionIndex=0;
    menu->unk4C=config->activeRowsMask; menu->pageIndex=states[13].selectionIndex;
    statusMenuSetControlFlags(menu,1,0,0,0,1);
    states=M; QUERY_ROWS(states);
    statusMenuSetHelpText(statusMenuGetCrewHelpText((s8)R(133+(s8)menu->selectionIndex)->selectedCrewId));
}

/* NON_MATCHING: statusMenuRebuildCrewAssignmentGrid - initialization and population loops retain different counter and identifier registers */
void statusMenuRebuildCrewAssignmentGrid(void)
{
    Grid crewGrid;
    s32 crewId,firstCrewId,pairIndex,memberIndex;
    Config *config=G;
    {
        s32 initialPairIndex,initialMemberIndex;
        for(initialPairIndex=0;initialPairIndex<11;initialPairIndex++) for(initialMemberIndex=0;initialMemberIndex<2;initialMemberIndex++) statusMenuSetCrewGridEntry(&crewGrid,initialPairIndex,initialMemberIndex,-1);
    }
    pairIndex=0; firstCrewId=pairIndex;
    do {
        for(memberIndex=0,crewId=firstCrewId;memberIndex<2;memberIndex++,crewId++) {
            if(shipCrewIsRecruited((s8)crewId)) {
                if(shipCrewIsActive((s8)crewId)) statusMenuSetCrewGridEntry(&crewGrid,pairIndex,0,crewId);
                else statusMenuSetCrewGridEntry(&crewGrid,pairIndex,1,crewId);
            } else statusMenuSetCrewGridEntry(&crewGrid,pairIndex,memberIndex,-1);
        }
        pairIndex++; firstCrewId+=2;
    } while(pairIndex<11);
    statusMenuCopyCrewAssignmentGrid(config,&crewGrid);
}

void statusMenuAnimateCrewAssignmentExit(void)
{
    Animation *animation;
    animation=A(4); MOVE(animation,5,-348.0f,125.0f,15,0);
    animation=A(118); MOVE(animation,5,-348.0f,189.0f,15,1);
    animation=A(119); MOVE(animation,5,-348.0f,253.0f,15,2);
    animation=A(133); menuAnimSetCollapsed(animation); MOVE(animation,-1,668.0f,61.0f,15,0);
    animation=A(131); menuAnimSetCollapsed(animation); MOVE(animation,-1,668.0f,119.0f,15,0);
    animation=A(134); menuAnimSetCollapsed(animation); MOVE(animation,-1,668.0f,183.0f,15,1);
    animation=A(132); menuAnimSetCollapsed(animation); MOVE(animation,-1,668.0f,241.0f,15,1);
    animation=A(96); menuAnimSetCollapsed(animation); MOVE(animation,-1,632.0f,480.0f,15,1);
}

void statusMenuAnimateCrewAssignmentEnter(void)
{
    Config *config=G;
    Animation *animation;
    animation=A(4); menuAnimSetCollapsed(animation); MOVE(animation,4,-8.0f,125.0f,10,0);
    animation=A(118); menuAnimSetCollapsed(animation); MOVE(animation,4,-8.0f,189.0f,10,1);
    animation=A(119); menuAnimSetCollapsed(animation); MOVE(animation,4,-8.0f,253.0f,10,2);
    animation=A(133); menuAnimSetCollapsed(animation); MOVE(animation,-1,328.0f,61.0f,10,0);
    animation=A(131); menuAnimSetCollapsed(animation); MOVE(animation,-1,328.0f,119.0f,10,0);
    if(config->pairedRowsMask&(1U<<S[13].selectionIndex)) {
        animation=A(134); menuAnimSetCollapsed(animation); MOVE(animation,-1,328.0f,183.0f,15,1);
        animation=A(132); menuAnimSetCollapsed(animation); MOVE(animation,-1,328.0f,241.0f,15,1);
    }
    animation=A(96); menuAnimSetCollapsed(animation); MOVE(animation,4,24.0f,384.0f,15,1);
}

#define BOTH(anim,x,y) do { statusMenuSetWidgetTargetPosition(anim,x,y); statusMenuSetWidgetPosition(anim,x,y); } while(0)
void statusMenuResetCrewAssignmentPositions(void)
{
    Animation *animation;
    animation=A(4); BOTH(animation,-348.0f,125.0f);
    animation=A(118); BOTH(animation,-348.0f,189.0f);
    animation=A(119); BOTH(animation,-348.0f,253.0f);
    animation=A(133); BOTH(animation,668.0f,61.0f);
    animation=A(131); BOTH(animation,668.0f,119.0f);
    animation=A(134); BOTH(animation,668.0f,183.0f);
    animation=A(132); BOTH(animation,668.0f,241.0f);
    animation=A(96); BOTH(animation,632.0f,480.0f);
}
