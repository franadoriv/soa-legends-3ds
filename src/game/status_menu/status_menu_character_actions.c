#include "game/status_menu/status_menu_character_actions.h"
#include "game/graphics/text_font.h"
#include "game/system/game_state.h"
typedef statusMenuBasicWidgetWork Work;
typedef statusMenuBasicSpriteLayout Init;
typedef statusMenuDetailLabelConfig Label;
typedef statusMenuPartyMemberConfig PersonState;
typedef statusMenuSelectionStateView Menu;
typedef statusMenuContextView Context;
typedef statusMenuAnimationStorage Animation;
typedef menuPanelSpriteImage Sprite;

extern Context lbl_80306F88;
extern Menu lbl_80307638[17];
extern UnkTask *lbl_8034710C;
extern s32 lbl_80347110,lbl_803475D8;
extern void *lbl_80347154,*lbl_803470F0,*lbl_803470E8,*lbl_803470F4;
extern Sprite *lbl_802E8F74[];
extern const u8 lbl_802E8F60[][9];
extern const u8 *lbl_802E8FD0[];
extern Sprite *spriteImageArchiveGetImage(void *,s32);
extern void statusMenuUpdateWidgetAnimation(Animation *),menuAnimUpdateEdgePoints(Animation *),widgetFreeBuffers(Work *),statusMenuDrawWidgetFrame(Work *);
extern void initAllocSpriteGroupArrays(Init *,s32,s32,s32);
extern Sprite *spriteSetSlotInGroup(Init *,s8,Sprite *,s16,s16,s8);
extern void spriteDrawImageQuadsWithStateDefaultTexture(Sprite *,f32,f32,f32,f32,s32,s32,s32),spriteDrawImageTilesWithSharedTexture(Sprite *,f32,f32,f32,f32,s32,s32);
extern void mapEnqueueDrawRequest(Sprite *,s32,f32,f32,f32);
extern const u8 *statusMenuGetPlayerRankLabel(void),*statusMenuGetCompanionName(void),*statusMenuGetCrewDefinition(s8),*statusMenuGetCrewRoleLabel(s32);
extern s32 statusMenuGetCrewRole(s8),statusMenuIsCrewActive(s32),statusMenuGetNextAbilityUpgradeRow(void),statusMenuGetAbilityUpgradeCost(void),fn_80193F78(void);
extern s32 statusMenuHasActiveWidgetAnimation(void),inputGetButtonPressWithRepeat(void *,s32),menuFindNextEnabledItem(u32,s32,s32,s32,s32);
extern void statusMenuFinishWidgetAnimations(void),statusMenuSetCurrentMenu(s32),statusMenuPlaySound(s32),statusMenuSetStatPanelCharacter(s32),statusMenuFinishAnimationsAndHideWidgets(void);
extern s32 actorHasAnyLearnedSkill(s32),statusMenuGetCharacterActionMask(s32);
extern void statusMenuSetControlFlags(Menu *,s32,s32,s32,s32,s32);
extern void statusMenuInitDisplayList(void *,s32,s32,s32,s32),statusMenuRefreshCharacterPanelConfig(void *,s32,s32,s32,s32);
extern void statusMenuSetWidgetTargetPosition(Animation *,f32,f32),statusMenuSetWidgetPosition(Animation *,f32,f32);
extern void menuAnimSetMoveTarget(Animation *,u16,s32,f32,f32),animSetStateAndDelay(Animation *,u16,u16);
extern void animationFinishImmediately(Animation *),menuAnimSetExpanded(Animation *);
extern void personTintSprite(s32,Sprite *);

#define C lbl_80306F88
#define S lbl_80307638
#define M (*(Menu **)lbl_8034710C->unk24)
#define W(index) ((Work *)C.widgetTasks[index]->unk24)
#define A(index) (&W(index)->motion.animation)
#define X(work) ((work)->motion.position.x)
#define Y(work) ((work)->motion.position.y)
#define ALPHA(work) ((work)->motion.position.opacity)
#define INPUT(code) inputGetButtonPressWithRepeat(lbl_80347154,code)
#define RESTORE_DRAW() do { textPopColor(1); textSetPriority(savedTextPriority); } while(0)
#define TEXT(dx,dy,p) do { const u8 *textValue=(const u8 *)(p); textQueueString((s16)(dx),(s16)(dy),textValue); } while(0)
#define FORMAT(dx,dy,p,n) textPrintf((s16)(dx),(s16)(dy),p,n)
#define INIT_BASE(state,depth,alpha,sx,sy) do { \
    (state)->priority=(depth); (state)->angle=0.0f; (state)->unk10=(sx); (state)->unk14=(alpha); \
    (state)->scale=(sy); (state)->scaleOffset=0.0f; (state)->blendMode=0; (state)->drawFlags=0; \
} while(0)
#define RECORD(state,field,slot,handle,id,positions,px,py) do { \
    (state)->field[slot]=spriteImageArchiveGetImage(handle,id); \
    (state)->positions[slot].x=px; (state)->positions[slot].y=py; \
} while(0)
#pragma dont_inline on

/* NON_MATCHING: statusMenuDetailLabelTask - Drawing work and vertical coordinate retain swapped saved registers. */
void statusMenuDetailLabelTask(UnkTask *task)
{
    s32 x,y,kind; f32 savedTextPriority;
    Work *work=task->unk24;
    Animation *animation=&work->motion.animation;
    Label *state=work->config;
    if(lbl_803475D8!=0) task->unk19[0]=255;
    switch(task->unk19[0]) {
    case 0: case 254: task->unk19[0]=1;
    case 1:
        statusMenuUpdateWidgetAnimation(animation); menuAnimUpdateEdgePoints(animation);
        if(((Work *)task->unk24)->visible==1) {
            statusMenuDrawWidgetFrame(task->unk24);
            kind=state->labelKind;
            switch(kind) {
            case 0: statusMenuDrawTextCountLabel(task->unk24); break;
            case 1: statusMenuDrawCrewLabel(task->unk24); break;
            case 2: statusMenuDrawCompanionLabel(task->unk24); break;
            case 3:
                work=task->unk24; x=(s32)X(work); y=(s32)Y(work); savedTextPriority=textGetPriority();
                textSetPriority(10.0f+work->sprites.priority); textPushColor(); textSetColor(0xFF201008);
                TEXT(x+16,y+17,statusMenuGetPlayerRankLabel()); RESTORE_DRAW(); break;
            }
        }
        break;
    case 100: task->unk19[0]=255; break;
    case 255: widgetFreeBuffers(task->unk24); task->unk18|=0x40; break;
    }
}
void statusMenuDrawCompanionLabel(Work *work)
{
    s32 y,x; f32 savedTextPriority,opacity; Sprite *record;
    x=(s32)X(work); y=(s32)Y(work); opacity=ALPHA(work); savedTextPriority=textGetPriority();
    textSetPriority(10.0f+work->sprites.priority); textPushColor(); textSetColor(0xFF201008);
    record=spriteImageArchiveGetImage(lbl_803470F0,29);
    x=(s16)x; y=(s16)y; record->x=(f32)(x+16); record->y=(f32)(y-2);
    spriteDrawImageQuadsWithStateDefaultTexture(record,20.0f+work->sprites.priority,0.0f,opacity,1.0f,0,0,1);
    TEXT(x+84,y+6,statusMenuGetCompanionName()); RESTORE_DRAW();
}
void statusMenuDrawCrewLabel(Work *work)
{
    register s32 y; s32 x; Label *state=work->config;
    f32 savedTextPriority,opacity; Sprite *record;
    x=(s32)X(work); y=(s32)Y(work); opacity=ALPHA(work); savedTextPriority=textGetPriority();
    textSetPriority(10.0f+work->sprites.priority); textPushColor(); textSetColor(0xFF201008);
    if(state->crewIndex!=-1) {
        x=(s16)x; y=(s16)y; record=lbl_802E8F74[state->crewIndex];
        record->x=(f32)(x+16); record->y=(f32)(y-2);
        spriteDrawImageTilesWithSharedTexture(record,20.0f+work->sprites.priority,0.0f,opacity,1.0f,0,0);
        TEXT(x+96,y+30,statusMenuGetCrewDefinition((s8)state->crewIndex));
        TEXT(x+84,y+=6,statusMenuGetCrewRoleLabel(statusMenuGetCrewRole((s8)state->crewIndex)));
        TEXT(x+192,y,lbl_802E8F60[statusMenuIsCrewActive(state->crewIndex)]);
    }
    RESTORE_DRAW();
}
const char statusMenuTextCountFormat[4]="%2d";
/* NON_MATCHING: statusMenuDrawTextCountLabel - 10.1f pool reference remains after register reuse fix; an external-symbol trial shifts later literals. */
void statusMenuDrawTextCountLabel(Work *work)
{
    s32 left,right,top,x,y; Label *state; Menu *menu; f32 savedTextPriority;
    menu=M; state=work->config; x=(s32)X(work); y=(s32)Y(work); savedTextPriority=textGetPriority();
    textSetPriority(10.1f+(10.0f+work->sprites.priority)); textPushColor(); textSetColor(0xFF201008);
    left=x+24; top=y+6; right=x+272;
    TEXT(left,top,state->primaryText); FORMAT(right,top,statusMenuTextCountFormat,state->primaryValue);
    if(state->labelSelector==0 && menu->selectionIndex==statusMenuGetNextAbilityUpgradeRow()) {
        state->secondaryValue=statusMenuGetAbilityUpgradeCost();
        TEXT(left,top+24,state->secondaryText); FORMAT(right,top+24,statusMenuTextCountFormat,state->secondaryValue);
    }
    RESTORE_DRAW();
}
void statusMenuInitDetailLabelSprites(Init *state,s32 kind)
{
    switch(kind) {
    case 0: statusMenuInitTextCountLabelSprites(state); break; case 1: statusMenuInitCrewLabelSprites(state); break;
    case 2: statusMenuInitCompanionLabelSprites(state); break; case 3: statusMenuInitRankLabelSprites(state); break;
    }
}
void statusMenuInitRankLabelSprites(Init *state)
{
    INIT_BASE(state,-6340.0f,0.0f,1.0f,1.0f); initAllocSpriteGroupArrays(state,1,1,1);
    RECORD(state,group0Images,0,lbl_803470F0,10,group0Positions,0.0f,0.0f);
    RECORD(state,group1Images,0,lbl_803470E8,2,group1Positions,0.0f,0.0f);
    RECORD(state,group2Images,0,lbl_803470F4,58,group2Positions,12.0f,42.0f);
    state->anchorImage=spriteImageArchiveGetImage(lbl_803470F0,4);
}
void statusMenuInitCompanionLabelSprites(Init *state)
{
    INIT_BASE(state,-6190.0f,0.0f,1.0f,1.0f); initAllocSpriteGroupArrays(state,1,1,1);
    RECORD(state,group0Images,0,lbl_803470F0,7,group0Positions,0.0f,0.0f);
    RECORD(state,group1Images,0,lbl_803470E8,1,group1Positions,0.0f,0.0f);
    RECORD(state,group2Images,0,lbl_803470F4,0,group2Positions,85.0f,29.0f);
    state->anchorImage=spriteImageArchiveGetImage(lbl_803470F0,1);
}
void statusMenuInitCrewLabelSprites(Init *state)
{
    INIT_BASE(state,-6190.0f,0.0f,1.0f,1.0f); initAllocSpriteGroupArrays(state,1,1,1);
    RECORD(state,group0Images,0,lbl_803470F0,7,group0Positions,0.0f,0.0f);
    RECORD(state,group1Images,0,lbl_803470E8,1,group1Positions,0.0f,0.0f);
    RECORD(state,group2Images,0,lbl_803470F4,0,group2Positions,85.0f,29.0f); state->anchorImage=0;
}
void statusMenuInitTextCountLabelSprites(Init *state)
{
    INIT_BASE(state,-6190.0f,0.0f,1.0f,1.0f); initAllocSpriteGroupArrays(state,1,1,1);
    spriteSetSlotInGroup(state,0,spriteImageArchiveGetImage(lbl_803470F4,54),16,31,2);
    RECORD(state,group1Images,0,lbl_803470E8,2,group1Positions,0.0f,0.0f);
    RECORD(state,group0Images,0,lbl_803470F0,10,group0Positions,0.0f,0.0f);
    state->anchorImage=spriteImageArchiveGetImage(lbl_803470F0,1);
}
/* NON_MATCHING: statusMenuInitPartyMemberSprites - signed row conversion still uses the shared double-bias pool instead of lbl_8034AD00 after three relocation trials. */
void statusMenuInitPartyMemberSprites(Init *state,s32 characterId,s32 partySlot,f32 alpha)
{
    Sprite *record; f32 depth,partyRow; s32 selectedCharacterId;
    selectedCharacterId=(s8)characterId; partyRow=(f32)(s8)partySlot; depth=-7990.0f+partyRow*150.0f;
    state->priority=depth; state->angle=lbl_8034ACE0;
    state->unk10=lbl_8034ACE4; state->unk14=alpha;
    state->scale=lbl_8034ACE8; state->scaleOffset=lbl_8034ACE0;
    state->blendMode=0; state->drawFlags=0; initAllocSpriteGroupArrays(state,2,1,1);
    RECORD(state,group0Images,0,lbl_803470F0,7,group0Positions,lbl_8034ACE0,lbl_8034ACE0);
    switch(selectedCharacterId) {
    case 0: record=spriteImageArchiveGetImage(lbl_803470F0,11); break;
    case 1: record=spriteImageArchiveGetImage(lbl_803470F0,12); break;
    case 2: record=spriteImageArchiveGetImage(lbl_803470F0,13); break;
    case 3: record=spriteImageArchiveGetImage(lbl_803470F0,14); break;
    case 4: record=spriteImageArchiveGetImage(lbl_803470F0,15); break;
    case 5: record=spriteImageArchiveGetImage(lbl_803470F0,16); break;
    default: record=spriteImageArchiveGetImage(lbl_803470F0,11); break;
    }
    state->group0Images[1]=record; state->group0Positions[1].x=lbl_8034ACEC; state->group0Positions[1].y=lbl_8034ACF0;
    RECORD(state,group1Images,0,lbl_803470E8,1,group1Positions,lbl_8034ACE0,lbl_8034ACE0);
    RECORD(state,group2Images,0,lbl_803470F4,0,group2Positions,lbl_8034ACF4,lbl_8034ACF8);
    state->anchorImage=spriteImageArchiveGetImage(lbl_803470F0,1);
}
void statusMenuPartyMemberTask(UnkTask *task)
{
    Work *work=task->unk24; Animation *animation=&work->motion.animation;
    switch(task->unk19[0]) {
    case 0: case 254: task->unk19[0]=1;
    case 1:
        if(lbl_803475D8!=0) { task->unk19[0]=255; break; }
        statusMenuUpdateWidgetAnimation(animation); menuAnimUpdateEdgePoints(animation);
        if(((Work *)task->unk24)->visible==1) { statusMenuDrawPartyMemberStatus(task->unk24); statusMenuDrawWidgetFrame(task->unk24); }
        break;
    case 100: task->unk19[0]=255; break;
    case 255: widgetFreeBuffers(work); task->unk18|=0x40; break;
    }
}
const char statusMenuLevelLabel[4]="Lv",statusMenuLevelMpFormat[4]="%2d",statusMenuHpLabel[8]="Hp    /",statusMenuHpFormat[4]="%4d",statusMenuMpLabel[8]="Mp  /";
/* NON_MATCHING: statusMenuDrawPartyMemberStatus - retained status-label coordinates, field loads and short constant placement differ */
void statusMenuDrawPartyMemberStatus(Work *work)
{
    PersonState *state=work->config; s32 x,y,left,labelX,valueX,top,bottom; f32 savedTextPriority;
    statusMenuPartyCharacterView *person=(statusMenuPartyCharacterView *)(&gameState.characters[state->characterId]);
    state->character=person; state->level=person->level;
    state->currentHp=person->currentHp; state->maxHp=person->maxHp;
    state->currentMp=person->currentMp; state->maxMp=person->maxMp;
    x=(s32)X(work); y=(s32)Y(work); savedTextPriority=textGetPriority(); textPushColor(); textSetColor(0xFF201008);
    textSetPriority(10.0f+work->sprites.priority); x=(s16)x; y=(s16)y;
    left=x+86; top=y+6; labelX=x+224; valueX=x+248; bottom=y+30;
    TEXT(left,top,state->character); TEXT(labelX,top,statusMenuLevelLabel); FORMAT(valueX,top,statusMenuLevelMpFormat,state->level);
    TEXT(left,bottom,statusMenuHpLabel); FORMAT(x+110,bottom,statusMenuHpFormat,state->currentHp);
    FORMAT(x+172,bottom,statusMenuHpFormat,state->maxHp); TEXT(labelX,bottom,statusMenuMpLabel);
    FORMAT(valueX,bottom,statusMenuLevelMpFormat,state->currentMp); FORMAT(x+284,bottom,statusMenuLevelMpFormat,state->maxMp); RESTORE_DRAW();
}
void statusMenuInitPartyMemberConfig(PersonState *state,s32 characterId,f32 depth)
{
    statusMenuPartyCharacterView *person=(statusMenuPartyCharacterView *)(&gameState.characters[(s8)characterId]);
    state->unk0=depth; state->characterId=characterId; state->character=person;
    state->level=person->level; state->currentHp=person->currentHp; state->maxHp=person->maxHp;
    state->currentMp=person->currentMp; state->maxMp=person->maxMp;
}
void statusMenuInitActionLabelConfig(statusMenuActionLabelConfig *state,s32 selector,s32 index,f32 value)
{ state->unk0=selector; state->labelIndex=index; state->unk4=value; }
void statusMenuActionLabelTask(UnkTask *task)
{
    Work *work=task->unk24; Animation *animation=&work->motion.animation;
    if(lbl_803475D8!=0) task->unk19[0]=255;
    switch(task->unk19[0]) {
    case 0: case 254: task->unk19[0]=1;
    case 1:
        statusMenuUpdateWidgetAnimation(animation); menuAnimUpdateEdgePoints(animation);
        if(((Work *)task->unk24)->visible==1) { statusMenuDrawWidgetFrame(task->unk24); statusMenuDrawActionLabel(task->unk24); }
        break;
    case 100: task->unk19[0]=255; break;
    case 255: widgetFreeBuffers(task->unk24); task->unk18|=0x40; break;
    }
}

/* NON_MATCHING: statusMenuInitActionLabelSprites - paired background predicates and switch-case address scheduling differ */
void statusMenuInitActionLabelSprites(Init *state,s32 kind,f32 alpha)
{
    Sprite *record; s32 labelIndex=(s8)kind;
    INIT_BASE(state,-7090.0f+150.0f*(f32)(s8)kind,alpha,0.7f,1.0f); initAllocSpriteGroupArrays(state,2,1,1);
    if(labelIndex==10 || labelIndex==11) state->group0Images[0]=spriteImageArchiveGetImage(lbl_803470F0,9);
    else if(labelIndex==12 || labelIndex==13) state->group0Images[0]=spriteImageArchiveGetImage(lbl_803470F0,101);
    else if(labelIndex==14 || labelIndex==15) state->group0Images[0]=spriteImageArchiveGetImage(lbl_803470F0,101);
    else if(labelIndex==16 || labelIndex==17) state->group0Images[0]=spriteImageArchiveGetImage(lbl_803470F0,101);
    else if(labelIndex==18 || labelIndex==19) state->group0Images[0]=spriteImageArchiveGetImage(lbl_803470F0,9);
    else state->group0Images[0]=spriteImageArchiveGetImage(lbl_803470F0,6);
    state->group0Positions[0].x=0.0f; state->group0Positions[0].y=0.0f;
    switch((s8)kind) {
    case 0: record=spriteImageArchiveGetImage(lbl_803470F0,21); break;
    case 1: record=spriteImageArchiveGetImage(lbl_803470F0,24); break;
    case 2: record=spriteImageArchiveGetImage(lbl_803470F0,23); break;
    case 3: record=spriteImageArchiveGetImage(lbl_803470F0,20); break;
    case 4: record=spriteImageArchiveGetImage(lbl_803470F0,20); break;
    case 5: record=spriteImageArchiveGetImage(lbl_803470F0,29); break;
    case 6: record=spriteImageArchiveGetImage(lbl_803470F0,22); break;
    case 7: record=spriteImageArchiveGetImage(lbl_803470F0,26); break;
    case 8: record=spriteImageArchiveGetImage(lbl_803470F0,25); break;
    case 9: record=spriteImageArchiveGetImage(lbl_803470F0,19); break;
    case 10: record=spriteImageArchiveGetImage(lbl_803470F0,17); break;
    case 11: record=spriteImageArchiveGetImage(lbl_803470F0,18); break;
    case 12: record=spriteImageArchiveGetImage(lbl_803470F0,27); break;
    case 13: record=spriteImageArchiveGetImage(lbl_803470F0,28); break;
    case 14: record=spriteImageArchiveGetImage(lbl_803470F0,110); break;
    case 15: record=spriteImageArchiveGetImage(lbl_803470F0,111); break;
    case 16: record=spriteImageArchiveGetImage(lbl_803470F0,102); break;
    case 17: record=spriteImageArchiveGetImage(lbl_803470F0,103); break;
    case 18: case 19: record=spriteImageArchiveGetImage(lbl_803470F0,72); break;
    default: record=spriteImageArchiveGetImage(lbl_803470F0,21); break;
    }
    state->group0Images[1]=record; state->group0Positions[1].x=24.0f; state->group0Positions[1].y=-2.0f;
    RECORD(state,group1Images,0,lbl_803470E8,1,group1Positions,0.0f,0.0f);
    RECORD(state,group2Images,0,lbl_803470F4,1,group2Positions,100.0f,13.0f);
    state->anchorImage=spriteImageArchiveGetImage(lbl_803470F0,1);
}
/* NON_MATCHING: statusMenuDrawActionLabel - label index and displacement temporaries use different registers */
void statusMenuDrawActionLabel(Work *work)
{
    s32 x=(s32)X(work),y=(s32)Y(work),dx,dy;
    statusMenuActionLabelConfig *state=work->config; const u8 *text;
    f32 savedTextPriority=textGetPriority(); textPushColor(); textSetColor(0xFF201008);
    textSetPriority(10.0f+work->sprites.priority);
    text=lbl_802E8FD0[state->labelIndex];
    dy=17;
    if(state->labelIndex==14 || state->labelIndex==15) dx=90;
    else if(state->labelIndex==18) dx=108;
    else dx=116;
    TEXT(x+dx,y+dy,text); RESTORE_DRAW();
}

#define ENTER_SUBMENU() do { \
    switch(menu->selectionIndex) { \
    case 0: nextMenu=7; kind=0; listBank=0; break; \
    case 1: nextMenu=5; kind=1; listBank=1; break; \
    case 2: nextMenu=10; kind=2; listBank=3; break; \
    case 3: nextMenu=8; kind=3; listBank=2; break; \
    } \
    characterId=gameState.party[S[1].selectionIndex]; \
    for(i=0;i<7;i++) { \
        state=W(51+listBank*7+i)->config; \
        switch(kind) { \
        case 0: case 1: statusMenuInitDisplayList(state,characterId,(s8)(i-1),(s8)kind,0); break; \
        case 2: case 3: statusMenuInitDisplayList(state,characterId,(s8)(i-1),(s8)kind,0); break; \
        } \
    } \
    lbl_80347110=nextMenu; C.menuPhases[nextMenu]=0; statusMenuSetCurrentMenu(nextMenu); \
} while(0)

/* NON_MATCHING: statusMenuUpdateCharacterActions - menu-state switch, child-bank setup and category temporaries retain different scheduling */
s32 statusMenuUpdateCharacterActions(void)
{
    Menu *menu=M; s32 result,nextMenu,kind,listBank,characterId,i; void *state;
    switch(C.menuPhases[3]) {
    case 0:
        statusMenuInitCharacterActionSelection(); statusMenuShowCharacterActionWidgets(); statusMenuResetCharacterActionPositions(); statusMenuAnimateCharacterActionEntry();
        statusMenuSetStatPanelCharacter(gameState.party[S[1].selectionIndex]);
        statusMenuSetCharacterActionTintedImage(gameState.party[S[1].selectionIndex],(s8)S[1].selectionIndex);
        C.menuPhases[3]=2; break;
    case 2:
        if(statusMenuHasActiveWidgetAnimation()==0) C.menuPhases[3]=3;
        else if(INPUT(2)!=0 || INPUT(1)!=0) { statusMenuFinishWidgetAnimations(); C.menuPhases[3]=3; }
        break;
    case 3:
        result=statusMenuHandleCharacterActionInput(); statusMenuDrawCharacterActionArrows();
        switch(result) { case -1: C.menuPhases[3]=24; break; case 0: break; case 1: C.menuPhases[3]=12; break; }
        break;
    case 12: statusMenuAnimateCharacterActionConfirm(); C.menuPhases[3]=18; break;
    case 18:
        if(statusMenuHasActiveWidgetAnimation()==0) { ENTER_SUBMENU(); }
        else if(INPUT(2)!=0 || INPUT(1)!=0) { statusMenuFinishWidgetAnimations(); ENTER_SUBMENU(); }
        break;
    case 24: statusMenuAnimateCharacterActionCancel(); C.menuPhases[3]=19; break;
    case 19:
        if(statusMenuHasActiveWidgetAnimation()==0) { C.menuPhases[1]=0; lbl_80347110=1; statusMenuSetCurrentMenu(1); }
        else if(INPUT(2)!=0 || INPUT(1)!=0) { statusMenuFinishWidgetAnimations(); C.menuPhases[1]=0; lbl_80347110=1; statusMenuSetCurrentMenu(1); }
        break;
    case 1: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11:
    case 13: case 14: case 15: case 16: case 17: case 20: case 21: case 22: case 23: break;
    }
    return 0;
}
#define DRAW_ARROW(id,dx,alpha) do { \
    record=spriteImageArchiveGetImage(lbl_803470F0,id); \
    record->x=(dx)+position->x; \
    record->y=-16.0f+position->y; \
    mapEnqueueDrawRequest(record,0,-5850.0f,1.0f,alpha); \
} while(0)
/* NON_MATCHING: statusMenuDrawCharacterActionArrows - animation position pointers and arrow coordinates retain different register lifetimes */
void statusMenuDrawCharacterActionArrows(void)
{
    Menu *menu=M; statusMenuBasicPositionView *position; Sprite *record;
    if(C.partyCount>1) {
        position=&W(S[1].selectionIndex)->motion.position;
        DRAW_ARROW(69,24.0f,C.partyArrowAlpha); DRAW_ARROW(70,272.0f,C.partyArrowAlpha);
    }
    switch(menu->pageIndex) { case 0: position=&W(35)->motion.position; break; case 1: position=&W(39)->motion.position; break; case 2: position=&W(44)->motion.position; break; }
    DRAW_ARROW(98,24.0f,C.detailArrowAlpha); DRAW_ARROW(99,272.0f,C.detailArrowAlpha);
}
#define CHANGE_BANK(base,count,last,sx,command) do { UnkTask **cursor=C.widgetTasks+base; \
    for(i=0;i<count;i++,cursor++) { \
        animation=&((Work *)(*cursor)->unk24)->motion.animation; animationFinishImmediately(animation); \
        if(i==last) menuAnimSetMoveTarget(animation,6,-1,sx,381.0f); \
        else menuAnimSetMoveTarget(animation,6,-1,sx,(f32)(61+i*64)); \
        animSetStateAndDelay(animation,command,0); \
    } \
} while(0)
#define CHANGE_REGULAR(base,count,sx,command) do { UnkTask **cursor=C.widgetTasks+base; \
    for(i=0;i<count;i++,cursor++) { \
        animation=&((Work *)(*cursor)->unk24)->motion.animation; animationFinishImmediately(animation); \
        menuAnimSetMoveTarget(animation,6,-1,sx,(f32)(61+i*64)); animSetStateAndDelay(animation,command,0); \
    } \
} while(0)
#define EXTRA_BANK(sx,command) do { \
    if(gameState.party[menu->secondaryIndex]==0 && fn_80193F78()!=0) { \
        animation=A(50); menuAnimSetMoveTarget(animation,6,-1,sx,317.0f); animSetStateAndDelay(animation,command,0); \
    } \
} while(0)
/* NON_MATCHING: statusMenuHandleCharacterActionInput - navigation branches and page-bank walkers retain different local allocation */
s32 statusMenuHandleCharacterActionInput(void)
{
    Menu *menu=M; Animation *animation; s32 i;
    if(menu->inputState==6) { statusMenuUpdateCharacterActionSwitch(); return 0; }
    if(INPUT(5)!=0) {
        menu->previousSelectionIndex=menu->selectionIndex; menu->selectionIndex=menuFindNextEnabledItem(menu->enabledSelectionMask,1,menu->selectionIndex,0,7); goto selection;
    } else if(INPUT(4)!=0) {
        menu->previousSelectionIndex=menu->selectionIndex; menu->selectionIndex=menuFindNextEnabledItem(menu->enabledSelectionMask,-1,menu->selectionIndex,0,7); goto selection;
    } else if(INPUT(7)!=0) {
        menu->previousPageIndex=menu->pageIndex; menu->pageIndex=menuFindNextEnabledItem(menu->unk4C,1,menu->pageIndex,0,7); goto page;
    } else if(INPUT(6)!=0) {
        menu->previousPageIndex=menu->pageIndex; menu->pageIndex=menuFindNextEnabledItem(menu->unk4C,-1,menu->pageIndex,0,7); goto page;
    } else if(INPUT(2)!=0) { statusMenuPlaySound(2); return 1; }
    else if(INPUT(1)!=0) { statusMenuPlaySound(5); return -1; }
    else if(INPUT(17)!=0) {
        menu->previousSecondaryIndex=menu->secondaryIndex; menu->secondaryIndex=menuFindNextEnabledItem(menu->enabledSecondaryMask,-1,menu->secondaryIndex,0,7); menu->inputState=6;
    } else if(INPUT(16)!=0) {
        menu->previousSecondaryIndex=menu->secondaryIndex; menu->secondaryIndex=menuFindNextEnabledItem(menu->enabledSecondaryMask,1,menu->secondaryIndex,0,7); menu->inputState=6;
    }
    return 0;
selection:
    animSetStateAndDelay(A(31+menu->selectionIndex),21,0); statusMenuPlaySound(4);
    animSetStateAndDelay(A(31+menu->previousSelectionIndex),20,0); statusMenuPlaySound(-1); return 0;
page:
    switch(menu->pageIndex) {
    case 0: CHANGE_BANK(35,4,3,328.0f,5); EXTRA_BANK(328.0f,5); break;
    case 1: CHANGE_BANK(39,5,4,328.0f,5); break;
    case 2: CHANGE_REGULAR(44,6,328.0f,5); break;
    }
    switch(menu->previousPageIndex) {
    case 0: CHANGE_BANK(35,4,3,668.0f,10); EXTRA_BANK(668.0f,10); break;
    case 1: CHANGE_BANK(39,5,4,668.0f,10); break;
    case 2: CHANGE_REGULAR(44,6,668.0f,10); break;
    }
    statusMenuPlaySound(4); return 0;
}
void statusMenuUpdateCharacterActionSwitch(void)
{
    Menu *menu=M;
    switch(menu->transitionState) {
    case 0: statusMenuSlideCharacterActionSwitch((s8)menu->pageIndex,1); menu->transitionState++; break;
    case 1:
        if(statusMenuHasActiveWidgetAnimation()==0) { statusMenuRefreshCharacterActionPanels(); menu->transitionState++; }
        else if(INPUT(17)!=0 || INPUT(16)!=0) { statusMenuFinishWidgetAnimations(); statusMenuRefreshCharacterActionPanels(); menu->transitionState++; }
        break;
    case 2: statusMenuSlideCharacterActionSwitch((s8)menu->pageIndex,0); menu->transitionState++; break;
    case 3:
        if(statusMenuHasActiveWidgetAnimation()==0) menu->transitionState++;
        else if(INPUT(17)!=0 || INPUT(16)!=0) { statusMenuFinishWidgetAnimations(); menu->transitionState++; }
        break;
    case 4: menu->transitionState=0; menu->inputState=2; break;
    }
}
/* NON_MATCHING: statusMenuRefreshCharacterActionPanels - selected party slot and fifteen-entry category traversal use different registers */
void statusMenuRefreshCharacterActionPanels(void)
{
    Menu *menu=M; s32 characterId,partySlot=menu->secondaryIndex,i; Animation *animation; void *state;
    S[1].selectionIndex=partySlot; characterId=gameState.party[partySlot]; statusMenuSetCharacterActionTintedImage(characterId,(s8)partySlot);
    animation=A(S[1].selectionIndex); statusMenuSetWidgetTargetPosition(animation,-348.0f,61.0f); statusMenuSetWidgetPosition(animation,-348.0f,61.0f); menuAnimSetExpanded(animation);
    for(i=0;i<15;i++) {
        state=W(35+i)->config;
        if(i>=0 && i<4) statusMenuRefreshCharacterPanelConfig(state,characterId,(s8)i,0,1);
        else if(i>=4 && i<9) statusMenuRefreshCharacterPanelConfig(state,characterId,(s8)(i-4),1,1);
        else statusMenuRefreshCharacterPanelConfig(state,characterId,(s8)(i-9),2,1);
    }
}
#define SLIDE_BANK(base,count,last) do { \
    for(i=0;i<count;i++) { \
        animation=A(base+i); animationFinishImmediately(animation); \
        if(i==last) { menuAnimSetMoveTarget(animation,6,command,endX,320.0f+startY); animSetStateAndDelay(animation,15,5); } \
        else { menuAnimSetMoveTarget(animation,6,command,endX,startY+(f32)(i*64)); animSetStateAndDelay(animation,15,(u16)i); } \
    } \
} while(0)
#define SLIDE_REGULAR() do { \
    for(i=0;i<6;i++) { \
        animation=A(44+i); animationFinishImmediately(animation); \
        menuAnimSetMoveTarget(animation,6,command,endX,startY+(f32)(i*64)); animSetStateAndDelay(animation,15,(u16)i); \
    } \
} while(0)
/* NON_MATCHING: statusMenuSlideCharacterActionSwitch - direction setup and panel traversal retain different integer and floating allocation */
void statusMenuSlideCharacterActionSwitch(s32 unusedPage,s32 direction)
{
    Menu *menu=M; Animation *animation;
    s32 partySlot,command,i,previousHasSkills; f32 startX,startY,endX,extraY;
    direction=(s8)direction;
    switch(direction) {
    case 0: partySlot=menu->secondaryIndex; animation=A(partySlot); startX=-8.0f; startY=61.0f; endX=328.0f; extraY=189.0f; command=4; break;
    case 1: partySlot=menu->previousSecondaryIndex; animation=A(partySlot); startX=-348.0f; startY=61.0f; endX=668.0f; extraY=189.0f; command=5; break;
    }
    animationFinishImmediately(animation); menuAnimSetMoveTarget(animation,6,-1,startX,startY); animSetStateAndDelay(animation,15,2);
    switch(menu->pageIndex) {
    case 0:
        SLIDE_BANK(35,4,3);
        if(gameState.party[partySlot]==0 && fn_80193F78()!=0) {
            animation=A(50); menuAnimSetMoveTarget(animation,6,command,endX,256.0f+startY); animSetStateAndDelay(animation,15,4);
        }
        break;
    case 1: SLIDE_BANK(39,5,4); break;
    case 2: SLIDE_REGULAR(); break;
    }
    previousHasSkills=actorHasAnyLearnedSkill(gameState.party[menu->previousSecondaryIndex]);
    if(actorHasAnyLearnedSkill(gameState.party[menu->secondaryIndex])!=previousHasSkills) {
        switch(direction) {
        case 0:
            if(actorHasAnyLearnedSkill(gameState.party[menu->secondaryIndex])==1) {
                animation=A(32); animationFinishImmediately(animation); menuAnimSetMoveTarget(animation,6,-1,startX,extraY); animSetStateAndDelay(animation,15,1); menu->enabledSelectionMask|=2;
            } else {
                if(menu->selectionIndex==1) {
                    menu->selectionIndex=0; menu->previousSelectionIndex=0; animSetStateAndDelay(A(31),21,0); animSetStateAndDelay(A(32),20,0);
                }
                menu->enabledSelectionMask&=~2;
            }
            break;
        case 1:
            if(actorHasAnyLearnedSkill(gameState.party[menu->previousSecondaryIndex])==1) {
                animation=A(32); animationFinishImmediately(animation); menuAnimSetMoveTarget(animation,6,-1,startX,extraY); animSetStateAndDelay(animation,15,1);
            }
            break;
        }
    }
}
/* NON_MATCHING: statusMenuInitCharacterActionSelection - signed party count and mask-loop lowering retain different register use */
void statusMenuInitCharacterActionSelection(void)
{
    Menu *menu=M; s32 i; s8 partyCount; u32 partyMask=0;
    menu->enabledSelectionMask=statusMenuGetCharacterActionMask(gameState.party[S[1].selectionIndex]); menu->unk4C=7;
    menu->secondaryIndex=S[1].selectionIndex; menu->previousSecondaryIndex=S[1].selectionIndex; menu->enabledSecondaryMask=0;
    partyCount=C.partyCount;
    i=0; while(i<partyCount) { partyMask|=1u<<i; i++; }
    menu->enabledSecondaryMask=partyMask; statusMenuSetControlFlags(menu,1,0,0,1,1);
}
#define EXIT_BANK(base,count,last) do { \
    for(i=0;i<count;i++) { \
        animation=A(base+i); \
        if(i==last) { menuAnimSetMoveTarget(animation,6,5,668.0f,381.0f); animSetStateAndDelay(animation,15,6); } \
        else { menuAnimSetMoveTarget(animation,6,5,668.0f,(f32)(61+i*64)); animSetStateAndDelay(animation,15,(u16)(i+1)); } \
    } \
} while(0)
#define EXIT_REGULAR() do { \
    for(i=0;i<6;i++) { \
        animation=A(44+i); menuAnimSetMoveTarget(animation,6,5,668.0f,(f32)(61+i*64)); animSetStateAndDelay(animation,15,(u16)(i+1)); \
    } \
} while(0)
#define EXIT_PANELS() do { \
    switch(menu->pageIndex) { \
    case 0: \
        EXIT_BANK(35,4,3); \
        if(gameState.party[menu->secondaryIndex]==0 && fn_80193F78()!=0) { \
            animation=A(50); menuAnimSetMoveTarget(animation,6,5,668.0f,317.0f); animSetStateAndDelay(animation,15,5); \
        } break; \
    case 1: EXIT_BANK(39,5,4); break; \
    case 2: EXIT_REGULAR(); break; \
    } \
} while(0)
/* NON_MATCHING: statusMenuAnimateCharacterActionConfirm - selection-mask and outgoing panel loop temporaries are scheduled differently */
void statusMenuAnimateCharacterActionConfirm(void)
{
    Menu *menu=M; Animation *animation; s32 i;
    for(i=0;i<4;i++) {
        if((menu->enabledSelectionMask&(1u<<i))!=0) {
            animation=A(31+i);
            if(i==menu->selectionIndex) { menuAnimSetMoveTarget(animation,6,-1,-8.0f,125.0f); animSetStateAndDelay(animation,15,(u16)(i+2)); }
            else { menuAnimSetMoveTarget(animation,6,-1,-348.0f,(f32)(61+(i+1)*64)); animSetStateAndDelay(animation,15,(u16)(i+2)); }
        }
    }
    EXIT_PANELS();
}
/* NON_MATCHING: statusMenuAnimateCharacterActionCancel - outgoing panel macros and integer conversions use earlier literal-pool slots */
void statusMenuAnimateCharacterActionCancel(void)
{
    s32 i; Menu *menu=M; Animation *animation=A(S[1].selectionIndex);
    menuAnimSetMoveTarget(animation,6,4,lbl_8034ADC0,lbl_8034ADC4); animSetStateAndDelay(animation,15,0);
    for(i=0;i<4;i++) {
        if((menu->enabledSelectionMask&(1u<<i))!=0) {
            animation=A(31+i); menuAnimSetMoveTarget(animation,6,-1,lbl_8034ADC0,(f32)(61+(i+1)*64)); animSetStateAndDelay(animation,15,(u16)(i+2));
        }
    }
    EXIT_PANELS();
}
/* NON_MATCHING: statusMenuAnimateCharacterActionEntry - two compiler-generated signed-conversion doubles reference an earlier literal-pool slot */
void statusMenuAnimateCharacterActionEntry(void)
{
    s32 i,base,count,last; Menu *menu=M; Animation *animation=A(S[1].selectionIndex);
    menuAnimSetMoveTarget(animation,6,4,lbl_8034ADC8,lbl_8034ADC4); animSetStateAndDelay(animation,15,0);
    i=0; do {
        if((menu->enabledSelectionMask&(1u<<i))!=0) {
            animation=A(31+i); menuAnimSetMoveTarget(animation,6,-1,lbl_8034ADC8,(f32)(61+(i+1)*64));
            if(menu->selectionIndex==i) animSetStateAndDelay(animation,10,(u16)(i+1));
            else animSetStateAndDelay(animation,15,(u16)(i+2));
        }
    } while(++i<4);
    switch(menu->pageIndex) {
    case 0: base=35; count=4; last=3; break; case 1: base=39; count=5; last=4; break; case 2: base=44; count=6; last=5; break;
    }
    i=0; while(i<count) {
        animation=A(base+i);
        if(last==i) { menuAnimSetMoveTarget(animation,6,4,lbl_8034ADA4,lbl_8034ADA8); animSetStateAndDelay(animation,15,6); }
        else { menuAnimSetMoveTarget(animation,6,4,lbl_8034ADA4,(f32)(61+i*64)); animSetStateAndDelay(animation,15,(u16)(i+1)); }
        i++;
    }
    if(gameState.party[menu->secondaryIndex]==0 && fn_80193F78()!=0 && menu->pageIndex==0) {
        animation=A(50); menuAnimSetMoveTarget(animation,6,4,lbl_8034ADA4,lbl_8034ADAC); animSetStateAndDelay(animation,15,5);
    }
}
#define SET_BOTH(px,py) do { statusMenuSetWidgetTargetPosition(animation,px,py); statusMenuSetWidgetPosition(animation,px,py); } while(0)
/* NON_MATCHING: statusMenuResetCharacterActionPositions - compiler-generated integer-conversion double uses an earlier literal-pool slot */
void statusMenuResetCharacterActionPositions(void)
{
    Animation *animation=A(S[1].selectionIndex); s32 i; f32 px,py;
    SET_BOTH(lbl_8034ADC8,lbl_8034ADC4);
    for(i=0;i<4;i++) { animation=A(31+i); py=(f32)(61+(i+1)*64); SET_BOTH(lbl_8034ADC0,py); }
    for(i=0;i<4;i++) { animation=A(35+i); if(i==3) { px=lbl_8034ADB0; py=lbl_8034ADA8; } else { px=lbl_8034ADB0; py=(f32)(61+i*64); } SET_BOTH(px,py); }
    for(i=0;i<5;i++) { animation=A(39+i); if(i==4) { px=lbl_8034ADB0; py=lbl_8034ADA8; } else { px=lbl_8034ADB0; py=(f32)(61+i*64); } SET_BOTH(px,py); }
    for(i=0;i<6;i++) { animation=A(44+i); py=(f32)(61+i*64); SET_BOTH(lbl_8034ADB0,py); }
    if(fn_80193F78()!=0) { animation=A(50); SET_BOTH(lbl_8034ADB0,lbl_8034ADAC); }
}
/* NON_MATCHING: statusMenuShowCharacterActionWidgets - task visibility traversal and saved pointer bases use different integer registers */
void statusMenuShowCharacterActionWidgets(void)
{
    s32 i;
    statusMenuFinishAnimationsAndHideWidgets(); W(S[1].selectionIndex)->visible=1;
    for(i=0;i<C.partyCount;i++) W(i)->visible=1;
    W(31)->visible=1;
    W(32)->visible=1;
    W(33)->visible=1;
    W(34)->visible=1;
    W(35)->visible=1;
    W(36)->visible=1;
    W(37)->visible=1;
    W(38)->visible=1;
    W(39)->visible=1;
    W(40)->visible=1;
    W(41)->visible=1;
    W(42)->visible=1;
    W(43)->visible=1;
    W(44)->visible=1;
    W(45)->visible=1;
    W(46)->visible=1;
    W(47)->visible=1;
    W(48)->visible=1;
    W(49)->visible=1;
    if(fn_80193F78()!=0) W(50)->visible=1;
}
void statusMenuSetCharacterActionTintedImage(s32 characterId,s32 unusedPartySlot)
{
    Sprite *record; s32 selectedCharacterId=(s8)characterId; UnkTask *task=C.widgetTasks[39];
    switch(selectedCharacterId) {
    case 0: record=spriteImageArchiveGetImage(lbl_803470F0,43); break;
    case 1: record=spriteImageArchiveGetImage(lbl_803470F0,44); break;
    case 2: record=spriteImageArchiveGetImage(lbl_803470F0,45); break;
    case 3: record=spriteImageArchiveGetImage(lbl_803470F0,46); break;
    case 4: record=spriteImageArchiveGetImage(lbl_803470F0,47); break;
    case 5: record=spriteImageArchiveGetImage(lbl_803470F0,48); break;
    default: record=spriteImageArchiveGetImage(lbl_803470F0,43); break;
    }
    personTintSprite(characterId,record); ((Work *)task->unk24)->sprites.group0Images[1]=record;
}

__declspec(section ".data") u32 gap_05_802E90D4_data=0;

/* [V] Required short labels owned by the external menu-parameter chains. */
const char statusMenuSuperMoveActionLabel[12]="Super Move";
const char statusMenuEquipmentActionLabel[12]="Equipment";
const char statusMenuRenameActionLabel[12]="\x96\xBC\x91\x4F\x82\xCC\x95\xCF\x8D\x58";
const char statusMenuChangeCrewActionLabel[12]="Change Crew";
const char statusMenuWantedListActionLabel[12]="Wanted List";
const char statusMenuNextPageActionLabel[12]="Next Page";
const char statusMenuPreviousPageActionLabel[12]="Prev. Page";
const char statusMenuReadJournalActionLabel[16]="Read Journal";
const char statusMenuDiscoveriesActionLabel[12]="Discoveries";
const char statusMenuSocketOneActionLabel[12]="Socket 1";
const char statusMenuSocketTwoActionLabel[12]="Socket 2";
const char statusMenuDispatchActionLabel[12]="Dispatch";
const char statusMenuLearnSuperMoveActionLabel[16]="Learn S.Move";
const char statusMenuItemsActionLabel[8]="Items",statusMenuMagicActionLabel[8]="Magic",statusMenuJournalActionLabel[8]="Journal",statusMenuOptionsActionLabel[8]="Options",statusMenuReturnActionLabel[8]="Return",statusMenuCancelActionLabel[8]="Cancel";
