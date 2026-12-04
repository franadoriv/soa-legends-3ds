#include "game/field/fld_lightch.h"

extern fldLightchWork *lbl_80347450;
extern s32 lbl_803473A8;
void zeroBytes(void *, u32);
f32 fldCalcBlendWeight(s32, s32, f32, f32);
void lightSetAmbientParams(s32, f32, f32, f32);
void lightSetDirectionalParams(s32, f32, f32, f32, f32, f32, f32);
void mapReleaseTaskRecordAndCollider(UnkTask *);

/* NON_MATCHING: fldLightch - Weighted accumulator register/stack allocation and instruction scheduling remain different. */
void fldLightch(UnkTask *task)
{
    struct { f32 unused[2], ambientRed, ambientGreen, ambientBlue, directionalRed, directionalGreen, directionalBlue, directionX, directionY, directionZ; } blendedLight;
    f32 totalWeight, playerX, playerZ, weight;
    f32 directionXTotal, directionYTotal, directionZTotal;
    fldLightchSample *lightingSample;
    s32 sampleIndex;

    lightingSample = ((fldLightchWork *)task->unk24)->resource->parameters->samples;
    if (lbl_80347450 != 0 &&
        (task->unk19[0] == 0xFF || lbl_803473A8 != 0)) {
        switch (task->unk19[0]) {
        case 0:
            totalWeight = 0.0f;
            playerX = lbl_80347450->positionX;
            playerZ = lbl_80347450->positionZ;
            zeroBytes(&blendedLight, sizeof(blendedLight));
            for (sampleIndex = 0; sampleIndex < 7; sampleIndex++, lightingSample++) {
                weight = fldCalcBlendWeight((s32)lightingSample->sampleX, (s32)lightingSample->sampleZ, playerX, playerZ);
                totalWeight += weight;
                blendedLight.ambientRed += weight * lightingSample->ambientRed;
                blendedLight.ambientGreen += weight * lightingSample->ambientGreen;
                blendedLight.ambientBlue += weight * lightingSample->ambientBlue;
                blendedLight.directionalRed += weight * lightingSample->directionalRed;
                blendedLight.directionalGreen += weight * lightingSample->directionalGreen;
                blendedLight.directionalBlue += weight * lightingSample->directionalBlue;
                directionXTotal = weight * lightingSample->directionX + blendedLight.directionX; blendedLight.directionX = directionXTotal;
                directionYTotal = weight * lightingSample->directionY + blendedLight.directionY; blendedLight.directionY = directionYTotal;
                directionZTotal = weight * lightingSample->directionZ + blendedLight.directionZ; blendedLight.directionZ = directionZTotal;
            }
            blendedLight.ambientRed /= totalWeight;
            blendedLight.ambientBlue /= totalWeight;
            blendedLight.directionalRed /= totalWeight;
            blendedLight.ambientGreen /= totalWeight;
            blendedLight.directionalBlue /= totalWeight;
            blendedLight.directionalGreen /= totalWeight;
            blendedLight.directionX = directionXTotal / totalWeight;
            blendedLight.directionY = directionYTotal / totalWeight;
            blendedLight.directionZ = directionZTotal / totalWeight;
            lightSetAmbientParams(0x7FFFFFFF, blendedLight.ambientRed, blendedLight.ambientGreen, blendedLight.ambientBlue);
            lightSetDirectionalParams(0x7FFFFFFF, blendedLight.directionX, blendedLight.directionY, blendedLight.directionZ, blendedLight.directionalRed, blendedLight.directionalGreen, blendedLight.directionalBlue);
            break;
        case 1:
            break;
        case 0xFF:
            mapReleaseTaskRecordAndCollider(task);
            break;
        }
    }
}
