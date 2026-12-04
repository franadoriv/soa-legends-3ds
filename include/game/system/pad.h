#ifndef GAME_SYSTEM_PAD_H
#define GAME_SYSTEM_PAD_H

#include "game/controller.h"

/* [V] Access widths and offsets checked in 801D6C3C-801D7868.
 * [I] These are partial access layouts, not recovered SDK/engine types. */
typedef struct padRumbleState {
    s32 motorAvailable;
    s32 active;
    s32 dutyAccumulator;
    s32 requestModeBit;
    u32 startTick;
    u32 durationTicks;
    s32 strength;
} padRumbleState;

typedef struct padRawStatus {
    u16 buttons;
    s8 stickX;
    s8 stickY;
    s8 substickX;
    s8 substickY;
    u8 triggerLeft;
    u8 triggerRight;
    u8 analogButtons[2];
    s8 error;
    u8 unkB;
} padRawStatus;

typedef struct padMotorRequest {
    u8 unk0;
    u8 modeFlags;
    s8 strength;
} padMotorRequest;

s32 padRumbleStop(s32 channel);
s32 padRumbleUpdate(s32 channel, padMotorRequest *request);
s32 padSetRumbleDuration(s32 unusedChannel, s32 durationCode);
s32 padHasRumbleMotor(s32 channel);
void padUpdateControllerState(void);
void padSetStartZMirroring(s32 enabled);
void padStopMotorAndRecalibrate(void);
void padInitInputBuffers(void);
f32 controllerGetStickMagnitude(s32 controllerIndex, s32 deadzone);
s32 controllerGetStickAngle(s32 controllerIndex, s32 deadzone);
f32 padGetStickAngleDegrees(s32 controllerIndex, s32 deadzone);
void padUpdateInputState(void);
s32 padSelectConnectedChannel(void);
void padInitInputDefaults(void);

#endif
