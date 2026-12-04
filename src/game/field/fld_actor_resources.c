#include "game/field/fld_actor_resources.h"

/* UNIT_STATUS: Matching */

/* [V] mapReleaseTaskRecordAndCollider leaves the actor's +0x1C8 record in r3 on every return. */
extern mldActorResourceRecord *mapReleaseTaskRecordAndCollider(UnkTask *task);
extern texAnimCache lbl_803474EC;

mldActorResourceRecord *fldActorReleaseTaskResources(UnkTask *task)
{
    fldActorResourceWork *actor = task->unk24;
    texList *textures;
    void *frameSequence;
    texAnimBinding *textureAnimation;

    if (actor != 0) {
        textures = actor->textures;
        if (textures != 0) {
            if (textures->count != 0) {
                texListRelease(textures, 0);
            }
            actor->textures = 0;
        }
    }
    /* [V] The reference tests actor only for the textures release above;
     * the textureAnimation/frameSequence accesses and mapReleaseTaskRecordAndCollider require valid work. */
    textureAnimation = actor->textureAnimation;
    if (textureAnimation != 0) {
        texAnimCacheReleaseBinding(&lbl_803474EC, textureAnimation);
        actor->textureAnimation = 0;
    }
    frameSequence = actor->frameSequence;
    if (frameSequence != 0) {
        animFreeFrameSequence(frameSequence);
        actor->frameSequence = 0;
    }
    return mapReleaseTaskRecordAndCollider(task);
}

BOOL fldActorLoadRecordTextures(fldActorResourceWork *actor)
{
    mldActorResourceRecord *record = actor->record;
    texList *textures;

    if (record != 0) {
        textures = record->textures;
        if (textures != 0 && textures->count != 0) {
            texLoadTexList(textures);
            return 1;
        }
    }
    return 0;
}

BOOL fldActorLoadTextures(fldActorResourceWork *actor)
{
    texList *textures = actor->textures;

    if (textures != 0 && textures->count != 0) {
        texLoadTexList(textures);
        return 1;
    }
    return 0;
}

mldActorModel *mldRecordGetModelByIndex(texList **outTextures,
    mldActorResourceRecord *record, s32 index)
{
    mldActorModelBlock *entry;
    mldActorModelTable *table;
    mldActorModel *model = 0;
    texList *textures = 0;

    if (index >= 0) {
        table = record->models;
        if (index <= (s32)(table->count - 1)) {
            entry = table->entries[index];
            if (entry != 0) {
                textures = &entry->textures;
                model = entry->model;
                if (textures != 0 && textures->count == 0) {
                    textures = 0;
                }
            }
        }
    }
    if (outTextures != 0) {
        *outTextures = textures;
    }
    return model;
}

fldActorResourceWork *actorSetModelByIndex(fldActorResourceWork *actor, s32 index)
{
    if (actor->record != 0) {
        actor->model = mldRecordGetModelByIndex(&actor->textures, actor->record, index);
    } else {
        actor->textures = 0;
        actor->model = 0;
    }
    return actor;
}
