/* UNIT_STATUS: Matching */
#include "game/battle/b_actor_texture_override.h"

extern void memFree(void *);
extern s32 bActorCurrentDescriptorUsesExternalMotion(UnkTask *), bActorPlayCurrentDescriptorMotion(UnkTask *);

void bActorClearTextureOverride(UnkTask *task)
{
    bActorTextureOverrideStateView *actor = ((bActorTextureOverrideWorkView *)task->unk24)->actor;
    actor->actionFlags &= ~0x400;
    actor->motionFlags &= ~0x800;
    if (actor->alternateTextures != 0) {
        if (actor->alternateTextures->entries != 0) memFree(actor->alternateTextures->entries);
        if (actor->alternateTextures != 0) memFree(actor->alternateTextures);
        actor->alternateTextures = 0;
    }
    switch (actor->actionKind) {
    case 32: case 11:
        break;
    default:
        if (bActorCurrentDescriptorUsesExternalMotion(task) == 0) bActorPlayCurrentDescriptorMotion(task);
        break;
    }
}
