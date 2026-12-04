#include "game/sound/scene_audio_nametag.h"
#include "game/system/fio.h"
#include "game/sound/sound.h"

typedef struct sndSceneLocation {
    s32 area;
    s32 number;
    s8 variant;
    u8 unk9[3];
} sndSceneLocation;

typedef struct sndSceneSampleEntry {
    s16 number, variant, sampleBankNumber;
} sndSceneSampleEntry;

typedef struct sbNametagBinding {
    void *panelResource;
    u32 objectId;
} sbNametagBinding;

extern const char lbl_802B3388[];
extern const char lbl_802B339C[];
extern const sndSceneSampleEntry lbl_802E5900[];
extern sbNametagBinding lbl_80308EB8[];
extern u32 lbl_80347284;
extern void mapParsePendingWarpName(sndSceneLocation *scene);
extern void mapReleaseTaskRecordAndCollider(UnkTask *task);
extern s32 sprintf(char *, const char *, ...);

char sndSceneSamplePath[32];
u32 lbl_80346ED0;
void *sndSceneSampleData;
akFioFile *sndSceneSampleFile;

/* NON_MATCHING: sndPollSceneSampleLoad - pass 1: the original reloads unused ED0 into r5 for a two-argument loader; callee and completion result reviewed. */
s32 sndPollSceneSampleLoad(void)
{
    if (fioPollAsyncRead(sndSceneSampleFile) != 2) {
        return 0;
    }
    fioClose(sndSceneSampleFile);
    sndLoadBankWithSamples(sndSceneSamplePath, sndSceneSampleData);
    return 1;
}

/* NON_MATCHING: sndBeginSceneSampleLoad - pass 1: table-loop scheduling and unused ED0 request load differ; signed six-byte records and actual two-argument request ABI reviewed. */
void sndBeginSceneSampleLoad(void)
{
    sndSceneLocation destination;
    const sndSceneSampleEntry *mapping;
    s16 sampleBankNumber;
    s32 mappingIndex;
    akFioFile *sampleFile;

    sndUnloadBankAndLaterGroups(3);
    sndLoadBank(lbl_802B3388);
    mapParsePendingWarpName(&destination);
    mapping = lbl_802E5900;
    sampleBankNumber = 30;
    for (mappingIndex = 0; mapping->number != -1; mappingIndex++, mapping++) {
        if (destination.number == mapping->number && destination.variant == mapping->variant) {
            sampleBankNumber = lbl_802E5900[mappingIndex].sampleBankNumber;
            break;
        }
    }
    sprintf(sndSceneSamplePath, lbl_802B339C, sampleBankNumber);
    sampleFile = fioOpenAsync(sndSceneSamplePath);
    sndSceneSampleFile = sampleFile;
    sndSceneSampleData = 0;
    fioSetAsyncReadBufferSlot(sampleFile, &sndSceneSampleData);
}

/* NON_MATCHING: nametag - pass 1: request-slot and work-pointer register scheduling differ; signed parameter count, wrapping counter and cleanup callback reviewed. */
void nametag(UnkTask *task)
{
    sbNametagWork *work;
    sbNametagParameters *parameters;
    u32 objectId;
    u32 bindingIndex;

    switch (task->unk19[0]) {
    case 0:
    case 254:
        work = task->unk24;
        parameters = work->definition->parameters;
        objectId = parameters->parameterCount > 14 ? parameters->objectId : 0;
        bindingIndex = lbl_80347284;
        lbl_80308EB8[bindingIndex].objectId = objectId;
        work = task->unk24;
        lbl_80308EB8[bindingIndex].panelResource = work->definition->panelResource;
        lbl_80347284 = bindingIndex + 1;
        task->unk19[0] = 1;
        break;
    case 255:
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}
