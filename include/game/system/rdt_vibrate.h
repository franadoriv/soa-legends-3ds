#ifndef GAME_SYSTEM_RDT_VIBRATE_H
#define GAME_SYSTEM_RDT_VIBRATE_H

#include "game/task.h"
#include "game/controller.h"

/* [V] Field widths/offsets follow the seven functions at 80122768-80122ED8.
 * [I] These partial types describe accesses, not recovered declarations.
 * Pointer fields assume the matching target's four-byte pointers. */
typedef struct rdtVibratePatternStep {
    s8 strength;
    s8 repeatCount;
    u16 durationFrames;
} rdtVibratePatternStep;

typedef struct rdtVibrateMotorRequest {
    u8 unk0;
    u8 modeFlags;
    s8 strength;
    s8 unk3;
    u8 unk4;
    u8 unk5[3];
} rdtVibrateMotorRequest;

typedef struct rdtVibratePatternWork {
    s32 channel;
    u32 stepFrame;
    u16 stepIndex;
    u16 activeEntryCount;
    u32 completedRepeats;
    u32 repeatCount;
    rdtVibrateMotorRequest motorRequest;
    rdtVibratePatternStep steps[31];
} rdtVibratePatternWork;

typedef struct rdtVibratePatternEntry {
    s32 strength;
    s32 repeatCount;
    s32 durationFrames;
} rdtVibratePatternEntry;

typedef struct rdtVibrateScriptState {
    s32 channel;
    rdtVibratePatternEntry *pattern;
    rdtVibratePatternWork *patternWork;
    UnkTask *ownerTask;
} rdtVibrateScriptState;

typedef struct rdtVibrateResourceParameters {
    u8 unk0[0x24];
    s32 channel;
    rdtVibratePatternEntry pattern[1]; /* [I] Variable-length tail; total extent unknown. */
} rdtVibrateResourceParameters;

typedef struct rdtVibrateResource {
    u8 unk0[0x10];
    rdtVibrateResourceParameters *parameters;
} rdtVibrateResource;

typedef struct rdtVibrateScriptContext {
    u8 unk0[0x1A0];
    s32 unk1A0;
} rdtVibrateScriptContext;

typedef struct rdtVibrateActorWork {
    u8 unk0[0x1C8];
    rdtVibrateResource *resource;
    u8 unk1CC[0xC];
    rdtVibrateScriptContext *scriptContext;
    u8 unk1DC[0x1E];
    u8 patternStartPending;
    u8 idleRequestPending;
    u8 unk1FC[0x60];
    rdtVibrateScriptState *vibrationState;
    u8 unk260[0xC];
    u8 scriptEffectActor;
} rdtVibrateActorWork;

extern UnkTask *lbl_80347588;
extern s32 lbl_8034757C;
extern const char rdtVibrateNullPointerMessage[];
extern const char rdtVibrateSourceFile[];

/* [V] Motor wrappers: padHasRumbleMotor only enables channel zero;
 * padRumbleStop stops via PADControlMotor; padRumbleUpdate consumes +2/+1 bytes.
 * [I] Keep these declarations local until the shared API is reviewed. */
s32 padHasRumbleMotor(s32 channel);
s32 padRumbleStop(s32 channel);
s32 padRumbleUpdate(s32 channel, rdtVibrateMotorRequest *request);
void debugDiagnosticNoOp(u32 color, const char *format, ...);
void *memset(void *destination, s32 value, u32 size);
s32 scptTskInit(UnkTask *task);
s32 scptTskUpdateActor(rdtVibrateActorWork *work);
/* [V] scptTskUpdateActor and scptTskReleaseActor invoke the installed callbacks with
 * two pointer arguments. The two callbacks here do not inspect either. */
void scptTskSetActorCallback(rdtVibrateActorWork *work, s32 slot,
                 s32 (*callback)(void *, void *));
void scptTskReleaseActor(rdtVibrateActorWork *work);

s32 rdtVibrateActorCleanupNoOp(void *unusedTask, void *unusedActor);
s32 rdtVibrateActorDrawNoOp(void *unusedWork, void *unusedArgument);
void rdtVibrateStandalonePatternTaskUpdate(UnkTask *task);
UnkTask *rdtVibrateStartPattern(s32 channel, rdtVibratePatternEntry *pattern);
UnkTask *rdtVibrateStartScriptPattern(UnkTask *unusedParentTask, rdtVibrateScriptState *state);
void PadVibration(UnkTask *task);
void rdtVibrateScriptPatternTaskUpdate(UnkTask *task);

#endif
