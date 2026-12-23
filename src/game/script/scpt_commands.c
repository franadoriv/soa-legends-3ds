#include "game/script/scpt_commands.h"
#include "game/memory.h"
#include "game/controller.h"
#ifdef PORT_GUEST
#include "port_naval.h"
#endif

extern f32 scptAnarize(scptHandlerWord **);
extern UnkTask *mldLookupTaskById(u32);
extern void debugPrintf(const char *, ...);
extern s32 characterHasLearnedSkill(CharacterRecord *, s8);
extern s8 inventoryGetItemCount(s16);
extern void actorAttachToTargetNode(scptActorWork *, u32, u32, f32 *, s32 *);
extern void skyMapConvert(u32);
extern s32 scptGetRumbleChannel(void), scptGetHighestUnlockedProgressValue(void);
extern UnkTask *wshopCreateDiscoveryShop(UnkTask *, u32, u8), *wshopCreateItemShop(UnkTask *, u32);
extern void modelSetCaptureRegion(f32 *), modelSetBrightnessLevel(s32);
extern s32 rand(void);
extern void partyRemoveMemberAndEquipment(s32), partyOutMember(s32), partyJoinMember(s32);
extern void mapOpenSaveMenu(void), mapRestorePlayerPose(void), mapRequestExitToTitle(void), mapRequestFixedWarp(void);
extern void partyMergeBackup(void), partySwapActiveWithBackup(void), sndStartCurrentPreparedStream(void);
extern void sndPrepareCurrentStreamFile(u32, const char *);
extern void collisionSetObjectKey(u32, u16, s16);
extern s32 mapIsModelFileLoaded(const char *);
extern void mapUnloadModelFile(const char *);
extern void *mapRequestModelFile(const char *);
extern void battleRequestEncounter(s32, s32, s32, s32);
extern s32 scptStartActorRelease(u32), scptStartActorEnter(u32);
extern void *memcpy(void *, const void *, u32);
extern u32 lbl_803473C0;
extern s32 lbl_803473B4;
extern UnkTask *lbl_8034759C;
extern const char lbl_802D4D7C[], lbl_802D4DA0[], lbl_802D4DC0[];
extern const char lbl_802D4DDC[], lbl_802D4DFC[], lbl_802D4E18[];
extern const char lbl_802D4E34[], lbl_802D4E50[];
extern const char lbl_802D4E70[],lbl_802D4E84[],lbl_802D4EA4[],lbl_802D4EBC[];
extern const char lbl_802D4EDC[],lbl_802D4EF8[],lbl_802D4F1C[],lbl_802D4F38[];
extern const char lbl_802D4F5C[],lbl_802D4F78[],lbl_802D4F9C[],lbl_802D4FB8[];
extern const char lbl_802D4FDC[],lbl_802D4FF8[];
extern scptLightingStateView lbl_8030E830;
extern void scptRegisterCommandWorkEvent(scptHandlerRecord *, u32, u32, u32, u32, scptActorRequestWork *);
extern void scptRegisterCommandPayloadEvent(scptHandlerRecord *, u32, u32, u32, u32, void *);
extern s32 scptAddActiveCommandRecord(scptHandlerRecord *);
extern s32 scptEventTryAddRecord(u32, u32, u32, void *);
extern void fldEnvSetSourceId(u16), fldEnvSetPlayerSourceEnabled(s8), fldEnvSetVisibilityEnabled(s8), fogSetPendingEnabled(s8);
extern void fogSetLevels(f32, f32), fogStartColorTransition(u32, s32), fogStartRangeTransition(s32, f32, f32);
extern void lightSetPointParams(s32, s32, f32, f32, f32, f32, f32, f32, f32, f32);
extern void lightSetDirectionalParams(s32, f32, f32, f32, f32, f32, f32);
extern void lightSetAmbientParams(s32, f32, f32, f32);
extern void lightSetPrimaryParams(s32, f32, f32, f32, f32, f32, f32, f32, f32);
extern void fadeSetTransparent(void), fadeSetOpaque(void);
extern f32 lbl_80347510, lbl_80347514;
extern s32 lbl_80347508, lbl_80347518;
extern const char lbl_802D501C[],lbl_802D5038[],lbl_802D5054[],lbl_802D506C[];
extern scptCameraStateView lbl_80311970;
extern void scptFreeCameraPath(void);
extern f32 njTan(s32), easingGetRatio(s32, f32, f32);
extern void vecCalcPointBehindRotation(f32 *, s32 *, f32 *, f32);
extern void curveComputeSegmentControlPoints(s32, f32 **, f32 **);
extern void bezierEvalCubicVec3(f32 *, f32 *, f32 *, f32 *, f32 *, f32, f32);
extern void vecCalcPitchYawBetweenPoints(f32 *, f32 *, s32 *);
extern void cameraSetGridView(s32), cameraSetFramingActor(u32,f32,f32),cameraSetTrackedActor(u32,f32);
extern void cameraSetTargetMotion(u32,s32,f32),cameraSetPositionMotion(u32,s32,f32);
extern void cameraSetOuterFollowRadius(f32),cameraSetInnerFollowRadius(f32),cameraSetPitch(s32),cameraSetYawOffset(s32),cameraSetCollisionSearchSteps(s16);
extern void cameraSetCollisionSearchDistances(f32,f32),cameraSetDistanceLimit(f32),cameraSetOrbitDistance(f32),cameraSetAngles(s32,s32,s32);
extern void cameraSetDisplacement(f32,f32,f32),cameraSetPosition(f32,f32,f32),cameraSetTargetOffset(f32,f32,f32),cameraSetTargetPosition(f32,f32,f32);
extern void cameraBeginModeRequest(s8),cameraRequestSavedState(void),cameraSetPitchAdjustmentDisabled(s8),cameraSetInstantTransition(s8),cameraPreserveStateOnInit(void);
extern s8 cameraGetActiveMode(void);
extern void cameraStartFovZoom(s32,f32);
extern void rotateVectorXYZ(f32 *, f32 *, s32, s32, s32);
extern f32 lbl_802F7528[3];
extern const char lbl_802D5088[],lbl_802D50A0[],lbl_802D50B8[];
extern void scptTskDestructCameraCommands(void),scptTskDestructByIdAndTag(u32,s32),mapRequestWarpSavingPlayerPose(const char *),scptSetSystemVar15(s32),mapRequestSkyMapWarpAtPosition(f32,f32,f32);
extern s32 lbl_80347474;
extern const scptActorListTemplate lbl_802D4D68;
s32 scptCl(s32,scptHandlerRecord *);
void scptBroadcastCl(u32,s32);

/* [V] The sentinel bypasses the evaluator and consumes exactly one word. */
static s32 scriptInteger(scptHandlerWord **cursor)
{
    if (scptHandlerDefaultOperand == (*cursor)->number) {
        (*cursor)++;
        return 0x7FFFFFFF;
    }
    return (s32)scptAnarize(cursor);
}

static void scriptDiscard(scptHandlerWord **cursor)
{
    if ((*cursor)->number == 3.4028235e38f) (*cursor)++;
    else scptAnarize(cursor);
}

static const char *scriptRelative(scptHandlerWord **cursor)
{
    scptHandlerWord *entry = (*cursor)++;
    /* [V] Relative addresses use wrapping word addition, not word strides. */
    return (const char *)((u32)entry + entry->bits);
}

/* NON_MATCHING: scptCmdPartySkillFlag - Full assembly recheck restored inline decoding or independent copies; remaining register and literal layout differs. */
s32 scptCmdPartySkillFlag(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 memberIndex, flagBit, formationIndex;
    s8 skillIndex;
    u32 flagMask, *flagWord;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            memberIndex = 0x7FFFFFFF;
        } else {
            memberIndex = (s32)scptAnarize(&cursor);
        }
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            skillIndex = (s8)0x7FFFFFFF;
        } else {
            skillIndex = (s8)(s32)scptAnarize(&cursor);
        }
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            flagBit = 0x7FFFFFFF;
        } else {
            flagBit = (s32)scptAnarize(&cursor);
        }
        record->cursor = cursor;
        flagWord = &lbl_80310B3C[(u32)flagBit >> 5];
        flagMask = 1U << ((u32)flagBit & 31);
        if (memberIndex == 6) {
            *flagWord &= ~flagMask;
            for (formationIndex = 0; formationIndex < 4; formationIndex++) {
                if (characterHasLearnedSkill(&gameState.characters[gameState.party[formationIndex]], skillIndex))
                    *flagWord |= flagMask;
            }
        } else if (characterHasLearnedSkill((CharacterRecord *)
                    ((u32)&gameState + (u32)memberIndex * 0x5CU), skillIndex)) {
            *flagWord |= flagMask;
        } else {
            *flagWord &= ~flagMask;
        }
    }
    return 0;
}

/* NON_MATCHING: scptCmdSetRumbleFadeDivisor - Full assembly recheck restored inline decoding or independent copies; remaining register and literal layout differs. */
s32 scptCmdSetRumbleFadeDivisor(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 fadeDivisor;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            fadeDivisor = 0x7FFFFFFF;
        } else {
            fadeDivisor = (s32)scptAnarize(&cursor);
        }
        record->cursor = cursor;
        lbl_8030CEA0.rumbleMode = 2;
        lbl_8030CEA0.rumbleFadeDivisor = fadeDivisor;
    }
    return 0;
}

/* NON_MATCHING: scptCmdSetVibrationPattern - Full assembly recheck restored inline decoding or independent copies; remaining register and literal layout differs. */
s32 scptCmdSetVibrationPattern(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptVibrationStepView *entry;
    s32 stepCount, stepIndex;
    if (flags & 1) {
        cursor = record->cursor + 1;
        stepCount = cursor++->integer;
        lbl_8030CEA0.rumbleChannel = scptGetRumbleChannel();
        entry = &lbl_8030CEA0.rumblePatternOverlay[1];
        lbl_8030CEA0.rumblePatternIndex = 0;
        lbl_8030CEA0.rumblePatternOverlay[0].strength = 0;
        lbl_8030CEA0.rumblePatternOverlay[0].loopControl = 0;
        lbl_8030CEA0.rumblePatternOverlay[0].durationFrames = 0;
        lbl_8030CEA0.rumblePatternFrame = 0;
        for (stepIndex = 0; stepIndex < stepCount; stepIndex = (s32)((u32)stepIndex + 1U), entry++) {
            if (scptHandlerDefaultOperand == cursor->number) {
                cursor++;
                entry->strength = (s8)0x7FFFFFFF;
            } else {
                entry->strength = (s8)(s32)scptAnarize(&cursor);
            }
            if (scptHandlerDefaultOperand == cursor->number) {
                cursor++;
                entry->loopControl = (s8)0x7FFFFFFF;
            } else {
                entry->loopControl = (s8)(s32)scptAnarize(&cursor);
            }
            if (scptHandlerDefaultOperand == cursor->number) {
                cursor++;
                entry->durationFrames = (u16)0x7FFFFFFF;
            } else {
                entry->durationFrames = (u16)(s32)scptAnarize(&cursor);
            }
            if (entry->durationFrames == 0) {
                lbl_8030CEA0.rumbleRepeatLimit = entry->loopControl;
                lbl_8030CEA0.rumblePatternCount = (u16)((u32)stepIndex + 1U);
                break;
            }
        }
        if (stepIndex >= stepCount) {
            entry[-1].durationFrames = 0;
            lbl_8030CEA0.rumblePatternCount = (u16)stepCount;
            lbl_8030CEA0.rumbleRepeatLimit = entry[-1].loopControl;
        }
        lbl_8030CEA0.rumbleMode = 3;
        lbl_8030CEA0.rumbleStrength = (f32)lbl_8030CEA0.rumblePatternOverlay[1].strength;
        record->cursor = cursor;
    }
    return 0;
}

/* NON_MATCHING: scptCmdDeleteTaskList - pass 1: typed task lookup loop and guarded integer decoding change register allocation. */
s32 scptCmdDeleteTaskList(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    UnkTask *task;
    s32 count, i;
    if (flags & 1) {
        cursor = record->cursor + 1;
        count = cursor++->integer;
        for (i = 0; i < count; i = (s32)((u32)i + 1U)) {
            task = mldLookupTaskById((u16)scriptInteger(&cursor));
            if (task != 0) {
                task->unk19[0] = 0xFF;
                task->unk0(task);
            }
        }
        record->cursor = cursor;
        return 0;
    }
    return (flags & 8) == 0;
}

s32 scptCmdExitFieldToTitle(s32 flags, scptHandlerRecord *record)
{
    if (flags & 1) { record->cursor++; mapRequestExitToTitle(); }
    return 0;
}

/* NON_MATCHING: scptParentOffD - pass 1: guarded integer decoding and removal of m2c's invented diagnostic floating argument change conversion layout. */
s32 scptParentOffD(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    UnkTask *task;
    u32 id;
    if (flags & 1) {
        cursor = record->cursor + 1;
        scriptDiscard(&cursor);
        id = (u32)scriptInteger(&cursor);
        record->cursor = cursor;
        task = mldLookupTaskById(id);
        if (!task) debugPrintf(lbl_802D4D7C, id);
        scptTskDetachActor(task->unk24);
        return 0;
    }
    return 1;
}

/* NON_MATCHING: scptParentOnD - Full assembly recheck restored inline decoding or independent copies; remaining register and literal layout differs. */
s32 scptParentOnD(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    f32 position[3], angles[3];
    s32 rotation[3];
    u16 mode, id;
    u32 value;
    UnkTask *task;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            mode = (u16)0x7FFFFFFF;
        } else {
            mode = (u16)(s32)scptAnarize(&cursor);
        }
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            value = (u32)0x7FFFFFFF;
        } else {
            value = (u32)(s32)scptAnarize(&cursor);
        }
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            id = (u16)0x7FFFFFFF;
        } else {
            id = (u16)(s32)scptAnarize(&cursor);
        }
        position[0] = scptAnarize(&cursor);
        position[1] = scptAnarize(&cursor);
        position[2] = scptAnarize(&cursor);
        angles[0] = scptAnarize(&cursor);
        angles[1] = scptAnarize(&cursor);
        angles[2] = scptAnarize(&cursor);
        rotation[0] = (s32)(182.04445f * angles[0]);
        rotation[1] = (s32)(182.04445f * angles[1]);
        rotation[2] = (s32)(182.04445f * angles[2]);
        record->cursor = cursor;
        task = mldLookupTaskById(id);
        if (!task) debugPrintf(lbl_802D4DA0, id);
        actorAttachToTargetNode(task->unk24, mode, value, position, rotation);
        return 0;
    }
    return 1;
}

/* NON_MATCHING: scptCmdSkyMapConvert - Full assembly recheck restored inline decoding or independent copies; remaining register and literal layout differs. */
s32 scptCmdSkyMapConvert(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 mapVersion;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            mapVersion = 0x7FFFFFFF;
        } else {
            mapVersion = (s32)scptAnarize(&cursor);
        }
        skyMapConvert((u32)mapVersion);
        record->cursor = cursor;
    }
    return (flags & 8) != 0;
}

s16 scptCmdPartyRestoreMp(u16 flags, scptHandlerRecord *record)
{
    u32 selectedMembers;
    if (flags & 1) {
        record->cursor++;
        selectedMembers = lbl_80310B3C[0x20];
        if ((selectedMembers >> 8) & 1U)
            gameState.characters[0].currentMp = gameState.characters[0].maximumMp;
        if (selectedMembers & 0x200U)
            gameState.characters[1].currentMp = gameState.characters[1].maximumMp;
        if (selectedMembers & 0x400U)
            gameState.characters[2].currentMp = gameState.characters[2].maximumMp;
        if (selectedMembers & 0x800U)
            gameState.characters[3].currentMp = gameState.characters[3].maximumMp;
        if (selectedMembers & 0x1000U)
            gameState.characters[4].currentMp = gameState.characters[4].maximumMp;
        if (selectedMembers & 0x2000U)
            gameState.characters[5].currentMp = gameState.characters[5].maximumMp;
    }
    return (s16)((flags >> 3) & 1);
}

s16 scptCmdPartyRestoreHp(u16 flags, scptHandlerRecord *record)
{
    u32 selectedMembers;
    if (flags & 1) {
        record->cursor++;
        selectedMembers = lbl_80310B3C[0x20];
        if ((selectedMembers >> 8) & 1U)
            gameState.characters[0].currentHp = gameState.characters[0].maximumHp;
        if (selectedMembers & 0x200U)
            gameState.characters[1].currentHp = gameState.characters[1].maximumHp;
        if (selectedMembers & 0x400U)
            gameState.characters[2].currentHp = gameState.characters[2].maximumHp;
        if (selectedMembers & 0x800U)
            gameState.characters[3].currentHp = gameState.characters[3].maximumHp;
        if (selectedMembers & 0x1000U)
            gameState.characters[4].currentHp = gameState.characters[4].maximumHp;
        if (selectedMembers & 0x2000U)
            gameState.characters[5].currentHp = gameState.characters[5].maximumHp;
    }
    return (s16)((flags >> 3) & 1);
}

s32 scptCmdShipRestoreHp(u16 flags, scptHandlerRecord *record)
{
    if (flags & 1) { record->cursor++; gameState.ship.currentHp = lbl_8030B4D4.shipMaxHp; }
    if (flags & 8) return 1;
    return 0;
}

/* NON_MATCHING: scptKeyWait - pass 1: typed command arguments, explicit word decrement and bounded conversion change switch and register layout. */
s32 scptKeyWait(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    if (flags & 1) {
        cursor = record->cursor + 1;
        work = memCallocField(1, 0x44);
        if (!work) debugPrintf(lbl_802D4DC0);
        record->allocatedWork = work;
        work->args[0].integer = scriptInteger(&cursor);
        work->args[1].integer = scriptInteger(&cursor);
        record->cursor = cursor;
    }
    if (flags & 2) {
        work = record->allocatedWork;
        work->args[1].bits--;
        if (work->args[1].bits == 0) return 0;
        switch (work->args[0].integer) {
        case 0: if (lbl_80311A60[0]->unk8 & 0x100) return 0;
        case 1: if (lbl_80311A60[0]->unk8 & 0x1000) return 0;
        case 2: if (lbl_80311A60[0]->unk8 & 0x1F00) return 0;
        }
    }
    return (flags & 8) == 0;
}

s32 scptSkipExpression(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) cursor++;
        else scptAnarize(&cursor);
        record->cursor = cursor;
    }
    return 0;
}

s32 scptCmdOpenRankedShop(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    u32 shopIndex;
    if (flags & 1) {
        cursor = record->cursor + 1;
        shopIndex = (u32)scriptInteger(&cursor);
        record->cursor = cursor;
        wshopCreateDiscoveryShop(lbl_8034759C, shopIndex, (u8)scptGetHighestUnlockedProgressValue());
    }
    if ((flags & 2) && (s32)lbl_803473C0 == 0) return 0;
    if (flags & 8) return 0;
    return 1;
}

s32 scptCmdShopOpen(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    u32 shopIndex;
    if (flags & 1) {
        cursor = record->cursor + 1;
        shopIndex = (u32)scriptInteger(&cursor);
        record->cursor = cursor;
        wshopCreateItemShop(lbl_8034759C, shopIndex);
    }
    if ((flags & 2) && (s32)lbl_803473C0 == 0) return 0;
    if (flags & 8) return 0;
    return 1;
}

/* NON_MATCHING: scptCmdSetModelCaptureRegion - pass 1: typed four-float local changes stack slots. */
s32 scptCmdSetModelCaptureRegion(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    f32 captureRegion[4];
    if (flags & 1) {
        cursor = record->cursor + 1;
        captureRegion[0] = scptAnarize(&cursor); captureRegion[1] = scptAnarize(&cursor);
        captureRegion[2] = scptAnarize(&cursor); captureRegion[3] = scptAnarize(&cursor);
        record->cursor = cursor;
        modelSetCaptureRegion(captureRegion);
    }
    return (flags & 8) != 0;
}

/* NON_MATCHING: scptCmdDisableAutomaticBrightness - Full assembly paths reviewed; original inline decoding restored, register and literal layout still differs. */
s32 scptCmdDisableAutomaticBrightness(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 disableAutomaticBrightness;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            disableAutomaticBrightness = 0x7FFFFFFF;
        } else {
            disableAutomaticBrightness = (s32)scptAnarize(&cursor);
        }
        record->cursor = cursor;
        if (disableAutomaticBrightness != 0) disableAutomaticBrightness = -1;
        modelSetBrightnessLevel(disableAutomaticBrightness);
    }
    return (flags & 8) != 0;
}

/* NON_MATCHING: scptCmdItemCountGet - Full assembly paths reviewed; original inline decoding restored, register and literal layout still differs. */
s32 scptCmdItemCountGet(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s16 itemId;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            itemId = (s16)0x7FFFFFFF;
        } else {
            itemId = (s16)(s32)scptAnarize(&cursor);
        }
        record->cursor = cursor;
        lbl_8030CEA0.itemCount = inventoryGetItemCount(itemId);
    }
    return (flags & 8) != 0;
}

/* NON_MATCHING: scptActorTransformGet - Full assembly paths reviewed; original inline decoding restored, register and literal layout still differs. */
s32 scptActorTransformGet(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorWork *actor;
    u16 actorId;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            actorId = (u16)0x7FFFFFFF;
        } else {
            actorId = (u16)(s32)scptAnarize(&cursor);
        }
        record->cursor = cursor;
        actor = taskGetWorkById(actorId);
        if (!actor) return 0;
        actor = scptTskGetControlledActor(actor);
        lbl_8030CEA0.transform[0] = actor->position.x;
        lbl_8030CEA0.transform[1] = actor->position.y;
        lbl_8030CEA0.transform[2] = actor->position.z;
        lbl_8030CEA0.transform[3] = 0.005493164f * (f32)(u16)actor->rotation.x;
        lbl_8030CEA0.transform[4] = 0.005493164f * (f32)(u16)actor->rotation.y;
        lbl_8030CEA0.transform[5] = 0.005493164f * (f32)(u16)actor->rotation.z;
        lbl_8030CEA0.transform[6] = actor->scale.x;
        lbl_8030CEA0.transform[7] = actor->scale.y;
        lbl_8030CEA0.transform[8] = actor->scale.z;
    }
    return (flags & 8) != 0;
}

/* NON_MATCHING: scptCmdRandomVariable - Full assembly paths reviewed; original inline decoding restored, register and literal layout still differs. */
s32 scptCmdRandomVariable(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor, *destination;
    s32 index, random;
    f32 fraction, scaled;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            index = 0x7FFFFFFF;
        } else {
            index = (s32)scptAnarize(&cursor);
        }
        record->cursor = cursor;
        random = rand();
        /* [V] rand's extrwi result is 0..32767. Each fmuls is retained;
         * the final value is finite and lies in [0,9999). */
        fraction = (f32)(0.000030517578f * (f32)random);
        scaled = (f32)(9999.0f * fraction);
        destination = (scptHandlerWord *)((u32)lbl_8030CEA0.variables + (u32)index * 4U);
        destination->integer = (s32)scaled;
    }
    return (flags & 8) != 0;
}

static s32 fadeDuration(s32 value)
{
    if (value == 0) value = 1;
    if (value == 0x7FFFFFFF) value = 30;
    return value;
}

/* [V] Original fdivs then fmuls round separately. Frame arithmetic wraps
 * as addi/subi; float division retains zero/NaN/infinity paths. */
static f32 fadeValue(s32 frame, s32 duration)
{
    f32 ratio = (f32)((f32)frame / (f32)duration);
    return (f32)(255.0f * ratio);
}

/* NON_MATCHING: scptCmdFadeOutColor - Full assembly paths reviewed; original inline decoding restored, register and literal layout still differs. */
s32 scptCmdFadeOutColor(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    u8 red, green, blue;
    s32 duration, frame;
    f32 value;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            red = (u8)0x7FFFFFFF;
        } else {
            red = (u8)(s32)scptAnarize(&cursor);
        }
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            green = (u8)0x7FFFFFFF;
        } else {
            green = (u8)(s32)scptAnarize(&cursor);
        }
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            blue = (u8)0x7FFFFFFF;
        } else {
            blue = (u8)(s32)scptAnarize(&cursor);
        }
        lbl_8030CEA0.fadeDepth = scptAnarize(&cursor);
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            duration = 0x7FFFFFFF;
        } else {
            duration = (s32)scptAnarize(&cursor);
        }
        record->cursor = cursor;
        lbl_8030CEA0.fadeFrame = 0;
        if (duration == 0) duration = 1;
        if (duration == 0x7FFFFFFF) duration = 30;
        lbl_8030CEA0.fadeDuration = duration;
        lbl_8030CEA0.fadeColor.channels.alpha = 0;
        lbl_8030CEA0.fadeColor.channels.red = red;
        lbl_8030CEA0.fadeColor.channels.green = green;
        lbl_8030CEA0.fadeColor.channels.blue = blue;
    }
    if (flags & 2) {
        frame = (s32)((u32)lbl_8030CEA0.fadeFrame + 1U);
        lbl_8030CEA0.fadeActive = 1; lbl_8030CEA0.fadeFrame = frame;
        value = (f32)(255.0f * (f32)((f32)frame / (f32)lbl_8030CEA0.fadeDuration));
        lbl_8030CEA0.fadeValue = value;
        if (value > 255.0f) { lbl_8030CEA0.fadeColor.channels.alpha = 255; return 0; }
        lbl_8030CEA0.fadeColor.channels.alpha = (u8)(s32)value;
        if (lbl_8030CEA0.fadeDuration == frame) return 0;
    }
    if (flags & 8) lbl_8030CEA0.fadeActive = 0;
    return 1;
}

/* NON_MATCHING: scptCmdFadeInColor - Full assembly paths reviewed; original inline decoding restored, register and literal layout still differs. */
s32 scptCmdFadeInColor(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    u8 red, green, blue;
    s32 duration, frame;
    f32 value;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            red = (u8)0x7FFFFFFF;
        } else {
            red = (u8)(s32)scptAnarize(&cursor);
        }
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            green = (u8)0x7FFFFFFF;
        } else {
            green = (u8)(s32)scptAnarize(&cursor);
        }
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            blue = (u8)0x7FFFFFFF;
        } else {
            blue = (u8)(s32)scptAnarize(&cursor);
        }
        lbl_8030CEA0.fadeDepth = scptAnarize(&cursor);
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            duration = 0x7FFFFFFF;
        } else {
            duration = (s32)scptAnarize(&cursor);
        }
        record->cursor = cursor;
        if (duration == 0) duration = 1;
        if (duration == 0x7FFFFFFF) duration = 30;
        lbl_8030CEA0.fadeFrame = duration; lbl_8030CEA0.fadeDuration = duration;
        lbl_8030CEA0.fadeColor.channels.alpha = 255;
        lbl_8030CEA0.fadeColor.channels.red = red;
        lbl_8030CEA0.fadeColor.channels.green = green;
        lbl_8030CEA0.fadeColor.channels.blue = blue;
    }
    if (flags & 2) {
        frame = (s32)((u32)lbl_8030CEA0.fadeFrame - 1U);
        lbl_8030CEA0.fadeActive = 1; lbl_8030CEA0.fadeFrame = frame;
        value = (f32)(255.0f * (f32)((f32)frame / (f32)lbl_8030CEA0.fadeDuration));
        lbl_8030CEA0.fadeValue = value;
        if (value < 0.0f) {
            lbl_8030CEA0.fadeColor.channels.alpha = 0; lbl_8030CEA0.fadeActive = 0; return 0;
        }
        lbl_8030CEA0.fadeColor.channels.alpha = (u8)(s32)value;
        if (frame == 0) { lbl_8030CEA0.fadeActive = 0; return 0; }
    }
    return 1;
}

/* NON_MATCHING: scptCmdFadeOutGray - Full assembly paths reviewed; original inline decoding restored, register and literal layout still differs. */
s32 scptCmdFadeOutGray(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 duration, frame;
    f32 value;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            duration = 0x7FFFFFFF;
        } else {
            duration = (s32)scptAnarize(&cursor);
        }
        record->cursor = cursor;
        if (lbl_80310B3C[1] & 0x20000) return 0;
        lbl_8030CEA0.fadeColor.word = 0x00C0C0C0;
        lbl_8030CEA0.fadeValue = 0.0f;
        if (duration == 0) duration = 1;
        if (duration == 0x7FFFFFFF) duration = 30;
        lbl_8030CEA0.fadeDuration = duration;
        lbl_8030CEA0.fadeFrame = 0;
        lbl_8030CEA0.fadeDepth = -1.0f;
    }
    if (flags & 2) {
        frame = (s32)((u32)lbl_8030CEA0.fadeFrame + 1U);
        lbl_8030CEA0.fadeActive = 1; lbl_8030CEA0.fadeFrame = frame;
        value = (f32)(255.0f * (f32)((f32)frame / (f32)lbl_8030CEA0.fadeDuration));
        lbl_8030CEA0.fadeValue = value;
        if (value > 255.0f) { lbl_8030CEA0.fadeColor.channels.alpha = 255; return 0; }
        lbl_8030CEA0.fadeColor.channels.alpha = (u8)(s32)value;
        if (lbl_8030CEA0.fadeDuration == frame) return 0;
    }
    if (flags & 8) lbl_8030CEA0.fadeActive = 0;
    return 1;
}

/* NON_MATCHING: scptCmdFadeInGray - Full assembly paths reviewed; original inline decoding restored, register and literal layout still differs. */
s32 scptCmdFadeInGray(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 duration, frame;
    f32 value;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            duration = 0x7FFFFFFF;
        } else {
            duration = (s32)scptAnarize(&cursor);
        }
        record->cursor = cursor;
        lbl_8030CEA0.fadeColor.word = 0xFFC0C0C0;
        if (duration == 0) duration = 1;
        if (duration == 0x7FFFFFFF) duration = 30;
        lbl_8030CEA0.fadeFrame = duration; lbl_8030CEA0.fadeDuration = duration;
        lbl_8030CEA0.fadeDepth = -1.0f;
    }
    if (flags & 2) {
        frame = (s32)((u32)lbl_8030CEA0.fadeFrame - 1U);
        lbl_8030CEA0.fadeActive = 1; lbl_8030CEA0.fadeFrame = frame;
        value = (f32)(255.0f * (f32)((f32)frame / (f32)lbl_8030CEA0.fadeDuration));
        lbl_8030CEA0.fadeValue = value;
        if (value < 0.0f) {
            lbl_8030CEA0.fadeColor.channels.alpha = 0; lbl_8030CEA0.fadeActive = 0; return 0;
        }
        lbl_8030CEA0.fadeColor.channels.alpha = (u8)(s32)value;
        if (frame == 0) { lbl_8030CEA0.fadeActive = 0; return 0; }
    }
    if (flags & 8) lbl_8030CEA0.fadeActive = 0;
    return 1;
}

s32 scptCmdPartyMergeBackup(s32 flags, scptHandlerRecord *record)
{
    if (flags & 1) { record->cursor++; partyMergeBackup(); }
    return 0;
}

s32 scptCmdPartySwapBackup(s32 flags, scptHandlerRecord *record)
{
    if (flags & 1) { record->cursor++; partySwapActiveWithBackup(); }
    return 0;
}

/* NON_MATCHING: scptCmdPartyRemoveMemberAndEquipment - Full assembly paths reviewed; original inline operand and branch structure restored, register or literal layout differs. */
s32 scptCmdPartyRemoveMemberAndEquipment(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 memberIndex;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            memberIndex = 0x7FFFFFFF;
        } else {
            memberIndex = (s32)scptAnarize(&cursor);
        }
        record->cursor = cursor; partyRemoveMemberAndEquipment(memberIndex);
    }
    return 0;
}

/* NON_MATCHING: scptCmdPartyOutMember - Full assembly paths reviewed; original inline operand and branch structure restored, register or literal layout differs. */
s32 scptCmdPartyOutMember(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 memberIndex;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            memberIndex = 0x7FFFFFFF;
        } else {
            memberIndex = (s32)scptAnarize(&cursor);
        }
        record->cursor = cursor; partyOutMember(memberIndex);
    }
    return 0;
}

/* NON_MATCHING: scptCmdPartyMemberAdd - Full assembly paths reviewed; original inline operand and branch structure restored, register or literal layout differs. */
s32 scptCmdPartyMemberAdd(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 memberIndex;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            memberIndex = 0x7FFFFFFF;
        } else {
            memberIndex = (s32)scptAnarize(&cursor);
        }
        record->cursor = cursor; partyJoinMember(memberIndex);
    }
    return 0;
}

s32 scptCmdRestorePlayerPose(s32 flags, scptHandlerRecord *record)
{
    if (flags & 1) { record->cursor++; mapRestorePlayerPose(); }
    return 0;
}

s32 scptCmdNop(s32 flags, scptHandlerRecord *record)
{
    if (flags & 1) record->cursor++;
    return 0;
}

s32 scptCmdSaveMenu(u16 flags, scptHandlerRecord *record)
{
    if (flags & 1) { record->cursor++; mapOpenSaveMenu(); return 1; }
    if ((flags & 2) && lbl_803473B4 == 0) return 0;
    if (flags & 8) return 0;
    return 1;
}

s32 scptCmdHaltThread(void) { return 1; }

/* NON_MATCHING: scptCmdStartPreparedStream - pass 1: unused integer conversion is omitted after verifying the callee has no argument. */
s32 scptCmdStartPreparedStream(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    if (flags & 1) {
        cursor = record->cursor + 1; scriptDiscard(&cursor);
        record->cursor = cursor; sndStartCurrentPreparedStream();
    }
    return 0;
}

/* NON_MATCHING: scptCmdStreamPrepare - Full assembly paths reviewed; original inline operand and branch structure restored, register or literal layout differs. */
s32 scptCmdStreamPrepare(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    u32 streamMode;
    const char *name;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            streamMode = (u32)0x7FFFFFFF;
        } else {
            streamMode = (u32)(s32)scptAnarize(&cursor);
        }
        name = (const char *)((u32)cursor + cursor->bits);
        cursor++; record->cursor = cursor;
        sndPrepareCurrentStreamFile(streamMode, name);
    }
    return 0;
}

s32 scptCmdDeleteBackgroundUnsupported(void) { debugPrintf(lbl_802D4DDC); return 0; }
s32 scptCmdInsertBackgroundUnsupported(void) { debugPrintf(lbl_802D4DFC); return 0; }

s32 scptCmdMapChangeFixed(s32 flags, scptHandlerRecord *record)
{
    if (flags & 1) { record->cursor++; mapRequestFixedWarp(); }
    return 0;
}

/* NON_MATCHING: scptCmdSetCollisionObjectKey - Full assembly paths reviewed; original inline operand and branch structure restored, register or literal layout differs. */
s32 scptCmdSetCollisionObjectKey(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    u16 objectId;
    s16 keyOffset;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            objectId = (u16)0x7FFFFFFF;
        } else {
            objectId = (u16)(s32)scptAnarize(&cursor);
        }
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            keyOffset = (s16)0x7FFFFFFF;
        } else {
            keyOffset = (s16)(s32)scptAnarize(&cursor);
        }
        record->cursor = cursor;
        collisionSetObjectKey(0xFFFF, objectId, keyOffset);
    }
    return 0;
}

/* NON_MATCHING: scptCmdWaitModelFileLoaded - pass 1: typed relative-address decoder changes address and register scheduling. */
s32 scptCmdWaitModelFileLoaded(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    const char *name;
    if (flags & 1) {
        cursor = record->cursor + 1; name = scriptRelative(&cursor);
        record->cursor = cursor; record->continueScript = 0; record->allocatedWork = (void *)name;
    }
    if ((flags & 2) && mapIsModelFileLoaded(record->allocatedWork) == 1) {
        record->allocatedWork = 0; return 0;
    }
    if (flags & 8) return 0;
    return 1;
}

/* NON_MATCHING: scptCmdModelUnload - pass 1: typed relative-address decoder changes address and register scheduling. */
s32 scptCmdModelUnload(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    const char *name;
    if (flags & 1) {
        cursor = record->cursor + 1; name = scriptRelative(&cursor);
        record->cursor = cursor; mapUnloadModelFile(name);
    }
    return 0;
}

/* NON_MATCHING: scptCmdModelLoadWait - pass 1: typed relative-address decoder changes address and register scheduling. */
s32 scptCmdModelLoadWait(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    const char *name;
    if (flags & 1) {
        cursor = record->cursor + 1; name = scriptRelative(&cursor);
        record->cursor = cursor; mapRequestModelFile(name); record->allocatedWork = (void *)name;
    }
    if ((flags & 2) && mapIsModelFileLoaded(record->allocatedWork) == 1) {
        record->allocatedWork = 0; return 0;
    }
    if (flags & 8) return 0;
    return 1;
}

s32 scptKill(void) { debugPrintf(lbl_802D4E18); return 0; }

/* NON_MATCHING: scptCmdRequestBattle - Full assembly paths reviewed; original inline operand and branch structure restored, register or literal layout differs. */
s32 scptCmdRequestBattle(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 useRequestedGroup,groupIndex,resourceId,transitionId;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            useRequestedGroup = 0x7FFFFFFF;
        } else {
            useRequestedGroup = (s32)scptAnarize(&cursor);
        }
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            groupIndex = 0x7FFFFFFF;
        } else {
            groupIndex = (s32)scptAnarize(&cursor);
        }
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            resourceId = 0x7FFFFFFF;
        } else {
            resourceId = (s32)scptAnarize(&cursor);
        }
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            transitionId = 0x7FFFFFFF;
        } else {
            transitionId = (s32)scptAnarize(&cursor);
        }
        record->cursor = cursor;
        battleRequestEncounter(useRequestedGroup,groupIndex,resourceId,transitionId); record->continueScript = 0;
    }
    return 0;
}

/* NON_MATCHING: fn_801FF380 - Full assembly paths reviewed; original inline operand and branch structure restored, register or literal layout differs. */
s32 fn_801FF380(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    UnkTask *task;
    scptActorWork *actor;
    s32 value;
    u32 id;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            value = 0x7FFFFFFF;
        } else {
            value = (s32)scptAnarize(&cursor);
        }
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            id = (u32)0x7FFFFFFF;
        } else {
            id = (u32)(s32)scptAnarize(&cursor);
        }
        record->cursor = cursor;
        task = mldLookupTaskById(id);
        if (task) {
            actor = task->unk24;
            if (actor && actor->unk26C == 1) actor->scriptContext->unk1A0 = (u32)value;
        }
    }
    return 0;
}

/* NON_MATCHING: scptCmdReleaseResourceActors - pass 1: typed model word-list deduplication and guarded identifier decoding change loop and register layout. */
s32 scptCmdReleaseResourceActors(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    UnkTask *task;
    scptActorWork *actor, *target;
    u32 *parameterWords;
    s32 count, limit, i, j;
    u16 actorId;
    if (flags & 1) {
        cursor = record->cursor + 1; actorId = (u16)scriptInteger(&cursor);
        record->cursor = cursor; task = mldLookupTaskById(actorId);
        if (task) {
            actor = task->unk24;
            count = actor->resource->parameters->count;
            parameterWords = memCallocField(1, (u32)count * 4U);
            memcpy(parameterWords, actor->resource->parameters->unk4, (u32)count * 4U);
            limit = (s32)((u32)count - 1U);
            for (i = 1; i < limit; i = (s32)((u32)i + 2U)) {
                for (j = (s32)((u32)i + 2U); j < limit; j = (s32)((u32)j + 2U))
                    if (parameterWords[i] == parameterWords[j]) parameterWords[j] = 0;
            }
            for (i = 1; i < limit; i = (s32)((u32)i + 2U)) {
                actorId = (u16)parameterWords[i];
                if (actorId) {
                    target = taskGetWorkById(actorId);
                    if (target && target->unk26C == 1) scptStartActorRelease(actorId);
                }
            }
            if (parameterWords) memFreeField(parameterWords);
        }
    }
    return 0;
}

/* NON_MATCHING: scptCmdEnterResourceActors - pass 1: typed model word-list traversal and guarded identifier decoding change loop/register allocation. */
s32 scptCmdEnterResourceActors(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    UnkTask *task;
    scptActorWork *actor, *target;
    scptActorParameters *parameters;
    s32 limit, i;
    u16 actorId;
    if (flags & 1) {
        cursor = record->cursor + 1; actorId = (u16)scriptInteger(&cursor);
        record->cursor = cursor; task = mldLookupTaskById(actorId);
        if (task) {
            actor = task->unk24;
            limit = (s32)((u32)actor->resource->parameters->count - 1U);
            for (i = 1; i < limit; i = (s32)((u32)i + 2U)) {
                parameters = actor->resource->parameters;
                if (parameters->count > i) actorId = (u16)parameters->unk4[i];
                else actorId = 0; /* [V] Explicit zero at 801FF6C0. */
                target = taskGetWorkById(actorId);
                if (target && target->unk26C == 1) scptStartActorEnter(actorId);
            }
        }
    }
    return 0;
}

/* [V] Retry returns are not tested for completion until a later invocation.
 * The counter is stored/reloaded as a signed halfword before testing five. */
static s32 commandPoll(u16 flags, scptHandlerRecord *record, const char *diagnostic)
{
    if (flags & 2) {
        if (record->requestAccepted == 0) {
            record->requestAccepted = scptEventTryAddRecord(record->eventType, record->eventTargetId, record->eventOrder, record->eventPayload);
            record->frameOrRetryCount = (s16)((u16)record->frameOrRetryCount + 1U);
            if (diagnostic && record->frameOrRetryCount == 5) debugPrintf(diagnostic);
        } else if (*(u32 *)record->allocatedWork == 2) return 0;
    }
    return (flags & 8) == 0;
}

static s32 commandList(u16 flags, scptHandlerRecord *record, u32 subtype,
                       u32 continueScript, s32 lookup, const char *allocationError,
                       const char *retryError)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    s32 count, i;
    if (flags & 1) {
        cursor = record->cursor + 1; count = cursor++->integer;
        for (i = 0; i < count; i = (s32)((u32)i + 1U)) {
            work = memCallocField(1, 0x44);
            if (allocationError && !work) debugPrintf(allocationError, i);
            record->allocatedWork = work;
            work->status = 0;
            work->id = (u16)scriptInteger(&cursor);
            work->args[0].bits = work->id;
            if (lookup) mldLookupTaskById(work->id);
            scptRegisterCommandWorkEvent(record, 9, work->id, subtype, lbl_8030CEA0.requestSerial, work);
            record->active = 1; record->frameOrRetryCount = 0;
            scptAddActiveCommandRecord(record);
        }
        record->continueScript = continueScript; record->cursor = cursor;
        return 0;
    }
    return commandPoll(flags, record, retryError);
}

/* NON_MATCHING: scptCmdTaskOffListContinue - pass 1: shared typed list insertion/retry helpers and guarded decoding change control-flow layout. */
s32 scptCmdTaskOffListContinue(u16 flags, scptHandlerRecord *record)
{ return commandList(flags,record,2,1,0,lbl_802D4E34,lbl_802D4E50); }

/* NON_MATCHING: scptCmdTaskOnListContinue - pass 1: shared typed list insertion/retry helpers and guarded decoding change control-flow layout. */
s32 scptCmdTaskOnListContinue(u16 flags, scptHandlerRecord *record)
{ return commandList(flags,record,1,1,0,0,0); }

/* NON_MATCHING: scptCmdTaskOff - pass 1: shared typed list insertion/retry helpers and guarded decoding change control-flow layout. */
s32 scptCmdTaskOff(u16 flags, scptHandlerRecord *record)
{ return commandList(flags,record,2,0,0,lbl_802D4E34,lbl_802D4E50); }

/* NON_MATCHING: scptCmdTaskOn - pass 1: shared typed list insertion/retry helpers retain the extra lookup but change control-flow layout. */
s32 scptCmdTaskOn(u16 flags, scptHandlerRecord *record)
{ return commandList(flags,record,1,0,1,0,0); }

s32 scptCmdSetEnvironmentSource(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 sourceId;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            sourceId = 0x7FFFFFFF;
        } else {
            sourceId = (s32)scptAnarize(&cursor);
        }
        fldEnvSetSourceId(sourceId); record->cursor = cursor;
    }
    return 0;
}

s32 scptCmdSetEnvironmentVisibility(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 enabled;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            enabled = 0x7FFFFFFF;
        } else {
            enabled = (s32)scptAnarize(&cursor);
        }
        record->cursor = cursor;
        if (enabled == 0x7FFFFFFF) fldEnvSetVisibilityEnabled(1);
        else if ((u32)enabled == 1U) fldEnvSetVisibilityEnabled(1);
        else fldEnvSetVisibilityEnabled(0);
    }
    return 0;
}

s32 scptCmdSetEnvironmentPlayerSource(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    u32 enabled;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            enabled = 0x7FFFFFFF;
        } else {
            enabled = (u32)(s32)scptAnarize(&cursor);
        }
        record->cursor = cursor;
        if (enabled == 0x7FFFFFFF) fldEnvSetPlayerSourceEnabled(1);
        else if (enabled == 1) fldEnvSetPlayerSourceEnabled(1);
        else fldEnvSetPlayerSourceEnabled(0);
    }
    return 0;
}

/* NON_MATCHING: scptCmdPointLightFlicker - Full assembly paths reviewed; original inline operand and branch structure restored, register or literal layout differs. */
s32 scptCmdPointLightFlicker(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    u32 index;
    s32 enabled, strength;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            index = (u32)0x7FFFFFFF;
        } else {
            index = (u32)(s32)scptAnarize(&cursor);
        }
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            enabled = 0x7FFFFFFF;
        } else {
            enabled = (s32)scptAnarize(&cursor);
        }
        strength = (s32)scptAnarize(&cursor);
        record->cursor = cursor;
        *(s32 *)((u32)&lbl_8030CEA0.lightFlickerEnabled[3] + index * 4U) = enabled;
        *(u8 *)((u32)&lbl_8030CEA0.lightFlickerPercent[3] + index) = (u8)strength;
    }
    return 0;
}

/* NON_MATCHING: scptCmdAmbientLightFlicker - Full assembly paths reviewed; original inline operand and branch structure restored, register or literal layout differs. */
s32 scptCmdAmbientLightFlicker(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 enabled, strength;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            enabled = 0x7FFFFFFF;
        } else {
            enabled = (s32)scptAnarize(&cursor);
        }
        strength = (s32)scptAnarize(&cursor); record->cursor = cursor;
        lbl_8030CEA0.lightFlickerEnabled[1] = enabled; lbl_8030CEA0.lightFlickerPercent[1] = (u8)strength;
    }
    return 0;
}

/* NON_MATCHING: scptCmdDirectionalLightFlicker - Full assembly paths reviewed; original inline operand and branch structure restored, register or literal layout differs. */
s32 scptCmdDirectionalLightFlicker(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 enabled, strength;
    if (flags & 1) {
        cursor = record->cursor + 1;
        if (scptHandlerDefaultOperand == cursor->number) {
            cursor++;
            enabled = 0x7FFFFFFF;
        } else {
            enabled = (s32)scptAnarize(&cursor);
        }
        strength = (s32)scptAnarize(&cursor); record->cursor = cursor;
        lbl_8030CEA0.lightFlickerEnabled[2] = enabled; lbl_8030CEA0.lightFlickerPercent[2] = (u8)strength;
    }
    return 0;
}

static scptLightTrackKey *scriptKey(u32 group, u32 index)
{
    return (scptLightTrackKey *)((u32)lbl_8030CEA0.lightKeys +
                            (group * 8U + index) * (u32)sizeof(scptLightTrackKey));
}

static void readKey(scptHandlerWord **cursor, scptLightTrackKey *key, s32 mode)
{
    if (mode != 1) {
        key->position[0] = scptAnarize(cursor); key->position[1] = scptAnarize(cursor);
        key->position[2] = scptAnarize(cursor);
    }
    if (mode == 0 || mode == 3) {
        key->parameters[0] = scptAnarize(cursor); key->parameters[1] = scptAnarize(cursor);
    }
    key->color[0] = scptAnarize(cursor); key->color[1] = scptAnarize(cursor);
    key->color[2] = scptAnarize(cursor);
}

static void lightKey(s32 light, const scptLightTrackKey *key)
{
    lightSetPointParams(light,1,key->position[0],key->position[1],key->position[2],
                key->parameters[0],key->parameters[1],key->color[0],key->color[1],key->color[2]);
}

static void initialKey(const scptLightTrackKey *key)
{
    lightSetPrimaryParams(1,key->position[0],key->position[1],key->position[2],
                key->parameters[0],key->parameters[1],key->color[0],key->color[1],key->color[2]);
}

/* NON_MATCHING: scptCmdLightPointKeys - pass 1: full-word count live range, typed light keys and wrapped duration accumulation change loop layout. */
s16 scptCmdLightPointKeys(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptLightTrackKey *key, *next;
    scptLightEntryView *source;
    u32 count, total, group, i;
    s32 light;
    if (flags & 1) {
        cursor = record->cursor + 1; count = cursor++->bits + 1U;
        light = scriptInteger(&cursor); group = (u32)light + 3U;
        *(u32 *)((u32)&lbl_8030CEA0.lightFrame[3] + (u32)light * 4U) = 0;
        *(u16 *)((u32)&lbl_8030CEA0.lightKeyCount[3] + (u32)light * 2U) = (u16)count;
        source = (scptLightEntryView *)((u32)lbl_8030E830.lights + (u32)light * sizeof(*source));
        key = scriptKey(group,0);
        key->color[0]=source->color[0]; key->color[1]=source->color[1]; key->color[2]=source->color[2];
        key->parameters[0]=source->parameters[0]; key->parameters[1]=source->parameters[1];
        key->position[0]=source->position[0]; key->position[1]=source->position[1]; key->position[2]=source->position[2];
        total = 0;
        /* [V] R25 stays a full word; only the +C8A store narrows it. */
        for (i=0; (s32)i < (s32)(count-1U); i++) {
            next = scriptKey(group,i+1U); readKey(&cursor,next,3);
            scriptKey(group,i)->duration = (u32)scriptInteger(&cursor);
            total += scriptKey(group,i)->duration;
        }
        scriptKey(group,count-1U)->duration = key->duration;
        *(u32 *)((u32)&lbl_8030CEA0.lightDuration[3]+(u32)light*4U)=total+key->duration;
        record->cursor=cursor;
        if (key->duration==0) {
            *(s32 *)((u32)&lbl_8030CEA0.lightTrackActive[3]+(u32)light*4U)=0;
            *(u16 *)((u32)&lbl_8030CEA0.lightKeyCount[3]+(u32)light*2U)=0;
            lightKey(light,scriptKey(group,1));
        } else *(s32 *)((u32)&lbl_8030CEA0.lightTrackActive[3]+(u32)light*4U)=1;
    }
    return (s16)((flags>>3)&1);
}

/* NON_MATCHING: scptCmdLightDirectionalKeys - Original light-key loop is embedded; key addressing and register allocation differ. */
s32 scptCmdLightDirectionalKeys(s32 flags, scptHandlerRecord *record)
{
    if (flags&1) {
        scptHandlerWord *cursor = record->cursor + 1;
        u16 count = (u16)(cursor++->bits + 1U);
        scptLightTrackKey *key = scriptKey(2U,0);
        scptLightEntryView *source;
        u32 total = 0;
        s32 i;
        lbl_8030CEA0.lightFrame[2U]=0; lbl_8030CEA0.lightKeyCount[2U]=count;
        {
            source= &lbl_8030E830.lights[0];
            key->color[0]=source->color[0]; key->color[1]=source->color[1]; key->color[2]=source->color[2];
            key->position[0]=source->position[0]; key->position[1]=source->position[1]; key->position[2]=source->position[2];
        }
        for (i=0;i<(s32)count-1;i++) {
            readKey(&cursor,scriptKey(2U,(u32)i+1U),2);
            scriptKey(2U,(u32)i)->duration=(u32)scriptInteger(&cursor);
            total+=scriptKey(2U,(u32)i)->duration;
        }
        scriptKey(2U,(u32)count-1U)->duration=key->duration;
        lbl_8030CEA0.lightDuration[2U]=total+key->duration;
        record->cursor=cursor;
        if (key->duration==0) {
            lbl_8030CEA0.lightTrackActive[2U]=0; lbl_8030CEA0.lightKeyCount[2U]=0;
            key=scriptKey(2U,1);
            lightSetDirectionalParams(1,key->position[0],key->position[1],key->position[2],key->color[0],key->color[1],key->color[2]);
        } else lbl_8030CEA0.lightTrackActive[2U]=1;
    }
    return 0;
}

/* NON_MATCHING: scptCmdLightAmbientKeys - Original ambient-key loop is embedded; key addressing and register allocation differ. */
s32 scptCmdLightAmbientKeys(s32 flags, scptHandlerRecord *record)
{
    if (flags&1) {
        scptHandlerWord *cursor = record->cursor + 1;
        u16 count = (u16)(cursor++->bits + 1U);
        scptLightTrackKey *key = scriptKey(1U,0);
        u32 total = 0;
        s32 i;
        lbl_8030CEA0.lightFrame[1U]=0; lbl_8030CEA0.lightKeyCount[1U]=count;
        {
            key->color[0]=lbl_8030E830.ambient[0]; key->color[1]=lbl_8030E830.ambient[1];
            key->color[2]=lbl_8030E830.ambient[2];
        }
        for (i=0;i<(s32)count-1;i++) {
            readKey(&cursor,scriptKey(1U,(u32)i+1U),1);
            scriptKey(1U,(u32)i)->duration=(u32)scriptInteger(&cursor);
            total+=scriptKey(1U,(u32)i)->duration;
        }
        scriptKey(1U,(u32)count-1U)->duration=key->duration;
        lbl_8030CEA0.lightDuration[1U]=total+key->duration;
        record->cursor=cursor;
        if (key->duration==0) {
            lbl_8030CEA0.lightTrackActive[1U]=0; lbl_8030CEA0.lightKeyCount[1U]=0;
            key=scriptKey(1U,1);
            lightSetAmbientParams(1,key->color[0],key->color[1],key->color[2]);
        } else lbl_8030CEA0.lightTrackActive[1U]=1;
    }
    return 0;
}

/* NON_MATCHING: scptCmdLightPrimaryKeys - Original initial-key loop is embedded; key addressing and register allocation differ. */
s32 scptCmdLightPrimaryKeys(s32 flags, scptHandlerRecord *record)
{
    if (flags&1) {
        scptHandlerWord *cursor = record->cursor + 1;
        u16 count = (u16)(cursor++->bits + 1U);
        scptLightTrackKey *key = scriptKey(0U,0);
        scptLightEntryView *source;
        u32 total = 0;
        s32 i;
        lbl_8030CEA0.lightFrame[0U]=0; lbl_8030CEA0.lightKeyCount[0U]=count;
        {
            source= &lbl_8030E830.initial;
            key->color[0]=source->color[0]; key->color[1]=source->color[1]; key->color[2]=source->color[2];
            key->position[0]=source->position[0]; key->position[1]=source->position[1]; key->position[2]=source->position[2];
            { key->parameters[0]=source->parameters[0]; key->parameters[1]=source->parameters[1]; }
        }
        for (i=0;i<(s32)count-1;i++) {
            readKey(&cursor,scriptKey(0U,(u32)i+1U),0);
            scriptKey(0U,(u32)i)->duration=(u32)scriptInteger(&cursor);
            total+=scriptKey(0U,(u32)i)->duration;
        }
        scriptKey(0U,(u32)count-1U)->duration=key->duration;
        lbl_8030CEA0.lightDuration[0U]=total+key->duration;
        record->cursor=cursor;
        if (key->duration==0) {
            lbl_8030CEA0.lightTrackActive[0U]=0; lbl_8030CEA0.lightKeyCount[0U]=0;
            key=scriptKey(0U,1);
            initialKey(key);
        } else lbl_8030CEA0.lightTrackActive[0U]=1;
    }
    return 0;
}

s32 scptCmdSetPointLight(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    u32 lightIndex;
    s32 enabled;
    f32 blue, lightValues[7];
    if (flags&1) {
        cursor=record->cursor+1; lightIndex=scriptInteger(&cursor); enabled=scriptInteger(&cursor);
        lightValues[0]=scptAnarize(&cursor); lightValues[1]=scptAnarize(&cursor); lightValues[2]=scptAnarize(&cursor);
        lightValues[3]=scptAnarize(&cursor); lightValues[4]=scptAnarize(&cursor); lightValues[5]=scptAnarize(&cursor);
        lightValues[6]=scptAnarize(&cursor); blue=scptAnarize(&cursor);
        lightSetPointParams(lightIndex,enabled,lightValues[0],lightValues[1],lightValues[2],lightValues[3],lightValues[4],lightValues[5],lightValues[6],blue);
        record->cursor=cursor;
    }
    return 0;
}

s32 scptCmdSetDirectionalLight(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    f32 blue;
    s32 enabled;
    f32 lightValues[5];
    if (flags&1) {
        cursor=record->cursor+1; enabled=scriptInteger(&cursor);
        lightValues[0]=scptAnarize(&cursor); lightValues[1]=scptAnarize(&cursor); lightValues[2]=scptAnarize(&cursor);
        lightValues[3]=scptAnarize(&cursor); lightValues[4]=scptAnarize(&cursor); blue=scptAnarize(&cursor);
        lightSetDirectionalParams(enabled,lightValues[0],lightValues[1],lightValues[2],lightValues[3],lightValues[4],blue); record->cursor=cursor;
        lbl_8030CEA0.lightTrackActive[2]=0; lbl_8030CEA0.lightKeyCount[2]=0;
    }
    return 0;
}

/* NON_MATCHING: scptLightAmbientSet - pass 1: guarded integer decoding and typed float-argument locals change register allocation. */
s32 scptLightAmbientSet(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 enabled;
    f32 red,green,blue;
    if (flags&1) {
        cursor=record->cursor+1; enabled=scriptInteger(&cursor);
        red=scptAnarize(&cursor); green=scptAnarize(&cursor); blue=scptAnarize(&cursor);
        lightSetAmbientParams(enabled,red,green,blue); record->cursor=cursor;
        lbl_8030CEA0.lightTrackActive[1]=0; lbl_8030CEA0.lightKeyCount[1]=0;
    }
    return 0;
}

s32 scptCmdSetPrimaryLight(s32 flags, scptHandlerRecord *record)
{
    f32 blue;
    scptHandlerWord *cursor;
    s32 enabled;
    f32 lightValues[8];
    if (flags & 1) {
        cursor = record->cursor + 1;
        enabled = scriptInteger(&cursor);
        lightValues[0] = scptAnarize(&cursor);
        lightValues[1] = scptAnarize(&cursor);
        lightValues[2] = scptAnarize(&cursor);
        lightValues[3] = scptAnarize(&cursor);
        lightValues[4] = scptAnarize(&cursor);
        lightValues[5] = scptAnarize(&cursor);
        lightValues[6] = scptAnarize(&cursor);
        blue = scptAnarize(&cursor);
        lightValues[7] = blue;
        lightSetPrimaryParams(enabled, lightValues[0], lightValues[1], lightValues[2], lightValues[3], lightValues[4], lightValues[5], lightValues[6], lightValues[7]);
        record->cursor = cursor;
        lbl_8030CEA0.lightTrackActive[0] = 0;
        lbl_8030CEA0.lightKeyCount[0] = 0;
    }
    return 0;
}

s32 scptCmdDisableFog(s32 flags, scptHandlerRecord *record)
{ if (flags&1) { record->cursor++; fogSetPendingEnabled(0); } return 0; }

/* NON_MATCHING: scptCmdFogSetLevels - pass 1: guarded integer decoding and unsigned color packing change conversion/register allocation. */
s32 scptCmdFogSetLevels(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    u32 red,green,blue,color;
    s32 colorFrames, rangeFrames;
    f32 nearRange,farRange,first,last;
    if (flags&1) {
        cursor=record->cursor+1;
        red=(u32)scriptInteger(&cursor); green=(u32)scriptInteger(&cursor); blue=(u32)scriptInteger(&cursor);
        colorFrames=scriptInteger(&cursor); nearRange=scptAnarize(&cursor); first=scptAnarize(&cursor);
        rangeFrames=scriptInteger(&cursor); farRange=scptAnarize(&cursor); last=scptAnarize(&cursor);
        if (colorFrames==0x7FFFFFFF || colorFrames==0) colorFrames=1;
        if (nearRange==3.4028235e38f) nearRange=1.0f;
        if (rangeFrames==0x7FFFFFFF || rangeFrames==0) rangeFrames=1;
        if (farRange==3.4028235e38f) farRange=200.0f;
        record->cursor=cursor;
        color=((red&255U)<<16)|((green&255U)<<8)|(blue&255U);
        fogSetLevels(first,last); fogStartColorTransition(color,colorFrames);
        fogStartRangeTransition(rangeFrames,nearRange,farRange); fogSetPendingEnabled(1);
    }
    return 0;
}

/* NON_MATCHING: scptCmdFogSet - pass 1: guarded integer decoding and unsigned color packing change conversion/register allocation. */
s32 scptCmdFogSet(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    u32 red,green,blue,color;
    s32 colorFrames, rangeFrames;
    f32 nearRange,farRange;
    if (flags&1) {
        cursor=record->cursor+1;
        red=(u32)scriptInteger(&cursor); green=(u32)scriptInteger(&cursor); blue=(u32)scriptInteger(&cursor);
        colorFrames=scriptInteger(&cursor); nearRange=scptAnarize(&cursor); farRange=scptAnarize(&cursor);
        rangeFrames=scriptInteger(&cursor);
        if (colorFrames==0x7FFFFFFF) colorFrames=1;
        if (nearRange==3.4028235e38f) nearRange=1.0f;
        if (farRange==3.4028235e38f) farRange=200.0f;
        if (rangeFrames==0x7FFFFFFF) rangeFrames=1;
        record->cursor=cursor;
        color=((red&255U)<<16)|((green&255U)<<8)|(blue&255U);
        fogSetLevels(0.0f,1.0f); fogStartColorTransition(color,colorFrames);
        fogStartRangeTransition(rangeFrames,nearRange,farRange); fogSetPendingEnabled(1);
    }
    return 0;
}

s32 scptCmdActorDepthTest(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorWork *actor;
    s32 count,i;
    u32 value;
    u16 id;
    if (flags&1) {
        cursor=record->cursor; cursor++; value=(u32)scriptInteger(&cursor); count=cursor++->integer;
        for (i=0;i<count;i=(s32)((u32)i+1U)) {
            id=(u16)scriptInteger(&cursor); actor=taskGetWorkById(id);
            if (!actor) { record->cursor=cursor; return 0; }
            actor->unk2C=value;
            if (actor->scriptContext && actor->scriptContext->actor) actor->scriptContext->actor->unk2C=value;
        }
        record->cursor=cursor; return 0;
    }
    return 1;
}

/* NON_MATCHING: scptCmdScreenFadeOut - pass 1: guarded integer decoding and explicit unsigned duration conversion change registers. */
s32 scptCmdScreenFadeOut(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    u32 duration;
    if (flags&1) {
        cursor=record->cursor+1; duration=(u32)scriptInteger(&cursor); record->cursor=cursor; record->allocatedWork=0;
        if (lbl_80310B3C[1]&0x20000) return 0;
        if (duration==0) { fadeSetOpaque(); return 0; }
        lbl_80347510=0.0f;
        lbl_80347514=duration==0x7FFFFFFF ? 30.0f : (f32)(duration+1U);
        lbl_80347518=1;
    }
    if (flags&2) {
        if (record->allocatedWork) {
            if (lbl_80347508==0) { record->allocatedWork=0; return 0; }
        } else record->allocatedWork=(void *)1;
    }
    if (flags&8) { record->allocatedWork=0; return 0; }
    return 1;
}

/* NON_MATCHING: scptCmdScreenFadeIn - pass 2: cursor store restored; compiler-generated unsigned-to-float bias relocation differs. */
s32 scptCmdScreenFadeIn(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    u32 duration;
    if (flags & 1) {
        cursor = record->cursor;
        cursor = cursor + 1;
        duration = (u32)scriptInteger(&cursor);
        record->cursor = cursor;
        record->allocatedWork = 0;
        if (duration == 0) { fadeSetTransparent(); return 0; }
        lbl_80347514 = duration == 0x7FFFFFFF ? scptHandlerDefaultFadeFrames : (f32)(duration + 1U);
        lbl_80347510 = scptHandlerFloatOne;
        lbl_80347518 = 0;
    }
    if (flags & 2) {
        if (record->allocatedWork) {
            if (lbl_80347508 == 0) { record->allocatedWork = 0; return 0; }
        } else record->allocatedWork = (void *)1;
    }
    if (flags & 8) { record->allocatedWork = 0; return 0; }
    return 1;
}

/* NON_MATCHING: scptCmdHclr - pass 1: typed request setup, guarded halfword decoding and shared retry helper change registers. */
s32 scptCmdHclr(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    if (flags&1) {
        cursor=record->cursor+1; work=memCallocField(1,0x44);
        if (!work) debugPrintf(lbl_802D4E70);
        record->allocatedWork=work; work->status=0;
        work->id=(u16)scriptInteger(&cursor);
        work->args[0].bits=(u16)scriptInteger(&cursor);
        record->cursor=cursor;
        scptRegisterCommandWorkEvent(record,6,work->id,0x27,lbl_8030CEA0.requestSerial,work);
    }
    return commandPoll(flags,record,lbl_802D4E84);
}

static s32 wideCommand(u16 flags, scptHandlerRecord *record, u32 subtype,
                       const char *allocationError, const char *retryError)
{
    scptHandlerWord *cursor;
    scptHandleRequestWork *work;
    if (flags&1) {
        cursor=record->cursor+1; work=memCallocField(1,0x44);
        if (!work) debugPrintf(allocationError);
        record->allocatedWork=work; work->id=(u32)scriptInteger(&cursor);
        if (subtype==4 || subtype==0) work->args[0].integer=scriptInteger(&cursor);
        else work->args[0].bits=0;
        if (subtype==1 || subtype==0) work->args[1].integer=scriptInteger(&cursor);
        else work->args[1].bits=0;
        record->cursor=cursor;
        if (subtype==0 && work->args[1].bits==0x7FFFFFFF) work->args[1].bits=0;
        work->status=0;
        scptRegisterCommandPayloadEvent(record,7,work->id,subtype,lbl_8030CEA0.requestSerial,work);
    }
    return commandPoll(flags,record,retryError);
}

/* NON_MATCHING: scptHset - pass 1: typed full-word identifier and shared guarded request/retry helper change registers. */
s32 scptHset(u16 flags, scptHandlerRecord *record)
{ return wideCommand(flags,record,2,lbl_802D4EA4,lbl_802D4EBC); }
/* NON_MATCHING: scptHSetTask - pass 1: typed full-word identifier and shared guarded request/retry helper change registers. */
s32 scptHSetTask(u16 flags, scptHandlerRecord *record)
{ return wideCommand(flags,record,5,lbl_802D4EDC,lbl_802D4EF8); }
/* NON_MATCHING: scptHread - pass 1: typed full-word identifier and shared guarded request/retry helper change registers. */
s32 scptHread(u16 flags, scptHandlerRecord *record)
{ return wideCommand(flags,record,3,lbl_802D4F1C,lbl_802D4F38); }
/* NON_MATCHING: scptHchange - pass 1: typed full-word identifier and shared guarded request/retry helper change registers. */
s32 scptHchange(u16 flags, scptHandlerRecord *record)
{ return wideCommand(flags,record,4,lbl_802D4F5C,lbl_802D4F78); }
/* NON_MATCHING: scptHclose - pass 1: typed full-word identifier and shared guarded request/retry helper change registers. */
s32 scptHclose(u16 flags, scptHandlerRecord *record)
{ return wideCommand(flags,record,1,lbl_802D4F9C,lbl_802D4FB8); }
/* NON_MATCHING: scptHopen - pass 1: typed full-word identifier and shared guarded request/retry helper change registers. */
s32 scptHopen(u16 flags, scptHandlerRecord *record)
{ return wideCommand(flags,record,0,lbl_802D4FDC,lbl_802D4FF8); }

static void copyVector(f32 *to, const f32 *from)
{ to[0]=from[0]; to[1]=from[1]; to[2]=from[2]; }

static void readVector(scptHandlerWord **cursor, f32 *to, f32 replacement)
{
    to[0]=scptAnarize(cursor); if (to[0]==0.0f) to[0]=replacement;
    to[1]=scptAnarize(cursor); if (to[1]==0.0f) to[1]=replacement;
    to[2]=scptAnarize(cursor); if (to[2]==0.0f) to[2]=replacement;
}

static void copyTarget(f32 *to, const f32 *from)
{
    to[0]=from[0]; if (to[0]==0.0f) to[0]=0.1f;
    to[1]=from[1]; if (to[1]==0.0f) to[1]=0.1f;
    to[2]=from[2]; if (to[2]==0.0f) to[2]=0.1f;
}

static void splineTangents(scptCameraSpline *path, u32 index)
{
    path->positionTangent[index*2U]=memCallocField(1,12);
    path->positionTangent[index*2U+1U]=memCallocField(1,12);
    path->targetTangent[index*2U]=memCallocField(1,12);
    path->targetTangent[index*2U+1U]=memCallocField(1,12);
}

static void splineArrays(scptCameraSpline *path)
{
    path->position=memCallocField(1,path->count*4U);
    path->positionTangent=memCallocField(1,path->count*8U);
    path->target=memCallocField(1,path->count*4U);
    path->targetTangent=memCallocField(1,path->count*8U);
    path->duration=memCallocField(1,path->count*4U);
}

static void splineBuild(scptCameraSpline *path)
{
    curveComputeSegmentControlPoints((s32)path->count,path->position,path->positionTangent);
    curveComputeSegmentControlPoints((s32)path->count,path->target,path->targetTangent);
}

static void splineInitial(scptCameraSpline *path, const f32 *position)
{
    f32 half, angle, distance;
    path->position[0]=memCallocField(1,12); path->target[0]=memCallocField(1,12);
    copyVector(path->position[0],position);
    half=(f32)(0.5f*lbl_80311970.fieldOfView);
    angle=(f32)(182.04445f*half);
    distance=(f32)(320.0f/njTan((s32)(angle)));
    vecCalcPointBehindRotation(path->position[0],lbl_8030CEA0.cameraAngles,path->target[0],distance);
}

static void splineReadAngles(scptHandlerWord **cursor, scptCameraSplineWithRoll *work,
                             u32 point, u32 segment, s32 *angles)
{
    angles[0]=(s32)((f32)(182.04445f*scptAnarize(cursor)));
    angles[1]=(s32)((f32)(182.04445f*scptAnarize(cursor)));
    work->roll[point]=scptAnarize(cursor);
    angles[2]=(s32)((f32)(182.04445f*work->roll[point]));
    work->path.duration[segment]=scriptInteger(cursor);
    if (work->path.duration[segment]<=0) work->path.duration[segment]=1;
}

/* [V] The reference frees pointees in this order and zeros every freed slot.
 * The path descriptor itself remains owned by the script record. */
#define SPLINE_FREE(slot) do { if (slot) { memFreeField(slot); slot=0; } } while (0)

static void splineFreeArrays(scptCameraSpline *path)
{
    SPLINE_FREE(path->position); SPLINE_FREE(path->target);
    SPLINE_FREE(path->positionTangent); SPLINE_FREE(path->targetTangent);
    SPLINE_FREE(path->duration);
}

static void splineEvaluate(scptCameraSpline *path, f32 frame, f32 duration)
{
    f32 target[3];
    u32 i=path->index;
    bezierEvalCubicVec3(path->position[i],path->positionTangent[i*2U],path->positionTangent[i*2U+1U],
                path->position[i+1U],lbl_8030CEA0.cameraPosition,frame,duration);
    i=path->index;
    bezierEvalCubicVec3(path->target[i],path->targetTangent[i*2U],path->targetTangent[i*2U+1U],
                path->target[i+1U],target,frame,duration);
    vecCalcPitchYawBetweenPoints(target,lbl_8030CEA0.cameraPosition,lbl_8030CEA0.cameraAngles);
}

static void splineFinish(scptCameraSpline *path)
{
    u32 i=path->index;
    vecCalcPitchYawBetweenPoints(path->target[i],path->position[i],lbl_8030CEA0.cameraAngles);
    copyVector(lbl_8030CEA0.cameraPosition,path->position[path->index]);
}

/* [V] fsubs then fmadds then fmuls in both roll-update sites. The
 * single-precision expression permits MWCC's original FMA contraction. */
static s32 splineRoll(f32 startRoll, f32 endRoll, f32 fraction)
{
    f32 delta=(f32)(endRoll-startRoll);
    f32 roll=fraction*delta+startRoll;
    return (s32)((f32)(182.04445f*roll));
}

/* NON_MATCHING: scptMVCA3 - Native signed angle casts and original cleanup loops restored; stack and register allocation differ. */
s32 scptMVCA3(u16 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptCameraSplineWithEasing *work;
    scptCameraSpline *path;
    s32 angles[3], duration;
    f32 target[3], fraction, frame;
    u32 i;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cursor++;
        work=memCallocField(1,0x24);
        if (!work) debugPrintf(lbl_802D501C);
        record->allocatedWork=work; path=&work->path.path;
        path->index=0; path->count=cursor++->bits;
        path->position=memCallocField(1,path->count*4U);
        path->target=memCallocField(1,path->count*4U);
        path->positionTangent=memCallocField(1,path->count*8U);
        path->targetTangent=memCallocField(1,path->count*8U);
        path->duration=memCallocField(1,path->count*4U);
        work->path.roll=memCallocField(1,path->count*4U);
        work->easing=memCallocField(1,path->count);
        for (i=0;i<path->count;i++) {
            path->position[i]=memCallocField(1,12); path->target[i]=memCallocField(1,12);
            splineTangents(path,i);
            path->position[i][0]=scptAnarize(&cursor);
            path->position[i][1]=scptAnarize(&cursor);
            path->position[i][2]=scptAnarize(&cursor);
            if (path->position[i][0]==0.0f) path->position[i][0]=0.1f;
            if (path->position[i][1]==0.0f) path->position[i][1]=0.1f;
            if (path->position[i][2]==0.0f) path->position[i][2]=0.1f;
            splineReadAngles(&cursor,&work->path,i,i,angles);
            work->easing[i]=(u8)scriptInteger(&cursor);
            vecCalcPointBehindRotation(path->position[i],angles,target,100.0f);
            copyTarget(path->target[i],target);
        }
        splineBuild(path); record->cursor=cursor; lbl_8030CEA0.cameraActive=1;
    }
    if (flags&2) {
        work=record->allocatedWork; path=&work->path.path;
        if (record->frameOrRetryCount==path->duration[path->index+1U]) {
            record->frameOrRetryCount=0; path->index++;
            if (path->index==path->count-1U) {
                splineFinish(path);
                lbl_8030CEA0.cameraAngles[2]=(s32)((f32)(182.04445f*work->path.roll[path->index]));
                {
                    u32 i;
                    for (i=0;i<path->count;i++) {
                        SPLINE_FREE(path->position[i]);
                        SPLINE_FREE(path->target[i]);
                        SPLINE_FREE(path->positionTangent[i*2U]); SPLINE_FREE(path->positionTangent[i*2U+1U]);
                        SPLINE_FREE(path->targetTangent[i*2U]); SPLINE_FREE(path->targetTangent[i*2U+1U]);
                    }
                } splineFreeArrays(path);
                SPLINE_FREE(work->path.roll); SPLINE_FREE(work->easing);
                lbl_8030CEA0.cameraActive=0; return 0;
            }
        }
        i=path->index;
        fraction=easingGetRatio(work->easing[i+1U],(f32)((s32)record->frameOrRetryCount+1),(f32)path->duration[i+1U]);
        duration=path->duration[path->index+1U]; frame=(f32)((f32)duration*fraction);
        splineEvaluate(path,frame,(f32)duration);
        i=path->index;
        lbl_8030CEA0.cameraAngles[2]=splineRoll(work->path.roll[i],work->path.roll[i+1U],fraction);
        record->frameOrRetryCount=(s16)((u16)record->frameOrRetryCount+1U);
    }
    if (flags&8) {
        work=record->allocatedWork; path=&work->path.path;
        {
            u32 i;
            for (i=0;i<path->count;i++) {
                SPLINE_FREE(path->position[i]);
                SPLINE_FREE(path->target[i]);
                SPLINE_FREE(path->positionTangent[i*2U]); SPLINE_FREE(path->positionTangent[i*2U+1U]);
                SPLINE_FREE(path->targetTangent[i*2U]); SPLINE_FREE(path->targetTangent[i*2U+1U]);
            }
        } splineFreeArrays(path);
        SPLINE_FREE(work->path.roll); SPLINE_FREE(work->easing);
        lbl_8030CEA0.cameraActive=0;
    }
    return 1;
}

/* NON_MATCHING: scptMVCALP - pass 1: typed looping spline construction, wrapped counts and guarded angle conversion change loops and registers. */
s32 scptMVCALP(s32 flags, scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptCameraSplineWithRoll *work;
    scptCameraSpline *path;
    u32 originalCount,i,j;
    s32 angles[3];
    f32 target[3];
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cursor++;
        work=memCallocField(1,0x20); lbl_8030CEA0.cameraPath=work;
        if (!work) debugPrintf(lbl_802D5038);
        record->allocatedWork=work; path=&work->path;
        originalCount=cursor++->bits+1U; path->count=originalCount+2U; path->index=0;
        splineArrays(path); work->roll=memCallocField(1,path->count*4U);
        splineInitial(path,lbl_80311970.storedPosition);
        work->roll[0]=(f32)(0.005493164f*(f32)lbl_8030CEA0.cameraAngles[2]);
        for (i=0;i<path->count-3U;i++) {
            path->position[i+1U]=memCallocField(1,12); path->target[i+1U]=memCallocField(1,12);
            splineTangents(path,i); readVector(&cursor,path->position[i+1U],0.1f);
            splineReadAngles(&cursor,work,i+1U,i,angles);
            vecCalcPointBehindRotation(path->position[i+1U],angles,target,100.0f);
            copyTarget(path->target[i+1U],target);
        }
        record->cursor=cursor; splineTangents(path,i);
        for (i=0;i<2;i++) {
            j=originalCount+i;
            path->position[j]=memCallocField(1,12); path->target[j]=memCallocField(1,12);
            splineTangents(path,j);
            copyVector(path->position[j],path->position[i+1U]);
            copyVector(path->target[j],path->target[i+1U]);
            path->duration[j-1U]=path->duration[i];
        }
        splineBuild(path); lbl_8030CEA0.cameraActive=1; lbl_8030CEA0.cameraFrame=0;
    }
    return 0;
}

/* NON_MATCHING: scptMVCA - Original finite-spline paths and signed angle casts restored; stack and register allocation differ. */
s32 scptMVCA(u16 flags, scptHandlerRecord *record)
{
    scptCameraSpline *path;
    scptCameraSplineWithRoll *work;
    u32 i;
    f32 fraction;
    if (flags&1) {
        scptHandlerWord *cursor=record->cursor;
        scptCameraSpline *path;
        scptCameraSplineWithRoll *work;
        s32 angles[3];
        f32 target[3];
        u32 i;
        scptFreeCameraPath(); cursor++;
        path=memCallocField(1,0x20);
        if (!path) debugPrintf(lbl_802D5054);
        record->allocatedWork=path; path->count=cursor++->bits+1U; path->index=0;
        splineArrays(path);
        {
            work=(scptCameraSplineWithRoll *)path;
            work->roll=memCallocField(1,path->count*4U);
        }
        splineInitial(path,lbl_80311970.position);
        work->roll[0]=(f32)(0.005493164f*(f32)lbl_8030CEA0.cameraAngles[2]);
        for (i=0;i<path->count-1U;i++) {
            path->position[i+1U]=memCallocField(1,12); path->target[i+1U]=memCallocField(1,12);
            splineTangents(path,i);
            {
                readVector(&cursor,path->position[i+1U],0.1f);
                splineReadAngles(&cursor,work,i+1U,i,angles);
                vecCalcPointBehindRotation(path->position[i+1U],angles,target,100.0f);
                copyTarget(path->target[i+1U],target);
            }
        }
        splineBuild(path); record->cursor=cursor; lbl_8030CEA0.cameraActive=1;
    }
    if (flags&2) {
        path=record->allocatedWork;
        if (record->frameOrRetryCount==path->duration[path->index]) {
            record->frameOrRetryCount=0; path->index++;
            if (path->index>=path->count-1U) {
                splineFinish(path);
                {
                    scptCameraSplineWithRoll *work=(scptCameraSplineWithRoll *)path;
                    {
                        u32 i;
                        SPLINE_FREE(path->position[0]); SPLINE_FREE(path->target[0]);
                        for (i=0;i<path->count-1U;i++) {
                            SPLINE_FREE(path->position[i+1U]);
                            SPLINE_FREE(path->target[i+1U]);
                            SPLINE_FREE(path->positionTangent[i*2U]); SPLINE_FREE(path->positionTangent[i*2U+1U]);
                            SPLINE_FREE(path->targetTangent[i*2U]); SPLINE_FREE(path->targetTangent[i*2U+1U]);
                        }
                    }
                    SPLINE_FREE(work->roll);
                    splineFreeArrays(path); lbl_8030CEA0.cameraActive=0;
                }
                return 0;
            }
        }
        splineEvaluate(path,(f32)record->frameOrRetryCount,(f32)path->duration[path->index]);
        {
            work=(scptCameraSplineWithRoll *)path; i=path->index;
            fraction=(f32)((f32)record->frameOrRetryCount/(f32)path->duration[i]);
            lbl_8030CEA0.cameraAngles[2]=splineRoll(work->roll[i],work->roll[i+1U],fraction);
        }
        record->frameOrRetryCount=(s16)((u16)record->frameOrRetryCount+1U);
    }
    if (flags&8) {
        scptCameraSpline *freePath=record->allocatedWork;
        scptCameraSplineWithRoll *work=(scptCameraSplineWithRoll *)freePath;
        {
            u32 i;
            SPLINE_FREE(freePath->position[0]); SPLINE_FREE(freePath->target[0]);
            for (i=0;i<freePath->count-1U;i++) {
                SPLINE_FREE(freePath->position[i+1U]);
                SPLINE_FREE(freePath->target[i+1U]);
                SPLINE_FREE(freePath->positionTangent[i*2U]); SPLINE_FREE(freePath->positionTangent[i*2U+1U]);
                SPLINE_FREE(freePath->targetTangent[i*2U]); SPLINE_FREE(freePath->targetTangent[i*2U+1U]);
            }
        }
        SPLINE_FREE(work->roll);
        splineFreeArrays(freePath); lbl_8030CEA0.cameraActive=0;
    }
    return 1;
}

/* NON_MATCHING: scptMVCB2 - Original finite-spline paths and cleanup loops restored; stack and register allocation differ. */
s32 scptMVCB2(u16 flags, scptHandlerRecord *record)
{
    scptCameraSpline *path;
    if (flags&1) {
        scptHandlerWord *cursor=record->cursor;
        scptCameraSpline *path;
        u32 i;
        scptFreeCameraPath(); cursor++;
        path=memCallocField(1,0x1C);
        if (!path) debugPrintf(lbl_802D506C);
        record->allocatedWork=path; path->count=cursor++->bits+1U; path->index=0;
        splineArrays(path);
        splineInitial(path,lbl_80311970.position);
        for (i=0;i<path->count-1U;i++) {
            path->position[i+1U]=memCallocField(1,12); path->target[i+1U]=memCallocField(1,12);
            splineTangents(path,i);
            {
                readVector(&cursor,path->position[i+1U],0.00001f);
                readVector(&cursor,path->target[i+1U],0.00001f);
                path->duration[i]=scriptInteger(&cursor);
                if (path->duration[i]<=0) path->duration[i]=1;
            }
        }
        splineBuild(path); record->cursor=cursor; lbl_8030CEA0.cameraActive=1;
    }
    if (flags&2) {
        path=record->allocatedWork;
        if (record->frameOrRetryCount==path->duration[path->index]) {
            record->frameOrRetryCount=0; path->index++;
            if (path->index>=path->count-1U) {
                splineFinish(path);
                {
                    {
                        u32 i;
                        SPLINE_FREE(path->position[0]); SPLINE_FREE(path->target[0]);
                        for (i=0;i<path->count-1U;i++) {
                            SPLINE_FREE(path->position[i+1U]);
                            SPLINE_FREE(path->target[i+1U]);
                            SPLINE_FREE(path->positionTangent[i*2U]); SPLINE_FREE(path->positionTangent[i*2U+1U]);
                            SPLINE_FREE(path->targetTangent[i*2U]); SPLINE_FREE(path->targetTangent[i*2U+1U]);
                        }
                    }
                    splineFreeArrays(path); lbl_8030CEA0.cameraActive=0;
                }
                return 0;
            }
        }
        splineEvaluate(path,(f32)record->frameOrRetryCount,(f32)path->duration[path->index]);
        record->frameOrRetryCount=(s16)((u16)record->frameOrRetryCount+1U);
    }
    if (flags&8) {
        scptCameraSpline *freePath=record->allocatedWork;
        {
            u32 i;
            SPLINE_FREE(freePath->position[0]); SPLINE_FREE(freePath->target[0]);
            for (i=0;i<freePath->count-1U;i++) {
                SPLINE_FREE(freePath->position[i+1U]);
                SPLINE_FREE(freePath->target[i+1U]);
                SPLINE_FREE(freePath->positionTangent[i*2U]); SPLINE_FREE(freePath->positionTangent[i*2U+1U]);
                SPLINE_FREE(freePath->targetTangent[i*2U]); SPLINE_FREE(freePath->targetTangent[i*2U+1U]);
            }
        }
        splineFreeArrays(freePath); lbl_8030CEA0.cameraActive=0;
    }
    return 1;
}

/* NON_MATCHING: scptCmdCameraTrackActorFromPosition - pass 1: typed camera parameters and guarded integer-to-halfword arguments change registers. */
s16 scptCmdCameraTrackActorFromPosition(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    f32 x,y,z,offsetX,offsetY,offsetZ;
    u16 actorId,transition;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cursor++;
        x=scptAnarize(&cursor); y=scptAnarize(&cursor); z=scptAnarize(&cursor);
        actorId=(u16)scriptInteger(&cursor);
        offsetX=scptAnarize(&cursor); offsetY=scptAnarize(&cursor); offsetZ=scptAnarize(&cursor);
        transition=(u16)scriptInteger(&cursor); record->cursor=cursor;
        if (offsetX==3.4028235e38f) offsetX=0.0f; if (offsetY==3.4028235e38f) offsetY=14.0f; if (offsetZ==3.4028235e38f) offsetZ=0.0f;
        cameraBeginModeRequest(2); cameraSetTrackedActor(actorId,offsetY); cameraSetDisplacement(0.0f,0.0f,0.0f);
        cameraSetTargetOffset(offsetX,offsetY,offsetZ); cameraSetPosition(x,y,z); cameraSetInstantTransition(transition==0);
    }
    return (s16)((flags>>3)&1);
}

/* NON_MATCHING: scptCmdCameraSetLookAt - pass 1: typed local camera vectors change stack layout. */
s32 scptCmdCameraSetLookAt(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    f32 position[3],target[3];
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cursor++;
        position[0]=scptAnarize(&cursor); position[1]=scptAnarize(&cursor); position[2]=scptAnarize(&cursor);
        target[0]=scptAnarize(&cursor); target[1]=scptAnarize(&cursor); target[2]=scptAnarize(&cursor);
        record->cursor=cursor; copyVector(lbl_8030CEA0.cameraPosition,position);
        vecCalcPitchYawBetweenPoints(target,position,lbl_8030CEA0.cameraAngles);
    }
    return (flags&8)!=0;
}

/* NON_MATCHING: scptCmdCameraSetPose - Native signed angle casts restored; vector and register scheduling differ. */
s32 scptCmdCameraSetPose(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    f32 pose[6];
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cursor++;
        pose[0]=scptAnarize(&cursor); pose[1]=scptAnarize(&cursor); pose[2]=scptAnarize(&cursor);
        pose[3]=scptAnarize(&cursor); pose[4]=scptAnarize(&cursor); pose[5]=scptAnarize(&cursor);
        record->cursor=cursor; copyVector(lbl_8030CEA0.cameraPosition,pose);
        lbl_8030CEA0.cameraAngles[0]=(s32)((f32)(182.04445f*pose[3]));
        lbl_8030CEA0.cameraAngles[1]=(s32)((f32)(182.04445f*pose[4]));
        lbl_8030CEA0.cameraAngles[2]=(s32)((f32)(182.04445f*pose[5]));
    }
    return (flags&8)!=0;
}

/* NON_MATCHING: scptCmdFovBlend - pass 1: actual integer-plus-float callee ABI and guarded duration decoder replace m2c's incorrect floating signature. */
s16 scptCmdFovBlend(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    f32 fieldOfView;
    s32 duration;
    if (flags&1) {
        cursor=record->cursor+1; fieldOfView=scptAnarize(&cursor); duration=scriptInteger(&cursor);
        record->cursor=cursor; if (duration==0) duration=1;
        if (fieldOfView==3.4028235e38f) fieldOfView=60.0f;
        cameraStartFovZoom(duration,fieldOfView);
    }
    return (s16)((flags>>3)&1);
}

/* NON_MATCHING: scptCmdCameraSetFov - pass 1: actual integer-plus-float callee ABI replaces m2c's invented subnormal argument. */
s16 scptCmdCameraSetFov(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    f32 fieldOfView;
    if (flags&1) {
        cursor=record->cursor+1; fieldOfView=scptAnarize(&cursor); record->cursor=cursor;
        if (fieldOfView==3.4028235e38f) fieldOfView=60.0f;
        cameraStartFovZoom(1,fieldOfView);
    }
    return (s16)((flags>>3)&1);
}

static void rotationInitialize(scptHandlerRecord *record,s32 duration,const s32 *end)
{
    scptCameraRotationWork *work;
    s32 i;
    lbl_8030CEA0.cameraActive=1; work=memCallocField(1,0x1C); work->duration=duration;
    /* [V] Both callers take this path only for duration>1. Numerators are
     * signed 16-bit wrapped differences, so divw cannot divide by zero or
     * overflow INT_MIN/-1. */
    for (i=0;i<3;i++) work->step[i]=(s16)((u32)end[i]-(u32)lbl_8030CEA0.cameraAngles[i])/duration;
    work->end[0]=end[0]; work->end[1]=end[1]; work->end[2]=end[2]; record->allocatedWork=work;
}

static s32 rotationUpdate(u16 flags,scptHandlerRecord *record,s32 snap)
{
    scptCameraRotationWork *work;
    s16 previous;
    s32 i,complete;
    if (flags&2) {
        work=record->allocatedWork;
        for (i=0;i<3;i++) lbl_8030CEA0.cameraAngles[i]=(s32)((u32)lbl_8030CEA0.cameraAngles[i]+(u32)work->step[i]);
        previous=record->frameOrRetryCount; record->frameOrRetryCount=(s16)((u16)previous+1U);
        complete=(snap?record->frameOrRetryCount:previous)==work->duration;
        if (complete) {
            if (snap) {
                lbl_8030CEA0.cameraAngles[0]=work->end[0]; lbl_8030CEA0.cameraAngles[1]=work->end[1];
                lbl_8030CEA0.cameraAngles[2]=work->end[2];
            }
            lbl_8030CEA0.cameraActive=0; return 0;
        }
    }
    if (flags&8) lbl_8030CEA0.cameraActive=0;
    return 1;
}

/* NON_MATCHING: scptCameraLookAtSmooth - pass 1: typed rotation work, proven signed-halfword division and wrapped additions change loops/registers. */
s32 scptCameraLookAtSmooth(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    f32 target[3];
    s32 end[3],duration;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cursor++;
        target[0]=scptAnarize(&cursor); target[1]=scptAnarize(&cursor); target[2]=scptAnarize(&cursor);
        duration=scriptInteger(&cursor); record->cursor=cursor;
        vecCalcPitchYawBetweenPoints(target,lbl_8030CEA0.cameraPosition,end);
        if (duration<=1) {
            lbl_8030CEA0.cameraAngles[0]=end[0]; lbl_8030CEA0.cameraAngles[1]=end[1]; lbl_8030CEA0.cameraAngles[2]=end[2];
            return 0;
        }
        rotationInitialize(record,duration,end);
    }
    return rotationUpdate(flags,record,1);
}

/* NON_MATCHING: scptCmdSetSelector - pass 1: guarded selector decoding changes fctiwz control flow. */
s32 scptCmdSetSelector(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    if (flags&1) {
        cursor=record->cursor+1; lbl_8030CEA0.selector=scriptInteger(&cursor); record->cursor=cursor;
    }
    return (flags&8)!=0;
}

/* NON_MATCHING: scptCmdTrackUp - pass 1: typed camera movement and explicit unsigned frame conversion change control-flow/register layout. */
s32 scptCmdTrackUp(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptCameraDollyWork *work;
    u32 duration,frame;
    f32 distance,vector[3],fraction;
    if (flags&1) {
        cursor=record->cursor+1; distance=scptAnarize(&cursor); duration=(u32)scriptInteger(&cursor);
        if (duration==0 || duration==1) return 0;
        lbl_8030CEA0.cameraActive=1; work=memCallocField(1,0x44);
        if (!work) debugPrintf(lbl_802D5088);
        record->allocatedWork=work; work->status=0; work->frame=0; work->duration=duration; work->distance=distance;
        copyVector(work->start,lbl_8030CEA0.cameraPosition); record->cursor=cursor;
    }
    if (flags&2) {
        work=record->allocatedWork; lbl_802F7528[2]=work->distance;
        rotateVectorXYZ(lbl_802F7528,vector,lbl_8030CEA0.cameraAngles[0],lbl_8030CEA0.cameraAngles[1],lbl_8030CEA0.cameraAngles[2]);
        frame=work->frame; fraction=(f32)((f32)frame/(f32)work->duration);
        lbl_8030CEA0.cameraPosition[0]=-(vector[0]*fraction-work->start[0]);
        lbl_8030CEA0.cameraPosition[1]=-(vector[1]*fraction-work->start[1]);
        lbl_8030CEA0.cameraPosition[2]=-(vector[2]*fraction-work->start[2]);
        work->frame=frame+1U;
        if (frame==work->duration) { lbl_8030CEA0.cameraActive=0; return 0; }
    }
    if (flags&8) lbl_8030CEA0.cameraActive=0;
    return 1;
}

/* NON_MATCHING: scptCmdCameraRotateTo - Native signed angle casts restored; rotation work and register scheduling differ. */
s32 scptCmdCameraRotateTo(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 end[3],duration;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cursor++;
        end[0]=(s32)((f32)(182.04445f*scptAnarize(&cursor)));
        end[1]=(s32)((f32)(182.04445f*scptAnarize(&cursor)));
        end[2]=(s32)((f32)(182.04445f*scptAnarize(&cursor)));
        duration=scriptInteger(&cursor); record->cursor=cursor;
        if (duration<=1) {
            lbl_8030CEA0.cameraAngles[0]=end[0]; lbl_8030CEA0.cameraAngles[1]=end[1]; lbl_8030CEA0.cameraAngles[2]=end[2];
            return 0;
        }
        rotationInitialize(record,duration,end);
    }
    return rotationUpdate(flags,record,0);
}

/* NON_MATCHING: scptCmdCameraRestoreSavedState - pass 1: guarded mode decoding and explicit unsigned countdown change conversion/register allocation. */
s16 scptCmdCameraRestoreSavedState(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 transition;
    s8 previousMode;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cursor++;
        transition=scriptInteger(&cursor); record->cursor=cursor;
        previousMode=cameraGetActiveMode(); cameraRequestSavedState(); cameraSetInstantTransition(transition==0);
        if (previousMode==2) { record->eventType=2; record->continueScript=0; return 1; }
    }
    if (flags&2) {
        record->eventType--;
        if (record->eventType==0) { lbl_80310B3C[0x22]&=~2U; record->eventType=0; return 0; }
        return 1;
    }
    return (s16)((flags>>3)&1);
}

/* NON_MATCHING: scptCmdCameraSetGridView - pass 1: guarded word decoding before signed-byte narrowing changes call registers. */
s16 scptCmdCameraSetGridView(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s8 view;
    s32 transition;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cursor++;
        view=(s8)scriptInteger(&cursor); transition=scriptInteger(&cursor); record->cursor=cursor;
        cameraBeginModeRequest(13); cameraSetGridView(view); cameraSetInstantTransition(transition==0);
    }
    return (s16)((flags>>3)&1);
}

static s16 cameraPositionCommand(u16 flags,scptHandlerRecord *record,s32 absolutePosition,s32 resetPitch)
{
    scptHandlerWord *cursor;
    f32 x,y,z;
    s32 transition;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cursor++;
        x=scptAnarize(&cursor); y=scptAnarize(&cursor); z=scptAnarize(&cursor);
        transition=scriptInteger(&cursor); record->cursor=cursor; cameraBeginModeRequest(1);
        if (x!=3.4028235e38f) {
            if (absolutePosition) cameraSetPosition(x,y,z); else cameraSetDisplacement(x,y,z);
        }
        if (resetPitch) cameraSetPitchAdjustmentDisabled(0);
        cameraSetInstantTransition(transition==0);
    }
    return (s16)((flags>>3)&1);
}

/* NON_MATCHING: scptCmdCameraDisplacementResetPitch - pass 1: shared typed camera command and guarded integer decoding change registers. */
s16 scptCmdCameraDisplacementResetPitch(u16 flags,scptHandlerRecord *record)
{ return cameraPositionCommand(flags,record,0,1); }

static s16 cameraParameters(u16 flags,scptHandlerRecord *record,s8 cameraMode,s32 absolutePosition)
{
    scptHandlerWord *cursor;
    f32 x,y,z,height,distance,pitch;
    s32 transition;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cursor++;
        x=scptAnarize(&cursor); y=scptAnarize(&cursor); z=scptAnarize(&cursor);
        height=scptAnarize(&cursor); distance=scptAnarize(&cursor); pitch=scptAnarize(&cursor);
        transition=scriptInteger(&cursor); record->cursor=cursor; cameraBeginModeRequest(cameraMode);
        if (x!=3.4028235e38f) {
            if (absolutePosition) cameraSetPosition(x,y,z); else cameraSetDisplacement(x,y,z);
        }
        if (height==3.4028235e38f) height=14.0f;
        cameraSetTargetOffset(0.0f,height,0.0f);
        if (distance==3.4028235e38f) distance=40.0f;
        cameraSetDistanceLimit(distance);
        if (pitch==3.4028235e38f) pitch=348.0f;
        cameraSetPitch((s32)(pitch)); cameraSetInstantTransition(transition==0);
    }
    return (s16)((flags>>3)&1);
}

/* NON_MATCHING: scptCmdCameraMode11Displacement - pass 1: shared typed camera parameters and bounded angle conversion change registers. */
s16 scptCmdCameraMode11Displacement(u16 flags,scptHandlerRecord *record)
{ return cameraParameters(flags,record,11,0); }

/* NON_MATCHING: scptCmdCameraFrameActor - pass 1: typed camera arguments and guarded angle words retain decoding from the opcode cursor but change registers. */
s32 scptCmdCameraFrameActor(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    f32 framingValues[7];
    u16 actorId,transition;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); actorId=(u16)scriptInteger(&cursor);
        framingValues[0]=scptAnarize(&cursor); framingValues[1]=scptAnarize(&cursor); framingValues[2]=scptAnarize(&cursor);
        framingValues[3]=scptAnarize(&cursor); framingValues[4]=scptAnarize(&cursor); framingValues[5]=scptAnarize(&cursor); framingValues[6]=scptAnarize(&cursor);
        transition=(u16)scriptInteger(&cursor); cameraBeginModeRequest(10); cameraSetFramingActor(actorId,framingValues[0],framingValues[1]);
        cameraSetTargetOffset(framingValues[2],framingValues[3],framingValues[4]);
        cameraSetAngles((s32)((f32)(182.04445f*framingValues[5])),(s32)((f32)(182.04445f*framingValues[6])),0);
        cameraSetInstantTransition(transition==0); record->cursor=cursor;
    }
    return (flags&8)!=0;
}

/* NON_MATCHING: fn_80205E48 - pass 1: guarded halfword decoding retains the opcode cursor operand but changes conversion code. */
s32 fn_80205E48(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    u16 transition;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); transition=(u16)scriptInteger(&cursor);
        cameraBeginModeRequest(9); cameraSetInstantTransition(transition==0); record->cursor=cursor;
    }
    return (flags&8)!=0;
}

/* NON_MATCHING: scptCmdCameraOrbitAngles - pass 1: typed camera parameters and guarded angle words retain decoding from the opcode cursor but change registers. */
s32 scptCmdCameraOrbitAngles(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    f32 height,distance,pitch,yaw;
    s32 transition;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath();
        height=scptAnarize(&cursor); if (height==3.4028235e38f) height=14.0f;
        distance=scptAnarize(&cursor); if (distance==3.4028235e38f) distance=200.0f;
        pitch=scptAnarize(&cursor); if (pitch==3.4028235e38f) pitch=337.5f;
        yaw=scptAnarize(&cursor); if (yaw==3.4028235e38f) yaw=337.5f;
        transition=scriptInteger(&cursor); cameraBeginModeRequest(8); cameraSetOrbitDistance(distance); cameraSetTargetOffset(0.0f,height,0.0f);
        cameraSetAngles((s32)((f32)(182.04445f*pitch)),(s32)((f32)(182.04445f*yaw)),0);
        cameraSetInstantTransition(transition==0); record->cursor=cursor;
    }
    return (flags&8)!=0;
}

/* NON_MATCHING: scptCmdCameraPlayObjectMotions - pass 1: guarded identifier/percentage decoding changes conversion scheduling. */
s32 scptCmdCameraPlayObjectMotions(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    u16 objectId;
    s32 speedPercent;
    f32 speed;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cursor++;
        objectId=(u16)scriptInteger(&cursor); speedPercent=scriptInteger(&cursor);
        if (speedPercent==0x7FFFFFFF) speedPercent=100;
        record->cursor=cursor; cameraBeginModeRequest(7); speed=(f32)((f32)speedPercent/100.0f);
        cameraSetPositionMotion(objectId,0,speed); cameraSetTargetMotion(objectId,1,speed);
    }
    return (flags&8)!=0;
}

/* NON_MATCHING: scptCmdCameraChaseDisplacement - pass 1: shared typed camera parameters and bounded angle conversion change registers. */
s16 scptCmdCameraChaseDisplacement(u16 flags,scptHandlerRecord *record)
{ return cameraParameters(flags,record,1,0); }
/* NON_MATCHING: scptCmdCameraChasePosition - pass 1: shared typed camera parameters and bounded angle conversion change registers. */
s16 scptCmdCameraChasePosition(u16 flags,scptHandlerRecord *record)
{ return cameraParameters(flags,record,1,1); }

/* NON_MATCHING: scptCmdCameraTargetOrbit - pass 1: typed parameter locals and guarded word conversions change conversion/register allocation. */
s16 scptCmdCameraTargetOrbit(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    f32 orbitValues[8],yawSelector,innerRadius,outerRadius;
    s32 transition;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cursor++;
        orbitValues[0]=scptAnarize(&cursor); orbitValues[1]=scptAnarize(&cursor); orbitValues[2]=scptAnarize(&cursor);
        orbitValues[3]=scptAnarize(&cursor); orbitValues[4]=scptAnarize(&cursor); orbitValues[5]=scptAnarize(&cursor);
        orbitValues[6]=scptAnarize(&cursor); orbitValues[7]=scptAnarize(&cursor);
        yawSelector=(f32)scriptInteger(&cursor); innerRadius=scptAnarize(&cursor); outerRadius=scptAnarize(&cursor);
        transition=scriptInteger(&cursor); record->cursor=cursor; cameraBeginModeRequest(6);
        if (orbitValues[0]!=3.4028235e38f) cameraSetTargetPosition(orbitValues[0],orbitValues[1],orbitValues[2]);
        if (orbitValues[3]!=3.4028235e38f) cameraSetTargetOffset(orbitValues[3],orbitValues[4],orbitValues[5]);
        cameraSetOrbitDistance(orbitValues[6]); cameraSetAngles((s32)(orbitValues[7]),0,0);
        if (yawSelector==0.0f) cameraSetYawOffset(0); if (yawSelector==1.0f) cameraSetYawOffset(0x8000);
        if (innerRadius!=3.4028235e38f) cameraSetInnerFollowRadius(innerRadius); if (outerRadius!=3.4028235e38f) cameraSetOuterFollowRadius(outerRadius);
        cameraSetInstantTransition(transition==0);
    }
    return (s16)((flags>>3)&1);
}

/* NON_MATCHING: scptCmdCameraPositionTargetOffset - pass 1: typed camera vector locals and guarded mode decoder change registers. */
s16 scptCmdCameraPositionTargetOffset(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    f32 positionX,positionY,positionZ,offsetX,offsetY,offsetZ;
    s32 transition;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cursor++;
        positionX=scptAnarize(&cursor); positionY=scptAnarize(&cursor); positionZ=scptAnarize(&cursor);
        offsetX=scptAnarize(&cursor); offsetY=scptAnarize(&cursor); offsetZ=scptAnarize(&cursor);
        transition=scriptInteger(&cursor); record->cursor=cursor; cameraBeginModeRequest(5);
        if (positionX!=3.4028235e38f) cameraSetPosition(positionX,positionY,positionZ);
        if (offsetX!=3.4028235e38f) cameraSetTargetOffset(offsetX,offsetY,offsetZ);
        cameraSetInstantTransition(transition==0);
    }
    return (s16)((flags>>3)&1);
}

/* NON_MATCHING: scptCmdCameraCollisionSearch - pass 1: typed camera locals and guarded mode/halfword decoding retain interleaved setter calls but change registers. */
s16 scptCmdCameraCollisionSearch(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    f32 displacementX,displacementY,displacementZ,offsetX,offsetY,offsetZ,horizontalSearchRange,verticalSearchRange;
    s32 transition;
    s16 searchSteps;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cameraBeginModeRequest(4); cursor++;
        displacementX=scptAnarize(&cursor); displacementY=scptAnarize(&cursor); displacementZ=scptAnarize(&cursor); cameraSetDisplacement(displacementX,displacementY,displacementZ);
        offsetX=scptAnarize(&cursor); offsetY=scptAnarize(&cursor); offsetZ=scptAnarize(&cursor); cameraSetTargetOffset(offsetX,offsetY,offsetZ);
        horizontalSearchRange=scptAnarize(&cursor); verticalSearchRange=scptAnarize(&cursor); cameraSetCollisionSearchDistances(horizontalSearchRange,verticalSearchRange);
        transition=scriptInteger(&cursor); searchSteps=(s16)scriptInteger(&cursor); cameraSetCollisionSearchSteps(searchSteps);
        record->cursor=cursor;
        if (displacementX!=3.4028235e38f) cameraSetDisplacement(displacementX,displacementY,displacementZ);
        cameraSetInstantTransition(transition==0);
    }
    return (s16)((flags>>3)&1);
}

/* NON_MATCHING: scptCmdCameraDeferredFollow - Original eight evaluator stores restored; deferred camera registers and branches differ. */
s16 scptCmdCameraDeferredFollow(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptDeferredCameraWork *work;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cursor++;
        work=memCallocField(1,0x24);
        work->values[0]=scptAnarize(&cursor);
        work->values[1]=scptAnarize(&cursor);
        work->values[2]=scptAnarize(&cursor);
        work->values[3]=scptAnarize(&cursor);
        work->values[4]=scptAnarize(&cursor);
        work->values[5]=scptAnarize(&cursor);
        work->values[6]=scptAnarize(&cursor);
        work->values[7]=scptAnarize(&cursor);
        work->mode=scriptInteger(&cursor); record->allocatedWork=work; record->cursor=cursor;
        record->eventType=2; record->continueScript=0; return 1;
    }
    if (flags&2) {
        record->eventType--;
        if (record->eventType==0) {
            work=record->allocatedWork; record->eventType=0; cameraBeginModeRequest(3);
            if (work->values[0]!=3.4028235e38f) cameraSetDisplacement(work->values[0],work->values[1],work->values[2]);
            if (work->values[3]!=3.4028235e38f) cameraSetTargetOffset(work->values[3],work->values[4],work->values[5]);
            if (work->values[6]!=3.4028235e38f) cameraSetInnerFollowRadius(work->values[6]);
            if (work->values[7]!=3.4028235e38f) cameraSetOuterFollowRadius(work->values[7]);
            cameraSetInstantTransition(work->mode==0); return 0;
        }
        return 1;
    }
    return (s16)((flags>>3)&1);
}

/* NON_MATCHING: scptCmdCameraTrackActor - pass 1: guarded halfword arguments and typed camera setter sequence change registers. */
s16 scptCmdCameraTrackActor(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    u16 actorId,transition;
    f32 height;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); cursor++; lbl_80310B3C[0x22]|=2;
        actorId=(u16)scriptInteger(&cursor); height=scptAnarize(&cursor); transition=(u16)scriptInteger(&cursor);
        record->cursor=cursor; cameraBeginModeRequest(2); cameraSetTrackedActor(actorId,height); cameraSetInstantTransition(transition==0);
    }
    return (s16)((flags>>3)&1);
}

/* NON_MATCHING: scptCmdCameraDisplacement - pass 1: shared typed camera command and guarded mode decoding change registers. */
s16 scptCmdCameraDisplacement(u16 flags,scptHandlerRecord *record)
{ return cameraPositionCommand(flags,record,0,0); }
/* NON_MATCHING: scptCmdCameraPosition - pass 1: shared typed camera command and guarded mode decoding change registers. */
s16 scptCmdCameraPosition(u16 flags,scptHandlerRecord *record)
{ return cameraPositionCommand(flags,record,1,0); }

/* NON_MATCHING: scptCmdCameraCaptureGamePose - pass 1: typed camera vector copy changes load/store scheduling. */
s32 scptCmdCameraCaptureGamePose(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    if (flags&1) {
        cursor=record->cursor; scptFreeCameraPath(); record->cursor=cursor+1;
        copyVector(lbl_8030CEA0.cameraPosition,lbl_80311970.storedPosition);
        lbl_8030CEA0.cameraAngles[0]=lbl_80311970.angles[0];
        lbl_8030CEA0.cameraAngles[1]=lbl_80311970.angles[1];
        lbl_8030CEA0.cameraAngles[2]=lbl_80311970.angles[2]; cameraBeginModeRequest(0);
    }
    return (flags&8)!=0;
}

s32 scptCmdCameraCancelCommands(s32 flags,scptHandlerRecord *record)
{
    if (flags&1) { record->cursor++; scptTskDestructCameraCommands(); scptFreeCameraPath(); lbl_8030CEA0.cameraActive=0; }
    return 0;
}

s32 scptCmdCameraKeepState(s32 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    if (flags&1) { cursor=record->cursor; cameraPreserveStateOnInit(); record->cursor=cursor+1; }
    return 0;
}

/* NON_MATCHING: scptCmdMapChange - pass 1: typed relative-address helper changes address/register scheduling. */
s32 scptCmdMapChange(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    const char *name;
    if (flags&1) { cursor=record->cursor+1; name=scriptRelative(&cursor); mapRequestWarpSavingPlayerPose(name); record->cursor=cursor; }
    return (flags&8)!=0;
}

/* NON_MATCHING: scptCmdMapChangeReset - pass 1: typed relative-address helper changes address/register scheduling. */
s32 scptCmdMapChangeReset(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    const char *name;
    if (flags&1) {
        cursor=record->cursor+1; name=scriptRelative(&cursor); mapRequestWarpSavingPlayerPose(name); record->cursor=cursor;
        scptSetSystemVar15(0x9C40); lbl_80347474=1;
    }
    return (flags&8)!=0;
}

/* NON_MATCHING: scptCmdSkyMapWarp - pass 1: typed float argument locals change stack/register allocation. */
s32 scptCmdSkyMapWarp(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    f32 x,y,z;
    if (flags&1) {
        cursor=record->cursor+1; x=scptAnarize(&cursor); y=scptAnarize(&cursor); z=scptAnarize(&cursor);
        record->cursor=cursor; mapRequestSkyMapWarpAtPosition(x,y,z);
    }
    return (flags&8)!=0;
}

/* NON_MATCHING: scptCmdCancelActorMoveCommands - pass 1: typed list loop and guarded halfword decoding change registers. */
s32 scptCmdCancelActorMoveCommands(s32 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 count,i;
    if (flags&1) {
        cursor=record->cursor+1; count=cursor++->integer;
        for (i=0;i<count;i=(s32)((u32)i+1U)) scptTskDestructByIdAndTag((u16)scriptInteger(&cursor),5);
        record->cursor=cursor;
    }
    return 0;
}

/* NON_MATCHING: scptCmdStopActorMotion - pass 1: typed actor list and guarded halfword decoding change loop/register allocation. */
s32 scptCmdStopActorMotion(s32 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorWork *actor;
    s32 count,i;
    u16 id;
    if (flags&1) {
        cursor=record->cursor+1; count=cursor++->integer;
        for (i=0;i<count;i=(s32)((u32)i+1U)) {
            id=(u16)scriptInteger(&cursor); scptTskDestructByIdAndTag(id,2); actor=taskGetWorkById(id);
            if (scptTskHasControlledActor(actor)==1) scptTskGetControlledActor(actor)->motionSpeed=0.0f;
        }
        record->cursor=cursor;
    }
    return 0;
}

/* NON_MATCHING: scptBroadcastCl - Initialized five-word template restored; stack and register allocation differ. */
#pragma dont_inline on
void scptBroadcastCl(u32 opcode,s32 value)
{
    scptHandlerRecord record;
    u32 i;
    for (i=0;i<256;i++) {
        if (lbl_8030CEA0.actors[i].present) {
            scptActorListTemplate script = lbl_802D4D68;
            record.cursor=script.words; script.words[0].bits=opcode; script.words[1].bits=(u32)value+0x08000000U;
            script.words[3].bits=i+0x08000000U; record.allocatedWork=0; record.opcode=opcode;
            if ((s16)scptCl(1,&record)==1) {
                record.active=1; record.frameOrRetryCount=0; record.requestAccepted=0; scptAddActiveCommandRecord(&record);
            }
        }
    }
}
#pragma dont_inline reset

/* NON_MATCHING: scptCl - Original broadcast call retained out of line; decode and retry registers differ. */
s32 scptCl(s32 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    u32 opcode,count,i;
    s32 value;
    if (flags&1) {
        cursor=record->cursor; opcode=cursor++->bits; value=scriptInteger(&cursor); count=cursor++->bits;
        if (count==0x10000) { scptBroadcastCl(opcode,value); return 0; }
        for (i=0;i<count;i++) {
            work=memCallocField(1,0x44); if (!work) debugPrintf(lbl_802D50A0,i);
            record->allocatedWork=work; work->status=0; work->id=(u16)scriptInteger(&cursor); work->args[0].integer=value;
            scptRegisterCommandWorkEvent(record,6,work->id,15,lbl_8030CEA0.requestSerial,work);
            record->active=1; record->frameOrRetryCount=0; scptAddActiveCommandRecord(record);
        }
        record->cursor=cursor; return 0;
    }
    return commandPoll((u16)(flags&~8),record,lbl_802D50B8);
}

extern s16 scptFindEnteredActorSlot(s32);
extern scptActorRequestWork *scptAllocateActorRemovalCommand(scptHandlerRecord *,u32),*tolObjSendEnter(scptHandlerRecord *,u32);
extern void fldPlayerRequestModelSwap(s32),fldPlayerRequestPlacement(s32,f32,f32,f32,f32),fldPlayerRequestPosePlacement(s32,f32,f32,f32,f32,f32,f32);
extern s32 fldPlayerGetStateCategory(void);
extern u32 strlen(const char *);
extern const scptActorListTemplate lbl_802D4D54,lbl_802D4D40;
extern const char lbl_802D50D8[],lbl_802D50FC[],lbl_802D5124[],lbl_802D5138[];
extern const char lbl_802D5158[],lbl_802D5170[],lbl_802D5190[],lbl_802D51A8[];
extern const char lbl_802D51C8[],lbl_802D51E0[],lbl_802D5200[],lbl_802D5220[];
extern const char lbl_802D5248[],lbl_802D5260[],lbl_802D5280[],lbl_802D52A0[],lbl_802D52C4[];
extern const char lbl_802D52E8[],lbl_802D5308[],lbl_802D532C[],lbl_802D5348[],lbl_802D536C[],lbl_802D5384[];
extern const char lbl_802D53A4[],lbl_802D53BC[],lbl_802D53DC[],lbl_802D53F4[];
extern const char lbl_802D5414[],lbl_802D542C[],lbl_802D544C[],lbl_802D5468[];
extern const char lbl_802D548C[],lbl_802D54A8[],lbl_802D54CC[],lbl_802D54E4[],lbl_802D5504[],lbl_802D5520[],lbl_802D5544[];
extern const char lbl_802D5584[],lbl_802D55A0[],lbl_802D5628[];

static void retryCommand(scptHandlerRecord *record,const char *diagnostic)
{
    record->requestAccepted=scptEventTryAddRecord(record->eventType,record->eventTargetId,record->eventOrder,record->eventPayload);
    record->frameOrRetryCount=(s16)((u32)record->frameOrRetryCount+1U);
    if (record->frameOrRetryCount==5) debugPrintf(diagnostic);
}

static void removeActor(u16 id)
{
    s16 index=scptFindEnteredActorSlot(id);
    if (index!=-1) lbl_8030CEA0.actors[index].present=0;
    else debugPrintf(lbl_802D50FC,id);
}

/* NON_MATCHING: scptRet - pass 1: typed actor cleanup and guarded word decoding change retry/register layout. */
s32 scptRet(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    u32 id,i;
    if (flags&1) {
        cursor=record->cursor+1; id=(u32)scriptInteger(&cursor); record->cursor=cursor;
        if (id==0x10000) {
            for (i=0;i<256;i++) if (lbl_8030CEA0.actors[i].present) scptStartActorRelease(lbl_8030CEA0.actors[i].actorId);
            return 0;
        }
        scptAllocateActorRemovalCommand(record,id);
    }
    if (flags&2) {
        work=record->allocatedWork;
        if (!record->requestAccepted) {
            record->requestAccepted=scptEventTryAddRecord(record->eventType,record->eventTargetId,record->eventOrder,record->eventPayload);
            record->frameOrRetryCount=(s16)((u32)record->frameOrRetryCount+1U);
            if (record->frameOrRetryCount==5) debugPrintf(lbl_802D50D8,work->id);
        } else if (work->status==2) { removeActor(work->id); return 0; }
    }
    if (flags&8) { work=record->allocatedWork; removeActor(work->id); }
    return 1;
}

/* NON_MATCHING: scptCmdPlayerModelSwap - pass 1: guarded integer conversion changes evaluation registers. */
s32 scptCmdPlayerModelSwap(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 actorId;
    if (flags&1) { cursor=record->cursor+1; actorId=scriptInteger(&cursor); record->cursor=cursor; fldPlayerRequestModelSwap(actorId); }
    return (flags&8)!=0;
}

static scptActorRequestWork *allocateCommand(scptHandlerRecord *record,const char *diagnostic)
{
    scptActorRequestWork *work=memCallocField(1,0x44);
    if (!work) debugPrintf(diagnostic);
    record->allocatedWork=work;
    return work;
}

static void dispatchCommand(scptHandlerRecord *record,scptActorRequestWork *work,u32 subtype)
{
    work->status=0;
    scptRegisterCommandWorkEvent(record,6,work->id,subtype,lbl_8030CEA0.requestSerial,work);
}

/* NON_MATCHING: scptCmdNecM - pass 1: typed request and guarded halfword decoding change allocation/register scheduling. */
s32 scptCmdNecM(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    u16 actorId,secondaryId;
    f32 x,y,z;
    if (flags&1) {
        cursor=record->cursor+1; actorId=(u16)scriptInteger(&cursor); secondaryId=(u16)scriptInteger(&cursor);
        x=scptAnarize(&cursor); y=scptAnarize(&cursor); z=scptAnarize(&cursor); record->cursor=cursor;
        work=allocateCommand(record,lbl_802D5124); work->status=0; work->id=actorId; work->secondary=secondaryId;
        work->args[0].number=x; work->args[1].number=y; work->args[2].number=z;
        scptRegisterCommandWorkEvent(record,6,actorId,27,lbl_8030CEA0.requestSerial,work);
    }
    return commandPoll(flags&~8,record,lbl_802D5138);
}

/* NON_MATCHING: scptNecA - pass 1: typed request helpers and guarded halfword conversion change registers. */
s32 scptNecA(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    if (flags&1) {
        cursor=record->cursor+1; work=allocateCommand(record,lbl_802D5158);
        work->id=(u16)scriptInteger(&cursor); work->args[0].number=scptAnarize(&cursor);
        record->cursor=cursor; dispatchCommand(record,work,8);
    }
    return commandPoll(flags&~8,record,lbl_802D5170);
}

static s32 sixFloatCommand(u16 flags,scptHandlerRecord *record,u32 subtype,const char *allocation,const char *retry)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    if (flags&1) {
        cursor=record->cursor+1; work=allocateCommand(record,allocation); work->id=(u16)scriptInteger(&cursor);
        work->args[0].number=scptAnarize(&cursor);
        work->args[1].number=scptAnarize(&cursor);
        work->args[2].number=scptAnarize(&cursor);
        work->args[3].number=scptAnarize(&cursor);
        work->args[4].number=scptAnarize(&cursor);
        work->args[5].number=scptAnarize(&cursor);
        work->args[6].integer=scriptInteger(&cursor); record->cursor=cursor; dispatchCommand(record,work,subtype);
    }
    return commandPoll(flags&~8,record,retry);
}

/* NON_MATCHING: scptPutP - Original six evaluator stores restored; request and retry registers differ. */
s32 scptPutP(u16 flags,scptHandlerRecord *record)
{ return sixFloatCommand(flags,record,5,lbl_802D5190,lbl_802D51A8); }
/* NON_MATCHING: scptPutA - Original six evaluator stores restored; request and retry registers differ. */
s32 scptPutA(u16 flags,scptHandlerRecord *record)
{ return sixFloatCommand(flags,record,4,lbl_802D51C8,lbl_802D51E0); }

static s32 integerCommand(u16 flags,scptHandlerRecord *record,u32 subtype,const char *allocation,const char *retry)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    if (flags&1) {
        cursor=record->cursor+1; work=allocateCommand(record,allocation); work->id=(u16)scriptInteger(&cursor);
        work->args[0].integer=scriptInteger(&cursor); record->cursor=cursor; dispatchCommand(record,work,subtype);
    }
    return commandPoll(flags&~8,record,retry);
}

/* NON_MATCHING: scptNormalFace - pass 1: typed request helper and guarded integer conversion change registers. */
s32 scptNormalFace(u16 flags,scptHandlerRecord *record)
{ return integerCommand(flags,record,45,lbl_802D5200,lbl_802D5220); }
/* NON_MATCHING: scptFace - pass 1: typed request helper and guarded integer conversion change registers. */
s32 scptFace(u16 flags,scptHandlerRecord *record)
{ return integerCommand(flags,record,3,lbl_802D5248,lbl_802D5260); }

/* NON_MATCHING: scptLetsTalk - pass 1: typed request helpers and guarded halfword conversion change registers. */
s32 scptLetsTalk(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    if (flags&1) {
        cursor=record->cursor; work=allocateCommand(record,lbl_802D5280); cursor++;
        work->id=(u16)scriptInteger(&cursor); dispatchCommand(record,work,17); record->cursor=cursor;
    }
    return commandPoll(flags&~8,record,lbl_802D52A0);
}

/* NON_MATCHING: scptEnter - pass 1: typed completion index and guarded integer argument change retry registers. */
s32 scptEnter(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    u32 id;
    if (flags&1) {
        cursor=record->cursor+1; id=(u32)scriptInteger(&cursor); record->cursor=cursor;
        if (!tolObjSendEnter(record,id)) return 0;
    }
    if (flags&2) {
        work=record->allocatedWork;
        if (!record->requestAccepted) {
            record->requestAccepted=scptEventTryAddRecord(record->eventType,record->eventTargetId,record->eventOrder,record->eventPayload);
            record->frameOrRetryCount=(s16)((u32)record->frameOrRetryCount+1U);
            if (record->frameOrRetryCount==5) debugPrintf(lbl_802D52C4,work->id);
        } else if (work->status==2) { lbl_8030CEA0.actors[work->args[0].bits].present=2; return 0; }
    }
    return (flags&8)==0;
}

/* NON_MATCHING: scptChangeParts - pass 1: typed request helpers and guarded argument decoding change registers. */
s32 scptChangeParts(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    if (flags&1) {
        cursor=record->cursor+1; work=allocateCommand(record,lbl_802D52E8); work->id=(u16)scriptInteger(&cursor);
        work->args[0].integer=scriptInteger(&cursor); work->args[1].integer=scriptInteger(&cursor);
        record->cursor=cursor; dispatchCommand(record,work,14);
    }
    return commandPoll(flags&~8,record,lbl_802D5308);
}

static s32 decodedIntegerCommand(u16 flags,scptHandlerRecord *record,u32 subtype,const char *allocation,const char *retry)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    u16 id;
    s32 value;
    if (flags&1) {
        cursor=record->cursor+1; id=(u16)scriptInteger(&cursor); value=scriptInteger(&cursor);
        work=allocateCommand(record,allocation); work->status=0; work->id=id; work->args[0].integer=value;
        scptRegisterCommandWorkEvent(record,6,id,subtype,lbl_8030CEA0.requestSerial,work); record->cursor=cursor;
    }
    return commandPoll(flags&~8,record,retry);
}

/* NON_MATCHING: scptCmdTextChange - pass 1: typed decoded request helper and guarded conversion change registers. */
s32 scptCmdTextChange(u16 flags,scptHandlerRecord *record)
{ return decodedIntegerCommand(flags,record,16,lbl_802D532C,lbl_802D5348); }
/* NON_MATCHING: scptCmdCWait - pass 1: typed decoded request helper and guarded conversion change registers. */
s32 scptCmdCWait(u16 flags,scptHandlerRecord *record)
{ return decodedIntegerCommand(flags,record,28,lbl_802D536C,lbl_802D5384); }

s32 scptClF(s32,scptHandlerRecord *),scptFin(s32,scptHandlerRecord *);

/* NON_MATCHING: scptBroadcastClF - Initialized five-word template restored; stack and register allocation differ. */
#pragma dont_inline on
void scptBroadcastClF(s32 opcode,s32 value)
{
    scptHandlerRecord record;
    u32 i;
    for (i=0;i<256;i++) if (lbl_8030CEA0.actors[i].present) {
        scptActorListTemplate script = lbl_802D4D54;
        record.cursor=script.words; script.words[0].bits=opcode; script.words[1].bits=(u32)value+0x08000000U;
        script.words[3].bits=i+0x08000000U; record.allocatedWork=0; record.opcode=opcode;
        if ((s16)scptClF(1,&record)==1) { record.active=1; record.frameOrRetryCount=0; record.requestAccepted=0; scptAddActiveCommandRecord(&record); }
    }
}
#pragma dont_inline reset

/* NON_MATCHING: scptClF - Original list path and out-of-line broadcast call restored; decode and retry registers differ. */
s32 scptClF(s32 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    u32 opcode,count,i;
    s32 value;
    if (flags&1) {
        cursor=record->cursor; opcode=cursor++->bits; value=scriptInteger(&cursor); count=cursor++->bits;
        if (count==0x10000) { scptBroadcastClF((s32)opcode,value); return 0; }
        for (i=0;i<count;i++) {
            work=memCallocField(1,0x44); if (!work) debugPrintf(lbl_802D53A4,i);
            record->allocatedWork=work; work->status=0; work->id=(u16)scriptInteger(&cursor); work->args[0].integer=value;
            scptRegisterCommandWorkEvent(record,6,work->id,30,lbl_8030CEA0.requestSerial,work);
            record->active=1; record->frameOrRetryCount=0; scptAddActiveCommandRecord(record);
        }
        record->cursor=cursor; return 0;
    }
    return commandPoll((u16)(flags&~8),record,lbl_802D53BC);
}
/* NON_MATCHING: scptBroadcastFin - Initialized five-word template restored; stack and register allocation differ. */
#pragma dont_inline on
void scptBroadcastFin(s32 opcode,s32 value)
{
    scptHandlerRecord record;
    u32 i;
    for (i=0;i<256;i++) if (lbl_8030CEA0.actors[i].present) {
        scptActorListTemplate script = lbl_802D4D40;
        record.cursor=script.words; script.words[0].bits=opcode; script.words[1].bits=(u32)value+0x08000000U;
        script.words[3].bits=i+0x08000000U; record.allocatedWork=0; record.opcode=opcode;
        if ((s16)scptFin(1,&record)==1) { record.active=1; record.frameOrRetryCount=0; record.requestAccepted=0; scptAddActiveCommandRecord(&record); }
    }
}
#pragma dont_inline reset
/* NON_MATCHING: scptFin - Original list path and out-of-line broadcast call restored; decode and retry registers differ. */
s32 scptFin(s32 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    u32 opcode,count,i;
    s32 value;
    if (flags&1) {
        cursor=record->cursor; opcode=cursor++->bits; value=scriptInteger(&cursor); count=cursor++->bits;
        if (count==0x10000) { scptBroadcastFin((s32)opcode,value); return 0; }
        for (i=0;i<count;i++) {
            work=memCallocField(1,0x44); if (!work) debugPrintf(lbl_802D53DC,i);
            record->allocatedWork=work; work->status=0; work->id=(u16)scriptInteger(&cursor); work->args[0].integer=value;
            scptRegisterCommandWorkEvent(record,6,work->id,29,lbl_8030CEA0.requestSerial,work);
            record->active=1; record->frameOrRetryCount=0; scptAddActiveCommandRecord(record);
        }
        record->cursor=cursor; return 0;
    }
    if (flags&2) {
        work=record->allocatedWork;
        if (!record->requestAccepted) retryCommand(record,lbl_802D53F4);
        if (work->status==2) return 0;
    }
    return 1;
}

/* NON_MATCHING: scptCmdProll - pass 1: typed sparse request arguments and guarded integers change registers. */
s32 scptCmdProll(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    if (flags&1) {
        cursor=record->cursor+1; work=allocateCommand(record,lbl_802D5414); work->id=(u16)scriptInteger(&cursor);
        work->args[0].integer=scriptInteger(&cursor); work->args[1].number=scptAnarize(&cursor);
        work->args[2].number=scptAnarize(&cursor); work->args[3].number=scptAnarize(&cursor);
        work->args[7].integer=scriptInteger(&cursor); work->args[8].integer=scriptInteger(&cursor); record->cursor=cursor;
        if (work->args[7].integer==0x7FFFFFFF) work->args[7].integer=0;
        if (work->args[0].integer==0x7FFFFFFF) work->args[0].integer=0;
        dispatchCommand(record,work,34);
    }
    return commandPoll(flags&~8,record,lbl_802D542C);
}

/* NON_MATCHING: scptMapDefMO - pass 1: typed sparse request and guarded halfword/word decoding change registers. */
s32 scptMapDefMO(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    if (flags&1) {
        cursor=record->cursor; work=allocateCommand(record,lbl_802D544C); cursor++;
        work->id=(u16)scriptInteger(&cursor); work->args[0].integer=scriptInteger(&cursor);
        work->args[2].number=scptAnarize(&cursor); dispatchCommand(record,work,42); record->cursor=cursor;
    }
    return commandPoll(flags&~8,record,lbl_802D5468);
}

/* NON_MATCHING: scptCmdPartsScale - pass 1: typed request and guarded narrowing/default handling change registers. */
s32 scptCmdPartsScale(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    if (flags&1) {
        cursor=record->cursor+1; work=allocateCommand(record,lbl_802D548C); work->id=(u16)scriptInteger(&cursor);
        work->secondary=(u16)scriptInteger(&cursor); work->args[0].number=scptAnarize(&cursor);
        work->args[1].number=scptAnarize(&cursor); work->args[2].number=scptAnarize(&cursor);
        work->args[3].integer=scriptInteger(&cursor); record->cursor=cursor;
        if (work->args[3].integer==0x7FFFFFFF) work->args[3].integer=1;
        dispatchCommand(record,work,41);
    }
    return commandPoll(flags&~8,record,lbl_802D54A8);
}

/* NON_MATCHING: scptCmdScale - pass 1: typed request and guarded narrowing/default handling change registers. */
s32 scptCmdScale(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    if (flags&1) {
        cursor=record->cursor+1; work=allocateCommand(record,lbl_802D54CC); work->id=(u16)scriptInteger(&cursor);
        work->args[0].number=scptAnarize(&cursor); work->args[1].number=scptAnarize(&cursor);
        work->args[2].number=scptAnarize(&cursor); work->args[3].integer=scriptInteger(&cursor); record->cursor=cursor;
        if (work->args[3].integer==0x7FFFFFFF) work->args[3].integer=1;
        dispatchCommand(record,work,35);
    }
    return commandPoll(flags&~8,record,lbl_802D54E4);
}

/* NON_MATCHING: scptCmdReSetShadow - pass 1: typed request helpers and guarded halfword conversion change registers. */
s32 scptCmdReSetShadow(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    if (flags&1) {
        cursor=record->cursor+1; work=allocateCommand(record,lbl_802D5504); work->id=(u16)scriptInteger(&cursor);
        record->cursor=cursor; dispatchCommand(record,work,44);
    }
    return commandPoll(flags&~8,record,lbl_802D5520);
}

/* NON_MATCHING: scptCmdSetShadow - pass 1: typed request helpers and guarded halfword conversion change registers. */
s32 scptCmdSetShadow(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptActorRequestWork *work;
    if (flags&1) {
        cursor=record->cursor+1; work=allocateCommand(record,lbl_802D54CC); work->id=(u16)scriptInteger(&cursor);
        work->args[0].number=scptAnarize(&cursor); record->cursor=cursor; dispatchCommand(record,work,43);
    }
    return commandPoll(flags&~8,record,lbl_802D5544);
}

/* NON_MATCHING: scptCmdPlayerPlace - pass 1: guarded integer argument and typed float locals change register/stack layout. */
s32 scptCmdPlayerPlace(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 groundObjectId;
    f32 x,y,z,yaw;
    if (flags&1) {
        cursor=record->cursor+1; groundObjectId=scriptInteger(&cursor); x=scptAnarize(&cursor); y=scptAnarize(&cursor);
        z=scptAnarize(&cursor); yaw=scptAnarize(&cursor); fldPlayerRequestPlacement(groundObjectId,x,y,z,yaw); record->cursor=cursor;
    }
    return (flags&8)!=0;
}

/* NON_MATCHING: scptCmdPlayerPlacePose - pass 1: guarded integer argument and typed float locals change register/stack layout. */
s32 scptCmdPlayerPlacePose(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    s32 groundObjectId;
    f32 x,y,z,pitch,yaw,roll;
    if (flags&1) {
        cursor=record->cursor+1; groundObjectId=scriptInteger(&cursor); x=scptAnarize(&cursor); y=scptAnarize(&cursor);
        z=scptAnarize(&cursor); pitch=scptAnarize(&cursor); yaw=scptAnarize(&cursor); roll=scptAnarize(&cursor);
        fldPlayerRequestPosePlacement(groundObjectId,x,y,z,pitch,yaw,roll); record->cursor=cursor;
    }
    return (flags&8)!=0;
}

/* NON_MATCHING: scptCmdSelectorFromPlayerState - pass 1: typed selector assignment changes conditional register allocation. */
s16 scptCmdSelectorFromPlayerState(u16 flags,scptHandlerRecord *record)
{
    s32 stateCategory;
    if (flags&1) { record->cursor++; stateCategory=fldPlayerGetStateCategory(); lbl_8030CEA0.selector=stateCategory!=-1?stateCategory:0; }
    return (s16)((flags>>3)&1);
}

static const char *poolDiagnostic(u32 offset)
{ return (const char *)((u32)&lbl_802D4D40+offset); }

static char *scriptText(scptHandlerWord *relative,u32 diagnostic)
{
    scptHandlerWord *text=(scptHandlerWord *)((u32)relative+(relative->bits&~3U));
    if (text->bits==9) {
        text++;
        while (text->bits!=0x1D) text++;
        text++;
    } else debugPrintf(poolDiagnostic(diagnostic));
    return (char *)text;
}

static void textSuffix(char *text)
{
    char *end=text+strlen(text);
    end[-2]=0x5C; end[-1]=0x63;
}

static s32 textPoll(u16 flags,scptHandlerRecord *record,const char *diagnostic,s32 hasValue)
{
    u32 *status;
    if (flags&2) {
        status=record->allocatedWork;
        if (!record->requestAccepted) retryCommand(record,diagnostic);
        else if (*status==2) {
            lbl_8030CEA0.messageActive=0;
            if (hasValue) lbl_8030CEA0.choiceResult=((scptChoiceRequestWork *)status)->value;
            return 0;
        }
    }
    if (flags&8) { lbl_8030CEA0.messageActive=0; return 0; }
    return 1;
}

/* NON_MATCHING: scptCmdSelect - pass 1: typed relative text/request helpers and guarded integers change loop/register layout. */
s32 scptCmdSelect(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor,*relative;
    scptChoiceRequestWork *work;
    s32 value,secondary;
    char *text;
    if (flags&1) {
        cursor=record->cursor+1; value=scriptInteger(&cursor); relative=cursor++; secondary=scriptInteger(&cursor);
        record->cursor=cursor;
#ifdef PORT_GUEST
        if (port_naval_scene()) { lbl_8030CEA0.choiceResult=0; return 0; } /* a match has no dialogues */
#endif
        text=scriptText(relative,0x828); lbl_8030CEA0.messageActive=1;
        work=memCallocField(1,0x10); if (!work) debugPrintf(poolDiagnostic(0x844));
        record->allocatedWork=work; work->status=0; work->value=value; work->secondary=secondary;
        if (secondary!=0x7FFFFFFF) textSuffix(text);
        work->text=text; scptRegisterCommandPayloadEvent(record,5,0,1,lbl_8030CEA0.requestSerial,work);
    }
    return textPoll(flags,record,poolDiagnostic(0x860),1);
}

/* NON_MATCHING: scptCmdSelect1 - pass 1: typed relative text/request helpers and guarded integer conversion change registers. */
s32 scptCmdSelect1(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptChoiceRequestWork *work;
    const char *text;
    s32 value;
    if (flags&1) {
        cursor=record->cursor+1; value=scriptInteger(&cursor); text=scriptRelative(&cursor); record->cursor=cursor;
        lbl_8030CEA0.messageActive=1; work=memCallocField(1,0x10); if (!work) debugPrintf(lbl_802D5584);
        record->allocatedWork=work; work->status=0; work->value=value; work->text=text;
        scptRegisterCommandPayloadEvent(record,5,0,1,lbl_8030CEA0.requestSerial,work);
    }
    return textPoll(flags,record,lbl_802D55A0,1);
}

/* [V] The complete reference is li r3,0; blr. */
s32 scptCmdStall(void) { return 0; }

/* NON_MATCHING: scptCmdPrintMessage - pass 1: typed relative text/request helpers and guarded integer conversion change registers. */
s32 scptCmdPrintMessage(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor,*relative;
    scptTextRequestWork *work;
    char *text;
    s32 secondary;
    if (flags&1) {
        cursor=record->cursor+1; relative=cursor++; secondary=scriptInteger(&cursor); record->cursor=cursor;
#ifdef PORT_GUEST
        if (port_naval_scene()) return 0; /* a match has no dialogues */
#endif
        text=scriptText(relative,0x884); lbl_8030CEA0.messageActive=1; work=memCallocField(1,0xC);
        if (!work) debugPrintf(poolDiagnostic(0x8A0));
        record->allocatedWork=work; work->status=0; work->secondary=secondary;
        if (secondary!=0x7FFFFFFF) textSuffix(text);
        work->text=text; scptRegisterCommandPayloadEvent(record,5,0,0,lbl_8030CEA0.requestSerial,work);
    }
    return textPoll(flags,record,poolDiagnostic(0x8C0),0);
}

/* NON_MATCHING: scptCmdPrint - pass 1: typed relative text/request helpers change address/register scheduling. */
s32 scptCmdPrint(u16 flags,scptHandlerRecord *record)
{
    scptHandlerWord *cursor;
    scptTextRequestWork *work;
    const char *text;
    if (flags&1) {
        cursor=record->cursor+1; text=scriptRelative(&cursor); record->cursor=cursor; lbl_8030CEA0.messageActive=1;
        work=memCallocField(1,0xC); if (!work) debugPrintf(lbl_802D5628);
        record->allocatedWork=work; work->status=0; work->text=text; scptRegisterCommandPayloadEvent(record,5,0,0,lbl_8030CEA0.requestSerial,work);
    }
    return textPoll(flags,record,lbl_802D55A0,0);
}
