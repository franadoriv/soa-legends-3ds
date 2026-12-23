#include "game/ship_battle/sb_status_panel_and_impact.h"
#include "game/memory.h"

typedef struct sbStatusIconMldRecord { u8 unk0[0x20]; void *textures; } sbStatusIconMldRecord;
typedef struct sbStatusIconMldResource { u32 unk0; sbStatusIconMldRecord *records; } sbStatusIconMldResource;
typedef struct sbStatusPanelVertex { f32 x, y, z, u, v; u32 color; } sbStatusPanelVertex;
typedef struct sbStatusPanelDrawState { u8 unk0[0x28]; } sbStatusPanelDrawState;

extern UnkTask *lbl_803475A8;
extern void *memset(void *out, s32 value, u32 size);
extern s32 sprintf(char *out, const char *format, ...);
extern double __fabs(double value);
extern double floor(double value);
extern void sbHudResultsRequestDestroy(void);
extern void texLoadTexList(void *resource);
extern void texListRelease(void *resource, s32 mode);
extern sbStatusIconMldResource *mldLoadFile(const char *path);
extern void hudDrawStatusPanel(sbStatusPanelWork *work, void *resource, s16 mode);
#ifdef PORT_GUEST
extern void port_hud_anchor(s32 percent);
s32 sbStatusPanelAnchor(const void *panel);
#endif
extern void drawStateInitDefault(sbStatusPanelDrawState *state);
extern s32 drawStatePush(sbStatusPanelDrawState *state);
extern void drawStatePop(s32 state);
extern void fn_80299040(void *resource);
extern s32 texFindIndexByNamePrefix(void *resource, const char *name);
extern void textureSelectClampedIndex(void *resource, s32 index);
extern f32 priorityToDepth(f32 depth);
extern void fn_80291064(sbStatusPanelVertex *vertices, s32 count, s32 visible);

const char lbl_802B3F50[9] = "ts001010";
const char lbl_802B3F5C[9] = "ts001033";
const char sbStatusPanelDefaultPortraitTextureName[9] = "ts001020";
const char sbStatusPanelPortraitOverlayTextureName[9] = "ts001026";
const char lbl_802B3F80[9] = "ts001027";
const char sbStatusPanelResourcePath[19] = "/field/stsicon.mld";
const char *sbStatusPanelTextureNames[5] = {lbl_802B3F50, lbl_802B3F5C, sbStatusPanelDefaultPortraitTextureName, sbStatusPanelPortraitOverlayTextureName, lbl_802B3F80};
UnkTask *sbStatusPanelTasks[8];
sbStatusPanelWork *sbStatusPanelWorkSlots[8];
void *sbStatusPanelActiveTextures;
void *sbStatusPanelOwnedTextures;
sbStatusIconMldResource *sbStatusPanelActiveResource;
sbStatusIconMldResource *sbStatusPanelOwnedResource;
extern const char sbStatusPanelEmptyText[4], sbStatusPanelHpDeltaFormat[3];
extern const f32 sbStatusPanelOverlayUvConstants[2];

#define SLOT(index) (sbStatusPanelWorkSlots[(index)])

#pragma dont_inline on

void sbActivateWeaponImpactTrigger(sbWeaponImpactTrigger *trigger, sbImpactVector3 *point, sbImpactAngles3 *angles)
{
    trigger->active = 1;
    trigger->position.x = point->x; trigger->position.y = point->y; trigger->position.z = point->z;
    trigger->angles.x = angles->x; trigger->angles.y = angles->y; trigger->angles.z = angles->z;
}

void sbResetWeaponImpactTrigger(sbWeaponImpactTrigger *trigger)
{
    trigger->active = 0;
    trigger->firedThisUpdate = trigger->fired = 0;
}

void sbUpdateWeaponImpactTrigger(sbWeaponImpactTrigger *trigger)
{
    s32 value;
    sbImpactRequests *link = trigger->requests;
    sbImpactCommand *entry;
    sbImpactProjectileWorkView *parent;
    trigger->firedThisUpdate = 0;
    if (trigger->active == 0) return;
    entry = &trigger->control->commands[trigger->slotIndex];
    if (entry->enabled == 0) return;
    parent = trigger->projectileTask->unk24;
    if (parent->shotComplete == 0) return;
    if (trigger->fired != 0) return;
    trigger->fired = 1;
    trigger->firedThisUpdate = 1;
    if (entry->commandIndex == -1) {
        link->reactionRequested |= 1;
        value = entry->unkC;
        if (value >= 0 && value <= 6) {
            link->unk0 = link->unk0 > value ? link->unk0 : value;
            parent = trigger->projectileTask->unk24;
            if (parent->specialImpact != 0) link->pendingSoundId = trigger->specialPresentationId;
            else link->pendingSoundId = trigger->normalPresentationId;
        }
        link->unkA = 1;
    } else {
        link->reactionRequested |= 1;
        if (link->commandSoundLatched == 0) {
            link->commandSoundPending = 1;
            link->soundCommandIndex = entry->commandIndex;
        }
        link->commandSoundLatched = 1;
    }
}

void sbBindWeaponImpactTrigger(sbWeaponImpactTrigger *trigger, sbImpactRequests *link, s32 slotIndex, s32 normalPresentationId, s32 specialPresentationId, sbImpactControl *control, UnkTask *projectileTask)
{
    trigger->requests = link; trigger->slotIndex = slotIndex; trigger->control = control;
    trigger->normalPresentationId = normalPresentationId; trigger->specialPresentationId = specialPresentationId; trigger->projectileTask = projectileTask;
}

void sbFreeWeaponImpactTrigger(sbWeaponImpactTrigger *trigger) { memFree(trigger); }

sbWeaponImpactTrigger *sbCreateWeaponImpactTrigger(void)
{
    sbWeaponImpactTrigger *trigger = fn_801E1A74(1, 0x54);
    memset(trigger, 0, 0x54);
    return trigger;
}

void sbStatusPanelApplyHpDelta(s16 panelIndex, s32 hpDelta)
{
    if (SLOT(panelIndex) != 0) {
        if (hpDelta == 0) SLOT(panelIndex)->hpChangeTint = 0;
        else if (hpDelta < 0) SLOT(panelIndex)->hpChangeTint = 1;
        else if (hpDelta > 0) SLOT(panelIndex)->hpChangeTint = 2;
        SLOT(panelIndex)->targetHp = SLOT(panelIndex)->currentHp + hpDelta;
        if (SLOT(panelIndex)->targetHp >= SLOT(panelIndex)->maxHp) SLOT(panelIndex)->targetHp = SLOT(panelIndex)->maxHp;
        else if (SLOT(panelIndex)->targetHp <= 0) SLOT(panelIndex)->targetHp = 0;
        SLOT(panelIndex)->hpDeltaMagnitude = (s32)(f32)__fabs((f32)hpDelta);
        switch (SLOT(panelIndex)->mode) {
        case 3: case 4: case 6: case 8: case 10: SLOT(panelIndex)->flags |= 0x800000; break;
        }
    }
}

void sbStatusPanelClearConditions(s16 panelIndex, u16 mask, s32 mode)
{
    if (SLOT(panelIndex) != 0) {
        if (mode == 1) {
            mask &= SLOT(panelIndex)->conditions;
            if (mask != 0) {
                SLOT(panelIndex)->clearingConditions |= mask;
                SLOT(panelIndex)->clearingIconAlpha = 255;
                SLOT(panelIndex)->flags |= 0x08000000;
            }
        } else SLOT(panelIndex)->conditions &= ~mask;
    }
}

void sbStatusPanelAddConditions(s16 panelIndex, u16 mask)
{
    if (SLOT(panelIndex) != 0) {
        SLOT(panelIndex)->flags |= 0x20000000;
        SLOT(panelIndex)->addedConditions = mask;
        SLOT(panelIndex)->conditions |= mask;
    }
}

void sbStatusPanelStartFade(s16 panelIndex, s8 mode, s16 duration, s16 delay)
{
    sbStatusPanelWork *work = SLOT(panelIndex);
    if (work != 0 && !(work->flags & 0x40000000)) {
        switch (mode) {
        case 1:
            if (work->visible == 0) {
                work->visible = 1; work->fadeMode = 1; work->fadeAlpha = 0;
                work->fadeDuration = duration; work->fadeDelay = delay;
            }
            break;
        case 3:
            if (work->visible == 1 && panelIndex >= 4) work->flags |= 0x40000000;
            /* fall through */
        case 2:
            if (work->visible == 1) {
                work->fadeMode = 2; work->fadeAlpha = 255;
                work->fadeDuration = duration; work->fadeDelay = delay;
            }
            break;
        }
    }
}

void sbStatusPanelSetMode(s16 panelIndex, s16 mode)
{
    if (SLOT(panelIndex) != 0) {
        SLOT(panelIndex)->mode = mode;
        if (mode == 9) SLOT(panelIndex)->flags |= 0x02000000;
    }
}
void sbStatusPanelHide(s16 panelIndex)
{
    if (SLOT(panelIndex) != 0 && !(SLOT(panelIndex)->flags & 0x40000000)) {
        SLOT(panelIndex)->visible = 0; SLOT(panelIndex)->addedConditions = 0; SLOT(panelIndex)->conditions = 0;
    }
}
void sbStatusPanelShow(s16 panelIndex)
{
    if (SLOT(panelIndex) != 0) { SLOT(panelIndex)->visible = 1; SLOT(panelIndex)->fadeAlpha = 255; }
}

void sbStatusPanelCreate(sbStatusPanelCreateParams *init)
{
    UnkTask *task = 0;
    sbStatusPanelWork *work;
    s32 initialHp;
    f32 initialHpFloat;
    /* [V] The original requires an empty slot: otherwise task remains null. */
    if (SLOT(init->panelIndex) == 0) {
        task = taskCreateAfterCurrent(lbl_803475A8, sbStatusPanelTask);
        task->unk24 = fn_801E1C7C(0x204);
        memset(task->unk24, 0, 0x204);
        SLOT(init->panelIndex) = task->unk24;
    }
    work = task->unk24;
    work->task = task;
    work->unk4A = 1; work->unk8 = 1; work->panelIndex = init->panelIndex;
    work->visible = 0; work->mode = 1; work->depth = -1.1f; work->fadeAlpha = 255;
    work->maxHp = init->maxHp;
    initialHp = init->currentHp;
    work->initialHp = initialHp;
    initialHpFloat = initialHp;
    work->displayedHp = initialHpFloat;
    work->currentHp = (s32)initialHpFloat;
    work->targetHp = (s32)initialHpFloat;
    work->hpAnimationDirection = 0; work->portraitTextures = init->portraitTextures; work->portraitTextureIndex = init->portraitTextureIndex;
    work->icons[0].panelIndex = init->panelIndex; work->icons[1].panelIndex = init->panelIndex;
    work->icons[2].panelIndex = init->panelIndex; work->icons[3].panelIndex = init->panelIndex;
    work->icons[4].panelIndex = init->panelIndex; work->icons[5].panelIndex = init->panelIndex;
    work->icons[6].panelIndex = init->panelIndex; work->icons[7].panelIndex = init->panelIndex;
    work->icons[8].panelIndex = init->panelIndex;
}

#ifdef PORT_GUEST
/* Where a ship's panel goes in the wider picture (port/host/gfx_fifo.c port_hud_anchor), at the edge on its side; 0 for
 * what is not one of these panels: the battles on foot share what draws on them. */
s32 sbStatusPanelAnchor(const void *panel)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        if (SLOT(i) != 0 && SLOT(i) == panel) return i == 0 ? -100 : 100;
    }
    return 0;
}
#endif

void sbStatusPanelUpdate(UnkTask *task)
{
    sbStatusPanelWork *work = task->unk24;
    s32 enabled = 1;
    if (sbStatusPanelActiveResource == 0) enabled = 0;
    if (work->flags & 0x200000) {
        work->flagHoldFrames--;
        if (work->flagHoldFrames < 0) work->flags &= 0xC01FFFFF;
    }
    if (enabled != 0) sbStatusPanelUpdateIcons(task);
    if (work->panelIndex == 0) { work->x = 42.0f; work->y = 114.0f; }
    else { work->x = 502.0f; work->y = work->panelIndex * 40 + 74; }
    if (enabled != 0) sbStatusPanelUpdateHp(task);
    if (work->visible == 1) {
        sbStatusPanelUpdateFade(task);
        work->drawDepth = work->depth;
        if (enabled != 0) {
            work->drawTextures = work->portraitTextures;
            work->drawTextureIndex = work->portraitTextureIndex;
#ifdef PORT_GUEST
            port_hud_anchor(sbStatusPanelAnchor(work));
#endif
            hudDrawStatusPanel(work, sbStatusPanelActiveTextures, work->mode);
            sbStatusPanelDrawPortrait(work);
#ifdef PORT_GUEST
            port_hud_anchor(0);
#endif
        }
    }
}

void sbStatusPanelTask(UnkTask *task)
{
    sbStatusPanelWork *work = task->unk24;
    switch (task->unk19[0]) {
    case 0:
        if (work->portraitTextures != 0) texLoadTexList(work->portraitTextures);
        task->unk19[0] = 1;
        /* fall through */
    case 1: sbStatusPanelUpdate(task); break;
    case 2:
        if (work->portraitTextures != 0) texListRelease(work->portraitTextures, 1);
        task->unk19[0] = 3;
        /* fall through */
    case 3: {
        u8 flags = task->unk18;
        s32 panelIndex = work->panelIndex;
        task->unk18 = flags | 0x40;
        sbStatusPanelTasks[panelIndex] = 0;
        break;
    }
    }
}

void sbStatusPanelRelease(void)
{
    s32 i;
    sbStatusPanelActiveResource = 0; sbStatusPanelActiveTextures = 0;
    sbHudResultsRequestDestroy();
    for (i = 0; i < 8; i++) if (sbStatusPanelTasks[i] != 0) sbStatusPanelTasks[i]->unk19[0] = 2;
    taskUpdateAll(); taskUpdateAll(); taskUpdateAll();
    taskUpdateAll(); taskUpdateAll(); taskUpdateAll();
    if (sbStatusPanelOwnedResource != 0) {
        texListRelease(sbStatusPanelOwnedTextures, 1);
        sbStatusPanelOwnedTextures = 0;
        memFree(sbStatusPanelOwnedResource);
        sbStatusPanelOwnedResource = 0;
    }
}

void sbStatusPanelInitResources(void)
{
    s32 i;
    sbStatusPanelOwnedResource = mldLoadFile(sbStatusPanelResourcePath);
    sbStatusPanelActiveResource = sbStatusPanelOwnedResource;
    sbStatusPanelOwnedTextures = sbStatusPanelOwnedResource->records->textures;
    sbStatusPanelActiveTextures = sbStatusPanelOwnedTextures;
    texLoadTexList(sbStatusPanelOwnedTextures);
    for (i = 0; i < 8; i++) SLOT(i) = 0;
}

void sbStatusPanelUpdateFade(UnkTask *task)
{
    sbStatusPanelWork *work = task->unk24;
    if (work->fadeMode == 0) work->alpha = 255;
    else {
        if (work->fadeDelay > 0) {
            work->fadeDelay--;
            if (work->fadeMode == 1) work->alpha = 0;
            else work->alpha = 255;
        } else if (work->fadeMode == 1) {
            work->fadeAlpha += (f32)floor((f32)(256 / work->fadeDuration));
            if (work->fadeAlpha >= 255) { work->fadeAlpha = 255; work->fadeMode = 0; }
        } else {
            work->fadeAlpha -= (f32)floor((f32)(256 / work->fadeDuration));
            if (work->fadeAlpha <= 0) { work->fadeAlpha = 0; work->fadeMode = 0; work->visible = 0; }
        }
        work->alpha = work->fadeAlpha;
        work->icons[0].alpha = work->fadeAlpha; work->icons[1].alpha = work->fadeAlpha;
        work->icons[2].alpha = work->fadeAlpha; work->icons[3].alpha = work->fadeAlpha;
        work->icons[4].alpha = work->fadeAlpha; work->icons[5].alpha = work->fadeAlpha;
        work->icons[6].alpha = work->fadeAlpha; work->icons[7].alpha = work->fadeAlpha;
    }
}

void sbStatusPanelUpdateHp(UnkTask *task)
{
    sbStatusPanelWork *work = task->unk24;
    s32 difference;
    if (work->currentHp != work->targetHp && work->hpAnimationDirection == 0) {
        if (work->currentHp > work->targetHp) work->hpAnimationDirection = 1;
        else if (work->currentHp < work->targetHp) work->hpAnimationDirection = 2;
        difference = (s32)(f32)__fabs((f32)(work->currentHp - work->targetHp));
        work->currentHp = work->targetHp;
        work->hpStep = difference / 20.0f;
    }
    switch (work->mode) {
    case 3: case 4: case 6: case 8:
        if ((work->mode == 6 || work->mode == 8) && work->hpDeltaMagnitude == 0) sprintf(work->hpDeltaText, sbStatusPanelEmptyText);
        else sprintf(work->hpDeltaText, sbStatusPanelHpDeltaFormat, work->hpDeltaMagnitude);
        if (work->visible == 1) {
            if (work->hpAnimationDirection == 1) {
                work->displayedHp -= work->hpStep;
                if (work->displayedHp <= (f32)work->targetHp) { work->displayedHp = work->targetHp; work->hpAnimationDirection = 0; }
            } else if (work->hpAnimationDirection == 2) {
                work->displayedHp += work->hpStep;
                if (work->displayedHp >= (f32)work->targetHp) { work->displayedHp = work->targetHp; work->hpAnimationDirection = 0; }
            }
        }
        break;
    case 10:
        sprintf(work->hpDeltaText, sbStatusPanelHpDeltaFormat, work->hpDeltaMagnitude);
        work->hpChangeTint = 3;
        break;
    default: sprintf(work->hpDeltaText, sbStatusPanelEmptyText); break;
    }
    work->hpRatio = work->displayedHp / work->maxHp;
}

__declspec(section ".sdata2") const char sbStatusPanelEmptyText[4] = "";
__declspec(section ".sdata2") const char sbStatusPanelHpDeltaFormat[3] = "%d";

u8 sbStatusPanelUpdateIcons(UnkTask *task)
{
    sbStatusPanelWork *work = task->unk24;
    u8 count;
    if (work->mode != 9) {
        count = sbStatusPanelBuildIconRows(work, 1);
        if (work->mode == 5 || work->mode == 3 || work->mode == 7 || work->mode == 10) return 0;
        if (count != 0) { if (SLOT(work->panelIndex) != 0) SLOT(work->panelIndex)->depth = -2.0f; }
        else { if (SLOT(work->panelIndex) != 0) SLOT(work->panelIndex)->depth = -1.1f; }
        return count;
    }
    sbStatusPanelBuildIconRows(work, 0);
    return 0;
}

#define add_icon(bit) do { \
    if (mask & (1 << (bit))) { \
        icons[count].textureIndex = (bit); \
        icon = &icons[count]; \
        if (work->clearingConditions & (1 << (bit))) { icon->alpha = work->clearingIconAlpha; icon->state = 2; } \
        else { icon->alpha = 255; icon->state = state; } \
        count++; \
        if (count >= 8) return 8; \
    } \
} while (0)

u8 sbStatusPanelBuildIconRows(sbStatusPanelWork *work, s32 enabled)
{
    sbStatusPanelIconRow *icons = work->icons;
    s32 state = 0;
    u8 count = 0, i;
    u16 mask;
    sbStatusPanelIconRow *icon;
    if (enabled != 0) {
        if (work->mode != 4 && work->mode != 5) mask = work->conditions;
        else {
            mask = work->addedConditions;
            if (mask != 0) state = 1;
        }
        add_icon(0); add_icon(1); add_icon(2); add_icon(3); add_icon(4); add_icon(5);
        add_icon(6); add_icon(7); add_icon(8); add_icon(9); add_icon(10);
    } else {
        icons[0].textureIndex = 11; icons[0].alpha = 255; icons[0].state = 3;
        count = 1;
    }
    for (i = count; i < 8; i++) icons[i].textureIndex = -1;
    if (work->clearingIconAlpha <= 0) work->clearingConditions = 0;
    return count;
}

void sbStatusPanelDrawPortrait(sbStatusPanelWork *work)
{
    sbStatusPanelVertex vertices[4];
    sbStatusPanelDrawState state;
    f32 y, y2, x, x2, depth;
    u32 color;
    drawStateInitDefault(&state);
    if (drawStatePush(&state) != 0) {
        if (work->panelIndex == 0) { x = 10.0f; y = 114.0f; }
        else { x = 598.0f; y = 40.0f * work->panelIndex + 74.0f; }
        x2 = 32.0f + x;
        y2 = 32.0f + y;
        if (work->portraitTextures != 0) {
            fn_80299040(work->portraitTextures);
            textureSelectClampedIndex(work->portraitTextures, work->portraitTextureIndex);
        } else {
            fn_80299040(sbStatusPanelActiveTextures);
            textureSelectClampedIndex(sbStatusPanelActiveTextures, (s16)texFindIndexByNamePrefix(sbStatusPanelActiveTextures, sbStatusPanelTextureNames[2]));
        }
        depth = priorityToDepth(-2.0f);
        color = 0xFFFFFF00 | work->alpha;
        vertices[0].x = x; vertices[0].y = y; vertices[0].u = 0.0f; vertices[0].v = 0.0f;
        vertices[1].x = x; vertices[1].y = y2; vertices[1].u = 0.0f; vertices[1].v = 0.5019608f;
        vertices[2].x = x2; vertices[2].y = y; vertices[2].u = 0.5019608f; vertices[2].v = 0.0f;
        vertices[3].x = x2; vertices[3].y = y2; vertices[3].u = 0.5019608f; vertices[3].v = 0.5019608f;
        vertices[0].z = depth; vertices[0].color = color;
        vertices[1].z = depth; vertices[1].color = color;
        vertices[2].z = depth; vertices[2].color = color;
        vertices[3].z = depth; vertices[3].color = color;
        fn_80291064(vertices, 4, 1);
        fn_80299040(sbStatusPanelActiveTextures);
        textureSelectClampedIndex(sbStatusPanelActiveTextures, (u8)texFindIndexByNamePrefix(sbStatusPanelActiveTextures, sbStatusPanelTextureNames[3]));
        depth = priorityToDepth(-1.5f);
        color = 0xDCDCDC00 | work->alpha;
        vertices[0].z = depth;
        vertices[1].v = sbStatusPanelOverlayUvConstants[0]; vertices[2].u = sbStatusPanelOverlayUvConstants[0];
        vertices[3].u = sbStatusPanelOverlayUvConstants[0]; vertices[3].v = sbStatusPanelOverlayUvConstants[0];
        vertices[0].color = color;
        vertices[1].z = depth; vertices[1].color = color;
        vertices[2].z = depth; vertices[2].color = color;
        vertices[3].z = depth; vertices[3].color = color;
        fn_80291064(vertices, 4, 1);
        drawStatePop(0);
    }
}

__declspec(section ".sdata2") const f32 sbStatusPanelOverlayUvConstants[2] = {1.0f, 0.0f};

#pragma dont_inline reset
