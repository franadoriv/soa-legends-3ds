#include "game/system/aram_card_camera.h"
#include "game/system/akFIO.h"
#include "game/controller.h"

typedef struct titleCardTextureLink { u8 reserved0[0x20]; void *textures; } titleCardTextureLink;
typedef struct titleCardTextureModel { u32 unknown0; titleCardTextureLink *textureLink; } titleCardTextureModel;
typedef struct titleCardPanel {
    u16 active, unknown2;
    f32 unknown4, depth, rotation;
    u32 flags, blend;
    f32 brightness, alpha;
    u32 mode, colors[4];
    f32 u, v, width, height, x, y;
} titleCardPanel;
typedef struct cameraScreenParams {
    f32 unknown0[2], centerX, centerY, unknown10[2], distance;
    f32 unknown1C[3], width, height;
} cameraScreenParams;
typedef struct sceneFlagsView { u8 reserved0[0x88]; u32 flags; } sceneFlagsView;
typedef struct padRumblePattern { s32 words[6]; } padRumblePattern;
typedef struct cameraTrackedActor {
    u8 reserved0[0x38];
    cameraVec3 position;
    u8 reserved44[0xC0];
    cameraVec3 previousPosition;
} cameraTrackedActor;

extern void *memcpy(void *, const void *, u32);
extern void *memset(void *, s32, u32);
extern char *strstr(const char *, const char *);
extern f64 atan2(f64, f64);
extern f64 fabs(f64);
extern u32 ARGetBaseAddress(void);
extern u32 ARGetDMAStatus(void);
extern u32 ARQGetChunkSize(void);
extern void ARQSetChunkSize(u32);
extern void ARQPostRequest(aramDmaRequestWords *, u32, u32, u32, u32, u32, u32, void (*)(u32));
extern void DCFlushRange(void *, u32);
extern void DCInvalidateRange(void *, u32);
extern akFioFile *fioOpenAsync(const char *);
extern void fioSetAsyncReadBufferSlot(akFioFile *, u8 **);
extern s32 fioPollAsyncRead(akFioFile *);
extern void fioClose(akFioFile *);
extern s32 dvdGetDriveErrorIndex(void);
extern void sysRunErrorScreen(void);
extern void memFree(void *);
extern void *fn_801E1C7C(u32);
extern void panelInit(titleCardPanel *, f32, f32, f32, f32, f32, f32, f32);
extern void panelDrawCornerColors(void *, titleCardPanel *);
extern void textSetColor(u32);
extern f32 textGetPriority(void);
extern void textSetPriority(f32);
extern void fadeStartIn(f32);
extern void fadeStartOut(f32);
extern void fadeRequestTaskStop(void);
extern void fadeSetOpaque(void);
extern void fadeInitTasks(void);
extern void taskUpdateAll(void);
extern void texListRelease(void *, s32);
extern void texLoadTexList(void *);
extern void textQueueString(s16, s16, const char *);
extern void textPrintf(s16, s16, const char *, ...);
extern s32 memdrvCheckCardStatus(s32 *);
extern s32 memdrvFormatCard(s32, s32 *);
extern void memdrvResetFormatState(void);
extern void memdrvInvalidateCardStatusCache(void);
extern void wshopPlaySound(s32);
extern titleCardTextureModel *mldLoadFile(const char *);
extern s32 scptGetRumbleChannel(void);
extern void rdtVibrateStartPattern(s32, padRumblePattern *);
extern void memCopy(void *, const void *, u32);
extern s32 vecGetRollFromAngles(cameraVec3 *, cameraAngles3 *);
extern s32 vecGetRollAroundDirection(cameraVec3 *, cameraVec3 *);
extern void vecAnglesFromDirection(cameraAngles3 *, cameraVec3 *);
extern void vecForwardFromAngles(cameraVec3 *, cameraAngles3 *);
extern void njUnitMatrix(cameraMatrix34 *);
extern void fn_8028BAEC(cameraRenderView *);
extern void fn_8028BB90(cameraRenderView *);
extern void njRotateXYZ(cameraMatrix34 *, s32, s32, s32);
extern void njRotateZXY(cameraMatrix34 *, s32, s32, s32);
extern void njTranslate(cameraMatrix34 *, f32, f32, f32);
extern void njCalcPoint(cameraMatrix34 *, cameraVec3 *, cameraVec3 *);
extern void njCalcVector(cameraMatrix34 *, cameraVec3 *, cameraVec3 *);
extern f32 njScalor(cameraVec3 *);
extern f32 njUnitVector(cameraVec3 *);
extern f64 fn_80291A5C(f64);
extern f32 njCos(s32);
extern f32 njTan(s32);
extern f32 fn_802917A0(f32);
extern void njSetScreen(cameraScreenParams *);

extern aramCacheMetadata lbl_803165C8;
extern aramDmaRequestWords lbl_803167CC;
extern cardCheckDialogState lbl_803167F0;
extern cameraSavedViewState lbl_80316810;
extern cameraVec3 lbl_80316830;
extern cameraScreenParams lbl_803118AC, lbl_80345878;
extern cameraRequestParams lbl_803118DC, lbl_8031191C, lbl_802F92F0;
extern cameraPendingRequest lbl_8031195C;
extern cameraActiveState lbl_80311970;
extern cameraAngles3 lbl_803119C8;
extern cameraVec3 lbl_803119D4;
extern cameraRenderView lbl_803119E0;
extern sceneFlagsView lbl_80310B3C;
extern cameraTrackedActor *lbl_80347450;
extern char *lbl_802F91F8[16];
extern const char *lbl_802F9238[25];
extern cardCheckDialogCallback lbl_802F929C[8], lbl_802F92BC[7];
extern padRumblePattern lbl_802F92D8;
extern const char lbl_802D98B8[], lbl_802D9F9C[];
extern const s8 lbl_8034C6C4[];
extern f32 lbl_8034C6B0, lbl_8034C6B4, lbl_8034C6B8, lbl_8034C6BC, lbl_8034C6C0;
extern u32 lbl_80346860;
extern titleCardTextureModel *titleScreenTextures;
extern volatile s32 lbl_80347860;
extern s32 lbl_80347864;
extern u8 *lbl_80347868;
extern u32 lbl_8034786C, lbl_80347870;
extern aramCachedTransfer *lbl_80347874;
extern akFioFile *lbl_80347878;
extern s32 lbl_80347508, lbl_803475D0, lbl_80347574;
extern f32 lbl_80347570;
extern s32 lbl_80347EA8;
extern cameraMatrix34 *lbl_80347EB0, *lbl_80347EB4;

/* [V] Split 77 assigns only the private numeric tail below; shared objects stay external. */
extern const f32 lbl_8034C6C8;
extern const f32 lbl_8034C6CC;
extern const f32 lbl_8034C6D0;
extern const f32 lbl_8034C6D4;
extern const f64 lbl_8034C6D8;
extern const f32 lbl_8034C6E0;
extern const f32 lbl_8034C6E4;
extern const f32 lbl_8034C6E8;
extern const f32 lbl_8034C6EC;
extern const f32 lbl_8034C6F0;
extern const f32 lbl_8034C6F4;
extern const f32 lbl_8034C6F8;
extern const f32 lbl_8034C6FC;
extern const f32 lbl_8034C700;
extern const f64 lbl_8034C708;
extern const f64 lbl_8034C710;
const f32 cameraFullTurnDegrees = 360.0f;
const f32 cameraNegativeFullTurnDegrees = -360.0f;
extern const f32 cameraDefaultFovDegrees;
extern const f32 cameraDefaultHalfFovAngle;
extern const f32 cameraDefaultFovAngle;
extern const f32 cameraDefaultStepLimit;
extern const f32 cameraDefaultOrbitDistance;
extern const f32 cameraDefaultTargetHeightOffset;

static inline u32 cacheSum(void)
{
    const u8 *bytes = (const u8 *)&lbl_803165C8;
    u32 sum = 0;
    s32 byteGroup;
    for (byteGroup = 0; byteGroup < 86; byteGroup++, bytes += 6) {
        sum += bytes[0];
        sum += bytes[1];
        sum += bytes[2];
        sum += bytes[3];
        sum += bytes[4];
        sum += bytes[5];
    }
    return sum;
}


















/* [V] Both empty callbacks consist solely of blr. */






















































static void applyFov(f32 fov)
{
    f32 tangent;
    if (fov != lbl_80347570) {
        lbl_80347570 = fov;
        if (fov <= 0.0f) fov = 1.0f;
        else if (fov >= 90.0f) fov = 89.9f;
        tangent = njTan((s32)(182.04445f * (fov * 0.5f)));
        lbl_803118AC.distance = (lbl_803118AC.width * 0.5f) / tangent;
        njSetScreen(&lbl_803118AC);
        lbl_803119E0.fov = (s16)(182.04445f * fov);
    }
}

static void transitionFov(cameraPose *pose, cameraVec3 *target, cameraRequestParams *params)
{
    cameraVec3 center, delta;
    f32 start, end, span, tangent, ratio, distance;
    if (params->transition != 0) {
        center.x = target->x + params->targetOffset.x;
        center.y = target->y + params->targetOffset.y;
        center.z = target->z + params->targetOffset.z;
        tangent = njTan((s32)(182.04445f * (params->fov * 0.5f)));
        start = (lbl_803118AC.width * 0.5f) / tangent;
        tangent = njTan((s32)(182.04445f * (params->transition->fov * 0.5f)));
        end = ((lbl_803118AC.width * 0.5f) / tangent) - start;
        span = params->transition->distance - params->distance;
        delta.x = pose->position.x - center.x;
        delta.y = pose->position.y - center.y;
        delta.z = pose->position.z - center.z;
        ratio = (njScalor(&delta) - params->distance) / span;
        /* [V] 8022C878/8022CCC0/8022D094 use fmadds here. */
        distance = (end * ratio) + start;
        lbl_803118AC.distance = distance;
        lbl_80347570 = 0.005493164f * (f32)(s32)(((u32)(s32)(10430.381f *
            (f32)atan2((f64)(lbl_803118AC.width * 0.5f), (f64)distance)) << 1) & 0xFFFEU);
        njSetScreen(&lbl_803118AC);
        lbl_803119E0.fov = (s16)(182.04445f * lbl_80347570);
        params->transition = 0;
    } else {
        applyFov(params->fov);
    }
}

static void lookAngles(cameraAngles3 *out, cameraVec3 *position, cameraVec3 *target, cameraVec3 *offset)
{
    f32 z = (target->z + offset->z) - position->z;
    f32 x = (target->x + offset->x) - position->x;
    f32 y = (target->y + offset->y) - position->y;
    f32 zz = z * z;
    f32 horizontal = (x * x) + zz;
    f32 angle = (f32)atan2(fn_80291A5C((f64)horizontal), (f64)y);
    out->x = (s32)(0x4000U - (u32)(s32)(10430.381f * angle));
    angle = (f32)atan2((f64)z, (f64)x);
    out->z = 0;
    out->y = (s32)(0xFFFFC000U - (u32)(s32)(10430.381f * angle));
}











/* cameraUpdateFromMode is intentionally absent: mode 9 consumes caller FPRs and
 * unwritten stack angles. See the ignored proof, not a replacement default. */










void aramRestoreCacheMetadata(void) { memcpy(&lbl_803165C8, (void *)0x80800000, 0x204); }

void aramSaveCacheMetadata(void) { memcpy((void *)0x80800000, &lbl_803165C8, 0x204); }

/* NON_MATCHING: aramPreloadFilesStep - pass 1: typed ARAM state and checksum loop scheduling differ. */
s32 aramPreloadFilesStep(s32 *state)
{
    s32 valid;
    u32 end;
    switch (*state) {
    case 0:
        valid = lbl_80346860 == cacheSum();
        if (!valid) {
            memset(&lbl_803165C8, 0, 0x204);
            lbl_80346860 = cacheSum();
        }
        if (!valid) {
            *state = 1;
            lbl_80347864 = 0;
            lbl_80347870 = ARGetBaseAddress() + 0x800000U;
            akFioChangeToRootDir();
        } else {
            *state = 5;
        }
        break;
    case 1:
        lbl_80347874 = &lbl_803165C8.entries[lbl_80347864];
        lbl_80347878 = fioOpenAsync(lbl_802F91F8[lbl_80347864]);
        lbl_80347868 = 0;
        fioSetAsyncReadBufferSlot(lbl_80347878, &lbl_80347868);
        *state = 2;
        break;
    case 2:
        if (fioPollAsyncRead(lbl_80347878) == 2) *state = 3;
        else if (dvdGetDriveErrorIndex() != -1) sysRunErrorScreen();
        break;
    case 3:
        lbl_80347874->length = lbl_80347878->alignedOutputSize;
        lbl_80347874->source = lbl_80347878->outputBuffer;
        lbl_80347874->destination = lbl_80347870;
        end = lbl_80347870 + lbl_80347874->length;
        lbl_80347870 = end;
        lbl_80347870 = (end + 31U) & ~31U;
        lbl_80347874->owner = 2;
        lbl_80347874->priority = 1;
        lbl_80347874->callback = aramTransferCompleteCallback;
        lbl_80347874->type = 0;
        while (ARGetDMAStatus() != 0) {}
        lbl_8034786C = ARQGetChunkSize();
        ARQSetChunkSize(32);
        lbl_80347860 = 0;
        DCFlushRange(lbl_80347874->source, lbl_80347874->length);
        ARQPostRequest(&lbl_803167CC, lbl_80347874->owner, 0, lbl_80347874->priority,
            (u32)lbl_80347874->source, lbl_80347874->destination,
            lbl_80347874->length, lbl_80347874->callback);
        while (lbl_80347860 == 0) {}
        ARQSetChunkSize(lbl_8034786C);
        lbl_80347874->ready = 1;
        memFree(lbl_80347874->source);
        fioClose(lbl_80347878);
        lbl_80347864 = (s32)((u32)lbl_80347864 + 1U);
        if (lbl_80347864 >= 16) *state = 4;
        else *state = 1;
        break;
    case 4:
        lbl_80346860 = cacheSum();
        *state = 5;
        break;
    case 5:
        return 1;
    }
    return 0;
}

/* NON_MATCHING: aramFindCachedFileIndex - pass 1: typed string loop differs; callers pass embedded filename arrays. */
u32 aramFindCachedFileIndex(char *name)
{
    char folded[64];
    char *out = folded;
    u32 index;
    /* [V] Both callers pass their work object's inline filename, never null. */
    while (*name != 0) {
        s8 byte = (s8)*name++;
        if (byte >= 'A' && byte <= 'Z') *out++ = byte + 32;
        else *out++ = byte;
    }
    *out = 0;
    for (index = 0; index < 16; index++) {
        if (strstr(lbl_802F91F8[index], folded) != 0) return index;
    }
    return ~0U;
}

/* NON_MATCHING: aramLoadEntry - pass 1: checksum loop and typed request register allocation differ. */
void *aramLoadEntry(s32 index)
{
    void *result = 0;
    s32 ready = 0;
    aramCachedTransfer *entry;
    u32 previousChunkSize;
    if (lbl_80346860 == cacheSum()) ready = lbl_803165C8.entries[index].ready;
    if (ready != 0) {
        entry = &lbl_803165C8.entries[index];
        if (entry->ready != 0) {
            result = fn_801E1C7C(entry->length);
            if (result != 0) {
                while (ARGetDMAStatus() != 0) {}
                previousChunkSize = ARQGetChunkSize();
                ARQSetChunkSize(32);
                lbl_80347860 = 0;
                DCInvalidateRange(result, entry->length);
                ARQPostRequest(&lbl_803167CC, entry->owner, 1, entry->priority,
                    entry->destination, (u32)result, entry->length, entry->callback);
                while (lbl_80347860 == 0) {}
                ARQSetChunkSize(previousChunkSize);
            }
        }
    }
    return result;
}

/* NON_MATCHING: aramIsCachedFileReady - pass 1: checksum loop unrolling and scratch registers differ. */
s32 aramIsCachedFileReady(s32 index)
{
    s32 result = 0;
    if (lbl_80346860 == cacheSum()) result = lbl_803165C8.entries[index].ready;
    return result;
}

void aramTransferCompleteCallback(u32 request) { lbl_80347860 = 1; }

/* NON_MATCHING: cardCheckDialogUpdate - pass 1: typed quad and callback table allocation differ. */
s32 cardCheckDialogUpdate(void)
{
    titleCardPanel quad;
    cardCheckDialogState *state = &lbl_803167F0;
    f32 previousTextPriority;
    if (state->state != 0 && state->state != 7) {
        panelInit(&quad, lbl_8034C6B0, lbl_8034C6B4, lbl_8034C6B4,
            lbl_80345878.width, lbl_80345878.height, lbl_8034C6B4, lbl_8034C6B4);
        quad.colors[0] = 0xFF000000;
        quad.colors[1] = 0xFF808080;
        quad.colors[2] = 0xFF808080;
        quad.colors[3] = 0xFF000000;
        panelDrawCornerColors(titleScreenTextures->textureLink->textures, &quad);
    }
    textSetColor(~0U);
    previousTextPriority = textGetPriority();
    textSetPriority(lbl_8034C6B8);
    lbl_802F929C[state->state](state);
    textSetPriority(previousTextPriority);
    if (state->active != 0) {
        lbl_802F92BC[state->fadeState](state);
        if (state->fadeState != 5) return 2;
    }
    return state->result;
}

void cardCheckDialogInit(void)
{
    memset(&lbl_803167F0, 0, 32);
    lbl_803167F0.pendingResult = -1;
}

void cardCheckDialogFadeFinished(void) {}

void cardCheckDialogFadeIdle(void) {}

/* NON_MATCHING: cardCheckDialogWaitFadeOut - pass 1: typed menu control flow and register allocation differ. */
void cardCheckDialogWaitFadeOut(cardCheckDialogState *dialog) {
    if ((s32) lbl_80347508 == 0) {
        dialog->fadeState = 5;
    }
}

/* NON_MATCHING: cardCheckDialogStartFadeOut - pass 1: fade literal load is scheduled after the saved-register prologue. */
void cardCheckDialogStartFadeOut(cardCheckDialogState *dialog) {
    fadeStartOut(lbl_8034C6BC);
    dialog->fadeState = 4;
}

/* NON_MATCHING: cardCheckDialogWaitFadeIn - pass 1: typed menu control flow and register allocation differ. */
void cardCheckDialogWaitFadeIn(cardCheckDialogState *dialog) {
    if ((s32) lbl_80347508 == 0) {
        dialog->fadeState = 0;
    }
}

/* NON_MATCHING: cardCheckDialogStartFadeIn - pass 1: fade literal load is scheduled after the saved-register prologue. */
void cardCheckDialogStartFadeIn(cardCheckDialogState *dialog) {
    fadeStartIn(lbl_8034C6C0);
    dialog->fadeState = 2;
}

/* NON_MATCHING: cardCheckDialogFinish - pass 1: typed menu control flow and register allocation differ. */
void cardCheckDialogFinish(cardCheckDialogState *dialog) {
    s32 pendingResult;

    if ((void *) titleScreenTextures != 0) {
        texListRelease(titleScreenTextures->textureLink->textures, 1);
        memFree(titleScreenTextures);
        titleScreenTextures = 0;
    }
    fadeRequestTaskStop();
    taskUpdateAll();
    taskUpdateAll();
    pendingResult = dialog->pendingResult;
    if (pendingResult != -1) {
        dialog->result = pendingResult;
    }
}

/* NON_MATCHING: cardCheckDialogUpdateFormatFailure - pass 1: card-result branch ordering differs from the original decision tree. */
void cardCheckDialogUpdateFormatFailure(cardCheckDialogState *dialog) {
    s32 cardStatus;

    textQueueString(0x18, 0xF8, lbl_802F9238[24]);
    if (((s32) dialog->fadeState == 0) && (lbl_80311A60[0]->unk8 & 0x100)) {
        memdrvInvalidateCardStatusCache();
        dialog->cardStatus = memdrvCheckCardStatus(&dialog->slot);
        cardStatus = dialog->cardStatus;
        if (cardStatus != 1) {
            if (cardStatus < 1) {
                if (cardStatus < 0) {
                    goto block_10;
                }
                dialog->state = 1;
                return;
            }
            if (cardStatus < 4) {
                dialog->state = 3;
                return;
            }
            goto block_10;
        }
block_10:
        dialog->state = 2;
    }
}

/* NON_MATCHING: cardCheckDialogUpdateFormatSuccess - pass 1: typed menu control flow and register allocation differ. */
void cardCheckDialogUpdateFormatSuccess(cardCheckDialogState *dialog) {
    textQueueString(0x18, 0xF8, lbl_802F9238[23]);
    if (((s32) dialog->fadeState == 0) && (lbl_80311A60[0]->unk8 & 0x100)) {
        dialog->fadeState = 3;
        dialog->result = 0;
    }
}

/* NON_MATCHING: cardCheckDialogUpdateFormatting - pass 1: typed menu control flow and register allocation differ. */
void cardCheckDialogUpdateFormatting(cardCheckDialogState *dialog) {
    s32 formatResult;

    textQueueString(0x18, 0xF8, lbl_802F9238[dialog->slot + 20]);
    textQueueString(0x18, 0x128, lbl_802F9238[22]);
    if (memdrvFormatCard(dialog->slot, &formatResult) != 0) {
        if (formatResult == 0) {
            wshopPlaySound(0x14);
            dialog->state = 5;
        } else {
            if (formatResult == -3) {
                dialog->cardStatus = 1;
            }
            wshopPlaySound(3);
            dialog->state = 6;
        }
        lbl_803475D0 = 0;
    }
}

/* NON_MATCHING: cardCheckDialogUpdateFormatPrompt - pass 1: typed menu control flow and register allocation differ. */
void cardCheckDialogUpdateFormatPrompt(cardCheckDialogState *dialog) {
    s32 cardStatus;
    u32 pressedButtons;
    u32 yesColor;
    u32 noColor;

    textQueueString(0x18, 0xB0, lbl_802F9238[dialog->slot + 11]);
    textQueueString(0x18, 0xF8, lbl_802F9238[15]);
    textQueueString(0x18, 0x140, lbl_802F9238[19]);
    yesColor = 0xFF808080;
    if ((s32) dialog->selection == 0) {
        yesColor = -1U;
    }
    textSetColor(yesColor);
    textQueueString(0xE0, 0x188, lbl_802F9238[0]);
    noColor = 0xFF808080;
    if ((s32) dialog->selection == 1) {
        noColor = -1U;
    }
    textSetColor(noColor);
    textQueueString(0x158, 0x188, lbl_802F9238[1]);
    if ((s32) dialog->fadeState == 0) {
        dialog->cardStatus = memdrvCheckCardStatus(&dialog->slot);
        cardStatus = dialog->cardStatus;
        if (cardStatus == 2) {
            pressedButtons = lbl_80311A60[0]->unk8;
            if (((pressedButtons & 1) && ((s32) dialog->selection == 1)) || ((pressedButtons & 2) && ((s32) dialog->selection == 0))) {
                wshopPlaySound(0);
                dialog->selection = (s32) (dialog->selection == 0);
                return;
            }
            if (pressedButtons & 0x100) {
                wshopPlaySound(2);
                if ((s32) dialog->selection == 0) {
                    lbl_803475D0 = 1;
                    memdrvResetFormatState();
                    dialog->state = 4;
                    return;
                }
                dialog->fadeState = 3;
                dialog->result = 0;
            }
        } else {
            if (cardStatus == 0) {
                dialog->state = 1;
                return;
            }
            dialog->state = 2;
        }
    }
}

/* NON_MATCHING: cardCheckDialogUpdateCardError - pass 1: nested card-status switches and narrowed text coordinates schedule differently. */
void cardCheckDialogUpdateCardError(cardCheckDialogState *dialog) {
    s16 promptY;
    s16 nextPromptY;
    s32 cardStatus;
    s32 messageStatus;
    s32 messageIndex;

    dialog->cardStatus = memdrvCheckCardStatus(&dialog->slot);
    cardStatus = dialog->cardStatus;
    switch (cardStatus) {                              /* switch 1; irregular */
    case 0:                                         /* switch 1 */
    case 7:                                         /* switch 1 */
        dialog->state = 1;
        return;
    case 2:                                         /* switch 1 */
        dialog->state = 3;
        dialog->selection = 1;
        return;
    default:                                        /* switch 1 */
        if (((s32) dialog->fadeState == 0) && (lbl_80311A60[0]->unk8 & 0x100)) {
            dialog->fadeState = 3;
            dialog->result = 0;
            return;
        }
        messageStatus = dialog->cardStatus;
        switch (messageStatus) {                        /* switch 2; irregular */
        case 3:                                     /* switch 2 */
            textQueueString(0x18, 0xF8, lbl_802F9238[dialog->slot + 3]);
            promptY = 0x140;
            break;
        case 4:                                     /* switch 2 */
            textQueueString(0x18, 0xF8, lbl_802F9238[dialog->slot + 5]);
            promptY = 0x140;
            break;
        case 5:                                     /* switch 2 */
            textQueueString(0x18, 0xF8, lbl_802F9238[dialog->slot + 7]);
            promptY = 0x140;
            break;
        case 6:                                     /* switch 2 */
            textQueueString(0x18, 0x98, lbl_802F9238[dialog->slot + 9]);
            promptY = 0xE0;
            break;
        default:                                    /* switch 2 */
            textQueueString(0x18, 0xF8, lbl_802F9238[2]);
            promptY = 0x128;
            break;
        }
        textQueueString(0x18, promptY, lbl_802F9238[14]);
        nextPromptY = promptY + 0x48;
        if ((s32) dialog->cardStatus == 6) {
            textQueueString(0x18, nextPromptY, lbl_802F9238[13]);
            nextPromptY += 0x48;
        }
        messageIndex = 0x11;
        if ((s32) dialog->cardStatus == 1) {
            messageIndex = 0x10;
        }
        textQueueString(0x18, nextPromptY, lbl_802F9238[messageIndex]);
        return;
    }
}

/* NON_MATCHING: cardUpdateInsufficientSpaceWarning - pass 1: external text-pool base is rematerialized instead of kept in r31. */
void cardUpdateInsufficientSpaceWarning(cardCheckDialogState *dialog) {
    s32 cardStatus;

    if ((s32) dialog->cardStatus == 7) {
        textPrintf(0x18, 0xC8, lbl_802D98B8 + 0x5D4, lbl_8034C6C4[dialog->slot]);
        textQueueString(0x18, 0x110, lbl_802D98B8 + 0x624);
        textQueueString(0x18, 0x158, lbl_802D98B8 + 0x678);
        textQueueString(0x18, 0x188, lbl_802D98B8 + 0x6A8);
    } else {
        textQueueString(0x18, 0x140, lbl_802F9238[18]);
    }
    dialog->cardStatus = memdrvCheckCardStatus(&dialog->slot);
    cardStatus = dialog->cardStatus;
    if ((cardStatus != 0) && (cardStatus != 7)) {
        dialog->state = 2;
        return;
    }
    if (((s32) dialog->fadeState == 0) && (lbl_80311A60[0]->unk8 & 0x100)) {
        dialog->fadeState = 3;
        dialog->result = 0;
    }
}

/* NON_MATCHING: cardCheckDialogCheckCards - pass 1: typed menu control flow and register allocation differ. */
void cardCheckDialogCheckCards(cardCheckDialogState *dialog) {
    titleCardTextureModel *textureModel;

    memdrvInvalidateCardStatusCache();
    dialog->cardStatus = memdrvCheckCardStatus(&dialog->slot);
    if ((s32) dialog->cardStatus == 0) {
        dialog->result = 0;
        dialog->state = 7;
        return;
    }
    dialog->result = 2;
    textureModel = mldLoadFile(lbl_802D9F9C);
    titleScreenTextures = textureModel;
    texLoadTexList(textureModel->textureLink->textures);
    fadeInitTasks();
    fadeSetOpaque();
    dialog->active = 1;
    dialog->fadeState = 1;
    if ((s32) dialog->cardStatus == 2) {
        dialog->state = 3;
        dialog->selection = 1;
        return;
    }
    dialog->state = 2;
}

/* NON_MATCHING: padStartRumblePulse - pass 1: typed menu control flow and register allocation differ. */
void padStartRumblePulse(s32 kind, s32 durationFrames) {
    s32 fallbackChannel;
    s32 channel;

    if (lbl_80310B3C.flags & 0x10) {
        channel = scptGetRumbleChannel();
        fallbackChannel = channel;
        switch (kind) {                             /* irregular */
        case 0:
            lbl_802F92D8.words[2] = durationFrames;
            rdtVibrateStartPattern(channel, &lbl_802F92D8);
            return;
        case 1:
            lbl_802F92D8.words[2] = durationFrames;
            rdtVibrateStartPattern(channel, &lbl_802F92D8);
            return;
        default:
            lbl_802F92D8.words[2] = durationFrames;
            rdtVibrateStartPattern(fallbackChannel, &lbl_802F92D8);
            break;
        }
    }
}

/* NON_MATCHING: cameraApplyView - pass 1: global matrix copy scheduling differs. */
void cameraApplyView(cameraRenderView *camera)
{
    cameraMatrix34 *previous = lbl_80347EB0;
    lbl_80347EA8 = 1;
    lbl_80347EB4 = previous;
    njUnitMatrix(0);
    fn_8028BAEC(camera);
}

void cameraRestoreRenderCamera(void) { memCopy(&lbl_803119E0, &lbl_80316810, 32); }

void cameraSaveRenderCamera(void) { memCopy(&lbl_80316810, &lbl_803119E0, 32); }

/* NON_MATCHING: cameraCalcRollFromAngles - pass 1: unsigned sign mask lowering differs after two forms. */
s32 cameraCalcRollFromAngles(cameraAngles3 *angles, cameraVec3 *up)
{
    s32 angle = vecGetRollFromAngles(up, angles);
    return (u32)angle < 0x80000000U ? (u16)(0U - (u32)angle) : 0;
}

/* NON_MATCHING: cameraCalcRollFromDirection - pass 1: unsigned sign mask lowering differs after two forms. */
s32 cameraCalcRollFromDirection(cameraVec3 *forward, cameraVec3 *up)
{
    s32 angle = vecGetRollAroundDirection(up, forward);
    return (u32)angle < 0x80000000U ? (u16)(0U - (u32)angle) : 0;
}

/* NON_MATCHING: cameraCalcLookAtAnglesAndRoll - pass 1: unsigned sign mask lowering differs after two forms. */
s32 cameraCalcLookAtAnglesAndRoll(cameraAngles3 *angles, cameraVec3 *target, cameraVec3 *position, cameraVec3 *up)
{
    cameraVec3 difference;
    s32 angle;
    difference.x = target->x - position->x;
    difference.y = target->y - position->y;
    difference.z = target->z - position->z;
    vecAnglesFromDirection(angles, &difference);
    if (angles->x < 0) angles->x = 0;
    if (angles->y < 0) angles->y = 0;
    angle = vecGetRollAroundDirection(up, &difference);
    return (u32)angle < 0x80000000U ? (u16)(0U - (u32)angle) : 0;
}

void billboardRotateCameraXY(cameraMatrix34 *matrix, s32 x, s32 y, s32 z)
{
    njRotateZXY(matrix, (s32)((u32)lbl_80311970.pose.angles.x + (u32)x),
        (s32)((u32)lbl_80311970.pose.angles.y + (u32)y), z);
}

void billboardRotateCameraRoll(cameraMatrix34 *matrix, s32 x, s32 y, s32 z)
{
    njRotateXYZ(matrix, x, y, (s32)((u32)lbl_80311970.roll + (u32)z));
}

void billboardRotateCameraYaw(cameraMatrix34 *matrix, s32 x, s32 y, s32 z)
{
    njRotateXYZ(matrix, x, (s32)((u32)lbl_80311970.pose.angles.y + (u32)y), z);
}

void billboardRotateCameraPitch(cameraMatrix34 *matrix, s32 x, s32 y, s32 z)
{
    njRotateXYZ(matrix, (s32)((u32)lbl_80311970.pose.angles.x + (u32)x), y, z);
}

void billboardRotateZXY(cameraMatrix34 *matrix, s32 x, s32 y, s32 z)
{
    njRotateZXY(matrix, (s32)((u32)lbl_80311970.pose.angles.x + (u32)x),
        (s32)((u32)lbl_80311970.pose.angles.y + (u32)y),
        (s32)((u32)lbl_80311970.roll + (u32)z));
}

/* NON_MATCHING: screenSetupProjectionFov - implicit integer-to-float bias relocates to a private literal instead of lbl_8034C6D8. */
void screenSetupProjectionFov(void)
{
    s32 angle;
    lbl_803118AC.distance = lbl_8034C6F0;
    lbl_803118AC.width = lbl_8034C6F4;
    lbl_803118AC.height = lbl_8034C6F8;
    lbl_803118AC.centerX = lbl_8034C6FC;
    lbl_803118AC.centerY = lbl_8034C700;
    angle = (s32)(lbl_8034C6D4 * (f32)atan2(lbl_8034C708, lbl_8034C710));
    lbl_80347570 = lbl_8034C6D0 * (f32)(s32)(((u32)angle << 1) & 0xFFFEU);
    njSetScreen(&lbl_803118AC);
    lbl_803119E0.fov = (s16)(lbl_8034C6C8 * lbl_80347570);
}

s32 vecAngleBetweenPointsXZ(cameraVec3 *target, cameraVec3 *origin)
{
    return (s32)(lbl_8034C6D4 * (f32)atan2((f64)(target->z - origin->z), (f64)(target->x - origin->x)));
}

s32 vecAngleBetweenPointsYZ(cameraVec3 *target, cameraVec3 *origin)
{
    return (s32)(lbl_8034C6D4 * (f32)atan2((f64)(target->y - origin->y), (f64)(target->z - origin->z)));
}

/* NON_MATCHING: cameraStepAnglesToward - typed angle-wrap expressions and private numeric pool relocations differ. */
s32 cameraStepAnglesToward(cameraPose *out, cameraPose *wanted, cameraPose *previous, cameraRequestParams *params)
{
    f32 x = 0.005493164f * (f32)(u16)wanted->angles.x;
    f32 px = 0.005493164f * (f32)(u16)previous->angles.x;
    f32 y = 0.005493164f * (f32)(u16)wanted->angles.y;
    f32 z = 0.005493164f * (f32)(u16)wanted->angles.z;
    f32 py = 0.005493164f * (f32)(u16)previous->angles.y;
    f32 pz = 0.005493164f * (f32)(u16)previous->angles.z;
    f32 nx = x, npx = px, ny = y, npy = py, nz = z, npz = pz;
    f32 dx, dy, dz, step;
    s32 result = 1;
    /* [V] u16 * (360/65536) is finite in [0,360); the original wrap
     * branches are retained. Their casts and division by constant 360 are safe. */
    if (x >= 360.0f || x <= -360.0f) nx = (f32)((s32)x % 360) + fn_802917A0(x);
    if (px >= 360.0f || px <= -360.0f) npx = (f32)((s32)px % 360) + fn_802917A0(px);
    dx = nx - npx;
    if (y >= 360.0f || y <= -360.0f) ny = (f32)((s32)y % 360) + fn_802917A0(y);
    if (py >= 360.0f || py <= -360.0f) npy = (f32)((s32)py % 360) + fn_802917A0(py);
    dy = ny - npy;
    if (z >= 360.0f || z <= -360.0f) nz = (f32)((s32)z % 360) + fn_802917A0(z);
    if (pz >= 360.0f || pz <= -360.0f) npz = (f32)((s32)pz % 360) + fn_802917A0(pz);
    dz = nz - npz;
    step = params->angleStep;
    if ((f32)fabs(dx) > step) {
        if (dx > 0.0f) x = px + step;
        else x = px - step;
        result = 0;
    }
    step = params->angleStep;
    if ((f32)fabs(dy) > step) {
        if (dy > 0.0f) y = py + step;
        else y = py - step;
        result = 0;
    }
    step = params->angleStep;
    if ((f32)fabs(dz) > step) {
        if (dz > 0.0f) z = pz + step;
        else z = pz - step;
        result = 0;
    }
    out->angles.x = (s32)(182.04445f * x);
    out->angles.y = (s32)(182.04445f * y);
    out->angles.z = (s32)(182.04445f * z);
    return result;
}

#pragma dont_inline on
s32 cameraStepPositionToward(cameraVec3 *out, cameraVec3 *wanted, cameraVec3 *previous, cameraRequestParams *params)
{
    cameraVec3 delta;
    s32 result = 0;
    delta.x = wanted->x - previous->x;
    delta.y = wanted->y - previous->y;
    delta.z = wanted->z - previous->z;
    if (njScalor(&delta) > params->positionStep) {
        njUnitVector(&delta);
        out->x = delta.x * params->positionStep;
        out->y = delta.y * params->positionStep;
        out->z = delta.z * params->positionStep;
        out->x = previous->x + out->x;
        out->y = previous->y + out->y;
        out->z = previous->z + out->z;
    } else {
        result = 1;
        out->x = wanted->x;
        out->y = wanted->y;
        out->z = wanted->z;
    }
    return result;
}
#pragma dont_inline off

void vecPushOutsideHorizontalRadius(cameraVec3 *out, cameraVec3 *center, f32 radius)
{
    cameraVec3 delta;
    f32 height;
    delta.x = out->x - center->x;
    height = out->y - center->y;
    delta.y = height;
    delta.z = out->z - center->z;
    delta.y = lbl_8034C6E0;
    /* [V] Bare bge skips this block for unordered comparisons as well. */
    if (njScalor(&delta) < radius) {
        njUnitVector(&delta);
        out->x = delta.x * radius;
        out->y = delta.y * radius;
        out->z = delta.z * radius;
        out->y = height;
        out->x = out->x + center->x;
        out->y = out->y + center->y;
        out->z = out->z + center->z;
    }
}

/* NON_MATCHING: cameraStepOrbitFromCurrentBearing - typed pose and projection expressions change stack and scheduling. */
s32 cameraStepOrbitFromCurrentBearing(cameraPose *out, cameraVec3 *target, cameraAngles3 *orientation, cameraRequestParams *params)
{
    cameraMatrix34 matrix;
    cameraAngles3 orbit;
    cameraVec3 axis, rotated;
    cameraPose desired;
    s32 result;
    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = params->distance;
    njUnitMatrix(&matrix);
    orbit.x = (s32)((u32)params->angles.x - (u32)orientation->x);
    orbit.y = (s32)(10430.381f * (f32)atan2(
        (f64)(target->z - lbl_80311970.pose.position.z),
        (f64)(target->x - lbl_80311970.pose.position.x)));
    orbit.z = (s32)((u32)orientation->z + (u32)params->angles.z);
    njTranslate(&matrix, params->targetOffset.x, params->targetOffset.y, params->targetOffset.z);
    njRotateXYZ(&matrix, orbit.x, orbit.y, orbit.z);
    njCalcPoint(&matrix, &axis, &rotated);
    desired.position.x = target->x + rotated.x;
    desired.position.y = target->y + rotated.y;
    desired.position.z = target->z + rotated.z;
    result = cameraStepPositionToward(&out->position, &desired.position, &lbl_80311970.pose.position, params);
    lookAngles(&desired.angles, &out->position, target, &params->targetOffset);
    result &= cameraStepAnglesToward(out, &desired, out, params);
    transitionFov(out, target, params);
    return result;
}

/* NON_MATCHING: cameraStepOrbitFromTargetAngles - typed pose and projection expressions change stack and scheduling. */
s32 cameraStepOrbitFromTargetAngles(cameraPose *out, cameraVec3 *target, cameraAngles3 *orientation, cameraRequestParams *params)
{
    cameraMatrix34 matrix;
    cameraAngles3 orbit;
    cameraVec3 axis, rotated;
    cameraPose desired;
    s32 result;
    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = params->distance;
    njUnitMatrix(&matrix);
    orbit.x = (s32)((u32)params->angles.x - (u32)orientation->x);
    orbit.y = (s32)((u32)orientation->y + (u32)params->angles.y);
    orbit.z = (s32)((u32)orientation->z + (u32)params->angles.z);
    njTranslate(&matrix, params->targetOffset.x, params->targetOffset.y, params->targetOffset.z);
    njRotateXYZ(&matrix, orbit.x, orbit.y, orbit.z);
    njCalcPoint(&matrix, &axis, &rotated);
    desired.position.x = target->x + rotated.x;
    desired.position.y = target->y + rotated.y;
    desired.position.z = target->z + rotated.z;
    result = cameraStepPositionToward(&out->position, &desired.position, &lbl_80311970.pose.position, params);
    lookAngles(&desired.angles, &out->position, target, &params->targetOffset);
    result &= cameraStepAnglesToward(out, &desired, out, params);
    transitionFov(out, target, params);
    return result;
}

/* NON_MATCHING: cameraFollowActorDisplacement - typed pose and projection expressions change stack and scheduling. */
s32 cameraFollowActorDisplacement(cameraPose *out, cameraVec3 *target, cameraAngles3 *unused, cameraRequestParams *params)
{
    cameraVec3 delta;
    cameraPose desired;
    delta.x = lbl_80347450->position.x - lbl_80347450->previousPosition.x;
    delta.y = lbl_80347450->position.y - lbl_80347450->previousPosition.y;
    delta.z = lbl_80347450->position.z - lbl_80347450->previousPosition.z;
    out->position.x = lbl_80311970.pose.position.x + delta.x;
    out->position.y = lbl_80311970.pose.position.y + delta.y;
    out->position.z = lbl_80311970.pose.position.z + delta.z;
    lookAngles(&desired.angles, &out->position, target, &params->targetOffset);
    cameraStepAnglesToward(out, &desired, out, params);
    transitionFov(out, target, params);
    return 1;
}

void cameraApplyShakeOffset(cameraVec3 *out, cameraActiveState *state, cameraAngles3 *angles)
{
    union {
        cameraMatrix34 affine;
        f32 m[4][4];
    } matrix;
    cameraVec3 axis, rotated;
    f32 amount;
    if (lbl_8034C6E0 != state->verticalShake || lbl_8034C6E0 != state->horizontalShake) {
        njUnitMatrix(&matrix.affine);
        njRotateXYZ(&matrix.affine, angles->x, angles->y, angles->z);
        axis.z = lbl_8034C6E0;
        if (lbl_8034C6E0 != state->verticalShake) {
            axis.x = lbl_8034C6E0;
            axis.y = lbl_8034C6E4;
            njCalcVector(&matrix.affine, &axis, &rotated);
            amount = state->verticalShake * njCos(state->verticalPhase);
            out->x = (rotated.x * amount) + out->x;
            out->y = (rotated.y * amount) + out->y;
            out->z = (rotated.z * amount) + out->z;
        }
        if (lbl_8034C6E0 != state->horizontalShake) {
            axis.y = lbl_8034C6E0;
            axis.x = lbl_8034C6E4;
            njCalcVector(&matrix.affine, &axis, &rotated);
            amount = state->horizontalShake * njCos(state->horizontalPhase);
            out->x = (rotated.x * amount) + out->x;
            out->y = (rotated.y * amount) + out->y;
            out->z = (rotated.z * amount) + out->z;
        }
    }
}

void cameraStartFovZoom(s32 frames, f32 fov)
{
    if (frames > 0) {
        lbl_80311970.zoomFrames = frames;
        lbl_80311970.zoomCurrent = lbl_80347570;
        lbl_80311970.zoomTarget = fov;
        return;
    }
    lbl_80311970.zoomFrames = -1;
}
