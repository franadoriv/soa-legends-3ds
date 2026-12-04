#ifndef GAME_EFFECT_EFF_MANAGER_H
#define GAME_EFFECT_EFF_MANAGER_H

#include "game/task.h"

/* [V] Field widths and entry stride checked in 800A3680-800A3ED4.
 * [I] These are local views of the actor and its configuration. */
typedef struct effManagerScheduleEntry {
    u32 actorId;
    u32 triggerFrame;
} effManagerScheduleEntry;

typedef struct effManagerParameters {
    u32 wordCount;
    u32 playOnce;
    effManagerScheduleEntry entries[1];
} effManagerParameters;

typedef struct effManagerConfig {
    u32 unk0;
    u32 id;
    u8 unk8[8];
    effManagerParameters *parameters;
} effManagerConfig;

typedef struct effManagerScriptContext {
    u32 flags;
    /* [V] scptTskInit at 8015EE20 stores the owning task here. */
    UnkTask *task;
} effManagerScriptContext;

typedef struct effManagerWork {
    u8 unk0[0x1C8];
    effManagerConfig *config;
    void *ownedGroup;
    u8 unk1D0[8];
    effManagerScriptContext *scriptContext;
    u32 actorIdOffset;
    u8 unk1E0[0x1A];
    u8 startRequested;
    u8 resetRequested;
    s16 scheduleFrame;
    s16 scheduleEndFrame;
    u8 unk200[0x6C];
    u8 initialized;
    u8 unk26D[3];
} effManagerWork;

/* [V] The helpers' second argument is supplied as zero by 39E0/3C68,
 * but neither helper reads it. Both return a Boolean in r3. */
void effReleaseScheduledChildren(effManagerWork *work);
void effResetScheduledChildren(effManagerWork *work);
s32 effStepOwnedChildSchedule(effManagerWork *work, s32 unused);
s32 effStepChildSchedule(effManagerWork *work, s32 unused);
void eff_man2(UnkTask *task);
void eff_man(UnkTask *task);
s32 effDestroyCopiedTaskById(u16 id);

#endif
