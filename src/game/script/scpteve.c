#include "game/script/scpteve.h"
#include "game/memory.h"
#include "game/system/game_state.h"

/* [V] The reference's interpolation uses separate single-precision multiply
 * and add instructions, including at 8020ACA8-8020ACC4. */
#pragma fp_contract off
#pragma dont_inline on

/* [V] The assigned pools contain dialogue, names and encoded script content.
 * They remain references under the repository's no-game-content rule.
 * Consequently this complete C implementation still requires assembly fallback. */
extern const char lbl_802D5648[], lbl_802D5940[];
extern const char lbl_802D5DA0[], lbl_802D5E14[], lbl_802D5E80[];
extern const char lbl_802D5EC8[], lbl_802D5F14[], lbl_802D5F90[];
extern const char lbl_802D5FDC[], lbl_802D6030[], lbl_802D60A8[];
extern const char lbl_802D6124[], lbl_802D6180[], lbl_802D6218[];
extern const char lbl_802D6320[], lbl_802D6364[], lbl_802D64B8[];
extern const char lbl_802D64D8[], lbl_802D64F4[], lbl_802D6514[];
extern const char lbl_802D6530[], lbl_802D6550[], lbl_802D656C[];
extern const char lbl_802D6590[], lbl_802D65B0[], lbl_802D65D8[];
extern const char lbl_802D65F0[], lbl_802D6658[];
extern u8 lbl_802F7538[], lbl_802F7848[];
extern u8 lbl_8030CEA0[], lbl_80310A1C[];
extern u8 lbl_80311970[], lbl_80311AC0[], lbl_80311A00[];
extern u32 lbl_80310B3C[];
extern u8 *lbl_80311A60[];
extern s32 lbl_8034757C;
extern void *lbl_80347450;
extern const u32 effBurstParticleCount;
extern const u8 lbl_802ED258[], lbl_802EE040[], lbl_802C8E54[];

u16 scptDiscoveryPausedTaskIds[10] = {0x171F, 0x1720, 0x1721, 0x1716, 0x1717,
                       0x1718, 0x1719, 0x1722, 0x171E, 0};
const char *scptProgressMessageFormats[11] = {
    lbl_802D5DA0, lbl_802D5E14, lbl_802D5E80, lbl_802D5EC8,
    lbl_802D5F14, lbl_802D5F90, lbl_802D5FDC, lbl_802D6030,
    lbl_802D60A8, lbl_802D6124, lbl_802D6180
};
/* [V] MWCC places tentative definitions in reverse declaration order. */
char scptMessageTextBuffer[0x188];
char scptAwardMessageBuffer[0x90];
struct {
    f32 depth;
    s16 x, y;
    f32 alpha, brightness;
} scptDiscoveryPanelDrawParams;
const char *scptDiscoveryCountMessageFormat[2] = {lbl_802D6218, 0};
scptMessageWork *scptTitleMessageWork;
s32 scptTitleSystemVariableIndex;

#define SDATA2 __declspec(section ".sdata2")
SDATA2 const f32 scptEventDefaultOperand[1] = {3.4028234663852886e38f};
SDATA2 const f32 scptPanelStartX[1] = {640.0f};
SDATA2 const f32 scptEventZero[1] = {0.0f};
SDATA2 const f32 scptPanelAlphaStep[1] = {0.05f};
SDATA2 const f32 scptEventOne[1] = {1.0f};
SDATA2 const f32 scptPanelSlideFactor[1] = {0.2f};
SDATA2 const char scptProgressIntegerFormat[4] = "%d";
SDATA2 const f32 scptProgressPercentScale[1] = {100.0f};
SDATA2 const f32 scptTreasureFlagCount[2] = {119.0f, 0.0f};

SDATA2 const char scptAwardQuantityFormat[4] = "%s";
SDATA2 const char scptAwardGoldQuantityFormat[8] = "%s gold";
SDATA2 const f32 scptAwardMotionBlend[1] = {5.0f};
SDATA2 const f32 scptAwardAngleToDegrees[1] = {0.0054931640625f};
SDATA2 const f32 scptActorDegreesToAngle[1] = {182.04444885253906f};
SDATA2 const f32 scptDiscoveryPanelDepth[1] = {-1.5f};
SDATA2 const f32 scptDiscoveryNameX[1] = {330.0f};
SDATA2 const f32 scptDiscoveryCaptionX[1] = {295.0f};
SDATA2 const f32 scptDiscoveryImageX[1] = {20.0f};
SDATA2 const f32 scptDiscoveryImageWidth[1] = {256.0f};
SDATA2 const f32 scptDiscoveryPanelTargetX[1] = {16.0f};
SDATA2 const f32 scptPanelAlphaTolerance[1] = {0.005f};
SDATA2 const f32 scptPanelSlideTolerance[1] = {0.001f};
SDATA2 const f32 scptTitleListX[2] = {182.0f, 0.0f};

SDATA2 const f32 scptCameraDegreesToAngle[1] = {182.04444885253906f};
SDATA2 const f32 scptActorRatePercentScale[1] = {100.0f};

extern f32 scptAnarize(scptEventWord **);
extern void debugPrintf(const char *, ...);
extern u32 strlen(const char *);
extern char *strcpy(char *, const char *);
extern s32 sprintf(char *, const char *, ...);
extern s32 scptEventTryAddRecord(u32, u32, u32, void *);
extern void scptRegisterCommandPayloadEvent(scptEventRecord *, u32, u32, u32, s16, void *);
extern void scptRegisterCommandWorkEvent(scptEventRecord *, u32, u32, u32, s16, void *);
extern s32 scptAddActiveCommandRecord(scptEventRecord *);
extern scptEventWork *scptAllocateActorRemovalCommand(scptEventRecord *, u16);
extern scptEventWork *tolObjSendEnter(scptEventRecord *, u16);
extern s32 scptIsCommandRunning(u32);
extern void *mldLookupTaskById(u32);
extern void *taskGetWorkById(u16);
extern void *scptTskGetControlledActor(void *);
extern void scptCmdEndActorControl(void *, s32);
extern void scptLoadTitleListResources(void);
extern void scptReleaseTitleListResources(void);
extern void scptDrawTitleListFrame(f32, f32);
extern void mapSetMinimapMarker(f32 *, s32 *);
extern void mapSelectMinimap(s32);
extern void shipSetupById(s32);
extern void shipCrewRecruit(s32);
extern void sonarSetUiMode(s32);
extern void fldFlightHudSetExtraPanelMode(s32);
extern void fldFlightHudSetCompassMode(s32);
extern void fldFlightHudSetAltitudeMode(s32);
extern void sndSetSeqVolumeFade(s32, s8, s16);
extern s8 inventoryGetItemCount(s16);
extern const char *itemGetName(s16);
extern void inventoryAddItem(s16);
extern s16 scptFindEnteredActorSlot(s32);
extern s8 playerCalcRank(void);
extern void colliderUpdateWorldShapes(void *);
extern void mapSetGroundObjectIds(s32, s32);
extern f32 scptDrawDiscoveryPanelFrame(void *);
extern u8 *textQueueString(s32, s32, const void *);
extern void drawTextureRect(s32, s32, s32, s32, s32, s32, f32, f32);
extern u32 sndPlaySequence(s32, s32, s32, s32);
extern void cameraBeginModeRequest(s32);
extern void cameraSetGridView(s32);
extern void cameraSetInstantTransition(s32);
extern void scptBroadcastCl(u32,s32);
extern void mapRequestModelFile(const char *);
extern void mapUnloadModelFile(const char *);
extern s32 mapIsModelFileLoaded(const char *);
extern void scptLoadDiscoveryPanelResources(void);
extern void scptReleaseDiscoveryPanelResources(void);
extern s32 sndIsHandleActive(u32);
extern s32 fldShipTestColliderOverlap(void *);
extern void scptResolveWaypointGroundHeights(u32, scptPathWaypoint *, void *);
extern void *curveCreateFromSpeedWaypoints(u32, scptPathWaypoint *, f32 *);

/* [V] Byte-offset accesses preserve the observed views of shared state. */
#define S32(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define U32(p, o) (*(u32 *)((u8 *)(p) + (o)))
#define S16(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U16(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define F32(p, o) (*(f32 *)((u8 *)(p) + (o)))
#define PTR(p, o) (*(void **)((u8 *)(p) + (o)))
#define BYTE(p, o) (*((u8 *)(p) + (o)))
#define SCPT_INT(v, p) \
    if (scptEventDefaultOperand[0] == (p)->floatValue) { (p)++; (v) = 0x7FFFFFFF; } \
    else { (v) = (s32)scptAnarize(&(p)); }
#define SCPT_START(r, op) \
    (r).opcode = (op); (r).active = 1; (r).cursor = 0; (r).retryCount = 0; \
    scptAddActiveCommandRecord(&(r))
#define SCPT_MASK(i) (lbl_80310B3C[(u32)(i) >> 5] & (1U << ((u32)(i) & 31)))
#define SCPT_BIT(i) ((s32)(((0U - SCPT_MASK(i)) | SCPT_MASK(i)) >> 31))
#define SCPT_SET(i) (lbl_80310B3C[(u32)(i) >> 5] |= 1U << ((u32)(i) & 31))
#define SCPT_PUSH(r) \
    S16(lbl_8030CEA0, 0x187A)++; \
    PTR(lbl_8030CEA0, 0x187C + S16(lbl_8030CEA0, 0x187A) * 4) = (r)->cursor

/* [V] The preparation is inline in every factory. A null registry result skips
 * preparation, but does not prevent the later allocation and launch. */
#define SCPT_PREPARE(id, r) do { \
    void *actor; void *entry; \
    if ((u16)(id) == 0xFFFF) { actor = lbl_80347450; } \
    else { entry = mldLookupTaskById(id); if (entry == 0) break; actor = PTR(entry, 0x24); } \
    if (actor != 0 && PTR(PTR(actor, 0x1D8), 8) == 0) { \
        if (tolObjSendEnter(&(r), (u16)(id)) != 0) { SCPT_START(r, 0x1A); } \
    } \
} while (0)

/* NON_MATCHING: scptCmdMessageWithTitleList - Cached pool/state pointers, interpolation temporaries and contraction probes leave register and scheduling differences; the original indeterminate initialization value is retained. */
s32 scptCmdMessageWithTitleList(u16 flags, scptEventRecord *record)
{
    scptTitleListWork *work;
    scptEventWord *cursor;
    char *messageText;
    s32 titlePriority;
    s32 uninitializedMessageOption;
    const char *diagnosticPool = lbl_802D5648;
    s32 *systemVariables = (s32 *)(lbl_8030CEA0 + 0x1544);
    if (flags & 1) {
        work = memCallocField(1, 0x1C);
        cursor = record->cursor + 1;
        SCPT_INT(titlePriority, cursor);
        systemVariables[scptTitleSystemVariableIndex] = titlePriority;
        messageText = (char *)cursor;
        cursor++;
        record->cursor = cursor;
        messageText += U32(messageText, 0) & ~3;
        if (U32(messageText, 0) == 9) {
            messageText += 4;
            while (U32(messageText, 0) != 0x1D) messageText += 4;
            messageText += 4;
        } else { debugPrintf(diagnosticPool + 0xCBC); }
        U32(lbl_8030CEA0, 0x15C8) = 1;
        if (work == 0) debugPrintf(diagnosticPool + 0xCD8);
        scptTitleMessageWork = fn_801E1C7C(0xC);
        scptTitleMessageWork->status = 0;
        /* [V] r26 is read before any definition on this initialization path.
         * Preserve the indeterminate titlePriority rather than substituting an operand. */
        scptTitleMessageWork->unk4 = uninitializedMessageOption;
        if (uninitializedMessageOption != 0x7FFFFFFF) {
            char *textEnd = messageText + strlen(messageText);
            textEnd[-2] = '\\';
            textEnd[-1] = 'c';
        }
        scptTitleMessageWork->text = messageText;
        work->xOffset = scptPanelStartX[0];
        work->alpha = scptEventZero[0];
        work->phase = 0;
        work->priorityThreshold = S16(lbl_802F7538, 0x20);
        work->nextTitleIndex = 0;
        work->rankTitleQueued = 0;
        work->rankTitlePriority = systemVariables[scptTitleSystemVariableIndex];
        work->displayedCount = 0;
        work->message = scptTitleMessageWork;
        record->allocatedWork = work;
        scptLoadTitleListResources();
    }
    if (flags & 2) {
        work = record->allocatedWork;
        switch (work->phase) {
        case 0: work->phase++;
        case 1:
            work->xOffset = work->xOffset + scptPanelSlideFactor[0] * -work->xOffset;
            work->alpha += scptPanelAlphaStep[0] * (scptEventOne[0] + work->alpha);
            if (work->alpha >= scptEventOne[0]) work->alpha = scptEventOne[0];
            if (work->xOffset <= scptEventOne[0]) {
                work->phase++;
                scptRegisterCommandPayloadEvent(record, 5, 0, 0, S16(lbl_8030CEA0, 8), work->message);
            }
            scptDrawTitleListFrame(work->xOffset, scptEventOne[0]);
            scptDrawUnlockedTitleList(work);
            break;
        case 2:
            scptDrawTitleListFrame(scptEventZero[0], scptEventOne[0]);
            scptDrawUnlockedTitleList(work);
            break;
        }
        if (record->requestAccepted == 0) {
            record->requestAccepted = scptEventTryAddRecord(record->eventType, record->eventTargetId, record->eventOrder, (void *)record->eventPayloadWord);
            record->retryCount++;
            if (record->retryCount == 5) debugPrintf(diagnosticPool + 0xCF4);
        } else if (work->message->status == 2) {
            U32(lbl_8030CEA0, 0x15C8) = 0;
            scptReleaseTitleListResources();
            memFree(scptTitleMessageWork);
            return 0;
        }
    }
    if (flags & 8) { U32(lbl_8030CEA0, 0x15C8) = 0; return 0; }
    return 1;
}

s32 scptCmdDiscoveryCountMessage(u16 flags, scptEventRecord *record)
{
    scptMessageWork *work;
    char *text;
    if (flags & 1) {
        record->cursor++;
        text = scptFormatProgressMessage(100);
        U32(lbl_8030CEA0, 0x15C8) = 1;
        work = memCallocField(1, 0xC);
        if (work == 0) debugPrintf(lbl_802D6320);
        record->allocatedWork = work;
        work->status = 0;
        work->text = text;
        scptRegisterCommandPayloadEvent(record, 5, 0, 0, S16(lbl_8030CEA0, 8), work);
    }
    if (flags & 2) {
        work = record->allocatedWork;
        if (record->requestAccepted == 0) {
            record->requestAccepted = scptEventTryAddRecord(record->eventType, record->eventTargetId, record->eventOrder, (void *)record->eventPayloadWord);
            record->retryCount++;
            if (record->retryCount == 5) debugPrintf(lbl_802D6364);
        } else if ((u32)work->status == 2) {
            U32(lbl_8030CEA0, 0x15C8) = 0;
            if (work->text != 0) { memFreeField(work->text); work->text = 0; }
            return 0;
        }
    }
    if (flags & 8) { U32(lbl_8030CEA0, 0x15C8) = 0; return 0; }
    return 1;
}

/* NON_MATCHING: scptFormatProgressMessage - Expanded switch cases, explicit bit normalization and inline/pool probes leave switch, buffer-register and constant-relocation differences; all selectors and the uninitialized default result were reviewed. */
char *scptFormatProgressMessage(s32 index)
{
    char firstNumber[17], secondNumber[17], thirdNumber[17];
    char *result = memCallocField(1, 150);
    s32 openedTreasureCount, i;
    switch (index) {
    case 0:
        sprintf(firstNumber, scptProgressIntegerFormat, S16(((u8 *)&gameState), 0x344));
        sprintf(result, scptProgressMessageFormats[0], firstNumber); break;
    case 1:
        sprintf(firstNumber, scptProgressIntegerFormat, S16(((u8 *)&gameState), 0x344));
        sprintf(result, scptProgressMessageFormats[1], firstNumber); break;
    case 10:
        sprintf(firstNumber, scptProgressIntegerFormat, S16(((u8 *)&gameState), 0x344));
        sprintf(result, scptProgressMessageFormats[10], firstNumber); break;
    case 2:
        sprintf(firstNumber, scptProgressIntegerFormat, U32(((u8 *)&gameState), 0x350));
        sprintf(result, scptProgressMessageFormats[2], firstNumber); break;
    case 3:
        sprintf(firstNumber, scptProgressIntegerFormat, S16(((u8 *)&gameState), 0x346));
        sprintf(result, scptProgressMessageFormats[3], firstNumber); break;
    case 4:
        sprintf(firstNumber, scptProgressIntegerFormat, S16(((u8 *)&gameState), 0x346));
        sprintf(result, scptProgressMessageFormats[4], firstNumber); break;
    case 5:
        sprintf(firstNumber, scptProgressIntegerFormat, BYTE(((u8 *)&gameState), 0xC));
        sprintf(secondNumber, scptProgressIntegerFormat, BYTE(((u8 *)&gameState), 0x68));
        sprintf(thirdNumber, scptProgressIntegerFormat, BYTE(((u8 *)&gameState), 0xC4));
        sprintf(result, scptProgressMessageFormats[5], firstNumber, secondNumber, thirdNumber); break;
    case 6:
        sprintf(firstNumber, scptProgressIntegerFormat, BYTE(((u8 *)&gameState), 0x120));
        sprintf(secondNumber, scptProgressIntegerFormat, BYTE(((u8 *)&gameState), 0x17C));
        sprintf(thirdNumber, scptProgressIntegerFormat, BYTE(((u8 *)&gameState), 0x1D8));
        sprintf(result, scptProgressMessageFormats[6], firstNumber, secondNumber, thirdNumber); break;
    case 7:
        openedTreasureCount = 0;
        for (i = 0; i < 119; i++) if (SCPT_BIT(i + 0x800) == 1) openedTreasureCount++;
        sprintf(firstNumber, scptProgressIntegerFormat, (u32)(scptProgressPercentScale[0] * ((f32)openedTreasureCount / scptTreasureFlagCount[0])));
        sprintf(result, scptProgressMessageFormats[7], firstNumber); break;
    case 8:
        openedTreasureCount = 0;
        for (i = 0; i < 119; i++) if (SCPT_BIT(i + 0x800) == 1) openedTreasureCount++;
        sprintf(firstNumber, scptProgressIntegerFormat, (u32)(scptProgressPercentScale[0] * ((f32)openedTreasureCount / scptTreasureFlagCount[0])));
        sprintf(result, scptProgressMessageFormats[8], firstNumber); break;
    case 9:
        sprintf(firstNumber, scptProgressIntegerFormat, U32(lbl_8030CEA0, 0x17A0));
        sprintf(secondNumber, scptProgressIntegerFormat, U32(lbl_8030CEA0, 0x17A4));
        sprintf(result, scptProgressMessageFormats[9], firstNumber, secondNumber); break;
    case 100:
        sprintf(firstNumber, scptProgressIntegerFormat, (s8)BYTE(lbl_80310A1C, 0x33));
        sprintf(result, scptDiscoveryCountMessageFormat[0], firstNumber); break;
    }
    return result;
}

s32 scptCmdProgressMessage(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    scptMessageWork *work;
    s32 value;
    char *text;
    if (flags & 1) {
        cursor = record->cursor + 1;
        SCPT_INT(value, cursor);
        record->cursor = cursor;
        text = scptFormatProgressMessage(value);
        U32(lbl_8030CEA0, 0x15C8) = 1;
        work = memCallocField(1, 0xC);
        if (work == 0) debugPrintf(lbl_802D6320);
        record->allocatedWork = work;
        work->status = 0;
        work->text = text;
        scptRegisterCommandPayloadEvent(record, 5, 0, 0, S16(lbl_8030CEA0, 8), work);
    }
    if (flags & 2) {
        work = record->allocatedWork;
        if (record->requestAccepted == 0) {
            record->requestAccepted = scptEventTryAddRecord(record->eventType, record->eventTargetId, record->eventOrder, (void *)record->eventPayloadWord);
            record->retryCount++;
            if (record->retryCount == 5) debugPrintf(lbl_802D6364);
        } else if ((u32)work->status == 2) {
            U32(lbl_8030CEA0, 0x15C8) = 0;
            if (work->text != 0) { memFreeField(work->text); work->text = 0; }
            return 0;
        }
    }
    if (flags & 8) { U32(lbl_8030CEA0, 0x15C8) = 0; return 0; }
    return 1;
}

s32 scptCmdSetMinimapMarker(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    f32 position[3];
    s32 color[3];
    s32 value;
    if (flags & 1) {
        cursor = record->cursor + 1;
        position[0] = scptAnarize(&cursor);
        position[1] = scptAnarize(&cursor);
        position[2] = scptAnarize(&cursor);
        SCPT_INT(value, cursor); color[0] = value;
        SCPT_INT(value, cursor); color[1] = value;
        SCPT_INT(value, cursor); color[2] = value;
        record->cursor = cursor;
        if (color[0] == 0x7FFFFFFF) color[0] = 255;
        if (color[1] == 0x7FFFFFFF) color[1] = 0;
        if (color[2] == 0x7FFFFFFF) color[2] = 0;
        mapSetMinimapMarker(position, color);
    }
    if (flags & 8) return 1;
    return 0;
}

s32 scptCmdMinimapSelect(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    s32 value;
    if (flags & 1) {
        cursor = record->cursor + 1; SCPT_INT(value, cursor);
        record->cursor = cursor; mapSelectMinimap(value);
    }
    if (flags & 8) return 1;
    return 0;
}
s32 scptCmdShipSetType(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    s32 value;
    if (flags & 1) {
        cursor = record->cursor + 1; SCPT_INT(value, cursor);
        record->cursor = cursor; shipSetupById(value);
    }
    if (flags & 8) return 1;
    return 0;
}
s32 scptCmdCrewJoin(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    s32 value;
    if (flags & 1) {
        cursor = record->cursor + 1; SCPT_INT(value, cursor);
        record->cursor = cursor; shipCrewRecruit(value);
    }
    if (flags & 8) return 1;
    return 0;
}
s32 scptCmdSonarUiMode(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    s32 value;
    if (flags & 1) {
        cursor = record->cursor + 1; SCPT_INT(value, cursor);
        record->cursor = cursor;
        switch (value) {
        case 0: sonarSetUiMode(1); break;
        case 1: sonarSetUiMode(2); break;
        case 2: sonarSetUiMode(3); break;
        case 3: sonarSetUiMode(4); break;
        case 4: sonarSetUiMode(5); break;
        }
    }
    return (s16)((flags >> 3) & 1);
}
s32 scptCmdHideFlightHudExtra(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    u32 value;
    if (flags & 1) {
        cursor = record->cursor + 1; SCPT_INT(value, cursor);
        record->cursor = cursor;
        if (value == 0) fldFlightHudSetExtraPanelMode(8); else fldFlightHudSetExtraPanelMode(5);
    }
    return (s16)((flags >> 3) & 1);
}
s32 scptCmdShowFlightHudExtra(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    u32 value;
    if (flags & 1) {
        cursor = record->cursor + 1; SCPT_INT(value, cursor);
        record->cursor = cursor;
        if (value == 0) fldFlightHudSetExtraPanelMode(7); else fldFlightHudSetExtraPanelMode(4);
    }
    return (s16)((flags >> 3) & 1);
}
s32 scptCmdHideFlightHud(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    u32 value;
    if (flags & 1) {
        cursor = record->cursor + 1; SCPT_INT(value, cursor);
        record->cursor = cursor;
        if (value == 0) { fldFlightHudSetCompassMode(8); fldFlightHudSetAltitudeMode(8); }
        else { fldFlightHudSetCompassMode(3); fldFlightHudSetAltitudeMode(1); }
    }
    return (s16)((flags >> 3) & 1);
}
s32 scptCmdShowFlightHud(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    u32 value;
    if (flags & 1) {
        cursor = record->cursor + 1; SCPT_INT(value, cursor);
        record->cursor = cursor;
        if (value == 0) { fldFlightHudSetCompassMode(7); fldFlightHudSetAltitudeMode(7); }
        else { fldFlightHudSetAltitudeMode(0); fldFlightHudSetCompassMode(2); }
    }
    return (s16)((flags >> 3) & 1);
}
/* NON_MATCHING: scptCmdSequenceVolumeFade - Scalar operand, register-declaration and lifetime probes leave argument and record registers different; all three sentinel paths and signed byte/halfword casts are preserved. */
s32 scptCmdSequenceVolumeFade(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    s32 sequenceId, volume, fadeFrames;
    if (flags & 1) {
        cursor = record->cursor + 1;
        SCPT_INT(sequenceId, cursor); SCPT_INT(volume, cursor); SCPT_INT(fadeFrames, cursor);
        record->cursor = cursor;
        sndSetSeqVolumeFade(sequenceId, (s8)volume, (s16)fadeFrames);
    }
    if (flags & 8) return 1;
    return 0;
}

/* [V] These macros reproduce the repeated award presentation branches. */
#define SCPT_AWARD_TEXT(item, text, offset) \
    if ((item) < 0x200) { \
        const char *name = itemGetName((s16)(item)); \
        sprintf(scptAwardMessageBuffer, lbl_802D5648 + (offset), name, (text)); \
    } else { sprintf(scptAwardMessageBuffer, lbl_802D5648 + (offset) + \
        ((offset) == 0xD40 ? 0x38 : (offset) == 0xDA8 ? 0x20 : 0x3C), (text)); } \
    scptStartMessage(scptAwardMessageBuffer)
#define SCPT_SPECIAL() \
    ((U32(lbl_80311AC0, 4) == 0x1C && BYTE(lbl_80311AC0, 8) == 0x62) || \
     (U32(lbl_80311AC0, 4) == 0x7A && BYTE(lbl_80311AC0, 8) == 0x61) || \
     (U32(lbl_80311AC0, 4) == 0x7D && \
      (BYTE(lbl_80311AC0, 8) == 0x61 || BYTE(lbl_80311AC0, 8) == 0x62 || BYTE(lbl_80311AC0, 8) == 0x64)))
#define SCPT_SPECIAL_SETUP() \
    scptStartActorEnter(0xFFFF); \
    if (U32(lbl_80311AC0, 4) == 0x1C && BYTE(lbl_80311AC0, 8) == 0x62) \
        scptStartActorDefaultMotion(0xFFFF, 1, 0, 100)
#define SCPT_AWARD_SETUP(vec) \
    scptStartActorDefaultMotion(0xFFFF, 1, 0, 100); \
    (vec)[2] = scptEventZero[0]; (vec)[0] = scptEventZero[0]; \
    (vec)[1] = scptAwardAngleToDegrees[0] * (f32)S32(lbl_80311970, 0x20); \
    scptStartActorRotateTo(0xFFFF, (vec), 5, 2, 0x7FFFFFFF, 200); \
    scptStartActorSequenceCursor(0xFFFF, 1); \
    scptStartActorMotion(0xFFFF, 50, 0x7FFFFFFF, 100)

/* NON_MATCHING: scptCmdAwardItemOnce - Structured award branches, explicit flag normalization and inline/lifetime probes leave registers, return-stack scheduling and pool relocations different; already-owned, capped and full paths were reviewed. */
s32 scptCmdAwardItemOnce(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    s32 value, i;
    u16 item, bit;
    u32 have;
    f32 vec[3];
    char text[24], number[17];
    if (flags & 1) {
        cursor = record->cursor;
        cursor++;
        SCPT_INT(value, cursor); item = value;
        SCPT_INT(value, cursor); bit = value;
        record->cursor = cursor;
        if (item < 0x200) {
            have = (s8)inventoryGetItemCount((s16)item);
            sprintf(number, scptProgressIntegerFormat, 1);
            sprintf(text, scptAwardQuantityFormat, number);
        } else {
            sprintf(number, scptProgressIntegerFormat, 1);
            sprintf(text, scptAwardGoldQuantityFormat, number);
            have = U32(((u8 *)&gameState), 0x34C);
        }
        U32(lbl_8030CEA0, 0x15C8) = 1;
        if (SCPT_BIT(bit) == 1) {
            scptStartActorDefaultMotion(0xFFFF, 1, 0, 100);
            scptStartActorMotionBlend(0xFFFF, 1, 0x7FFFFFFF, 100, 1, scptAwardMotionBlend[0]);
            SCPT_AWARD_TEXT(item, text, 0xD40);
            SCPT_PUSH(record);
            record->cursor = (scptEventWord *)(lbl_802D5648 + 0xC04);
            return 0;
        }
        if (item < 0x200 ? have < 99 : have < 99999999) {
            if (item < 0x200) { have = have + 1 > 99 ? 99 - have : 1; }
            else { have = have + 1 > 99999999 ? 99999999 - have : 1; }
            SCPT_AWARD_TEXT(item, text, 0xDA8);
            SCPT_SET(bit);
            if (item < 0x200) {
                for (i = 0; i < (s32)have; i++) inventoryAddItem((s16)item);
            } else { U32(((u8 *)&gameState), 0x34C) += have; }
            SCPT_AWARD_SETUP(vec);
        } else {
            scptStartActorDefaultMotion(0xFFFF, 1, 0, 100);
            SCPT_AWARD_TEXT(item, text, 0xDE4);
        }
        SCPT_PUSH(record);
        record->cursor = (scptEventWord *)(lbl_802D5648 + 0xC04);
    }
    return 0;
}

/* NON_MATCHING: scptCmdOpenTreasure - Repeated scene predicates, award-branch shapes and inline/lifetime probes leave control flow and register allocation different; all scene exceptions, limits and return paths were reviewed. */
s32 scptCmdOpenTreasure(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    s32 value, entry, item, amount, i;
    u16 id;
    u32 have;
    void *actor, *data;
    char text[24], number[17];
    f32 vec[3];
    if (flags & 1) {
        cursor = record->cursor; cursor++;
        SCPT_INT(value, cursor);
        id = value;
        record->cursor = cursor;
        actor = taskGetWorkById(id);
        if (actor == 0) debugPrintf(lbl_802D5648 + 0xE5C);
        data = PTR(PTR(actor, 0x1C8), 0x10);
        entry = S32(data, 0) > 8 ? S32(data, 0x24) : 0;
        item = S32(lbl_802D5648, 0x3A0 + entry * 8);
        amount = S32(lbl_802D5648, 0x3A4 + entry * 8);
        if (item < 0x200) {
            have = (s8)inventoryGetItemCount((s16)item);
            sprintf(number, scptProgressIntegerFormat, amount);
            sprintf(text, scptAwardQuantityFormat, number);
        } else {
            sprintf(number, scptProgressIntegerFormat, amount);
            sprintf(text, scptAwardGoldQuantityFormat, number);
            have = U32(((u8 *)&gameState), 0x34C);
        }
        U32(lbl_8030CEA0, 0x15C8) = 1;
        if (SCPT_BIT(entry + 0x800) == 1) {
            SCPT_AWARD_TEXT(item, text, 0xD40);
            SCPT_PUSH(record);
            if (SCPT_SPECIAL()) {
                SCPT_SPECIAL_SETUP();
                record->cursor = (scptEventWord *)(lbl_802D5648 + 0xC80);
            } else {
                scptStartActorDefaultMotion(0xFFFF, 1, 0, 100);
                scptStartActorMotionBlend(0xFFFF, 1, 0x7FFFFFFF, 100, 1, scptAwardMotionBlend[0]);
                record->cursor = (scptEventWord *)(lbl_802D5648 + 0xC04);
            }
            return 0;
        }
        if (item < 0x200 ? have < 99 : have < 99999999) {
            if (item < 0x200) have = have + amount > 99 ? 99 - have : amount;
            else have = have + amount > 99999999 ? 99999999 - have : amount;
            SCPT_AWARD_TEXT(item, text, 0xDA8);
            SCPT_SET(entry + 0x800);
            if (item < 0x200) {
                for (i = 0; i < (s32)have; i++) inventoryAddItem((s16)item);
            } else U32(((u8 *)&gameState), 0x34C) += have;
            scptStartActorMotion(id, 0, 0x7FFFFFFF, 100);
            if (SCPT_SPECIAL()) { SCPT_SPECIAL_SETUP(); }
            else { SCPT_AWARD_SETUP(vec); }
            scptStartActorRelease(id);
        } else {
            if (SCPT_SPECIAL()) { SCPT_SPECIAL_SETUP(); }
            else scptStartActorDefaultMotion(0xFFFF, 1, 0, 100);
            SCPT_AWARD_TEXT(item, text, 0xDE4);
        }
        SCPT_PUSH(record);
        record->cursor = (scptEventWord *)(lbl_802D5648 + (SCPT_SPECIAL() ? 0xC80 : 0xC04));
    }
    return 0;
}

/* NON_MATCHING: scptCmdGiveFixedItemOnce - Script-word bitcast, scalar operand and inline/lifetime probes leave stack, register and return-stack scheduling differences; the original invalid-selector indeterminate item is retained. */
s32 scptCmdGiveFixedItemOnce(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    s32 itemSelector, awardFlagIndex, item;
    void *actor;
    f32 vec[3];
    scptEventWord converted;
    if (flags & 1) {
        cursor = record->cursor; cursor++;
        SCPT_INT(itemSelector, cursor); SCPT_INT(awardFlagIndex, cursor);
        record->cursor = cursor;
        scptPlaySequenceAndStoreHandle(0, 1, 11, 1);
        if (SCPT_BIT((u32)awardFlagIndex + 0xA00) == 1) return 0;
        switch (itemSelector) {
        case 0: item = 0x121; break;
        case 1: item = 0x103; break;
        case 2: item = 0x122; break;
        }
        /* [V] item remains indeterminate for selectors outside 0..2. */
        SCPT_SET((u32)awardFlagIndex + 0xA00);
        scptStartActorEnter(0xFFFF);
        vec[2] = scptEventZero[0]; vec[0] = scptEventZero[0];
        vec[1] = scptAwardAngleToDegrees[0] * (f32)S32(lbl_80311970, 0x20);
        scptStartActorRotateTo(0xFFFF, vec, 5, 2, 0x7FFFFFFF, 200);
        scptStartActorSequenceCursor(0xFFFF, 3);
        scptStartActorMotion(0xFFFF, 50, 0x7FFFFFFF, 100);
        actor = taskGetWorkById(0xFFFF);
        converted.floatValue = scptAwardAngleToDegrees[0] * (f32)S32(actor, 0x44);
        U32(lbl_802F7848, 0x7C) = converted.unsignedValue;
        converted.floatValue = scptAwardAngleToDegrees[0] * (f32)S32(actor, 0x48);
        U32(lbl_802F7848, 0x88) = converted.unsignedValue;
        converted.floatValue = scptAwardAngleToDegrees[0] * (f32)S32(actor, 0x4C);
        U32(lbl_802F7848, 0x94) = converted.unsignedValue;
        sprintf(scptAwardMessageBuffer, lbl_802D64B8, itemGetName((s16)item));
        scptStartMessage(scptAwardMessageBuffer);
        inventoryAddItem((s16)item);
        SCPT_PUSH(record);
        record->cursor = (scptEventWord *)lbl_802F7848;
    }
    return 0;
}

/* [V] Both actors receive the same explicit store/call sequence; no null tests. */
#define SCPT_RESTORE(actor) \
    F32(actor, 0x38) = F32(PTR(actor, 0x1C8), 0x44); \
    F32(actor, 0x3C) = F32(PTR(actor, 0x1C8), 0x48); \
    F32(actor, 0x40) = F32(PTR(actor, 0x1C8), 0x4C); \
    S32(actor, 0x44) = (s32)(scptActorDegreesToAngle[0] * F32(PTR(actor, 0x1C8), 0x50)); \
    S32(actor, 0x48) = (s32)(scptActorDegreesToAngle[0] * F32(PTR(actor, 0x1C8), 0x54)); \
    S32(actor, 0x4C) = (s32)(scptActorDegreesToAngle[0] * F32(PTR(actor, 0x1C8), 0x58)); \
    F32(actor, 0x104) = F32(actor, 0x38); \
    F32(actor, 0x108) = F32(actor, 0x3C); \
    F32(actor, 0x10C) = F32(actor, 0x40); \
    F32(PTR(PTR(actor, 0x1BC), 0x18), 0) = F32(actor, 0x38); \
    F32(PTR(PTR(actor, 0x1BC), 0x18), 4) = F32(actor, 0x3C); \
    F32(PTR(PTR(actor, 0x1BC), 0x18), 8) = F32(actor, 0x40); \
    S32(PTR(PTR(actor, 0x1BC), 0x20), 0) = S32(actor, 0x44); \
    S32(PTR(PTR(actor, 0x1BC), 0x20), 4) = S32(actor, 0x48); \
    S32(PTR(PTR(actor, 0x1BC), 0x20), 8) = S32(actor, 0x4C); \
    colliderUpdateWorldShapes(PTR(actor, 0x1BC))

s32 scptCmdActorRestoreHome(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    u32 count, i;
    s32 value;
    void *actor, *data;
    if (flags & 1) {
        cursor = record->cursor; cursor++;
        count = cursor++->unsignedValue;
        for (i = 0; i < count; i++) {
            SCPT_INT(value, cursor);
            actor = scptTskGetControlledActor(taskGetWorkById((u16)value));
            SCPT_RESTORE(actor);
            data = PTR(PTR(actor, 0x1C8), 0x10);
            value = S32(data, 0) > 8 ? S32(data, 0x24) : 0;
            actor = scptTskGetControlledActor(taskGetWorkById((u16)value));
            SCPT_RESTORE(actor);
        }
        record->cursor = cursor;
    }
    if (flags & 8) return 1;
    return 0;
}

/* NON_MATCHING: scptCmdSetGroundObjectIds - Scalar operand, register-declaration and lifetime probes leave flags and operand registers exchanged; sentinel paths, call-before-cursor-store order and flag return are preserved. */
s32 scptCmdSetGroundObjectIds(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    s32 firstGroundId, secondGroundId;
    if (flags & 1) {
        cursor = record->cursor + 1;
        SCPT_INT(firstGroundId, cursor); SCPT_INT(secondGroundId, cursor);
        mapSetGroundObjectIds(firstGroundId, secondGroundId);
        record->cursor = cursor;
    }
    if (flags & 8) return 1;
    return 0;
}

#define SCPT_GROUP_BODY(sub, allocmsg, retrymsg, advance) \
    scptEventWord *cursor; scptEventWork *work; s32 value, count, i, requestValue; \
    if (flags & 1) { \
        cursor = record->cursor + 1; \
        if (advance) record->cursor = cursor; \
        SCPT_INT(requestValue, cursor); count = cursor++->signedValue; \
        for (i = 0; i < count; i++) { \
            work = memCallocField(1, 0x44); \
            if (work == 0) debugPrintf(allocmsg); \
            record->allocatedWork = work; work->status = 0; \
            SCPT_INT(value, cursor); work->objectId = value; work->arguments[0].signedValue = requestValue; \
            scptRegisterCommandPayloadEvent(record, 8, work->objectId, sub, S16(lbl_8030CEA0, 8), work); \
            record->active = 1; record->retryCount = 0; scptAddActiveCommandRecord(record); \
        } \
        record->cursor = cursor; return 0; \
    } else if (flags & 2) { \
        work = record->allocatedWork; \
        if (record->requestAccepted == 0) { \
            record->requestAccepted = scptEventTryAddRecord(record->eventType, record->eventTargetId, record->eventOrder, (void *)record->eventPayloadWord); \
            record->retryCount++; \
            if (record->retryCount == 5) debugPrintf(retrymsg); \
        } else if ((u32)work->status == 2) return 0; \
    } \
    return 1

s32 scptCmdUkitome(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    scptEventWork *work;
    s32 values[2];
    s32 count, i;
    if (flags & 1) {
        cursor = record->cursor + 1;
        SCPT_INT(values[1], cursor);
        count = cursor++->signedValue;
        for (i = 0; i < count; i++) {
            work = memCallocField(1, 0x44);
            if (work == 0) debugPrintf(lbl_802D64D8);
            record->allocatedWork = work;
            work->status = 0;
            SCPT_INT(values[0], cursor);
            work->objectId = values[0];
            work->arguments[0].signedValue = values[1];
            scptRegisterCommandPayloadEvent(record, 8, work->objectId, 3, S16(lbl_8030CEA0, 8), work);
            record->active = 1;
            record->retryCount = 0;
            scptAddActiveCommandRecord(record);
        }
        record->cursor = cursor;
        return 0;
    } else if (flags & 2) {
        work = record->allocatedWork;
        if (record->requestAccepted == 0) {
            record->requestAccepted = scptEventTryAddRecord(record->eventType, record->eventTargetId, record->eventOrder, (void *)record->eventPayloadWord);
            record->retryCount++;
            if (record->retryCount == 5) debugPrintf(lbl_802D64F4);
        } else if ((u32)work->status == 2) return 0;
    }
    return 1;
}
s32 scptCmdUkinoru(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    s32 requestValue;
    scptEventWork *work;
    s32 value, count, i;
    if (flags & 1) {
        cursor = record->cursor + 1;
        SCPT_INT(requestValue, cursor);
        count = cursor++->signedValue;
        for (i = 0; i < count; i++) {
            work = memCallocField(1, 0x44);
            if (work == 0) debugPrintf(lbl_802D6514);
            record->allocatedWork = work;
            work->status = 0;
            SCPT_INT(value, cursor);
            work->objectId = value;
            work->arguments[0].signedValue = requestValue;
            scptRegisterCommandPayloadEvent(record, 8, work->objectId, 2, S16(lbl_8030CEA0, 8), work);
            record->active = 1;
            record->retryCount = 0;
            scptAddActiveCommandRecord(record);
        }
        record->cursor = cursor;
        return 0;
    } else if (flags & 2) {
        work = record->allocatedWork;
        if (record->requestAccepted == 0) {
            record->requestAccepted = scptEventTryAddRecord(record->eventType, record->eventTargetId, record->eventOrder, (void *)record->eventPayloadWord);
            record->retryCount++;
            if (record->retryCount == 5) debugPrintf(lbl_802D6530);
        } else if ((u32)work->status == 2) return 0;
    }
    return 1;
}
s32 scptCmdUkisugu1(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    scptEventWork *work;
    s32 value, count, i, requestValue;
    requestValue = flags & 1;
    if (requestValue) {
        cursor = record->cursor + 1;
        SCPT_INT(requestValue, cursor);
        count = cursor++->signedValue;
        for (i = 0; i < count; i++) {
            work = memCallocField(1, 0x44);
            if (work == 0) debugPrintf(lbl_802D6550);
            record->allocatedWork = work;
            work->status = 0;
            SCPT_INT(value, cursor);
            work->objectId = value;
            work->arguments[0].signedValue = requestValue;
            scptRegisterCommandPayloadEvent(record, 8, work->objectId, 1, S16(lbl_8030CEA0, 8), work);
            record->active = 1;
            record->retryCount = 0;
            scptAddActiveCommandRecord(record);
        }
        record->cursor = cursor;
        return 0;
    } else if (flags & 2) {
        work = record->allocatedWork;
        if (record->requestAccepted == 0) {
            record->requestAccepted = scptEventTryAddRecord(record->eventType, record->eventTargetId, record->eventOrder, (void *)record->eventPayloadWord);
            record->retryCount++;
            if (record->retryCount == 5) debugPrintf(lbl_802D656C);
        } else if ((u32)work->status == 2) return 0;
    }
    return 1;
}
s32 scptUkisuguR(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    scptEventWork *work;
    s32 values[2];
    s32 count, i;
    if (flags & 1) {
        cursor = ++record->cursor;
        SCPT_INT(values[1], cursor);
        count = cursor++->signedValue;
        for (i = 0; i < count; i++) {
            work = memCallocField(1, 0x44);
            if (work == 0) debugPrintf(lbl_802D6590);
            record->allocatedWork = work;
            work->status = 0;
            SCPT_INT(values[0], cursor);
            work->objectId = values[0];
            work->arguments[0].signedValue = values[1];
            scptRegisterCommandPayloadEvent(record, 8, work->objectId, 0, S16(lbl_8030CEA0, 8), work);
            record->active = 1;
            record->retryCount = 0;
            scptAddActiveCommandRecord(record);
        }
        record->cursor = cursor;
        return 0;
    } else if (flags & 2) {
        work = record->allocatedWork;
        if (record->requestAccepted == 0) {
            record->requestAccepted = scptEventTryAddRecord(record->eventType, record->eventTargetId, record->eventOrder, (void *)record->eventPayloadWord);
            record->retryCount++;
            if (record->retryCount == 5) debugPrintf(lbl_802D65B0);
        } else if ((u32)work->status == 2) return 0;
    }
    return 1;
}

/* NON_MATCHING: scptDrawDiscoveryPanel - Word-width drawing arguments, scalar constant arrays and inline/lifetime probes leave state-base, coordinate and color-store scheduling differences; absent-actor and drawing paths were reviewed. */
void scptDrawDiscoveryPanel(s32 discoveryIndex, f32 xOffset, f32 alpha)
{
    void *actor = taskGetWorkById(0x752F);
    u8 *entry;
    f32 depth;
    if (actor != 0) {
        scptDiscoveryPanelDrawParams.depth = scptDiscoveryPanelDepth[0];
        scptDiscoveryPanelDrawParams.y = 72;
        scptDiscoveryPanelDrawParams.x = (s32)xOffset;
        scptDiscoveryPanelDrawParams.alpha = scptEventOne[0];
        scptDiscoveryPanelDrawParams.brightness = scptEventOne[0];
        depth = scptDrawDiscoveryPanelFrame(&scptDiscoveryPanelDrawParams);
        entry = textQueueString((s32)(scptDiscoveryNameX[0] + xOffset), 88, PTR(lbl_802ED258, discoveryIndex * 0x28));
        F32(entry, 0xC) = depth;
        entry[0] = 255; entry[1] = 32; entry[2] = 16; entry[3] = 8;
        entry = textQueueString((s32)(scptDiscoveryCaptionX[0] + xOffset), 121, PTR(lbl_802EE040, discoveryIndex * 12 + 8));
        F32(entry, 0xC) = depth;
        entry[0] = 255; entry[1] = 32; entry[2] = 16; entry[3] = 8;
        drawTextureRect((s32)(scptDiscoveryImageX[0] + xOffset), 100,
                   (s32)(scptDiscoveryImageWidth[0] + (scptDiscoveryImageX[0] + xOffset)), 356,
                   S32(actor, 0x100), 0, alpha, depth);
    }
}

void scptStartActorParticleBurst(u32 id)
{
    scptEventRecord record;
    scptEventWork *work = memCallocField(1, 0x44);
    void *particleWork;
    if (work == 0) debugPrintf(lbl_802D65D8, lbl_802D65F0, 0x404);
    record.allocatedWork = work;
    particleWork = memCallocField(1, 0x88);
    if (particleWork == 0) debugPrintf(lbl_802D65D8, lbl_802D65F0, 0x40C);
    if ((PTR(particleWork, 0x20) = memCallocField(1, effBurstParticleCount * 0x58)) == 0)
        debugPrintf(lbl_802D65D8, lbl_802D65F0, 0x40F);
    if ((PTR(particleWork, 0x1C) = memCallocField(1, effBurstParticleCount * 0x40)) == 0)
        debugPrintf(lbl_802D65D8, lbl_802D65F0, 0x412);
    work->arguments[0].pointerValue = particleWork;
    scptRegisterCommandWorkEvent(&record, 6, id, 40, S16(lbl_8030CEA0, 8), work);
    SCPT_START(record, 0xAF);
}

#define SCPT_CLEAR_ACTOR(id) \
    scptCmdEndActorControl(scptTskGetControlledActor(taskGetWorkById((u16)(id))), 0); \
    S32(lbl_8030CEA0, 0x18 + (s16)scptFindEnteredActorSlot(id) * 8) = 0

/* NON_MATCHING: scptGetHakken - Inline-off, explicit bit normalization, lifetime and pool probes leave dispatcher layout, register allocation and pool relocations different; all ten states, fallthroughs, waits and cleanup paths were reviewed. */
s32 scptGetHakken(u16 flags, scptEventRecord *record)
{
    scptEventWord *cursor;
    scptDiscoveryWork *work;
    void *actor, *data;
    s32 value, i, rank;
    u32 id, discoveryIndex, discoveryFlag;
    char modelPath[32];
    f32 xStep, alphaStep;
    if (flags & 1) {
        cursor = record->cursor + 1;
        lbl_80310B3C[0x88 / 4] |= 0x8000;
        for (i = 0; i < 9; i++) {
            if (mldLookupTaskById(scptDiscoveryPausedTaskIds[i]) != 0) scptRequestTaskOff(scptDiscoveryPausedTaskIds[i]);
        }
        SCPT_INT(value, cursor);
        id = value;
        scptCaptureCameraPose();
        work = memCallocField(1, 0x44);
        record->allocatedWork = work;
        work->poseOperands[0] = scptAnarize(&cursor);
        work->poseOperands[1] = scptAnarize(&cursor);
        work->poseOperands[2] = scptAnarize(&cursor);
        work->poseOperands[3] = scptAnarize(&cursor);
        work->poseOperands[4] = scptAnarize(&cursor);
        work->poseOperands[5] = scptAnarize(&cursor);
        work->poseOperands[6] = scptAnarize(&cursor);
        work->poseOperands[7] = scptAnarize(&cursor);
        work->poseOperands[8] = scptAnarize(&cursor);
        work->poseOperands[9] = scptAnarize(&cursor);
        work->poseOperands[10] = scptAnarize(&cursor);
        work->poseOperands[11] = scptAnarize(&cursor);
        scptSetCameraPose(work->poseOperands, work->poseOperands + 3);
        record->cursor = cursor;
        record->continueScript = 0;
        work->xOffset = scptPanelStartX[0];
        work->alpha = scptEventZero[0];
        record->eventType = id;
        if (id >= 0x1194) {
            actor = taskGetWorkById((u16)id);
            if (actor == 0) debugPrintf(lbl_802D5648 + 0xFB4, id);
        }
        if (id < 0x1194) { discoveryIndex = id; }
        else {
            if (actor == 0) return 0;
            value = S16(actor, 0x1FC);
            work->discoveryIndexSlot = value == 0 ? 13 : value;
            data = PTR(PTR(actor, 0x1C8), 0x10);
            work->actorDataCount = U32(data, 0);
            work->actorData = (u32 *)((u8 *)data + 4);
            discoveryIndex = work->actorData[work->discoveryIndexSlot];
        }
        record->eventOrder = 0;
        discoveryFlag = discoveryIndex + 0xB54;
        if (SCPT_BIT(discoveryFlag)) {
            record->eventTargetId = 1;
            record->requestAccepted = 0;
            work->soundHandle = 0;
        } else {
            record->eventTargetId = 0;
            if (!(lbl_80310B3C[0x80 / 4] & 0x400000)) {
                rank = 0;
                for (i = 19; i >= 0; i--) {
                    if (SCPT_BIT(U32(lbl_802D5648, 0x2FC + i * 8)) == 1) {
                        rank = S32(lbl_802D5648, 0x2F8 + i * 8);
                        break;
                    }
                }
                if (rank > U16(lbl_802ED258, discoveryIndex * 0x28 + 0xC)) SCPT_SET(discoveryIndex + 0xBAE);
            }
            record->requestAccepted = 1;
            BYTE(lbl_80310A1C, 0x33) = 0;
            SCPT_SET(discoveryFlag);
            for (i = 0; i < 88; i++) {
                if (SCPT_BIT(i + 0xB54)) BYTE(lbl_80310A1C, 0x33)++;
            }
            id = record->eventType;
            if (id < 0x1194) id += 0x1194;
            if (taskGetWorkById((u16)id) != 0) scptRequestTaskOn(id);
            if (record->eventType >= 0x1194) {
                scptStartActorFadeOutOverride(record->eventType, 0);
                for (i = work->discoveryIndexSlot + 2; i < work->actorDataCount; i++) scptRequestTaskOn(work->actorData[i]);
                id = work->actorData[work->discoveryIndexSlot + 1];
                if (record->eventType != id) scptStartActorFadeOutOverride(id, 0);
                for (i = work->discoveryIndexSlot + 2; i < work->actorDataCount; i++) scptStartActorFadeOutOverride(work->actorData[i], 0);
            }
            scptPlaySequenceAndStoreHandle(1, 1, 33, 1);
            work->soundHandle = U32(lbl_8030CEA0, 0x157C);
        }
        scptStartActorFadeOutOverride(0xFFFF, 0);
    }
    if (flags & 2) {
        id = record->eventType;
        work = record->allocatedWork;
        discoveryIndex = id < 0x1194 ? id : id - 0x1194;
        if (record->eventTargetId != 0) {
            switch (record->eventOrder) {
            case 0:
                sprintf(modelPath, lbl_802D5648 + 0xFD8, discoveryIndex);
                mapRequestModelFile(modelPath);
                scptLoadDiscoveryPanelResources();
                record->eventOrder++;
                record->eventPayloadWord = 0;
                /* fall through */
            case 1:
                if (record->requestAccepted == 0) { record->eventOrder++; break; }
                if (S16(lbl_8030CEA0, 0xA) > 2) break;
                if (scptIsCommandRunning(0x18) == 1) break;
                if (record->eventType >= 0x1194) {
                    if (scptIsCommandRunning(0xAF) == 1) break;
                    SCPT_CLEAR_ACTOR(record->eventType);
                    if (record->requestAccepted != 0) {
                        id = work->actorData[work->discoveryIndexSlot + 1];
                        if (record->eventType != id) { SCPT_CLEAR_ACTOR(id); }
                        for (i = 15; i < work->actorDataCount; i++) { SCPT_CLEAR_ACTOR(work->actorData[i]); }
                    }
                }
                record->eventOrder++;
                break;
            case 2:
                sprintf(modelPath, lbl_802D5648 + 0xFD8, discoveryIndex);
                if (mapIsModelFileLoaded(modelPath) == 1) record->eventOrder = 4;
                break;
            case 3:
                if (record->requestAccepted == 0 ||
                    (U32(lbl_80311A00, 0) & U32(lbl_80311A60[lbl_8034757C], 8))) record->eventOrder++;
                break;
            case 4:
                scptSetCameraPose(work->poseOperands, work->poseOperands + 3);
                record->eventOrder++;
                record->eventPayloadWord = 0;
                /* fall through */
            case 5:
                alphaStep = scptPanelAlphaStep[0] * (scptEventOne[0] - work->alpha);
                xStep = scptPanelSlideFactor[0] * (scptDiscoveryPanelTargetX[0] - work->xOffset);
                if (alphaStep < scptPanelAlphaTolerance[0] && xStep < scptPanelSlideTolerance[0]) record->eventOrder++;
                scptDrawDiscoveryPanel(discoveryIndex, work->xOffset, work->alpha);
                work->xOffset += xStep;
                work->alpha += alphaStep;
                break;
            case 6:
                scptDrawDiscoveryPanel(discoveryIndex, work->xOffset, scptEventOne[0]);
                if (U32(lbl_80311A00, 0) & U32(lbl_80311A60[lbl_8034757C], 8)) record->eventOrder++;
                break;
            case 7:
                scptDrawDiscoveryPanel(discoveryIndex, work->xOffset, scptEventOne[0]);
                if (work->soundHandle == 0 || sndIsHandleActive(work->soundHandle) == 0) record->eventOrder++;
                break;
            case 8:
                scptDrawDiscoveryPanel(discoveryIndex, work->xOffset, scptEventOne[0]);
                record->eventOrder++;
                if (U32(lbl_80311AC0, 4) == 0x63 || U32(lbl_80311AC0, 4) == 0x7A) {
                    cameraBeginModeRequest(13); cameraSetGridView(2); cameraSetInstantTransition(1);
                }
                id = record->eventType;
                if (id < 0x1194) id += 0x1194;
                actor = taskGetWorkById((u16)id);
                if (actor != 0 && fldShipTestColliderOverlap(PTR(scptTskGetControlledActor(actor), 0x1BC)) != 0) {
                    actor = scptTskGetControlledActor(lbl_80347450);
                    if (scptEventDefaultOperand[0] != work->poseOperands[6]) F32(actor, 0x38) = work->poseOperands[6];
                    if (scptEventDefaultOperand[0] != work->poseOperands[7]) F32(actor, 0x3C) = work->poseOperands[7];
                    if (scptEventDefaultOperand[0] != work->poseOperands[8]) F32(actor, 0x40) = work->poseOperands[8];
                    if (scptEventDefaultOperand[0] != work->poseOperands[9]) S32(actor, 0x44) = (s32)(scptActorDegreesToAngle[0] * work->poseOperands[9]);
                    if (scptEventDefaultOperand[0] != work->poseOperands[10]) S32(actor, 0x48) = (s32)(scptActorDegreesToAngle[0] * work->poseOperands[10]);
                    if (scptEventDefaultOperand[0] != work->poseOperands[11]) S32(actor, 0x4C) = (s32)(scptActorDegreesToAngle[0] * work->poseOperands[11]);
                }
                scptStartActorRelease(0xFFFF);
                lbl_80310B3C[0x88 / 4] &= ~0x8000;
                for (i = 0; i < 9; i++) {
                    if (mldLookupTaskById(scptDiscoveryPausedTaskIds[i]) != 0) scptRequestTaskOn(scptDiscoveryPausedTaskIds[i]);
                }
                break;
            case 9:
                sprintf(modelPath, lbl_802D5648 + 0xFD8, discoveryIndex);
                mapUnloadModelFile(modelPath);
                scptReleaseDiscoveryPanelResources();
                if (record->allocatedWork != 0) { memFreeField(record->allocatedWork); record->allocatedWork = 0; }
                record->eventPayloadWord = 0; record->eventOrder = 0; record->eventTargetId = 0; record->eventType = 0;
                sndSetSeqVolumeFade(1, 127, 100);
                return 0;
            }
        } else {
            if (id >= 0x1194) scptStartActorParticleBurst(work->actorData[work->discoveryIndexSlot + 1]);
            sprintf(scptAwardMessageBuffer, lbl_802D5648 + 0xFE8, PTR(lbl_802ED258, discoveryIndex * 0x28 + 4));
            scptStartMessage(scptAwardMessageBuffer);
            sndSetSeqVolumeFade(1, -20, 100);
            record->eventTargetId = 1;
            record->eventOrder = 0;
        }
    }
    return 1;
}

/* NON_MATCHING: scptGetHighestUnlockedProgressValue - Indexed and descending pair-pointer loops plus signed bit-normalization probes leave registers and pointer-update scheduling different; all twenty tests and the zero fallback are preserved. */
s32 scptGetHighestUnlockedProgressValue(void)
{
    s32 i;
    const s32 *pair = (const s32 *)lbl_802D5940 + 38;
    for (i = 19; i >= 0; i--, pair -= 2) {
        if (SCPT_BIT(pair[1]) == 1 && i >= 0)
            return S32(lbl_802D5940, i * 8);
    }
    return 0;
}

/* NON_MATCHING: scptDrawUnlockedTitleList - Explicit signed bit results, word-width drawing arguments and inline/lifetime probes leave drawing and condition registers different; eight-row pagination, sentinel read and state reset were reviewed. */
void scptDrawUnlockedTitleList(scptTitleListWork *work)
{
    s32 row = 0;
    s32 i, unlocked;
    u8 *titleEntry;
    u8 *entry;
    while (row < 8) {
        if (work->rankTitlePriority >= work->priorityThreshold && work->rankTitleQueued == 0 && (lbl_80310B3C[3] & 0x4000000)) {
            s8 rank = playerCalcRank();
            entry = textQueueString((s32)(scptTitleListX[0] + work->xOffset), (s16)(row * 24 + 82), lbl_802C8E54 + rank * 34);
            entry[0] = 255; entry[1] = 32; entry[2] = 16; entry[3] = 8;
            work->rankTitleQueued = 1;
            work->displayedCount++;
            row++;
        }
        if (work->displayedCount < 8) {
            i = work->nextTitleIndex;
            while (i < 17) {
                titleEntry = lbl_802F7538 + i * 40;
                unlocked = 0;
                if (S16(titleEntry, 0x20) >= work->priorityThreshold) {
                    switch (S16(titleEntry, 0x22)) {
                    case 0: unlocked = 1; break;
                    case 1:
                        if (S16(titleEntry, 0x26) != SCPT_BIT(S16(titleEntry, 0x24))) unlocked = 1;
                        break;
                    case 2:
                        if ((s8)BYTE(lbl_80310A1C, S16(titleEntry, 0x24)) == S16(titleEntry, 0x26)) unlocked = 1;
                        break;
                    }
                }
                work->nextTitleIndex = ++i;
                /* [V] This deliberately reads the next record's threshold,
                 * including the final sentinel beyond the 17 displayed rows. */
                work->priorityThreshold = S16(titleEntry, 0x48);
                if (unlocked) {
                    work->displayedCount++;
                    entry = textQueueString((s32)(scptTitleListX[0] + work->xOffset), (s16)(row * 24 + 82), titleEntry);
                    entry[0] = 255; entry[1] = 32; entry[2] = 16; entry[3] = 8;
                } else row--;
                break;
            }
        }
        row++;
    }
    work->nextTitleIndex = 0;
    work->priorityThreshold = S16(lbl_802F7538, 0x20);
    work->rankTitleQueued = 0;
    work->displayedCount = 0;
}

/* NON_MATCHING: scptInitializeProgressVariables - Explicit bit-normalization, inline/lifetime and conversion-pool probes leave load/store scheduling, loop registers and a bias relocation different; all counters and little-endian packed byte fields were reviewed. */
void scptInitializeProgressVariables(void)
{
    s32 openedTreasureCount = 0, i;
    U32(lbl_8030CEA0, 0x163C) = S16(((u8 *)&gameState), 0x344);
    U32(lbl_8030CEA0, 0x1640) = U32(((u8 *)&gameState), 0x350);
    U32(lbl_8030CEA0, 0x1644) = S16(((u8 *)&gameState), 0x346);
    U32(lbl_8030CEA0, 0x1648) = BYTE(((u8 *)&gameState), 0xC);
    U32(lbl_8030CEA0, 0x164C) = BYTE(((u8 *)&gameState), 0x68);
    U32(lbl_8030CEA0, 0x1650) = BYTE(((u8 *)&gameState), 0xC4);
    U32(lbl_8030CEA0, 0x1654) = BYTE(((u8 *)&gameState), 0x120);
    U32(lbl_8030CEA0, 0x1658) = BYTE(((u8 *)&gameState), 0x17C);
    U32(lbl_8030CEA0, 0x165C) = BYTE(((u8 *)&gameState), 0x1D8);
    for (i = 0; i < 119; i++) if (SCPT_BIT(i + 0x800) == 1) openedTreasureCount++;
    S32(lbl_8030CEA0, 0x1660) = (s32)(scptProgressPercentScale[0] * ((f32)openedTreasureCount / scptTreasureFlagCount[0]));
    U32(lbl_8030CEA0, 0x1664) = BYTE(((u8 *)&gameState), 0x32D);
    U32(lbl_8030CEA0, 0x17A0) = BYTE(lbl_80310A1C, 0x4E);
    U32(lbl_8030CEA0, 0x17A0) |= (u32)BYTE(lbl_80310A1C, 0x4F) << 8;
    U32(lbl_8030CEA0, 0x17A0) |= (u32)BYTE(lbl_80310A1C, 0x50) << 16;
    U32(lbl_8030CEA0, 0x17A0) |= (u32)BYTE(lbl_80310A1C, 0x51) << 24;
    U32(lbl_8030CEA0, 0x17A4) = BYTE(lbl_80310A1C, 0x52);
    U32(lbl_8030CEA0, 0x17A4) |= (u32)BYTE(lbl_80310A1C, 0x53) << 8;
    U32(lbl_8030CEA0, 0x17A4) |= (u32)BYTE(lbl_80310A1C, 0x54) << 16;
    U32(lbl_8030CEA0, 0x17A4) |= (u32)BYTE(lbl_80310A1C, 0x55) << 24;
    U32(lbl_8030CEA0, 0x1668) = U32(lbl_8030CEA0, 0x17A0);
}

void scptPlaySequenceAndStoreHandle(s32 priority, s32 bank, s32 sequence, s32 extraArgument)
{
    u32 handle = sndPlaySequence(priority, bank, sequence, extraArgument);
    if (handle != 0) U32(lbl_8030CEA0, 0x157C) = handle;
    else U32(lbl_8030CEA0, 0x157C) = 0;
}

s32 scptRequestTaskOff(u32 id)
{
    scptEventRecord record;
    scptEventWork *work = memCallocField(1, 0x44);
    if (work == 0) return 0;
    record.allocatedWork = work;
    work->objectId = id;
    work->arguments[0].unsignedValue = work->objectId;
    work->status = 0;
    scptRegisterCommandWorkEvent(&record, 9, work->objectId, 2, S16(lbl_8030CEA0, 8), work);
    SCPT_START(record, 0x63);
    return 1;
}
s32 scptRequestTaskOn(u32 id)
{
    scptEventRecord record;
    scptEventWork *work = memCallocField(1, 0x44);
    if (work == 0) return 0;
    record.allocatedWork = work;
    work->objectId = id;
    work->arguments[0].unsignedValue = work->objectId;
    work->status = 0;
    scptRegisterCommandWorkEvent(&record, 9, work->objectId, 1, S16(lbl_8030CEA0, 8), work);
    SCPT_START(record, 0x62);
    return 1;
}

void scptSetCameraPose(f32 *position, f32 *rotation)
{
    F32(lbl_8030CEA0, 0x18FC) = position[0];
    F32(lbl_8030CEA0, 0x1900) = position[1];
    F32(lbl_8030CEA0, 0x1904) = position[2];
    S32(lbl_8030CEA0, 0x1908) = (s32)(scptCameraDegreesToAngle[0] * rotation[0]);
    S32(lbl_8030CEA0, 0x190C) = (s32)(scptCameraDegreesToAngle[0] * rotation[1]);
    S32(lbl_8030CEA0, 0x1910) = (s32)(scptCameraDegreesToAngle[0] * rotation[2]);
}
void scptCaptureCameraPose(void)
{
    F32(lbl_8030CEA0, 0x18FC) = F32(lbl_80311970, 0x10);
    F32(lbl_8030CEA0, 0x1900) = F32(lbl_80311970, 0x14);
    F32(lbl_8030CEA0, 0x1904) = F32(lbl_80311970, 0x18);
    S32(lbl_8030CEA0, 0x1908) = S32(lbl_80311970, 0x1C);
    S32(lbl_8030CEA0, 0x190C) = S32(lbl_80311970, 0x20);
    S32(lbl_8030CEA0, 0x1910) = S32(lbl_80311970, 0x24);
    cameraBeginModeRequest(0);
}

s32 scptStartActorDetach(u32 attachmentMode, u32 actorId)
{
    scptEventRecord record, entryRecord;
    scptEventWork *work;
    SCPT_PREPARE(actorId, entryRecord);
    work = memCallocField(1, 0x44);
    if (work == 0) return 0;
    record.allocatedWork = work;
    work->objectId = attachmentMode;
    work->otherObjectId = actorId;
    work->status = 0;
    scptRegisterCommandWorkEvent(&record, 6, work->otherObjectId, 0x1A, S16(lbl_8030CEA0, 8), work);
    SCPT_START(record, 0x6B);
    return 1;
}

s32 scptStartActorAttach(u32 attachmentMode, u32 nodeId, u32 actorId, f32 *position, f32 *rotation)
{
    scptEventRecord record, entryRecord;
    scptEventWork *work;
    SCPT_PREPARE(actorId, entryRecord);
    work = memCallocField(1, 0x44);
    if (work == 0) return 0;
    record.allocatedWork = work;
    work->objectId = attachmentMode;
    work->arguments[0].unsignedValue = nodeId;
    work->otherObjectId = actorId;
    work->arguments[1].floatValue = position[0];
    work->arguments[2].floatValue = position[1];
    work->arguments[3].floatValue = position[2];
    work->arguments[4].floatValue = rotation[0];
    work->arguments[5].floatValue = rotation[1];
    work->arguments[6].floatValue = rotation[2];
    work->status = 0;
    scptRegisterCommandWorkEvent(&record, 6, work->otherObjectId, 0x19, S16(lbl_8030CEA0, 8), work);
    SCPT_START(record, 0x6A);
    return 1;
}

/* [V] Metrowerks EABI varargs layout, also used by the font/main units. */
typedef struct scptEabiVaList {
    u8 gprIndex, fprIndex, reserved[2];
    void *overflowArgArea, *registerSaveArea;
} scptEabiVaList;
extern void *__va_arg(scptEabiVaList *, s32);

/* NON_MATCHING: scptMoveAlongPath - Intrinsic EABI varargs, structure-assignment and inline/lifetime probes leave stack layout, copies and registers different; zero/negative counts, every failure return, original leaks and save/restore paths were reviewed. */
s32 scptMoveAlongPath(u32 actorId, s32 waypointCount, const scptPathWaypoint *firstWaypoint, ...)
{
    scptEventRecord record, entryRecord;
    scptEventWork *work;
    scptPathWaypoint *waypoints;
    scptEabiVaList varArgs;
    void *entry, *actor, *link;
    f32 savedPositionX, savedPositionY, savedPositionZ, *savedHeights;
    s32 i;
    u32 waypointIndex;
    __builtin_va_info(&varArgs);
    if (waypointCount == 0) return 0;
    SCPT_PREPARE(actorId, entryRecord);
    work = memCallocField(1, 0x44);
    if (work == 0) return 0;
    record.allocatedWork = work;
    work->objectId = actorId;
    work->status = 0;
    work->arguments[0].signedValue = waypointCount;
    waypoints = memCallocField(1, (u32)waypointCount * 0x30);
    if (waypoints == 0) {
        if (work != 0) memFreeField(work);
        return 0;
    }
    work->arguments[1].pointerValue = waypoints;
    waypoints[0] = *firstWaypoint;
    for (i = 1; i < waypointCount; i++) waypoints[i] = **(const scptPathWaypoint **)__va_arg(&varArgs, 1);
    if (work->objectId == 0xFFFF) actor = lbl_80347450;
    else {
        entry = mldLookupTaskById(work->objectId);
        /* [V] These early returns intentionally retain work/waypoints allocations. */
        if (entry == 0) return 0;
        actor = PTR(entry, 0x24);
    }
    if (actor == 0) return 0;
    link = PTR(actor, 0x1D8);
    if (link != 0) {
        if (PTR(link, 8) != 0) actor = PTR(link, 8);
        savedPositionX = F32(actor, 0x38); savedPositionY = F32(actor, 0x3C); savedPositionZ = F32(actor, 0x40);
        savedHeights = memCallocField(1, work->arguments[0].unsignedValue * 4);
        for (waypointIndex = 0; waypointIndex < work->arguments[0].unsignedValue; waypointIndex++) savedHeights[waypointIndex] = waypoints[waypointIndex].positionY;
        scptResolveWaypointGroundHeights(work->arguments[0].unsignedValue, waypoints, actor);
        work->arguments[2].pointerValue = curveCreateFromSpeedWaypoints(work->arguments[0].unsignedValue, waypoints, (f32 *)((u8 *)actor + 0x38));
        if (work->arguments[2].pointerValue == 0) return 0;
        for (waypointIndex = 0; waypointIndex < work->arguments[0].unsignedValue; waypointIndex++) waypoints[waypointIndex].positionY = savedHeights[waypointIndex];
        if (savedHeights != 0) memFreeField(savedHeights);
        F32(actor, 0x38) = savedPositionX; F32(actor, 0x3C) = savedPositionY; F32(actor, 0x40) = savedPositionZ;
    }
    S32(work, 0x14) = 1;
    scptRegisterCommandWorkEvent(&record, 6, work->objectId, 6, S16(lbl_8030CEA0, 8), work);
    SCPT_START(record, 0x23);
    return 1;
}

s32 scptStartActorFadeOutOverride(u32 actorId, u32 fadeFrames)
{
    scptEventRecord record, entryRecord;
    scptEventWork *work;
    if (actorId == 0x10000) { scptBroadcastCl(0x2A,fadeFrames); return 1; }
    SCPT_PREPARE(actorId, entryRecord);
    work = memCallocField(1, 0x44);
    if (work == 0) return 0;
    record.allocatedWork = work;
    work->objectId = actorId;
    work->arguments[0].unsignedValue = fadeFrames;
    work->status = 0;
    scptRegisterCommandWorkEvent(&record, 6, work->objectId, 15, S16(lbl_8030CEA0, 8), work);
    SCPT_START(record, 0x2A);
    return 1;
}

s32 scptStartActorRelease(u32 actorId)
{
    scptEventRecord record;
    if (scptAllocateActorRemovalCommand(&record, (u16)actorId) == 0) return 0;
    SCPT_START(record, 0x29);
    return 1;
}

s32 scptStartActorRotateTo(u32 actorId, f32 *rotation, s32 durationFrames, s32 motionId, s32 secondaryMotionId, s32 ratePercent)
{
    scptEventRecord record, entryRecord;
    scptEventWork *work;
    SCPT_PREPARE(actorId, entryRecord);
    work = memCallocField(1, 0x44);
    if (work == 0) return 0;
    record.allocatedWork = work;
    work->objectId = actorId;
    work->arguments[0].floatValue = rotation[0];
    work->arguments[1].floatValue = rotation[1];
    work->arguments[2].floatValue = rotation[2];
    work->arguments[3].signedValue = durationFrames;
    work->arguments[4].signedValue = motionId;
    work->arguments[5].signedValue = secondaryMotionId;
    work->arguments[6].floatValue = (f32)ratePercent / scptActorRatePercentScale[0];
    work->status = 0;
    S32(work, 0x14) = 1;
    scptRegisterCommandWorkEvent(&record, 6, work->objectId, 10, S16(lbl_8030CEA0, 8), work);
    SCPT_START(record, 0x24);
    return 1;
}

s32 scptStartActorMotionBlend(u32 actorId, s32 motionId, s32 secondaryMotionId, s32 ratePercent, s32 setAsDefault, f32 blend)
{
    scptEventRecord record, entryRecord;
    scptEventWork *work;
    SCPT_PREPARE(actorId, entryRecord);
    work = memCallocField(1, 0x44);
    if (work == 0) return 0;
    record.allocatedWork = work;
    work->objectId = actorId;
    work->arguments[0].signedValue = motionId;
    work->arguments[1].signedValue = secondaryMotionId;
    work->arguments[2].floatValue = (f32)ratePercent / scptActorRatePercentScale[0];
    work->arguments[3].floatValue = blend;
    work->arguments[4].signedValue = setAsDefault;
    work->status = 0;
    scptRegisterCommandWorkEvent(&record, 6, work->objectId, 32, S16(lbl_8030CEA0, 8), work);
    SCPT_START(record, 0x1D);
    return 1;
}

s32 scptStartActorDefaultMotion(u32 actorId, s32 motionId, s32 secondaryMotionId, s32 ratePercent)
{
    scptEventRecord record, entryRecord;
    scptEventWork *work;
    SCPT_PREPARE(actorId, entryRecord);
    work = memCallocField(1, 0x44);
    if (work == 0) return 0;
    record.allocatedWork = work;
    work->objectId = actorId;
    work->arguments[0].signedValue = motionId;
    work->arguments[1].signedValue = secondaryMotionId;
    work->arguments[2].floatValue = (f32)ratePercent / scptActorRatePercentScale[0];
    work->status = 0;
    scptRegisterCommandWorkEvent(&record, 6, work->objectId, 18, S16(lbl_8030CEA0, 8), work);
    SCPT_START(record, 0x1C);
    return 1;
}
s32 scptStartActorMotion(u32 actorId, s32 motionId, s32 secondaryMotionId, s32 ratePercent)
{
    scptEventRecord record, entryRecord;
    scptEventWork *work;
    SCPT_PREPARE(actorId, entryRecord);
    work = memCallocField(1, 0x44);
    if (work == 0) return 0;
    record.allocatedWork = work;
    work->objectId = actorId;
    work->arguments[0].signedValue = motionId;
    work->arguments[1].signedValue = secondaryMotionId;
    work->arguments[2].floatValue = (f32)ratePercent / scptActorRatePercentScale[0];
    work->status = 0;
    scptRegisterCommandWorkEvent(&record, 6, work->objectId, 19, S16(lbl_8030CEA0, 8), work);
    SCPT_START(record, 0x1D);
    return 1;
}

s32 scptStartActorSequenceCursor(u32 actorId, s32 sequenceCursor)
{
    scptEventRecord record, entryRecord;
    scptEventWork *work;
    SCPT_PREPARE(actorId, entryRecord);
    work = memCallocField(1, 0x44);
    if (work == 0) return 0;
    record.allocatedWork = work;
    work->objectId = actorId;
    work->arguments[0].signedValue = sequenceCursor;
    work->status = 0;
    scptRegisterCommandWorkEvent(&record, 6, work->objectId, 3, S16(lbl_8030CEA0, 8), work);
    SCPT_START(record, 0x61);
    return 1;
}
s32 scptStartActorEnter(u32 actorId)
{
    scptEventRecord record;
    if (tolObjSendEnter(&record, (u16)actorId) == 0) return 0;
    SCPT_START(record, 0x1A);
    return 1;
}

/* NON_MATCHING: scptStartActorPartRotation - Double-parameter, local-ID, register and lifetime probes leave floating saves, rounding and stack allocation different; halfword truncations, diagnostic continuation and unreachable sentinel tests are preserved. */
s32 scptStartActorPartRotation(u32 actorId, s16 partId, s16 easingMode, s16 durationFrames, f64 rotationX, f64 rotationY, f64 rotationZ)
{
    scptEventRecord record, entryRecord;
    scptEventWork *work;
    u16 shortActorId = actorId;
    SCPT_PREPARE(shortActorId, entryRecord);
    work = memCallocField(1, 0x44);
    if (work == 0) debugPrintf(lbl_802D6658);
    record.allocatedWork = work;
    work->objectId = actorId;
    work->arguments[0].signedValue = (s16)partId;
    work->arguments[1].floatValue = rotationX;
    work->arguments[2].floatValue = rotationY;
    work->arguments[3].floatValue = rotationZ;
    work->arguments[7].signedValue = (s16)easingMode;
    work->arguments[8].signedValue = (s16)durationFrames;
    /* [V] Both comparisons follow extsh; 0x7FFFFFFF cannot be produced by
     * that conversion, but the reference still performs the comparisons. */
    if (work->arguments[7].signedValue == 0x7FFFFFFF) work->arguments[7].signedValue = 0;
    if (work->arguments[0].signedValue == 0x7FFFFFFF) work->arguments[0].signedValue = 0;
    work->status = 0;
    scptRegisterCommandWorkEvent(&record, 6, work->objectId, 34, S16(lbl_8030CEA0, 8), work);
    SCPT_START(record, 0x86);
    return 1;
}

s32 scptStartMessage(const char *text)
{
    scptEventRecord record;
    scptMessageWork *work;
    if (text == 0) return 0;
    strcpy(scptMessageTextBuffer, text);
    work = memCallocField(1, 0xC);
    if (work == 0) return 0;
    record.allocatedWork = work;
    work->status = 0;
    work->text = scptMessageTextBuffer;
    scptRegisterCommandPayloadEvent(&record, 5, 0, 0, S16(lbl_8030CEA0, 8), work);
    SCPT_START(record, 0x18);
    U32(lbl_8030CEA0, 0x15C8) = 1;
    return 1;
}
