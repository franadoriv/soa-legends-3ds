#include "game/save/save_menu_widgets.h"
#include "game/memory.h"

typedef saveMenuAnimation Animation;
typedef saveMenuWork Menu;
typedef saveMenuRecord Record;
typedef saveMenuSpriteDraw Draw;
typedef saveMenuScaledSpriteDraw TransformDraw;
#define A(t) (((saveMenuTaskView *)(t))->fields.state.animation)
#define S(t) (((saveMenuTaskView *)(t))->fields.state.save)
#define M(t) ((Menu *)(t)->unk24)
#define W(t) ((saveMenuWidgetWork *)(t)->unk24)

extern saveMenuSpriteResourcesView lbl_803082D0;
extern const saveMenuLayoutEntry lbl_802B4A00[],lbl_802B4A28[],lbl_802B4B4C[],lbl_802B4B88[],lbl_802B4B9C[],lbl_802B4C14[];
extern const saveMenuLayoutGroup lbl_802B4DB8[];
/* The layout blob also contains the groups at +0x12C. Keep its data external. */
extern const saveMenuRowSetup lbl_802B690C[];
extern const char *lbl_802B9428[],*lbl_802B6810[];
extern const u16 lbl_802B69B4[];
extern const char lbl_802EBE08[],lbl_802B69C0[],lbl_802B69D4[];
extern const char lbl_803467E8[],lbl_803467F0[],lbl_803467F8[],lbl_80346800[],lbl_80346808[],lbl_8034680C[];
extern const u8 lbl_802EBEA4[][2];
extern const saveMenuVertex lbl_802B68DC[3];
extern struct { u8 pad0[0x32]; s8 iconVariant; } lbl_80310A1C;
extern s32 lbl_803475D8;
extern UnkTask *taskCreateAfterPrevious(UnkTask *,UnkTaskCallback),*taskCreateAfterParent(UnkTask *,UnkTaskCallback);
extern void taskRequestDestroy(UnkTask *);
extern void *spriteImageArchiveGetImage(void *,s32);
extern void animationFinishImmediately(Animation *),animationUpdate(Animation *),menuAnimUpdateEdgePoints(Animation *),menuAnimSetCollapsed(Animation *);
extern s32 menuAnimIsActive(Animation *);
extern void spriteDrawParts(Draw *),drawSpriteGroupAt(Draw *,saveMenuPoint *);
extern s32 drawScaledSpriteGroup(TransformDraw *);
extern s32 menuDrawLayout(void **,const saveMenuLayoutEntry *,u32,saveMenuPoint *,f32,f32,f32);
extern void drawLayoutEntry(void **,const saveMenuLayoutEntry *,u32,saveMenuPoint *,u16,f32,f32,f32);
extern s32 menuDrawSpriteGroupInCurrentState(void *,void *,u32,f32,f32,f32,f32,f32);
extern void drawNumberAtXYZ(u16,u16,u32,f32,f32,f32,f32);
extern f32 textGetPriority(void),priorityToDepth(f32);
extern void textSetPriority(f32),textSetColor(u32),textPushColor(void),textPopColor(s32);
extern void *textQueueString(s16,s16,const char *);
extern void fn_80290ED4(saveMenuVertex *,s32,s32);
extern s32 memdrvProbeCardSlot(s32),worldMapGetSaveLocationId(void *);
extern void *akFioLoadFile(const char *);
extern saveMenuSaveDataView *memdrvBuildSaveData(void);
extern void menuReleaseSpriteResources(void),menuLoadSpriteResources(const char *);

UnkTask *saveMenuCreateBackground(UnkTask *parent)
{
    UnkTask *task=taskCreateAfterPrevious(parent,saveMenuBackgroundUpdate);
    task->unk24=fn_801E1A74(1,6);
    return task;
}

/* NON_MATCHING: saveMenuBackgroundUpdate - pass 1: typed draw packets and nested tiling loops change register allocation. */
void saveMenuBackgroundUpdate(UnkTask *task)
{
    Draw draw;
    saveMenuPoint point;
    f32 tileDepth;
    s32 row,column;
    if (lbl_803475D8) task->unk19[0]=255;
    switch (task->unk19[0]) {
    case 0: case 254:
        tileDepth=-9990.0f;
        draw.sprite=spriteImageArchiveGetImage(lbl_803082D0.spriteArchives[1],0);
        draw.depth=-9990.0f; draw.alpha=1.0f; draw.brightness=M(task->unk8)->brightness;
        draw.texture=lbl_803082D0.textures[1]; draw.flags=0; draw.color=0;
        for (row=0;row<8;++row) for (column=0;column<10;++column) {
            draw.depth=tileDepth; point.x=(f32)(column*64); point.y=(f32)(row*64);
            drawSpriteGroupAt(&draw,&point); tileDepth+=0.05f;
        }
        draw.sprite=spriteImageArchiveGetImage(lbl_803082D0.spriteArchives[0],0);
        draw.depth=-9980.0f; draw.flags=3; draw.texture=lbl_803082D0.textures[1]; spriteDrawParts(&draw);
        draw.flags=1; draw.texture=lbl_803082D0.textures[0];
        draw.sprite=spriteImageArchiveGetImage(lbl_803082D0.spriteArchives[2],0); draw.depth=-9970.0f; spriteDrawParts(&draw);
        draw.sprite=spriteImageArchiveGetImage(lbl_803082D0.spriteArchives[2],3); draw.depth=-9960.0f; spriteDrawParts(&draw);
        draw.sprite=spriteImageArchiveGetImage(lbl_803082D0.spriteArchives[2],1); draw.depth=-9950.0f; spriteDrawParts(&draw);
        draw.sprite=spriteImageArchiveGetImage(lbl_803082D0.spriteArchives[2],2); draw.depth=-9940.0f; spriteDrawParts(&draw);
        draw.texture=lbl_803082D0.textures[0]; draw.sprite=spriteImageArchiveGetImage(lbl_803082D0.spriteArchives[3],0); spriteDrawParts(&draw);
        if (task->unk8->unk18&0x40) task->unk18|=0x40;
        break;
    case 255: task->unk18|=0x40; break;
    }
}

UnkTask *saveMenuCreateBrightnessFade(UnkTask *parent,u16 restoreBrightness)
{
    UnkTask *task=taskCreateAfterParent(parent,saveMenuFadeBrightnessUpdate);
    task->unk24=fn_801E1A74(1,4);
    if (restoreBrightness==0) { *(f32 *)task->unk24=0.1f; task->unk19[0]=0; }
    else { *(f32 *)task->unk24=0.1f; task->unk19[0]=1; }
    return task;
}

void saveMenuFadeBrightnessUpdate(UnkTask *task)
{
    UnkTask *parent=task->unk8;
    if (parent==0) task->unk19[0]=255;
    switch (task->unk19[0]) {
    case 0: case 254:
        M(parent)->brightness-=*(f32 *)task->unk24;
        if (M(parent)->brightness<=0.4f) { M(parent)->brightness=0.4f; task->unk19[0]=255; }
        break;
    case 1:
        M(parent)->brightness+=*(f32 *)task->unk24;
        if (M(parent)->brightness>=1.0f) { M(parent)->brightness=1.0f; task->unk19[0]=255; }
        break;
    case 255: task->unk18|=0x40; break;
    }
}

UnkTask *saveMenuCreateProgressPanel(UnkTask *parent)
{
    UnkTask *task=taskCreateAfterParent(parent,saveMenuProgressPanelUpdate);
    task->unk24=fn_801E1A74(1,0x58); A(task)=fn_801E1A74(1,0x6C);
    A(task)->index=0; W(task)->paused=0; A(task)->fadeOnExpand=0;
    A(task)->depth=-4050.0f; A(task)->position.x=-330.0f; A(task)->target.x=-330.0f;
    A(task)->position.y=160.0f; A(task)->target.y=160.0f; A(task)->extent.x=1.0f; A(task)->extent.y=0.0f; A(task)->brightness=1.0f;
    return task;
}

/* NON_MATCHING: saveMenuProgressPanelUpdate - pass 1: typed transform packet and layout-table accesses change scheduling. */
void saveMenuProgressPanelUpdate(UnkTask *task)
{
    TransformDraw draw;
    Animation *animation;
    UnkTask *parent=task->unk8;
    switch (task->unk19[0]) {
    case 0: case 1:
        A(task)->extent.x=30.0f*M(parent)->transferProgress;
        if (M(parent)->transferProgress>=1.0f) task->unk19[0]=0;
        animationUpdate(A(task)); animation=A(task);
        menuDrawLayout(lbl_803082D0.textures,lbl_802B4DB8[animation->index].layout,lbl_802B4DB8[animation->index].count,&animation->position,animation->depth,animation->brightness,1.0f);
        if (A(task)->index!=0) { draw.flags=9; draw.color=0xFF0080FF; }
        else { draw.color=0; draw.flags=1; }
        draw.sprite=spriteImageArchiveGetImage(lbl_803082D0.spriteArchives[3],0x1D); draw.texture=lbl_803082D0.textures[0];
        animation=A(task); draw.x=52.0f+animation->position.x; draw.y=19.0f+animation->position.y;
        draw.depth=-32.5f+animation->depth; draw.brightness=1.0f; draw.alpha=1.0f;
        draw.scaleX=animation->extent.x; draw.scaleY=1.0f; draw.orientation=0; drawScaledSpriteGroup(&draw);
        break;
    case 255: task->unk18|=0x40; break;
    }
}

UnkTask *saveMenuCreateMessagePanel(UnkTask *parent)
{
    UnkTask *task=taskCreateAfterParent(parent,saveMenuMessagePanelUpdate);
    task->unk24=fn_801E1A74(1,0x58); A(task)=fn_801E1A74(1,0x6C);
    W(task)->paused=0; A(task)->fadeOnExpand=0; A(task)->depth=-4000.0f;
    A(task)->position.x=640.0f; A(task)->target.x=640.0f; A(task)->position.y=480.0f; A(task)->target.y=480.0f;
    A(task)->extent.x=0.0f; A(task)->extent.y=0.0f; A(task)->brightness=1.0f; A(task)->text=0;
    return task;
}

void saveMenuMessagePanelUpdate(UnkTask *task)
{
    f32 textX,textY,savedTextPriority;
    Animation *animation;
    switch (task->unk19[0]) {
    case 0: case 254:
        if (W(task)->paused==1) break;
        animationUpdate(A(task)); animation=A(task);
        menuDrawLayout(lbl_803082D0.textures,lbl_802B4A00,2,&animation->position,animation->depth,animation->brightness,1.0f);
        savedTextPriority=textGetPriority(); animation=A(task); textY=12.0f+animation->position.y; textX=18.0f+animation->position.x;
        if (animation->text!=0) {
            textPushColor(); textSetColor(0xFF201008); textSetPriority(-27.5f+A(task)->depth);
            textQueueString((s16)textX,(s16)textY,A(task)->text); textPopColor(1);
        }
        textSetPriority(savedTextPriority); break;
    case 255: task->unk18|=0x40; break;
    }
}

/* NON_MATCHING: saveMenuCreateFileRow - pass 1: typed setup loads change floating register order. */
UnkTask *saveMenuCreateFileRow(UnkTask *parent,u16 recordIndex)
{
    UnkTask *task=taskCreateAfterParent(parent,saveMenuFileRowUpdate);
    const saveMenuRowSetup *setup;
    task->unk24=fn_801E1A74(1,0x58); A(task)=fn_801E1A74(1,0x6C);
    W(task)->paused=0; setup=&lbl_802B690C[recordIndex]; A(task)->fadeOnExpand=0; A(task)->index=recordIndex;
    A(task)->depth=setup->depth; A(task)->position.x=setup->position.x; A(task)->target.x=setup->position.x;
    A(task)->position.y=setup->position.y; A(task)->target.y=setup->position.y; A(task)->brightness=setup->brightness;
    return task;
}

void saveMenuFileRowUpdate(UnkTask *task)
{
    f32 savedTextPriority;
    Animation *animation;
    UnkTask *parent=task->unk8;
    switch (task->unk19[0]) {
    case 0: case 254:
        if (W(task)->paused==1) break;
        animationUpdate(A(task)); animation=A(task);
        if (!(saveMenuFileRowMinY<animation->position.y && animation->position.y<saveMenuFileRowMaxY)) break;
        if (menuAnimIsActive(animation)==0 && A(task)->index==M(parent)->selectedRecord) A(task)->brightness=1.0f;
        else A(task)->brightness=saveMenuUnselectedRowBrightness;
        animation=A(task); menuDrawLayout(lbl_803082D0.textures,lbl_802B4B9C,6,&animation->position,animation->depth,animation->brightness*M(task->unk8)->brightness,1.0f);
        textPushColor(); savedTextPriority=textGetPriority(); saveMenuDrawFileEntry(task); textSetPriority(savedTextPriority); textPopColor(1); break;
    case 255: task->unk18|=0x40; break;
    }
}

/* NON_MATCHING: saveMenuDrawFileEntry - Text-pool addressing and register scheduling differ. */
void saveMenuDrawFileEntry(UnkTask *task)
{
    UnkTask *parent=task->unk8;
    Animation *animation=A(task);
    Record *record=&M(parent)->records[animation->index];
    textSetPriority(-27.5f+animation->depth); textSetColor(0xFF201008);
    animation=A(task); drawLayoutEntry(lbl_803082D0.textures,lbl_802B4C14,1,&animation->position,animation->index,animation->depth,animation->brightness*M(task->unk8)->brightness,1.0f);
    switch (record->state) {
    case 0:
        if (M(parent)->operation==0) {
            animation=A(task); textQueueString((s16)(8.0f+animation->position.x),(s16)(27.0f+animation->position.y),lbl_802EBE08+0x38);
        } else {
            animation=A(task); textQueueString((s16)(8.0f+animation->position.x),(s16)(27.0f+animation->position.y),lbl_802EBE08+0x8C);
        }
        break;
    case 1: saveMenuDrawRecordDetails(task,record); break;
    case 2:
        animation=A(task); textQueueString((s16)(8.0f+animation->position.x),(s16)(27.0f+animation->position.y),lbl_802EBE08+0x44);
        break;
    case 3:
        if (M(parent)->operation==0) {
            animation=A(task); textQueueString((s16)(8.0f+animation->position.x),(s16)(27.0f+animation->position.y),lbl_802EBE08+0x5C);
        } else {
            animation=A(task); textQueueString((s16)(8.0f+animation->position.x),(s16)(27.0f+animation->position.y),lbl_802EBE08+0x8C);
        }
        break;
    case 4:
        animation=A(task); textQueueString((s16)(8.0f+animation->position.x),(s16)(27.0f+animation->position.y),lbl_802EBE08+0x74);
        break;
    }
}

/* NON_MATCHING: saveMenuDrawRecordDetails - Integer temporaries and typed draw packet alter scheduling and registers. */
void saveMenuDrawRecordDetails(UnkTask *task,Record *record)
{
    Animation *animation=A(task);
    Draw draw;
    saveMenuPoint point;
    s16 hours,minutes;
    s32 memberIndex;
    void *saveIcon;
    textQueueString((s16)(8.0f+animation->position.x),(s16)(27.0f+animation->position.y),lbl_802B9428[record->locationId]);
    animation=A(task); saveIcon=spriteImageArchiveGetImage(lbl_803082D0.spriteArchives[3],(record->iconVariant&1)+0x1E);
    menuDrawSpriteGroupInCurrentState(saveIcon,lbl_803082D0.textures[0],1,6.0f+animation->position.x,51.0f+animation->position.y,-31.5f+animation->depth,animation->brightness*M(task->unk8)->brightness,1.0f);
    animation=A(task); drawNumberAtXYZ(2,2,record->level,12.0f+(27.0f+animation->position.x),71.0f+animation->position.y,-32.1f+animation->depth,animation->brightness*M(task->unk8)->brightness);
    if (record->elapsedSeconds>=0x225432B) { hours=9999; minutes=59; }
    else { hours=record->elapsedSeconds/60U/60U; minutes=(record->elapsedSeconds/60U)%60U; }
    animation=A(task); drawNumberAtXYZ(2,5,hours,36.0f+(60.0f+animation->position.x),71.0f+animation->position.y,-32.0f+animation->depth,animation->brightness*M(task->unk8)->brightness);
    animation=A(task); drawNumberAtXYZ(0x8002,2,minutes,24.0f+(105.0f+animation->position.x),71.0f+animation->position.y,-31.8f+animation->depth,animation->brightness*M(task->unk8)->brightness);
    animation=A(task); point.y=58.0f+animation->position.y; point.x=144.0f+animation->position.x;
    draw.alpha=1.0f; draw.brightness=animation->brightness*M(task->unk8)->brightness; draw.texture=lbl_803082D0.textures[1];
    draw.flags=5; draw.depth=-32.5f+animation->depth; draw.color=0xFFFFFFFF;
    for (memberIndex=0;memberIndex<4;++memberIndex) if (record->partyMembers[memberIndex]!=-1) {
        draw.sprite=spriteImageArchiveGetImage(lbl_803082D0.spriteArchives[0],lbl_802B69B4[record->partyMembers[memberIndex]]); drawSpriteGroupAt(&draw,&point);
        draw.depth-=0.1f; draw.sprite=spriteImageArchiveGetImage(lbl_803082D0.spriteArchives[0],5); drawSpriteGroupAt(&draw,&point);
        draw.depth-=0.05f; point.x+=40.0f;
    }
}

/* NON_MATCHING: saveMenuCreateConfirmationChoice - pass 1: typed animation initialization changes literal-load scheduling. */
UnkTask *saveMenuCreateConfirmationChoice(UnkTask *parent,u16 choiceIndex)
{
    UnkTask *task=taskCreateAfterParent(parent,saveMenuConfirmationChoiceUpdate);
    task->unk24=fn_801E1A74(1,0x58); A(task)=fn_801E1A74(1,0x6C);
    W(task)->paused=0; A(task)->fadeOnExpand=1;
    if (choiceIndex==0) {
        A(task)->depth=-4250.0f; A(task)->position.x=-240.0f; A(task)->target.x=-240.0f;
        A(task)->position.y=228.0f; A(task)->target.y=228.0f; A(task)->text=lbl_80346808;
    } else {
        A(task)->depth=-4300.0f; A(task)->position.x=-240.0f; A(task)->target.x=-240.0f;
        A(task)->position.y=292.0f; A(task)->target.y=292.0f; A(task)->text=lbl_8034680C;
    }
    A(task)->brightness=1.0f; menuAnimSetCollapsed(A(task)); return task;
}

void saveMenuConfirmationChoiceUpdate(UnkTask *task)
{
    f32 textX,textY,savedTextPriority; Animation *animation;
    switch (task->unk19[0]) {
    case 0: case 254:
        if (W(task)->paused==1) break;
        animationUpdate(A(task)); menuAnimUpdateEdgePoints(A(task)); animation=A(task);
        menuDrawLayout(lbl_803082D0.textures,lbl_802B4B88,1,&animation->bottom,animation->depth,1.0f,1.0f);
        animation=A(task); menuDrawLayout(lbl_803082D0.textures,lbl_802B4B4C,3,&animation->top,animation->depth,animation->brightness*M(task->unk8)->brightness,1.0f);
        savedTextPriority=textGetPriority(); animation=A(task); textY=19.0f+animation->top.y; textX=saveMenuChoiceTextOffsetX+animation->top.x;
        if (animation->text) { textPushColor(); textSetColor(0xFF201008); textSetPriority(-27.5f+A(task)->depth);
            textQueueString((s16)textX,(s16)textY,A(task)->text); textPopColor(1); }
        textSetPriority(savedTextPriority); break;
    case 255: task->unk18|=0x40; break;
    }
}

/* NON_MATCHING: saveMenuCreateCardSlotPanel - pass 1: typed animation initialization changes literal-load scheduling. */
UnkTask *saveMenuCreateCardSlotPanel(UnkTask *parent,u16 channel)
{
    UnkTask *task=taskCreateAfterParent(parent,saveMenuCardSlotPanelUpdate);
    task->unk24=fn_801E1A74(1,0x58); A(task)=fn_801E1A74(1,0x6C);
    W(task)->paused=0; A(task)->fadeOnExpand=0; A(task)->index=channel;
    if (channel==0) {
        A(task)->depth=-4200.0f; A(task)->position.x=-340.0f; A(task)->target.x=-340.0f;
        A(task)->position.y=100.0f; A(task)->target.y=100.0f; A(task)->text=lbl_803467F8;
    } else {
        A(task)->depth=-4150.0f; A(task)->position.x=-340.0f; A(task)->target.x=-340.0f;
        A(task)->position.y=164.0f; A(task)->target.y=164.0f; A(task)->text=lbl_80346800;
    }
    A(task)->brightness=1.0f; menuAnimSetCollapsed(A(task)); return task;
}

/* NON_MATCHING: saveMenuCardSlotPanelUpdate - Typed external group indexing and register allocation differ. */
void saveMenuCardSlotPanelUpdate(UnkTask *task)
{
    f32 savedTextPriority,textX,textY,brightness; Animation *animation; s32 cardStatus; u32 enabled;
    const saveMenuLayoutGroup *group;
    switch (task->unk19[0]) {
    case 0: case 254:
        if (W(task)->paused==1) break;
        animationUpdate(A(task)); menuAnimUpdateEdgePoints(A(task)); animation=A(task);
        if (!(animation->position.x>-320.0f)) break;
        menuDrawLayout(lbl_803082D0.textures,lbl_802B4A00+8,1,&animation->bottom,animation->depth,1.0f,1.0f);
        animation=A(task); menuDrawLayout(lbl_803082D0.textures,lbl_802B4A00+5,3,&animation->top,animation->depth,animation->brightness*M(task->unk8)->brightness,1.0f);
        cardStatus=memdrvProbeCardSlot(A(task)->index);
        if (cardStatus==0 || cardStatus==5) { enabled=1; A(task)->brightness=1.0f; }
        else { enabled=0; A(task)->brightness=0.7f; }
        animation=A(task); group=(const saveMenuLayoutGroup *)(lbl_802B4A00+15);
        group+=animation->index*2+enabled; brightness=enabled?animation->brightness:0.7f*animation->brightness;
        menuDrawLayout(lbl_803082D0.textures,group->layout,group->count,&animation->top,animation->depth,M(task->unk8)->brightness*brightness,1.0f);
        savedTextPriority=textGetPriority(); animation=A(task); textY=19.0f+animation->top.y; textX=90.0f+animation->top.x;
        if (animation->text) { textPushColor(); textSetColor(0xFF201008); textSetPriority(-27.5f+A(task)->depth);
            textQueueString((s16)textX,(s16)textY,A(task)->text); textPopColor(1); }
        textSetPriority(savedTextPriority); break;
    case 255: task->unk18|=0x40; break;
    }
}

/* NON_MATCHING: saveMenuCreateTitlePanel - pass 1: typed animation initialization changes literal-load scheduling. */
UnkTask *saveMenuCreateTitlePanel(UnkTask *parent,u16 operation)
{
    UnkTask *task=taskCreateAfterParent(parent,saveMenuTitlePanelUpdate);
    task->unk24=fn_801E1A74(1,0x58); A(task)=fn_801E1A74(1,0x6C);
    W(task)->paused=0; A(task)->fadeOnExpand=0; A(task)->depth=-4100.0f;
    A(task)->position.x=-340.0f; A(task)->target.x=-340.0f; A(task)->position.y=36.0f; A(task)->target.y=36.0f;
    A(task)->extent.x=105.0f; A(task)->extent.y=18.0f; A(task)->brightness=1.0f; A(task)->index=operation;
    if (operation==0) A(task)->text=lbl_803467E8; else A(task)->text=lbl_803467F0;
    return task;
}

void saveMenuTitlePanelUpdate(UnkTask *task)
{
    f32 textX,textY,savedTextPriority; Animation *animation;
    switch (task->unk19[0]) {
    case 0: case 254:
        if (W(task)->paused==1) break;
        animationUpdate(A(task)); animation=A(task);
        menuDrawLayout(lbl_803082D0.textures,lbl_802B4A28,3,&animation->position,animation->depth,animation->brightness*M(task->unk8)->brightness,1.0f);
        savedTextPriority=textGetPriority(); animation=A(task); textY=18.0f+animation->position.y; textX=lbl_8034B750+animation->position.x;
        if (animation->text) { textPushColor(); textSetColor(0xFF201008); textSetPriority(-27.5f+A(task)->depth);
            textQueueString((s16)textX,(s16)textY,A(task)->text); textPopColor(1); }
        textSetPriority(savedTextPriority); break;
    case 255: task->unk18|=0x40; break;
    }
}

void saveMenuSetMessage(UnkTask *task,u8 messageId)
{
    UnkTask *child=M(task)->widgets[0];
    if (child) A(child)->text=lbl_802B6810[messageId];
}

/* NON_MATCHING: saveMenuFinishChildAnimations - pass 1: typed child array loop has different index registers. */
void saveMenuFinishChildAnimations(UnkTask *task)
{
    s32 widgetIndex;
    for (widgetIndex=0;widgetIndex<16;++widgetIndex) { UnkTask *child=M(task)->widgets[widgetIndex]; if (child && A(child)) animationFinishImmediately(A(child)); }
}

/* NON_MATCHING: saveMenuHasActiveChildAnimation - pass 1: typed child array loop has different index registers. */
s32 saveMenuHasActiveChildAnimation(UnkTask *task)
{
    s32 widgetIndex;
    for (widgetIndex=0;widgetIndex<16;++widgetIndex) { UnkTask *child=M(task)->widgets[widgetIndex]; if (child && menuAnimIsActive(A(child))) return 1; }
    return 0;
}

/* NON_MATCHING: saveMenuDestroyWidgets - pass 1: typed child array and bounded loop change index scheduling. */
void saveMenuDestroyWidgets(UnkTask *task)
{
    s32 widgetIndex;
    for (widgetIndex=0;widgetIndex<16;++widgetIndex) if (M(task)->widgets[widgetIndex]) { taskRequestDestroy(M(task)->widgets[widgetIndex]); M(task)->widgets[widgetIndex]=0; }
}

/* NON_MATCHING: saveMenuDestroyWidgetAtIndex - pass 1: narrowed index argument changes clearing-store registers. */
void saveMenuDestroyWidgetAtIndex(UnkTask *task,u16 widgetIndex)
{
    UnkTask *child=M(task)->widgets[widgetIndex];
    if (child) { taskRequestDestroy(child); M(task)->widgets[widgetIndex]=0; }
}

/* NON_MATCHING: saveMenuDrawMessagePrompt - pass 1: typed vertex array copy and coordinate loop change stack and allocation. */
void saveMenuDrawMessagePrompt(UnkTask *task)
{
    saveMenuVertex vertices[3]; u32 vertexIndex;
    for (vertexIndex=0;vertexIndex<3;++vertexIndex) vertices[vertexIndex]=lbl_802B68DC[vertexIndex];
    if (task) {
        ++W(task)->blinkFrame;
        if (!(W(task)->blinkFrame&8)) {
            for (vertexIndex=0;vertexIndex<3;++vertexIndex) {
                vertices[vertexIndex].x=(264.0f+(18.0f+vertices[vertexIndex].x))+A(task)->position.x;
                vertices[vertexIndex].y=(48.0f+(16.0f+vertices[vertexIndex].y))+A(task)->position.y;
                vertices[vertexIndex].z=priorityToDepth(-0.1f);
            }
            fn_80290ED4(vertices,3,0);
        }
    }
}

void saveMenuFreeLocationMap(UnkTask *task)
{
    void *locationMap=M(task)->locationMap;
    if (locationMap) { memFree(locationMap); M(task)->locationMap=0; }
}

void saveMenuLoadLocationMap(UnkTask *task)
{
    M(task)->locationMap=akFioLoadFile(lbl_802B69C0);
    if (M(task)->locationMap) M(task)->locationId=worldMapGetSaveLocationId(M(task)->locationMap);
}

/* NON_MATCHING: saveMenuBuildSaveSnapshot - pass 1: typed save fields change scratch registers for sign-extended byte loads. */
void saveMenuBuildSaveSnapshot(UnkTask *task)
{
    S(task)=memdrvBuildSaveData(); S(task)->locationId=M(task)->locationId; S(task)->iconVariant=lbl_80310A1C.iconVariant;
    M(task)->snapshotElapsedSeconds=0; S(task)->elapsedSeconds=0; M(task)->snapshotState=1;
    M(task)->snapshotIconVariant=S(task)->iconVariant; M(task)->snapshotLocationId=M(task)->locationId; M(task)->snapshotElapsedSeconds=S(task)->elapsedSeconds;
    M(task)->snapshotLevel=S(task)->level; M(task)->snapshotMembers[0]=S(task)->partyMembers[0];
    M(task)->snapshotMembers[1]=S(task)->partyMembers[1]; M(task)->snapshotMembers[2]=S(task)->partyMembers[2]; M(task)->snapshotMembers[3]=S(task)->partyMembers[3];
}

void saveMenuReleaseSpriteResources(void) { menuReleaseSpriteResources(); }
void saveMenuLoadSpriteResources(void) { menuLoadSpriteResources(lbl_802B69D4); }

s32 memdrvCardResultToStatus(s32 cardResult)
{
    switch (cardResult) {
    case -1: case 0: return 0;
    case -2: return 5;
    case -3: return 1;
    case -5: return 4;
    case -13: case -6: return 2;
    default: return 8;
    }
}

u8 saveMenuGetCardStatusMessage(s32 channel,s32 status)
{
    if (status>=0 && status<9) return lbl_802EBEA4[status][channel];
    return 0x29;
}
