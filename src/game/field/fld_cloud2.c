#include "game/field/fld_cloud2.h"

extern fldCloud2CameraView lbl_80311970;
extern fldCloud2Work *lbl_80347450;
extern s32 lbl_803473A8;
extern u32 lbl_80346C34;
extern f32 lbl_80346788, lbl_8034678C, lbl_80347560;

void zeroBytes(void *, u32);
f32 fldCalcBlendWeight(s32, s32, f32, f32);
void mapReleaseTaskRecordAndCollider(UnkTask *);
s32 scptTskInit(UnkTask *);
s32 scptTskUpdateActor(fldCloud2Work *);
void scptTskReleaseActor(fldCloud2Work *);
void gfxPushClipZ(void);
void gfxPopClipZ(void);
void actorDrawStaticModel(fldCloud2Work *);
void modelOffsetUv(fldCloud2ModelView *, s32, s32, s32);
s32 texListRelease(texList *, s32);
s32 texLoadTexList(texList *);
f32 fn_80291888(f32);
void njClipZ(f32, f32);
void fn_8029CE6C(s32, s32, s32, s32, s32, s32);
/* [V] The original calls this runtime conversion after every division.
 * Explicit calls preserve its saturation/NaN behavior if all seven weights
 * underflow to zero. The four divisions are floating point, not integer. */
u32 __cvt_fp2unsigned(f64);

/* NON_MATCHING: fldCloud2 - pass 1: two attempts leave register/stack allocation and literal-pool ordering differences; all state and floating division/conversion paths reviewed. */
void fldCloud2(UnkTask *task)
{
    fldCloud2ColorBlend blendedColor;
    struct {
        u32 alpha, red, green, blue;
    } channels;
    f32 weight, normalizedChannel, accumulatedAlpha;
    f32 totalWeight, playerX, playerZ;
    f32 scrollDeltaX, scrollDeltaZ, wholeU, wholeV;
    f32 cloudY, absX, absZ;
    s32 nearView, uvScrollMode, sampleIndex;
    u32 rgb;
    fldCloud2Parameters *parameters;
    fldCloud2Work *cloud;
    texList *textures;
    fldCloud2ColorSample *sample;
    fldCloud2Vertex *vertex;

    cloud = task->unk24;
    parameters = &cloud->record->parameterBlock->parameters;
    if (lbl_80347450 != 0 &&
        (task->unk19[0] == 0xFF || lbl_803473A8 != 0)) {
        gfxPushClipZ();
        lbl_80346788 = lbl_80347560;
        lbl_8034678C = -1200.0f;
        njClipZ(lbl_80347560, -1200.0f);
        switch (task->unk19[0]) {
        case 0xFE:
            break;
        case 0:
            textures = cloud->textureList;
            if (textures != 0) {
                texLoadTexList(textures);
            }
            cloud->fogEnabled = 1;
            cloud->drawMode = 1;
            scptTskInit(task);
            lbl_80346C34 = 0xC4C8CD;
            cloud->positionX = lbl_80347450->positionX;
            cloud->positionZ = lbl_80347450->positionZ;
            cloud->drawMode |= 0x2000;
            cloudY = cloud->positionY;
            if (cloudY > -250.0f) {
                nearView = 0;
                if ((cloudY > 0.0f && lbl_80311970.positionY > cloudY - 10.0f) ||
                    (cloudY < 0.0f && lbl_80311970.positionY < 10.0f + cloudY)) {
                    nearView = 1;
                }
                task->unk20 = nearView ? -245.0f : -10000.0f;
            }
            task->unk19[0]++;
            break;
        case 1:
            totalWeight = 0.0f;
            playerX = lbl_80347450->positionX;
            playerZ = lbl_80347450->positionZ;
            if ((!(lbl_80311970.positionY < (f32)parameters->cameraYUpperThreshold) ||
                 !(lbl_80311970.positionY > (f32)parameters->cameraYLowerThreshold)) &&
                scptTskUpdateActor(cloud) == 0) {
                if (cloud->positionY > -250.0f) {
                    fn_8029CE6C(7, 0, 0, 7, 0, 1);
                    actorDrawStaticModel(cloud);
                    fn_8029CE6C(4, 0, 0, 7, 0, 1);
                }
                cloud->positionX = playerX + cloud->positionOffsetX;
                cloud->positionZ = playerZ;
                zeroBytes(&blendedColor, sizeof(blendedColor));
                for (sampleIndex = 0, sample = parameters->samples; sampleIndex < 7; sampleIndex++, sample++) {
                    weight = fldCalcBlendWeight((s32)sample->x, (s32)sample->z, playerX, playerZ);
                    totalWeight += weight;
                    accumulatedAlpha = sample->alpha * weight + blendedColor.alpha;
                    blendedColor.alpha = accumulatedAlpha;
                    blendedColor.red += sample->red * weight;
                    blendedColor.green += sample->green * weight;
                    blendedColor.blue += sample->blue * weight;
                }
                normalizedChannel = (f32)accumulatedAlpha / totalWeight;
                blendedColor.alpha = normalizedChannel;
                channels.alpha = __cvt_fp2unsigned(normalizedChannel);
                normalizedChannel = blendedColor.red / totalWeight;
                blendedColor.red = normalizedChannel;
                channels.red = __cvt_fp2unsigned(normalizedChannel);
                normalizedChannel = blendedColor.green / totalWeight;
                blendedColor.green = normalizedChannel;
                channels.green = __cvt_fp2unsigned(normalizedChannel);
                normalizedChannel = blendedColor.blue / totalWeight;
                blendedColor.blue = normalizedChannel;
                channels.blue = __cvt_fp2unsigned(normalizedChannel);
                rgb = (channels.blue << 8) | ((channels.red << 24) | (channels.green << 16));
                if (parameters->cameraYUpperThreshold > 100) {
                    lbl_80346C34 = channels.blue | ((channels.red << 16) | (channels.green << 8));
                }
                for (vertex = (*cloud->model->rootVertexChunks)->vertices;
                     (s32)vertex->x.bits != 0xFF; vertex++) {
                    absX = vertex->x.value;
                    if (absX < 0.0f) {
                        absX = -absX;
                    }
                    absZ = vertex->z;
                    if (absZ < 0.0f) {
                        absZ = -absZ;
                    }
                    if (absX + absZ > 2000.0f) {
                        vertex->color = rgb;
                    } else {
                        vertex->color = channels.alpha | rgb;
                    }
                }
                scrollDeltaX = cloud->scrollSpeedU + (playerX - lbl_80347450->previousPositionX);
                if (scrollDeltaX > 8400.0f) {
                    scrollDeltaX -= 16800.0f;
                } else if (scrollDeltaX < -8400.0f) {
                    scrollDeltaX += 16800.0f;
                }
                cloud->scrollRemainderU += scrollDeltaX;
                scrollDeltaZ = playerZ - lbl_80347450->previousPositionZ;
                if (scrollDeltaZ > 7200.0f) {
                    scrollDeltaZ -= 14400.0f;
                } else if (scrollDeltaZ < -7200.0f) {
                    scrollDeltaZ += 14400.0f;
                }
                cloud->scrollRemainderV -= scrollDeltaZ;
                wholeU = fn_80291888(cloud->scrollRemainderU);
                cloud->scrollRemainderU -= wholeU;
                wholeV = fn_80291888(cloud->scrollRemainderV);
                cloud->scrollRemainderV -= wholeV;
                if (wholeU != 0.0f && wholeV != 0.0f) {
                    uvScrollMode = 2;
                } else if (wholeU != 0.0f) {
                    uvScrollMode = 0;
                } else if (wholeV != 0.0f) {
                    uvScrollMode = 1;
                } else {
                    uvScrollMode = -1;
                }
                if (uvScrollMode != -1) {
                    modelOffsetUv(cloud->model, (s32)wholeU, (s32)wholeV, uvScrollMode);
                }
                if (cloud->positionY <= -250.0f) {
                    fn_8029CE6C(7, 0, 0, 7, 0, 1);
                    actorDrawStaticModel(cloud);
                    fn_8029CE6C(4, 0, 0, 7, 0, 1);
                }
                cloudY = cloud->positionY;
                if (cloudY > -250.0f) {
                    nearView = 0;
                    if ((cloudY > 0.0f && lbl_80311970.positionY > cloudY - 10.0f) ||
                        (cloudY < 0.0f && lbl_80311970.positionY < 10.0f + cloudY)) {
                        nearView = 1;
                    }
                    task->unk20 = nearView ? -245.0f : -10000.0f;
                }
            }
            break;
        case 0xFF:
            textures = cloud->textureList;
            if (textures != 0) {
                texListRelease(textures, 0);
            }
            scptTskReleaseActor(cloud);
            mapReleaseTaskRecordAndCollider(task);
            break;
        }
        gfxPopClipZ();
    }
}
