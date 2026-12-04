#include "types.h"
#include "game/field/fld_effect_control.h"
#include "game/memory.h"

static void (*fldMusicVolumeUpdateCallback)(void);
static volatile s16 lbl_80346CDC;

/* [V] C970-C97C reads this external sound-ID table with lbz/extsb.
 * It is initialized game data, not a floating-point literal. */
extern const s8 lbl_80348D28[];

void kdoor1(UnkTask *task) {
    fldDoorColliderView *collider;
    fldControlActorView *doorActor = task->unk24;
    fldDoorEventParameters *doorParameters;
    fldDoorColliderView *activeCollider;

    switch (task->unk19[0]) {
    case 0:
        doorParameters = doorActor->resource->data;
        if (doorParameters->parameterCount >= 11) {
            collider = doorActor->triggerCollider;
            if (collider != 0) {
                collider->acceptCollision = fldDoorFilterCollision;
                task->unk19[0] = 1;
                return;
            }
        }
        task->unk19[0] = 4;
        return;
    case 1:
        activeCollider = doorActor->triggerCollider;
        if (activeCollider->collisionFlags & 0x4000) {
            doorParameters = doorActor->resource->data;
            scptEventTryAddRecord(2, doorParameters->eventId, 0, doorParameters->eventPayload);
            activeCollider->collisionFlags = 0;
            task->unk19[0] = 2;
        }
        return;
    case 2:
        doorParameters = doorActor->resource->data;
        scptEventRemoveFirstRecord(2, doorParameters->eventId);
        task->unk19[0] = 3;
        /* fallthrough */
    case 3:
        collider = doorActor->triggerCollider;
        if (!(collider->collisionFlags & 0x4000)) {
            task->unk19[0] = 1;
        }
        collider->collisionFlags = 0;
        return;
    case 0xFE:
        break;
    default:
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

s32 fldDoorFilterCollision(fldDoorSelfCollider *selfCollider, fldDoorColliderView *otherCollider) {
    return (otherCollider->collisionMask >> 14) & 1;
}

/* NON_MATCHING: fldEfcontrol - pass 1: loop addressing and register allocation differ after two source attempts; all branches, including NaN paths, reviewed. */
void fldEfcontrol(UnkTask *task) {
    fldIntVector3 gridCell;
    s32 byteOffsets[4];
    fldControlActorView *controlActor = task->unk24;
    fldControlSoundState *soundState = controlActor->soundState;
    fldControlSaveView *saveState = (fldControlSaveView *)lbl_80310A1C;
    fldControlActorView *playerActor;
    fldSkyEncounterCellTable *encounterCellTable;
    const s8 *soundIds;
    u32 *soundHandle;
    s32 *nearestSoundDistance;
    s32 soundSlot;
    s32 ambientSoundSelection;
    s32 surfaceCategory;
    s8 encounterMapVariant;
    s32 altitudeBand;
    s32 volume;
    s32 cellByteIndex;
    s32 packedEncounterCode;
    s32 encounterTableId;
    u16 surfaceFlags;
    f32 playerHeight;

    if (lbl_80346D78 >= 300) {
        debugPrintf(lbl_802B0DC8.timeout);
    } else {
        lbl_80346D78 = 0;
    }
    switch (task->unk19[0]) {
    case 0:
        controlActor->soundState = fn_801E1C7C(0x48);
        soundState = controlActor->soundState;
        lbl_80346C30 = task;
        lbl_80346CE8 = 0;
        for (soundSlot = 0; soundSlot < 9; soundSlot++) {
            soundState->volumes[soundSlot] = -50;
            soundState->handles[soundSlot] = 0;
        }
        for (soundSlot = 0; soundSlot < 9; soundSlot++) {
            lbl_803033B0.nearestSoundDistances[soundSlot] = 1000;
        }
        memset(lbl_803033B0.animationPhase, 0, 0x18);
        memset(lbl_803033B0.remainingFrames, 0, 0x18);
        switch (saveState->sceneVariant) {
        case 0: case 1: case 2: case 3: case 4: case 5:
        case 7: case 12:
            fldMusicVolumeUpdateCallback = fldUpdateThreeZoneMusicVolumes;
            break;
        case 6: case 8: case 9: case 10: case 11:
        case 13: case 14: case 15: case 16:
            fldMusicVolumeUpdateCallback = fldUpdateSixZoneMusicVolumes;
            break;
        default:
            fldMusicVolumeUpdateCallback = fldUpdateMusicVolumesNoop;
            break;
        }
        lbl_80346CDC = 0;
        task->unk19[0]++;
        /* fallthrough */
    case 1:
        lbl_80346CE8++;
        if (lbl_80346CE4 & 1) {
            if (!(lbl_80346CE4 & 2)) {
                fldFlightHudSetCompassMode(9);
            }
            lbl_80346CE4 |= 2;
            lbl_80346CE4 &= ~1;
        } else {
            if (lbl_80346CE4 & 2) {
                fldFlightHudSetCompassMode(10);
            }
            lbl_80346CE4 &= ~2;
        }
        ambientSoundSelection = 0;
        playerActor = lbl_80347450;
        if (playerActor != 0) {
            surfaceFlags = playerActor->groundContact->surfaceFlags;
            if ((u8)(surfaceFlags >> 8) != 0) {
                surfaceCategory = (surfaceFlags >> 8) & 0x7F;
                if (surfaceCategory < 4) {
                    playerHeight = playerActor->position.y;
                    if (surfaceCategory >= 0 && playerHeight > -250.0f && playerHeight < 180.0f) {
                        ambientSoundSelection = 1;
                    }
                } else if (surfaceCategory < 8) {
                    playerHeight = playerActor->position.y;
                    if (playerHeight > -180.0f && playerHeight < 180.0f) {
                        ambientSoundSelection = 2;
                    }
                }
            }
        }
        if (ambientSoundSelection == 1) {
            if (soundState->volumes[0] < 0) {
                soundState->volumes[0] += 10;
            }
            if (soundState->handles[0] == 0) {
                soundState->handles[0] = sndPlaySequence(8, 5, 1);
            } else {
                sndSetSeqVolumeFade(soundState->handles[0], soundState->volumes[0], 0);
            }
        } else if (soundState->handles[0] != 0) {
            if (soundState->volumes[0] > -50) {
                soundState->volumes[0] -= 10;
            }
            sndSetSeqVolumeFade(soundState->handles[0], soundState->volumes[0], 0);
            if (soundState->volumes[0] <= -50) {
                sndStopHandle(soundState->handles[0]);
                soundState->handles[0] = 0;
            }
        }
        if (ambientSoundSelection == 2) {
            if (soundState->volumes[1] < 0) {
                soundState->volumes[1] += 10;
            }
            if (soundState->handles[1] == 0) {
                soundState->handles[1] = sndPlaySequence(8, 5, 2);
            } else {
                sndSetSeqVolumeFade(soundState->handles[1], soundState->volumes[1], 0);
            }
        } else if (soundState->handles[1] != 0) {
            if (soundState->volumes[1] > -50) {
                soundState->volumes[1] -= 10;
            }
            sndSetSeqVolumeFade(soundState->handles[1], soundState->volumes[1], 0);
            if (soundState->volumes[1] <= -50) {
                sndStopHandle(soundState->handles[1]);
                soundState->handles[1] = 0;
            }
        }
        fldUpdateFishPickupPopups();
        if (lbl_80347450 != 0 && lbl_803473A8 != 0) {
            soundHandle = &soundState->handles[2];
            soundIds = lbl_80348D28;
            nearestSoundDistance = lbl_803033B0.nearestSoundDistances;
            for (soundSlot = 2; soundSlot < 9; soundSlot++, soundHandle++, nearestSoundDistance++, soundIds++) {
                volume = 80 - *nearestSoundDistance / 2;
                if (volume > 80) {
                    volume = 80;
                }
                *nearestSoundDistance = volume;
                if (*nearestSoundDistance > -30) {
                    if (*soundHandle == 0) {
                        *soundHandle = sndPlaySequence(8, 5, *soundIds);
                    }
                    if (*soundHandle != 0) {
                        sndSetSeqVolumeFade(*soundHandle, (s8)*nearestSoundDistance, 0);
                    }
                } else if (*soundHandle != 0) {
                    sndStopHandle(*soundHandle);
                    *soundHandle = 0;
                }
                *nearestSoundDistance = 1000;
            }
            if (lbl_8034740E < 1 || lbl_8034740E > 8) {
                lbl_80346CD0 = 0;
                lbl_80346CD8 = 0;
                lbl_80346CD4 = 0;
            } else {
                lbl_80346CD0 = 1;
                encounterMapVariant = saveState->encounterMapVariant;
                if (encounterMapVariant < 0 || encounterMapVariant > 2) {
                    debugPrintf(lbl_802B0DC8.invalidVariant);
                    encounterMapVariant = 0;
                }
                playerActor = lbl_80347450;
                playerHeight = playerActor->position.y;
                /* [V] Bare bge at CA4C accepts unordered; the following
                 * cror(lt,eq) is ordered <=. NaN therefore selects altitudeBand 2. */
                if (playerHeight < -150.0f) {
                    altitudeBand = 0;
                } else if (playerHeight <= 150.0f) {
                    altitudeBand = 1;
                } else {
                    altitudeBand = 2;
                }
                byteOffsets[0] = lbl_802B0DC8.byteOffsets[0];
                encounterCellTable = controlActor->resource->data;
                byteOffsets[1] = lbl_802B0DC8.byteOffsets[1];
                byteOffsets[2] = lbl_802B0DC8.byteOffsets[2];
                byteOffsets[3] = lbl_802B0DC8.byteOffsets[3];
                fldWorldToGridCell(&playerActor->position, &gridCell);
                cellByteIndex = encounterMapVariant * 0x3F0 +
                    (altitudeBand * 0x150 + gridCell.z * 0x38 + gridCell.x * 8 + lbl_8034740E - 1);
                packedEncounterCode = encounterCellTable->packedEncounterCodes[(cellByteIndex & ~3) + byteOffsets[cellByteIndex & 3]];
                /* [V] lbzx at CAF8 bounds the numerator to 0..255;
                 * both divisions have the constant nonzero divisor 10. */
                encounterTableId = packedEncounterCode / 10;
                lbl_80346CD4 = packedEncounterCode % 10;
                if (encounterTableId < 0) {
                    encounterTableId = -encounterTableId;
                }
                lbl_80346CD8 = encounterTableId;
            }
            fldMusicVolumeUpdateCallback();
            fn_80290EA8(14);
            fn_80290E98(-1U);
        }
        return;
    case 0xFF:
        if (controlActor->soundState != 0) {
            soundHandle = soundState->handles;
            for (soundSlot = 0; soundSlot < 9; soundSlot++, soundHandle++) {
                if (*soundHandle != 0) {
                    sndStopHandle(*soundHandle);
                    *soundHandle = 0;
                }
            }
            memFree(controlActor->soundState);
        }
        mapReleaseTaskRecordAndCollider(task);
        lbl_80346C30 = 0;
        break;
    }
}
