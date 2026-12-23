#include "game/field/map_scene.h"
#include "game/memory.h"
#include "game/controller.h"
#include "game/system/game_state.h"
#ifdef PORT_GUEST
#include "port_naval.h"
#endif


void GXInvalidateTexAll(void);
u32 OSGetTick(void);
void append(UnkTask *);
u32 mapGenerateAppendObjectId(void);
void mapResetAppendObjectIdCounter(void);
s32 fldPollBattleResults(void);
void fldInitBattleResults(void);
s32 fldUpdateScreenTransitionWithoutFog(s32);
void fldInitScreenTransitionDrawState(void);
s32 battleUpdateFieldEncounter(void);
void battleReleaseFieldEncounterResources(void);
void battleLoadEncountTables(void);
void * fldActorReleaseTaskResources(UnkTask *);
BOOL fldActorLoadTextures(void *);
void * mldRecordGetModelByIndex(void **, void *, s32);
s32 fldHasEntryPreloads(void);
s32 fldPollEntryPreloads(void);
void fldLoadFieldTileFiles(void);
void fldClearCellTaskTable(void);
s32 mapIsSkyTravelScene(void);
s32 fldEnvUpdateActorVisibility(void *);
void fldEnvSetSourceId(u16);
void fogSetPendingRange(f32, f32);
void fogSetPendingColor(u32);
void fogSetPendingEnabled(s8);
void fldEnvSetEnabled(s8);
void fldEnvUpdate(void);
void fldEnvInit(void);
void mapPollMinimapToggle(void);
void mapClearMinimapSelection(void);
void mapInitMinimap(void);
void mldUnloadGroupByName(char *);
void * mldTakeLoadedGroup(void *);
void * mldRequestGroupLoad(char *, s32);
UnkTask * msgWindowCreateTask(void);
void objDefaultAct(UnkTask *);
void *mldRequestPlayerGroupLoad(void);
s32 debugFormatAndDiscardLines(u32, const char *, ...);
void sbRegisterShipTask(UnkTask *);
void sbAdvanceSceneClock(void);
void sbUpdateActiveShipAndCommands(void);
void sbUpdateSceneAndScriptStatus(void);
void sbReleaseBattleScene(void);
void sbInitBattleShipsAndHud(void);
void sbInitBattleScene(void);
void sndDestroyAllEmitterTasks(void);
void sndInitEmitterTasks(void);
void taskMarkForRemoval(UnkTask *);
UnkTask * fldCreateObjectTask(UnkTask *, UnkTaskCallback);
void modelInitDrawCallbacks(void);
void gfxSetClipZ(f32, f32);
void drawStatePop(void *);
s32 drawStatePush(void *);
void fadeRequestTaskStop(void);
void fadeInitTasks(void);
void fioSplitPath(char *, char *, char *);
BOOL dvdFileExists(const char *path);
void spriteDrawImageQuadsFineDepthDefaultTexture(void *, f32, f32, f32, f32, s32, s32, s32);
void spriteDrawImageQuadsWithStateDefaultTexture(void *, f32, f32, f32, f32, s32, s32, s32);
void spriteDrawFieldImageTilesWithState(void *, f32, f32, f32, f32, s32, s32);
s32 padRumbleStop(s32);
s32 padRumbleUpdate(s32, void *);
s32 padHasRumbleMotor(s32);
void lightInitDefaults(void);
void mldRequestDestroyAllLoadTasks(void);
void mldClearLoadTaskTable(void);
void debugPrintf(const char *format, ...);
void mainSetMode(s32);
void texAnimCacheDestroy(void *);
s32 texAnimCacheInit(void *, s16);
void * idmemFindOrAlloc(u32, u32, u32, u32);
void idmemFreeAll(void);
void fn_801E1D30(void);
void * textQueueString(s16, s16, const u8 *);
void textResetDrawStateAndQueue(void);
void actorDrawStaticModel(void *);
void actorRecordModelWithCurrentState(void *);
void actorDrawInitDefaults(void);
s32 motionSampleTranslationRotationAtFrame(void *, void *, void *, f32);
void partyRecalcDerivedStats(void);
s32 scptUnload(void);
void scptSetSystemVar15(s32);
void scptUpdate(void);
void scptInitial(void);
void sndWaitForBankLoad(void);
void sndResumePausedMusic(void);
void sndPauseCurrentMusic(void);
void sndStopHandle(u32);
void sndStopEffectSequencesForTransition(void);
void sndStopAllSequencesAndStreams(void);
u32 sndPlaySequence(s32, s8, s8);
s32 sndQueueMusicSequence(s32, s32, s32);
void sndUnloadBankAndLaterGroups(s32);
void sndLoadBank(const char *);
void colliderUpdateWorldShapes(void *);
void colliderListRemove(void *);
BOOL taskRequestDestroy(UnkTask *);
void taskInitFullRootList(void);
void taskSetPriorityLimit(s32);
void gfxCaptureFrameToTexture(void);
BOOL texReloadScreenCaptureFromFile(void);
BOOL texEnsureScreenCapture(s32);
s32 texListRelease(void *, s32);
s32 texLoadTexList(void *);
void texReleaseSceneTextures(void);
void cameraInitDefaults(void);
void fn_80290EA8(s32);
void * memcpy(void *, const void *, u32);
s32 scptArrayAlloc(void);
s32 scptLoad(const char *);
s32 sprintf(char *, const char *, ...);
char * strcat(char *, const char *);
s32 strcmp(const char *, const char *);
char * strcpy(char *, const char *);

void cameraCancelModeRequest(void);
void battleResetEntryTransition(void);
void scptEventFreeRecords(void);
void scptEventFlushPendingRecords(void);
void scptEventInitRecords(s32);
MapResource *mldFindGroupRecordByBaseName(char *);
void mldReleaseAllGroupRecords(void);
void mldInitGroupRecords(void);
void mldReleaseGroup(MapFile *);
s32 fldGetMapNameCount(void);
void fldPlayerResetPlacementRequest(void);
void fldPlayerSelectShadowSceneMode(void);
void effLensFlareFlushQuadQueue(void);
void mapRequestSaveMenu(void);
void mapDestroySaveMenuTransitionTask(void);
void mapCreateSaveMenuTransitionTask(void);
s32 sndPollSceneSampleLoad(void);
void sndBeginSceneSampleLoad(void);
s32 sbIsShipBattleMap(void);
void fldFlightHudLoadForFieldMode(void);
void statusMenuDestroyControllerTask(void);
void statusMenuCreateControllerTask(void);
void statusMenuDrawWidgetFrame(MapRenderRequest *);
void gfxApplyDrawState(void);
void drawStateInitConstantAttributes(void *);
void fn_801CAE8C(void);
void lightApplyAllParams(void);
void actorRecordModelWithActorState(MapWork *);
void characterRebuildFromExperience(s32);
s32 partyRemoveMemberAndOwnedEquipment(s32);
s32 partyRemoveMemberAndClearSecondaryEquipment(s32);
void partyAddMember(s32);
void partyAddMemberFromTemplate(s32);
void colliderCreateForObject(MapRecord *, MapWork *);
void collisionReleaseAllObjectSlots(void);
void collisionInitObjectSlots(void);
void cameraApplyPendingRequest(void);
void fn_80230F24(void);
void srand(u32);
s32 strtol(const char *, char **, s32);
extern char lbl_802B2308[], lbl_802B2328[], lbl_802B233C[], lbl_802B2348[];
extern char lbl_802B2364[], lbl_802B2374[], lbl_802B23B8[], lbl_802B2434[], lbl_802B2440[], lbl_802B244C[];
extern MapCallbackEntry lbl_802E2888[];
extern u8 lbl_802E46E0[];
extern MapNameEntry lbl_802E4780[];
extern u8 lbl_8030A3A0[];
extern u32 lbl_8030A3C8[3];
extern char lbl_8030A3D4[], lbl_8030A4D4[], lbl_8030A5D4[];
extern MapAngles lbl_8030A764[2];
extern MapVector lbl_8030A77C[2];
extern u8 lbl_8030A794[];
extern MapFlags lbl_80310B3C;
extern MapSystem lbl_80310A1C;
extern MapInputRepeat lbl_80311A14[];
extern MapScene lbl_80311AC0;
extern s32 lbl_80311AD4[];
extern s32 lbl_80346DAC, lbl_80346E48;
extern UnkTask *lbl_80346E4C;
extern void *lbl_80346E50, *lbl_80346E54;
extern s32 lbl_80347280, lbl_803472E4, lbl_80347370, lbl_803473A8, lbl_803473CC, lbl_803473D8;
extern s32 lbl_803473E8, lbl_803473EC, lbl_80347440, lbl_80347464, lbl_80347470, lbl_80347474;
extern u16 lbl_80347458, lbl_80347478;
extern s32 lbl_8034747C, lbl_8034748C;
extern f32 lbl_80347480, lbl_80347484, lbl_80347488;
extern void (*lbl_80347490)(s32);
extern UnkTaskCallback lbl_80347498;
extern UnkTask *lbl_8034749C;
extern void *lbl_80347468;
extern char *lbl_8034746C;
extern MapWork *lbl_80347450;
extern s16 lbl_803474AC[2];
extern s32 lbl_803474B0[2];
extern u8 lbl_803474EC[8];
extern s32 lbl_8034757C, lbl_803475B0, lbl_803475D4, lbl_803475D8;
extern UnkTask *lbl_80347584, *lbl_80347590, *lbl_80347598;
extern f32 lbl_80349AF8, lbl_80349AFC, lbl_80349B00, lbl_80349B10, lbl_80349B24, lbl_80349B28;
extern f64 lbl_80349B08;
extern char lbl_80349B14[], lbl_80349B1C[8];

char mapPendingWarpName[0x20];
s32 mapDrawRequestCount;
MapDrawRequest *mapDrawRequests;
s32 mapRenderRequestCount;
MapRenderRequest *mapRenderRequests;
s32 mapTransitionRumblePort;
s32 mapBattleEntryKind;

void mapFlushDrawRequests(void) {
    s32 i;
    MapRenderRequest *render;
    MapDrawRequest *draw;
    if (lbl_803475D8 != 0) return;
    effLensFlareFlushQuadQueue();
    if (mapRenderRequests == 0 || mapDrawRequests == 0) return;
    for (i = 0, render = mapRenderRequests; i < mapRenderRequestCount; ++render, ++i)
        statusMenuDrawWidgetFrame(render);
    for (i = 0, draw = mapDrawRequests; i < mapDrawRequestCount; ++draw, ++i) {
        if (draw->kind == 0)
            spriteDrawImageQuadsWithStateDefaultTexture(draw, draw->depth, lbl_80349AF8, lbl_80349AFC, draw->alpha, 0, 0, 1);
        else if (draw->kind == 1)
            spriteDrawImageQuadsFineDepthDefaultTexture(draw, draw->depth, lbl_80349AF8, draw->brightness, draw->alpha, 0, 0, 1);
        else
            spriteDrawFieldImageTilesWithState(draw, draw->depth, lbl_80349AF8, lbl_80349AFC, draw->alpha, 0, 1);
    }
    mapRenderRequestCount = 0;
    mapDrawRequestCount = 0;
}

/* NON_MATCHING: mapEnqueueDrawRequest - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapEnqueueDrawRequest(const void *parameters, s32 kind, f32 depth, f32 brightness, f32 alpha) {
    MapDrawRequest *request;
    if (lbl_803475D8 == 0 && mapDrawRequests != 0) {
        request = &mapDrawRequests[mapDrawRequestCount];
        memcpy(request, parameters, 0x1C);
        request->depth = depth;
        request->brightness = brightness;
        request->alpha = alpha;
        request->kind = kind;
        mapDrawRequestCount = (s32)((u32)mapDrawRequestCount + 1);
    }
}

/* NON_MATCHING: mapEnqueueRenderRequest - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapEnqueueRenderRequest(const MapRenderRequest *request) {
    if (mapRenderRequests != 0) {
        memcpy(&mapRenderRequests[mapRenderRequestCount], request, 0xC0);
        mapRenderRequestCount = (s32)((u32)mapRenderRequestCount + 1);
    }
}

/* NON_MATCHING: mapGetRumbleControllerPort - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
s32 mapGetRumbleControllerPort(void) {
    s32 port;

    port = -1;
    if ((lbl_80310B3C.fields.unk88 & 0x10) && (padHasRumbleMotor(lbl_8034757C) == 1)) {
        port = lbl_8034757C;
    }
    return port;
}

/* NON_MATCHING: mapTryScheduleCallback - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
s32 mapTryScheduleCallback(void (*callback)(s32), s32 argument) {
    s32 result = 0;
    if (lbl_80347490 == 0) {
        lbl_80347490 = callback;
        result = 1;
        lbl_8034748C = argument;
    }
    return result;
}

/* NON_MATCHING: mapRunPendingCallbackOnce - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapRunPendingCallbackOnce(void) {
    if (lbl_80347490 != 0) {
        lbl_80347490(lbl_8034748C);
        lbl_80347490 = 0;
    }
}

/* NON_MATCHING: partyRemoveMemberAndEquipment - pass 1: Unsigned flag-word indexing changes zero-test expansion and saved registers. */
void partyRemoveMemberAndEquipment(s32 member) {
    u32 active = (u32)member + 0x408U;
    u32 present = (u32)member + 0x402U;
    u32 mask = 1U << (active & 31);
    if (member < 0 || member >= 6) debugPrintf(lbl_802B2308);
    if (lbl_80310B3C.words[active >> 5] & mask) {
        if (partyRemoveMemberAndOwnedEquipment(member) == 0) debugPrintf(lbl_802B2328);
        lbl_80310B3C.words[active >> 5] &= ~mask;
        lbl_80310B3C.words[present >> 5] |= 1U << (present & 31);
    }
}

/* NON_MATCHING: partyOutMember - pass 1: Unsigned flag-word indexing changes zero-test expansion and saved registers. */
void partyOutMember(s32 member) {
    u32 active = (u32)member + 0x408U;
    u32 present = (u32)member + 0x402U;
    u32 mask = 1U << (active & 31);
    if (member < 0 || member >= 6) debugPrintf(lbl_802B2308);
    if (lbl_80310B3C.words[active >> 5] & mask) {
        if (partyRemoveMemberAndClearSecondaryEquipment(member) == 0) debugPrintf(lbl_802B2328);
        lbl_80310B3C.words[active >> 5] &= ~mask;
        lbl_80310B3C.words[present >> 5] |= 1U << (present & 31);
    }
}

/* NON_MATCHING: partyJoinMember - pass 1: Unsigned active/present masks change zero-test expansion and saved registers. */
void partyJoinMember(s32 member) {
    u32 active = (u32)member + 0x408U;
    u32 present = (u32)member + 0x402U;
    u32 mask = 1U << (active & 31);
    u32 presentMask = 1U << (present & 31);
    if (member < 0 || member >= 6) debugPrintf(lbl_802B2308);
    if (!(lbl_80310B3C.words[active >> 5] & mask)) {
        if (!(lbl_80310B3C.words[present >> 5] & presentMask)) partyAddMemberFromTemplate(member);
        else partyAddMember(member);
        lbl_80310B3C.words[active >> 5] |= mask;
        lbl_80310B3C.words[present >> 5] |= presentMask;
    }
}

/* NON_MATCHING: mapOpenSaveMenu - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapOpenSaveMenu(void) {
    mapRequestSaveMenu();
}

/* NON_MATCHING: mapRestorePlayerPose - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapRestorePlayerPose(void) {
    if ((void *) lbl_80347450 != 0) {
        if (((s32) lbl_80347464 != 1) && ((s32) lbl_803474B0[0] == 1)) {
            lbl_80347450->positionX = (f32) lbl_8030A77C[0].x;
            lbl_80347450->positionY = (f32) lbl_8030A77C[0].y;
            lbl_80347450->positionZ = (f32) lbl_8030A77C[0].z;
            lbl_80347450->rotationX = (s32) lbl_8030A764[0].x;
            lbl_80347450->rotationY = (s32) lbl_8030A764[0].y;
            lbl_80347450->rotationZ = (s32) lbl_8030A764[0].z;
            lbl_80347450->groundContact->objectId = (s16) lbl_803474AC[0];
            lbl_80347450->groundContact->slotId = 0xFFFF;
            lbl_80347450->groundContact->objectIndex = -1;
            lbl_80347450->groundContact->slotIndex = -1;
            return;
        }
        if ((s32) lbl_803474B0[1] == 1) {
            lbl_80347450->positionX = (f32) lbl_8030A77C[1].x;
            lbl_80347450->positionY = (f32) lbl_8030A77C[1].y;
            lbl_80347450->positionZ = (f32) lbl_8030A77C[1].z;
            lbl_80347450->rotationX = (s32) lbl_8030A764[1].x;
            lbl_80347450->rotationY = (s32) lbl_8030A764[1].y;
            lbl_80347450->rotationZ = (s32) lbl_8030A764[1].z;
            lbl_80347450->groundContact->objectId = (s16) lbl_803474AC[1];
            lbl_80347450->groundContact->slotId = 0xFFFF;
            lbl_80347450->groundContact->objectIndex = -1;
            lbl_80347450->groundContact->slotIndex = -1;
        }
    }
}

/* NON_MATCHING: mapSavePlayerPose - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapSavePlayerPose(void) {
    MapGroundContact *groundContact;
    MapGroundContact *skyGroundContact;

    if ((void *) lbl_80347450 != 0) {
        if ((s32) lbl_80347464 != 1) {
            lbl_803474B0[0] = 1;
            lbl_8030A77C[0].x = (f32) lbl_80347450->positionX;
            lbl_8030A77C[0].y = (f32) lbl_80347450->positionY;
            lbl_8030A77C[0].z = (f32) lbl_80347450->positionZ;
            lbl_8030A764[0].x = (s32) lbl_80347450->rotationX;
            lbl_8030A764[0].y = (s32) lbl_80347450->rotationY;
            lbl_8030A764[0].z = (s32) lbl_80347450->rotationZ;
            groundContact = lbl_80347450->groundContact;
            if (groundContact != 0) {
                lbl_803474AC[0] = (s16) groundContact->objectId;
                return;
            }
            lbl_803474AC[0] = -1;
            return;
        }
        lbl_803474B0[1] = 1;
        lbl_8030A77C[1].x = (f32) lbl_80347450->positionX;
        lbl_8030A77C[1].y = (f32) lbl_80347450->positionY;
        lbl_8030A77C[1].z = (f32) lbl_80347450->positionZ;
        lbl_8030A764[1].x = (s32) lbl_80347450->rotationX;
        lbl_8030A764[1].y = (s32) lbl_80347450->rotationY;
        lbl_8030A764[1].z = (s32) lbl_80347450->rotationZ;
        skyGroundContact = lbl_80347450->groundContact;
        if (skyGroundContact != 0) {
            lbl_803474AC[1] = (s16) skyGroundContact->objectId;
            return;
        }
        lbl_803474AC[1] = -1;
    }
}

/* NON_MATCHING: mapRequestExitToTitle - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapRequestExitToTitle(void) {
    lbl_80311AD4[6] = 0xF;
    lbl_80346E48 = 1;
}

#pragma dont_inline on
/* NON_MATCHING: mapRequestFixedWarp - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapRequestFixedWarp(void) {
    s8 sourcePartIndex;

    lbl_80347470 = 1;
    if (lbl_802B233C == 0) {
        debugPrintf(lbl_802B2348, lbl_802B233C);
    }
    strcpy(mapPendingWarpName, lbl_802B233C);
    mapSavePlayerPose();
    if (((s32) lbl_80347464 == 1) && ((s32) lbl_80311AC0.number == 0x63)) {
        sourcePartIndex = 0;
    } else {
        sourcePartIndex = lbl_80311AC0.part - 0x61;
    }
    scptSetSystemVar15((s32)((u32)(s32)sourcePartIndex + (u32)lbl_80311AC0.number * 10U));
    lbl_80347488 = lbl_80349B00;
    lbl_80311AD4[6] = 0xF;
    lbl_803475D4 = 1;
    if (((s32) lbl_803475D8 != 1) && ((s32) lbl_80346E48 != 1)) {
        mapParseWarpName(&lbl_80311AC0, mapPendingWarpName);
    }
    lbl_80311AD4[6] = 0xF;
}
#pragma dont_inline reset

/* NON_MATCHING: mapUpdateSceneSelector - pass 1: Typed input and party loops change unrolling, diagnostic-base addressing and registers. */
s32 mapUpdateSceneSelector(void) {
    char path[0x40];
    s32 i, count, found;
    s32 part;
    s16 nameCount;
    MapNameEntry *name;
    UnkControllerState *controller;
    MapInputRepeat *repeat;
    if (lbl_80311A60[lbl_8034757C]->unk8 & 0x1000) {
        sprintf(path, lbl_802B2308 + 0x5C, lbl_8034746C, lbl_80311AC0.number, (s8)lbl_80311AC0.part);
        found = dvdFileExists(path) == 1;
        if (found) {
            sprintf(path, lbl_802B2308 + 0x6C, lbl_8034746C, lbl_80311AC0.number, (s8)lbl_80311AC0.part);
            found = dvdFileExists(path) == 1;
        }
        if (found) {
            if (lbl_80311AC0.number >= 500 && lbl_80311AC0.number < 600)
                sndLoadBank(lbl_802B2308 + 0x7C);
            for (i = 0, count = 0; i < 6; ++i) {
                u32 bit = (u32)i + 0x408;
                if (lbl_80310B3C.words[bit >> 5] & (1U << (bit & 31))) ++count;
            }
            if (count == 0) {
                for (i = 0; i < 3; ++i) {
                    u32 active = 0x100U << i;
                    u32 present = 4U << i;
                    if (!(lbl_80310B3C.fields.unk80 & active)) {
                        if (!(lbl_80310B3C.fields.unk80 & present)) partyAddMemberFromTemplate(i);
                        else partyAddMember(i);
                        lbl_80310B3C.fields.unk80 |= active;
                        lbl_80310B3C.fields.unk80 |= present;
                    }
                }
                for (i = 0; i < 3; ++i) {
                    gameState.characters[i].experience = 500;
                    characterRebuildFromExperience(i);
                }
                partyRecalcDerivedStats();
            }
            lbl_803473A8 = 1;
            sndPlaySequence(14, 1, 2);
            return 1;
        }
        sndPlaySequence(14, 1, 3);
    }
    lbl_80311AC0.previous = lbl_80311AC0.number;
    controller = lbl_80311A60[lbl_8034757C];
    repeat = &lbl_80311A14[lbl_8034757C];
    if (controller->unk8 & 0x200) { lbl_80311AC0.number = 0; lbl_80311AC0.part = 0x61; }
    if ((controller->unk8 & 0x40) || repeat->counts[6] > 10)
        lbl_80311AC0.number = (s32)((u32)lbl_80311AC0.number + 100);
    if ((controller->unk8 & 0x20) || repeat->counts[5] > 10)
        lbl_80311AC0.number = (s32)((u32)lbl_80311AC0.number - 100);
    if (repeat->counts[3] > 25) lbl_80311AC0.number = (s32)((u32)lbl_80311AC0.number + 5);
    else if ((controller->unk8 & 8) || repeat->counts[3] > 10) lbl_80311AC0.number = (s32)((u32)lbl_80311AC0.number + 1);
    if (repeat->counts[2] > 25) lbl_80311AC0.number = (s32)((u32)lbl_80311AC0.number - 5);
    else if ((controller->unk8 & 4) || repeat->counts[2] > 10) lbl_80311AC0.number = (s32)((u32)lbl_80311AC0.number - 1);
    if (lbl_80311AC0.number < 0) lbl_80311AC0.number = (s32)((u32)lbl_80311AC0.number + 600);
    else if (lbl_80311AC0.number > 599) lbl_80311AC0.number -= 599;
    if ((s8)lbl_80311AC0.part < 0x61 || (s8)lbl_80311AC0.part > 0x7A) lbl_80311AC0.part = 0x61;
    part = (s8)(lbl_80311AC0.part - 0x61);
    if (repeat->counts[1] > 25) part += 5;
    else if ((controller->unk8 & 2) || repeat->counts[1] > 10) ++part;
    if (repeat->counts[0] > 25) part -= 5;
    else if ((controller->unk8 & 1) || repeat->counts[0] > 10) --part;
    if ((s8)part < 0) part = (s8)(part + 26);
    else if ((s8)part > 25) part = (s8)(part - 26);
    lbl_80311AC0.part = (u8)(part + 0x61);
    lbl_80311AC0.previous = lbl_80311AC0.number;
    fn_80290EA8(16);
    debugFormatAndDiscardLines(0xA000A, lbl_802B2308 + 0x90, lbl_80311AC0.number, (s8)lbl_80311AC0.part);
    nameCount = (s16)fldGetMapNameCount();
    for (i = 0, name = lbl_802E4780; (s16)i < nameCount; ++i, ++name) {
        if (name->number == lbl_80311AC0.number && name->part == (s8)lbl_80311AC0.part) {
            textQueueString(216, 72, name->name);
            return 0;
        }
    }
    textQueueString(216, 72, (const u8 *)(lbl_802B2308 + 0xA4));
    return 0;
}

/* NON_MATCHING: mapSetGroundObjectIds - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapSetGroundObjectIds(u32 aboveObjectId, u32 belowObjectId) {
    if (aboveObjectId != 0x7FFFFFFFU) {
        lbl_8030A3C8[0] = aboveObjectId;
        fldEnvSetSourceId((u16)aboveObjectId);
    }
    if (belowObjectId != 0x7FFFFFFFU) lbl_8030A3C8[1] = belowObjectId;
}

/* NON_MATCHING: mapParsePendingWarpName - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapParsePendingWarpName(MapScene *scene) { mapParseWarpName(scene, mapPendingWarpName); }

#pragma dont_inline on
/* NON_MATCHING: mapPrepareWarpByName - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapPrepareWarpByName(char *name) {
    s8 sourcePartIndex;

    if (name == 0) {
        debugPrintf(lbl_802B2348, name);
    }
    strcpy(mapPendingWarpName, name);
    mapSavePlayerPose();
    if (((s32) lbl_80347464 == 1) && ((s32) lbl_80311AC0.number == 0x63)) {
        sourcePartIndex = 0;
    } else {
        sourcePartIndex = lbl_80311AC0.part - 0x61;
    }
    scptSetSystemVar15((s32)((u32)(s32)sourcePartIndex + (u32)lbl_80311AC0.number * 10U));
    lbl_80347488 = lbl_80349B00;
    lbl_80311AD4[6] = 0xF;
    lbl_803475D4 = 1;
    if (((s32) lbl_803475D8 != 1) && ((s32) lbl_80346E48 != 1)) {
        mapParseWarpName(&lbl_80311AC0, mapPendingWarpName);
    }
}
#pragma dont_inline reset

/* NON_MATCHING: mapRequestWarpByName - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapRequestWarpByName(char *name) {
    if (name == 0) {
        debugPrintf(lbl_802B2348, name);
    }
    strcpy(mapPendingWarpName, name);
    lbl_80311AD4[6] = 0xF;
}

#pragma dont_inline on
/* NON_MATCHING: mapRequestWarpSavingPlayerPose - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapRequestWarpSavingPlayerPose(char *name) {
    s8 sourcePartIndex;

    if (name == 0) {
        debugPrintf(lbl_802B2348, name);
    }
    strcpy(mapPendingWarpName, name);
    mapSavePlayerPose();
    if (((s32) lbl_80347464 == 1) && ((s32) lbl_80311AC0.number == 0x63)) {
        sourcePartIndex = 0;
    } else {
        sourcePartIndex = lbl_80311AC0.part - 0x61;
    }
    scptSetSystemVar15((s32)((u32)(s32)sourcePartIndex + (u32)lbl_80311AC0.number * 10U));
    lbl_80311AD4[6] = 0xF;
}
#pragma dont_inline reset

/* NON_MATCHING: mapIsModelFileLoaded - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
s32 mapIsModelFileLoaded(char *name) {
    MapResource *resource;
    void *request;

    resource = mldFindGroupRecordByBaseName(name);
    if (resource == 0) {
        return 0;
    }
    if (resource->file == 0) {
        return 0;
    }
    request = resource->request;
    if (request != 0) {
        mldTakeLoadedGroup(request);
        resource->request = 0;
    }
    return 1;
}

/* NON_MATCHING: mapUnloadModelFile - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapUnloadModelFile(char *path) {
    char baseName[0x20];

    fioSplitPath(path, 0, baseName);
    mldUnloadGroupByName(baseName);
}

/* NON_MATCHING: mapRequestModelFile - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void *mapRequestModelFile(char *name) {
    char path[0x40];
    char base[0x20];
    u16 id;
    GXInvalidateTexAll();
    strcpy(path, lbl_8034746C);
    fioSplitPath(name, 0, base);
    strcat(path, base);
    if (strcmp(base, lbl_802B23B8) == 0) return 0;
    if (mldFindGroupRecordByBaseName(base) != 0) return 0;
    id = lbl_80347458;
    lbl_80347458 = (u16)(id + 1);
    return mldRequestGroupLoad(path, id);
}

/* NON_MATCHING: mapParseWarpName - pass 1: Typed parser fields and diagnostic-base addressing change reloads and registers. */
void mapParseWarpName(MapScene *scene, char *name) {
    char *end = name;
    u8 part;
    if ((s8)name[0] != 0x4D && (s8)name[0] != 0x6D) debugPrintf(lbl_802B2308 + 0xC0, name);
    ++end;
    if ((s8)end[0] != 0x45 && (s8)end[0] != 0x65) debugPrintf(lbl_802B2308 + 0xC0, name);
    ++end;
    scene->number = strtol(end, &end, 10);
    scene->previous = scene->number;
    if (scene->number < 0 || scene->number > 599) debugPrintf(lbl_802B2308 + 0xE4, name);
    scene->part = name[5];
    part = scene->part;
    if ((s8)part >= 0x41 && (s8)part <= 0x5A) { scene->part = part + 0x20; return; }
    if ((s8)part < 0x61 || (s8)part > 0x7A) debugPrintf(lbl_802B2308 + 0x108, name);
}

/* NON_MATCHING: mapFindRecordById - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
MapRecord *mapFindRecordById(MapFile *file, u16 id) {
    s32 count = (s32)file->count;
    MapRecord *record = file->records;
    for (; count > 0; --count, ++record) if (id == record->id) return record;
    return 0;
}

/* NON_MATCHING: mapFileFindRecordByIndex - pass 1: Typed indexed lookup and signed fallback-count loop change branch order and registers. */
MapRecord *mapFileFindRecordByIndex(MapFile *file, u16 index) {
    u32 count = file->count;
    MapRecord *record;
    if (count > index) {
        record = file->records;
        if (index == record[index].index) return &record[index];
        for (; (s32)count > 0; --count, ++record) if (index == record->index) return record;
    }
    return 0;
}

/* NON_MATCHING: mapFindOrAllocPersistentData - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void *mapFindOrAllocPersistentData(u32 objectId, u32 size) {
    return idmemFindOrAlloc((u32) (u16) lbl_80311AC0.number, lbl_80311AC0.part, objectId, size);
}

/* NON_MATCHING: mapUpdateObjectVisibility - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
s32 mapUpdateObjectVisibility(MapWork *work) { return fldEnvUpdateActorVisibility(work); }

/* NON_MATCHING: fogSetRange - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void fogSetRange(f32 nearDistance, f32 farDistance) {
    fogSetPendingRange(nearDistance, farDistance);
}

/* NON_MATCHING: fogSetColor - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void fogSetColor(u32 color) {
    fogSetPendingColor(color);
}

/* NON_MATCHING: mapSetFogEnabled - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapSetFogEnabled(s32 enabled) {
    fogSetPendingEnabled((s8)enabled);
}

/* NON_MATCHING: mapSetEnvironmentEnabled - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapSetEnvironmentEnabled(s32 enabled) {
    fldEnvSetEnabled((s8)enabled);
}

/* NON_MATCHING: mod2p - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mod2p(UnkTask *task) {
    u8 state;
    MapWork *cleanupWork;
    MapWork *work;
    void *textureList;
    void *textureListToRelease;
    MapCollider *collider;
    MapRecord *record;

    state = task->unk19[0];
    work = task->unk24;
    switch ((s32) state) {                        /* irregular */
    case 0xFE:
    case 0x0:
        textureList = work->textureList;
        if (textureList != 0) {
            texLoadTexList(textureList);
        }
        task->unk19[0] = 1;
        return;
    case 0x1:
        actorRecordModelWithActorState(work);
        return;
    case 0xFF:
        textureListToRelease = work->textureList;
        if (textureListToRelease != 0) {
            texListRelease(textureListToRelease, 0);
        }
        cleanupWork = task->unk24;
        collider = cleanupWork->collider;
        if (collider != 0) {
            colliderListRemove(collider);
            memFreeField(cleanupWork->collider);
            cleanupWork->collider = 0;
        }
        taskMarkForRemoval(task);
        record = cleanupWork->record;
        if ((record != 0) && (record->task == task)) {
            record->task = 0U;
            cleanupWork->record->claimed = 0;
        }
        return;
    }
}

/* NON_MATCHING: mapDrawMod - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapDrawMod(UnkTask *task) {
    u8 state;
    MapWork *work;
    MapCollider *collider;
    MapRecord *record;

    state = task->unk19[0];
    work = task->unk24;
    switch ((s32) state) {                        /* irregular */
    case 0xFE:
    case 0x0:
        task->unk19[0] = 1;
        return;
    case 0x1:
        actorRecordModelWithCurrentState(work);
        return;
    case 0xFF:
        collider = work->collider;
        if (collider != 0) {
            colliderListRemove(collider);
            memFreeField(work->collider);
            work->collider = 0;
        }
        taskMarkForRemoval(task);
        record = work->record;
        if ((record != 0) && (record->task == task)) {
            record->task = 0U;
            work->record->claimed = 0;
        }
        return;
    }
}

/* NON_MATCHING: mapDefaultObjectTask - pass 1: Switch default branches and explicit external-bias conversion retain different scheduling. */
void mapDefaultObjectTask(UnkTask *task) {
    u8 state;
    MapWork *work;
    union { unsigned long long bits; f64 value; } frameLimit;

    state = task->unk19[0];
    work = task->unk24;
    switch ((s32) state) {                        /* irregular */
    case 0x0:
        fldActorLoadTextures(work);
        if (strcmp(work->record->name, lbl_802B2434) == 0) {
            if (((void *) work->motion != 0) && ((void *) work->collider != 0)) {
                work->motionFrame = (f32) lbl_80349AF8;
                work->collider->position = &work->position;
                work->collider->rotation = &work->rotation;
                work->position.z = (f32) lbl_80349AF8;
                work->position.y = (f32) lbl_80349AF8;
                work->position.x = (f32) lbl_80349AF8;
                work->unk16C = 1;
                task->unk19[0] = 3;
                return;
            }
            task->unk19[0] = 2;
            return;
        }
        task->unk19[0] = 1;
        return;
    case 0x3:
        colliderUpdateWorldShapes(work->collider);
        work->motionFrame = (f32) (work->motionFrame + lbl_80349AFC);
        /* [V] The original inserts the wrapped unsigned word below 0x43300000,
         * then fsubs the external double bias. The f32 cast retains that round. */
        frameLimit.bits = 0x4330000000000000ULL | (work->motion->frames - 1U);
        if (work->motionFrame > (f32)(frameLimit.value - lbl_80349B08)) {
            work->motionFrame = (f32) lbl_80349AF8;
        }
        motionSampleTranslationRotationAtFrame(work->motion, &work->position, &work->rotation, work->motionFrame);
        return;
    case 0x1:
        actorDrawStaticModel(work);
        return;
    case 0xFF:
        fldActorReleaseTaskResources(task);
        return;
    }
}

void mapDefaultStageTask(UnkTask *task) {
    u8 state;
    MapWork *work;
    MapCollider *collider;
    MapRecord *record;

    state = task->unk19[0];
    switch ((s32) state) {                        /* irregular */
    case 0xFE:
    case 0x0:
        if ((void *) lbl_80347450 != 0) {
            task->unk19[0] = 1;
        }
    case 0x1:
        break;
    case 0xFF:
        work = task->unk24;
        collider = work->collider;
        if (collider != 0) {
            colliderListRemove(collider);
            memFreeField(work->collider);
            work->collider = 0;
        }
        taskMarkForRemoval(task);
        record = work->record;
        if ((record != 0) && (record->task == task)) {
            record->task = 0U;
            work->record->claimed = 0;
        }
        break;
    }
}

/* NON_MATCHING: mapReleaseTaskRecordAndCollider - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapReleaseTaskRecordAndCollider(UnkTask *task) {
    MapWork *work;
    MapCollider *collider;
    MapRecord *record;

    work = task->unk24;
    collider = work->collider;
    if (collider != 0) {
        colliderListRemove(collider);
        memFreeField(work->collider);
        work->collider = 0;
    }
    taskMarkForRemoval(task);
    record = work->record;
    if ((record != 0) && (record->task == task)) {
        record->task = 0U;
        work->record->claimed = 0;
    }
}

/* NON_MATCHING: mapInitTaskFromRecord - Rotation scale reloads and the unsigned byte comparison retain different instructions. */
UnkTask *mapInitTaskFromRecord(UnkTask *task, s32 index, MapRecord *record) {
    MapWork *work = task->unk24;
    MapValues *values;
    u32 value;
    if (record->claimed == 0) {
        work->record = record;
        if (record->task == 0) record->task = task;
        record->claimed = 1;
    } else work->record = record;
    if (task->unk0 == append) { work->sourceObjectId = record->id; record->id = mapGenerateAppendObjectId(); }
    work->recordIndex = (s16)index;
    work->objectId = (s16)record->id;
    work->positionX = record->position.x;
    work->positionY = record->position.y;
    work->positionZ = record->position.z;
    work->rotationX = (s32)(lbl_80349B10 * record->rotation.x);
    work->rotationY = (s32)(lbl_80349B10 * record->rotation.y);
    work->rotationZ = (s32)(lbl_80349B10 * record->rotation.z);
    work->scaleX = record->scale.x;
    work->scaleY = record->scale.y;
    work->scaleZ = record->scale.z;
    values = record->values;
    if (values != 0) {
        value = values->count > 5 ? values->words[5] : 0;
        work->unk176 = (u16)value;
        if ((u8)work->unk176 >= 9) { work->unk4 = 0; work->unk176 = (u16)(work->unk176 - 9); }
        value = values->count > 6 ? values->words[6] : 0;
        if (value != 0) work->unk2C = 0;
        value = values->count > 7 ? values->words[7] : 0;
        work->unk16E = (s16)value;
    }
    work->model = 0;
    work->textureList = 0;
    if (record != 0) {
        work->model = mldRecordGetModelByIndex(&work->textureList, record, 0);
        if (record->motions->count != 0 && record->motions->first != 0) work->motion = record->motions->first;
        colliderCreateForObject(record, work);
    }
    sbRegisterShipTask(task);
    return task;
}

/* NON_MATCHING: mapCreateTaskFromRecord - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
UnkTask *mapCreateTaskFromRecord(UnkTask *parent, UnkTaskCallback callback, s32 index, MapRecord *record) {
    UnkTask *task = fldCreateObjectTask(parent, callback);
    if (task != 0) mapInitTaskFromRecord(task, index, record);
    return task;
}

/* NON_MATCHING: mapConfigureFileRecordTask - pass 1: Endian-independent prefix test and typed registry/factory flow change branches and registers. */
UnkTask *mapConfigureFileRecordTask(UnkTask *task, UnkTask *parent, s32 index, MapFile *file) {
    MapRecord *record = &file->records[index];
    MapCallbackEntry *entry;
    UnkTaskCallback callback = 0;
    MapWork *work;
    /* [V] The original tests this big-endian word before its string search. */
    if ((u8)record->name[0] == 0x63 && (u8)record->name[1] == 0x6F &&
        (u8)record->name[2] == 0x6D && (u8)record->name[3] == 0x6D) return 0;
    for (entry = lbl_802E2888; (s8)entry->name[0] != 0; ++entry) {
        if (strcmp(record->name, entry->name) == 0) { callback = entry->callback; break; }
    }
    if (callback == 0) callback = record->id < 10000U ? lbl_80347498 : objDefaultAct;
    if (task == 0) {
        if (parent == 0) {
            if (strcmp(lbl_80349B14, record->name) == 0) task = mapCreateTaskFromRecord(lbl_80347584, callback, index, record);
            else task = mapCreateTaskFromRecord(lbl_80347590, callback, index, record);
        } else if (strcmp(lbl_80349B14, record->name) == 0) task = mapCreateTaskFromRecord(lbl_80347584, callback, index, record);
        else task = mapCreateTaskFromRecord(parent, callback, index, record);
    } else {
        mapInitTaskFromRecord(task, index, record);
        task->unk0 = callback;
    }
    work = task->unk24;
    work->file = file;
    if (record->id >= 0xC6D4U && record->id <= 0xC737U) lbl_80347450 = work;
    return task;
}

/* NON_MATCHING: mapInitOrCreateFileRecordTask - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
UnkTask *mapInitOrCreateFileRecordTask(UnkTask *task, s32 index, MapFile *file) { return mapConfigureFileRecordTask(task, 0, index, file); }

/* NON_MATCHING: mapCreateFileRecordChildTask - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
UnkTask *mapCreateFileRecordChildTask(UnkTask *parent, s32 index, MapFile *file) { return mapConfigureFileRecordTask(0, parent, index, file); }

/* NON_MATCHING: mapGetBattleEntryKind - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
s32 mapGetBattleEntryKind(void) {
    return mapBattleEntryKind;
}

/* NON_MATCHING: mapGetBattleSoundSampleId - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
u8 mapGetBattleSoundSampleId(void) {
    if (((s32) mapBattleEntryKind == 2) && ((u32) lbl_803473CC >= 0xA7U) && ((u32) lbl_803473CC <= 0xB5U)) {
        return 0x3DU;
    }
    if (((s32) mapBattleEntryKind == 2) && ((u32) lbl_803473CC >= 0x48U) && ((u32) lbl_803473CC <= 0x100U)) {
        return 0x3CU;
    }
    if (((u32) lbl_803473CC < 0x3BU) && ((s32) mapBattleEntryKind == 2)) {
        return lbl_802E46E0[lbl_803473CC];
    }
    if ((s32) lbl_80347464 == 1) {
        return 0x3BU;
    }
    return 0x3AU;
}

/* NON_MATCHING: mapReleaseSceneResources - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapReleaseSceneResources(void) {
    sndDestroyAllEmitterTasks();
    mapClearMinimapSelection();
    statusMenuDestroyControllerTask();
    fn_80230F24();
    mapDestroySaveMenuTransitionTask();
    fadeRequestTaskStop();
    texAnimCacheDestroy(&lbl_803474EC);
    taskRequestDestroy(lbl_8034749C);
    lbl_8034749C = 0;
    if ((u32) lbl_80311AC0.extra != 0U) {
        mldReleaseGroup(lbl_80311AC0.extra);
        lbl_80311AC0.extra = 0U;
    }
    mldReleaseGroup(lbl_80311AC0.file);
    lbl_80311AC0.file = 0;
    battleReleaseFieldEncounterResources();
    if ((s8) lbl_8030A5D4[1] != 0) {
        scptUnload();
    }
    drawStatePop(0);
    taskRequestDestroy(lbl_80346E4C);
    lbl_80346E4C = 0;
    sndWaitForBankLoad();
    mldReleaseAllGroupRecords();
    fn_801CAE8C();
    scptEventFreeRecords();
    collisionReleaseAllObjectSlots();
    mldRequestDestroyAllLoadTasks();
    texReleaseSceneTextures();
    if ((void *) mapRenderRequests != 0) {
        memFree(mapRenderRequests);
        mapRenderRequests = 0;
    }
    if ((void *) mapDrawRequests != 0) {
        memFree(mapDrawRequests);
        mapDrawRequests = 0;
    }
}

void mapInitSceneAndLoadScript(void) {

    collisionInitObjectSlots();
    texAnimCacheInit(&lbl_803474EC, 0x80);
    scptEventInitRecords(0x100);
    lbl_80346E4C = msgWindowCreateTask();
    mapCreateSaveMenuTransitionTask();
    statusMenuCreateControllerTask();
    lbl_803473EC = 1;
    lbl_803473E8 = 0;
    mapInitMinimap();
    srand(OSGetTick());
    *mapPendingWarpName = 0;
    lightInitDefaults();
    lbl_80347450 = 0;
    lbl_80347440 = 0;
    fldPlayerResetPlacementRequest();
    lbl_80346E48 = 0;
    fadeInitTasks();
    fldPlayerSelectShadowSceneMode();
    if ((s32) lbl_80311AC0.number == 0x63) {
        lbl_80311AC0.part = (u8) (lbl_80310A1C.part + 0x61);
    }
    /* Preserve the wide intermediate before signed-byte promotion. */
    sprintf(lbl_8030A5D4, lbl_802B2364, lbl_8034746C, lbl_80311AC0.number, (s8) (lbl_80311AC0.part & 0xFFFFFFFFFFFFFFFFu));
    lbl_8030A4D4[0] = 0;
    lbl_8030A3D4[0] = 0;
    cameraCancelModeRequest();
    scptArrayAlloc();
    scptLoad(lbl_8030A5D4);
    battleLoadEncountTables();
}

/* NON_MATCHING: mapInitFieldMode - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapInitFieldMode(void) {
    mapRenderRequestCount = 0;
    mapDrawRequestCount = 0;
    mapRenderRequests = fn_801E1C7C(0xF00U);
    mapDrawRequests = fn_801E1C7C(0x1B8U);
    lbl_80347464 = mapIsSkyTravelScene();
    lbl_8034746C = lbl_80349B1C;
    fn_801E1D30();
    taskInitFullRootList();
    mldClearLoadTaskTable();
    texReleaseSceneTextures();
    cameraInitDefaults();
    drawStateInitConstantAttributes(&lbl_8030A3A0);
    drawStatePush(&lbl_8030A3A0);
    fldEnvInit();
    gfxSetClipZ(lbl_80349B24, lbl_80349B28);
    if (((s32) lbl_803475B0 != 1) && ((s32) lbl_80347280 != 1)) {
        texEnsureScreenCapture(0);
    } else {
        texReloadScreenCaptureFromFile();
    }
    lbl_80347490 = 0;
    fldInitScreenTransitionDrawState();
    textResetDrawStateAndQueue();
    actorDrawInitDefaults();
    mldInitGroupRecords();
    mapResetAppendObjectIdCounter();
    sndInitEmitterTasks();
    modelInitDrawCallbacks();
    lbl_8034749C = 0;
    lbl_80311AC0.extra = 0;
    lbl_80311AC0.file = 0;
    lbl_80310B3C.fields.unk88 = (s32) (lbl_80310B3C.fields.unk88 & 0xFFFEFFFF);
    lbl_803473A8 = 0;
    lbl_803472E4 = 0;
    lbl_80347468 = lbl_8030A794 + 0xA0;
}

#pragma dont_inline on
/* NON_MATCHING: mapFinishFieldMode - pass 1: Typed implementation verified at 100 percent by the strict checker; source marker retained. */
void mapFinishFieldMode(void) {
#ifdef PORT_GUEST
    if (port_naval_scene()) navalForgetPlates(), lbl_80346E48 = 1; /* a match leads to the title, not to the story's scene */
#endif
    if ((void *) mapRenderRequests != 0) {
        memFree(mapRenderRequests);
        mapRenderRequests = 0;
    }
    if ((void *) mapDrawRequests != 0) {
        memFree(mapDrawRequests);
        mapDrawRequests = 0;
    }
    taskSetPriorityLimit(0x7FFFFFFF);
    lbl_80347474 = 1;
    mapReleaseSceneResources();
    sbReleaseBattleScene();
    taskUpdateAll();
    taskUpdateAll();
    taskUpdateAll();
#ifdef PORT_GUEST
    if (port_naval_scene()) navalForgetSpecials(), port_naval_left(); /* after the battle's own end, which must know it was a match */
#endif
    lbl_80347450 = 0;
    idmemFreeAll();
    if ((s32) lbl_80310A1C.exit != 0x4C) {
        lbl_803475D4 = 1;
        lbl_80347488 = lbl_80349B00;
        if (((s32) lbl_803475D8 != 1) && ((s32) lbl_80346E48 != 1)) {
            mapParseWarpName(&lbl_80311AC0, mapPendingWarpName);
        }
    }
    if ((s32) lbl_80310A1C.exit == 0x4C) {
        lbl_80310A1C.exit = 0U;
        mainSetMode(9);
        return;
    }
    if ((s32) lbl_80346E48 == 0) {
        mainSetMode(6);
        return;
    }
    mainSetMode(3);
}
#pragma dont_inline reset

#pragma dont_inline on
/* NON_MATCHING: mapStartSceneLoads - pass 1: Typed registry loop, unused callee argument and byte-extension scheduling differ. */
s32 mapStartSceneLoads(void) {
    char stageName[0x18];
    s32 callbackIndex;
    s32 nextState;
    MapCallbackEntry *entry;
    void (*callback)(UnkTask *);

    if ((((s32) lbl_80311AC0.previous != 0x83) || ((s32) lbl_80311AC0.part != 0x65)) && ((s32) lbl_803475B0 == 1)) {
        scptSetSystemVar15(0x2710);
    }
    if ((((s32) lbl_803475B0 == 1) || ((s32) lbl_80347280 == 1)) && !(lbl_80310B3C.fields.unkC8 & 0x200) && ((s8) lbl_80310A1C.intro == 0)) {
        fldInitBattleResults();
        taskUpdateAll();
        taskUpdateAll();
        nextState = 4;
    } else {
        if ((s32) lbl_803475B0 == 1) {
            sndStopHandle(2U);
        }
        nextState = 5;
    }
    mapInitSceneAndLoadScript();
    sbInitBattleScene();
    if ((s32) lbl_80347464 == 1) {
        fldFlightHudLoadForFieldMode();
    }
    if (((s32) lbl_80347464 != 1) && ((void *) lbl_80347450 == 0) && (sbIsShipBattleMap() != 1)) {
        lbl_80346E50 = mldRequestPlayerGroupLoad();
    } else {
        lbl_80346E50 = 0;
    }
    lbl_80347498 = mapDefaultObjectTask;
    if ((s8) lbl_8030A4D4[0] == 0) {
        sprintf(stageName, lbl_802B2440, lbl_80311AC0.number);
        callbackIndex = 0;
        entry = lbl_802E2888;
loop_24:
        if ((s8) entry->name[0] == 0) {
            callback = 0;
        } else if (strcmp(stageName, entry->name) == 0) {
            callback = lbl_802E2888[callbackIndex].callback;
        } else {
            entry += 1;
            callbackIndex += 1;
            goto loop_24;
        }
        if (callback == 0) {
            callback = mapDefaultStageTask;
        }
        lbl_8034749C = fldCreateObjectTask(lbl_80347598, callback);
        if ((s32) lbl_80311AC0.number == 0x63) {
            lbl_80311AC0.part = (u8) (lbl_80310A1C.part + 0x61);
            fldClearCellTaskTable();
        }
        sprintf((char *) lbl_8030A4D4, lbl_802B2374, lbl_8034746C, lbl_80311AC0.number, (s8) lbl_80311AC0.part);
#ifdef PORT_GUEST
        if (port_naval_scene()) navalRequestModels();
#endif
        lbl_80346E54 = mldRequestGroupLoad((char *) lbl_8030A4D4, 0);
    } else {
        lbl_80346E54 = 0;
    }
    fldLoadFieldTileFiles();
    mapRenderRequestCount = 0;
    mapDrawRequestCount = 0;
    mapRenderRequests = fn_801E1C7C(0xF00U);
    mapDrawRequests = fn_801E1C7C(0x1B8U);
    return nextState;
}
#pragma dont_inline reset

#pragma dont_inline on
/* NON_MATCHING: mapUpdateFieldMode - The original passes an unused state argument to mapStartSceneLoads, whose definition declares no arguments. */
void mapUpdateFieldMode(void) {
    u8 battleRumble[5];
    u8 warpRumble[5];
    s32 battleEntryKind;
    s32 battleRumbleResult;
    s32 warpRumbleResult;
    s32 battleRumbleStopResult;
    s32 warpRumbleStopResult;
    s32 warpState;
    s32 scriptAlreadyInitialized;
    s32 modelsLoaded;
    s32 scriptWarmupFrame;
    s32 battleRumblePort;
    s32 battleRumbleRetries;
    s32 warpRumblePort;
    s32 warpRumbleRetries;
    s32 battleRumbleStopRetries;
    s32 warpRumbleStopRetries;
    s32 battleRequested;
    void *sceneModelFile;
    void *playerModelFile;

    scriptAlreadyInitialized = 0;
    if ((s32) lbl_803475D8 == 1) {
        lbl_80311AD4[6] = 0xF;
    }
    switch (lbl_80311AD4[6]) {
    case 0:
        mapInitFieldMode();
        lbl_80311AD4[6] = 1;
        return;
    case 2:
        if (mapUpdateSceneSelector() != 0) {
            lbl_80311AD4[6] = 3;
            return;
        }
        break;
    case 1:
        if ((s32) lbl_803475D4 == 0) {
            lbl_8030A5D4[0] = 0;
            lbl_8030A5D4[1] = 0;
            lbl_80311AD4[6] = 2;
            return;
        }
        lbl_803475D4 = 0;
        lbl_80311AD4[6] = 3;
    case 3:
        lbl_80311AD4[6] = mapStartSceneLoads();
        return;
    case 4:
        if (fldPollBattleResults() == 1) {
            sndResumePausedMusic();
            lbl_80311AD4[6] = 5;
            return;
        }
        break;
    case 5:
        modelsLoaded = 0;
#ifdef PORT_GUEST
        if (port_naval_scene() && !navalModelsLoaded()) break;
#endif
        sceneModelFile = mldTakeLoadedGroup(lbl_80346E54);
        lbl_80311AC0.file = sceneModelFile;
        if (sceneModelFile != 0) {
            if ((void *) lbl_80346E50 != 0) {
                playerModelFile = mldTakeLoadedGroup(lbl_80346E50);
                lbl_80311AC0.extra = playerModelFile;
                if (playerModelFile == 0) {
                    modelsLoaded = 0;
                } else {
                    modelsLoaded = 1;
                }
            } else {
                modelsLoaded = 1;
            }
        }
        if (modelsLoaded == 1) {
            if (fldHasEntryPreloads() == 1) {
                lbl_80311AD4[6] = 6;
                return;
            }
            lbl_80311AD4[6] = 7;
            return;
        }
        break;
    case 6:
        if (fldPollEntryPreloads() == 1) {
            lbl_80311AD4[6] = 7;
        case 7:
            taskUpdateAll();
            if (((s32) lbl_80311AC0.previous == 0x83) && ((s32) lbl_80311AC0.part == 0x65)) {
                scptInitial();
                scriptWarmupFrame = 0;
                do {
                    scptUpdate();
                    scriptWarmupFrame += 1;
                } while (scriptWarmupFrame < 0xC8);
                scriptAlreadyInitialized = 1;
            }
            sbInitBattleShipsAndHud();
            taskUpdateAll();
            lbl_80311AD4[6] = 8;
            if (scriptAlreadyInitialized == 0) {
                scptInitial();
            }
            lbl_803473EC = 0;
            lbl_803473E8 = 1;
            lbl_803475B0 = 0;
            lbl_80347280 = 0;
            return;
        }
        break;
    case 8:
        lbl_80346DAC = 0;
        sbUpdateSceneAndScriptStatus();
        mapPollMinimapToggle();
        cameraApplyPendingRequest();
        scptUpdate();
        sbUpdateActiveShipAndCommands();
        scptEventFlushPendingRecords();
        gfxApplyDrawState();
        lightApplyAllParams();
        taskUpdateAll();
        sbAdvanceSceneClock();
        mapFlushDrawRequests();
        fldEnvUpdate();
        battleEntryKind = battleUpdateFieldEncounter();
        mapBattleEntryKind = battleEntryKind;
        if (battleEntryKind > 0) {
            gfxCaptureFrameToTexture();
            battleRequested = 1;
            lbl_80347488 = lbl_80347450->positionX;
            lbl_80347484 = lbl_80347450->positionY;
            lbl_80347480 = lbl_80347450->positionZ;
            lbl_8034747C = lbl_80347450->rotationY;
            lbl_80347478 = lbl_80347450->groundContact->objectId;
        } else {
            battleRequested = 0;
        }
        if ((battleRequested == 1) && ((s32) lbl_80311AD4[6] == 8)) {
            if ((void *) mapRenderRequests != 0) {
                memFree(mapRenderRequests);
                mapRenderRequests = 0;
            }
            if ((void *) mapDrawRequests != 0) {
                memFree(mapDrawRequests);
                mapDrawRequests = 0;
            }
            sndStopEffectSequencesForTransition();
            sndPauseCurrentMusic();
            sndUnloadBankAndLaterGroups(5);
            sndUnloadBankAndLaterGroups(6);
            battleResetEntryTransition();
            fldUpdateScreenTransitionWithoutFog(lbl_803473D8);
            battleRumblePort = -1;
            if ((lbl_80310B3C.fields.unk88 & 0x10) && (padHasRumbleMotor(lbl_8034757C) == 1)) {
                battleRumblePort = lbl_8034757C;
            }
            mapTransitionRumblePort = battleRumblePort;
            if (battleRumblePort >= 0) {
                battleRumble[0] = 1;
                battleRumbleRetries = 9;
                battleRumble[1] = 1;
                battleRumble[2] = 1;
                battleRumble[3] = 0x2E;
                battleRumble[4] = 0;
loop_47:
                battleRumbleResult = padRumbleUpdate(mapTransitionRumblePort, battleRumble);
                if ((battleRumbleResult != 0) && (battleRumbleResult != -2)) {
                    if (battleRumbleRetries-- != 0) {
                        goto loop_47;
                    }
                }
            }
            lbl_80311AD4[6] = 9;
            return;
        }
        if ((s32) lbl_803472E4 == 1) {
            lbl_803472E4 = 0;
            sndBeginSceneSampleLoad();
            sndStopAllSequencesAndStreams();
            if ((s32) lbl_80311AC0.number < 0x1F4) {
                gfxCaptureFrameToTexture();
                battleResetEntryTransition();
                lbl_80311AD4[6] = 0xC;
                fldUpdateScreenTransitionWithoutFog(lbl_803473D8);
                warpRumblePort = -1;
                if ((lbl_80310B3C.fields.unk88 & 0x10) && (padHasRumbleMotor(lbl_8034757C) == 1)) {
                    warpRumblePort = lbl_8034757C;
                }
                mapTransitionRumblePort = warpRumblePort;
                if (warpRumblePort >= 0) {
                    warpRumble[0] = 1;
                    warpRumbleRetries = 9;
                    warpRumble[1] = 1;
                    warpRumble[2] = 1;
                    warpRumble[3] = 0x2E;
                    warpRumble[4] = 0;
loop_58:
                    warpRumbleResult = padRumbleUpdate(mapTransitionRumblePort, warpRumble);
                    if ((warpRumbleResult != 0) && (warpRumbleResult != -2)) {
                        if (warpRumbleRetries-- != 0) {
                            goto loop_58;
                        }
                    }
                }
                warpState = 0xC;
            } else {
                warpState = 0xE;
            }
            lbl_80311AD4[6] = warpState;
            return;
        }
        if ((s32) lbl_80310A1C.exit == 0x4C) {
            lbl_80311AD4[6] = 0xF;
            return;
        }
        break;
    case 12:
        sndPlaySequence(-2, 1, 0xE);
        lbl_80311AD4[6] = 0xD;
        /* fallthrough */
    case 13:
        if (fldUpdateScreenTransitionWithoutFog(lbl_803473D8) == 1) {
            lbl_803473D8 = -1;
            lbl_80311AD4[6] = 0xE;
            return;
        }
        break;
    case 9:
        sndLoadBank(lbl_802B244C);
        sndPlaySequence(-2, 1, 0xE);
        lbl_80347474 = 0;
        lbl_80311AD4[6] = 0xA;
        /* fallthrough */
    case 10:
        if (fldUpdateScreenTransitionWithoutFog(lbl_803473D8) == 1) {
            if ((s32) mapTransitionRumblePort >= 0) {
                battleRumbleStopRetries = 9;
loop_73:
                battleRumbleStopResult = padRumbleStop(mapTransitionRumblePort);
                if ((battleRumbleStopResult != 0) && (battleRumbleStopResult != -2)) {
                    if (battleRumbleStopRetries-- != 0) {
                        goto loop_73;
                    }
                }
                mapTransitionRumblePort = -1;
            }
            lbl_803473D8 = -1;
            lbl_80311AD4[6] = 0xB;
            return;
        }
        break;
    case 14:
        if (sndPollSceneSampleLoad() == 1) {
            sndQueueMusicSequence(0, 4, 0);
            if ((s32) mapTransitionRumblePort >= 0) {
                warpRumbleStopRetries = 9;
loop_81:
                warpRumbleStopResult = padRumbleStop(mapTransitionRumblePort);
                if ((warpRumbleStopResult != 0) && (warpRumbleStopResult != -2)) {
                    if (warpRumbleStopRetries-- != 0) {
                        goto loop_81;
                    }
                }
                mapTransitionRumblePort = -1;
            }
            lbl_80311AD4[6] = 0xF;
        case 15:
            mapFinishFieldMode();
            return;
        }
        break;
    case 11:
        if ((void *) mapRenderRequests != 0) {
            memFree(mapRenderRequests);
            mapRenderRequests = 0;
        }
        if ((void *) mapDrawRequests != 0) {
            memFree(mapDrawRequests);
            mapDrawRequests = 0;
        }
        taskSetPriorityLimit(0x7FFFFFFF);
        mapSavePlayerPose();
        mapReleaseSceneResources();
        sbReleaseBattleScene();
        taskUpdateAll();
        taskUpdateAll();
        taskUpdateAll();
        sndLoadBank(lbl_802B244C);
        lbl_80347450 = 0;
        lbl_80347370 = 0;
        lbl_803475D4 = 1;
        mainSetMode(7);
        break;
    }
}
#pragma dont_inline reset

