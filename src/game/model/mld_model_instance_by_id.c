/* UNIT_STATUS: Matching */
#include "game/model/mld_model_instance_by_id.h"

extern s32 mldBuildFileNameFromId(s32, char *);
extern void bGetResourceDirectoryForName(char *, char *);
extern bActorModelResource *mldLoadModelInstance(char *, char *, bActorModelTemplate *, s16, u8);

s32 mldLoadModelInstanceById(s32 resourceId, bActorModelTemplate *modelTemplate)
{
    char fileName[32];
    char modelDirectory[32];
    /* [V] The reference retains zero selection before the common call. */
    if (resourceId == 0) resourceId = 0;
    mldBuildFileNameFromId(resourceId, fileName);
    bGetResourceDirectoryForName(modelDirectory, fileName);
    mldLoadModelInstance(modelDirectory, fileName, modelTemplate, 0, 1);
    return 1;
}
