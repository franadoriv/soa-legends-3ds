#include "game/battle/b_fina_weapon_loader.h"
#include "game/memory.h"

extern void *lbl_80347398;
extern bActorModelResource *mldLoadModelInstance(char *, char *, bActorModelTemplate *, s16, u8);
extern s32 bMldResourceHasSingleReference(bActorModelResource *);
extern void stripFileExtension(char *);
extern bFinaWeaponActionStdFile *bFindPreloadedFileByName(char *);
extern void bStdSetEntryLoadContext(bActorLoadContext *, bActionStdTable *);
extern void bStdDispatchModelCreation(bActionStdTable *);
extern void bStdLoadPreloadedEntries(char *, bActorCommandEntry **);
extern void bFinaWeaponBuildModelFileName(char *);
extern s32 bParseResourceFileName(char *, s32 *);
extern s32 bStdQueueMissingResource(void *, s32, s32);
extern void bAddUniqueNamedFileRequest(void *, char *, s32);
extern void *memcpy(void *, const void *, u32);
extern char *strcpy(char *, const char *);
extern char *strcat(char *, const char *);
extern s32 sprintf(char *, const char *, ...);

const char bFinaWeaponStdNameFormat[8] = "%s.STD";
const char bFinaWeaponZeroStdSuffix[8] = "0.STD";
const char bFinaWeaponZeroStdNameFormat[8] = "%s0.STD";

/* NON_MATCHING: bFinaWeaponLoadStdFromCache - Five header/cursor/declaration forms retain different preserved registers and fold the source cursor; all calls, full create/reuse behavior and original frame/stack outputs were reviewed. */
void bFinaWeaponLoadStdFromCache(char *modelDirectory, char *modelFileName)
{
    bActorModelTemplate modelTemplate;
    char baseName[32];
    char stdFileName[32];
    bActorLoadContext loadContext;
    loadContext.resource = mldLoadModelInstance(modelDirectory, modelFileName, &modelTemplate, 0, 3);
    if (loadContext.resource != 0) {
        loadContext.modelTemplate = &modelTemplate;
        if (bMldResourceHasSingleReference(loadContext.resource) != 0) {
            bFinaWeaponActionStdFile *stdFile;
            bActionDescriptor *actionDescriptors;
            bActionStdTable *setupTable;
            const bActionDescriptor *serializedDescriptors;
            strcpy(baseName, modelFileName);
            stripFileExtension(baseName);
            sprintf(stdFileName, bFinaWeaponStdNameFormat, baseName);
            stdFile = bFindPreloadedFileByName(stdFileName);
            setupTable = fn_801E1C7C(sizeof(*setupTable));
            memcpy(setupTable, &stdFile->header, sizeof(stdFile->header));
            serializedDescriptors = stdFile->descriptors;
            actionDescriptors = fn_801E1C7C((setupTable->descriptorCount + 1) * sizeof(*actionDescriptors));
            memcpy(actionDescriptors, serializedDescriptors, setupTable->descriptorCount * sizeof(*actionDescriptors));
            actionDescriptors[setupTable->descriptorCount].actionKind = 38;
            actionDescriptors[setupTable->descriptorCount].category = 3;
            memFree(stdFile);
            setupTable->descriptors = actionDescriptors;
            setupTable->unk10 = -1;
            setupTable->unk12 = -1;
            setupTable->unk14 = 0;
            setupTable->unk18 = 0;
            setupTable->unk1C = 0;
            bStdSetEntryLoadContext(&loadContext, setupTable);
            bStdDispatchModelCreation(setupTable);
            loadContext.resource->commands = (bActorCommandEntry *)setupTable;
            strcat(baseName, bFinaWeaponZeroStdSuffix);
            bStdLoadPreloadedEntries(baseName, &loadContext.resource->commands);
        } else {
            bStdSetEntryLoadContext(&loadContext, (bActionStdTable *)loadContext.resource->commands);
            bStdDispatchModelCreation((bActionStdTable *)loadContext.resource->commands);
        }
    }
}

/* NON_MATCHING: bFinaWeaponQueueModelAndStdLoads - Bounded permuter search and three source probes retain volatile register differences; all 67 instruction shapes, calls, fresh work reloads and original unwritten classifier slot were reviewed. */
s16 bFinaWeaponQueueModelAndStdLoads(UnkTask *loaderTask, s32 trackedIdCount)
{
    char fileName[32];
    char baseName[32];
    char modelFileNameCopy[32];
    /* [V] The classifier can return without writing this SP+8 word. */
    s32 resourceId;
    bFinaWeaponLoaderWordView *resourceIdSlot;
    s32 slotByteOffset;
    bFinaWeaponBuildModelFileName(fileName);
    strcpy(baseName, fileName);
    strcpy(modelFileNameCopy, fileName);
    stripFileExtension(baseName);
    bParseResourceFileName(fileName, &resourceId);
    bStdQueueMissingResource(lbl_80347398, resourceId, resourceId);
    resourceIdSlot = loaderTask->unk24;
    slotByteOffset = trackedIdCount * 4;
    resourceIdSlot = (bFinaWeaponLoaderWordView *)((char *)resourceIdSlot + slotByteOffset);
    resourceIdSlot->resourceId = resourceId;
    sprintf(fileName, bFinaWeaponStdNameFormat, baseName);
    bAddUniqueNamedFileRequest(lbl_80347398, fileName, resourceId);
    resourceIdSlot = loaderTask->unk24;
    slotByteOffset = (trackedIdCount + 1) * 4;
    resourceIdSlot = (bFinaWeaponLoaderWordView *)((char *)resourceIdSlot + slotByteOffset);
    resourceIdSlot->resourceId = resourceId;
    sprintf(fileName, bFinaWeaponZeroStdNameFormat, baseName);
    bAddUniqueNamedFileRequest(lbl_80347398, fileName, resourceId);
    resourceIdSlot = loaderTask->unk24;
    slotByteOffset = (trackedIdCount + 2) * 4;
    resourceIdSlot = (bFinaWeaponLoaderWordView *)((char *)resourceIdSlot + slotByteOffset);
    resourceIdSlot->resourceId = resourceId;
    return (s16)(trackedIdCount + 3);
}
