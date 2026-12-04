#include "game/system/pad.h"

#pragma common off
#pragma explicit_zero_data off

extern padRumbleState lbl_80311C30;
extern UnkControllerState lbl_80311C4C[4];
extern padRawStatus lbl_80311CBC[4];
extern padRawStatus lbl_80311CEC[4];
extern UnkControllerState lbl_80311D1C;
extern UnkControllerState lbl_80311A44;
extern s8 lbl_80311A14[4][12];
extern s32 lbl_80311A00[5];
extern u8 lbl_80310B3C[];
extern s32 lbl_80347578;
extern s32 lbl_8034757C;

extern void PADControlMotor(s32, u32);
extern u32 PADRead(padRawStatus *);
extern void PADClampCircle(padRawStatus *);
extern s32 PADReset(u32);
extern s32 PADRecalibrate(u32);
extern s32 PADInit(void);
extern u32 OSGetTick(void);
extern void *memset(void *, s32, u32);
extern void *memcpy(void *, const void *, u32);
extern f32 fn_80291A5C(f32);
extern f64 atan2(f64, f64);

s32 padDefaultButtonMasks[5] = {0x100, 0x200, 0x40, 0x20, 0x800};
s32 padRumbleDutyRates[9] = {0, 25, 30, 35, 40, 44, 48, 50, 0};
u32 padPreviousStickDirections = 0;
s32 padStartZMirroringEnabled = 0;
padRawStatus *padPreviousRawStatus = 0;
padRawStatus *padCurrentRawStatus = 0;
s32 padActiveChannelLock[2];

const f32 padNegativeOne[1] = {-1.0f};
const f32 padStickOutputScale[1] = {128.0f};
const f32 padStickInputScale[1] = {56.0f};
const f32 padZero[1] = {0.0f};
const f32 padRadiansToAngleUnits[1] = {10430.381f};
const f32 padStickDeadzoneAngle[1] = {-2.0f};
const f32 padAngleUnitsToDegrees[2] = {0.0054931640625f, 0.0f};
const f64 padSignedIntToDoubleBias[1] = {4503601774854144.0};

s32 padRumbleStop(s32 channel)
{
    if (lbl_80311C30.motorAvailable == 0) {
        return -2;
    }
    if (lbl_80311C30.active != 0) {
        PADControlMotor(channel, 0);
        lbl_80311C30.active = 0;
        lbl_80311C30.durationTicks = 0;
        lbl_80311C30.dutyAccumulator = 0;
        lbl_80311C30.requestModeBit = 0;
        lbl_80311C30.startTick = 0;
        lbl_80311C30.durationTicks = 0;
        lbl_80311C30.strength = 0;
    }
    return 0;
}

/* NON_MATCHING: padRumbleUpdate - Conditional/ternary and return-shape probes retain different scratch registers and a return move; all unchanged, zero and capped requests were reviewed. */
s32 padRumbleUpdate(s32 channel, padMotorRequest *request)
{
    s32 strength;
    if (lbl_80311C30.motorAvailable == 0) {
        return -2;
    }
    strength = __abs(request->strength);
    if (strength != lbl_80311C30.strength &&
        (request->strength == 0 ? lbl_80311C30.active != 0 : 1)) {
        lbl_80311C30.requestModeBit = request->modeFlags & 1;
        lbl_80311C30.startTick = OSGetTick();
        lbl_80311C30.strength = strength;
        if (strength >= 8) {
            lbl_80311C30.strength = 7;
        }
        if (lbl_80311C30.strength == 0) {
            PADControlMotor(channel, 0);
            lbl_80311C30.requestModeBit = 0;
            lbl_80311C30.active = 0;
            lbl_80311C30.durationTicks = 0;
            lbl_80311C30.dutyAccumulator = 0;
            lbl_80311C30.startTick = 0;
            lbl_80311C30.durationTicks = 0;
            lbl_80311C30.strength = 0;
            lbl_80311C30.active = 0;
        } else {
            PADControlMotor(channel, 1);
            lbl_80311C30.active = 1;
        }
        channel = 0;
    }
    /* [V] Both no-change exits retain the incoming channel in r3. */
    return channel;
}

/* NON_MATCHING: padSetRumbleDuration - Multiplication-order and compiler-option probes retain different integer registers for the tick-frequency division. */
s32 padSetRumbleDuration(s32 unusedChannel, s32 durationCode)
{
    if (lbl_80311C30.motorAvailable == 0) {
        return -2;
    }
    lbl_80311C30.durationTicks = ((*(volatile u32 *)0x800000F8 >> 2) / 1000) *
                           (u32)((durationCode + 1) * 250);
    return 0;
}

s32 padHasRumbleMotor(s32 channel)
{
    return channel == 0 ? lbl_80311C30.motorAvailable : 0;
}

static inline f32 padInlineLoadByte(register const s8 *quantized)
{
    register f32 value;
    asm { psq_l value, 0(quantized), 1, 4 }
    return value;
}

static inline s16 padInlineConvert(register f32 value)
{
    s8 byte;
    register s8 *quantized = &byte;
    asm { psq_st value, 0(quantized), 1, 4 }
    return byte;
}

/* NON_MATCHING: padUpdateControllerState - Quantized conversion scheduling and the remapping loop retain different instructions/registers; all pad errors and motor timeout paths were reviewed. */
void padUpdateControllerState(void)
{
    padRawStatus *swapBuffer = padPreviousRawStatus;
    padRawStatus *current;
    padRawStatus *previous;
    UnkControllerState *state;
    u32 motorMask;
    s32 channel;

    padPreviousRawStatus = padCurrentRawStatus;
    padCurrentRawStatus = swapBuffer;
    motorMask = PADRead(padCurrentRawStatus);
    PADClampCircle(padCurrentRawStatus);
    current = padCurrentRawStatus;
    previous = padPreviousRawStatus;
    state = lbl_80311C4C;
    for (channel = 0; channel < 4; channel++, current++, previous++, state++) {
        if (current->error == 0) {
            f32 x, y;
            state->unk0 = current->buttons;
            state->unk4 = ~state->unk0;
            state->unk8 = (u16)(current->buttons & (current->buttons ^ previous->buttons));
            state->unkC = (u16)(previous->buttons & (previous->buttons ^ current->buttons));
            if (padStartZMirroringEnabled != 0 && channel == 0 && state->unk0 != 0x1600) {
                u32 *word = &state->unk0;
                s32 maskWordIndex;
                for (maskWordIndex = 0; maskWordIndex < 4; maskWordIndex++, word++) {
                    if (*word & 0x1000) {
                        *word |= 0x10;
                    } else if (*word & 0x10) {
                        *word |= 0x1000;
                    }
                }
            }
            x = padInlineLoadByte(&current->stickX);
            y = padInlineLoadByte(&current->stickY);
            x = padStickOutputScale[0] * (x / padStickInputScale[0]);
            y = padNegativeOne[0] * y;
            y = padStickOutputScale[0] * (y / padStickInputScale[0]);
            state->unk14 = padInlineConvert(x);
            state->unk16 = padInlineConvert(y);
            ((s16 *)state->unk18)[0] = current->substickX;
            ((s16 *)state->unk18)[1] = current->substickY;
            ((s16 *)state->unk10)[1] = current->triggerLeft;
            ((s16 *)state->unk10)[0] = current->triggerRight;
            if (channel == 0) {
                if (motorMask & (0x80000000u >> channel)) {
                    s32 active = 0;
                    lbl_80311C30.motorAvailable = 1;
                    *(u32 *)(lbl_80310B3C + 0x164) |= 0x1000;
                    if (lbl_80311C30.active != 0) {
                        if (lbl_80311C30.durationTicks != 0) {
                            if ((u32)(OSGetTick() - lbl_80311C30.startTick) >= lbl_80311C30.durationTicks) {
                                PADControlMotor(channel, 0);
                                lbl_80311C30.durationTicks = 0;
                                lbl_80311C30.active = 0;
                                lbl_80311C30.dutyAccumulator = 0;
                                lbl_80311C30.requestModeBit = 0;
                                lbl_80311C30.startTick = 0;
                                lbl_80311C30.durationTicks = 0;
                                lbl_80311C30.strength = 0;
                            } else {
                                active = 1;
                            }
                        } else {
                            active = 1;
                        }
                    }
                    if (active) {
                        s32 rate = padRumbleDutyRates[lbl_80311C30.strength];
                        lbl_80311C30.dutyAccumulator += rate * rate;
                        if (lbl_80311C30.dutyAccumulator >= 3600) {
                            lbl_80311C30.dutyAccumulator = 0;
                            PADControlMotor(channel, 1);
                        } else {
                            PADControlMotor(channel, 0);
                        }
                    }
                } else {
                    lbl_80311C30.motorAvailable = 0;
                    *(u32 *)(lbl_80310B3C + 0x164) &= ~0x1000;
                }
            }
        } else if (current->error == -1) {
            PADReset(0x80000000u >> channel);
            memset(state, 0, 0x1C);
        }
    }
}

void padSetStartZMirroring(s32 enabled)
{
    padStartZMirroringEnabled = enabled;
}

void padStopMotorAndRecalibrate(void)
{
    s32 done;
    PADControlMotor(0, 2);
    do {
        done = PADRecalibrate(0x80000000);
        if (done == 0) {
            PADRead(padCurrentRawStatus);
            if (padCurrentRawStatus->error == -1) {
                done = 1;
            }
        }
    } while (done == 0);
}

/* NON_MATCHING: padInitInputBuffers - Separate-symbol and shared-base pointer probes retain different base-address materialization; all clear/copy extents and buffer ordering agree. */
void padInitInputBuffers(void)
{
    padRumbleState *rumbleState = &lbl_80311C30;
    PADInit();
    memset((u8 *)rumbleState + 0x1C, 0, 0x70);
    padCurrentRawStatus = (padRawStatus *)((u8 *)rumbleState + 0x8C);
    padPreviousRawStatus = padCurrentRawStatus + 4;
    PADRead(padCurrentRawStatus);
    memcpy(padPreviousRawStatus, padCurrentRawStatus, 0x30);
    memset(rumbleState, 0, 0x1C);
}

static inline f32 padInlineLoadShort(register const s16 *quantized)
{
    register f32 value;
    asm { psq_l value, 0(quantized), 1, 5 }
    return value;
}

/* NON_MATCHING: controllerGetStickMagnitude - Absolute-value expansion retains different instructions; the signed 16-bit sum truncation is preserved. */
f32 controllerGetStickMagnitude(s32 controllerIndex, s32 deadzone)
{
    UnkControllerState *state = lbl_80311A60[controllerIndex];
    s16 squaredLength;
    if (deadzone > 0 && __abs(state->unk14) < deadzone && __abs(state->unk16) < deadzone) {
        return padZero[0];
    }
    squaredLength = state->unk14 * state->unk14 + state->unk16 * state->unk16;
    return fn_80291A5C(padInlineLoadShort(&squaredLength));
}

/* NON_MATCHING: controllerGetStickAngle - Absolute-value expansion and axis register allocation retain different instructions; signed axes and the angle cast are preserved. */
s32 controllerGetStickAngle(s32 controllerIndex, s32 deadzone)
{
    UnkControllerState *state = lbl_80311A60[controllerIndex];
    s16 x, y;
    if ((state->unk14 == 0 && state->unk16 == 0) || lbl_80347578 != 0) {
        return -1;
    }
    x = state->unk14;
    y = state->unk16;
    if (__abs(x) < deadzone && __abs(y) < deadzone) {
        return -2;
    }
    return ((s32)(padRadiansToAngleUnits[0] * (f32)atan2(padInlineLoadShort(&x), padInlineLoadShort(&y))) - 0x8000) & 0xFFFF;
}

#pragma dont_inline on
/* NON_MATCHING: padGetStickAngleDegrees - Absolute-value expansion and axis register allocation retain different instructions; the original quantized operands and both sentinels are preserved. */
f32 padGetStickAngleDegrees(s32 controllerIndex, s32 deadzone)
{
    UnkControllerState *state = lbl_80311A60[controllerIndex];
    s32 angle;
    s16 y, x;
    if ((state->unk14 == 0 && state->unk16 == 0) || lbl_80347578 != 0) {
        angle = -1;
    } else {
        x = state->unk14;
        y = state->unk16;
        if (__abs(x) < deadzone && __abs(y) < deadzone) {
            angle = -2;
        } else {
            register s16 *quantizedX = &x;
            register s16 *quantizedY = &y;
            register f32 axisY, axisX;
            asm {
                psq_l axisX, 0(quantizedX), 1, 5
                psq_l axisY, 0(quantizedY), 1, 5
            }
            angle = ((s32)(padRadiansToAngleUnits[0] * (f32)atan2(axisX, axisY)) - 0x8000) & 0xFFFF;
        }
    }
    if (angle == -1) {
        return padNegativeOne[0];
    }
    if (angle == -2) {
        return padStickDeadzoneAngle[0];
    }
    return padAngleUnitsToDegrees[0] * (s32)(u16)angle;
}
#pragma dont_inline reset

/* NON_MATCHING: padUpdateInputState - Absolute-value, loop and compiler-option probes retain different direction/repeat register allocation and scheduling; snapshot order and strict thresholds were reviewed. */
void padUpdateInputState(void)
{
    UnkControllerState *state;
    u32 directions = 0;
    s32 channel;
    s8 *counters = &lbl_80311A14[0][0];
    lbl_80311A60[0] = &lbl_80311C4C[0];
    lbl_80311A60[1] = &lbl_80311C4C[1];
    lbl_80311A60[2] = &lbl_80311C4C[2];
    lbl_80311A60[3] = &lbl_80311C4C[3];
    memcpy(&lbl_80311D1C, lbl_80311A60[lbl_8034757C], 0x1C);
    lbl_80311A60[5] = &lbl_80311D1C;
    state = lbl_80311A60[lbl_8034757C];
    if (state->unk14 != 0 || state->unk16 != 0) {
        if (__abs(state->unk14) > 64) {
            directions = (state->unk14 >> 31) + 2;
        }
        if (__abs(state->unk16) > 64) {
            directions |= state->unk16 < 0 ? 8 : 4;
        }
    } else {
        if (state->unk14 == 0) {
            if (state->unk0 & 2) {
                state->unk14 = 127;
            } else if (state->unk0 & 1) {
                state->unk14 = -128;
            }
        }
        if (state->unk16 == 0) {
            if (state->unk0 & 8) {
                state->unk16 = -128;
            } else if (state->unk0 & 4) {
                state->unk16 = 127;
            }
            if (state->unk14 != 0 && state->unk16 != 0) {
                state->unk14 = state->unk14 < 0 ? -91 : 90;
                state->unk16 = state->unk16 < 0 ? -91 : 90;
            }
        }
    }
    if (directions != 0) {
        state->unk0 &= ~15;
        state->unk8 &= ~15;
        state->unkC &= ~15;
        state->unk0 |= directions;
        state->unk4 = ~state->unk0;
        state->unk8 |= directions ^ (padPreviousStickDirections & directions);
        state->unkC |= padPreviousStickDirections & ~directions;
    }
    padPreviousStickDirections = directions;
    for (channel = 0; channel < 4; channel++, counters += 12) {
        s8 *counter = counters;
        s32 remaining = 12;
        u32 mask = 1;
        u32 buttons = lbl_80311A60[channel]->unk0;
        do {
            if (buttons & mask) {
                if (*counter < 127) {
                    (*counter)++;
                }
            } else {
                *counter = 0;
            }
            mask <<= 1;
            counter++;
        } while (--remaining > 0);
    }
    memcpy(&lbl_80311A44, lbl_80311A60[lbl_8034757C], 0x1C);
    lbl_80311A60[0] = &lbl_80311A44;
}

s32 padSelectConnectedChannel(void)
{
    padRawStatus *pad;
    s32 channel;
    if (padActiveChannelLock[0] != 0) {
        return 1;
    }
    lbl_8034757C = 0;
    pad = padCurrentRawStatus;
    for (channel = 0; channel < 4; channel++) {
        if (pad->error == 0) {
            lbl_8034757C = channel;
            return 1;
        }
        pad++;
    }
    return 0;
}

/* NON_MATCHING: padInitInputDefaults - Predecrement, postdecrement and comma-condition loop probes retain different registers/scheduling for the five-word backward copy. */
void padInitInputDefaults(void)
{
    s32 remaining;
    s32 *source = padDefaultButtonMasks + 5;
    s32 *dest = lbl_80311A00 + 5;
    lbl_8034757C = 0;
    padActiveChannelLock[0] = 1;
    padPreviousStickDirections = 0;
    remaining = 5;
    while (--remaining, --source, --dest, remaining >= 0) {
        *dest = *source;
    }
    padStartZMirroringEnabled = 0;
}
