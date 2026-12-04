#include "game/status_menu/status_menu_crew_overview_and_journal_list.h"

#pragma dont_inline on

typedef statusMenuContextView Context;
typedef statusMenuSelectionStateView Menu;
typedef statusMenuAnimationStorage Animation;
typedef statusMenuCrewAssignmentWidgetView Widget;
typedef statusMenuCrewPairGridConfig Config;
typedef statusMenuCrewPairGrid Grid;
typedef worldMapSpriteImageView Sprite;

extern Context lbl_80306F88;
extern UnkTask *lbl_8034710C;
extern void *lbl_80347154;
extern s32 lbl_80347110;
extern worldMapImageArchiveView *lbl_803470F0;
extern s32 inputGetButtonPressWithRepeat(void *,s32),statusMenuHasActiveWidgetAnimation(void);
extern void statusMenuFinishAnimationsAndHideWidgets(void),statusMenuFinishWidgetAnimations(void),statusMenuSetCurrentMenu(s32),statusMenuPlaySound(s32);
extern void menuAnimSetMoveTarget(Animation *,u16,s32,f32,f32),animSetStateAndDelay(Animation *,u16,u16);
extern void statusMenuSetWidgetTargetPosition(Animation *,f32,f32),statusMenuSetWidgetPosition(Animation *,f32,f32);
extern s32 menuFindNextEnabledItem(u32,s32,s32,s32,s32);
extern void statusMenuSetControlFlags(Menu *,s32,s32,s32,s32,s32);
extern void statusMenuSetCrewGridEntry(Grid *,s32,s32,s32),statusMenuCopyCrewAssignmentGrid(Config *,Grid *);
extern s32 statusMenuGetJournalHeaderWidgetId(void),statusMenuGetJournalListWidgetId(void),statusMenuGetJournalKind(void);
extern s32 statusMenuGetJournalResourceSlot(void),statusMenuGetJournalRowCount(void),statusMenuIsJournalEntryUnlocked(s32,s32,s32);
/* [V] This call supplies only the output pointer and ignores the return.
 * Complete 80194548 ignores incoming r4; r5 only supplies an unused result
 * for unsupported modes. No extra input is read by the supported paths. */
extern s32 statusMenuFormatSelectedJournalModelFileName(char *);
extern s32 statusMenuPollModelSlot(s32),statusMenuRequestModelSlot(char *,s8);
extern Sprite *spriteImageArchiveGetImage(worldMapImageArchiveView *,s32);
extern void mapEnqueueDrawRequest(Sprite *,s32,f32,f32,f32);

extern const f32 statusMenuCrewOverviewHeaderDepth,statusMenuCrewOverviewGridHiddenX,statusMenuCrewOverviewGridY,statusMenuCrewOverviewGridVisibleX,statusMenuCrewOverviewHeaderHiddenX,statusMenuCrewOverviewHeaderY;
extern const f32 statusMenuJournalListHeaderDepth,statusMenuJournalListVisibleX,statusMenuJournalListY,statusMenuJournalListLeftArrowOffsetX,statusMenuJournalListArrowOffsetY,statusMenuJournalListArrowDepth;
extern const f32 statusMenuJournalListArrowBrightness,statusMenuJournalListRightArrowOffsetX,statusMenuJournalListHiddenX,statusMenuJournalListHeaderHiddenX,statusMenuJournalListHeaderY,statusMenuJournalListCursorX;
extern const f32 statusMenuJournalListCursorYWithPadding[2];

statusMenuJournalPagingState statusMenuJournalPaging;

#define C lbl_80306F88
#define M (*(Menu **)lbl_8034710C->unk24)
#define W(index) ((Widget *)C.widgetTasks[index]->unk24)
#define A(index) (&W(index)->transform.animation)
#define INPUT(code) inputGetButtonPressWithRepeat(lbl_80347154,code)
#define MOVE(animation,mode,x,y,delay) do { \
    menuAnimSetMoveTarget(animation,6,mode,x,y); animSetStateAndDelay(animation,15,delay); \
} while(0)
#define BOTH(animation,x,y) do { statusMenuSetWidgetTargetPosition(animation,x,y); statusMenuSetWidgetPosition(animation,x,y); } while(0)
#define ENTER_MENU(index,initial) do { C.menuPhases[index]=initial; lbl_80347110=index; statusMenuSetCurrentMenu(index); } while(0)
#define UNUSED_STATES \
    case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: \
    case 13: case 14: case 15: case 16: case 17: case 20: case 21: case 22: case 23: break

s32 statusMenuUpdateCrewOverview(void)
{
    Animation *animation;
    Context *context=&C;
    switch(context->menuPhases[13]) {
    case 0:
        statusMenuFinishAnimationsAndHideWidgets(); W(27)->visible=1; W(27)->spriteDepth=statusMenuCrewOverviewHeaderDepth;
        W(130)->visible=1;
        animation=(W(102)->visible=0,A(130)); BOTH(animation,statusMenuCrewOverviewGridHiddenX,statusMenuCrewOverviewGridY);
        animation=A(102); BOTH(animation,statusMenuCrewOverviewGridVisibleX,statusMenuCrewOverviewGridY);
        animation=A(130); MOVE(animation,4,statusMenuCrewOverviewGridVisibleX,statusMenuCrewOverviewGridY,0);
        statusMenuInitCrewOverviewSelection(); context->menuPhases[13]=2;
        break;
    case 2:
        if(statusMenuHasActiveWidgetAnimation()==0) context->menuPhases[13]=3;
        else if(INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); context->menuPhases[13]=3; }
        break;
    case 3:
        switch(statusMenuPollCrewOverviewInput()) {
        case -1: context->menuPhases[13]=24; W(102)->visible=0; break;
        case 0: break;
        case 1: context->menuPhases[13]=12; W(102)->visible=0; break;
        }
        break;
    case 12:
        animation=A(130); MOVE(animation,4,statusMenuCrewOverviewGridHiddenX,statusMenuCrewOverviewGridY,0);
        context->menuPhases[13]=18; break;
    case 18:
        if(statusMenuHasActiveWidgetAnimation()==0) { ENTER_MENU(14,0); }
        else if(INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); ENTER_MENU(14,0); }
        break;
    case 24:
        animation=A(27); MOVE(animation,4,statusMenuCrewOverviewHeaderHiddenX,statusMenuCrewOverviewHeaderY,1);
        animation=A(130); MOVE(animation,4,statusMenuCrewOverviewGridHiddenX,statusMenuCrewOverviewGridY,0);
        context->menuPhases[13]=19; break;
    case 19:
        if(statusMenuHasActiveWidgetAnimation()==0) { ENTER_MENU(2,0); }
        else if(INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); ENTER_MENU(2,0); }
        break;
    case 1: break;
    UNUSED_STATES;
    }
    return 0;
}

__declspec(section ".data") const u32 gap_05_802E91A4_data=0;

s32 statusMenuPollCrewOverviewInput(void)
{
    Menu *menu=M;
    W(102)->visible=1;
    if(INPUT(5)) {
        menu->previousSelectionIndex=menu->selectionIndex;
        menu->selectionIndex=menuFindNextEnabledItem(menu->enabledSelectionMask,1,menu->selectionIndex,0,24);
        goto moved;
    } else if(INPUT(4)) {
        menu->previousSelectionIndex=menu->selectionIndex;
        menu->selectionIndex=menuFindNextEnabledItem(menu->enabledSelectionMask,-1,menu->selectionIndex,0,24);
        goto moved;
    } else if(INPUT(2)) { statusMenuPlaySound(2); return 1; }
    else if(INPUT(1)) { statusMenuPlaySound(5); return -1; }
    else goto done;
moved:
    statusMenuPlaySound(0);
done:
    return 0;
}

/* NON_MATCHING: statusMenuInitCrewOverviewSelection - Scoped/reused counters and for/do-while probes leave the base-zero copy and loop initialization scheduling different; all22 entries, mask bits and the no-set-bit path were reviewed. */
void statusMenuInitCrewOverviewSelection(void)
{
    Grid crewGrid;
    s32 crewId,firstCrewId,roleIndex,pairMemberIndex,selectionBit;
    Menu *menu=M;
    Config *gridConfig=(Config *)W(130)->config;
    {
        s32 initialRow,initialColumn;
        for(initialRow=0;initialRow<11;initialRow++)
            for(initialColumn=0;initialColumn<2;initialColumn++)
                statusMenuSetCrewGridEntry(&crewGrid,initialRow,initialColumn,-1);
    }
    roleIndex=0; firstCrewId=roleIndex;
    for(;roleIndex<11;roleIndex++,firstCrewId+=2) {
        for(pairMemberIndex=0,crewId=firstCrewId;pairMemberIndex<2;pairMemberIndex++,crewId++) {
            if(shipCrewIsRecruited((s8)crewId)) {
                if(shipCrewIsActive((s8)crewId)) statusMenuSetCrewGridEntry(&crewGrid,roleIndex,0,crewId);
                else statusMenuSetCrewGridEntry(&crewGrid,roleIndex,1,crewId);
            } else statusMenuSetCrewGridEntry(&crewGrid,roleIndex,pairMemberIndex,-1);
        }
    }
    statusMenuCopyCrewAssignmentGrid(gridConfig,&crewGrid);
    menu->enabledSelectionMask=gridConfig->activeRowsMask;
    for(selectionBit=0;selectionBit<32;selectionBit++) if(menu->enabledSelectionMask&(1U<<selectionBit)) { menu->selectionIndex=selectionBit; break; }
    menu->unk4C=0; statusMenuSetControlFlags(menu,1,0,0,0,1);
}

/* NON_MATCHING: statusMenuUpdateJournalList - Task/mask/arrow registers and context-base scheduling differ; both initialization paths, all 25 states and asynchronous completion follow the reference. */
s32 statusMenuUpdateJournalList(void)
{
    Context *context=&C;
    Menu *menu;
    Widget *widget;
    Sprite *sprite;
    Animation *animation;
    char modelFileName[48];
    s32 widgetId,selectionResult;
    u32 rowMask,columnMask;
    switch(context->menuPhases[16]) {
    case 0:
        statusMenuFinishAnimationsAndHideWidgets(); widgetId=statusMenuGetJournalHeaderWidgetId();
        W(widgetId)->visible=1; W(widgetId)->spriteDepth=statusMenuJournalListHeaderDepth;
        W(statusMenuGetJournalListWidgetId())->visible=1; W(103)->visible=0;
        statusMenuResetJournalListWidgetPositions(); animation=A(statusMenuGetJournalListWidgetId());
        MOVE(animation,4,statusMenuJournalListVisibleX,statusMenuJournalListY,0);
        statusMenuInitJournalListSelection(); context->menuPhases[16]=2; break;
    case 1:
        statusMenuFinishAnimationsAndHideWidgets(); widgetId=statusMenuGetJournalHeaderWidgetId();
        W(widgetId)->visible=1; W(widgetId)->spriteDepth=statusMenuJournalListHeaderDepth;
        W(statusMenuGetJournalListWidgetId())->visible=1; W(103)->visible=0;
        statusMenuResetJournalListWidgetPositions(); animation=A(statusMenuGetJournalListWidgetId());
        MOVE(animation,4,statusMenuJournalListVisibleX,statusMenuJournalListY,0);
        menu=M;
        switch(statusMenuGetJournalKind()) {
        case 0: rowMask=0x3F; columnMask=0xF; break;
        case 1: rowMask=0xFF; columnMask=0x7FF; break;
        }
        menu->enabledSelectionMask=rowMask; menu->unk4C=columnMask;
        statusMenuSetControlFlags(menu,1,0,0,0,1);
        menu->inputState=6; context->menuPhases[16]=2;
        break;
    case 2:
        if(statusMenuHasActiveWidgetAnimation()==0) context->menuPhases[16]=3;
        else if(INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); context->menuPhases[16]=3; }
        break;
    case 3:
        selectionResult=statusMenuPollJournalListInput(); widgetId=statusMenuGetJournalListWidgetId(); widget=W(widgetId);
        sprite=spriteImageArchiveGetImage(lbl_803470F0,68);
        sprite->positionX=statusMenuJournalListLeftArrowOffsetX+widget->transform.position.x;
        sprite->positionY=statusMenuJournalListArrowOffsetY+widget->transform.position.y;
        mapEnqueueDrawRequest(sprite,0,statusMenuJournalListArrowDepth,statusMenuJournalListArrowBrightness,context->detailArrowAlpha);
        sprite=spriteImageArchiveGetImage(lbl_803470F0,67);
        sprite->positionX=statusMenuJournalListRightArrowOffsetX+widget->transform.position.x;
        sprite->positionY=statusMenuJournalListArrowOffsetY+widget->transform.position.y;
        mapEnqueueDrawRequest(sprite,0,statusMenuJournalListArrowDepth,statusMenuJournalListArrowBrightness,context->detailArrowAlpha);
        switch(selectionResult) {
        case -1: context->menuPhases[16]=24; break;
        case 0: break;
        case 1: context->menuPhases[16]=12; break;
        }
        break;
    case 12:
        animation=A(statusMenuGetJournalListWidgetId()); MOVE(animation,5,statusMenuJournalListHiddenX,statusMenuJournalListY,0);
        W(103)->visible=0;
        statusMenuFormatSelectedJournalModelFileName(modelFileName); statusMenuRequestModelSlot(modelFileName,(s8)statusMenuGetJournalResourceSlot());
        context->menuPhases[16]=18; break;
    case 18:
        if(statusMenuHasActiveWidgetAnimation()==0) {
            if(statusMenuGetJournalResourceSlot()==statusMenuPollModelSlot(statusMenuGetJournalResourceSlot())) { ENTER_MENU(17,0); break; }
        }
        if(INPUT(2)||INPUT(1)) statusMenuFinishWidgetAnimations();
        break;
    case 24:
        animation=(widgetId=statusMenuGetJournalHeaderWidgetId(),A(widgetId)); MOVE(animation,5,statusMenuJournalListHeaderHiddenX,statusMenuJournalListHeaderY,0);
        animation=A(statusMenuGetJournalListWidgetId()); MOVE(animation,-1,statusMenuJournalListHiddenX,statusMenuJournalListY,0);
        W(103)->visible=0; context->menuPhases[16]=19; break;
    case 19:
        if(statusMenuHasActiveWidgetAnimation()==0) { ENTER_MENU(15,1); }
        else if(INPUT(2)||INPUT(1)) { statusMenuFinishWidgetAnimations(); ENTER_MENU(15,1); }
        break;
    UNUSED_STATES;
    }
    return 0;
}

s32 statusMenuPollJournalListInput(void)
{
    Menu *menu=M;
    Animation *animation;
    W(103)->visible=0;
    switch(menu->inputState) {
    case 3:
        if(statusMenuHasActiveWidgetAnimation()==0) {
            menu->previousPageIndex=menu->pageIndex;
            menu->pageIndex=menuFindNextEnabledItem(menu->unk4C,statusMenuJournalPaging.pageDirection,menu->pageIndex,0,16);
            animation=A(statusMenuGetJournalListWidgetId()); MOVE(animation,4,statusMenuJournalListVisibleX,statusMenuJournalListY,0);
            menu->inputState=4;
        } else if(INPUT(7)||INPUT(6)) {
            statusMenuFinishWidgetAnimations();
            menu->previousPageIndex=menu->pageIndex;
            menu->pageIndex=menuFindNextEnabledItem(menu->unk4C,statusMenuJournalPaging.pageDirection,menu->pageIndex,0,16);
            animation=A(statusMenuGetJournalListWidgetId()); MOVE(animation,4,statusMenuJournalListVisibleX,statusMenuJournalListY,0);
            menu->inputState=4;
        }
        break;
    case 4:
        if(statusMenuHasActiveWidgetAnimation()==0) menu->inputState=6;
        else if(INPUT(7)||INPUT(6)) { statusMenuFinishWidgetAnimations(); menu->inputState=6; }
        break;
    case 6:
        W(103)->visible=1;
        if(INPUT(5)) {
            menu->previousSelectionIndex=menu->selectionIndex;
            menu->selectionIndex=menuFindNextEnabledItem(menu->enabledSelectionMask,1,menu->selectionIndex,0,16);
            goto moved;
        } else if(INPUT(4)) {
            menu->previousSelectionIndex=menu->selectionIndex;
            menu->selectionIndex=menuFindNextEnabledItem(menu->enabledSelectionMask,-1,menu->selectionIndex,0,16);
            goto moved;
        } else if(INPUT(7)) {
            if((menu->pageIndex&1)==1 || menu->pageIndex==10) {
                statusMenuJournalPaging.pageDirection=1; menu->inputState=3;
                animation=A(statusMenuGetJournalListWidgetId()); MOVE(animation,5,statusMenuJournalListHiddenX,statusMenuJournalListY,0);
            } else {
                menu->previousPageIndex=menu->pageIndex;
                menu->pageIndex=menuFindNextEnabledItem(menu->unk4C,1,menu->pageIndex,0,16);
                if(menu->previousPageIndex!=menu->pageIndex) statusMenuPlaySound(0);
            }
        } else if(INPUT(6)) {
            if((menu->pageIndex&1)==0) {
                statusMenuJournalPaging.pageDirection=-1; menu->inputState=3;
                animation=A(statusMenuGetJournalListWidgetId()); MOVE(animation,5,statusMenuJournalListHiddenX,statusMenuJournalListY,0);
            } else {
                menu->previousPageIndex=menu->pageIndex;
                menu->pageIndex=menuFindNextEnabledItem(menu->unk4C,-1,menu->pageIndex,0,16);
                if(menu->previousPageIndex!=menu->pageIndex) statusMenuPlaySound(0);
            }
        } else if(INPUT(2)) {
            if(statusMenuIsJournalEntryUnlocked(menu->pageIndex,menu->selectionIndex,statusMenuGetJournalRowCount())!=0) { statusMenuPlaySound(2); return 1; }
            statusMenuPlaySound(3);
        } else if(INPUT(1)) return -1;
        break;
    }
    goto done;
moved:
    statusMenuPlaySound(0);
done:
    return 0;
}

void statusMenuInitJournalListSelection(void)
{
    u32 rowMask,columnMask;
    Menu *menu=M;
    switch(statusMenuGetJournalKind()) {
    case 0: rowMask=0x3F; columnMask=0xF; break;
    case 1: rowMask=0xFF; columnMask=0x7FF; break;
    }
    menu->enabledSelectionMask=rowMask; menu->unk4C=columnMask;
    statusMenuSetControlFlags(menu,1,0,0,0,1);
    menu->inputState=6; menu->selectionIndex=0; menu->pageIndex=0;
}

void statusMenuResetJournalListWidgetPositions(void)
{
    Animation *animation;
    animation=A(statusMenuGetJournalHeaderWidgetId()); BOTH(animation,statusMenuJournalListVisibleX,statusMenuJournalListHeaderY);
    animation=A(statusMenuGetJournalListWidgetId()); BOTH(animation,statusMenuJournalListHiddenX,statusMenuJournalListY);
    animation=A(103); BOTH(animation,statusMenuJournalListCursorX,statusMenuJournalListCursorYWithPadding[0]);
}

/* [V] Distinct scalars retain both original families' repeated values
 * and the complete eighty-byte assigned pool, including its zero tail. */
__declspec(section ".sdata2") const f32 statusMenuCrewOverviewHeaderDepth=-7990.0f;
__declspec(section ".sdata2") const f32 statusMenuCrewOverviewGridHiddenX=-496.0f;
__declspec(section ".sdata2") const f32 statusMenuCrewOverviewGridY=124.0f;
__declspec(section ".sdata2") const f32 statusMenuCrewOverviewGridVisibleX=0.0f;
__declspec(section ".sdata2") const f32 statusMenuCrewOverviewHeaderHiddenX=-348.0f;
__declspec(section ".sdata2") const f32 statusMenuCrewOverviewHeaderY=61.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalListHeaderDepth=-5290.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalListVisibleX=-8.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalListY=123.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalListLeftArrowOffsetX=18.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalListArrowOffsetY=89.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalListArrowDepth=-3790.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalListArrowBrightness=1.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalListRightArrowOffsetX=522.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalListHiddenX=-648.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalListHeaderHiddenX=-348.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalListHeaderY=61.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalListCursorX=48.0f;
__declspec(section ".sdata2") const f32 statusMenuJournalListCursorYWithPadding[2]={131.0f,0.0f};
