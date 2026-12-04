#include "game/save/save_menu.h"

#pragma dont_inline on

typedef saveMenuStateWork Work;
typedef saveMenuStateAnimationView Animation;
typedef saveMenuWidgetView Child;
typedef saveMenuCalendarDate Date;
typedef saveMenuRowTransition LayoutEntry;

const f32 saveMenuFileRowYPositions[11]={-392.0f,-282.0f,-172.0f,-62.0f,48.0f,158.0f,268.0f,378.0f,488.0f,598.0f,708.0f};
const saveMenuRowTransitionTable saveMenuFileRowTransitions={{{7,0,2,14,2,14},{8,1,4,12,4,12},{9,2,6,10,6,10},
    {10,3,8,8,8,8},{11,4,10,6,10,6},{12,5,12,4,12,4},{13,6,14,2,14,2}},0};

extern saveMenuInputView *lbl_80311A60[6];
extern saveMenuCardProgressView lbl_803081CC[2];
extern saveMenuResourceView lbl_803082D0;
extern Date lbl_80308198;
extern char lbl_80308178[32];
extern s32 lbl_803473C4,lbl_80347508,lbl_803475D0,lbl_803475E0;
extern void *lbl_80347568;
extern void fadeStartOut(f32),fadeStartIn(f32),fadeInitTasks(void),fadeSetOpaque(void),menuBeginDrawing(void);
extern void saveMenuSetMessage(UnkTask *,s32),saveMenuFinishChildAnimations(UnkTask *),saveMenuDestroyWidgetAtIndex(UnkTask *,u16),saveMenuDrawMessagePrompt(Child *);
extern s32 saveMenuHasActiveChildAnimation(UnkTask *),memdrvCardResultToStatus(s32),saveMenuGetCardStatusMessage(u32,s32);
extern void saveMenuCreateBrightnessFade(UnkTask *,s32),saveMenuLoadLocationMap(UnkTask *),saveMenuBuildSaveSnapshot(UnkTask *),saveMenuLoadSpriteResources(void);
extern Child *saveMenuCreateMessagePanel(UnkTask *),*saveMenuCreateTitlePanel(UnkTask *,u16),*saveMenuCreateCardSlotPanel(UnkTask *,s32);
extern Child *saveMenuCreateProgressPanel(UnkTask *),*saveMenuCreateFileRow(UnkTask *,u8),*saveMenuCreateConfirmationChoice(UnkTask *,s32);
extern UnkTask *saveMenuCreateBackground(UnkTask *);
extern void menuAnimSetMoveTarget(Animation *,u16,s32,f32,f32),animSetStateAndDelay(Animation *,u16,s32);
extern s32 menuAnimSetMoveTargetXIfChanged(Animation *,u16,s32,f32);
extern void menuAnimSetMoveTargetX(Animation *,u16,s32,f32),menuAnimSetMoveTargetY(Animation *,u16,s32,f32),animationFinishImmediately(Animation *);
extern s32 inputGetButtonPressWithRepeat(s32,s32); extern void wshopPlaySound(s32),wshopResetButtonRepeat(void);
extern void *memCopy(void *,const void *,u32),*fn_801E1A74(s32,u32),*spriteImageArchiveGetImage(void *,s32);
extern void drawScaledSpriteGroup(saveMenuArrowDraw *),texEnsureScreenCapture(s32),saveMenuUpdate(UnkTask *);
extern s32 dateGetCurrent(Date *),dateCompare(Date *,Date *); extern u32 mainGetPlayTimeSeconds(void);
extern UnkTask *taskCreateAfterParent(UnkTask *,UnkTaskCallback);
extern const f32 saveMenuLowerArrowDepthPool[2];

#define W ((Work *)task->unk24)
#define STATE (task->unk19[0])
#define CHILD(index) (W->widgets[index])
#define A(index) (CHILD(index)->animation)
#define BUTTONS (lbl_80311A60[0]->pressedButtons)
#define INPUT(key) inputGetButtonPressWithRepeat(0,key)
#define MESSAGE(id) saveMenuSetMessage(task,id)
#define SOUND(id) wshopPlaySound(id)
#define COMMAND(index,cmd,delay) animSetStateAndDelay(A(index),cmd,delay)
#define X(index,value,mode) menuAnimSetMoveTargetX(A(index),6,mode,value)
#define X_COMMAND(index,value,mode,cmd,delay) do { X(index,value,mode); COMMAND(index,cmd,delay); } while(0)
#define Y_COMMAND(index,value,mode,cmd,delay) do { menuAnimSetMoveTargetY(A(index),3,mode,value); COMMAND(index,cmd,delay); } while(0)
#define PROGRESS_HIDE() do { menuAnimSetMoveTargetXIfChanged(A(1),6,4,-330.0f); COMMAND(1,15,0); } while(0)
#define CHOICES_HIDE() do { X_COMMAND(5,-240.0f,5,26,2); X_COMMAND(6,-240.0f,5,26,0); } while(0)
#define CHOICES_TOGGLE() do { \
    s32 command=20; if(W->confirmationChoice==0) command=21; COMMAND(5,(u16)command,0); \
    command=20; if(W->confirmationChoice==1) command=21; COMMAND(6,(u16)command,0); \
} while(0)
#define CHOICES_SHOW() do { \
    Child *created; \
    if(!CHILD(5)) { created=saveMenuCreateConfirmationChoice(task,0); CHILD(5)=created; } \
    if(!CHILD(6)) { created=saveMenuCreateConfirmationChoice(task,1); CHILD(6)=created; } \
    X_COMMAND(5,-8.0f,4,15,0); X_COMMAND(6,-8.0f,4,15,2); \
} while(0)
#define ROWS_HIDE(skip) do { \
    s32 row; const LayoutEntry *entry; \
    for(row=0;row<7;row++) { entry=&saveMenuFileRowTransitions.rows[row]; \
        if((skip) && row==W->selectedRecord) continue; \
        if(CHILD(entry->widgetIndex) && menuAnimSetMoveTargetXIfChanged(A(entry->widgetIndex),6,5,676.0f)) COMMAND(entry->widgetIndex,15,entry->exitDelay); \
    } \
} while(0)
#define ROWS_STOP() do { s32 row; for(row=0;row<7;row++) \
    if(CHILD(row+7) && A(row+7)) animationFinishImmediately(A(row+7)); \
} while(0)
#define STATUS(valid) do { \
    s32 status=memdrvProbeCardSlot(W->channel); Work *work=W; work->cardStatus[work->channel]=status; \
    if(W->cardStatus[W->channel]!=0) { \
        W->writeDisposition=0; if(W->brightness!=1.0f) saveMenuCreateBrightnessFade(task,1); \
        PROGRESS_HIDE(); MESSAGE((u8)saveMenuGetCardStatusMessage(W->channel,W->cardStatus[W->channel])); SOUND(3); STATE=11; (valid)=0; \
    } else (valid)=1; \
} while(0)
#define CHANNELS_UPDATE() do { \
    if(!lbl_803081CC[0].unk14 && !lbl_803081CC[1].unk14) { \
        s32 status; status=memdrvProbeCardSlot(0); W->cardStatus[0]=status; status=memdrvProbeCardSlot(1); W->cardStatus[1]=status; \
        W->previousCardCount=W->insertedCardCount; W->insertedCardCount=0; \
        if(W->cardStatus[0]!=1) W->insertedCardCount++; if(W->cardStatus[1]!=1) W->insertedCardCount++; \
    } \
} while(0)
#define OP_FREE() do { memdrvFreeRequestBuffer((void **)W->request); W->request=0; } while(0)
#define OP_ERROR() do { \
    W->writeDisposition=0; OP_FREE(); MESSAGE(40); SOUND(3); PROGRESS_HIDE(); CHOICES_HIDE(); \
    saveMenuCreateBrightnessFade(task,1); lbl_803475D0=0; lbl_803475E0=0; STATE=23; \
} while(0)

void saveMenuStartExitFade(UnkTask *task) { fadeStartOut(8.0f); STATE=31; }
void saveMenuWaitForExitAnimations(UnkTask *task)
{
    if(!saveMenuHasActiveChildAnimation(task)) STATE=30;
    else if(BUTTONS&0x200) { saveMenuFinishChildAnimations(task); STATE=30; }
}
/* NON_MATCHING: saveMenuStartExitAnimations - seven-row delayed exit uses different table address registers */
void saveMenuStartExitAnimations(UnkTask *task)
{
    if(saveMenuHasActiveChildAnimation(task)) return;
    menuAnimSetMoveTarget(A(0),6,5,640.0f,480.0f); COMMAND(0,15,0); ROWS_HIDE(0);
    if(menuAnimSetMoveTargetXIfChanged(A(2),6,5,-340.0f)) COMMAND(2,15,4);
    if(menuAnimSetMoveTargetXIfChanged(A(3),6,5,-340.0f)) COMMAND(3,15,2);
    X_COMMAND(4,-340.0f,-1,15,0); STATE=29;
}
void saveMenuWaitForFormatResultDismissal(UnkTask *task)
{
    saveMenuDrawMessagePrompt(CHILD(0));
    if(BUTTONS&0x300) { saveMenuCreateBrightnessFade(task,1); STATE=12; }
}
void saveMenuPollFormatResult(UnkTask *task)
{
    s32 result;
    if(memdrvFormatCard(W->channel,&result)) {
        if(result==0) { saveMenuCreateBrightnessFade(task,1); MESSAGE(23); SOUND(21); }
        else { MESSAGE(result==-3?24:(u8)(W->channel+25)); SOUND(3); }
        STATE=27;
    }
}
/* NON_MATCHING: saveMenuUpdateFormatConfirmation - choice-increment scratch registers differ after the bounded permuter and three manual trials; behavior reviewed against the original instructions. */
void saveMenuUpdateFormatConfirmation(UnkTask *task)
{
    s32 leave=0,status; Work *work;
    status=memdrvProbeCardSlot(W->channel);
    if(status==1) {
        work=W; work->cardStatus[W->channel]=status;
        CHOICES_HIDE(); SOUND(3); MESSAGE(4); STATE=23; goto done;
    }
    if(INPUT(4) || INPUT(5)) {
        u32 choice=W->confirmationChoice;
        choice++; W->confirmationChoice=choice; W->confirmationChoice&=1;
        choice=20; if(W->confirmationChoice==0) choice=21; COMMAND(5,(u16)choice,0);
        choice=20; if(W->confirmationChoice==1) choice=21; COMMAND(6,(u16)choice,0); SOUND(4);
    }
    else if(BUTTONS&0x200) leave=1;
    else if(BUTTONS&0x100) {
        CHOICES_HIDE(); SOUND(2);
        if(W->confirmationChoice==0) { memdrvResetFormatState(); saveMenuCreateBrightnessFade(task,0); MESSAGE(22); STATE=26; goto done; }
        leave=1;
    }
    if(leave) STATE=12;
done:
    return;
}
/* NON_MATCHING: saveMenuWaitForFormatChoices - removal versus idle/skip choice setup has different branch scheduling */
void saveMenuWaitForFormatChoices(UnkTask *task)
{
    u8 channel=W->channel;
    if(memdrvProbeCardSlot(channel)==1) {
        W->cardStatus[W->channel]=1; CHOICES_HIDE(); SOUND(3); MESSAGE(4); STATE=23; return;
    }
    if(!saveMenuHasActiveChildAnimation(task) || (BUTTONS&0x100)) {
        saveMenuFinishChildAnimations(task); CHOICES_TOGGLE(); STATE=25;
    }
}
/* NON_MATCHING: saveMenuUpdateCardErrorPrompt - two row-hide loops and conditional choice factories share registers differently */
void saveMenuUpdateCardErrorPrompt(UnkTask *task)
{
    u8 busy=saveMenuHasActiveChildAnimation(task)!=0; if(busy) return;
    if(W->cardStatus[W->channel]!=1 && memdrvProbeCardSlot(W->channel)==1) {
        W->cardStatus[W->channel]=1; SOUND(3); MESSAGE(4);
    }
    saveMenuDrawMessagePrompt(CHILD(0));
    if(BUTTONS&0x300) {
        ROWS_HIDE(0); saveMenuCreateBrightnessFade(task,1); PROGRESS_HIDE();
        if(W->cardStatus[W->channel]==2) {
            SOUND(2); ROWS_HIDE(1); W->confirmationChoice=0; CHOICES_SHOW(); W->confirmationChoice=1; MESSAGE(50); STATE=24;
        } else STATE=12;
    } else if(BUTTONS&0x400) STATE=30;
}
void saveMenuWaitForFileRowsAfterSave(UnkTask *task)
{
    if(!saveMenuHasActiveChildAnimation(task) || (BUTTONS&0x200)) { MESSAGE(5); STATE=8; }
}
/* NON_MATCHING: saveMenuWaitForSaveResultDismissal - timer continuation and status-interruption flag lower differently */
void saveMenuWaitForSaveResultDismissal(UnkTask *task)
{
    s32 valid;
    if(saveMenuHasActiveChildAnimation(task)) return;
    { s32 timer=W->messageTimer; if(timer!=0) W->messageTimer=timer-1; }
    if(W->messageTimer==0 || (BUTTONS&0x300)) { saveMenuShowFileRows(task,1); saveMenuCreateBrightnessFade(task,1); PROGRESS_HIDE(); STATE=22; }
    else if(BUTTONS&0x400) STATE=30;
    STATUS(valid);
}
void saveMenuPollSaveResult(UnkTask *task)
{
    s32 result; u8 selected; Work *work; saveMenuFileRecordView *destination,*source;
    if(!memcardSaveGameUpdate(task,&result)) return;
    if(result==0) {
        selected=W->selectedRecord; destination=&W->records[selected]; source=&W->snapshot;
        memCopy(destination,source,sizeof(*source));
        work=W; work->records[W->selectedRecord].state=1; W->writeDisposition=0; OP_FREE(); MESSAGE(10); SOUND(13);
        PROGRESS_HIDE(); saveMenuCreateBrightnessFade(task,1); CHOICES_HIDE();
        lbl_803475D0=0; lbl_803475E0=0; W->messageTimer=10; STATE=21;
    } else if(result!=-1) {
        work=W; work->records[W->selectedRecord].state=2; W->writeDisposition=0; OP_FREE(); MESSAGE(9); SOUND(3);
        PROGRESS_HIDE(); CHOICES_HIDE(); saveMenuCreateBrightnessFade(task,1); lbl_803475D0=0; lbl_803475E0=0; STATE=23;
    }
}
/* NON_MATCHING: saveMenuWaitForLoadResultDismissal - work-pointer reload and row-loop registers differ after the bounded permuter and three manual trials; behavior reviewed against the original instructions. */
void saveMenuWaitForLoadResultDismissal(UnkTask *task)
{
    Work *work;
    s32 busy=saveMenuHasActiveChildAnimation(task);
    if(busy!=0) return;
    work=W;
    { s32 timer=W->messageTimer; if(timer!=0) W->messageTimer=timer-1; }
    if(W->messageTimer==0 || (BUTTONS&0x300)) {
        work->messageTimer=0; saveMenuCreateBrightnessFade(task,1); PROGRESS_HIDE(); ROWS_HIDE(1);
        X_COMMAND(3,-340.0f,5,15,2); X_COMMAND(4,-340.0f,-1,15,0); STATE=28;
    }
}
void saveMenuPollLoadResult(UnkTask *task)
{
    s32 result,failed=0,corrupt=0;
    u32 checksum;
    Work *work;
    saveMenuPayloadView *save;
    result=memdrvPollCardTransfer(W->channel,task);
    memdrvSetTaskProgress(task,lbl_803081CC[W->channel].bytesTransferred,lbl_803081CC[W->channel].bytesTotal);
    if(result==0) {
        save=&((saveMenuFileBufferView *)W->request->buffer)->save;
        checksum=memdrvCalcXorChecksum((const u32 *)save,0x31FC);
        if(checksum!=save->checksum) {
            work=W; work->cardStatus[W->channel]=3; failed=1; corrupt=1;
        } else {
            memdrvApplyLoadedSaveData((u8 *)save); W->loadSucceeded=1; W->messageTimer=10; MESSAGE(16); SOUND(13);
            CHOICES_HIDE(); OP_FREE(); STATE=19;
        }
    } else if(result!=-1) {
        failed=1; corrupt=0; result=memdrvCardResultToStatus(result);
        work=W; work->cardStatus[W->channel]=result;
    }
    if(failed) {
        if(corrupt) { work=W; work->records[W->selectedRecord].state=2; }
        OP_ERROR();
    }
}

void saveMenuStartFileTransfer(UnkTask *task)
{
    if(saveMenuHasActiveChildAnimation(task)) return;
    if(W->operation==1) {
        if(memdrvStartLoadSaveFile(task)==0) { OP_ERROR(); }
        else STATE=18;
    } else { memdrvResetSaveWriteState(task); STATE=20; }
}
void saveMenuReturnFromFileConfirmation(UnkTask *task)
{
    if(!saveMenuHasActiveChildAnimation(task) || (BUTTONS&0x200)) {
        saveMenuFinishChildAnimations(task); saveMenuDestroyWidgetAtIndex(task,5); saveMenuDestroyWidgetAtIndex(task,6);
        MESSAGE((u8)(W->operation==1?12:5)); STATE=8;
    }
}
/* NON_MATCHING: saveMenuUpdateFileConfirmation - first choice-command scratch registers differ after the bounded permuter and three manual trials; behavior reviewed against the original instructions. */
void saveMenuUpdateFileConfirmation(UnkTask *task)
{
    u32 command,message; s32 status; Work *work; s32 *statuses; memdrvSaveRequest *operation;
    if(INPUT(4) || INPUT(5)) {
        work=W; command=20; work->confirmationChoice++; W->confirmationChoice&=1;
        if(W->confirmationChoice==0) command=21; COMMAND(5,(u16)command,0);
        command=20; if(W->confirmationChoice==1) command=21; COMMAND(6,(u16)command,0);
        SOUND(4); goto status;
    }
    if(BUTTONS&0x200) {
cancel:
        CHOICES_HIDE(); saveMenuShowFileRows(task,1); if(W->operation==0) W->writeDisposition=0; STATE=16; goto status;
    }
    if(BUTTONS&0x100) {
        if(W->confirmationChoice==1) { SOUND(2); goto cancel; }
        if(W->operation==1) {
            X_COMMAND(6,-240.0f,5,26,0); COMMAND(5,24,0); saveMenuCreateBrightnessFade(task,0);
            CHILD(1)->state=1; A(1)->index=1; W->transferProgress=0.0f;
            X_COMMAND(1,160.0f,4,15,0); MESSAGE(37);
        } else {
            SOUND(2); X_COMMAND(6,-240.0f,5,26,0); COMMAND(5,24,0);
            memdrvMakeSaveFileName(W->selectedRecord,lbl_80308178);
            operation=memdrvCreateSaveRequest((u8 *)((saveMenuStateTaskView *)task)->fields.save,W->channel,lbl_80308178);
            W->request=operation; memdrvClearChannelProgress(W->channel); saveMenuCreateBrightnessFade(task,0);
            CHILD(1)->state=1; A(1)->index=0; W->transferProgress=0.0f;
            X_COMMAND(1,160.0f,4,15,0); MESSAGE(8); lbl_803475D0=1; lbl_803475E0=1;
        }
        STATE=17;
    } else if(BUTTONS&0x400) STATE=30;
status:
    status=memdrvProbeCardSlot(W->channel); work=W; work->cardStatus[work->channel]=status;
    work=W;
    if(work->cardStatus[W->channel]!=0) {
        W->writeDisposition=0; if(W->brightness!=1.0f) saveMenuCreateBrightnessFade(task,1);
        PROGRESS_HIDE(); statuses=W->cardStatus;
        message=saveMenuGetCardStatusMessage(W->channel,statuses[W->channel]); MESSAGE((u8)message); SOUND(3); STATE=11;
    }
}
void saveMenuWaitForFileChoices(UnkTask *task)
{
    if(!saveMenuHasActiveChildAnimation(task) || (BUTTONS&0x100)) { saveMenuFinishChildAnimations(task); CHOICES_TOGGLE(); STATE=15; }
}
void saveMenuWaitForReturnToCardSelection(UnkTask *task)
{
    s32 leave=0,rowIndex;
    if(!saveMenuHasActiveChildAnimation(task)) leave=1;
    else if(BUTTONS&0x100) { saveMenuFinishChildAnimations(task); leave=1; }
    if(leave) {
        if(CHILD(5)) { saveMenuDestroyWidgetAtIndex(task,5); saveMenuDestroyWidgetAtIndex(task,6); }
        if(CHILD(7)) for(rowIndex=0;rowIndex<7;rowIndex++) saveMenuDestroyWidgetAtIndex(task,(u16)(rowIndex+7));
        STATE=4;
    }
}
void saveMenuRestoreCardSlotPanels(UnkTask *task)
{
    if(W->channel<2) {
        if(W->channel==0) X_COMMAND(4,-8.0f,5,15,0);
        else { X_COMMAND(3,-8.0f,5,15,3); Y_COMMAND(4,164.0f,-1,15,0); }
        STATE=13;
    }
}
/* NON_MATCHING: saveMenuUpdateCardStatusPrompt - pending-message and conditional child-group exit branches differ */
void saveMenuUpdateCardStatusPrompt(UnkTask *task)
{
    u8 pending;
    saveMenuDrawMessagePrompt(CHILD(0));
    if(W->cardStatus[W->channel]!=1 && memdrvProbeCardSlot(W->channel)==1) {
        W->cardStatus[W->channel]=1; SOUND(3); MESSAGE(4); W->pendingMessage=0;
    }
    if(BUTTONS&0x100) {
        if(W->pendingMessage!=0) { pending=W->pendingMessage; MESSAGE(pending); W->pendingMessage=0; return; }
        if(W->brightness!=1.0f) saveMenuCreateBrightnessFade(task,1);
        if(CHILD(5)) CHOICES_HIDE();
        if(CHILD(7)) ROWS_HIDE(0);
        STATE=12;
    }
}
/* NON_MATCHING: saveMenuWaitForFileScroll - idle/directional skip and post-flush status Boolean layout differs */
void saveMenuWaitForFileScroll(UnkTask *task)
{
    s32 valid;
    if(!saveMenuHasActiveChildAnimation(task) || INPUT(4) || INPUT(5)) { ROWS_STOP(); STATE=9; STATUS(valid); }
}
/* NON_MATCHING: saveMenuUpdateFileSelection - date/frame capture, seven-record branches and choice factories schedule differently */
void saveMenuUpdateFileSelection(UnkTask *task)
{
    s32 valid; u32 time;
    STATUS(valid); if(!valid) return;
    saveMenuDrawScrollArrows(task);
    if(BUTTONS&0x200) { ROWS_STOP(); ROWS_HIDE(0); STATE=12; }
    else if(BUTTONS&0x100) {
        ROWS_STOP();
        if(W->operation==1) {
            if(W->records[W->selectedRecord].state==1) {
                ROWS_HIDE(1); SOUND(2); MESSAGE(14); W->confirmationChoice=0; CHOICES_SHOW(); STATE=14;
            } else SOUND(3);
        } else {
            dateGetCurrent(&lbl_80308198);
            W->snapshot.savedAt.year=lbl_80308198.year;
            W->snapshot.savedAt.month=lbl_80308198.month;
            W->snapshot.savedAt.day=lbl_80308198.day;
            W->snapshot.savedAt.hour=lbl_80308198.hour;
            W->snapshot.savedAt.minute=lbl_80308198.minute;
            W->snapshot.savedAt.second=lbl_80308198.second;
            W->snapshot.savedAt.weekday=lbl_80308198.weekday;
            time=mainGetPlayTimeSeconds(); W->snapshot.elapsedSeconds=time;
            ((saveMenuStateTaskView *)task)->fields.save->elapsedSeconds=time;
            switch(W->records[W->selectedRecord].state) {
            case 0:
                ROWS_HIDE(1); W->confirmationChoice=0; CHOICES_SHOW(); W->writeDisposition=1; MESSAGE(6); SOUND(2); STATE=14; break;
            case 1: case 2: case 4:
                ROWS_HIDE(1); W->confirmationChoice=0; CHOICES_SHOW(); W->writeDisposition=2; MESSAGE(7); SOUND(2); STATE=14; break;
            case 3: SOUND(3); break;
            }
        }
    } else if(BUTTONS&0x400) STATE=30;
    else saveMenuUpdateFileCursor(task,10);
}
/* NON_MATCHING: saveMenuWaitForFileRows - status result and idle-to-selection conditional lower differently */
void saveMenuWaitForFileRows(UnkTask *task)
{
    s32 valid; STATUS(valid);
    if(valid) { if(saveMenuHasActiveChildAnimation(task)==0) STATE=9; }
}
/* NON_MATCHING: saveMenuPollFileScanResult - completion gate and four status/mode/file branches use different registers */
void saveMenuPollFileScanResult(UnkTask *task)
{
    u8 active=W->scanDone!=0;
    if(active==0) return;
    if(W->cardStatus[W->channel]!=0) {
        SOUND(3); PROGRESS_HIDE(); saveMenuCreateBrightnessFade(task,1);
        MESSAGE(saveMenuGetCardStatusMessage(W->channel,W->cardStatus[W->channel])); STATE=23;
    } else if(W->operation==1) {
        saveMenuSelectNewestSave(task); saveMenuShowFileRows(task,0); saveMenuCreateBrightnessFade(task,1); PROGRESS_HIDE(); W->writeDisposition=0; STATE=8;
    } else if(W->availableRecordCount) {
        MESSAGE(5); saveMenuShowFileRows(task,0); W->writeDisposition=0; saveMenuCreateBrightnessFade(task,1); PROGRESS_HIDE(); STATE=8;
    } else {
        W->cardStatus[W->channel]=6; MESSAGE(saveMenuGetCardStatusMessage(W->channel,W->cardStatus[W->channel]));
        W->pendingMessage=3; SOUND(3); saveMenuCreateBrightnessFade(task,1); PROGRESS_HIDE(); STATE=11;
    }
}
/* NON_MATCHING: saveMenuStartFileScan - status/idle checks and list factory return have different live ranges */
void saveMenuStartFileScan(UnkTask *task)
{
    UnkTask *created; s32 valid; STATUS(valid);
    if(valid && !saveMenuHasActiveChildAnimation(task)) {
        MESSAGE(17); W->selectedRecord=0; W->cursorRow=0; W->scrollOffset=0;
        created=memdrvCreateSaveScanTask(task); W->scanTask=created; STATE=7;
    }
}
/* NON_MATCHING: saveMenuShowScanProgress - channel gates and progress animation setup schedule differently */
void saveMenuShowScanProgress(UnkTask *task)
{
    s32 valid; STATUS(valid);
    if(valid && saveMenuHasActiveChildAnimation(task)==0 && (u32)W->channel<=1) {
        if(W->channel==1) Y_COMMAND(4,100.0f,4,15,0);
        CHILD(1)->state=1; A(1)->index=1; W->transferProgress=0.0f;
        X_COMMAND(1,160.0f,4,15,0); saveMenuCreateBrightnessFade(task,0); STATE=6;
    }
}
void saveMenuUpdateCardSelection(UnkTask *task)
{
    s32 message;
    if(W->brightness!=1.0f) saveMenuCreateBrightnessFade(task,1);
    if(saveMenuHasActiveChildAnimation(task)) return;
    CHANNELS_UPDATE();
    if(INPUT(4) || INPUT(5)) {
        if(W->insertedCardCount==2) { SOUND(4); W->channel++; W->channel&=1; }
    } else if(BUTTONS&0x100) {
        if(W->insertedCardCount==0) { SOUND(3); return; }
        if(W->channel==2) goto cancel;
        SOUND(2);
        if(W->channel==0) { COMMAND(3,20,0); X_COMMAND(4,-340.0f,5,15,0); }
        else { X_COMMAND(3,-340.0f,5,15,0); COMMAND(4,20,0); }
        MESSAGE(17); STATE=5;
    } else if(BUTTONS&0x200) {
cancel:
        COMMAND(3,20,0); COMMAND(4,20,0); STATE=28;
    } else if(BUTTONS&0x400) STATE=30;
    else { saveMenuUpdateCardHighlights(task); message=W->insertedCardCount ? (u8)(W->operation==0?1:11) : 4; MESSAGE(message); }
}
void saveMenuWaitForCardPanels(UnkTask *task)
{
    u32 message; s32 choice;
    if(!saveMenuHasActiveChildAnimation(task) || (BUTTONS&0x100)) { saveMenuFinishChildAnimations(task); STATE=4; }
    else if(BUTTONS&0x400) STATE=30;
    CHANNELS_UPDATE();
    if(W->insertedCardCount) { choice=W->operation==0?1:11; message=choice; }
    else message=4;
    MESSAGE(message);
}
void saveMenuCreateWidgets(UnkTask *task)
{
    Child *created; s32 message;
    if(lbl_80347508) return;
    created=saveMenuCreateMessagePanel(task); CHILD(0)=created;
    menuAnimSetMoveTarget(A(0),6,4,24.0f,384.0f); COMMAND(0,15,0);
    created=saveMenuCreateTitlePanel(task,W->operation==1); CHILD(2)=created;
    X_COMMAND(2,-8.0f,-1,15,0);
    created=saveMenuCreateCardSlotPanel(task,0); CHILD(3)=created; X_COMMAND(3,-8.0f,4,15,2);
    created=saveMenuCreateCardSlotPanel(task,1); CHILD(4)=created; X_COMMAND(4,-8.0f,4,15,4);
    created=saveMenuCreateProgressPanel(task); CHILD(1)=created;
    CHANNELS_UPDATE(); message=W->operation==0?1:11;
    if(W->cardStatus[0]==0) W->channel=0;
    else if(W->cardStatus[1]==0) W->channel=1;
    else { W->channel=2; message=4; }
    MESSAGE(message); STATE=3;
}
void saveMenuInitializeResources(UnkTask *task)
{
    UnkTask *created;
    if(W->operation==1 && lbl_80347508) return;
    memDrvLoadBannerAndIconTpl();
    if(W->operation==1 && W->captureProvided==0) texEnsureScreenCapture(0);
    saveMenuLoadSpriteResources();
    if(W->operation==0) { if(W->locationId>=60) saveMenuLoadLocationMap(task); saveMenuBuildSaveSnapshot(task); }
    created=saveMenuCreateBackground(task); W->backgroundTask=created;
    wshopResetButtonRepeat(); fadeInitTasks(); fadeSetOpaque(); fadeStartIn(8.0f); STATE=2;
}
void saveMenuBegin(UnkTask *task)
{
    if(W->operation==1) fadeStartOut(8.0f);
    else { menuBeginDrawing(); W->insertedCardCount=255; }
    STATE=1;
}
/* NON_MATCHING: saveMenuUpdateFileCursor - two seven-row scroll loops and selected-record message use different registers */
void saveMenuUpdateFileCursor(UnkTask *task,s32 scrollWaitState)
{
    s32 rowIndex,message; f32 distance=110.0f; Animation *animation; f32 y;
    if(INPUT(4)) {
        if(W->cursorRow==0) {
            if(W->scrollOffset!=0) {
                W->scrollOffset--;
                for(rowIndex=0;rowIndex<7;rowIndex++) { animation=A(rowIndex+7); y=distance+animation->y; menuAnimSetMoveTargetY(animation,6,-1,y); COMMAND(rowIndex+7,15,0); }
                SOUND(4); STATE=scrollWaitState;
            }
        } else { SOUND(4); W->cursorRow--; }
    } else if(INPUT(5)) {
        if(W->cursorRow==2) {
            if(W->scrollOffset!=4) {
                W->scrollOffset++;
                for(rowIndex=0;rowIndex<7;rowIndex++) { animation=A(rowIndex+7); y=animation->y-distance; menuAnimSetMoveTargetY(animation,6,-1,y); COMMAND(rowIndex+7,15,0); }
                SOUND(4); STATE=scrollWaitState;
            }
        } else { SOUND(4); W->cursorRow++; }
    }
    W->selectedRecord=W->cursorRow+W->scrollOffset;
    if(W->operation==1) {
        switch(W->records[W->selectedRecord].state) { case 2: case 4: message=13; break; default: message=12; break; }
    } else message=5;
    MESSAGE(message);
}
#define ROWS_SHOW(skip,delay) do { \
    s32 rowIndex=0; const LayoutEntry *entry=saveMenuFileRowTransitions.rows; \
    const f32 *position=&saveMenuFileRowYPositions[4-W->scrollOffset]; Child *created; f32 y; \
    do { \
        if(!((skip) && rowIndex==W->selectedRecord)) { \
            if(!CHILD(entry->widgetIndex)) { \
                created=saveMenuCreateFileRow(task,entry->recordIndex); y=*position; CHILD(entry->widgetIndex)=created; \
                A(entry->widgetIndex)->targetY=y; A(entry->widgetIndex)->y=y; \
            } \
            X(entry->widgetIndex,336.0f,4); COMMAND(entry->widgetIndex,15,entry->delay); \
        } \
        entry++; position++; rowIndex++; \
    } while(rowIndex<7); \
} while(0)
/* NON_MATCHING: saveMenuShowFileRows - two seven-row setup loops retain different table/position cursor registers */
void saveMenuShowFileRows(UnkTask *task,s32 keepSelectedRow)
{
    if((u8)keepSelectedRow==0) ROWS_SHOW(0,enterDelay);
    else ROWS_SHOW(1,restoreDelay);
}
/* NON_MATCHING: saveMenuSelectNewestSave - date-copy stack layout and latest-slot switch use different temporaries */
void saveMenuSelectNewestSave(UnkTask *task)
{
    Date latest,candidate; s32 recordIndex,selected=0;
    W->scrollOffset=0; W->cursorRow=0; W->selectedRecord=0;
    latest.year=0; latest.unk8=0; latest.weekday=0; latest.second=0;
    latest.minute=0; latest.hour=0; latest.day=0; latest.month=0;
    for(recordIndex=0;recordIndex<7;recordIndex++) if(W->records[recordIndex].state==1) {
        candidate.year=W->records[recordIndex].savedAt.year; candidate.month=W->records[recordIndex].savedAt.month;
        candidate.day=W->records[recordIndex].savedAt.day; candidate.hour=W->records[recordIndex].savedAt.hour;
        candidate.minute=W->records[recordIndex].savedAt.minute; candidate.second=W->records[recordIndex].savedAt.second;
        candidate.weekday=W->records[recordIndex].savedAt.weekday; candidate.unk8=0;
        if(dateCompare(&candidate,&latest)>=0) { latest=candidate; selected=recordIndex; }
    }
    switch(selected) {
    default: case 0: W->scrollOffset=0; W->cursorRow=0; break;
    case 1: W->scrollOffset=1; W->cursorRow=0; break;
    case 2: W->scrollOffset=2; W->cursorRow=0; break;
    case 3: W->scrollOffset=3; W->cursorRow=0; break;
    case 4: W->scrollOffset=4; W->cursorRow=0; break;
    case 5: W->scrollOffset=4; W->cursorRow=1; break;
    case 6: W->scrollOffset=4; W->cursorRow=2; break;
    }
    W->selectedRecord=W->scrollOffset+W->cursorRow;
}
void saveMenuDrawScrollArrows(UnkTask *task)
{
    saveMenuArrowDraw draw; saveMenuArrowDraw *descriptor=&draw;
    /* Flag 1 leaves the unknown word unused by the full draw helper. */
    descriptor->texture=lbl_803082D0.arrowTexture; descriptor->brightness=1.0f; descriptor->alpha=W->brightness;
    descriptor->scaleX=1.0f; descriptor->scaleY=1.0f; descriptor->flags=1;
    if(W->scrollOffset!=0) {
        descriptor->sprite=spriteImageArchiveGetImage(lbl_803082D0.arrowSprites,15); descriptor->x=480.0f;
        descriptor->y=40.0f; descriptor->depth=-4400.0f; descriptor->orientation=1; drawScaledSpriteGroup(&draw);
    }
    if(W->scrollOffset!=4) {
        descriptor->sprite=spriteImageArchiveGetImage(lbl_803082D0.arrowSprites,16); descriptor->x=480.0f;
        descriptor->y=360.0f; descriptor->depth=-4399.9f; descriptor->orientation=1; drawScaledSpriteGroup(&draw);
    }
}
/* NON_MATCHING: saveMenuUpdateCardHighlights - two-channel availability flags and highlight command branches lower differently */
void saveMenuUpdateCardHighlights(UnkTask *task)
{
    s32 first=0,second=0;
    if(W->channel==2) {
        if(W->cardStatus[1]!=1) { W->channel=1; second=1; }
        if(W->cardStatus[0]!=1) { W->channel=0; first=1; }
    } else {
        if(W->cardStatus[0]!=1) first=1;
        else if(W->cardStatus[1]!=1) W->channel=1;
        if(W->cardStatus[1]!=1) second=1;
        else if(W->cardStatus[0]!=1) W->channel=0;
    }
    COMMAND(3,first?(W->channel==0?21:20):20,0);
    COMMAND(4,second?(W->channel==1?21:20):20,0);
}
#define CHILDREN_CLEAR() do { \
    CHILD(0)=0; CHILD(1)=0; CHILD(2)=0; CHILD(3)=0; CHILD(4)=0; CHILD(5)=0; \
    CHILD(6)=0; CHILD(7)=0; CHILD(8)=0; CHILD(9)=0; CHILD(10)=0; CHILD(11)=0; \
    CHILD(12)=0; CHILD(13)=0; CHILD(14)=0; CHILD(15)=0; \
} while(0)
/* NON_MATCHING: saveMenuCreateSaveTask - factory epilogue restores LR and saved registers in different order */
UnkTask *saveMenuCreateSaveTask(UnkTask *parent,s32 locationId)
{
    UnkTask *task; Work *work;
    lbl_803473C4=0; task=taskCreateAfterParent(parent,saveMenuUpdate); work=fn_801E1A74(1,sizeof(Work)); task->unk24=work;
    W->operation=0; W->brightness=1.0f; W->locationId=locationId; CHILDREN_CLEAR(); W->captureProvided=0;
    return task;
}
/* NON_MATCHING: saveMenuCreateLoadTask - load factory guard and flag-byte live ranges schedule differently */
UnkTask *saveMenuCreateLoadTask(UnkTask *parent,s32 captureProvided)
{
    UnkTask *task; Work *work; u8 providedCapture=captureProvided;
    lbl_803473C4=0; if(!lbl_80347568) return 0;
    task=taskCreateAfterParent(parent,saveMenuUpdate); work=fn_801E1A74(1,sizeof(Work)); task->unk24=work;
    W->operation=1; W->brightness=1.0f; CHILDREN_CLEAR(); W->loadSucceeded=0; W->captureProvided=providedCapture;
    return task;
}

const f32 saveMenuLowerArrowDepthPool[2]={-4399.9f,0.0f};

#pragma dont_inline reset
