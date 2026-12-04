/* UNIT_STATUS: Matching */
#include "game/battle/b_actor_action_checks.h"
#include "game/battle/b_actor_model_id.h"

s32 bActorShouldRestartAction(bActorActionCheckState *actor, s16 descriptorIndex, s16 requestedKind, s16 requestedSubtype)
{
    s32 restartRequired = 0;
    u32 descriptorFlags;

    if (actor->actionKind == 0x1E) {
        switch (actor->actionSubtype) {
        case 0x23:
            switch (actor->startedActionCode) {
            case 1: case 3:
                switch (actor->actionCode) {
                case 0: case 2:
                    restartRequired = 1;
                    break;
                }
                break;
            }
            break;
        case 0x24: case 0x25:
            if (actor->actionSubtype != requestedSubtype) restartRequired = 1;
            break;
        }
    }
    if (actor->actionKind != requestedKind) {
        if (requestedKind == 0x10 || requestedKind == 0x17) {
            if (actor->actionKind != 0x18) restartRequired = 1;
        } else restartRequired = 1;
    }
    descriptorFlags = actor->descriptors[descriptorIndex].flags;
    if (descriptorFlags & 0x04000000) {
        s32 actionAllowed;
        switch (requestedKind) {
        case 4: case 5: case 8: case 9: case 10:
            actionAllowed = 1;
            break;
        default:
            actionAllowed = 0;
            break;
        }
        if (!actionAllowed) restartRequired = 1;
    }
    if ((descriptorFlags & 0x01000000) && (actor->actionFlags & 0x20000)) restartRequired = 1;
    return restartRequired;
}

s32 bActorAllowsSharedMotionStatusReaction(UnkTask *task)
{
    bActorActionCheckWork *work = task->unk24;
    switch (work->actor->unk10) {
    case 0x10: case 0x17: case 0x1D:
        return 0;
    }
    return 1;
}

s32 bActorRetainsTaskAfterRemoval(UnkTask *task)
{
    bActorActionCheckWork *work = task->unk24;
    switch ((s16)bActorResolveBaseModelId(work->actor->modelId)) {
    case 0x8D: case 0x95: case 0x97: case 0x99: case 0x9D: case 0xEE:
        return 1;
    case 0x98:
        break;
    }
    return 0;
}
