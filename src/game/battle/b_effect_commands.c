#include "game/battle/b_effect_commands.h"

/* The 0xFD0-byte registry contains embedded binary command labels. It stays
 * external under the project content rule; this prevents C-link promotion. */
extern bCommandRegistryRecord lbl_802DD238[];
extern s32 bActorMatchesActionCondition(void *, void *);
extern UnkTask *bEffectCreateTask(UnkTaskCallback);
extern UnkTask *bEffectCreateCountedTask(UnkTaskCallback);
extern s32 memAllocFilled(void *, u32, u8);

#define S16_AT(p, n) (*(s16 *)((u8 *)(p) + (n)))
#define F32_AT(p, n) (*(f32 *)((u8 *)(p) + (n)))
#define PTR_AT(p, n) (*(void **)((u8 *)(p) + (n)))

bCommandCallback bCommandFindRegistryCallback(u32 commandKey, bCommandRegistryRecord *table, s16 endCommandId)
{
    bCommandRegistryRecord *record = table;
    s32 commandId;
    s32 recordIndex = 0;
    for (;;) {
        commandId = record->commandId;
        if (endCommandId == commandId) {
            break;
        }
        if (commandKey == ((u32)record->category << 16 | commandId)) {
            return table[(s16)recordIndex].handler;
        }
        record++;
        recordIndex++;
    }
    return 0;
}

static inline bCommandCallback lookup(u32 commandKey, bCommandRegistryRecord *table, s16 endCommandId)
{
    bCommandRegistryRecord *record = table;
    s32 recordIndex = 0;
    for (;;) {
        if (endCommandId == record->commandId) {
            break;
        }
        if (commandKey == ((u32)record->category << 16 | record->commandId)) {
            return table[(s16)recordIndex].handler;
        }
        record++;
        recordIndex++;
    }
    return 0;
}

s32 bEffectDispatchCommand(u32 commandKey, void *entry, UnkTask *actorTask)
{
    s32 result = 0;
    bCommandCallback callback = lookup(commandKey, lbl_802DD238, 0x5B);
    if (callback != 0) {
        result = callback(entry, actorTask);
    }
    return result;
}

extern void bFollowModelShortMotionLoopTask(UnkTask *);
extern void bFollowModelFadeTask(UnkTask *);
extern void bFollowModelResetOrbitYawTask(UnkTask *);
extern void bFollowModelConfigurePlaybackTask(UnkTask *);
extern void bFollowModelDipAndRiseTask(UnkTask *);
extern void bFollowModelAnimateStatusTask(UnkTask *);
extern void bFollowModelRestoreHeightTask(UnkTask *);
extern void bFollowModelLowerAndTurnTask(UnkTask *);
extern void bFollowModelMoveRelativeToTargetTask(UnkTask *);
extern void bFollowModelSpinOrbitTask(UnkTask *);
extern void bFollowModelSetBaseOffsetTask(UnkTask *);
extern void bFollowModelSpinLocalTask(UnkTask *);
extern void bFollowModelTiltLocalTask(UnkTask *);
extern void bFollowModelBobTask(UnkTask *);
extern void bFollowModelOverrideTransformTask(UnkTask *);
extern void bCameraSystemTask(UnkTask *);

s32 bEffectCmdStartShortMotionLoop(bEffectCommandEntryView *entry, UnkTask *actorTask)
{
    void *payload = entry->payload;
    UnkTask *task;
    void *work;

    if (bActorMatchesActionCondition(payload, PTR_AT(actorTask->unk24, 0x4C)) != 0) {
        task = bEffectCreateTask(bFollowModelShortMotionLoopTask);
        memAllocFilled(&task->unk24, 0x8, 0);
        work = task->unk24;
        PTR_AT(work, 0x0) = actorTask;
        S16_AT(work, 0x4) = S16_AT(payload, 0x0);
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectCmdFade(bEffectCommandEntryView *entry, UnkTask *actorTask)
{
    void *payload = entry->payload;
    UnkTask *task;
    void *work;

    if (bActorMatchesActionCondition(payload, PTR_AT(actorTask->unk24, 0x4C)) != 0) {
        task = bEffectCreateCountedTask(bFollowModelFadeTask);
        memAllocFilled(&task->unk24, 0x10, 0);
        work = task->unk24;
        PTR_AT(work, 0x0) = actorTask;
        PTR_AT(work, 0x4) = payload;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectCmdResetYaw(bEffectCommandEntryView *entry, UnkTask *actorTask)
{
    void *payload = entry->payload;
    UnkTask *task;
    void *work;

    if (bActorMatchesActionCondition(payload, PTR_AT(actorTask->unk24, 0x4C)) != 0) {
        task = bEffectCreateTask(bFollowModelResetOrbitYawTask);
        memAllocFilled(&task->unk24, 0x8, 0);
        work = task->unk24;
        PTR_AT(work, 0x0) = actorTask;
        S16_AT(work, 0x4) = S16_AT(payload, 0x0);
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectCmdConfigureMotionPlayback(bEffectCommandEntryView *entry, UnkTask *actorTask)
{
    void *payload = entry->payload;
    UnkTask *task;
    void *work;

    if (bActorMatchesActionCondition(payload, PTR_AT(actorTask->unk24, 0x4C)) != 0) {
        task = bEffectCreateTask(bFollowModelConfigurePlaybackTask);
        memAllocFilled(&task->unk24, 0x14, 0);
        work = task->unk24;
        PTR_AT(work, 0x0) = actorTask;
        S16_AT(work, 0x4) = S16_AT(payload, 0x0);
        S16_AT(work, 0x6) = S16_AT(payload, 0x10);
        S16_AT(work, 0x8) = S16_AT(payload, 0x12);
        S16_AT(work, 0xA) = S16_AT(payload, 0x14);
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectCmdDipAndRise(bEffectCommandEntryView *entry, UnkTask *actorTask)
{
    void *payload = entry->payload;
    UnkTask *task;
    void *work;

    if (bActorMatchesActionCondition(payload, PTR_AT(actorTask->unk24, 0x4C)) != 0) {
        task = bEffectCreateTask(bFollowModelDipAndRiseTask);
        memAllocFilled(&task->unk24, 0x14, 0);
        work = task->unk24;
        PTR_AT(work, 0x0) = actorTask;
        S16_AT(work, 0xC) = S16_AT(payload, 0x0);
        S16_AT(work, 0xE) = S16_AT(payload, 0x10);
        S16_AT(work, 0x10) = S16_AT(payload, 0x12);
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectCmdAnimateStatus(bEffectCommandEntryView *entry, UnkTask *actorTask)
{
    void *payload = entry->payload;
    UnkTask *task;
    void *work;

    if (bActorMatchesActionCondition(payload, PTR_AT(actorTask->unk24, 0x4C)) != 0) {
        task = bEffectCreateTask(bFollowModelAnimateStatusTask);
        memAllocFilled(&task->unk24, 0x8, 0);
        work = task->unk24;
        PTR_AT(work, 0x0) = actorTask;
        S16_AT(work, 0x4) = S16_AT(payload, 0x0);
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectCmdRestoreHeight(bEffectCommandEntryView *entry, UnkTask *actorTask)
{
    void *payload = entry->payload;
    UnkTask *task;
    void *work;

    if (bActorMatchesActionCondition(payload, PTR_AT(actorTask->unk24, 0x4C)) != 0) {
        task = bEffectCreateTask(bFollowModelRestoreHeightTask);
        memAllocFilled(&task->unk24, 0xC, 0);
        work = task->unk24;
        PTR_AT(work, 0x0) = actorTask;
        S16_AT(work, 0x8) = S16_AT(payload, 0x10);
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectCmdLowerAndTurn(bEffectCommandEntryView *entry, UnkTask *actorTask)
{
    void *payload = entry->payload;
    UnkTask *task;
    void *work;

    if (bActorMatchesActionCondition(payload, PTR_AT(actorTask->unk24, 0x4C)) != 0) {
        task = bEffectCreateTask(bFollowModelLowerAndTurnTask);
        memAllocFilled(&task->unk24, 0x18, 0);
        work = task->unk24;
        PTR_AT(work, 0x0) = actorTask;
        S16_AT(work, 0xC) = S16_AT(payload, 0x10);
        S16_AT(work, 0xE) = S16_AT(payload, 0x12);
        S16_AT(work, 0x10) = S16_AT(payload, 0x14);
        S16_AT(work, 0x12) = S16_AT(payload, 0x0);
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectCmdMoveRelativeToTarget(bEffectCommandEntryView *entry, UnkTask *actorTask)
{
    void *payload = entry->payload;
    UnkTask *task;
    void *work;

    if (bActorMatchesActionCondition(payload, PTR_AT(actorTask->unk24, 0x4C)) != 0) {
        task = bEffectCreateTask(bFollowModelMoveRelativeToTargetTask);
        memAllocFilled(&task->unk24, 0xA4, 0);
        work = task->unk24;
        PTR_AT(work, 0x0) = actorTask;
        S16_AT(work, 0x84) = S16_AT(payload, 0x18);
        S16_AT(work, 0x82) = S16_AT(payload, 0x16);
        S16_AT(work, 0x80) = S16_AT(payload, 0x14);
        F32_AT(work, 0x74) = F32_AT(payload, 0x10);
        F32_AT(work, 0x78) = F32_AT(payload, 0x1C);
        S16_AT(work, 0x9E) = S16_AT(payload, 0x20);
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectCmdSpinAroundOffset(bEffectCommandEntryView *entry, UnkTask *actorTask)
{
    void *payload = entry->payload;
    UnkTask *task;
    void *work;

    if (bActorMatchesActionCondition(payload, PTR_AT(actorTask->unk24, 0x4C)) != 0) {
        task = bEffectCreateTask(bFollowModelSpinOrbitTask);
        memAllocFilled(&task->unk24, 0x98, 0);
        work = task->unk24;
        PTR_AT(work, 0x0) = actorTask;
        F32_AT(work, 0x24) = F32_AT(payload, 0x24);
        F32_AT(work, 0x28) = F32_AT(payload, 0x28);
        F32_AT(work, 0x2C) = F32_AT(payload, 0x2C);
        S16_AT(work, 0x80) = S16_AT(payload, 0x0);
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectCmdSetBaseOffset(bEffectCommandEntryView *entry, UnkTask *actorTask)
{
    void *payload = entry->payload;
    UnkTask *task;
    void *work;

    if (bActorMatchesActionCondition(payload, PTR_AT(actorTask->unk24, 0x4C)) != 0) {
        task = bEffectCreateTask(bFollowModelSetBaseOffsetTask);
        memAllocFilled(&task->unk24, 0x98, 0);
        work = task->unk24;
        PTR_AT(work, 0x0) = actorTask;
        F32_AT(work, 0x14) = F32_AT(payload, 0x10);
        F32_AT(work, 0x18) = F32_AT(payload, 0x14);
        F32_AT(work, 0x1C) = F32_AT(payload, 0x18);
        S16_AT(work, 0x80) = S16_AT(payload, 0x0);
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectCmdSpinLocal(bEffectCommandEntryView *entry, UnkTask *actorTask)
{
    void *payload = entry->payload;
    UnkTask *task;
    void *work;

    if (bActorMatchesActionCondition(payload, PTR_AT(actorTask->unk24, 0x4C)) != 0) {
        task = bEffectCreateTask(bFollowModelSpinLocalTask);
        memAllocFilled(&task->unk24, 0x98, 0);
        work = task->unk24;
        PTR_AT(work, 0x0) = actorTask;
        F32_AT(work, 0x3C) = F32_AT(payload, 0x30);
        F32_AT(work, 0x40) = F32_AT(payload, 0x34);
        F32_AT(work, 0x44) = F32_AT(payload, 0x38);
        S16_AT(work, 0x80) = S16_AT(payload, 0x0);
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectCmdTiltLocal(bEffectCommandEntryView *entry, UnkTask *actorTask)
{
    void *payload = entry->payload;
    UnkTask *task;
    void *work;

    if (bActorMatchesActionCondition(payload, PTR_AT(actorTask->unk24, 0x4C)) != 0) {
        task = bEffectCreateTask(bFollowModelTiltLocalTask);
        memAllocFilled(&task->unk24, 0x98, 0);
        work = task->unk24;
        PTR_AT(work, 0x0) = actorTask;
        F32_AT(work, 0x3C) = F32_AT(payload, 0x30);
        F32_AT(work, 0x40) = F32_AT(payload, 0x34);
        F32_AT(work, 0x44) = F32_AT(payload, 0x38);
        S16_AT(work, 0x80) = S16_AT(payload, 0x0);
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectCmdBob(bEffectCommandEntryView *entry, UnkTask *actorTask)
{
    void *payload = entry->payload;
    UnkTask *task;
    void *work;

    if (bActorMatchesActionCondition(payload, PTR_AT(actorTask->unk24, 0x4C)) != 0) {
        task = bEffectCreateTask(bFollowModelBobTask);
        memAllocFilled(&task->unk24, 0x98, 0);
        work = task->unk24;
        PTR_AT(work, 0x0) = actorTask;
        F32_AT(work, 0x64) = F32_AT(payload, 0x10);
        F32_AT(work, 0x68) = F32_AT(payload, 0x14);
        S16_AT(work, 0x80) = S16_AT(payload, 0x0);
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectCmdSetTransform(bEffectCommandEntryView *entry, UnkTask *actorTask)
{
    void *payload = entry->payload;
    UnkTask *task;
    void *work;

    if (bActorMatchesActionCondition(payload, PTR_AT(actorTask->unk24, 0x4C)) != 0) {
        task = bEffectCreateTask(bFollowModelOverrideTransformTask);
        memAllocFilled(&task->unk24, 0x98, 0);
        work = task->unk24;
        PTR_AT(work, 0x0) = actorTask;
        F32_AT(work, 0x8) = F32_AT(payload, 0x10);
        F32_AT(work, 0x24) = F32_AT(payload, 0x24);
        F32_AT(work, 0x3C) = F32_AT(payload, 0x30);
        F32_AT(work, 0xC) = F32_AT(payload, 0x14);
        F32_AT(work, 0x28) = F32_AT(payload, 0x28);
        F32_AT(work, 0x40) = F32_AT(payload, 0x34);
        F32_AT(work, 0x10) = F32_AT(payload, 0x18);
        F32_AT(work, 0x2C) = F32_AT(payload, 0x2C);
        F32_AT(work, 0x44) = F32_AT(payload, 0x38);
        F32_AT(work, 0x20) = F32_AT(payload, 0x1C);
        S16_AT(work, 0x80) = S16_AT(payload, 0x0);
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectCmdStartCamera(bEffectCommandEntryView *entry, UnkTask *actorTask)
{
    void *payload = entry->payload;
    UnkTask *task;
    void *work;

    if (bActorMatchesActionCondition(payload, PTR_AT(actorTask->unk24, 0x4C)) != 0) {
        task = bEffectCreateCountedTask(bCameraSystemTask);
        memAllocFilled(&task->unk24, 0x17C, 0);
        work = task->unk24;
        PTR_AT(work, 0x178) = payload;
        PTR_AT(work, 0x74) = actorTask;
    } else {
        return 0;
    }
    return 1;
}
