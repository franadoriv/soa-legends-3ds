#ifndef GAME_SAVE_SAVE_MENU_WIDGETS_H
#define GAME_SAVE_SAVE_MENU_WIDGETS_H
#include "game/task.h"

__declspec(section ".sdata2") extern const f32 saveMenuFileRowMinY,saveMenuFileRowMaxY,saveMenuUnselectedRowBrightness;
__declspec(section ".sdata2") extern const f32 lbl_8034B750,saveMenuChoiceTextOffsetX;

/* [V] Layouts checked against all 31 reference bodies and the renderer
 * field accesses. [I] Descriptive names do not claim historical types. */
typedef struct saveMenuPoint { f32 x,y; } saveMenuPoint;
typedef struct saveMenuAnimation {
    f32 depth; saveMenuPoint position,target,step,extent,top,bottom;
    f32 brightness; u8 pad38[8],fadeOnExpand,expanded; u16 framesRemaining,delay,state; s16 sound;
    u8 pad4A[2]; const char *text; u8 pad50[4]; u16 index; u8 pad56[0x16];
} saveMenuAnimation;
typedef struct saveMenuRecord {
    s32 state; u16 iconVariant,locationId; u32 elapsedSeconds; s16 level; s8 partyMembers[4]; u8 pad12[0x1A];
} saveMenuRecord;
typedef struct saveMenuWork {
    u8 mode,operation,pad2[5],selectedRecord,pad8[8]; u16 locationId; u8 pad12[6];
    f32 brightness,transferProgress; saveMenuRecord records[7]; u8 pad154[0x84];
    s32 snapshotState; u16 snapshotIconVariant,snapshotLocationId; u32 snapshotElapsedSeconds; s16 snapshotLevel;
    s8 snapshotMembers[4]; u8 pad1EA[0x1A]; void *locationMap; UnkTask *backgroundTask,*widgets[16];
} saveMenuWork;
typedef struct saveMenuSaveDataView {
    u8 pad0[0x1B]; s8 level; u8 pad1C[0x31C]; u8 partyMembers[4]; u8 pad33C[0x2EAC];
    u16 locationId,iconVariant; u32 elapsedSeconds;
} saveMenuSaveDataView;
typedef union saveMenuTaskView {
    UnkTask task;
    struct { u8 pad0[0x28]; union { saveMenuAnimation *animation; saveMenuSaveDataView *save; } state; u8 pad2C[0x14]; } fields;
} saveMenuTaskView;
typedef struct saveMenuWidgetWork { u8 paused,pad1[0x43]; u32 blinkFrame; u8 pad48[0x10]; } saveMenuWidgetWork;
typedef struct saveMenuSpriteResourcesView { void *model,*pad4,*textures[3],*spriteArchives[4],*archive; } saveMenuSpriteResourcesView;
typedef struct saveMenuLayoutEntry { u16 spriteBank,spriteIndex; f32 x,y,depth; u16 textureBank,flags; } saveMenuLayoutEntry;
typedef struct saveMenuLayoutGroup { const saveMenuLayoutEntry *layout; u32 count; } saveMenuLayoutGroup;
typedef struct saveMenuRowSetup { saveMenuPoint position; f32 pad8[2],depth,brightness; } saveMenuRowSetup;
typedef struct saveMenuSpriteDraw { void *sprite; f32 depth,brightness,alpha; void *texture; u32 color; u16 flags,pad1A; } saveMenuSpriteDraw;
typedef struct saveMenuScaledSpriteDraw { void *sprite,*texture; u32 color; f32 x,y,depth,brightness,alpha,scaleX,scaleY; u16 flags,orientation; } saveMenuScaledSpriteDraw;
typedef struct saveMenuVertex { f32 x,y,z; u32 color; } saveMenuVertex;

#ifdef __MWERKS__
typedef char saveMenuAnimationSize[sizeof(saveMenuAnimation)==0x6C?1:-1];
typedef char saveMenuRecordSize[sizeof(saveMenuRecord)==0x2C?1:-1];
typedef char saveMenuWorkSize[sizeof(saveMenuWork)==0x24C?1:-1];
typedef char saveMenuSaveDataViewSize[sizeof(saveMenuSaveDataView)==0x31F0?1:-1];
#endif

UnkTask *saveMenuCreateBackground(UnkTask *),*saveMenuCreateBrightnessFade(UnkTask *,u16),*saveMenuCreateProgressPanel(UnkTask *),*saveMenuCreateMessagePanel(UnkTask *);
UnkTask *saveMenuCreateFileRow(UnkTask *,u16),*saveMenuCreateConfirmationChoice(UnkTask *,u16),*saveMenuCreateCardSlotPanel(UnkTask *,u16),*saveMenuCreateTitlePanel(UnkTask *,u16);
void saveMenuBackgroundUpdate(UnkTask *),saveMenuFadeBrightnessUpdate(UnkTask *),saveMenuProgressPanelUpdate(UnkTask *),saveMenuMessagePanelUpdate(UnkTask *),saveMenuFileRowUpdate(UnkTask *);
void saveMenuDrawFileEntry(UnkTask *),saveMenuDrawRecordDetails(UnkTask *,saveMenuRecord *),saveMenuConfirmationChoiceUpdate(UnkTask *),saveMenuCardSlotPanelUpdate(UnkTask *),saveMenuTitlePanelUpdate(UnkTask *);
void saveMenuSetMessage(UnkTask *,u8),saveMenuFinishChildAnimations(UnkTask *),saveMenuDestroyWidgets(UnkTask *),saveMenuDestroyWidgetAtIndex(UnkTask *,u16);
s32 saveMenuHasActiveChildAnimation(UnkTask *);
void saveMenuDrawMessagePrompt(UnkTask *),saveMenuFreeLocationMap(UnkTask *),saveMenuLoadLocationMap(UnkTask *),saveMenuBuildSaveSnapshot(UnkTask *),saveMenuReleaseSpriteResources(void),saveMenuLoadSpriteResources(void);
s32 memdrvCardResultToStatus(s32);
u8 saveMenuGetCardStatusMessage(s32,s32);
#endif
