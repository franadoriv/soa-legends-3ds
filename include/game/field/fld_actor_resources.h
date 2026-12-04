#ifndef GAME_FIELD_FLD_ACTOR_RESOURCES_H
#define GAME_FIELD_FLD_ACTOR_RESOURCES_H

#include "game/task.h"
#include "game/graphics/texture_animation.h"
#include "game/graphics/texture_cache.h"

/* [V] Field offsets and pointer strides checked against all five helpers at
 * 800C3428-800C3648. The model result is stored at +0xE4 by 800A4058;
 * mapReleaseTaskRecordAndCollider returns the +0x1C8 record. Layouts use four-byte target pointers.
 * [I] Names describe their uses; original declarations are unknown. */
typedef struct mldActorModel mldActorModel;

typedef struct mldActorModelBlock {
    mldActorModel *model;
    u32 unk4;
    texList textures;
} mldActorModelBlock;

typedef struct mldActorModelTable {
    u32 count;
    mldActorModelBlock *entries[1];
} mldActorModelTable;

typedef struct mldActorResourceRecord {
    u8 unk0[0x14];
    mldActorModelTable *models;
    u8 unk18[8];
    texList *textures;
} mldActorResourceRecord;

typedef struct fldActorResourceWork {
    u8 unk0[0xE4];
    mldActorModel *model;
    u8 unkE8[0x18];
    texList *textures;
    u8 unk104[0xA8];
    texAnimBinding *textureAnimation;
    void *frameSequence;
    u8 unk1B4[0x14];
    mldActorResourceRecord *record;
} fldActorResourceWork;

#ifdef __MWERKS__
typedef char mldActorModelBlockSize[sizeof(mldActorModelBlock) == 0x10 ? 1 : -1];
typedef char mldActorResourceRecordSize[sizeof(mldActorResourceRecord) == 0x24 ? 1 : -1];
typedef char fldActorResourceWorkSize[sizeof(fldActorResourceWork) == 0x1CC ? 1 : -1];
#endif

mldActorResourceRecord *fldActorReleaseTaskResources(UnkTask *task);
BOOL fldActorLoadRecordTextures(fldActorResourceWork *actor);
BOOL fldActorLoadTextures(fldActorResourceWork *actor);
mldActorModel *mldRecordGetModelByIndex(texList **outTextures,
    mldActorResourceRecord *record, s32 index);
/* [V] Both assembly return paths preserve the incoming actor in r3. */
fldActorResourceWork *actorSetModelByIndex(fldActorResourceWork *actor, s32 index);

#endif
