#include "game/battle/b_companion_model.h"

extern UnkTask *lbl_80309E24[14];

static inline s32 find_task(UnkTask **output)
{
    u8 actorIndex;
    UnkTask *companionTask;

    for (actorIndex = 0; actorIndex < 14; actorIndex++) {
        companionTask = lbl_80309E24[actorIndex];
        if (companionTask != 0) {
            bActorTaskView *actorWork = companionTask->unk24;
            if (fn_80015828(actorWork->modelResource->fileName)) {
                *output = companionTask;
                return 1;
            }
        }
    }
    return 0;
}

void bEffectCopyCompanionTextureHandle(bEffectTextureListView *output)
{
    u8 actorIndex;
    UnkTask *candidateTask;
    UnkTask *companionTask;
    s32 companionFound;

    for (actorIndex = 0; actorIndex < 14; actorIndex++) {
        candidateTask = lbl_80309E24[actorIndex];
        if (candidateTask != 0) {
            bActorTaskView *actorWork = candidateTask->unk24;
            if (fn_80015828(actorWork->modelResource->fileName)) {
                companionTask = candidateTask;
                companionFound = 1;
                goto search_done;
            }
        }
    }
    companionFound = 0;

search_done:
    if (companionFound) {
        bActorTaskView *actorWork = companionTask->unk24;
        output->entries->textureHandle = actorWork->textures->entries->textureHandle;
    }
}

s32 bActorFindCompanionTask(UnkTask **output)
{
    return find_task(output);
}
