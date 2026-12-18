#include "game/field/fld_environment.h"

typedef struct fldEnvCameraView {
    u8 unk0[0x3C];
    f32 verticalShake;
    s32 verticalPhase;
    f32 horizontalShake;
    s32 horizontalPhase;
    u8 unk4C[0xC];
} fldEnvCameraView;

extern const fldEnvColor lbl_8034D460;
extern f32 lbl_80346788, lbl_8034678C;
extern s32 lbl_8034745C, lbl_80347564;
extern fldEnvGroupNode *lbl_80347460;
extern fldEnvActorView *lbl_80347450;
extern fldEnvCameraView lbl_80311970;
extern void GXSetFog(u32 type, f32 start, f32 end, f32 near, f32 far, fldEnvColor color);
extern void fn_80296F28(void);
extern s32 mapIsSkyTravelScene(void);
extern s32 angleDiffWrapped16(s32 a, s32 b);
extern s32 rand(void);
extern f64 __frsqrte(f64 value);
extern f64 __fnmsub(f64 a, f64 b, f64 c);
extern const f32 __float_nan[], __float_huge[];
extern void debugPrintf(char *format, ...);
extern fldEnvMapRecord *mapFileFindRecordByIndex(fldEnvMapGroup *group, u16 id);
extern fldEnvMapRecord *mapFindRecordById(fldEnvMapGroup *group, u16 id);
extern fldEnvMapRecord *mldFindEntryByIdCachedAlt(u16 id, fldEnvMapGroup **group);
extern fldEnvMapRecord *mldFindEntryByIdCached(u16 id, fldEnvMapGroup **group);
extern void njSetBackColor(u32 a, u32 b, u32 c);

const char fldEnvSightIndexError[] = "OVER MAP INDEX(SIGHT)%d";
fldEnvShakeState fldEnvShake;
fldEnvFogTransitionState fldEnvFogTransition;
fldEnvState fldEnvPending;
fldEnvState fldEnvActive;

/* [V] The reference retains four double refinement steps and the MSL
 * special-value branches; the fog expression rounds only after division. */
static inline f64 root(f64 magnitude)
{
    f64 result = 0.0;
#ifdef PORT_GUEST
    /* fogApplyCurrentSettings asks the same root many times a frame (90 in the ship's rooms), and each is four fused
     * steps done in software on the 3DS (ppc.c): the last answer kept, for the same bits */
    static f64 last_magnitude = -1.0, last_result;
    if (magnitude > result && magnitude == last_magnitude) return last_result;
#endif
    if (magnitude > result) {
        f64 estimate = __frsqrte(magnitude);
        estimate = (0.5 * estimate) * __fnmsub(magnitude, estimate * estimate, 3.0);
        estimate = (0.5 * estimate) * __fnmsub(magnitude, estimate * estimate, 3.0);
        estimate = (0.5 * estimate) * __fnmsub(magnitude, estimate * estimate, 3.0);
        estimate = (0.5 * estimate) * __fnmsub(magnitude, estimate * estimate, 3.0);
        result = magnitude * estimate;
#ifdef PORT_GUEST
        last_magnitude = magnitude, last_result = result;
#endif
        return result;
    } else if (result == magnitude) return result;
    else if (magnitude != result) return __float_nan[0];
    else return __float_huge[0];
}

#pragma dont_inline on

/* NON_MATCHING: disableFog - the fog color load is scheduled before the second float move after copy and temporary probes */
void disableFog(void)
{
    f32 zero = 0.0f;
    fldEnvColor color = lbl_8034D460;
    GXSetFog(0, zero, zero, zero, zero, color);
    fn_80296F28();
}

void fogSetColorAndDistance(u32 color, f32 distance)
{
    fldEnvColor value;
    value.r = color >> 8;
    value.g = color >> 16;
    value.b = color >> 24;
    value.a = 255;
    GXSetFog(2, -20000.0f * distance, -lbl_8034678C, -lbl_80346788, -lbl_8034678C, value);
    fn_80296F28();
}

/* NON_MATCHING: fogDisableForDraw - the fog color load is scheduled before the second float move after copy and temporary probes */
void fogDisableForDraw(void)
{
    f32 zero = 0.0f;
    fldEnvColor color = lbl_8034D460;
    GXSetFog(0, zero, zero, zero, zero, color);
    fn_80296F28();
}

#pragma dont_inline reset
void fogApplyCurrentSettings(void)
{
    fldEnvColor color;
    f32 start, end, span, near, far, slope, startValue, endValue;
    far = fldEnvActive.fogFar;
    near = fldEnvActive.fogNear;
    if (far > -1.0f) far = -256.0f;
    if (near > far / 256.0f) near = far / 256.0f;
    start = fldEnvActive.fogStartLevel;
    end = fldEnvActive.fogEndLevel;
    span = end - start;
    color.r = fldEnvActive.fogColor >> 16;
    color.g = fldEnvActive.fogColor >> 8;
    color.b = fldEnvActive.fogColor;
    color.a = 255;
    if (span > 0.0f) {
        if (mapIsSkyTravelScene() == 0) {
            f32 offset = -near;
            f32 scale = (96.0 * root(-far)) / (end * end + 0.01f);
            f32 difference = scale - offset;
            startValue = offset - (start * difference) / 2.0f;
            endValue = (1.0f - end) * difference + scale;
            GXSetFog(4, startValue, endValue, -lbl_80346788, -lbl_8034678C, color);
        } else {
            s32 integer = (s32)((far - near) / span);
            if (integer < 0) integer = -integer;
            slope = integer;
            startValue = -(slope * start + near);
            endValue = slope * end + startValue;
            GXSetFog(5, startValue, endValue, -lbl_80346788, -lbl_8034678C, color);
        }
    } else GXSetFog(0, 0.0f, 0.0f, 0.0f, 0.0f, color);
    fn_80296F28();
}
#pragma dont_inline on

void fldStartDecayingVerticalShake(s32 initialPhase, s32 periodFrames, f32 amplitude, f32 decay)
{
    if (1.0f > decay && periodFrames > 1) {
        fldEnvShake.verticalMode = 2;
        fldEnvShake.verticalAmplitude = amplitude;
        fldEnvShake.verticalDecay = decay;
        fldEnvShake.verticalPhase = initialPhase;
        fldEnvShake.verticalPhaseStep = 65536 / periodFrames;
    } else fldEnvShake.verticalMode = 0;
}

void fldStartHorizontalShakeFade(s32 frames, s32 periodFrames, f32 startAmplitude, f32 targetAmplitude)
{
    fldEnvShake.horizontalMode = 1;
    fldEnvShake.horizontalAmplitude = startAmplitude;
    fldEnvShake.horizontalTarget = targetAmplitude;
    fldEnvShake.horizontalFadeFrames = frames > 1 ? frames : 1;
    if (periodFrames < 2) fldEnvShake.horizontalTarget = 0.0f;
    else fldEnvShake.horizontalPhaseStep = 65536 / periodFrames;
}

void fldStartVerticalShakeFade(s32 frames, s32 periodFrames, f32 startAmplitude, f32 targetAmplitude)
{
    fldEnvShake.verticalMode = 1;
    fldEnvShake.verticalAmplitude = startAmplitude;
    fldEnvShake.verticalTarget = targetAmplitude;
    fldEnvShake.verticalFadeFrames = frames > 1 ? frames : 1;
    if (periodFrames < 2) fldEnvShake.verticalTarget = 0.0f;
    else fldEnvShake.verticalPhaseStep = 65536 / periodFrames;
}

void fogStartLevelTransition(s32 frames, f32 targetStartLevel, f32 currentStartLevel, f32 targetEndLevel, f32 currentEndLevel)
{
    if (frames < 1) return;
    if (1.0f < targetStartLevel) targetStartLevel = 1.0f;
    else if (0.0f > targetStartLevel) targetStartLevel = 0.0f;
    if (1.0f < currentStartLevel) currentStartLevel = 1.0f;
    else if (0.0f > currentStartLevel) currentStartLevel = 0.0f;
    if (1.0f < targetEndLevel) targetEndLevel = 1.0f;
    else if (0.0f > targetEndLevel) targetEndLevel = 0.0f;
    if (1.0f < currentEndLevel) currentEndLevel = 1.0f;
    else if (0.0f > currentEndLevel) currentEndLevel = 0.0f;
    fldEnvFogTransition.startLevel = currentStartLevel;
    fldEnvFogTransition.endLevel = currentEndLevel;
    fldEnvFogTransition.targetStartLevel = targetStartLevel;
    fldEnvFogTransition.targetEndLevel = targetEndLevel;
    fldEnvFogTransition.rangeFrames = frames;
}

void fogSetLevels(f32 startLevel, f32 endLevel)
{
    fogStartLevelTransition(1, startLevel, fldEnvActive.fogStartLevel, endLevel, fldEnvActive.fogEndLevel);
}

void fogStartRangeTransition(s32 frames, f32 nearDistance, f32 farDistance)
{
    f32 oldNear = fldEnvActive.fogNear;
    f32 oldFar = fldEnvActive.fogFar;
    if (frames < 1) return;
    fldEnvFogTransition.nearDistance = oldNear;
    fldEnvFogTransition.farDistance = oldFar;
    fldEnvFogTransition.targetNearDistance = nearDistance;
    fldEnvFogTransition.targetFarDistance = farDistance;
    fldEnvFogTransition.rangeFrames = frames;
}

#define approach(current, target, count, divisor) do { \
    if ((current) != (target)) { \
        if ((count) == 1) (current) = (target); \
        else (current) += ((target) - (current)) / (divisor); \
    } \
} while (0)

/* NON_MATCHING: fogUpdateTransitions - packed-color and base registers differ after bounded permutation and local lifetime, type and order probes */
void fogUpdateTransitions(void)
{
    s32 count = fldEnvFogTransition.colorFrames;
    f32 divisor;
    u32 red, green, combined;
    if (count > 0) {
        divisor = count;
        approach(fldEnvFogTransition.red, fldEnvFogTransition.targetRed, count, divisor);
        approach(fldEnvFogTransition.green, fldEnvFogTransition.targetGreen, count, divisor);
        approach(fldEnvFogTransition.blue, fldEnvFogTransition.targetBlue, count, divisor);
        red = (s32)fldEnvFogTransition.red;
        green = (s32)fldEnvFogTransition.green;
        /* The interpolation count is no longer needed; reuse it for blue. */
        count = (s32)fldEnvFogTransition.blue;
        /* [V] The reference writes the packed word after each assembly step. */
        fldEnvFogTransition.packedColor = red & 255;
        fldEnvFogTransition.packedColor = (red & 255) << 8;
        combined = ((red & 255) << 8) | (green & 255);
        fldEnvFogTransition.packedColor = combined;
        fldEnvFogTransition.packedColor = combined << 8;
        combined = (count & 0xFF0000FF) | ((combined << 8) & 0x00FFFF00);
        fldEnvFogTransition.packedColor = combined;
        combined |= 0xFF000000;
        fldEnvFogTransition.packedColor = combined;
        fldEnvPending.fogColor = combined;
        fldEnvFogTransition.colorFrames--;
    }
    count = fldEnvFogTransition.rangeFrames;
    if (count > 0) {
        divisor = count;
        approach(fldEnvFogTransition.nearDistance, fldEnvFogTransition.targetNearDistance, count, divisor);
        approach(fldEnvFogTransition.startLevel, fldEnvFogTransition.targetStartLevel, count, divisor);
        approach(fldEnvFogTransition.farDistance, fldEnvFogTransition.targetFarDistance, count, divisor);
        approach(fldEnvFogTransition.endLevel, fldEnvFogTransition.targetEndLevel, count, divisor);
        fldEnvPending.fogNear = fldEnvFogTransition.nearDistance;
        fldEnvPending.fogFar = fldEnvFogTransition.farDistance;
        fldEnvPending.fogStartLevel = fldEnvFogTransition.startLevel;
        fldEnvPending.fogEndLevel = fldEnvFogTransition.endLevel;
        fldEnvFogTransition.rangeFrames--;
    }
}

s32 fldEnvUpdateActorVisibility(fldEnvActorView *work)
{
    s32 result;
    if (fldEnvActive.visibilityFilterActive == 0) { work->hiddenBySight = 0; result = 1; }
    else if (fldEnvActive.sightId == 0xFFFF) { work->hiddenBySight = 1; result = 0; }
    else if (work->mapRecord != 0) {
        if (fldEnvActive.visibilityGeneration == work->mapRecord->visibilityGeneration) { work->hiddenBySight = 0; result = 1; }
        else { work->hiddenBySight = 1; result = 0; }
    } else { work->hiddenBySight = 0; result = 1; }
    return result;
}

void fldEnvStampVisibleRecords(s32 generation, fldEnvMapGroup *group, fldEnvIdList *ids)
{
    fldEnvGroupNode *groupNode;
    s32 count, id;
    fldEnvMapGroup *candidateGroup;
    s32 *cursor;
    fldEnvMapGroup *cachedGroup = 0;
    fldEnvMapRecord *record;
    if (ids == 0) return;
    if ((count = ids->count) <= 0) return;
    cursor = ids->ids;
    do {
        id = *cursor;
        if (id >= 0) {
            record = mapFileFindRecordByIndex(group, (u16)id);
            if (record != 0) record->visibilityGeneration = generation;
            else debugPrintf((char *)fldEnvSightIndexError, id);
        } else {
            record = cachedGroup != 0 ? mapFindRecordById(cachedGroup, (u16)id) : 0;
            if (record == 0) {
                if (lbl_8034745C > 0) {
                    if (cachedGroup == 0) {
                        groupNode = lbl_80347460;
                        while (groupNode != 0 && record == 0) {
                            candidateGroup = groupNode->group;
                            if (candidateGroup != 0 && group != candidateGroup) record = mapFindRecordById(candidateGroup, (u16)id);
                            groupNode = groupNode->next;
                        }
                    } else {
                        groupNode = lbl_80347460;
                        while (groupNode != 0 && record == 0) {
                            candidateGroup = groupNode->group;
                            if (candidateGroup != 0 && group != candidateGroup && cachedGroup != candidateGroup) record = mapFindRecordById(candidateGroup, (u16)id);
                            groupNode = groupNode->next;
                        }
                    }
                    if (record != 0) { record->visibilityGeneration = generation; cachedGroup = candidateGroup; }
                }
            } else record->visibilityGeneration = generation;
        }
        cursor++;
    } while (--count > 0);
}

/* NON_MATCHING: fldEnvInitGroupVisibility - ID cursor and generation registers still differ after bounded permutation and count-allocation probes */
void fldEnvInitGroupVisibility(fldEnvMapGroup *group)
{
    s32 *cursor;
    s32 count;
    s32 generation = fldEnvActive.visibilityGeneration - 1;
    fldEnvMapRecord *record;
    fldEnvIdList *ids;
    if ((count = group->count) > 0) {
        record = group->records;
        do { record->visibilityGeneration = generation; record++; } while (--count > 0);
    }
    if (fldEnvActive.sightRecord != 0) {
        ids = fldEnvActive.sightRecord->visibleRecords;
        generation = fldEnvActive.visibilityGeneration;
        if (ids != 0) {
            count = ids->count;
            if (count > 0) {
                cursor = ids->ids;
                do {
                    if (*cursor < 0) {
                        record = mapFindRecordById(group, (u16)*cursor);
                        if (record != 0) record->visibilityGeneration = generation;
                    }
                    cursor++;
                } while (--count > 0);
            }
        }
    }
}

s32 fldEnvDetachGroup(fldEnvMapGroup *group)
{
    s32 result = 0;
    if (fldEnvActive.sightGroup == group) {
        fldEnvActive.sightGroup = 0;
        fldEnvActive.sightRecord = 0;
        result = 1;
    }
    if (fldEnvActive.sourceGroup == group) {
        fldEnvActive.sourceGroup = 0;
        fldEnvActive.sourceRecord = 0;
        result = 1;
    }
    return result;
}

void fldEnvSetSourceId(u16 sourceId) { if (sourceId != 0xFFFF) fldEnvPending.sourceId = sourceId; }
void fogSetPendingRange(f32 nearDistance, f32 farDistance) { fldEnvPending.fogNear = nearDistance; fldEnvPending.fogFar = farDistance; }
void fogSetPendingColor(u32 color) { fldEnvPending.fogColor = color; }
void fldEnvSetPlayerSourceEnabled(s8 enabled) { fldEnvPending.usePlayerSource = enabled; }
void fldEnvSetVisibilityEnabled(s8 enabled) { fldEnvPending.visibilityEnabled = enabled; }
void fogSetPendingEnabled(s8 enabled) { fldEnvPending.fogEnabled = enabled; }
void fldEnvSetEnabled(s8 enabled) { fldEnvPending.enabled = enabled; }

/* NON_MATCHING: fldEnvSelectSightRecords - cached state addresses and zero-store scratch registers differ after pointer, ID and store-order probes */
void fldEnvSelectSightRecords(void)
{
    u16 requested = fldEnvPending.sourceId;
    fldEnvMapGroup *group = fldEnvActive.sightGroup;
    fldEnvMapGroup *sightGroup;
    fldEnvMapRecord *record = mldFindEntryByIdCachedAlt(requested, &group);
    fldEnvMapRecord *sightRecord;
    u16 id;
    if (record != 0) {
        fldEnvActive.sourceId = fldEnvPending.sourceId;
        fldEnvActive.visibilityGeneration++;
        id = record->linkedSightIds->count > 0 ? record->linkedSightIds->ids[0] : -1;
        if (id != 0xFFFF) {
            sightGroup = group;
            sightRecord = mldFindEntryByIdCached(id, &sightGroup);
        } else sightRecord = 0;
        if (sightRecord != 0) {
            fldEnvActive.sightId = sightRecord->id;
            fldEnvActive.sightRecord = sightRecord;
            fldEnvActive.sightGroup = sightGroup;
            sightRecord->visibilityGeneration = fldEnvActive.visibilityGeneration;
            fldEnvActive.sourceRecord = record;
            fldEnvActive.sourceGroup = group;
            if (fldEnvPending.unk3 != 0) fldEnvStampVisibleRecords(fldEnvActive.visibilityGeneration, group, record->visibleRecords);
        } else {
            fldEnvActive.sourceRecord = 0;
            fldEnvActive.sightId = fldEnvPending.sourceId;
            fldEnvActive.sightRecord = record;
            fldEnvActive.sourceGroup = 0;
            fldEnvActive.sightGroup = group;
        }
        record->visibilityGeneration = fldEnvActive.visibilityGeneration;
        fldEnvStampVisibleRecords(fldEnvActive.visibilityGeneration, fldEnvActive.sightGroup, fldEnvActive.sightRecord->visibleRecords);
    } else {
        fldEnvActive.sourceId = 0xFFFF;
        fldEnvActive.sightId = 0xFFFF;
        fldEnvActive.sightRecord = 0;
        fldEnvActive.sourceRecord = 0;
        fldEnvActive.sightGroup = 0;
        fldEnvActive.sourceGroup = 0;
    }
}

/* NON_MATCHING: fldEnvUpdate - separate state objects use different base registers after local-order, switch and conditional probes */
void fldEnvUpdate(void)
{
    fldEnvShakeState *shake = &fldEnvShake;
    fldEnvState *pending = &fldEnvPending, *active = &fldEnvActive;
    fldEnvGroupNode *groupNode;
    fldEnvMapGroup *group;
    fldEnvMapRecord *record;
    s32 count, previousGeneration, phaseBeforeQuarterTurn, phaseAfterQuarterTurn;
    fogUpdateTransitions();
    if (pending->enabled == 1) {
        if (active->enabled == 0 || active->backgroundColorA != pending->backgroundColorA || active->backgroundColorB != pending->backgroundColorB)
            njSetBackColor(pending->backgroundColorA, pending->backgroundColorA, pending->backgroundColorB);
        lbl_80347564 = pending->fogEnabled;
        if (pending->fogEnabled != 0) {
            active->fogColor = pending->fogColor;
            active->fogNear = pending->fogNear;
            active->fogFar = pending->fogFar;
            active->fogEnabled = pending->fogEnabled;
            active->fogStartLevel = pending->fogStartLevel;
            active->fogEndLevel = pending->fogEndLevel;
        }
        active->backgroundColorA = pending->backgroundColorA;
        active->backgroundColorB = pending->backgroundColorB;
        if (pending->usePlayerSource != 0 && lbl_80347450 != 0 && lbl_80347450->groundInfo != 0 && lbl_80347450->groundInfo->unk2A != 0xFFFF)
            pending->sourceId = lbl_80347450->groundInfo->unk2A;
        active->usePlayerSource = pending->usePlayerSource;
        if (pending->visibilityEnabled != 0 && pending->sourceId != 0xFFFF) {
            if (active->enabled == 0 || active->unk3 != pending->unk3 || active->visibilityEnabled != pending->visibilityEnabled || active->sourceId != pending->sourceId) {
                if (active->unk3 != pending->unk3 || active->visibilityEnabled != pending->visibilityEnabled) {
                    previousGeneration = active->visibilityGeneration - 1;
                    groupNode = lbl_80347460;
                    while (groupNode != 0) {
                        group = groupNode->group;
                        if (group != 0) {
                            count = group->count;
                            if (count > 0) {
                                record = group->records;
                                do { record->visibilityGeneration = previousGeneration; record++; } while (--count > 0);
                            }
                        }
                        groupNode = groupNode->next;
                    }
                }
                fldEnvSelectSightRecords();
            }
        } else if (pending->sourceId == 0xFFFF) {
            pending->sightRecord = 0;
            active->sourceId = active->sightId = 0xFFFF;
            active->sightRecord = 0;
        }
        active->unk3 = pending->unk3;
        active->visibilityEnabled = pending->visibilityEnabled;
        switch (shake->verticalMode) {
        case 1:
            if (shake->verticalFadeFrames > 0) {
                if (shake->verticalFadeFrames == 1) {
                    shake->verticalAmplitude = shake->verticalTarget;
                    if (0.0f >= shake->verticalAmplitude) {
                        shake->verticalPhaseStep = 0;
                        lbl_80311970.verticalShake = 0.0f;
                        shake->verticalPhase = 0;
                        shake->verticalMode = 0;
                    }
                } else shake->verticalAmplitude += (shake->verticalTarget - shake->verticalAmplitude) / shake->verticalFadeFrames;
                shake->verticalFadeFrames--;
            }
            if (shake->verticalPhaseStep > 0) {
                shake->verticalPhase += shake->verticalPhaseStep;
                lbl_80311970.verticalPhase = shake->verticalPhase;
                lbl_80311970.verticalShake = shake->verticalAmplitude * (0.000030517578f * rand());
            }
            break;
        case 2:
            phaseBeforeQuarterTurn = angleDiffWrapped16(shake->verticalPhase, 0x4000);
            shake->verticalPhase += shake->verticalPhaseStep;
            phaseAfterQuarterTurn = angleDiffWrapped16(shake->verticalPhase, 0x4000);
            if ((phaseBeforeQuarterTurn ^ phaseAfterQuarterTurn) < 0) {
                shake->verticalAmplitude *= shake->verticalDecay;
                if (0.01f >= shake->verticalAmplitude) {
                    shake->verticalPhaseStep = 0;
                    lbl_80311970.verticalShake = 0.0f;
                    shake->verticalPhase = 0;
                    shake->verticalMode = 0;
                }
            }
            if (shake->verticalPhaseStep > 0) {
                lbl_80311970.verticalPhase = shake->verticalPhase;
                lbl_80311970.verticalShake = shake->verticalAmplitude;
            }
            break;
        }
        switch (shake->horizontalMode) {
        case 1:
            if (shake->horizontalFadeFrames > 0) {
                if (shake->horizontalFadeFrames == 1) {
                    shake->horizontalAmplitude = shake->horizontalTarget;
                    if (0.0f >= shake->horizontalAmplitude) {
                        shake->horizontalPhaseStep = 0;
                        lbl_80311970.horizontalShake = 0.0f;
                        shake->horizontalPhase = 0;
                        shake->horizontalMode = 0;
                    }
                } else shake->horizontalAmplitude += (shake->horizontalTarget - shake->horizontalAmplitude) / shake->horizontalFadeFrames;
                shake->horizontalFadeFrames--;
            }
            if (shake->horizontalPhaseStep > 0) {
                shake->horizontalPhase += shake->horizontalPhaseStep;
                lbl_80311970.horizontalPhase = shake->horizontalPhase;
                lbl_80311970.horizontalShake = shake->horizontalAmplitude * (0.000030517578f * rand());
            }
            break;
        case 2:
            phaseBeforeQuarterTurn = angleDiffWrapped16(shake->horizontalPhase, 0x4000);
            shake->horizontalPhase += shake->horizontalPhaseStep;
            phaseAfterQuarterTurn = angleDiffWrapped16(shake->horizontalPhase, 0x4000);
            if ((phaseBeforeQuarterTurn ^ phaseAfterQuarterTurn) < 0) {
                shake->horizontalAmplitude *= shake->horizontalDecay;
                if (0.01f >= shake->horizontalAmplitude) {
                    shake->horizontalPhaseStep = 0;
                    lbl_80311970.horizontalShake = 0.0f;
                    shake->horizontalPhase = 0;
                    shake->horizontalMode = 0;
                }
            }
            if (shake->horizontalPhaseStep > 0) {
                lbl_80311970.horizontalPhase = shake->horizontalPhase;
                lbl_80311970.horizontalShake = shake->horizontalAmplitude;
            }
            break;
        }
    }
    active->enabled = pending->enabled;
    if (pending->enabled != 0 && active->visibilityEnabled != 0) active->visibilityFilterActive = 1;
    else active->visibilityFilterActive = 0;
}

void fogStartColorTransition(u32 color, s32 frames)
{
    u32 old = fldEnvActive.fogColor;
    if (frames < 1) return;
    fldEnvFogTransition.blue = old & 255;
    fldEnvFogTransition.green = (old >> 8) & 255;
    fldEnvFogTransition.red = (old >> 16) & 255;
    fldEnvFogTransition.targetBlue = color & 255;
    fldEnvFogTransition.targetGreen = (color >> 8) & 255;
    fldEnvFogTransition.targetRed = (color >> 16) & 255;
    fldEnvFogTransition.colorFrames = frames;
}

/* NON_MATCHING: fldEnvInit - state-base registers and address grouping differ after explicit stores, cached pointers and direct-global probes */
void fldEnvInit(void)
{
    fldEnvPending.enabled = 0;
    fldEnvPending.visibilityEnabled = 0;
    fldEnvFogTransition.colorFrames = 0;
    fldEnvFogTransition.rangeFrames = 0;
    fldEnvActive.enabled = 0;
    fldEnvActive.unk3 = 0;
    fldEnvActive.usePlayerSource = 0;
    fldEnvActive.visibilityFilterActive = 1;
    fldEnvPending.unk3 = 0;
    fldEnvActive.visibilityEnabled = 0;
    fldEnvActive.backgroundColorB = 0xFF000000;
    fldEnvActive.backgroundColorA = 0xFF000000;
    fldEnvPending.backgroundColorB = 0xFF000000;
    fldEnvPending.backgroundColorA = 0xFF000000;
    fldEnvActive.fogEnabled = 0;
    fldEnvPending.fogEnabled = 0;
    fldEnvActive.fogColor = 0xFFFF0000;
    fldEnvPending.fogColor = 0xFF000000;
    fldEnvActive.fogNear = -1.0f;
    fldEnvPending.fogNear = -1.0f;
    fldEnvActive.fogStartLevel = 0.0f;
    fldEnvPending.fogStartLevel = 0.0f;
    fldEnvActive.fogEndLevel = 1.0f;
    fldEnvPending.fogEndLevel = 1.0f;
    fldEnvActive.fogFar = -65536.0f;
    fldEnvPending.fogFar = -65536.0f;
    fldEnvActive.sourceId = 0xFFFF;
    fldEnvPending.sourceId = 0xFFFF;
    fldEnvActive.sightId = 0xFFFF;
    fldEnvPending.sightId = 0xFFFF;
    fldEnvActive.sightRecord = 0;
    fldEnvActive.sourceRecord = 0;
    fldEnvPending.sightRecord = 0;
    fldEnvActive.sightGroup = 0;
    fldEnvActive.sourceGroup = 0;
    fldEnvPending.sightGroup = 0;
    fldEnvActive.visibilityGeneration = -1;
    fldEnvShake.horizontalMode = 0;
    fldEnvShake.verticalMode = 0;
    fldEnvShake.horizontalTarget = 0.0f;
    fldEnvShake.horizontalAmplitude = 0.0f;
    fldEnvShake.verticalTarget = 0.0f;
    fldEnvShake.verticalAmplitude = 0.0f;
    fldEnvShake.horizontalPhaseStep = 0;
    fldEnvShake.horizontalPhase = 0;
    fldEnvShake.verticalPhaseStep = 0;
    fldEnvShake.verticalPhase = 0;
    fldEnvShake.horizontalFadeFrames = 0;
    fldEnvShake.verticalFadeFrames = 0;
    lbl_80311970.horizontalShake = 0.0f;
    lbl_80311970.verticalShake = 0.0f;
    fldEnvPending.enabled = 1;
    fldEnvPending.visibilityEnabled = 1;
}

#pragma dont_inline reset
