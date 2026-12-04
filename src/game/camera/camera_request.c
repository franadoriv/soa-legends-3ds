#include "game/camera/camera_request.h"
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
extern const f32 cameraFullTurnDegrees;
extern const f32 cameraNegativeFullTurnDegrees;
const f32 cameraDefaultFovDegrees = 60.0f;
const f32 cameraDefaultHalfFovAngle = 5461.3335f;
const f32 cameraDefaultFovAngle = 10922.667f;
const f32 cameraDefaultStepLimit = 999.0f;
const f32 cameraDefaultOrbitDistance = 45.0f;
const f32 cameraDefaultTargetHeightOffset = 4.0f;

static inline u32 cacheSum(void)
{
    const u8 *bytes = (const u8 *)&lbl_803165C8;
    u32 sum = 0;
    s32 i;
    for (i = 0; i < 86; i++, bytes += 6) {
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
        lbl_803119E0.fov = (s16)(s32)(182.04445f * fov);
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
        lbl_80347570 = 0.005493164f * (f32)(((u32)(s32)(10430.381f *
            (f32)atan2((f64)(lbl_803118AC.width * 0.5f), (f64)distance)) << 1) & 0xFFFEU);
        njSetScreen(&lbl_803118AC);
        lbl_803119E0.fov = (s16)(s32)(182.04445f * lbl_80347570);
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










/* NON_MATCHING: cameraApplyPendingRequest - pass 1: typed request/parameter copies use different registers. */
void cameraApplyPendingRequest(void)
{
    lbl_80311970.mode = lbl_8031195C.mode;
    lbl_80311970.priority = lbl_8031195C.priority;
    lbl_80311970.target = lbl_8031195C.position;
    lbl_80311970.targetAngles = (cameraAngles3 *)lbl_8031195C.orientation;
    lbl_80311970.blend = lbl_8031195C.blend;
    lbl_80347574 = cameraUpdateFromMode();
    lbl_8031195C.mode = 2;
    lbl_8031195C.priority = 8;
    lbl_8031195C.position = &lbl_803119D4;
    lbl_8031195C.orientation = &lbl_803119C8;
    lbl_803118DC = lbl_8031191C;
}

s32 cameraSubmitRequest(cameraVec3 *position, void *orientation, cameraRequestParams *params)
{
    s32 result = 1;
    s16 priority = params->priority;
    s16 mode = params->mode;
    if (lbl_8031195C.priority > priority) {
        lbl_8031195C.priority = priority;
        lbl_8031195C.mode = mode;
        lbl_8031195C.position = position;
        lbl_8031195C.orientation = orientation;
        lbl_8031195C.blend = lbl_8034C6E0;
        if (mode >= 2) {
            if (lbl_80311970.target == position && lbl_80311970.targetAngles == orientation)
                result = lbl_80347574;
            else result = 0;
            memcpy(&lbl_803118DC, params, 64);
            lbl_803118DC.roll = (s32)(0U - (u32)lbl_803118DC.roll);
            lbl_80316830.x = position->x;
            lbl_80316830.y = position->y;
            lbl_80316830.z = position->z;
        }
    }
    return result;
}

/* NON_MATCHING: cameraRequestHoldCurrentPose - pass 1: typed backup/parameter fields change register allocation. */
void cameraRequestHoldCurrentPose(void)
{
    cameraVec3 *position = &lbl_80316810.position;
    cameraAngles3 *angles = &lbl_80316810.angles;
    position->x = lbl_80311970.pose.position.x;
    position->y = lbl_80311970.pose.position.y;
    position->z = lbl_80311970.pose.position.z;
    angles->x = lbl_80311970.pose.angles.x;
    angles->y = lbl_80311970.pose.angles.y;
    angles->z = lbl_80311970.pose.angles.z;
    lbl_802F92F0.roll = lbl_80311970.roll;
    lbl_802F92F0.fov = lbl_80347570;
    if (lbl_8031195C.priority > lbl_802F92F0.priority) {
        lbl_8031195C.priority = lbl_802F92F0.priority;
        lbl_8031195C.mode = lbl_802F92F0.mode;
        lbl_8031195C.position = position;
        lbl_8031195C.orientation = angles;
        lbl_8031195C.blend = 0.0f;
        if (lbl_802F92F0.mode >= 2) {
            memcpy(&lbl_803118DC, &lbl_802F92F0, 64);
            lbl_803118DC.roll = (s32)(0U - (u32)lbl_803118DC.roll);
            lbl_80316810.acceptedPosition.x = position->x;
            lbl_80316810.acceptedPosition.y = position->y;
            lbl_80316810.acceptedPosition.z = position->z;
        }
    }
}

/* NON_MATCHING: cameraInitDefaults - aggregate-copy scheduling, register allocation and numeric-pool relocations differ. */
void cameraInitDefaults(void)
{
    cameraRequestParams params;
    fn_8028BB90(&lbl_803119E0);
    lbl_803118AC.distance = lbl_8034C6F0;
    lbl_803118AC.width = lbl_8034C6F4;
    lbl_803118AC.height = lbl_8034C6F8;
    lbl_803118AC.centerX = lbl_8034C6FC;
    lbl_803118AC.centerY = lbl_8034C700;
    lbl_80347570 = lbl_8034C6D0 * (f32)(s32)(((u32)(s32)(lbl_8034C6D4 *
        (f32)atan2(lbl_8034C708, lbl_8034C710)) << 1) & 0xFFFEU);
    njSetScreen(&lbl_803118AC);
    lbl_803119E0.fov = (s16)(s32)(lbl_8034C6C8 * lbl_80347570);
    applyFov(60.0f);
    lbl_803119D4.x = 0.0f;
    lbl_803119D4.y = 0.0f;
    lbl_803119D4.z = 0.0f;
    lbl_803119C8.x = 0;
    lbl_803119C8.y = 0;
    lbl_803119C8.z = 0;
    lbl_8031195C.mode = 2;
    lbl_8031195C.priority = 5;
    lbl_8031195C.position = &lbl_803119D4;
    lbl_8031195C.orientation = &lbl_803119C8;
    lbl_8031191C.mode = 2;
    lbl_8031191C.priority = 5;
    lbl_8031191C.positionStep = 999.0f;
    lbl_8031191C.angleStep = 999.0f;
    lbl_8031191C.distance = 45.0f;
    lbl_8031191C.angles.x = 0xE71C;
    lbl_8031191C.angles.y = 0x8000;
    lbl_8031191C.angles.z = 0;
    lbl_8031191C.targetOffset.x = 0.0f;
    lbl_8031191C.targetOffset.y = 4.0f;
    lbl_8031191C.targetOffset.z = 0.0f;
    lbl_8031191C.roll = 0;
    lbl_8031191C.fov = 60.0f;
    lbl_8031191C.unknown30 = 0x8000;
    lbl_8031191C.unknown38 = 0.0f;
    lbl_80316810.params.priority = lbl_8031191C.priority;
    lbl_80316810.params.mode = lbl_8031191C.mode;
    lbl_8031191C.unknown34 = 0x8000;
    lbl_8031191C.transition = 0;
    params = lbl_8031191C;
    lbl_803118DC = params;
    lbl_80316810.fallbackPosition.z = 0.0f;
    lbl_80316810.fallbackPosition.y = 0.0f;
    lbl_80316810.fallbackPosition.x = 0.0f;
    lbl_80316810.fallbackAngles.z = 0;
    lbl_80316810.fallbackAngles.x = 0;
    lbl_80316810.fallbackAngles.y = 0;
    lbl_80316810.params = params;
    lbl_80316810.params.mode = 2;
    lbl_80316810.params.priority = 0;
    lbl_80311970.roll = 0;
    lbl_80311970.horizontalShake = 0.0f;
    lbl_80311970.verticalShake = 0.0f;
    lbl_80311970.horizontalPhase = 0;
    lbl_80311970.verticalPhase = 0;
    lbl_80311970.zoomFrames = -1;
    lbl_80311970.zoomTarget = 60.0f;
    lbl_80311970.zoomCurrent = 60.0f;
}
