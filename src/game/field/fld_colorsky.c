#include "game/field/fld_colorsky.h"

/* [V] Direct ELF comparison: all 16 .sbss bytes and 120 .sdata2 bytes match,
 * including 80348C8C/80348CEC padding. MWCC gives .sbss alignment 8 rather
 * than the reference's 4. Retain the object-wide assembly fallback. */

extern const fldSkySampleOffset lbl_802E0DA0[5];
extern const fldSkySampleOffset lbl_802E0DC8[5];
extern fldSkyFlightStateView lbl_8030CEA0;
extern fldSkyFlagsView lbl_80310B3C;
extern fldSkyCameraView lbl_80311970;
extern fldSkyActorView *lbl_80347450;
extern s32 lbl_803473A8;
extern f32 lbl_80346788, lbl_8034678C, lbl_80347560;

extern f32 fldCalcBlendWeight(s32 x, s32 z, f32 targetX, f32 targetZ);
extern s32 mapIsSkyTravelScene(void);
extern void fogSetPendingColor(u32 color);
extern void fogSetRange(f32 near, f32 far);
extern void mapReleaseTaskRecordAndCollider(UnkTask *task);
extern s32 scptTskInit(UnkTask *task);
extern s32 scptTskUpdateActor(fldSkyActorView *actor);
extern s32 scptTskConsumeActorTaskRequest(fldSkyActorView *actor);
extern void scptTskReleaseActor(fldSkyActorView *actor);
extern void actorDrawMotion(fldSkyActorView *actor);
extern f32 njCos(s32 angle);
extern f32 njSin(s32 angle);
extern void njClipZ(f32 near, f32 far);

/* [V] MWCC emits these uninitialized small-data declarations in reverse. */
fldSkySamplePoint *fldSkySamplePoints;
fldSkyColor *fldSkySampleColors;
fldSkyColor *fldSkyUpperColor;
f32 fldSkyHeightBlendScale;

/* [V] The target compiler lowers these casts to fctiwz. Preserve its result
 * on other hosts too, including NaN and overflow (Gekko manual, 12-64;
 * PowerPC Programming Environments, D.4.2). The game uses the low word only.
 * https://doc.kodewerx.org/documents/gekko_user_manual.pdf
 * https://www.nxp.com/docs/en/user-guide/MPCFPE.pdf */
static inline s32 truncate_word(f32 value)
{
#ifdef __MWERKS__
    return (s32)value;
#else
    union { f32 value; u32 bits; } number;
    u32 magnitude;
    number.value = value;
    magnitude = number.bits & 0x7FFFFFFF;
    if (magnitude >= 0x4F000000) {
        if (magnitude > 0x7F800000 || (number.bits & 0x80000000)) {
            return -2147483647 - 1;
        }
        return 2147483647;
    }
    return (s32)value;
#endif
}

/* Each addition is rounded to single precision, in sample order. */
#define ACCUMULATE_COLOR(out, channelIndex, upperColorWeight, sampleColorWeight, totalWeight) do { \
    (out) = 0.0f; \
    (out) += sampleWeights[0] * (f32)fldSkySampleColors[0].channel[channelIndex]; \
    (out) += sampleWeights[1] * (f32)fldSkySampleColors[1].channel[channelIndex]; \
    (out) += sampleWeights[2] * (f32)fldSkySampleColors[2].channel[channelIndex]; \
    (out) += sampleWeights[3] * (f32)fldSkySampleColors[3].channel[channelIndex]; \
    (out) += sampleWeights[4] * (f32)fldSkySampleColors[4].channel[channelIndex]; \
    (out) += sampleWeights[5] * (f32)fldSkySampleColors[5].channel[channelIndex]; \
    (out) += sampleWeights[6] * (f32)fldSkySampleColors[6].channel[channelIndex]; \
    (out) = (upperColorWeight) * (f32)fldSkyUpperColor->channel[channelIndex] + \
        (((sampleColorWeight) * (out)) / (totalWeight)); \
} while (0)

#define WEIGHTED_COLOR(channelIndex) \
    (sampleWeights[6] * (f32)fldSkySampleColors[6].channel[channelIndex] + \
    (sampleWeights[5] * (f32)fldSkySampleColors[5].channel[channelIndex] + \
    (sampleWeights[4] * (f32)fldSkySampleColors[4].channel[channelIndex] + \
    (sampleWeights[3] * (f32)fldSkySampleColors[3].channel[channelIndex] + \
    (sampleWeights[2] * (f32)fldSkySampleColors[2].channel[channelIndex] + \
    (sampleWeights[1] * (f32)fldSkySampleColors[1].channel[channelIndex] + \
    (sampleWeights[0] * (f32)fldSkySampleColors[0].channel[channelIndex] + 0.0f)))))))

/* [V] The terminator overlays x; vertices have a 0x1C stride. All clamps test
 * ordered < or >. In particular, unordered values take neither clamp. */
#define SHADE_VERTICES() do { \
    for (vertex = mesh->vertices; vertex->xOrTerminator.terminator != 255; vertex++) { \
        f32 x = vertex->xOrTerminator.x; \
        f32 z = vertex->z; \
        s32 xColorIndex = x > 0.0f ? 0 : 2; \
        s32 zColorIndex = z > 0.0f ? 1 : 3; \
        f32 absX = x < 0.0f ? -x : x; \
        f32 absZ = z < 0.0f ? -z : z; \
        f32 heightBlend = (f32)(0.5 + (f64)(vertex->y * fldSkyHeightBlendScale)); \
        if (heightBlend > 1.0f) heightBlend = 1.0f; \
        else if (heightBlend < 0.0f) heightBlend = 0.0f; \
        for (channelIndex = 0; channelIndex < 3; channelIndex++) { \
            f32 value = skyColors[4][channelIndex] * heightBlend + (1.0f - heightBlend) * \
                ((absX * skyColors[xColorIndex][channelIndex] + absZ * skyColors[zColorIndex][channelIndex]) / \
                 (0.1f + (absX + absZ))); \
            if (value > 255.0f) value = 255.0f; \
            else if (value < 30.0f) value = 30.0f; \
            rgb[channelIndex] = (u8)truncate_word(value); \
        } \
        vertex->color = ((u32)rgb[0] << 24) | ((u32)rgb[1] << 16) | \
                        ((u32)rgb[2] << 8) | 255; \
    } \
} while (0)

/* NON_MATCHING: fldColorsky2 - pass 1: typed array loops retain register, scheduling and literal-pool differences; all states, clamps and IEEE zero/NaN paths reviewed. */
void fldColorsky2(UnkTask *task)
{
    f32 skyColors[5][3];
    f32 sampleWeights[7];
    u8 rgb[3];
    const fldSkySampleOffset *sampleOffset;
    fldSkyVertex *vertex;
    fldSkyMeshView *mesh;
    fldSkyActorView *actor;
    f32 upperColorWeight, sampleColorWeight, totalWeight, value, targetZ;
    s32 sampleIndex, skyColorIndex, channelIndex;

    actor = task->unk24;
    switch (task->unk19[0]) {
    case 0:
        texLoadTexList(actor->textureList);
        fldSkySampleColors = actor->record->parameters->sampleColors;
        fldSkyUpperColor = &actor->record->parameters->upperColor;
        /* [V] Unsigned blendHeight -> single, then double division; zero yields +Inf. */
        fldSkyHeightBlendScale = (f32)(0.5 / (f64)(f32)actor->record->parameters->blendHeight);
        fldSkySamplePoints = actor->record->parameters->samplePoints;
        scptTskInit(task);
        task->unk19[0] = 2;
        break;
    case 1:
        mesh = actor->geometry->meshes->mesh;
        lbl_80346788 = lbl_80347560;
        lbl_8034678C = -60000.0f;
        njClipZ(lbl_80347560, -60000.0f);
        actor->flags |= 0x2000;
        actor->rotationY = truncate_word(182.04445f * (f32)truncate_word(lbl_8030CEA0.flightHeadingDegrees));
        if (lbl_8030CEA0.flightY < -150.0f) {
            sampleColorWeight = (f32)(0.008 * (f64)lbl_8030CEA0.flightY + 2.0);
            upperColorWeight = 0.0f;
        } else if (lbl_8030CEA0.flightY > 150.0f) {
            upperColorWeight = 0.003f * (lbl_8030CEA0.flightY - 150.0f);
            sampleColorWeight = 1.0f - upperColorWeight;
        } else {
            sampleColorWeight = 1.0f;
            upperColorWeight = 0.0f;
        }
        sampleOffset = lbl_802E0DA0;
        for (skyColorIndex = 0; skyColorIndex < 5; skyColorIndex++, sampleOffset++) {
            totalWeight = 0.0f;
            for (sampleIndex = 0; sampleIndex < 7; sampleIndex++) {
                value = fldCalcBlendWeight(fldSkySamplePoints[sampleIndex].x, fldSkySamplePoints[sampleIndex].z,
                    lbl_8030CEA0.flightX + sampleOffset->x, lbl_8030CEA0.flightZ + sampleOffset->z);
                sampleWeights[sampleIndex] = value;
                totalWeight += value;
            }
            /* [V] No guard for totalWeight == 0 in the reference: retain IEEE division. */
            for (channelIndex = 0; channelIndex < 3; channelIndex++) {
                ACCUMULATE_COLOR(skyColors[skyColorIndex][channelIndex], channelIndex, upperColorWeight, sampleColorWeight, totalWeight);
            }
        }
        if (!(lbl_80310B3C.flags & 0x8000)) {
            totalWeight = 0.0f;
            for (sampleIndex = 0; sampleIndex < 7; sampleIndex++) {
                targetZ = -((1000.0f * njCos(lbl_80311970.yaw)) - actor->z);
                value = fldCalcBlendWeight(fldSkySamplePoints[sampleIndex].x, fldSkySamplePoints[sampleIndex].z,
                    -((1000.0f * njSin(lbl_80311970.yaw)) - actor->x), targetZ);
                sampleWeights[sampleIndex] = value;
                totalWeight += value;
            }
            for (channelIndex = 0; channelIndex < 3; channelIndex++) {
                value = upperColorWeight * (f32)fldSkyUpperColor->channel[channelIndex] +
                    ((sampleColorWeight * WEIGHTED_COLOR(channelIndex)) / totalWeight);
                if (value > 255.0f) rgb[channelIndex] = 255;
                else if (value < 0.0f) rgb[channelIndex] = 0;
                else rgb[channelIndex] = (u8)truncate_word(value);
            }
            fogSetPendingColor(0xFF000000 | ((u32)rgb[0] << 16) | ((u32)rgb[1] << 8) | rgb[2]);
        }
        SHADE_VERTICES();
        if (scptTskUpdateActor(actor) == 0) {
            actorDrawMotion(actor);
        }
        if (scptTskConsumeActorTaskRequest(actor) == 2) {
            task->unk19[0] = 2;
        }
        break;
    case 2:
        scptTskUpdateActor(actor);
        if (scptTskConsumeActorTaskRequest(actor) == 1) {
            task->unk19[0] = 1;
        }
        break;
    case 255:
        if (actor->textureList != 0) {
            texListRelease(actor->textureList, 0);
            actor->textureList = 0;
            scptTskReleaseActor(actor);
            mapReleaseTaskRecordAndCollider(task);
        }
        break;
    }
}

/* NON_MATCHING: fldColorsky - pass 1: typed array loops retain register, scheduling and literal-pool differences; fifth-iteration inherited weight and all state/NaN paths reviewed. */
void fldColorsky(UnkTask *task)
{
    f32 skyColors[5][3];
    f32 sampleWeights[7];
    u8 rgb[3];
    const fldSkySampleOffset *sampleOffset;
    fldSkyVertex *vertex;
    fldSkyMeshView *mesh;
    fldSkyActorView *actor;
    f32 upperColorWeight, sampleColorWeight, totalWeight, value, targetZ, viewWeight;
    s32 red, green, blue;
    s32 sampleIndex, skyColorIndex, channelIndex;

    actor = task->unk24;
    if (lbl_80347450 == 0 || (task->unk19[0] != 255 && lbl_803473A8 == 0)) {
        return;
    }
    switch (task->unk19[0]) {
    case 0:
        texLoadTexList(actor->textureList);
        fldSkySampleColors = actor->record->parameters->sampleColors;
        fldSkyUpperColor = &actor->record->parameters->upperColor;
        fldSkyHeightBlendScale = (f32)(0.5 / (f64)(f32)actor->record->parameters->blendHeight);
        fldSkySamplePoints = actor->record->parameters->samplePoints;
        scptTskInit(task);
        task->unk19[0]++;
        actor->scaleX = 6.0f;
        actor->scaleY = 6.0f;
        actor->scaleZ = 6.0f;
        /* fall through */
    case 1:
        mesh = actor->geometry->meshes->mesh;
        lbl_80346788 = lbl_80347560;
        lbl_8034678C = -25000.0f;
        njClipZ(lbl_80347560, -25000.0f);
        actor->flags |= 0x2000;
        actor->record->parameters->flags |= 1;
        actor->x = lbl_80347450->x;
        actor->y = lbl_80347450->y;
        actor->z = lbl_80347450->z;
        if (actor->y < -150.0f) {
            sampleColorWeight = (f32)(0.008 * (f64)actor->y + 2.0);
            upperColorWeight = 0.0f;
        } else if (actor->y > 150.0f) {
            upperColorWeight = 0.003f * (actor->y - 150.0f);
            sampleColorWeight = 1.0f - upperColorWeight;
        } else {
            sampleColorWeight = 1.0f;
            upperColorWeight = 0.0f;
        }
        if (mapIsSkyTravelScene() == 0) {
            sampleOffset = lbl_802E0DA0;
            for (skyColorIndex = 0; skyColorIndex < 5; skyColorIndex++, sampleOffset++) {
                totalWeight = 0.0f;
                for (sampleIndex = 0; sampleIndex < 7; sampleIndex++) {
                    value = fldCalcBlendWeight(fldSkySamplePoints[sampleIndex].x, fldSkySamplePoints[sampleIndex].z,
                        actor->x + sampleOffset->x, actor->z + sampleOffset->z);
                    sampleWeights[sampleIndex] = value;
                    totalWeight += value;
                }
                for (channelIndex = 0; channelIndex < 3; channelIndex++) {
                    ACCUMULATE_COLOR(skyColors[skyColorIndex][channelIndex], channelIndex, upperColorWeight, sampleColorWeight, totalWeight);
                }
            }
            totalWeight = 0.0f;
            for (sampleIndex = 0; sampleIndex < 7; sampleIndex++) {
                targetZ = -((500.0f * njCos(lbl_80311970.yaw)) - actor->z);
                value = fldCalcBlendWeight(fldSkySamplePoints[sampleIndex].x, fldSkySamplePoints[sampleIndex].z,
                    -((500.0f * njSin(lbl_80311970.yaw)) - actor->x), targetZ);
                sampleWeights[sampleIndex] = value;
                totalWeight += value;
            }
            for (channelIndex = 0; channelIndex < 3; channelIndex++) {
                value = upperColorWeight * (f32)fldSkyUpperColor->channel[channelIndex] +
                    ((sampleColorWeight * WEIGHTED_COLOR(channelIndex)) / totalWeight);
                if (value > 255.0f) rgb[channelIndex] = 255;
                else if (value < 0.0f) rgb[channelIndex] = 0;
                else rgb[channelIndex] = (u8)truncate_word(value);
            }
            fogSetPendingColor(0xFF000000 | ((u32)rgb[0] << 16) | ((u32)rgb[1] << 8) | rgb[2]);
        } else {
            sampleOffset = lbl_802E0DC8;
            for (skyColorIndex = 0; skyColorIndex < 5; skyColorIndex++, sampleOffset++) {
                totalWeight = 0.0f;
                for (sampleIndex = 0; sampleIndex < 7; sampleIndex++) {
                    value = fldCalcBlendWeight(fldSkySamplePoints[sampleIndex].x, fldSkySamplePoints[sampleIndex].z,
                        actor->x + sampleOffset->x, actor->z + sampleOffset->z) * 10.0f;
                    value = value * (value * (value * value));
                    totalWeight += value;
                    sampleWeights[sampleIndex] = value;
                }
                for (channelIndex = 0; channelIndex < 3; channelIndex++) {
                    ACCUMULATE_COLOR(skyColors[skyColorIndex][channelIndex], channelIndex, upperColorWeight, sampleColorWeight, totalWeight);
                }
            }
            totalWeight = 0.0f;
            viewWeight = 0.0f;
            red = green = blue = 0;
            for (skyColorIndex = 0; skyColorIndex < 5; skyColorIndex++) {
                switch (skyColorIndex) {
                case 0: viewWeight = -njSin(lbl_80311970.yaw); break;
                case 1: viewWeight = -njCos(lbl_80311970.yaw); break;
                case 2: viewWeight = njSin(lbl_80311970.yaw); break;
                case 3: viewWeight = njCos(lbl_80311970.yaw); break;
                }
                /* [V] At skyColorIndex == 4, f1 still holds the preceding *weight*, not
                 * an uninitialized viewWeight: apply the affine update again. */
                viewWeight = 0.17f * viewWeight + 1.0f;
                totalWeight += viewWeight;
                red = truncate_word(viewWeight * skyColors[skyColorIndex][0] + (f32)red);
                green = truncate_word(viewWeight * skyColors[skyColorIndex][1] + (f32)green);
                blue = truncate_word(viewWeight * skyColors[skyColorIndex][2] + (f32)blue);
            }
            red = truncate_word((f32)red / totalWeight);
            green = truncate_word((f32)green / totalWeight);
            blue = truncate_word((f32)blue / totalWeight);
            fogSetPendingColor(0xFF000000 | ((u32)red << 16) | ((u32)green << 8) | (u32)blue);
            fogSetRange(-420.0f, -1280.0f);
            for (skyColorIndex = 0; skyColorIndex < 5; skyColorIndex++) {
                skyColors[skyColorIndex][0] = (f32)red;
                skyColors[skyColorIndex][1] = (f32)green;
                skyColors[skyColorIndex][2] = (f32)blue;
            }
        }
        SHADE_VERTICES();
        if (scptTskUpdateActor(actor) == 0) {
            actor->drawMode = 1;
            actorDrawMotion(actor);
            actor->drawMode = 0;
        }
        if (scptTskConsumeActorTaskRequest(actor) == 2) {
            task->unk19[0] = 2;
        }
        break;
    case 2:
        scptTskUpdateActor(actor);
        if (scptTskConsumeActorTaskRequest(actor) == 1) {
            task->unk19[0] = 1;
        }
        break;
    case 255:
        if (actor->textureList != 0) {
            texListRelease(actor->textureList, 0);
            actor->textureList = 0;
            scptTskReleaseActor(actor);
            mapReleaseTaskRecordAndCollider(task);
        }
        break;
    }
}

/* [V] Unused word at 80348CEC after the final -1280.0f literal. */
#ifdef __MWERKS__
__declspec(section ".sdata2")
#endif
const f32 fldColorskyPoolTail = 0.0f;
