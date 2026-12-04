#ifndef GAME_SAVE_SAVE_MENU_H
#define GAME_SAVE_SAVE_MENU_H

#include "game/task.h"
#include "game/save/w_memdrv.h"

/* [V] Sizes, strides and access widths checked in all 38 functions and the
 * complete calendar, memory-driver and menu helpers. [I] Original types and
 * unnamed field meanings are unknown. */
typedef struct saveMenuCalendarDate {
    u16 year; u8 month,day,hour,minute,second,weekday,unk8;
} saveMenuCalendarDate;
typedef struct saveMenuFileRecordView {
    s32 state; u32 iconAndLocation,elapsedSeconds; u8 levelAndParty[6]; saveMenuCalendarDate savedAt; u8 unk1C[0x10];
} saveMenuFileRecordView;
typedef struct saveMenuStateAnimationView {
    f32 depth,x,y,targetX,targetY; u8 unk14[0x40]; u16 index; u8 unk56[0x16];
} saveMenuStateAnimationView;
typedef struct saveMenuWidgetView {
    u8 unk0[0x19],state,unk1A[0xE]; saveMenuStateAnimationView *animation;
} saveMenuWidgetView;
typedef struct saveMenuStateWork {
    u8 captureProvided,operation,insertedCardCount,previousCardCount,channel,cursorRow,scrollOffset,selectedRecord,confirmationChoice,writeDisposition,loadSucceeded,unkB;
    s32 messageTimer; u16 locationId; u8 unk12[2]; void *availableRecordCount; f32 brightness,transferProgress;
    saveMenuFileRecordView records[7]; u8 unk154[0x84]; saveMenuFileRecordView snapshot;
    u32 locationMap; UnkTask *backgroundTask; saveMenuWidgetView *widgets[16];
    UnkTask *scanTask; s32 scanDone; UnkTask *unk254; memdrvSaveRequest *request;
    s32 cardStatus[2]; u32 transferStartBytes; s32 writeState; u8 pendingMessage,unk26D[3];
} saveMenuStateWork;
typedef struct saveMenuPayloadView {
    u8 unk0[0x31EC]; u32 elapsedSeconds; u8 unk31F0[0xC]; u32 checksum;
} saveMenuPayloadView;
typedef struct saveMenuFileBufferView { u8 unk0[0x1440]; saveMenuPayloadView save; } saveMenuFileBufferView;
typedef union saveMenuStateTaskView {
    UnkTask task;
    struct { u8 unk0[0x28]; saveMenuPayloadView *save; u8 unk2C[0x14]; } fields;
} saveMenuStateTaskView;
typedef struct saveMenuInputView { u8 unk0[8]; u32 pressedButtons; } saveMenuInputView;
typedef struct saveMenuCardProgressView { u8 unk0[0xC]; u32 bytesTransferred,bytesTotal; void *unk14; u8 unk18[0x38]; } saveMenuCardProgressView;
typedef struct saveMenuResourceView { u8 unk0[0xC]; void *arrowTexture; u8 unk10[4]; void *arrowSprites; } saveMenuResourceView;
typedef struct saveMenuArrowDraw {
    void *sprite,*texture; u32 color; f32 x,y,depth,brightness,alpha,scaleX,scaleY; u16 flags,orientation;
} saveMenuArrowDraw;
typedef struct saveMenuRowTransition { u8 widgetIndex,recordIndex,enterDelay,exitDelay,restoreDelay,unk5; } saveMenuRowTransition;
typedef struct saveMenuRowTransitionTable { saveMenuRowTransition rows[7]; u16 unk2A; } saveMenuRowTransitionTable;

#ifdef __MWERKS__
typedef char saveMenuCalendarDateSize[sizeof(saveMenuCalendarDate)==0xA?1:-1];
typedef char saveMenuFileRecordViewSize[sizeof(saveMenuFileRecordView)==0x2C?1:-1];
typedef char saveMenuStateAnimationViewSize[sizeof(saveMenuStateAnimationView)==0x6C?1:-1];
typedef char saveMenuStateWorkSize[sizeof(saveMenuStateWork)==0x270?1:-1];
typedef char saveMenuPayloadViewSize[sizeof(saveMenuPayloadView)==0x3200?1:-1];
typedef char saveMenuStateTaskViewSize[sizeof(saveMenuStateTaskView)==0x40?1:-1];
typedef char saveMenuCardProgressViewSize[sizeof(saveMenuCardProgressView)==0x50?1:-1];
typedef char saveMenuArrowDrawSize[sizeof(saveMenuArrowDraw)==0x2C?1:-1];
typedef char saveMenuRowTransitionTableSize[sizeof(saveMenuRowTransitionTable)==0x2C?1:-1];
#endif

void saveMenuStartExitFade(UnkTask *),saveMenuWaitForExitAnimations(UnkTask *),saveMenuStartExitAnimations(UnkTask *),saveMenuWaitForFormatResultDismissal(UnkTask *);
void saveMenuPollFormatResult(UnkTask *),saveMenuUpdateFormatConfirmation(UnkTask *),saveMenuWaitForFormatChoices(UnkTask *),saveMenuUpdateCardErrorPrompt(UnkTask *);
void saveMenuWaitForFileRowsAfterSave(UnkTask *),saveMenuWaitForSaveResultDismissal(UnkTask *),saveMenuPollSaveResult(UnkTask *),saveMenuWaitForLoadResultDismissal(UnkTask *);
void saveMenuPollLoadResult(UnkTask *),saveMenuStartFileTransfer(UnkTask *),saveMenuReturnFromFileConfirmation(UnkTask *),saveMenuUpdateFileConfirmation(UnkTask *);
void saveMenuWaitForFileChoices(UnkTask *),saveMenuWaitForReturnToCardSelection(UnkTask *),saveMenuRestoreCardSlotPanels(UnkTask *),saveMenuUpdateCardStatusPrompt(UnkTask *);
void saveMenuWaitForFileScroll(UnkTask *),saveMenuUpdateFileSelection(UnkTask *),saveMenuWaitForFileRows(UnkTask *),saveMenuPollFileScanResult(UnkTask *);
void saveMenuStartFileScan(UnkTask *),saveMenuShowScanProgress(UnkTask *),saveMenuUpdateCardSelection(UnkTask *),saveMenuWaitForCardPanels(UnkTask *);
void saveMenuCreateWidgets(UnkTask *),saveMenuInitializeResources(UnkTask *),saveMenuBegin(UnkTask *),saveMenuUpdateFileCursor(UnkTask *,s32);
void saveMenuShowFileRows(UnkTask *,s32),saveMenuSelectNewestSave(UnkTask *),saveMenuDrawScrollArrows(UnkTask *),saveMenuUpdateCardHighlights(UnkTask *);
UnkTask *saveMenuCreateSaveTask(UnkTask *,s32),*saveMenuCreateLoadTask(UnkTask *,s32);

#endif
