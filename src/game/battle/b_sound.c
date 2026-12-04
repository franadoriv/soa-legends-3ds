#include "game/battle/b_sound.h"
#include "game/system/game_state.h"

extern bSoundBattleContextView lbl_8030A10C;
extern UnkTask *lbl_803475A8, *lbl_80309E24[], *lbl_80309700[];
extern s32 memAllocFilled(void **, u32, u8);
extern void sndStopHandle(void *);
extern s32 sndLoadBankWithSamples(char *, void *, u32);
extern void *fioRequestLoad(char *), *fioTakeLoadedData(void *);
extern s32 fioIsLoadDone(void *);
extern char *strcpy(char *, const char *), *strcat(char *, const char *);
extern s32 sprintf(char *, const char *, ...);
extern void bCrewActionBuildActiveIndexList(s8 *);
extern s32 rand(void), battleGetEventSoundGroup(void);
extern s8 bActorModelFileNameToPartyIndex(char *);
extern void bActorBuildModelFileName(char *, s16, s16);
extern s16 bActorResolveBaseModelId(s16);
extern s32 sndIsHandleActive(void *), fn_80215F8C(void *);
extern void sndStartPreparedStream(void *);
extern s32 bActionUsesSharedMotion(s16, s16, UnkTask *);
extern s32 fn_800154BC(UnkTask *);
extern s32 bCommandHasMatchingEntry(bActorCommandEntry *, s16, s16, s16, s16, s16, bActorCommandNode *);


extern void *sndPrepareDspStream(s32, s32, s32, s32, s32, s32, char *);
extern void *sndPlaySequence(s32, s8, s8);
extern void sndSetHandleVolume(void *, s32), sndLoadBank(char *);
extern s32 bActionClassifySharedMotion(s16, s16), bActorUsesStatusReactionOverride(UnkTask *);
extern s32 bActorFindCompanionTask(UnkTask **);
extern s32 bStdFindActionOrCommandEntry(bActorCommandEntry *, s16, s16, s16, s16, s16, bSoundSequenceOverrideEntry **);

const bSoundSpecialActionStreamMap bSoundSpecialActionStreamIds = {{
    6600,6100,6101,6400,6000,6001,6002,6003,6800,6801,6700,6702,
    6500,6501,6502,6502,6502,6200,6201,6202,6203,6204,
    6300,6301,6302,6303,6304,0,6101
}};
const char bSoundStvBankNameFormat[13] = "STV%02d.SAMP";
const char bSoundDefaultBankName[14] = "B7000000.SAMP";
typedef struct bSoundCrewBankNameSet { char nameFormat[12], baseBankName[12], alternateBankName[12], primaryBankName[12]; } bSoundCrewBankNameSet;
const bSoundCrewBankNameSet bSoundCrewBankNames = {
    "CR%03d.SAMP", "CR000.SAMP", "CR101.SAMP", "CR100.SAMP"
};
const char bSoundBankPathFormat[10] = "/SOUND/%s";
typedef struct bSoundPathFormatSet { char stvBankPath[20], koStreamName[12], b702PaddedStreamName[12], b702StreamName[12]; } bSoundPathFormatSet;
const bSoundPathFormatSet bSoundPathFormats = {
    "/SOUND/STV%02d.SAMP", "KO%04dS%s", "B702%04dS%s", "B702%dS%s"
};
const char bSoundStreamExtension[8] = ".P04";
const char bSoundZeroPaddedStreamNameFormat[8] = "%03dS%s";
const char bSoundStreamNameFormat[8] = "%3dS%s";
const char bSoundDirectory[8] = "/SOUND/";

s16 bSoundSequenceIds[190] = {
    0,43,5,17,1,33,6,18,0,0,0,0,2,32,7,19,3,17,8,20,15,4,4,21,
    24,22,25,23,16,26,27,28,29,30,43,30,43,31,44,32,45,33,46,34,47,35,
    48,38,51,39,52,40,53,41,54,42,55,10,58,57,56,59,65,73,36,49,37,50,
    11,12,11,13,14,15,60,61,62,63,64,66,68,69,70,71,72,74,75,76,78,77,
    79,78,80,79,81,43,82,44,83,45,84,46,85,47,86,48,87,49,88,50,89,51,
    90,52,91,53,92,54,93,55,94,95,97,96,98,99,100,101,
    0,1,2,3,4,5,6,-1,-1,-1,7,8,9,10,11,12,13,-1,-1,-1,
    14,15,16,17,18,19,20,-1,-1,-1,21,22,23,24,25,26,27,21,21,21,
    -1,-1,-1,-1,102,103,104,28,29,30,31,32,105,9,33,34,35,36,37,38,39,-1
};

void bSoundQueueAlternatingStvBank(void)
{
    s16 bankId = bSoundGetActorStvBankBase();
    bSoundBattleContextView *soundContext = &lbl_8030A10C;
    bSoundStreamSlot *streamSlot;
    UnkTask *loadTask;
    bSoundSampleLoadWork *load;
    s8 streamIndex;
    if (soundContext->battleFlags & 0x1000) {
        soundContext->battleFlags &= ~0x1000;
        bankId++;
    } else {
        soundContext->battleFlags |= 0x1000;
    }
    for (streamIndex = 0; streamIndex < 2; streamIndex++) {
        if (lbl_8030A10C.streamSlots[streamIndex].handle != 0) {
            sndStopHandle(lbl_8030A10C.streamSlots[streamIndex].handle);
        }
    }
    loadTask = taskCreateAfterCurrent(lbl_803475A8, bSoundLoadSampleBanksTask);
    memAllocFilled(&loadTask->unk24, 0xAC, 0);
    load = loadTask->unk24;
    sprintf(load->bankNames[0], bSoundStvBankNameFormat, bankId);
    soundContext->battleFlags |= 0x80000000;
    load = loadTask->unk24;
    load->flags |= 0x80000000;
}

void bSoundInstallPendingPrimaryBank(void)
{
    bSoundBattleContextView *soundContext = &lbl_8030A10C;
    s8 bankIndex;
    for (bankIndex = 0; bankIndex < 1; bankIndex++) {
        if (soundContext->sampleBuffers[bankIndex] != 0) {
            sndLoadBankWithSamples(soundContext->samplePaths[bankIndex], soundContext->sampleBuffers[bankIndex], (soundContext->sampleBufferSizes[bankIndex] + 31) & ~31);
            soundContext->sampleBuffers[bankIndex] = 0;
            soundContext->sampleBufferSizes[bankIndex] = 0;
        }
    }
    lbl_8030A10C.pendingBankActorId = -1;
}

void bSoundQueueDefaultBank(void)
{
    UnkTask *loadTask = taskCreateAfterCurrent(lbl_803475A8, bSoundLoadSampleBanksTask);
    bSoundSampleLoadWork *load;
    memAllocFilled(&loadTask->unk24, 0xAC, 0);
    load = loadTask->unk24;
    strcpy(load->bankNames[0], bSoundDefaultBankName);
    lbl_8030A10C.battleFlags |= 0x80000000;
}

void bSoundQueueCrewBanks(s8 firstCrewIndex, s8 secondCrewIndex)
{
    UnkTask *loadTask = taskCreateAfterCurrent(lbl_803475A8, bSoundLoadSampleBanksTask);
    bSoundSampleLoadWork *load;
    memAllocFilled(&loadTask->unk24, 0xAC, 0);
    load = loadTask->unk24;
    sprintf(load->bankNames[0], bSoundCrewBankNames.nameFormat, firstCrewIndex);
    lbl_8030A10C.battleFlags |= 0x80000000;
    if (secondCrewIndex >= 0) {
        load = loadTask->unk24;
        load->flags |= 0x40000000;
        load = loadTask->unk24;
        sprintf(load->bankNames[1], bSoundCrewBankNames.nameFormat, secondCrewIndex);
    }
}



void bSoundLoadSampleBanksTask(UnkTask *task)
{
    bSoundSampleLoadWork *load = task->unk24;
    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
    case 1:
        sprintf(load->path, bSoundBankPathFormat, load->bankNames[load->bankIndex]);
        load->fileRequest = fioRequestLoad(load->path);
        task->unk19[0] = 2;
        break;
    case 2:
        if (fioIsLoadDone(load->fileRequest) == 1) {
            load->sampleBuffer = fioTakeLoadedData(load->fileRequest);
            lbl_8030A10C.sampleBuffers[load->bankIndex] = load->sampleBuffer;
            lbl_8030A10C.sampleBufferSizes[load->bankIndex] = 32;
            strcpy(lbl_8030A10C.samplePaths[load->bankIndex], load->path);
            if (load->flags & 0x80000000) {
                sndLoadBankWithSamples(load->path, load->sampleBuffer, 32);
                if ((load->flags & 0x40000000) && load->bankIndex == 0) {
                    load->bankIndex++;
                    task->unk19[0] = 1;
                } else {
                    task->unk19[0] = 3;
                }
            } else {
                if ((load->flags & 0x40000000) && load->bankIndex == 0) {
                    load->bankIndex++;
                    task->unk19[0] = 1;
                } else {
                    task->unk19[0] = 3;
                }
            }
        }
        break;
    case 3:
        lbl_8030A10C.battleFlags &= ~0x80000000;
        task->unk18 |= 0x40;
        break;
    }
}

void soundBuildStvSampPath(char *path)
{
    s16 bankBase = bSoundGetEventStvBankBase();
    sprintf(path, bSoundPathFormats.stvBankPath, (s16)(bankBase + rand() % 2));
}

s16 bSoundGetEventStvBankBase(void)
{
    s8 bankBase = 0;
    s8 partyOffset = 0;
    s8 partySlot;
    for (partySlot = 0; partySlot < 4; partySlot++) {
        switch (gameState.party[partySlot]) {
        case 4: partyOffset = 2; partySlot = 99; break;
        case 5: partyOffset = 4; partySlot = 99; break;
        }
    }
    switch (battleGetEventSoundGroup()) {
    case 4:
        bankBase = 6;
        break;
    case 23:
        bankBase = 6;
        break;
    case 27:
        bankBase = 12;
        break;
    case 17:
    case 18:
        bankBase = 12;
        break;
    case 19:
        bankBase = 14;
        break;
    case 12:
    case 24:
    case 25:
        bankBase = 18;
        break;
    case 29:
        bankBase = 24;
        break;
    case 13:
        bankBase = 26;
        break;
    case 21:
        bankBase = 28;
        break;
    case 30:
    case 35:
    case 40:
    case 45:
        bankBase = 34;
        break;
    case 50:
        bankBase = 40;
        break;
    case 65:
        bankBase = 46;
        break;
    case 70:
        bankBase = 52;
        break;
    case 85:
        bankBase = 58;
        break;
    case 105:
        bankBase = 64;
        break;
    case 110:
        bankBase = (partyOffset == 4) ? 28 : 70;
        break;
    }
    return (s8)partyOffset + (s8)bankBase;
}

s16 bSoundGetActorStvBankBase(void)
{
    char modelName[32];
    UnkTask *setupTask;
    s8 actorSlot;
    s8 bankBase = 0;
    s8 partyOffset = 0;
    bSoundActorSetupView *setup;
    for (actorSlot = 0; actorSlot < 12; actorSlot++) {
        setupTask = lbl_80309700[actorSlot];
        if (setupTask != 0) {
            setup = setupTask->unk24;
            bActorBuildModelFileName(modelName, setup->modelId, setup->actorKind);
            switch (bActorModelFileNameToPartyIndex(modelName)) {
            case 4: partyOffset = 2; break;
            case 5: partyOffset = 4; break;
            }
            switch ((s16)bActorResolveBaseModelId(setup->modelId)) {
            case 132:
                bankBase = 6;
                break;
            case 151:
                bankBase = 6;
                break;
            case 155:
                bankBase = 12;
                break;
            case 145:
            case 146:
                bankBase = 12;
                break;
            case 147:
                bankBase = 14;
                break;
            case 140:
            case 152:
            case 153:
                bankBase = 18;
                break;
            case 157:
                bankBase = 24;
                break;
            case 141:
                bankBase = 26;
                break;
            case 149:
                bankBase = 28;
                break;
            case 158:
            case 163:
            case 168:
            case 173:
                bankBase = 34;
                break;
            case 178:
            case 183:
            case 188:
                bankBase = 40;
                break;
            case 193:
                bankBase = 46;
                break;
            case 198:
            case 208:
                bankBase = 52;
                break;
            case 213:
            case 218:
            case 223:
                bankBase = 58;
                break;
            case 233:
                bankBase = 64;
                break;
            case 238:
                bankBase = (partyOffset == 4) ? 28 : 70;
                break;
            }
            if ((s8)bankBase != 0) {
                actorSlot = 14;
            }
        }
    }
    return (s8)partyOffset + (s8)bankBase;
}

/* NON_MATCHING: bSoundGetSpecialActionStreamId - Three aggregate and pointer forms preserve all scalar cases and29 signed fallback entries; local copy and index address formation differ. */
s16 bSoundGetSpecialActionStreamId(s16 actionSubtype)
{
    bSoundSpecialActionStreamMap streamMap = bSoundSpecialActionStreamIds;
    s16 *streamIds = streamMap.streamIds;
    switch (actionSubtype) {
    case 210:
    case 211:
    case 212:
    case 213:
        return 100;
    case 64:
        return 201;
    case 40:
        return 200;
    case 20:
    case 37:
        return 300;
    case 63:
        return 301;
    case 47:
        return 302;
    case 270:
    case 271:
        return 400;
    case 162:
        return 502;
    case 22:
        return 503;
    case 70:
        return 500;
    case 71:
        return 501;
    case 28:
    case 29:
    case 49:
    case 50:
    case 62:
    case 68:
    case 69:
    case 73:
    case 78:
    case 82:
    case 87:
    case 88:
    case 89:
    case 200:
    case 201:
        return 600;
    case 98:
    case 106:
    case 107:
    case 108:
    case 109:
    case 110:
    case 111:
    case 113:
    case 115:
        return 601;
    case 67:
        return 604;
    case 114:
        return 605;
    case 74:
        return 602;
    case 97:
        return 700;
    case 96:
        return 701;
    case 13:
        return 800;
    case 39:
        return 900;
    case 56:
    case 75:
        return 901;
    case 181:
        return 1003;
    case 51:
        return 1004;
    case 180:
        return 1000;
    case 182:
        return 1002;
    case 53:
    case 66:
    case 183:
    case 184:
        return 1001;
    case 92:
    case 93:
        return 1100;
    case 170:
        return 1200;
    case 15:
    case 52:
        return 1300;
    case 1:
        return 1400;
    case 191:
        return 1500;
    case 250:
    case 251:
        return 1600;
    case 38:
        return 1700;
    case 12:
        return 1800;
    case 26:
        return 1900;
    case 260:
        return 2000;
    case 190:
        return 2100;
    case 4:
        return 2200;
    case 31:
        return 2201;
    case 32:
    case 33:
        return 2202;
    case 61:
        return 2203;
    case 44:
        return 2300;
    case 57:
        return 2301;
    case 41:
        return 2400;
    case 72:
    case 81:
        return 2500;
    case 79:
    case 80:
        return 2501;
    case 9:
        return 2600;
    case 160:
        return 2601;
    case 34:
        return 2602;
    case 55:
        return 2603;
    case 58:
        return 2604;
    case 21:
        return 2700;
    case 19:
        return 2701;
    case 100:
        return 2800;
    case 99:
        return 2900;
    case 17:
        return 3000;
    case 220:
        return 3100;
    case 27:
        return 3200;
    case 43:
    case 90:
        return 3300;
    case 48:
        return 3400;
    case 45:
    case 94:
        return 3500;
    case 83:
        return 3600;
    case 84:
        return 3700;
    case 0:
        return 3900;
    case 54:
    case 59:
        return 4000;
    case 30:
        return 4100;
    case 42:
        return 4200;
    case 7:
        return 4300;
    case 8:
        return 4301;
    case 36:
        return 4400;
    case 23:
        return 4500;
    case 24:
        return 4600;
    case 5:
        return 4700;
    case 65:
        return 4800;
    case 46:
        return 4801;
    case 86:
        return 4802;
    case 60:
        return 4900;
    case 25:
        return 5000;
    case 11:
    case 119:
        return 5100;
    case 2:
        return 5200;
    case 230:
        return 5300;
    case 76:
        return 5400;
    case 77:
        return 5800;
    default:
        if (actionSubtype >= 280 && actionSubtype <= 308) {
            return streamIds[actionSubtype - 280];
        }
        return -1;
    }
}

void bSoundReleaseStoppedStreamTask(UnkTask *task)
{
    bSoundStreamSlot *streamSlots;
    s8 *slotIndex;
    streamSlots = lbl_8030A10C.streamSlots;
    slotIndex = task->unk24;
    if (streamSlots[*slotIndex].handle != 0 && sndIsHandleActive(streamSlots[*slotIndex].handle) == 0) {
        streamSlots[*slotIndex].handle = 0;
        lbl_8030A10C.streamSlots[*slotIndex].actorId = -1;
    }
    if (streamSlots[*slotIndex].handle == 0) {
        task->unk18 |= 0x40;
    }
}

void bSoundStartActorSharedMotionStream(UnkTask *actorTask)
{
    bActorState *actor = ((bActorWork *)actorTask->unk24)->actor;
    bSoundStreamSlot *streamSlot;
    UnkTask *cleanupTask;
    s8 *slotIndex, streamIndex;
    if (bActionUsesSharedMotion(actor->actionKind, actor->actionSubtype, actorTask) || actor->actionKind == 21 ||
        actor->actionKind == 22 || actor->unk10 == 23 || actor->unk10 == 16) {
            for (streamIndex = 0; streamIndex < 2; streamIndex++) {
            if (lbl_8030A10C.streamSlots[streamIndex].actorId == actor->slotId && lbl_8030A10C.streamSlots[streamIndex].handle != 0 && lbl_8030A10C.streamSlots[streamIndex].streamMode == 0) {
                sndStartPreparedStream(lbl_8030A10C.streamSlots[streamIndex].handle);
                cleanupTask = taskCreateAfterCurrent(lbl_803475A8, bSoundReleaseStoppedStreamTask);
                memAllocFilled(&cleanupTask->unk24, 1, 0);
                slotIndex = cleanupTask->unk24;
                *slotIndex = streamIndex;
                break;
            }
        }
    }
}

/* NON_MATCHING: bSoundBuildActorStreamName - Signed roster loop and fallback reviewed against original; pooled string addressing and an extra roster setup move remain after timed permutation and three manual trials. */
s32 bSoundBuildActorStreamName(char *streamName, s16 actionKind, s16 actionSubtype, UnkTask *actorTask, s8 streamMode)
{
    char streamExtension[8];
    const bSoundPathFormatSet *formats = &bSoundPathFormats;
    s8 actorIndex;
    UnkTask **actorTasks;
    bActorState *currentActor;
    s32 variant;
    s16 streamId;
    bActorState *actor = ((bActorWork *)actorTask->unk24)->actor;
    strcpy(streamExtension, bSoundStreamExtension);
    switch (streamMode) {
    case 0:
        sprintf(streamName, formats->koStreamName, actionSubtype, streamExtension);
        return 1;
    case 1:
        if (bCommandHasMatchingEntry(((bActorWork *)actorTask->unk24)->resource->commands,
            actionKind, actionSubtype, 59, 3, 2, actor->commandNodes)) {
            switch (actionKind) {
            case 24:
                if (actionSubtype == 61) {
                    actorIndex = 0;
                    actorTasks = lbl_80309E24;
                    for (; actorIndex < 12; actorTasks++, actorIndex++) {
                        if (*actorTasks != 0 && fn_800154BC(*actorTasks) == 0) {
                            switch (bActorModelFileNameToPartyIndex(((bActorWork *)(*actorTasks)->unk24)->resource->fileName)) {
                            case 3: variant = 0; goto found;
                            case 4: variant = 1; goto found;
                            case 5: variant = 2; goto found;
                            }
                        }
                    }
                    variant = 0;
found:
                    sprintf(streamName, bSoundZeroPaddedStreamNameFormat, (s8)variant * 100 + 461, streamExtension);
                } else {
                    sprintf(streamName, formats->koStreamName, actionSubtype, streamExtension);
                }
                return 1;
            }
            return 0;
        }
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 9:
        if (bCommandHasMatchingEntry(((bActorWork *)actorTask->unk24)->resource->commands,
            actionKind, actionSubtype, 59, 3, 2, actor->commandNodes)) {
            switch (actionKind) {
            case 29:
                streamId = bSoundGetSpecialActionStreamId(actionSubtype);
                if (streamId < 0) {
                    return 0;
                }
                sprintf(streamName, formats->b702PaddedStreamName, streamId, streamExtension);
                return 1;
            case 14:
                currentActor = ((bActorWork *)actorTask->unk24)->actor;
                switch (bActorResolveBaseModelId(currentActor->modelId)) {
                case 99: case 136: streamId = 5600; break;
                case 77: case 154: streamId = 5601; break;
                case 23: streamId = 5604; break;
                case 70: streamId = 5614; break;
                case 238: streamId = 5621; break;
                default: streamId = (s16)(currentActor->modelId + 5472); break;
                }
                sprintf(streamName, formats->b702PaddedStreamName, streamId, streamExtension);
                return 1;
            case 20:
                streamId = bSoundGetAction20StreamId(actorTask);
                if (streamId < 0) {
                    return 0;
                }
                sprintf(streamName, bSoundStreamNameFormat, streamId, streamExtension);
                return 1;
            case 26:
            case 27:
            case 28:
                streamId = bSoundGetAction26To28StreamId(actorTask);
                if (streamId < 0) {
                    return 0;
                }
                if (streamId >= 5000) {
                    sprintf(streamName, formats->b702StreamName, streamId, streamExtension);
                } else {
                    sprintf(streamName, bSoundStreamNameFormat, streamId, streamExtension);
                }
                return 1;
            case 30:
                currentActor = ((bActorWork *)actorTask->unk24)->actor;
                switch (bActorResolveBaseModelId(currentActor->modelId)) {
                case 99: case 136: streamId = 5500; break;
                case 77: case 154: streamId = 5501; break;
                case 151: streamId = 5504; break;
                case 152: streamId = 5512; break;
                case 70: streamId = 5514; break;
                case 238: streamId = 5521; break;
                default: streamId = (s16)(currentActor->modelId + 5372); break;
                }
                sprintf(streamName, formats->b702PaddedStreamName, streamId, streamExtension);
                return 1;
            }
            return 0;
        }
        break;
    case 6:
        streamId = bSoundGetAction21StreamId(actorTask);
        if (streamId < 0) { return 0; }
        sprintf(streamName, bSoundStreamNameFormat, streamId, streamExtension);
        return 1;
    case 7:
        streamId = bSoundGetAction16StreamId(actorTask);
        if (streamId < 0) { return 0; }
        sprintf(streamName, bSoundStreamNameFormat, streamId, streamExtension);
        return 1;
    case 8:
        streamId = bSoundGetAction17StreamId(actorTask);
        if (streamId < 0) { return 0; }
        sprintf(streamName, bSoundStreamNameFormat, streamId, streamExtension);
        return 1;
    }
    return 0;
}

s16 bSoundGetAction17StreamId(UnkTask *actorTask)
{
    switch (bActorModelFileNameToPartyIndex(((bActorWork *)actorTask->unk24)->resource->fileName)) {
    default: return -1;
    case 0: return 141;
    case 1: return 241;
    case 2: return 341;
    case 3: return 441;
    case 4: return 541;
    case 5: return 641;
    }
}

s16 bSoundGetAction16StreamId(UnkTask *actorTask)
{
    switch (bActorModelFileNameToPartyIndex(((bActorWork *)actorTask->unk24)->resource->fileName)) {
    default: return -1;
    case 0: return 150;
    case 1: return 250;
    case 2: return 350;
    case 3: return 450;
    case 4: return 550;
    case 5: return 650;
    }
}

s16 bSoundGetAction21StreamId(UnkTask *actorTask)
{
    switch (bActorModelFileNameToPartyIndex(((bActorWork *)actorTask->unk24)->resource->fileName)) {
    default: return -1;
    case 0: return 151;
    case 1: return 251;
    case 2: return 351;
    case 3: return 451;
    case 4: return 551;
    case 5: return 651;
    }
}

s16 bSoundGetAction20StreamId(UnkTask *actorTask)
{
    s16 streamId;
    switch (bActorModelFileNameToPartyIndex(((bActorWork *)actorTask->unk24)->resource->fileName)) {
    case -1: return -1;
    case 0: streamId = 152; break;
    case 1: streamId = 252; break;
    case 2: streamId = 352; break;
    case 3: streamId = 452; break;
    case 4: streamId = 552; break;
    case 5: streamId = 652; break;
    }
    return streamId;
}

/* NON_MATCHING: bSoundGetAction26To28StreamId - Three width and arithmetic forms preserve all paths; extra narrowing and result scheduling differ. */
s16 bSoundGetAction26To28StreamId(UnkTask *actorTask)
{
    bActorWork *actorWork = actorTask->unk24;
    bActorState *actor = actorWork->actor;
    s16 streamId;
    switch (bActorModelFileNameToPartyIndex(actorWork->resource->fileName)) {
    case -1:
        switch (actor->modelId) {
        case 132:
        case 151: return 5700;
        case 140:
        case 152: return 5701;
        default: return -1;
        }
    case 0: streamId = 153; break;
    case 1: streamId = 253; break;
    case 2: streamId = 353; break;
    case 3: streamId = 453; break;
    case 4: streamId = 553; break;
    case 5: streamId = 653; break;
    }
    switch (actor->actionKind) {
    case 28: streamId += 4; break;
    case 27: break;
    default: streamId = (s16)(streamId + rand() % 3 + 1); break;
    }
    return streamId;
}

/* NON_MATCHING: bSoundPrepareActorActionAudio - Six forms resolve byte versus full-word results and preserve the direct loader call; result and parameter allocation plus merge moves differ. */
s32 bSoundPrepareActorActionAudio(UnkTask *actorTask, s16 actionKind, s16 actionSubtype, s16 otherActionKind, s16 otherActionSubtype)
{
    bActorState *actor = ((bActorWork *)actorTask->unk24)->actor;
    s32 result, firstStatus, secondStatus;
    if (!(actor->motionFlags & 0x20)) {
        return 0;
    }
    if (actor->motionFlags & 0x8000) {
        actor->motionFlags &= ~0x20;
        return 0;
    }
    switch (actionKind) {
    case 21:
    case 22:
        firstStatus = bSoundPrepareActorStream(actionKind, otherActionSubtype, 6, actorTask);
        if (actor->flags & 0x800000) {
            secondStatus = 0;
        } else {
            secondStatus = bSoundPrepareActorStream(otherActionKind, otherActionSubtype, 0, actorTask);
        }
        if ((s8)secondStatus < 0 || (s8)firstStatus < 0) {
            result = -1;
        } else {
            result = (s8)(secondStatus + firstStatus);
        }
        break;
    case 16:
    case 23:
        firstStatus = bSoundPrepareActorStream(otherActionKind, otherActionSubtype, 0, actorTask);
        secondStatus = bSoundPrepareActorStream(16, otherActionSubtype, 7, actorTask);
        if ((s8)firstStatus < 0 || (s8)secondStatus < 0) {
            result = -1;
        } else {
            result = (s8)(firstStatus + secondStatus);
        }
        break;
    case 17:
        result = bSoundPrepareActorStream(actionKind, -1, 8, actorTask);
        break;
    case 24:
        if (actionSubtype == 60) {
            bSoundQueueCrewActionBanks();
            lbl_8030A10C.pendingBankActorId = actor->slotId;
            lbl_8030A10C.sampleBuffers[0] = 0;
            result = 1;
        } else {
            result = bSoundPrepareActorStream(actionKind, actionSubtype, 1, actorTask);
        }
        break;
    case 29:
        switch (bActionClassifySharedMotion(29, actionSubtype)) {
        case 0:
            result = bSoundPrepareActorStream(actionKind, actionSubtype, 2, actorTask);
            break;
        case 1:
            result = bSoundPrepareActorStream(otherActionKind, otherActionSubtype, 0, actorTask);
            break;
        case 2:
            bSoundPrepareActorStream(actionKind, actionSubtype, 2, actorTask);
            result = bSoundPrepareActorStream(otherActionKind, otherActionSubtype, 0, actorTask);
            break;
        }
        break;
    case 14:
        result = bSoundPrepareActorStream(actionKind, actionSubtype, 3, actorTask);
        break;
    case 26:
    case 27:
    case 28:
        result = bSoundPrepareActorStream(actionKind, actionSubtype, 4, actorTask);
        break;
    case 30:
        result = bSoundPrepareActorStream(actionKind, actionSubtype, 5, actorTask);
        break;
    case 20:
        result = bSoundPrepareActorStream(actionKind, actionSubtype, 9, actorTask);
        break;
    default:
        result = 0;
        break;
    }
    if ((s8)result >= 0) {
        actor->motionFlags &= ~0x20;
    }
    return result;
}

/* NON_MATCHING: bSoundQueueCrewActionBanks - Five forms preserve the complete terminated-roster scan and loader setup; pool bases, register lifetimes and conditional string selection differ. */
void bSoundQueueCrewActionBanks(void)
{
    s8 crewIndices[32];
    const bSoundCrewBankNameSet *bankNames = &bSoundCrewBankNames;
    UnkTask *loadTask;
    bSoundSampleLoadWork *load;
    s8 *crewIndex, rosterIndex;
    u8 hasPrimaryCrew = 0;
    loadTask = taskCreateAfterCurrent(lbl_803475A8, bSoundLoadSampleBanksTask);
    memAllocFilled(&loadTask->unk24, 0xAC, 0);
    load = loadTask->unk24;
    strcpy(load->bankNames[0], bankNames->baseBankName);
    load = loadTask->unk24;
    load->flags |= 0x80000000;
    load = loadTask->unk24;
    load->flags |= 0x40000000;
    bCrewActionBuildActiveIndexList(crewIndices);
    crewIndex = crewIndices;
    for (rosterIndex = 0; rosterIndex < 22; rosterIndex++, crewIndex++) {
        if (*crewIndex < 0) {
            break;
        }
        if (*crewIndex < 11) {
            hasPrimaryCrew |= 1;
        }
    }
    load = loadTask->unk24;
    strcpy(load->bankNames[1], (hasPrimaryCrew & 1) ? bankNames->primaryBankName : bankNames->alternateBankName);
}

s32 bSoundPrepareActorStream(s16 actionKind, s16 actionSubtype, s8 streamMode, UnkTask *actorTask)
{
    char streamPath[32];
    char streamName[16];
    bActorState *actor = ((bActorWork *)actorTask->unk24)->actor;
    s8 streamIndex, freeSlot;
    for (streamIndex = 0; streamIndex < 2; streamIndex++) {
        if (lbl_8030A10C.streamSlots[streamIndex].actorId == actor->slotId && lbl_8030A10C.streamSlots[streamIndex].actionKind == actionKind &&
            lbl_8030A10C.streamSlots[streamIndex].actionSubtype == actionSubtype && lbl_8030A10C.streamSlots[streamIndex].streamMode == streamMode) {
            return 1;
        }
    }
    freeSlot = -1;
    for (streamIndex = 0; streamIndex < 2; streamIndex++) {
        if (lbl_8030A10C.streamSlots[streamIndex].handle == 0) {
            freeSlot = streamIndex;
            break;
        }
    }
    if (freeSlot < 0) {
        return 0;
    }
    if (bSoundBuildActorStreamName(streamName, actionKind, actionSubtype, actorTask, streamMode)) {
        strcpy(streamPath, bSoundDirectory);
        strcat(streamPath, streamName);
        lbl_8030A10C.streamSlots[freeSlot].handle = sndPrepareDspStream(2, 0x5622, 2, 0, 0, 0, streamPath);
        if (lbl_8030A10C.streamSlots[freeSlot].handle != 0) {
            lbl_8030A10C.streamSlots[freeSlot].actorId = actor->slotId;
            lbl_8030A10C.streamSlots[freeSlot].actionKind = actionKind;
            lbl_8030A10C.streamSlots[freeSlot].actionSubtype = actionSubtype;
            lbl_8030A10C.streamSlots[freeSlot].streamMode = streamMode;
            return 1;
        }
        lbl_8030A10C.streamSlots[freeSlot].actorId = -1;
        return -1;
    }
    return 0;
}

void bSoundPlayActorBank7Sequence(bActorState *actor)
{
    s32 sequenceId = bSoundGetActorSequenceId(actor->slotId, 2);
    sndPlaySequence(0, 7, (s8)sequenceId);
}

/* NON_MATCHING: bSoundPollActorAudioReady - Three slot and counter forms preserve owner checks and completion states; address formation and final conditional return differ. */
s32 bSoundPollActorAudioReady(UnkTask *actorTask)
{
    bActorState *actor = ((bActorWork *)actorTask->unk24)->actor;
    bSoundBattleContextView *soundContext = &lbl_8030A10C;
    bSoundStreamSlot *streamSlot;
    u8 streamCount = 0;
    s8 streamIndex;
    if (soundContext->pendingBankActorId == actor->slotId) {
        if (soundContext->sampleBuffers[0] != 0 && soundContext->sampleBuffers[1] != 0) {
            soundContext->pendingBankActorId = -1;
            return 1;
        }
        return 0;
    }
    for (streamIndex = 0; streamIndex < 2; streamIndex++) {
        if (actor->slotId == lbl_8030A10C.streamSlots[streamIndex].actorId && lbl_8030A10C.streamSlots[streamIndex].handle != 0) {
            if (fn_80215F8C(lbl_8030A10C.streamSlots[streamIndex].handle) == 0) {
                return 0;
            }
            streamCount++;
        }
    }
    if ((s8)streamCount == 0) {
        return -1;
    }
    return 1;
}

void bSoundPlayTargetedReactionSequence(UnkTask *actorTask, s8 sourceActorId)
{
    bActorState *actor = ((bActorWork *)actorTask->unk24)->actor;
    s8 soundMode = 0;
    s32 sequenceId;
    void *sequenceHandle;
    switch (actor->actionKind) {
    case 13: soundMode = 2; break;
    case 12: soundMode = 4; break;
    }
    if (soundMode != 4) {
        sequenceId = bSoundGetActorSequenceId(sourceActorId, soundMode);
    } else {
        sequenceId = bSoundGetActorSequenceId(actor->slotId, soundMode);
    }
    sequenceHandle = sndPlaySequence(0, (s8)lbl_8030A10C.sequenceBankId, (s8)sequenceId);
    if (sequenceHandle != 0) {
        sndSetHandleVolume(sequenceHandle, -16);
    }
}

void bSoundPlayHitReactionSequence(UnkTask *actorTask)
{
    bActorState *actor = ((bActorWork *)actorTask->unk24)->actor;
    UnkTask *targetTask;
    s32 useDefaultSequence = 0;
    s8 soundMode;
    s32 sequenceId;
    if (actor->actionFlags & 0x100000) {
        return;
    }
    targetTask = bActorFindTaskById(actor->targetId);
    if (targetTask != 0 && bActorUsesStatusReactionOverride(targetTask)) {
        useDefaultSequence = 1;
    }
    if (useDefaultSequence) {
        sequenceId = bSoundGetActorSequenceId(0, 0);
    } else {
        switch (actor->reactionSourceKind) {
        case 4: case 9: soundMode = 0; break;
        case 5: case 10: soundMode = 1; break;
        case 8: soundMode = 3; break;
        default: return;
        }
        if (actor->actionFlags & 0x20) {
            return;
        }
        if (actor->actionFlags & 0x40) {
            soundMode = 4;
        }
        if (soundMode != 4) {
            sequenceId = bSoundGetActorSequenceId(actor->reactionSourceId, soundMode);
        } else {
            sequenceId = bSoundGetActorSequenceId(actor->slotId, soundMode);
        }
    }
    sndPlaySequence(0, (s8)lbl_8030A10C.sequenceBankId, (s8)sequenceId);
}

s32 bSoundGetActorSequenceId(s32 actorId, s8 soundMode)
{
    UnkTask *actorTask = bActorGetTaskByIdOrDefault((s8)actorId);
    s8 partyIndex = bActorModelFileNameToPartyIndex(((bActorWork *)actorTask->unk24)->resource->fileName);
    s16 sequenceIndex;
    if (partyIndex >= 0) {
        if (partyIndex != 2) {
            if (soundMode == 4) {
                sequenceIndex = 24;
            } else {
                sequenceIndex = (s16)(soundMode + partyIndex * 4);
            }
        } else {
            if (bActorFindCompanionTask(&actorTask)) {
                return bSoundGetResourceSequenceId(actorTask, soundMode);
            }
            switch (soundMode) {
            default: case 0: sequenceIndex = 39; break;
            case 1: sequenceIndex = 39; break;
            case 2: sequenceIndex = 57; break;
            case 3: sequenceIndex = 40; break;
            case 4: sequenceIndex = 25; break;
            }
        }
        return bSoundSequenceIds[sequenceIndex];
    }
    return bSoundGetResourceSequenceId(actorTask, soundMode);
}

s32 bSoundGetResourceSequenceId(UnkTask *actorTask, s8 soundMode)
{
    bSoundSequenceOverrideEntry *overrideEntry;
    bSoundSequenceOverrides *overrides;
    s16 sequenceIndex;
    switch (soundMode) {
    default: case 0: sequenceIndex = 33; break;
    case 1: sequenceIndex = 39; break;
    case 2: sequenceIndex = 57; break;
    case 3: sequenceIndex = 40; break;
    case 4: sequenceIndex = 25; break;
    }
    if (soundMode != 2 && bStdFindActionOrCommandEntry(((bActorWork *)actorTask->unk24)->resource->commands,
        0, 0, 54, 3, 1, &overrideEntry)) {
        overrides = overrideEntry->overrides;
        switch (soundMode) {
        default: case 0: case 2: sequenceIndex = overrides->mode0SequenceIndex; break;
        case 1: sequenceIndex = overrides->mode1SequenceIndex; break;
        case 3: sequenceIndex = (s16)(overrides->mode0SequenceIndex + 1); break;
        case 4: sequenceIndex = overrides->mode4SequenceIndex; break;
        }
    }
    return bSoundSequenceIds[sequenceIndex];
}

s16 bSoundGetSequenceId(s16 sequenceIndex)
{
    return bSoundSequenceIds[sequenceIndex];
}

void bSoundLoadRandomActorStvBank(void)
{
    char bankPath[32];
    char bankName[16];
    s16 bankBase = bSoundGetActorStvBankBase();
    sprintf(bankName, bSoundStvBankNameFormat, (s16)(bankBase + rand() % 2));
    sprintf(bankPath, bSoundBankPathFormat, bankName);
    sndLoadBank(bankPath);
}

s32 bEffectGetSpriteDepthLayer(u32 effectFlags)
{
    if (effectFlags & 0x80) {
        return 1;
    }
    if (effectFlags & 0x40) {
        return 2;
    }
    return (effectFlags & 0x10) ? 3 : 0;
}
