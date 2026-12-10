#include "game/battle/b_status_panel.h"

#pragma pool_data on

extern void *memset(void *, s32, u32);
extern s32 sprintf(char *, const char *, ...);
extern f64 floor(f64);
extern f64 acos(f64);
extern f64 __fabs(f64);
extern s32 memAllocFilled(void **, u32, u8);
extern f32 bActorGetModelHeight(u8, f32 *);
extern void *bActorFindTsTextureList(s8, s16 *);
extern void bCameraGetPosition(f32 *);
extern void bCameraGetTarget(f32 *);
extern f32 vec3Length(f32 *);
extern f32 njInnerProduct(f32 *, f32 *);
extern void njProjectScreen(s32, f32 *, f32 *);
extern s32 bActorTaskExistsById(s16);
extern UnkTask *bActorGetTaskByIdOrDefault(s8);
extern void hudDrawStatusPanel(bStatusPanelWork *, void *, s16);
extern void memSetAllocationCategory(u32, void *);
extern void bAcquireMldResourceByName(const char *, const char *, void **);
extern void bAcquireMldResourceWithData(const char *, const char *, void **, void *);
extern void texLoadTexList(void *);
extern void drawStateInitDefault(void *);
extern s32 drawStatePush(void *);
extern void drawStatePop(s32);
extern s32 colorIsTranslucent(u32);
extern f32 priorityToDepth(f32);
extern void fn_80290ED4(void *, s32, s32);
extern void fn_8028A058(u32, s32, f32);
extern void fn_80289B70(f32 *, s32, f32);
extern void fn_8028A054(void);
extern s32 bTextureFindIndexByPrefix(void *, const char *);
extern void fn_80299040(void *);
extern void texSelectIndexClamped(void *, s16);
extern void bStatusPanelDrawTexturedQuad(f32 *, f32 *, u32, f32);
extern UnkTask *lbl_803475A8;
#ifdef PORT_GUEST
/* The port: a widget's draws anchored to an edge of a picture wider than the console's (port/host/gfx_fifo.c), -100
 * left to 100 right, 0 at the end; and what that moves them by, in the console's pixels. */
extern void port_hud_anchor(s32 percent);
extern s32 port_hud_shift(s32 percent);
#endif
extern u8 *lbl_80309DE4[];
extern s16 lbl_80309DCC[];
extern u8 lbl_803098C8[];
extern void *lbl_80347394;
extern s32 lbl_8034732C, lbl_80347328, lbl_8034733C;

#define S16(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define S32(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define S8(p, o) (*(s8 *)((u8 *)(p) + (o)))
#define F32(p, o) (*(f32 *)((u8 *)(p) + (o)))
#define PTR(p, o) (*(void **)((u8 *)(p) + (o)))
#define K(name) __declspec(section ".sdata2") extern const f32 name
K(bStatusPanelDefaultPriority); K(bStatusPanelFallbackHp); K(bStatusPanelDefaultModelHeight); K(bStatusPanelAngleToDegrees);
K(bStatusPanelRadiansToAngle); K(bStatusPanelViewAngleLimit); K(bStatusPanelOverlapWidth); K(bStatusPanelIconHeight);
K(bStatusPanelZero); K(bStatusPanelOne); K(bStatusPanelMinusOne); K(bStatusPanelHeightOffsetScale);
K(bStatusPanelRightClamp); K(bStatusPanelLeftOffscreenLimit); K(bStatusPanelScreenWidth); K(bStatusPanelSelectionListX);
K(bStatusPanelIconPriority); K(bStatusPanelActorPriorityStep); K(bStatusPanelHpAnimationFrames);
K(bStatusPanelSelectionTopOffset); K(bStatusPanelHalf); K(bStatusPanelActorListTop); K(bStatusPanelLargeFrameLeft);
K(bStatusPanelLargeFrameHeight); K(bStatusPanelPartyListSpacing); K(bStatusPanelLargeEnemyListSpacing); K(bStatusPanelLargeNameUvSize);
K(bStatusPanelSmallFrameLeft); K(bStatusPanelSmallEnemyListSpacing); K(bStatusPanelSmallNameUvSize); K(bStatusPanelSmallOverlayUvSize);
K(bStatusPanelSmallFrameRightUv); K(bStatusPanelActorListRight); K(bStatusPanelBackdropPriority);
__declspec(section ".sdata2") extern const f32 bStatusPanelAttributePriority[2];
__declspec(section ".sdata2") extern const char bStatusPanelEmptyText[4];
__declspec(section ".sdata2") extern const char bStatusPanelAmountFormat[4];

/* [V] Owned resource identifiers and palette, in reference section order. */
const char lbl_802AD070[] = "ts001010";
const char lbl_802AD07C[] = "ts001033";
const char bStatusPanelUnavailableBackdropTag[] = "ts001020";
const char bStatusPanelLargeFrameTag[] = "ts001026";
const char bStatusPanelSmallFrameTag[] = "ts001027";
const u32 bStatusPanelAttributeColors[6][2] = {
    {0xFE108008, 0xFE20FF10}, {0xFE802010, 0xFEFF4020},
    {0xFE640080, 0xFEC800FF}, {0xFE004B80, 0xFE0096FF},
    {0xFE803200, 0xFEFFC800}, {0xFE6E6E6E, 0xFEDCDCDC}
};
const char bStatusPanelResourceDirectory[] = "/battle/";
const char bStatusPanelResourceFilename[] = "stsicon.mld";
const char *bStatusPanelTextureTags[5] = {
    lbl_802AD070, lbl_802AD07C, bStatusPanelUnavailableBackdropTag, bStatusPanelLargeFrameTag, bStatusPanelSmallFrameTag
};
bStatusPanelWork *bStatusPanels[12];
s16 bStatusPanelHighlightAlpha = 100;
s32 bStatusPanelHighlightFadingOut = 1;
void *bStatusPanelTextureLists[2];

typedef struct { u32 unk0[7]; s32 blendSource, blendDestination; u32 unk24; } bStatusPanelDrawState;
typedef struct { f32 x, y, z; u32 color; } bStatusPanelVertex;

/* [V] main's GQR5 setup at 801DC688 selects unscaled signed shorts. Keep
 * the hardware conversion primitive so saturation and NaN handling are retained. */
static inline s16 fn_800290A8_Q5(register f32 value)
{
    s16 result;
    register s16 *out = &result;
    asm { psq_st value, 0(out), 1, 5 }
    return result;
}

static inline f32 fn_800290A8_Q5L(register const s16 *value)
{
    register f32 result;
    asm { psq_l result, 0(value), 1, 5 }
    return result;
}

s32 bStatusPanelHasIconFlags(s16 actorId, u16 iconMask)
{
    bStatusPanelWork *work = bStatusPanels[actorId];
    if (work == 0) return 0;
    return (iconMask & work->statusIconMask) != 0;
}

s32 bStatusPanelGetAnimationState(s16 actorId)
{
    bStatusPanelWork *work = bStatusPanels[actorId];
    s16 fadeMode;
    if (work == 0) return -1;
    if (work->visible == 0) return -1;
    fadeMode = work->fadeMode;
    if (fadeMode != 0) return fadeMode;
    if ((work->flags & 0x10000000) || (work->flags & 0x04000000) ||
        (work->flags & 0x01000000) || (work->flags & 0x00400000) ||
        (work->flags & 0x00200000)) return 3;
    return 0;
}

void bStatusPanelSetAmount(s16 actorId, s32 signedAmount)
{
    bStatusPanelWork *work = bStatusPanels[actorId];
    if (work != 0) {
        if (!(work->flags & 0x40000000)) {
            if (signedAmount == 0) work->amountTint = 0;
            else if (signedAmount < 0) work->amountTint = 1;
            else if (signedAmount > 0) work->amountTint = 2;
            bStatusPanels[actorId]->amount = (s32)(f32)__fabs((f32)signedAmount);
            switch (bStatusPanels[actorId]->displayMode) {
            case 3: case 4: case 6: case 8: case 10:
                bStatusPanels[actorId]->flags |= 0x00800000;
                break;
            }
        }
    }
}

void bStatusPanelRemoveIcons(s16 actorId, u16 iconMask, s32 animateRemoval)
{
    bStatusPanelWork *work = bStatusPanels[actorId];
    if (work != 0) {
        if (!(work->flags & 0x40000000)) {
            if (animateRemoval == 1) {
                switch (work->displayMode) {
                case 1: case 2: case 6: case 8:
                    iconMask &= work->statusIconMask;
                    if (iconMask == 0) return;
                    work->removedIconMask |= iconMask;
                    bStatusPanels[actorId]->removedIconAlpha = 255;
                    bStatusPanels[actorId]->flags |= 0x08000000;
                    return;
                default:
                    work->statusIconMask &= ~iconMask;
                    return;
                }
            }
            work->statusIconMask &= ~iconMask;
        }
    }
}

void bStatusPanelAddIcons(s16 actorId, u16 iconMask)
{
    bStatusPanelWork *work = bStatusPanels[actorId];
    if (work != 0) {
        if (!(work->flags & 0x40000000)) {
            switch (work->displayMode) {
            case 4: case 5: work->flags |= 0x20000000; break;
            }
            bStatusPanels[actorId]->addedIconMask |= iconMask;
            bStatusPanels[actorId]->statusIconMask |= iconMask;
        }
    }
}

void bStatusPanelRequestFade(s16 actorId, s8 fadeRequest, s16 fadeFrames, s16 delayFrames)
{
    bStatusPanelWork *work = bStatusPanels[actorId];
    if (work != 0) {
        if (!(work->flags & 0x40000000)) {
            switch (fadeRequest) {
            case 1:
                if (work->visible != 0) return;
                work->visible = 1;
                work->fadeMode = 1;
                work->fadeAlpha = 0;
                work->fadeFrames = fadeFrames;
                work->fadeDelay = delayFrames;
                return;
            case 3:
                if (work->visible == 1) work->flags |= 0x40000000;
                else work->task->unk19[0] = 1;
                /* fall through */
            case 2:
                if (work->visible != 1) return;
                work->fadeMode = 2;
                work->fadeAlpha = 255;
                work->fadeFrames = fadeFrames;
                work->fadeDelay = delayFrames;
                return;
            }
        }
    }
}

void bStatusPanelSetDisplayMode(s16 actorId, s16 displayMode)
{
    bStatusPanelWork *work = bStatusPanels[actorId];
    if (work != 0) {
        if (!(work->flags & 0x40000000)) {
            work->displayMode = displayMode;
            switch (displayMode) {
            case 2:
                if (lbl_80347394 == 0) {
                    s32 oldHp = bStatusPanels[actorId]->targetHp;
                    s32 currentHp = S32(lbl_80309DE4[actorId], 0x14);
                    if (oldHp != currentHp) {
                        bStatusPanels[actorId]->targetHp = currentHp;
                        bStatusPanels[actorId]->displayedHp = currentHp;
                    }
                }
                break;
            case 9:
                bStatusPanels[actorId]->flags |= 0x02000000;
                break;
            }
        }
    }
}

void bStatusPanelHideAll(void)
{
    s32 actorId;
    for (actorId = 0; actorId < 12; actorId++) {
        if (bStatusPanels[actorId] != 0 && !(bStatusPanels[actorId]->flags & 0x40000000)) {
            bStatusPanels[actorId]->visible = 0;
            bStatusPanels[actorId]->addedIconMask = 0;
            bStatusPanels[actorId]->fadeMode = 0;
            bStatusPanels[actorId]->fadeAlpha = 0;
        }
    }
}

void bStatusPanelHide(s16 actorId)
{
    if (bStatusPanels[actorId] != 0) {
        if (!(bStatusPanels[actorId]->flags & 0x40000000)) {
            bStatusPanels[actorId]->visible = 0;
            bStatusPanels[actorId]->addedIconMask = 0;
            bStatusPanels[actorId]->fadeMode = 0;
            bStatusPanels[actorId]->fadeAlpha = 0;
        }
    }
}

void bStatusPanelShow(s16 actorId)
{
    if (bStatusPanels[actorId] != 0) {
        if (!(bStatusPanels[actorId]->flags & 0x40000000)) {
            bStatusPanels[actorId]->visible = 1;
            bStatusPanels[actorId]->fadeAlpha = 255;
            bStatusPanels[actorId]->fadeMode = 0;
        }
    }
}

s32 bStatusPanelExists(s16 actorId)
{
    return bStatusPanels[actorId] != 0;
}

void bStatusPanelCreate(s16 actorId)
{
    UnkTask *task;
    bStatusPanelWork *work;
    s32 otherActorId;
    f32 heightVector[3];
    if (bStatusPanels[actorId] == 0) {
        task = taskCreateAfterCurrent(lbl_803475A8, bStatusPanelTask);
        memAllocFilled(&task->unk24, 0x204, 0);
        bStatusPanels[actorId] = task->unk24;
    } else {
        task = bStatusPanels[actorId]->task;
        memset(task->unk24, 0, 0x204);
        task->unk19[0] = 0;
    }
    work = task->unk24;
    work->task = task;
    work->backgroundColorMode = 0;
    work->actorAlive = 1;
    work->actorId = actorId;
    work->visible = 0;
    work->displayMode = 1;
    work->priority = bStatusPanelDefaultPriority;
    work->fadeAlpha = 255;
    work->flags &= ~0x40000000;
    if (lbl_80347394 == 0) {
        work->maxHp = S32(lbl_80309DE4[actorId], 0x18);
        work->targetHp = S32(lbl_80309DE4[actorId], 0x14);
        work->displayedHp = S32(lbl_80309DE4[actorId], 0x14);
        work->modelHeight = bActorGetModelHeight((u8)actorId, heightVector);
    } else {
        work->maxHp = 255;
        work->targetHp = 255;
        work->displayedHp = bStatusPanelFallbackHp;
        work->modelHeight = bStatusPanelDefaultModelHeight;
    }
    work->hpAnimationPhase = 0;
    work->overrideHpActive = 0;
    work->nameTextureList = bActorFindTsTextureList((s8)actorId, &work->nameTextureIndex);
    if (actorId < 4) work->actorCategory = 1;
    else if (lbl_80309DCC[actorId] < 128) work->actorCategory = 2;
    else work->actorCategory = 3;
    work->icons[0].actorId = actorId;
    work->icons[1].actorId = actorId;
    work->icons[2].actorId = actorId;
    work->icons[3].actorId = actorId;
    work->icons[4].actorId = actorId;
    work->icons[5].actorId = actorId;
    work->icons[6].actorId = actorId;
    work->icons[7].actorId = actorId;
    work->icons[8].actorId = actorId;
    work->overlapOrder = otherActorId = 0;
    for (; otherActorId < 12; otherActorId++) {
        if (otherActorId != actorId && bStatusPanels[otherActorId] != 0) work->overlapOrder++;
    }
}

/* NON_MATCHING: bStatusPanelResolveOverlap - Final clamp uses different FP registers after operand-order and explicit-local probes; floor, overlap and directional paths agree. */
void bStatusPanelResolveOverlap(bStatusPanelWork *work)
{
    s32 otherActorId;
    f32 deltaX, deltaY;
    if (work->displayMode != 2 && work->visible == 1) {
        for (otherActorId = 0; otherActorId < 12; otherActorId++) {
            bStatusPanelWork *other = bStatusPanels[otherActorId];
            if (other == 0 || otherActorId == work->actorId || work->overlapOrder >= other->overlapOrder ||
                other->actorAlive != 1 || other->visible != 1) continue;
            deltaX = floor(work->screenX - other->screenX);
            deltaY = floor(work->screenY - bStatusPanels[otherActorId]->screenY);
            if ((f32)__fabs(deltaX) < bStatusPanelOverlapWidth && (f32)__fabs(deltaY) < bStatusPanelIconHeight) {
                if (deltaY < bStatusPanelZero) {
                    if (bStatusPanelOne == work->screenVelocityY) work->screenVelocityY = bStatusPanelZero;
                    if (work->screenVelocityY <= bStatusPanelZero)
                        work->screenVelocityY += bStatusPanelMinusOne + work->screenVelocityY;
                    else work->screenVelocityY -= bStatusPanelOne;
                    if (work->screenVelocityY < -(bStatusPanelIconHeight + deltaY)) work->screenVelocityY = -(bStatusPanelIconHeight + deltaY);
                } else {
                    if (bStatusPanelMinusOne == work->screenVelocityY) work->screenVelocityY = bStatusPanelZero;
                    if (work->screenVelocityY >= bStatusPanelZero)
                        work->screenVelocityY += bStatusPanelOne + work->screenVelocityY;
                    else work->screenVelocityY += bStatusPanelOne;
                    deltaY = work->screenVelocityY;
                    if (deltaY > bStatusPanelIconHeight) work->screenVelocityY = bStatusPanelIconHeight;
                }
            }
        }
        work->screenY += work->screenVelocityY;
    }
}

/* NON_MATCHING: bStatusPanelUpdatePosition - Vector layout, Boolean materialization and register assignment differ after array-order, product-order and explicit-branch probes. */
void bStatusPanelUpdatePosition(bStatusPanelWork *work, s8 positionMode, u8 iconCount)
{
    f32 position[3], cameraTarget[3], cameraPosition[3], viewDirection[3], actorDirection[3], screen[2];
    f32 magnitude, angle;
    s32 inView;
    s32 screenX;
    s16 screenY;
    s32 listIndex;
    work->flags &= ~0x80000000;
    switch (positionMode) {
    case 1:
        work->worldY += work->modelHeight;
        /* fall through */
    case 0:
        if (work->visible == 0) {
            inView = 1;
        } else {
            bCameraGetPosition(cameraPosition);
            bCameraGetTarget(cameraTarget);
            viewDirection[0] = cameraTarget[0] - cameraPosition[0];
            viewDirection[1] = cameraTarget[1] - cameraPosition[1];
            viewDirection[2] = cameraTarget[2] - cameraPosition[2];
            actorDirection[0] = work->worldX - cameraPosition[0];
            actorDirection[1] = work->worldY - cameraPosition[1];
            actorDirection[2] = work->worldZ - cameraPosition[2];
            magnitude = vec3Length(actorDirection);
            magnitude = vec3Length(viewDirection) * magnitude;
            angle = acos(njInnerProduct(viewDirection, actorDirection) / magnitude);
            angle = bStatusPanelAngleToDegrees * (s32)(bStatusPanelRadiansToAngle * angle);
            if (angle <= bStatusPanelViewAngleLimit) inView = 1;
            else inView = 0;
        }
        if (inView != 1 &&
            (!(work->flags & 0x40000000) || work->actorCategory == 1) &&
            !(work->flags & 0x3FE00000) && work->actorAlive != 0) {
            work->flags |= 0x80000000;
            if (work->flags & 0x40000000) work->task->unk19[0] = 1;
            break;
        }
        position[0] = work->worldX;
        position[1] = work->worldY + work->modelHeight * bStatusPanelHeightOffsetScale;
        position[2] = work->worldZ;
        njProjectScreen(0, position, screen);
        screenX = (s32)(f32)floor(screen[0]);
        screenY = (s32)(f32)floor(screen[1]);
        if (positionMode == 1) screenY -= (iconCount >> 2) * 24 + 8;
        if (((work->flags & 0x40000000) && work->actorCategory != 1) ||
            (work->flags & 0x3FE00000) || work->actorAlive == 0) {
            if (screenY > 400) screenY = 400;
            else if (screenY < 96) screenY = 96;
        } else {
            if (screenY > 400 && screenY < 500) screenY = 400;
        }
        work->screenX = (s16)(screenX - 48);
        work->screenY = screenY;
        bStatusPanelResolveOverlap(work);
        if ((work->flags & 0x40000000) || work->flags != 0 || work->actorAlive == 0) {
            if (work->screenX <= bStatusPanelZero) work->screenX = bStatusPanelZero;
            else if (work->screenX >= bStatusPanelRightClamp) work->screenX = bStatusPanelRightClamp;
        } else {
            if (bStatusPanelLeftOffscreenLimit <= work->screenX && work->screenX <= bStatusPanelZero)
                work->screenX = bStatusPanelZero;
            else if (bStatusPanelRightClamp <= work->screenX && work->screenX <= bStatusPanelScreenWidth)
                work->screenX = bStatusPanelRightClamp;
        }
        break;
    case 2:
        if (work->actorId < 4) {
            screenY = work->actorId * 40 + 74;
            if (work->actorId == lbl_8034732C && lbl_80347328 != work->actorId) work->visible = 0;
        } else {
            screenY = 74;
            for (listIndex = 0; listIndex < work->actorId - 4; listIndex++) {
                bStatusPanelWork *other = bStatusPanels[listIndex + 4];
                if (other == 0) screenY += 30;
                else if (other->actorCategory == 3) screenY += 38;
                else screenY += 30;
            }
        }
        work->screenX = bStatusPanelSelectionListX;
        work->screenY = screenY;
        break;
    }
    work->panelX = work->screenX;
    work->panelY = work->screenY;
    if (work->visible == 0) {
        work->screenX = bStatusPanelZero;
        work->screenY = bStatusPanelZero;
        work->unk60 = bStatusPanelZero;
        work->screenVelocityY = bStatusPanelZero;
        work->amount = 0;
    }
}

u8 bStatusPanelBuildIconEntries(bStatusPanelWork *work, s32 showStatusIcons)
{
    bStatusPanelIconEntry *entries = work->icons;
    s16 state = 0;
    u8 count = 0;
    u8 iconIndex;
    u16 iconMask;
    if (showStatusIcons != 0) {
        if (work->actorId < 4 && work->actorAlive == 0) work->statusIconMask &= 2;
        if (work->displayMode != 4 && work->displayMode != 5) iconMask = work->statusIconMask;
        else {
            iconMask = work->addedIconMask;
            if (iconMask != 0) state = 1;
        }
#define ADD_ICON(bit, index) \
        if (iconMask & (bit)) { \
            entries[count].textureIndex = (index); \
            if (work->removedIconMask & (bit)) { \
                entries[count].alpha = work->removedIconAlpha; \
                entries[count].state = 2; \
            } else { \
                entries[count].alpha = 255; \
                entries[count].state = state; \
            } \
            count++; \
            if (count >= 8) return 8; \
        }
        ADD_ICON(0x001, 0);
        ADD_ICON(0x002, 1);
        ADD_ICON(0x004, 2);
        ADD_ICON(0x008, 3);
        ADD_ICON(0x010, 4);
        ADD_ICON(0x020, 5);
        ADD_ICON(0x040, 6);
        ADD_ICON(0x080, 7);
        ADD_ICON(0x100, 8);
        ADD_ICON(0x200, 9);
        ADD_ICON(0x400, 10);
#undef ADD_ICON
    } else {
        entries[0].textureIndex = 11;
        entries[0].alpha = 255;
        entries[0].state = 3;
        count = 1;
    }
    for (iconIndex = count; iconIndex < 8; iconIndex++) entries[iconIndex].textureIndex = -1;
    if (work->removedIconAlpha <= 0) work->removedIconMask = 0;
    return count;
}

/* [V] Large state update: each mode, early return and timer path follows the
 * reference; the only assembly primitive below implements GQR5 conversion. */
/* NON_MATCHING: bStatusPanelTask - State-machine locals and FP/stack allocation differ after signed-width, quantized-conversion and inline/compiler probes; all modes and timer/fade exits reviewed. */
void bStatusPanelTask(UnkTask *task)
{
    bStatusPanelWork *work = task->unk24;
    s32 currentHp = 0;
    s32 positionMode;
    u8 iconCount;
    UnkTask *actorTask;
    f32 hpDifference;
    f32 vector[3], screen[2];
    s16 x, y, right, bottom;
    switch (task->unk19[0]) {
    case 1:
        work->flags &= ~0x40000000;
        return;
    case 2:
        task->unk18 |= 0x40;
        return;
    }
    task->unk20 = work->priority;
    if (work->effectWatchdogActive == 0) {
        if (work->flags & 0x3FC00000) {
            work->effectWatchdogActive = 1;
            work->effectWatchdogFrames = 300;
        }
    } else {
        if (!(work->flags & 0x3FC00000) || work->actorAlive == 0) {
            work->effectWatchdogActive = 0;
        } else {
            work->effectWatchdogFrames--;
            if (work->effectWatchdogFrames < 0) {
                work->flags &= ~0x3FE00000;
                work->effectWatchdogActive = 0;
            }
        }
    }
    if (work->flags & 0x00200000) {
        work->effectWatchdogActive = 0;
        work->effectHoldFrames--;
        if (work->effectHoldFrames < 0) work->flags &= ~0x3FE00000;
    }
    positionMode = work->displayMode == 2 ? 2 : 0;
    if (work->displayMode != 9) {
        iconCount = bStatusPanelBuildIconEntries(work, 1);
        if (work->displayMode == 5 || work->displayMode == 3 || work->displayMode == 7 || work->displayMode == 10) {
            iconCount = 0;
        } else if (work->displayMode != 2 && iconCount != 0) {
            f32 priority = bStatusPanelIconPriority - bStatusPanelActorPriorityStep * work->actorId;
            if (bStatusPanels[work->actorId] != 0) bStatusPanels[work->actorId]->priority = priority;
        } else {
            f32 priority = bStatusPanelDefaultPriority - bStatusPanelActorPriorityStep * work->actorId;
            if (bStatusPanels[work->actorId] != 0) bStatusPanels[work->actorId]->priority = priority;
        }
    } else {
        bStatusPanelBuildIconEntries(work, 0);
        iconCount = 0;
    }
    if (work->actorId >= 4 && bActorTaskExistsById(work->actorId) == 0 && work->displayedHp == bStatusPanelZero)
        work->actorAlive = 0;
    if (work->actorId < 4 || work->actorAlive != 0) {
        actorTask = bActorGetTaskByIdOrDefault((s8)work->actorId);
        if (actorTask == 0) return;
        work->worldX = F32(actorTask->unk24, 0x1C);
        work->worldY = F32(actorTask->unk24, 0x20);
        work->worldZ = F32(actorTask->unk24, 0x24);
        if (lbl_80347394 == 0) {
            currentHp = S32(lbl_80309DE4[work->actorId], 0x14);
            if (currentHp > work->maxHp) currentHp = work->maxHp;
        } else currentHp = 255;
        if (lbl_8034733C == 6 && work->amount != 0 && currentHp == work->targetHp &&
            work->hpAnimationPhase == 0 && work->overrideHpActive == 0) {
            if (work->amountTint == 1) {
                currentHp -= work->amount;
                if (currentHp < 0) currentHp = 0;
                work->overrideHp = currentHp;
                work->overrideHpActive = 1;
            } else if (work->amountTint == 2) {
                currentHp += work->amount;
                if (currentHp > work->maxHp) currentHp = work->maxHp;
                work->overrideHp = currentHp;
                work->overrideHpActive = 1;
            }
        }
        if (work->actorId < 4) {
            if (currentHp > 0) work->actorAlive = 1;
            else work->actorAlive = 0;
        }
        switch (work->displayMode) {
        case 3: case 4: case 5: case 6: case 8:
            if (work->visible == 1) {
                if (work->overrideHpActive == 1) currentHp = work->overrideHp;
                if (work->targetHp != currentHp) {
                    if (work->targetHp > currentHp) work->hpAnimationPhase = 1;
                    else if (work->targetHp < currentHp) work->hpAnimationPhase = 2;
                    hpDifference = (f32)__fabs((f32)(work->targetHp - currentHp));
                    work->hpStep = fn_800290A8_Q5(hpDifference) / bStatusPanelHpAnimationFrames;
                    work->targetHp = currentHp;
                }
            } else {
                work->overrideHpActive = 0;
                work->hpAnimationPhase = 0;
            }
            break;
        default:
            if (work->visible == 0) {
                work->overrideHpActive = 0;
                work->hpAnimationPhase = 0;
            }
        }
    }
    bStatusPanelUpdatePosition(work, positionMode, iconCount);
    if (work->actorAlive == 0) currentHp = 0;
    switch (work->displayMode) {
    case 3: case 4: case 5: case 6: case 8:
        if ((work->displayMode == 6 || work->displayMode == 8) && work->amount == 0)
            sprintf(work->amountText, bStatusPanelEmptyText);
        else sprintf(work->amountText, bStatusPanelAmountFormat, work->amount);
        if (work->visible == 1) {
            if (work->hpAnimationPhase == 1) {
                work->displayedHp -= work->hpStep;
                if (work->displayedHp <= (f32)currentHp) {
                    work->displayedHp = currentHp;
                    work->hpAnimationPhase = 10;
                }
            } else if (work->hpAnimationPhase == 2) {
                work->displayedHp += work->hpStep;
                if (work->displayedHp > (f32)currentHp) {
                    work->displayedHp = currentHp;
                    work->hpAnimationPhase = 10;
                }
            }
        }
        break;
    case 10:
        sprintf(work->amountText, bStatusPanelAmountFormat, work->amount);
        work->amountTint = 3;
        if (work->visible == 1 && work->displayedHp != (f32)work->targetHp) work->displayedHp = work->targetHp;
        break;
    default:
        sprintf(work->amountText, bStatusPanelEmptyText);
        if (work->visible == 1 && work->displayedHp != (f32)work->targetHp) work->displayedHp = work->targetHp;
    }
    work->hpFill = work->displayedHp / work->maxHp;
    if (work->visible == 1 && (work->flags & 0x80000000) &&
        ((work->flags & 0x20000000) || (work->flags & 0x08000000) ||
         (work->flags & 0x02000000) || (work->flags & 0x00800000))) {
        work->flags &= ~0x20000000;
        work->flags &= ~0x08000000;
        work->flags &= ~0x02000000;
        work->flags &= ~0x00800000;
        if (work->removedIconMask != 0) {
            work->removedIconAlpha = 0;
            work->statusIconMask &= ~work->removedIconMask;
            work->removedIconMask = 0;
            iconCount = bStatusPanelBuildIconEntries(work, 1);
        }
    }
    if (work->visible == 1 && !(work->flags & 0x80000000)) {
        if (work->fadeMode == 0) {
            work->alpha = 255;
        } else {
            if (work->fadeDelay > 0) {
                work->fadeDelay--;
                if (work->fadeMode == 1) work->alpha = 0;
                else work->alpha = 255;
            } else {
                if (work->fadeMode == 1) {
                    work->fadeAlpha = (s16)(work->fadeAlpha + (f32)floor((f32)(256 / work->fadeFrames)));
                    if (work->fadeAlpha >= 255) {
                        work->fadeAlpha = 255;
                        work->fadeMode = 0;
                    }
                } else {
                    work->fadeAlpha = (s16)(work->fadeAlpha - (f32)floor((f32)(256 / work->fadeFrames)));
                    if (work->fadeAlpha <= 0) {
                        work->fadeAlpha = 0;
                        work->fadeMode = 0;
                        work->visible = 0;
                        if (work->flags & 0x40000000) task->unk19[0] = 1;
                    }
                }
                work->alpha = work->fadeAlpha;
                work->icons[0].alpha = work->fadeAlpha;
                work->icons[1].alpha = work->fadeAlpha;
                work->icons[2].alpha = work->fadeAlpha;
                work->icons[3].alpha = work->fadeAlpha;
                work->icons[4].alpha = work->fadeAlpha;
                work->icons[5].alpha = work->fadeAlpha;
                work->icons[6].alpha = work->fadeAlpha;
                work->icons[7].alpha = work->fadeAlpha;
            }
        }
        work->panelDepth = work->priority;
        work->panelTextureList = work->nameTextureList;
        work->panelTextureIndex = work->nameTextureIndex;
#ifdef PORT_GUEST
        /* the port: the target's panel (mode 2, at a fixed place) at the edge of the picture on its side */
        s32 anchor = work->displayMode == 2 ? (fn_800290A8_Q5(work->panelX) < 320 ? -100 : 100) : 0;
        if (anchor) port_hud_anchor(anchor);
#endif
        hudDrawStatusPanel(work, bStatusPanelTextureLists[0], work->displayMode);
        if (work->displayMode == 2) {
            x = fn_800290A8_Q5(work->panelX);
            y = fn_800290A8_Q5(work->panelY - bStatusPanelSelectionTopOffset);
            right = x + 128;
            if (iconCount == 0) {
                if (work->actorCategory == 1 || work->actorCategory == 3) bottom = y + 48;
                else bottom = y + 40;
            } else {
                s32 rows = 2;
                if (iconCount < 8) rows = (iconCount >> 2) + 1;
                bottom = y + rows * 24 + 24;
            }
            bStatusPanelDrawActorList(work->actorId < 4 ? 0 : 1);
            bStatusPanelDrawSelectionHighlight(x, y, right, bottom, work->actorId < 4 ? 0 : 1);
            vector[0] = work->worldX;
            vector[1] = work->worldY + work->modelHeight * bStatusPanelHalf;
            vector[2] = work->worldZ;
            njProjectScreen(0, vector, screen);
#ifdef PORT_GUEST
            /* the line from the panel, moved with it, to the actor, where the console puts it */
            port_hud_anchor(0);
            bStatusPanelDrawSelectionLink(fn_800290A8_Q5(work->panelX) + port_hud_shift(anchor), (s32)work->panelY,
                        (s32)screen[0], (s32)screen[1], work->actorId < 4 ? 0 : 1);
#else
            bStatusPanelDrawSelectionLink(fn_800290A8_Q5(work->panelX), (s32)work->panelY,
                        (s32)screen[0], (s32)screen[1], work->actorId < 4 ? 0 : 1);
#endif
        }
    }
    if (!(work->flags & 0x08000000) && !(work->flags & 0x04000000) && work->removedIconMask != 0) {
        work->removedIconAlpha = 0;
        work->statusIconMask &= ~work->removedIconMask;
        work->removedIconMask = 0;
    }
}

void bStatusPanelInitResources(void)
{
    void *resource;
    void *savedResource = PTR(lbl_803098C8, 0x40C);
    s32 actorId;
    if (savedResource == 0) {
        bAcquireMldResourceByName(bStatusPanelResourceDirectory, bStatusPanelResourceFilename, &resource);
    } else {
        memSetAllocationCategory(0, savedResource);
        bAcquireMldResourceWithData(bStatusPanelResourceDirectory, bStatusPanelResourceFilename, &resource, savedResource);
        PTR(lbl_803098C8, 0x40C) = 0;
    }
    bStatusPanelTextureLists[0] = PTR(PTR(PTR(resource, 8), 4), 0x20);
    texLoadTexList(bStatusPanelTextureLists[0]);
    for (actorId = 0; actorId < 12; actorId++) bStatusPanels[actorId] = 0;
}

/* NON_MATCHING: bStatusPanelDrawSelectionLink - Signed-coordinate conversion scratch slots remain swapped after bounded permutation and three manual probes; vertex values and order agree. */
void bStatusPanelDrawSelectionLink(s16 panelX, s16 panelY, s16 actorX, s16 actorY, s32 side)
{
    bStatusPanelDrawState state;
    bStatusPanelVertex vertices[3];
    f32 points[4];
    u32 color;
    s32 translucent;
    f32 depth;
    drawStateInitDefault(&state);
    state.blendSource = 8;
    state.blendDestination = 10;
    color = side == 0 ? 0x0032FF32 : 0x00FF9632;
    color |= (u32)bStatusPanelHighlightAlpha << 24;
    translucent = colorIsTranslucent(color);
    depth = priorityToDepth(bStatusPanelMinusOne);
    if ((f32)__fabs((f32)(panelX - actorX)) > bStatusPanelSelectionTopOffset) {
        f32 y0 = panelY;
        f32 x0 = panelX;
        f32 x1 = actorX;
        f32 y1 = actorY;
        vertices[0].x = x0;
        vertices[0].y = y0;
        vertices[0].z = depth;
        vertices[0].color = color;
        vertices[1].x = x1;
        vertices[1].y = y1;
        vertices[1].z = depth;
        vertices[1].color = color;
        vertices[2].x = x0;
        vertices[2].y = y0 - bStatusPanelSelectionTopOffset;
        vertices[2].z = depth;
        vertices[2].color = color;
        fn_80290ED4(vertices, 3, translucent);
    } else {
        points[0] = panelX;
        points[1] = panelY;
        points[2] = actorX;
        points[3] = actorY;
        fn_8028A058(color, translucent, bStatusPanelOne);
        fn_80289B70(points, 2, depth);
        fn_8028A054();
    }
    drawStatePop(0);
}

/* NON_MATCHING: bStatusPanelDrawSelectionHighlight - Quantized-load and FP-rounding schedule differs after scalar-cast and GQR5-load probes; alpha limits, vertex order and state-stack failure path agree. */
void bStatusPanelDrawSelectionHighlight(s16 left, s16 top, s16 right, s16 bottom, s32 side)
{
    s16 points[4];
    bStatusPanelDrawState state;
    bStatusPanelVertex vertices[4];
    u32 color;
    s32 translucent;
    f32 depth;
    f32 x0, y0, x1, y1;
    points[0] = left;
    points[1] = top;
    points[2] = right;
    points[3] = bottom;
    drawStateInitDefault(&state);
    state.blendSource = 8;
    state.blendDestination = 10;
    if (drawStatePush(&state) != 0) {
        if (bStatusPanelHighlightFadingOut != 0) {
            bStatusPanelHighlightAlpha -= 3;
            if (bStatusPanelHighlightAlpha <= 10) {
                bStatusPanelHighlightAlpha = 10;
                bStatusPanelHighlightFadingOut = 0;
            }
        } else {
            bStatusPanelHighlightAlpha += 3;
            if (bStatusPanelHighlightAlpha >= 100) {
                bStatusPanelHighlightAlpha = 100;
                bStatusPanelHighlightFadingOut = 1;
            }
        }
        color = side == 0 ? 0x0032FF32 : 0x00FF9632;
        color |= (u32)bStatusPanelHighlightAlpha << 24;
        translucent = colorIsTranslucent(color);
        depth = priorityToDepth(bStatusPanelMinusOne);
        x0 = fn_800290A8_Q5L(&points[0]);
        y0 = fn_800290A8_Q5L(&points[1]);
        y1 = fn_800290A8_Q5L(&points[3]);
        x1 = fn_800290A8_Q5L(&points[2]);
        vertices[0].x = x0;
        vertices[0].y = y0;
        vertices[0].z = depth;
        vertices[0].color = color;
        vertices[1].x = x0;
        vertices[1].y = y1;
        vertices[1].z = depth;
        vertices[1].color = color;
        vertices[2].x = x1;
        vertices[2].y = y0;
        vertices[2].z = depth;
        vertices[2].color = color;
        vertices[3].x = x1;
        vertices[3].y = y1;
        vertices[3].z = depth;
        vertices[3].color = color;
        fn_80290ED4(vertices, 4, translucent);
        drawStatePop(0);
    }
}

/* NON_MATCHING: bStatusPanelDrawActorList - Loop allocation and palette/material branches differ after shared/nested fallback, return-width and compiler probes; sentinels and draw-depth arguments reviewed. */
void bStatusPanelDrawActorList(s32 side)
{
    bStatusPanelDrawState state;
    f32 position[4];
    f32 coordinates[8];
    f32 advance, width, uvSize;
    s32 firstActor, endActor, actorId;
    s16 frameTextureIndex;
    s32 attribute;
    u32 color;
    bStatusPanelWork *work;
    drawStateInitDefault(&state);
    if (drawStatePush(&state) == 0) return;
    if (side == 0) { firstActor = 0; endActor = 4; }
    else { firstActor = 4; endActor = 12; }
    position[0] = bStatusPanelActorListTop;
    advance = bStatusPanelZero;
    for (actorId = firstActor; actorId < endActor; actorId++) {
        if (lbl_80309DCC[actorId] == -1) continue;
        position[0] += advance;
        work = bStatusPanels[actorId];
        if (work->actorCategory == 1 || work->actorCategory == 3) {
            position[1] = bStatusPanelLargeFrameHeight + position[0];
            position[2] = bStatusPanelLargeFrameLeft;
            if (actorId < 4) advance = bStatusPanelPartyListSpacing;
            else advance = bStatusPanelLargeEnemyListSpacing;
            if (lbl_80309DCC[actorId] == -3) continue;
            coordinates[0] = bStatusPanelZero;
            coordinates[1] = bStatusPanelZero;
            coordinates[2] = bStatusPanelZero;
            coordinates[3] = bStatusPanelHalf;
            coordinates[4] = bStatusPanelHalf;
            coordinates[5] = bStatusPanelZero;
            coordinates[6] = bStatusPanelHalf;
            coordinates[7] = bStatusPanelHalf;
            width = bStatusPanelLargeNameUvSize;
            uvSize = bStatusPanelOne;
            frameTextureIndex = bTextureFindIndexByPrefix(bStatusPanelTextureLists[0], bStatusPanelTextureTags[3]);
        } else {
            position[1] = bStatusPanelIconHeight + position[0];
            position[2] = bStatusPanelSmallFrameLeft;
            advance = bStatusPanelSmallEnemyListSpacing;
            if (lbl_80309DCC[actorId] == -3) continue;
            width = bStatusPanelSmallNameUvSize;
            uvSize = bStatusPanelSmallOverlayUvSize;
            coordinates[0] = bStatusPanelLargeNameUvSize;
            coordinates[1] = bStatusPanelZero;
            coordinates[2] = bStatusPanelLargeNameUvSize;
            coordinates[3] = width;
            coordinates[4] = bStatusPanelSmallFrameRightUv;
            coordinates[5] = bStatusPanelZero;
            coordinates[6] = bStatusPanelSmallFrameRightUv;
            coordinates[7] = width;
            frameTextureIndex = bTextureFindIndexByPrefix(bStatusPanelTextureLists[0], bStatusPanelTextureTags[4]);
        }
        position[3] = bStatusPanelActorListRight;
        if (lbl_80309DCC[actorId] == -2) {
            fn_80299040(bStatusPanelTextureLists[0]);
            texSelectIndexClamped(bStatusPanelTextureLists[0], bTextureFindIndexByPrefix(bStatusPanelTextureLists[0], bStatusPanelTextureTags[2]));
            bStatusPanelDrawTexturedQuad(position, coordinates, 0xFEFFFFFF, priorityToDepth(bStatusPanelBackdropPriority));
        }
        fn_80299040(bStatusPanelTextureLists[0]);
        texSelectIndexClamped(bStatusPanelTextureLists[0], frameTextureIndex);
        if (side == 0) attribute = S8(lbl_80309DE4[actorId], 0x100);
        else attribute = S8(PTR(lbl_80309DE4[actorId], 0x110), 0x17);
        if (attribute > 5 || attribute < 0) attribute = 5;
        color = bStatusPanelAttributeColors[attribute][lbl_80309DCC[actorId] == -2 ? 0 : 1];
        coordinates[0] = bStatusPanelZero;
        coordinates[1] = bStatusPanelZero;
        coordinates[2] = bStatusPanelZero;
        coordinates[3] = uvSize;
        coordinates[4] = uvSize;
        coordinates[5] = bStatusPanelZero;
        coordinates[6] = uvSize;
        coordinates[7] = uvSize;
        bStatusPanelDrawTexturedQuad(position, coordinates, color, priorityToDepth(bStatusPanelAttributePriority[0]));
        if (bStatusPanels[actorId] != 0) {
            if (bStatusPanels[actorId]->nameTextureList != 0) {
                fn_80299040(bStatusPanels[actorId]->nameTextureList);
                texSelectIndexClamped(bStatusPanels[actorId]->nameTextureList, bStatusPanels[actorId]->nameTextureIndex);
            } else {
                fn_80299040(bStatusPanels[0]->nameTextureList);
                texSelectIndexClamped(bStatusPanels[0]->nameTextureList, bStatusPanels[0]->nameTextureIndex);
            }
        } else {
            fn_80299040(bStatusPanels[0]->nameTextureList);
            texSelectIndexClamped(bStatusPanels[0]->nameTextureList, bStatusPanels[0]->nameTextureIndex);
        }
        color = 0xFFFFFFFF;
        if (lbl_80309DCC[actorId] == -2) color = 0xFE808080;
        coordinates[0] = bStatusPanelZero;
        coordinates[1] = bStatusPanelZero;
        coordinates[2] = bStatusPanelZero;
        coordinates[3] = width;
        coordinates[4] = width;
        coordinates[5] = bStatusPanelZero;
        coordinates[6] = width;
        coordinates[7] = width;
        bStatusPanelDrawTexturedQuad(position, coordinates, color, priorityToDepth(bStatusPanelIconPriority));
    }
    drawStatePop(0);
}

/* [V] The compiler owns the leading signed-integer conversion bias. Named
 * numeric constants below supply the rest of the original .sdata2 contribution. */
#define C(name, value) __declspec(section ".sdata2") const f32 name = value
C(bStatusPanelDefaultPriority, -1.1f);
C(bStatusPanelFallbackHp, 255.0f);
C(bStatusPanelDefaultModelHeight, 10.0f);
C(bStatusPanelAngleToDegrees, 0.0054931640625f);
C(bStatusPanelRadiansToAngle, 10430.381f);
C(bStatusPanelViewAngleLimit, 90.0f);
C(bStatusPanelOverlapWidth, 96.0f);
C(bStatusPanelIconHeight, 24.0f);
C(bStatusPanelZero, 0.0f);
C(bStatusPanelOne, 1.0f);
C(bStatusPanelMinusOne, -1.0f);
C(bStatusPanelHeightOffsetScale, 0.25f);
C(bStatusPanelRightClamp, 544.0f);
C(bStatusPanelLeftOffscreenLimit, -96.0f);
C(bStatusPanelScreenWidth, 640.0f);
C(bStatusPanelSelectionListX, 502.0f);
C(bStatusPanelIconPriority, -2.0f);
C(bStatusPanelActorPriorityStep, 0.1f);
C(bStatusPanelHpAnimationFrames, 20.0f);
__declspec(section ".sdata2") const char bStatusPanelEmptyText[4] = "";
__declspec(section ".sdata2") const char bStatusPanelAmountFormat[4] = "%d";
C(bStatusPanelSelectionTopOffset, 16.0f);
C(bStatusPanelHalf, 0.5f);
C(bStatusPanelActorListTop, 74.0f);
C(bStatusPanelLargeFrameLeft, 598.0f);
C(bStatusPanelLargeFrameHeight, 32.0f);
C(bStatusPanelPartyListSpacing, 40.0f);
C(bStatusPanelLargeEnemyListSpacing, 38.0f);
C(bStatusPanelLargeNameUvSize, 0.5019608f);
C(bStatusPanelSmallFrameLeft, 606.0f);
C(bStatusPanelSmallEnemyListSpacing, 30.0f);
C(bStatusPanelSmallNameUvSize, 0.37647063f);
C(bStatusPanelSmallOverlayUvSize, 0.75294125f);
C(bStatusPanelSmallFrameRightUv, 0.87843144f);
C(bStatusPanelActorListRight, 630.0f);
C(bStatusPanelBackdropPriority, -1.3f);
__declspec(section ".sdata2") const f32 bStatusPanelAttributePriority[2] = {-1.5f, 0.0f};
