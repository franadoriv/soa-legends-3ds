#include "game/field/fld_fish.h"
#include "game/memory.h"

u32 fldFishPickupLock;
extern fldFishGroupActor *lbl_80347450;
extern s32 lbl_803473A8;
extern UnkTask *lbl_80346C30;
extern u32 lbl_80346D78;
extern u32 lbl_80310B3C[];
extern f32 lbl_80347560, lbl_80346788, lbl_8034678C;
extern const char lbl_802B14B0[], lbl_802B14C8[];
extern const f32 lbl_802B1458[], lbl_802B1484[];
extern const drawStateParams lbl_802DFEF0;
extern struct { u8 pad00[0x17A0]; u32 fishCollected, fishSellValue; } lbl_8030CEA0;
extern s32 rand(void);
extern void *memAllocField(u32);
extern f64 atan2(f64, f64);
extern void *memcpy(void *, const void *, u32);
extern void debugPrintf(const char *, ...);
extern s32 texLoadTexList(fldFishTextureList *);
extern s32 texListRelease(fldFishTextureList *, s32);
extern fldFishModelSource *mldRecordGetModelByIndex(fldFishTextureList **, fldFishGroupDescriptor *, s32);
extern fldFishDisplay *mldGetChunkPayload(fldFishModelSource *);
extern void mapReleaseTaskRecordAndCollider(UnkTask *);
extern void gfxPushClipZ(void), gfxPopClipZ(void);
extern void njClipZ(f32, f32);
extern void drawStateInitDefault(drawStateParams *);
extern s32 drawStatePush(const drawStateParams *);
extern s32 drawStatePop(drawStateParams *);
extern void *njMemCopy(void *, const void *, u32);
extern void fn_80299040(fldFishTextureList *);
extern void njPushMatrixEx(void), fn_80286EE8(void), fn_8028B498(void), njPopMatrixEx(void);
extern void njTranslate(s32, f32, f32, f32);
extern void njRotateXYZ(s32, u32, u32, u32);
extern void njScale(s32, f32, f32, f32);
extern void fn_80293544(fldFishDisplay *, fldFishAnimation *, fldFishAnimation *, f32);
extern void fn_80292D88(fldFishDisplay *, fldFishAnimation *, f32);
extern void sndPlaySequence(s32, s32, s32);
extern s32 itemGetSellPrice(u16);
extern u32 inventoryGetItemCount(s16);
extern void inventoryAddItem(s16);
extern void fldAddFishPickupPopup(s32);

#define SCATTER_WORK(task) ((fldFishWork *) (task)->unk24)

static inline f32 scatterAbs(f32 value)
{
    return value < 0.0f ? -value : value;
}

/* [V] PowerPC Programming Environments, rev. 2, 3.3.6.1.1/Table 3-12:
 * fctiwz with VE clear saturates overflow and returns INT_MIN for NaN.
 * Only finite, representable values reach the C cast. */
static inline s32 scatterWord(f32 value)
{
    union { f32 value; u32 bits; } input;
    u32 magnitude;
    input.value = value;
    magnitude = input.bits & 0x7FFFFFFF;
    if (magnitude > 0x7F800000) return (s32) 0x80000000;
    if (magnitude >= 0x4F000000) {
        return input.bits & 0x80000000 ? (s32) 0x80000000 : 0x7FFFFFFF;
    }
    return (s32) value;
}

static inline u32 scatterHeading(f32 x, f32 z)
{
    s32 angle;
    if (x == 0.0f && z == 0.0f) angle = 0;
    else angle = scatterWord(10430.378f * (f32) atan2(z, x));
    return 0x4000U - (u32) angle;
}

/* NON_MATCHING: fldFish2 - pass 1: typed child setup, retry loops and guarded fctiwz layout. */
void fldFish2(UnkTask *task)
{
    fldFishGroupActor *group = task->unk24;
    fldFishGroupSettings *settings = group->descriptor->settings;
    fldFishGridCell groupCell;
    fldFishVector3 cellCenter;
    fldFishVector3 *spawnPositions, *spawnPosition;
    UnkTask *fishTask;
    s32 hasSpecialFish, fishIndex, placementAttempt, separationCheck, isSeparated;
    f32 distanceX, distanceY, distanceZ, minimumDistance, wrappedDistance;
    f32 axisVelocity;

    groupCell.x = group->sectorX;
    groupCell.y = 0;
    groupCell.z = group->sectorZ;
    fldGridCellToWorldCenter(&groupCell, &cellCenter);
    if (lbl_80347450 == 0) return;
    fldMakeCellRelativeAndClassify(&lbl_80347450->position, &groupCell);
    if (*group->abortFlag != 0) task->unk19[0] = 0xFF;
    else if (lbl_80347450 == 0) return;

    gfxPushClipZ();
    lbl_80346788 = lbl_80347560;
    lbl_8034678C = -1200.0f;
    njClipZ(lbl_80347560, -1200.0f);
    switch (task->unk19[0]) {
    case 0:
        group->texturesLoaded = 1;
        if (group->textureList != 0) {
            texLoadTexList(group->textureList);
            if (group->descriptor->textureList != 0) texLoadTexList(group->descriptor->textureList);
        }
        group->position.x -= cellCenter.x;
        group->position.z -= cellCenter.z;
        group->basePosition.x = group->position.x;
        group->basePosition.y = group->position.y;
        group->basePosition.z = group->position.z;
        group->animation = group->descriptor->animations->count > 1 ?
            group->descriptor->animations->entries[1] : 0;
        fldFishPickupLock = 0;
        if (group->descriptor->settings->version < 13) debugPrintf(lbl_802B14B0);
        group->fadeFrames = -30;
        task->unk19[0] = 1;
        break;
    case 1:
        if (lbl_80346C30 == 0) break;
        spawnPositions = memAllocField((u32) settings->count * 12U);
        if (settings->specialCount > 0) {
            hasSpecialFish = 1;
            fishTask = taskCreateAfterParentWithWork(lbl_80346C30, fldFishUpdateChild, 0x88);
            if (fishTask != 0) {
                fishTask->unk24 = fishTask + 1;
                SCATTER_WORK(fishTask)->groupTask = task;
                SCATTER_WORK(fishTask)->groupPosition = &group->position;
                SCATTER_WORK(fishTask)->groupRotation = &group->rotation;
                SCATTER_WORK(fishTask)->animationFrameStep = 1.0f;
                spawnPositions[0].x = SCATTER_WORK(fishTask)->positionOffset.x = 0.5f * (f32) settings->width;
                spawnPositions[0].y = SCATTER_WORK(fishTask)->positionOffset.y = 0.5f * (f32) settings->height;
                spawnPositions[0].z = SCATTER_WORK(fishTask)->positionOffset.z = 0.5f * (f32) settings->width;
                SCATTER_WORK(fishTask)->scale.x = 1.0f;
                SCATTER_WORK(fishTask)->scale.y = 1.0f;
                SCATTER_WORK(fishTask)->scale.z = 1.0f;
                SCATTER_WORK(fishTask)->display = mldGetChunkPayload(
                    mldRecordGetModelByIndex(&SCATTER_WORK(fishTask)->textureList, group->descriptor, 1));
                if (SCATTER_WORK(fishTask)->display == 0) debugPrintf(lbl_802B14C8);
                SCATTER_WORK(fishTask)->textureList = group->textureList;
                SCATTER_WORK(fishTask)->animation = group->descriptor->animations->count > 2 ?
                    group->descriptor->animations->entries[2] : 0;
                SCATTER_WORK(fishTask)->extraAnimation = group->descriptor->animations->count > 3 ?
                    group->descriptor->animations->entries[3] : 0;
                SCATTER_WORK(fishTask)->wanderExtent = (f32) settings->wanderExtent;
                SCATTER_WORK(fishTask)->popupTextureId = *group->descriptor->textureList->entries->specialTexture->textureId;
                SCATTER_WORK(fishTask)->pickupRadius = (f32) settings->pickupRadius;
                SCATTER_WORK(fishTask)->count = settings->specialCount;
                SCATTER_WORK(fishTask)->word = settings->specialWord;
                SCATTER_WORK(fishTask)->fadeFrames = &group->fadeFrames;
                SCATTER_WORK(fishTask)->movementMode = 1;
                SCATTER_WORK(fishTask)->fleeSignal = &group->fleeSignal;
                SCATTER_WORK(fishTask)->fleeDelayFrames = settings->fleeDelayFrames;
                SCATTER_WORK(fishTask)->itemId = settings->specialItemId;
            }
        } else hasSpecialFish = 0;
        spawnPosition = spawnPositions + hasSpecialFish;
        for (fishIndex = hasSpecialFish; fishIndex < settings->count; fishIndex++, spawnPosition++) {
            fishTask = taskCreateAfterParentWithWork(lbl_80346C30, fldFishUpdateChild, 0x88);
            if (fishTask != 0) {
                fishTask->unk24 = fishTask + 1;
                SCATTER_WORK(fishTask)->groupTask = task;
                SCATTER_WORK(fishTask)->groupPosition = &group->position;
                SCATTER_WORK(fishTask)->groupRotation = &group->rotation;
                SCATTER_WORK(fishTask)->animationFrameStep = 1.0f;
                placementAttempt = 0;
                do {
                    spawnPosition->x = SCATTER_WORK(fishTask)->positionOffset.x = (f32) settings->width * (0.000030517578125f * (f32) rand());
                    spawnPosition->y = SCATTER_WORK(fishTask)->positionOffset.y = (f32) settings->height * (0.000030517578125f * (f32) rand());
                    spawnPosition->z = SCATTER_WORK(fishTask)->positionOffset.z = (f32) settings->width * (0.000030517578125f * (f32) rand());
                    isSeparated = 1;
                    /* [V] 97F4-9884 rereads this same slot on each iteration;
                     * it does not advance through earlier spawnPositions. */
                    for (separationCheck = fishIndex; separationCheck > 0; separationCheck--) {
                        distanceX = scatterAbs(spawnPosition->x - SCATTER_WORK(fishTask)->positionOffset.x);
                        distanceY = scatterAbs(spawnPosition->y - SCATTER_WORK(fishTask)->positionOffset.y);
                        distanceZ = scatterAbs(spawnPosition->z - SCATTER_WORK(fishTask)->positionOffset.z);
                        minimumDistance = distanceX < distanceY ? distanceX : distanceY;
                        if (minimumDistance < distanceZ) minimumDistance = distanceX < distanceY ? distanceX : distanceY;
                        else minimumDistance = distanceZ;
                        if (minimumDistance < 2.0f) { isSeparated = 0; break; }
                    }
                    if (isSeparated != 0) break;
                    placementAttempt++;
                } while (placementAttempt < 3);
                SCATTER_WORK(fishTask)->scale.x = 1.0f;
                SCATTER_WORK(fishTask)->scale.y = 1.0f;
                SCATTER_WORK(fishTask)->scale.z = 1.0f;
                SCATTER_WORK(fishTask)->display = mldGetChunkPayload(group->model);
                SCATTER_WORK(fishTask)->textureList = group->textureList;
                SCATTER_WORK(fishTask)->animation = group->descriptor->animations->count > 0 ?
                    group->descriptor->animations->entries[0] : 0;
                SCATTER_WORK(fishTask)->extraAnimation = group->animation;
                SCATTER_WORK(fishTask)->wanderExtent = (f32) settings->wanderExtent;
                SCATTER_WORK(fishTask)->popupTextureId = *group->descriptor->textureList->entries->normalTexture->textureId;
                SCATTER_WORK(fishTask)->pickupRadius = (f32) settings->pickupRadius;
                SCATTER_WORK(fishTask)->count = settings->normalCount;
                SCATTER_WORK(fishTask)->word = settings->normalWord;
                SCATTER_WORK(fishTask)->fadeFrames = &group->fadeFrames;
                SCATTER_WORK(fishTask)->movementMode = 1;
                if (hasSpecialFish != 0) {
                    SCATTER_WORK(fishTask)->fleeSignal = &group->fleeSignal;
                    SCATTER_WORK(fishTask)->fleeDelayFrames = settings->fleeDelayFrames;
                }
                SCATTER_WORK(fishTask)->itemId = settings->normalItemId;
            }
        }
        memFreeField(spawnPositions);
        task->unk19[0]++;
        /* fallthrough */
    case 2:
        fldGetWorldCellCenter(&lbl_80347450->position, &cellCenter);
        group->position.x = -(2400.0f * (f32) groupCell.x - (group->basePosition.x + cellCenter.x));
        group->position.y = group->basePosition.y;
        group->position.z = -(2400.0f * (f32) groupCell.z - (group->basePosition.z + cellCenter.z));
        distanceX = scatterAbs(lbl_80347450->position.x - group->position.x);
        distanceZ = scatterAbs(lbl_80347450->position.z - group->position.z);
        wrappedDistance = 16800.0f - distanceX;
        distanceX = distanceX < wrappedDistance ? distanceX : wrappedDistance;
        wrappedDistance = 14400.0f - distanceZ;
        distanceZ = distanceZ < wrappedDistance ? distanceZ : wrappedDistance;
        if (distanceX > 400.0f || distanceZ > 400.0f) {
            if (group->fadeFrames > -30) group->fadeFrames--;
        } else if (group->fadeFrames < 0) group->fadeFrames++;
        if (!(lbl_80310B3C[0x88 / 4] & 0x8000)) {
            axisVelocity = group->velocityX;
            if (scatterAbs(axisVelocity) < 0.1 || scatterAbs(group->offsetX + axisVelocity) > (f32) settings->wanderExtent) {
                group->velocityX = (0.01f * (f32) settings->randomRange) *
                    (0.000030517578125f * (f32) rand() - 0.5f);
            } else {
                group->offsetX += axisVelocity;
                group->rotation.y = scatterHeading(group->velocityX, group->velocityZ);
            }
            axisVelocity = group->velocityZ;
            if (scatterAbs(axisVelocity) < 0.1 || scatterAbs(group->offsetZ + axisVelocity) > (f32) settings->wanderExtent) {
                group->velocityZ = (0.01f * (f32) settings->randomRange) *
                    (0.000030517578125f * (f32) rand() - 0.5f);
            } else {
                group->offsetZ += axisVelocity;
                group->rotation.y = scatterHeading(group->velocityX, group->velocityZ);
            }
        }
        group->position.x += group->offsetX;
        group->position.z += group->offsetZ;
        break;
    case 0xFF:
        if (group->texturesLoaded != 0 && group->textureList != 0) {
            texListRelease(group->textureList, 0);
            if (group->descriptor->textureList != 0) texListRelease(group->descriptor->textureList, 0);
        }
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
    gfxPopClipZ();
}

void fldFish1(UnkTask *task)
{
    fldFishGroupSettings *settings;
    fldFishGroupActor *group = task->unk24;
    fldFishGridCell groupCell;
    fldFishVector3 cellCenter;
    UnkTask *fishTask;
    s32 fishIndex;
    f32 distanceX, distanceZ, wrappedDistance;

    settings = group->descriptor->settings;
    groupCell.x = group->sectorX;
    groupCell.y = 0;
    groupCell.z = group->sectorZ;
    fldGridCellToWorldCenter(&groupCell, &cellCenter);
    if (lbl_80347450 != 0) {
        fldMakeCellRelativeAndClassify(&lbl_80347450->position, &groupCell);
    } else return;
    if (*group->abortFlag != 0) task->unk19[0] = 0xFF;
    else if (lbl_80347450 == 0) return;

    gfxPushClipZ();
    lbl_80346788 = lbl_80347560;
    lbl_8034678C = -1200.0f;
    njClipZ(lbl_80347560, -1200.0f);
    switch (task->unk19[0]) {
    case 0:
        group->texturesLoaded = 1;
        if (group->textureList != 0) {
            texLoadTexList(group->textureList);
            if (group->descriptor->textureList != 0) texLoadTexList(group->descriptor->textureList);
        }
        group->nearPlane = -1100.0f;
        group->farPlane = -1200.0f;
        group->drawMode = 1;
        group->projection = 1;
        group->position.x -= cellCenter.x;
        group->position.z -= cellCenter.z;
        group->basePosition.x = group->position.x;
        group->basePosition.y = group->position.y;
        group->basePosition.z = group->position.z;
        group->animation = group->descriptor->animations->count > 1 ?
            group->descriptor->animations->entries[1] : 0;
        fldFishPickupLock = 0;
        if (group->descriptor->settings->version < 13) debugPrintf(lbl_802B14B0);
        group->fadeFrames = -30;
        task->unk19[0] = 1;
        break;
    case 1:
        if (lbl_80346C30 == 0) break;
        for (fishIndex = 0; fishIndex < settings->count; fishIndex++) {
            fishTask = taskCreateAfterParentWithWork(lbl_80346C30, fldFishUpdateChild, 0x88);
            if (fishTask != 0) {
                fishTask->unk24 = fishTask + 1;
                SCATTER_WORK(fishTask)->groupTask = task;
                SCATTER_WORK(fishTask)->groupPosition = &group->position;
                SCATTER_WORK(fishTask)->animationFrameStep = 1.0f;
                SCATTER_WORK(fishTask)->positionOffset.x = (f32) settings->width * (0.000030517578125f * (f32) rand());
                SCATTER_WORK(fishTask)->positionOffset.y = (f32) settings->height * (0.000030517578125f * (f32) rand());
                SCATTER_WORK(fishTask)->scale.x = 1.0f;
                SCATTER_WORK(fishTask)->scale.y = 1.0f;
                SCATTER_WORK(fishTask)->scale.z = 1.0f;
                SCATTER_WORK(fishTask)->display = mldGetChunkPayload(group->model);
                SCATTER_WORK(fishTask)->textureList = group->textureList;
                SCATTER_WORK(fishTask)->animation = group->descriptor->animations->count > 0 ?
                    group->descriptor->animations->entries[0] : 0;
                SCATTER_WORK(fishTask)->extraAnimation = group->animation;
                SCATTER_WORK(fishTask)->wanderExtent = (f32) settings->wanderExtent;
                SCATTER_WORK(fishTask)->popupTextureId = *group->descriptor->textureList->entries->normalTexture->textureId;
                SCATTER_WORK(fishTask)->pickupRadius = (f32) settings->pickupRadius;
                SCATTER_WORK(fishTask)->count = settings->normalCount;
                SCATTER_WORK(fishTask)->word = settings->normalWord;
                SCATTER_WORK(fishTask)->fadeFrames = &group->fadeFrames;
                SCATTER_WORK(fishTask)->movementMode = 0;
                SCATTER_WORK(fishTask)->wanderSpeedRange = 0.01f * (f32) settings->randomRange;
                SCATTER_WORK(fishTask)->itemId = settings->normalItemId;
            }
        }
        task->unk19[0]++;
        /* fallthrough */
    case 2:
        fldGetWorldCellCenter(&lbl_80347450->position, &cellCenter);
        group->position.x = -(2400.0f * (f32) groupCell.x - (group->basePosition.x + cellCenter.x));
        group->position.y = group->basePosition.y;
        group->position.z = -(2400.0f * (f32) groupCell.z - (group->basePosition.z + cellCenter.z));
        distanceX = scatterAbs(lbl_80347450->position.x - group->position.x);
        distanceZ = scatterAbs(lbl_80347450->position.z - group->position.z);
        wrappedDistance = 16800.0f - distanceX;
        distanceX = distanceX < wrappedDistance ? distanceX : wrappedDistance;
        wrappedDistance = 14400.0f - distanceZ;
        distanceZ = distanceZ < wrappedDistance ? distanceZ : wrappedDistance;
        if (distanceX > 400.0f || distanceZ > 400.0f) {
            if (group->fadeFrames > -30) group->fadeFrames--;
        } else if (group->fadeFrames < 0) group->fadeFrames++;
        break;
    case 0xFF:
        if (group->texturesLoaded != 0 && group->textureList != 0) {
            texListRelease(group->textureList, 0);
            if (group->descriptor->textureList != 0) texListRelease(group->descriptor->textureList, 0);
        }
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
    gfxPopClipZ();
}

/* NON_MATCHING: fldFishUpdateChild - pass 1: typed render state, wrapped timers and guarded fctiwz. */
void fldFishUpdateChild(UnkTask *task)
{
    fldFishWork *fish = task->unk24;
    drawStateParams renderState, fleeRenderState;
    u32 statistic;
    s32 axisIndex;
    f32 axisVelocity, axisDistance;
    f32 *axisOffset, *axisVelocityPtr;

    if ((task->unk8->unk18 & 0x40) || (fish->groupTask->unk18 & 0x40)) {
        task->unk18 |= 0x40;
        return;
    }
    if (*fish->fadeFrames == -30 || lbl_80347450 == 0) return;
    if (task->unk19[0] != 0xFF && lbl_803473A8 == 0) return;
    switch (task->unk19[0]) {
    case 0:
        switch (fish->movementMode) {
        case 0:
            if (!(lbl_80310B3C[0x88 / 4] & 0x8000)) {
                for (axisIndex = 0; axisIndex < 3; axisIndex += 2) {
                    /* The two iterations address the X and Z components. */
                    axisOffset = axisIndex == 0 ? &fish->positionOffset.x : &fish->positionOffset.z;
                    axisVelocityPtr = axisIndex == 0 ? &fish->velocity.x : &fish->velocity.z;
                    axisVelocity = *axisVelocityPtr;
                    if (scatterAbs(axisVelocity) < 0.1 || scatterAbs(*axisOffset + axisVelocity) > fish->wanderExtent) {
                        *axisVelocityPtr = fish->wanderSpeedRange * (0.000030517578125f * (f32) rand() - 0.5f);
                    } else {
                        *axisOffset += axisVelocity;
                        fish->rotation.y = scatterHeading(fish->velocity.x, fish->velocity.z);
                    }
                }
            }
            break;
        case 1:
            memcpy(&fish->rotation, fish->groupRotation, 12);
            break;
        }
        if (*fish->fadeFrames == 0) drawStateInitDefault(&renderState);
        else {
            njMemCopy(&renderState, &lbl_802DFEF0, 10);
            renderState.materialAlpha = 0.033333335f * (f32) *fish->fadeFrames;
        }
        drawStatePush(&renderState);
        fn_80299040(fish->textureList);
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        njTranslate(0, fish->groupPosition->x + fish->positionOffset.x,
            fish->groupPosition->y + fish->positionOffset.y, fish->groupPosition->z + fish->positionOffset.z);
        njRotateXYZ(0, fish->rotation.x, fish->rotation.y, fish->rotation.z);
        njScale(0, fish->scale.x, fish->scale.y, fish->scale.z);
        if (fish->extraAnimation != 0) fn_80293544(fish->display, fish->animation, fish->extraAnimation, fish->animationFrame);
        else fn_80292D88(fish->display, fish->animation, fish->animationFrame);
        lbl_80346D78++;
        njPopMatrixEx();
        drawStatePop(0);
        fish->animationFrame += fish->animationFrameStep;
        if (fish->animationFrame > (f32) fish->animation->frameCount - 1.0f) fish->animationFrame = 0.0f;
        axisDistance = scatterAbs((fish->groupPosition->x + fish->positionOffset.x) - lbl_80347450->position.x);
        if (axisDistance < fish->pickupRadius) {
            axisDistance = scatterAbs((fish->groupPosition->y + fish->positionOffset.y) - lbl_80347450->position.y);
            if (axisDistance < fish->pickupRadius) {
                axisDistance = scatterAbs((fish->groupPosition->z + fish->positionOffset.z) - lbl_80347450->position.z);
                if (axisDistance < fish->pickupRadius) {
                    fish->remainingFrames = 30;
                    task->unk19[0] = 1;
                }
            }
        }
        if (fish->fleeSignal != 0 && *fish->fleeSignal != 0) {
            fish->velocity.x = (fish->groupPosition->x + fish->positionOffset.x) - lbl_80347450->position.x;
            fish->velocity.y = (fish->groupPosition->y + fish->positionOffset.y) - lbl_80347450->position.y;
            fish->velocity.z = (fish->groupPosition->z + fish->positionOffset.z) - lbl_80347450->position.z;
            vecSetLength(&fish->velocity, 3.0f);
            fish->rotation.y = scatterHeading(fish->velocity.x, fish->velocity.z);
            fish->animationFrameStep = 5.0f;
            fish->remainingFrames = 30;
            task->unk19[0] = 3;
        }
        break;
    case 1:
        if (fldFishPickupLock == 0) {
            fldFishPickupLock = 1;
            sndPlaySequence(8, 5, 7);
            memcpy(&statistic, &lbl_8030CEA0.fishCollected, 4);
            if (statistic < 0x05F5E0FF) statistic++;
            memcpy(&lbl_8030CEA0.fishCollected, &statistic, 4);
            memcpy(&statistic, &lbl_8030CEA0.fishSellValue, 4);
            statistic += (u32) itemGetSellPrice((u16) fish->itemId);
            if (statistic >= 0x05F5E0FF) statistic = 0x05F5E0FF;
            memcpy(&lbl_8030CEA0.fishSellValue, &statistic, 4);
            if ((s8) inventoryGetItemCount((s16) fish->itemId) < 99) {
                inventoryAddItem((s16) fish->itemId);
                fish->itemReceived = 1;
                fldAddFishPickupPopup(fish->popupTextureId);
            } else fish->itemReceived = 0;
            task->unk19[0]++;
        }
        break;
    case 2:
        fish->remainingFrames--;
        if (30U - fish->remainingFrames == fish->fleeDelayFrames && fish->fleeSignal != 0) *fish->fleeSignal = 1;
        if ((s32) fish->remainingFrames <= 0) task->unk18 |= 0x40;
        if (fish->remainingFrames == 25) fldFishPickupLock = 0;
        break;
    case 3:
        fish->positionOffset.x += fish->velocity.x;
        fish->positionOffset.z += fish->velocity.z;
        njMemCopy(&fleeRenderState, &lbl_802DFEF0, 10);
        fleeRenderState.materialAlpha = -(f32) (s32) (30U - fish->remainingFrames) / 30.0f;
        drawStatePush(&fleeRenderState);
        fn_80299040(fish->textureList);
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        njTranslate(0, fish->groupPosition->x + fish->positionOffset.x,
            fish->groupPosition->y + fish->positionOffset.y, fish->groupPosition->z + fish->positionOffset.z);
        njRotateXYZ(0, fish->rotation.x, fish->rotation.y, fish->rotation.z);
        njScale(0, fish->scale.x, fish->scale.y, fish->scale.z);
        if (fish->extraAnimation != 0) fn_80293544(fish->display, fish->animation, fish->extraAnimation, fish->animationFrame);
        else fn_80292D88(fish->display, fish->animation, fish->animationFrame);
        njPopMatrixEx();
        drawStatePop(0);
        fish->animationFrame += fish->animationFrameStep;
        if (fish->animationFrame > (f32) fish->animation->frameCount - 1.0f) fish->animationFrame = 0.0f;
        fish->remainingFrames--;
        if ((s32) fish->remainingFrames <= 0) task->unk18 |= 0x40;
        break;
    }
}

/* NON_MATCHING: fldDrawFishPickupPopup - pass 1: numeric-pool order and digit-loop register allocation. */
void fldDrawFishPickupPopup(u32 textureId, u32 alpha, s32 pickupCount, u32 shadowAlpha,
    f32 screenY, f32 labelScale, f32 digitScale)
{
    drawStateParams renderState;
    s32 digitCount = countDecimalDigits(pickupCount);
    s32 digitPosition, digit;
    u32 color;
    f32 x = -(43.0f * labelScale - 320.0f);
    f32 digitWidth, digitHeight, labelWidth, labelHeight, digitsStartX;
    drawStateInitDefault(&renderState);
    drawStatePush(&renderState);
    screenY = -(40.0f * labelScale - screenY);
    color = (alpha << 24) | 0xFFFFFF;
    gfxDrawTexturedRect(textureId, color, x, screenY, 0.42918456f, 48.0f * labelScale,
        24.0f * labelScale, 0.25f, 0.625f, 0.75f, 0.3671875f);
    x = 49.0f * labelScale + x;
    screenY = 8.0f * labelScale + screenY;
    gfxDrawTexturedRect(textureId, color, x, screenY, 0.42918456f, 12.0f * labelScale,
        16.0f * labelScale, lbl_802B1458[10], lbl_802B1484[10], 0.1875f, 0.25f);
    x = 13.0f * labelScale + x;
    labelHeight = 24.0f * digitScale;
    labelWidth = 48.0f * digitScale;
    digitHeight = 16.0f * digitScale;
    digitsStartX = x;
    digitWidth = 12.0f * digitScale;
    screenY = -(8.0f * (digitScale - 1.5f) - screenY);
    /* [V] 90278 divides a signed word by ten until zero: digitCount is 1..10.
     * Both loops pass each positive digitCount down to one to 90378. Its divisor
     * is therefore positive 10^(digitPosition-1), at most 1,000,000,000. */
    for (digitPosition = digitCount; digitPosition > 0; digitPosition--) {
        digit = getDecimalDigit(pickupCount, digitPosition);
        if (digit == 11) {
            gfxDrawTexturedRect(textureId, color, x, screenY, 0.42918456f, labelWidth,
                labelHeight, 0.25f, 0.625f, 0.75f, 0.3671875f);
        } else {
            gfxDrawTexturedRect(textureId, color, x, screenY, 0.42918456f, digitWidth,
                digitHeight, lbl_802B1458[digit], lbl_802B1484[digit], 0.1875f, 0.25f);
        }
        x += digitWidth;
    }
    drawStatePop(0);
    if (shadowAlpha != 0) {
        x = digitsStartX;
        drawStateInitDefault(&renderState);
        renderState.sourceBlend = 8;
        renderState.destinationBlend = 10;
        drawStatePush(&renderState);
        color = (shadowAlpha << 24) | 0xFFFFFF;
        for (digitPosition = digitCount; digitPosition > 0; digitPosition--) {
            digit = getDecimalDigit(pickupCount, digitPosition);
            if (digit == 11) {
                gfxDrawTexturedRect(textureId, color, x, screenY, 0.43918455f, labelWidth,
                    labelHeight, 0.25f, 0.625f, 0.75f, 0.3671875f);
            } else {
                gfxDrawTexturedRect(textureId, color, x, screenY, 0.43918455f, digitWidth,
                    digitHeight, lbl_802B1458[digit], lbl_802B1484[digit], 0.1875f, 0.25f);
            }
            x += digitWidth;
        }
        drawStatePop(0);
    }
}
