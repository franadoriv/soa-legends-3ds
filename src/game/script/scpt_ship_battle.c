/* UNIT_STATUS: Matching */
#include "game/script/scpt_ship_battle.h"
#ifdef PORT_GUEST
#include "port_naval.h"
#endif

/* [V] scptAnarize returns a single-precision value and advances the cursor.
 * These declarations are local proposals for the lead's shared script API. */
extern f32 scptAnarize(f32 **);
extern void scptExecShipBattleHook(f32 *);
extern void sbMenuHideTurnHud(void);
extern void sbMenuShowTurnHud(void);
extern void sbSetMenuRows(s32, s32);
extern void sbSetCameraGroup(s32 *);
extern void sbSetSceneRoute(s32 *);
extern void sbDefineCamera(scptSbCameraDefinitionOperands *);
extern void sbSetCameraPhaseTable(s32 *);
extern void sbExitToScript(void *);
extern void sbReturnToFieldScript(void);
extern void sbEnterBattleScript(void *);
extern void sbDisableCameraMotion(void);
extern void sbEnableCameraMotion(void);
extern void sbExportFrameToScript(void);
extern void fn_80148188(s32);
extern void fn_8014818C(u16, s32);
extern void fn_80147DC8(s32, s32);
extern void fn_80147EA4(s32);
extern void fn_80147EA8(s32);
extern void sbGetInfo(s32);
extern void sbSetCurrentScene(s32);
extern void sbSceneTableEnd(s32);
extern void sbSceneTableStart(s32);
extern void sbStopClock(void);
extern void sbRunClock(void);
extern void sbBeginCommandMenu(void);
extern void SbCommandEnemy(s32, s32, s32, s32, s32);
extern void sbSetCameraRootTasks(s32, s32);
extern void sbSetShipOrCameraPath(u16, s32);
extern void sbSetMenuOptions(scptSbMenuOptionOperands *);
extern void SbScene(scptSbSceneOperands *);

/* [V] The reference pool contains the maximum finite float and four zero
 * padding bytes. The sentinel consumes one word without evaluation and yields
 * INT_MAX; every other integer operand uses scptAnarize and truncation. */
__declspec(section ".sdata2") const f32 scptSbDefaultIntegerSentinel[2] = {
    3.4028234663852886e38f, 0.0f
};
#define READ_S32() (scptSbDefaultIntegerSentinel[0] == *cursor ? \
                    (cursor++, 0x7FFFFFFF) : (s32)scptAnarize(&cursor))

s32 scptCmdSbCallHook(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    f32 *hookOperands;
    s32 operandIndex;
    s32 operandCount;
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        hookOperands = cursor;
        operandCount = *(s32 *)cursor++;
        for (operandIndex = 0; operandIndex < operandCount; operandIndex++) {
            if (scptSbDefaultIntegerSentinel[0] == *cursor) {
                cursor++;
            } else {
                scptAnarize(&cursor);
            }
        }
        scptExecShipBattleHook(hookOperands);
        command->cursor = cursor;
        return 0;
    }
    return 1;
}

s32 scptCmdSbHideTurnHud(u32 flags, scptSbCommandRecordView *command)
{
    if (flags & 1) {
        command->cursor++;
        sbMenuHideTurnHud();
        return 0;
    }
    return 1;
}

s32 scptCmdSbShowTurnHud(u32 flags, scptSbCommandRecordView *command)
{
    if (flags & 1) {
        command->cursor++;
#ifdef PORT_GUEST
        if (!port_naval_scene()) /* a match's turns have a chart of their own; this one came in for a frame as each ended */
#endif
        sbMenuShowTurnHud();
        return 0;
    }
    return 1;
}

s32 scptCmdSbSetMenuRows(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    s32 primaryRowIndex;
    s32 secondaryRowIndex;
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        primaryRowIndex = READ_S32();
        secondaryRowIndex = READ_S32();
        sbSetMenuRows(primaryRowIndex, secondaryRowIndex);
        command->cursor = cursor;
        return 0;
    }
    return 1;
}

s32 scptCmdSbSetCameraGroup(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    s32 groupOperands[14];
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        groupOperands[0] = READ_S32();
        groupOperands[1] = READ_S32();
        groupOperands[2] = READ_S32();
        groupOperands[3] = READ_S32();
        groupOperands[4] = READ_S32();
        groupOperands[5] = READ_S32();
        groupOperands[6] = READ_S32();
        groupOperands[7] = READ_S32();
        groupOperands[8] = READ_S32();
        groupOperands[9] = READ_S32();
        groupOperands[10] = READ_S32();
        groupOperands[11] = READ_S32();
        groupOperands[12] = READ_S32();
        groupOperands[13] = READ_S32();
        command->cursor = cursor;
        sbSetCameraGroup(groupOperands);
        return 0;
    }
    return 1;
}

s32 scptCmdSbSetSceneRoute(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    s32 routeOperands[7];
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        routeOperands[0] = READ_S32();
        routeOperands[1] = READ_S32();
        routeOperands[2] = READ_S32();
        routeOperands[3] = READ_S32();
        routeOperands[4] = READ_S32();
        routeOperands[5] = READ_S32();
        routeOperands[6] = READ_S32();
        command->cursor = cursor;
        sbSetSceneRoute(routeOperands);
        return 0;
    }
    return 1;
}

s32 scptCmdSbDefineCamera(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    scptSbCameraDefinitionOperands cameraOperands;
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        cameraOperands.selectors[0] = READ_S32();
        cameraOperands.selectors[1] = READ_S32();
        cameraOperands.selectors[2] = READ_S32();
        cameraOperands.selectors[3] = READ_S32();
        cameraOperands.selectors[4] = READ_S32();
        cameraOperands.motionParameters[0] = scptAnarize(&cursor);
        cameraOperands.motionParameters[1] = scptAnarize(&cursor);
        cameraOperands.motionParameters[2] = scptAnarize(&cursor);
        cameraOperands.motionParameters[3] = scptAnarize(&cursor);
        cameraOperands.motionParameters[4] = scptAnarize(&cursor);
        cameraOperands.motionParameters[5] = scptAnarize(&cursor);
        cameraOperands.motionParameters[6] = scptAnarize(&cursor);
        cameraOperands.motionParameters[7] = scptAnarize(&cursor);
        cameraOperands.motionParameters[8] = scptAnarize(&cursor);
        cameraOperands.motionParameters[9] = scptAnarize(&cursor);
        cameraOperands.motionParameters[10] = scptAnarize(&cursor);
        cameraOperands.motionParameters[11] = scptAnarize(&cursor);
        cameraOperands.motionParameters[12] = scptAnarize(&cursor);
        cameraOperands.motionParameters[13] = scptAnarize(&cursor);
        cameraOperands.motionParameters[14] = scptAnarize(&cursor);
        cameraOperands.motionParameters[15] = scptAnarize(&cursor);
        cameraOperands.motionParameters[16] = scptAnarize(&cursor);
        cameraOperands.motionParameters[17] = scptAnarize(&cursor);
        cameraOperands.motionParameters[18] = scptAnarize(&cursor);
        cameraOperands.motionParameters[19] = scptAnarize(&cursor);
        command->cursor = cursor;
        sbDefineCamera(&cameraOperands);
        return 0;
    }
    return 1;
}

s32 scptCmdSbSetCameraPhaseTable(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    s32 phaseTableOperands[25];
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        phaseTableOperands[0] = READ_S32();
        phaseTableOperands[1] = READ_S32();
        phaseTableOperands[2] = READ_S32();
        phaseTableOperands[3] = READ_S32();
        phaseTableOperands[4] = READ_S32();
        phaseTableOperands[5] = READ_S32();
        phaseTableOperands[6] = READ_S32();
        phaseTableOperands[7] = READ_S32();
        phaseTableOperands[8] = READ_S32();
        phaseTableOperands[9] = READ_S32();
        phaseTableOperands[10] = READ_S32();
        phaseTableOperands[11] = READ_S32();
        phaseTableOperands[12] = READ_S32();
        phaseTableOperands[13] = READ_S32();
        phaseTableOperands[14] = READ_S32();
        phaseTableOperands[15] = READ_S32();
        phaseTableOperands[16] = READ_S32();
        phaseTableOperands[17] = READ_S32();
        phaseTableOperands[18] = READ_S32();
        phaseTableOperands[19] = READ_S32();
        phaseTableOperands[20] = READ_S32();
        phaseTableOperands[21] = READ_S32();
        phaseTableOperands[22] = READ_S32();
        phaseTableOperands[23] = READ_S32();
        phaseTableOperands[24] = READ_S32();
        command->cursor = cursor;
        sbSetCameraPhaseTable(phaseTableOperands);
        return 0;
    }
    return 1;
}

s32 scptCmdSbExitToScript(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    void *scriptName;
    if (flags & 1) {
        cursor = command->cursor + 1;
        scriptName = (u8 *)cursor + *(s32 *)cursor;
        cursor++;
        command->cursor = cursor;
        sbExitToScript(scriptName);
        return 0;
    }
    return 1;
}

s32 scptCmdSbReturnToFieldScript(u32 flags, scptSbCommandRecordView *command)
{
    if (flags & 1) {
        command->cursor++;
        sbReturnToFieldScript();
        return 0;
    }
    return 1;
}

s32 scptCmdSbEnterBattleScript(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    void *scriptName;
    if (flags & 1) {
        cursor = command->cursor + 1;
        scriptName = (u8 *)cursor + *(s32 *)cursor;
        cursor++;
        command->cursor = cursor;
        sbEnterBattleScript(scriptName);
        return 0;
    }
    return 1;
}

s32 scptCmdSbDisableCameraMotion(u32 flags, scptSbCommandRecordView *command)
{
    if (flags & 1) {
        command->cursor++;
        sbDisableCameraMotion();
        return 0;
    }
    return 1;
}

s32 scptCmdSbEnableCameraMotion(u32 flags, scptSbCommandRecordView *command)
{
    if (flags & 1) {
        command->cursor++;
        sbEnableCameraMotion();
        return 0;
    }
    return 1;
}

s32 scptCmdSbGetFrame(u32 flags, scptSbCommandRecordView *command)
{
    if (flags & 1) {
        command->cursor++;
        sbExportFrameToScript();
        return 0;
    }
    return 1;
}

s32 fn_80214AA0(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    s32 value;
    /* [V] Unlike the other wrappers, the inactive path also returns zero. */
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        value = READ_S32();
        command->cursor = cursor;
        fn_80148188(value);
    }
    return 0;
}

s32 fn_80214B28(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    u16 first;
    s32 second;
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        first = READ_S32();
        second = READ_S32();
        command->cursor = cursor;
        fn_8014818C(first, second);
        return 0;
    }
    return 1;
}

s32 fn_80214C04(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    s32 first;
    s32 second;
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        first = READ_S32();
        second = READ_S32();
        command->cursor = cursor;
        fn_80147DC8(first, second);
        return 0;
    }
    return 1;
}

s32 fn_80214CDC(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    s32 value;
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        value = READ_S32();
        command->cursor = cursor;
        fn_80147EA4(value);
        return 0;
    }
    return 1;
}

s32 fn_80214D6C(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    s32 value;
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        value = READ_S32();
        command->cursor = cursor;
        fn_80147EA8(value);
        return 0;
    }
    return 1;
}

s32 scptCmdSbGetInfo(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    s32 shipId;
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        shipId = READ_S32();
        command->cursor = cursor;
        sbGetInfo(shipId);
        return 0;
    }
    return 1;
}

s32 scptCmdSbSetCurrentScene(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    s32 sceneIndex;
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        sceneIndex = READ_S32();
        command->cursor = cursor;
        sbSetCurrentScene(sceneIndex);
        return 0;
    }
    return 1;
}

s32 scptCmdSbSceneTableEnd(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    s32 sceneIndex;
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        sceneIndex = READ_S32();
        command->cursor = cursor;
        sbSceneTableEnd(sceneIndex);
        return 0;
    }
    return 1;
}

s32 scptCmdSbSceneTableStart(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    s32 sceneIndex;
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        sceneIndex = READ_S32();
        command->cursor = cursor;
        sbSceneTableStart(sceneIndex);
        return 0;
    }
    return 1;
}

s32 scptCmdSbStopClock(u32 flags, scptSbCommandRecordView *command)
{
    if (flags & 1) {
        command->cursor++;
        sbStopClock();
        return 0;
    }
    return 1;
}

s32 scptCmdSbRunClock(u32 flags, scptSbCommandRecordView *command)
{
    if (flags & 1) {
        command->cursor++;
        sbRunClock();
        return 0;
    }
    return 1;
}

s32 scptCmdSbBeginCommandMenu(u32 flags, scptSbCommandRecordView *command)
{
    if (flags & 1) {
        command->cursor++;
        sbBeginCommandMenu();
        return 0;
    }
    return 1;
}

s32 scptCmdSbCommandEnemy(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    s32 phaseSlot, commandKind, commandMode, parameter, end;
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        phaseSlot = READ_S32();
        commandKind = READ_S32();
        commandMode = READ_S32();
        parameter = READ_S32();
        end = READ_S32();
        command->cursor = cursor;
        SbCommandEnemy(phaseSlot, commandKind, commandMode, parameter, end);
        return 0;
    }
    return 1;
}

s32 scptCmdSbSetCameraRootTasks(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    /* [I] Target long is 32 bits; this shape retains the conversion temporary. */
    long parentTaskId;
    s32 rootTaskId;
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        parentTaskId = READ_S32();
        rootTaskId = READ_S32();
        command->cursor = cursor;
        sbSetCameraRootTasks(parentTaskId, rootTaskId);
        return 0;
    }
    return 1;
}

s32 scptCmdSbSetShipOrCameraPath(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    u16 shipId;
    s32 pathTaskId;
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        shipId = READ_S32();
        pathTaskId = READ_S32();
        command->cursor = cursor;
        sbSetShipOrCameraPath(shipId, pathTaskId);
        return 0;
    }
    return 1;
}

s32 scptCmdSbSetMenuOptions(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    scptSbMenuOptionOperands menuOperands;
    s32 optionIndex;
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        menuOperands.startIndex = READ_S32();
        for (optionIndex = 0; optionIndex < 8; optionIndex++) {
            menuOperands.optionValues[optionIndex] = READ_S32();
            menuOperands.optionTypes[optionIndex] = READ_S32();
        }
        command->cursor = cursor;
        sbSetMenuOptions(&menuOperands);
        return 0;
    }
    return 1;
}

s32 scptCmdSbScene(u32 flags, scptSbCommandRecordView *command)
{
    f32 *cursor;
    scptSbSceneOperands sceneOperands;
    if (flags & 1) {
        cursor = command->cursor;
        cursor++;
        sceneOperands.unk0[0] = (u16)READ_S32();
        sceneOperands.unk0[1] = READ_S32();
        sceneOperands.unk0[2] = READ_S32();
        sceneOperands.unk0[3] = READ_S32();
        sceneOperands.unk0[4] = READ_S32();
        sceneOperands.unk0[5] = READ_S32();
        sceneOperands.unk0[6] = READ_S32();
        sceneOperands.unk0[7] = READ_S32();
        sceneOperands.unk0[8] = (u16)READ_S32();
        sceneOperands.combatModifiers[0] = READ_S32();
        sceneOperands.combatModifiers[1] = READ_S32();
        sceneOperands.combatModifiers[2] = READ_S32();
        sceneOperands.combatModifiers[3] = READ_S32();
        sceneOperands.unk2C[0] = scptAnarize(&cursor);
        sceneOperands.unk2C[1] = scptAnarize(&cursor);
        sceneOperands.unk2C[2] = scptAnarize(&cursor);
        sceneOperands.unk2C[3] = scptAnarize(&cursor);
        sceneOperands.unk3C[0] = READ_S32();
        sceneOperands.unk3C[1] = READ_S32();
        command->cursor = cursor;
        SbScene(&sceneOperands);
        return 0;
    }
    return 1;
}


