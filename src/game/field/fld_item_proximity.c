#include "game/field/fld_item_proximity.h"
#include "game/system/game_state.h"

extern fldProximityCueTables lbl_802B1B50;
extern fldProximitySpriteTiles lbl_802B1B70;
extern fldProximityDialogState lbl_8030CEA0;
extern fldProximityActorWork *lbl_80347450;
extern fldProximityInputState *lbl_80311A60[];
extern u32 lbl_80310B3C[], lbl_80347648;
extern s32 lbl_80347408, lbl_80346EB4;
s32 fldAdvertiseExitDelayState[2];
s32 scptTskInit(UnkTask *);
s32 scptTskUpdateActor(fldProximityActorWork *);
void scptTskReleaseActor(fldProximityActorWork *);
void mapReleaseTaskRecordAndCollider(UnkTask *);
s32 texLoadTexList(void *);
s32 padSetRumbleDuration(s32, s32);
s32 padRumbleUpdate(s32, const s8 *);
f32 fn_80290008(const fldProximityVector *, const fldProximityVector *);
f32 priorityToDepth(f32);
u32 sndPlaySequence(s32, s32, s32);
s32 rand(void);
s32 padSelectConnectedChannel(void);
s32 dvdGetMediaChangeLatch(void);
void fadeStartOut(f32);
void sndFadeOutCurrent(s32);
void sndStopAllSequencesAndStreams(void);
void mapRequestExitToTitle(void);

/* [V] Four bare bge instructions skip ordered-less-than cases, including NaN. */
static inline s16 distanceBand(f32 distance, f32 scale)
{
    if (distance < 2.0f * scale) return 0;
    if (distance < 4.0f * scale) return 1;
    if (distance < 7.0f * scale) return 2;
    if (distance < 10.0f * scale) return 3;
    return 4;
}

/* NON_MATCHING: esahaiti - pass 1: typed external table copies and repeated distance-band selection change allocation; counter old-value tests and signed narrowing reviewed. */
void esahaiti(UnkTask *task)
{
    fldProximityBandValues durations = lbl_802B1B50.rumbleDurations;
    fldProximityBandValues periods = lbl_802B1B50.rumblePeriods;
    fldProximityBandValues strengths = lbl_802B1B50.rumbleStrengths;
    s8 motor[3];
    fldProximityActorWork *work = task->unk24;
    s16 previous, band;
    u32 pickupFlagIndex;
    switch (task->unk19[0]) {
    case 0:
    case 0xFE:
        scptTskInit(task);
        task->unk19[0] = 1;
        work->spriteFrame = 0; work->unk1FE = 0;
        work->spriteFrameTimer = 0; work->soundTimer = 0;
        work->unk1ED = 0; work->rumbleTimer = 0;
        work->soundDelayJitter = 0; work->rumbleStartTimer = 0;
        if (work->resource->textureList != 0) texLoadTexList(work->resource->textureList);
    case 1:
        if (lbl_80347450 != 0) {
            scptTskUpdateActor(work);
            fldUpdateItemProximityCue(lbl_80347450, work);
            previous = work->rumbleStartTimer;
            work->rumbleStartTimer = (s16)(previous + 1);
            if (previous >= 45) {
                if ((lbl_80310B3C[0x88 / 4] & 0x10) && lbl_80347408 == 0) {
                    pickupFlagIndex = work->resource->parameters->pickupFlagIndex + 0xA00U;
                    if (!(lbl_80310B3C[pickupFlagIndex >> 5] & (1U << (pickupFlagIndex & 31)))) {
                        if (work->rumbleTimer == 0 && work->playerDistance < 10.0f * work->distanceStep) {
                            motor[0] = 0; motor[1] = 1;
                            band = distanceBand(work->playerDistance, work->distanceStep);
                            motor[2] = (s8)strengths.values[band];
                            band = distanceBand(work->playerDistance, work->distanceStep);
                            padSetRumbleDuration(0, durations.values[band]);
                            padRumbleUpdate(0, motor);
                        }
                        band = distanceBand(work->playerDistance, work->distanceStep);
                        previous = work->rumbleTimer;
                        work->rumbleTimer = (s16)(previous + 1);
                        if (previous >= periods.values[band]) work->rumbleTimer = 0;
                    }
                }
                work->rumbleStartTimer = 45;
            }
        }
        break;
    case 2:
    case 0xFF:
        gameState.proximityLevel = 0;
        scptTskReleaseActor(work);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

/* NON_MATCHING: fldUpdateItemProximityCue - pass 1: two forms leave typed sprite/table copies and branch/register scheduling differences; all modulo divisors are positive constants and rand returns 0..32767. */
s32 fldUpdateItemProximityCue(fldProximityActorWork *player, fldProximityActorWork *work)
{
    fldProximityFrameDurations durations = lbl_802B1B50.frameDurations;
    fldProximitySpriteTiles tiles = lbl_802B1B70;
    spriteTileDraw sprite;
    fldProximityVector playerPosition, position;
    fldItemProximityParameters *parameters;
    f32 scale, distance;
    u32 pickupFlagIndex;
    s16 previous;

    if (lbl_80347648 == 0) {
        lbl_80347648 = 1;
        gameState.proximityLevel = 0;
        lbl_80310B3C[0x88 / 4] &= ~0x80U;
    }
    parameters = work->resource->parameters;
    pickupFlagIndex = parameters->pickupFlagIndex + 0xA00U;
    if (lbl_80310B3C[pickupFlagIndex >> 5] & (1U << (pickupFlagIndex & 31))) return 0;
    /* [V] Original mulhwu/shift is unsigned division by ten, always defined. */
    scale = (f32)(parameters->detectionRange / 10U);
    playerPosition = player->position;
    position = work->position;
    distance = fn_80290008(&playerPosition, &position);
    work->playerDistance = distance;
    work->distanceStep = scale;
    if (distance < 2.0f * scale) {
        gameState.proximityLevel = 1;
        lbl_80310B3C[0x88 / 4] |= 0x80;
        sprite.angle = 0;
        sprite.textureList = work->resource->textureList;
        sprite.scaleX = 0.5f; sprite.scaleY = 0.5f;
        sprite.x = 48.0f; sprite.y = 48.0f;
        sprite.tiles = &tiles.values[work->spriteFrame];
        previous = work->spriteFrameTimer;
        work->spriteFrameTimer = (s16)(previous + 1);
        if (previous >= durations.values[work->spriteFrame]) {
            work->spriteFrameTimer = 0;
            previous = work->spriteFrame;
            work->spriteFrame = (s16)(previous + 1);
            if (previous >= 14) work->spriteFrame = 0;
        }
        if (lbl_80347408 == 0) spriteDrawTile(&sprite, 0, 0x21, priorityToDepth(-1.5f));
        if (work->soundTimer > 30 - work->soundDelayJitter &&
            lbl_8030CEA0.dialogActive == 0 && lbl_80347408 == 0) {
            work->soundHandle = sndPlaySequence(0, 1, 0x26);
            work->soundTimer = 0;
            work->soundDelayJitter = (s16)((s16)rand() % 20);
        }
    } else if (distance < 4.0f * scale) {
        gameState.proximityLevel = 2;
        if (work->soundTimer > 50 - work->soundDelayJitter &&
            lbl_8030CEA0.dialogActive == 0 && lbl_80347408 == 0) {
            work->soundHandle = sndPlaySequence(0, 1, 0x26);
            work->soundTimer = 0;
            work->soundDelayJitter = (s16)((s16)rand() % 25);
            if (rand() % 5 == 0) work->soundDelayJitter = (s16)((s16)rand() % 20 + 20);
        }
    } else if (distance < 7.0f * scale) {
        gameState.proximityLevel = 3;
        if (work->soundTimer > 70 - work->soundDelayJitter &&
            lbl_8030CEA0.dialogActive == 0 && lbl_80347408 == 0) {
            work->soundHandle = sndPlaySequence(0, 1, 0x26);
            work->soundTimer = 0;
            work->soundDelayJitter = (s16)((s16)rand() % 35);
            if (rand() % 5 == 0) work->soundDelayJitter = (s16)((s16)rand() % 20 + 40);
        }
    } else if (distance < 10.0f * scale) {
        gameState.proximityLevel = 4;
        if (work->soundTimer > 90 - work->soundDelayJitter &&
            lbl_8030CEA0.dialogActive == 0 && lbl_80347408 == 0) {
            work->soundHandle = sndPlaySequence(0, 1, 0x26);
            work->soundTimer = 0;
            work->soundDelayJitter = (s16)((s16)rand() % 45);
            if (rand() % 5 == 0) work->soundDelayJitter = (s16)((s16)rand() % 20 + 60);
        }
    } else return 0;
    if (lbl_8030CEA0.dialogActive == 0) work->soundTimer = (s16)(work->soundTimer + 1);
    else work->soundTimer = 0;
    return 1;
}

void advertise_exit(UnkTask *task)
{
    /* [V] The load at 800EB514 uses this separate 10.0f pool entry. */
    extern const f32 lbl_80349818;
    fldProximityActorWork *work = task->unk24;
    u32 buttons;
    switch (task->unk19[0]) {
    case 0:
    case 0xFE:
        scptTskInit(task);
        fldAdvertiseExitDelayState[0] = 0;
        task->unk19[0] = 1;
    case 1:
        if (scptTskUpdateActor(work) == 0) {
            padSelectConnectedChannel();
            buttons = lbl_80311A60[0]->buttons;
            if ((buttons & 0x100) || (buttons & 0x1000) || dvdGetMediaChangeLatch() != 0) {
                fadeStartOut(lbl_80349818);
                sndFadeOutCurrent(10);
                task->unk19[0] = 2;
                lbl_80346EB4 = 0;
            }
        }
        break;
    case 2:
        if (fldAdvertiseExitDelayState[0] > 12) {
            sndStopAllSequencesAndStreams();
            lbl_80347450 = 0;
            mapRequestExitToTitle();
        } else fldAdvertiseExitDelayState[0] = (s32)((u32)fldAdvertiseExitDelayState[0] + 1U);
        break;
    case 3:
    case 0xFF:
        scptTskReleaseActor(work);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}
