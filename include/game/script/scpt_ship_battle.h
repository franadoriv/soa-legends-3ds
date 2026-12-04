#ifndef GAME_SCRIPT_SCPT_SHIP_BATTLE_H
#define GAME_SCRIPT_SCPT_SHIP_BATTLE_H

#include "types.h"

/* [V] All 31 callbacks access only the script cursor at +0x1C.
 * [I] Partial layouts, not recovered original declarations. */
typedef struct scptSbCommandRecordView {
    u8 unk0[0x1C];
    f32 *cursor;
} scptSbCommandRecordView;

/* [V] Stack stores and the consuming functions establish these field widths. */
typedef struct scptSbCameraDefinitionOperands {
    s32 selectors[5];
    f32 motionParameters[20];
} scptSbCameraDefinitionOperands;

typedef struct scptSbMenuOptionOperands {
    s32 startIndex;
    u8 optionValues[8];
    u8 optionTypes[8];
} scptSbMenuOptionOperands;

typedef struct scptSbSceneOperands {
    s32 unk0[9];
    u16 combatModifiers[4];
    f32 unk2C[4];
    u16 unk3C[2];
} scptSbSceneOperands;

s32 scptCmdSbCallHook(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbHideTurnHud(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbShowTurnHud(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbSetMenuRows(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbSetCameraGroup(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbSetSceneRoute(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbDefineCamera(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbSetCameraPhaseTable(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbExitToScript(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbReturnToFieldScript(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbEnterBattleScript(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbDisableCameraMotion(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbEnableCameraMotion(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbGetFrame(u32 flags, scptSbCommandRecordView *command);
s32 fn_80214AA0(u32 flags, scptSbCommandRecordView *command);
s32 fn_80214B28(u32 flags, scptSbCommandRecordView *command);
s32 fn_80214C04(u32 flags, scptSbCommandRecordView *command);
s32 fn_80214CDC(u32 flags, scptSbCommandRecordView *command);
s32 fn_80214D6C(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbGetInfo(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbSetCurrentScene(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbSceneTableEnd(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbSceneTableStart(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbStopClock(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbRunClock(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbBeginCommandMenu(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbCommandEnemy(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbSetCameraRootTasks(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbSetShipOrCameraPath(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbSetMenuOptions(u32 flags, scptSbCommandRecordView *command);
s32 scptCmdSbScene(u32 flags, scptSbCommandRecordView *command);

#endif

