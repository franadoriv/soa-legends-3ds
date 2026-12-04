#include "game/field/fld_flycloud.h"
#include "game/memory.h"

extern fldEffectActorView *lbl_80347450;
extern s32 lbl_803473A8;
extern s32 rand(void);
extern f64 atan2(f64, f64);
extern f32 njCos(s32), njSin(s32), fn_80291A5C(f32);
extern s32 texLoadTexList(void *);
extern void texListRelease(void *, s32);
extern void mapReleaseTaskRecordAndCollider(UnkTask *);
extern s32 mapIsSkyTravelScene(void);
extern f32 fldCalcBlendWeight(s32, s32, f32, f32);
extern void fogSetColor(u32), fogSetRange(f32, f32);
extern u32 __cvt_fp2unsigned(f64);
extern s32 fldActorLoadRecordTextures(fldEffectActorView *), fldActorLoadTextures(fldEffectActorView *), fldEnvUpdateActorVisibility(fldEffectActorView *);
extern void modelClearTextureClamp(void *), texAnimBindingReleaseResources(fldUvAnimationBindingView *);
extern void texAnimBindingInitAtlas(fldUvAnimationBindingView *, void *, void *, void *);
extern void *animAllocFrameSequence(void);
extern void animInitFrameSequence(void *, fldAnimationKey *, s32, s32);
extern void animStepFrameSequence(void *), animFreeFrameSequence(void *);
extern void actorDrawSequenceFrame(fldEffectActorView *);
extern void modelUvSnapshotShiftU(void *, s16), modelUvSnapshotShiftV(void *, s16);
extern void GXInvalidateVtxCache(void);

/* NON_MATCHING: fldFlycloud - Particle setup register allocation, region branch layout and literal-pool references differ. */
void fldFlycloud(UnkTask *task)
{
    fldEffectActorView *emitterActor = task->unk24;
    fldFlycloudParameters *parameters = &emitterActor->record->parameters->particles;
    fldFlycloudParticleTaskWork *particleTask;
    fldFlycloudParticle *particle;
    f32 movementX, movementY, movementZ, spawnOffsetScale, randomOffsetX, randomOffsetZ, horizontalSpeed, directedMovementX, directedMovementZ, verticalRandomOffset;
    u32 emissionAngle;
    u16 playerRegionFlags;
    s32 vertexIndex;
    if (lbl_80347450 == 0) return;
    switch (task->unk19[0]) {
    case 0:
        texLoadTexList(emitterActor->textures); task->unk19[0]++;
        /* fallthrough */
    case 1:
        movementX = lbl_80347450->position.x - lbl_80347450->oldPosition.x;
        movementY = lbl_80347450->position.y - lbl_80347450->oldPosition.y;
        movementZ = lbl_80347450->position.z - lbl_80347450->oldPosition.z;
        if (lbl_803473A8 == 0 || emitterActor->particleCount >= parameters->maxParticles) return;
        playerRegionFlags = lbl_80347450->info->flags;
        if (parameters->region != 200) {
            if ((u8)(playerRegionFlags >> 8) == 0 || ((playerRegionFlags >> 8) & 127) != parameters->region) return;
            if (lbl_80347450->position.y < parameters->minHeight || lbl_80347450->position.y > parameters->maxHeight) return;
            if (movementX == 0.0f && movementZ == 0.0f) {
                movementX = njSin(lbl_80347450->angles[1]);
                movementZ = njCos(lbl_80347450->angles[1]);
            }
        } else {
            if ((u8)(playerRegionFlags >> 8) != 0 && ((playerRegionFlags >> 8) & 127) <= 7) return;
            if (fn_80291A5C(movementX * movementX + movementZ * movementZ) <= parameters->minMovementDistance) return;
        }
        if (!(0.000030517578125f * (f32)rand() > parameters->spawnSkipThreshold)) return;
        particleTask = (fldFlycloudParticleTaskWork *)taskCreateAfterParentWithWork(task, fldFlycloudParticleTask, sizeof(fldFlycloudParticle));
        if (particleTask == 0) return;
        emissionAngle = (u32)lbl_80347450->angles[1] - (u32)lbl_80347450->oldAngles[1];
        spawnOffsetScale = parameters->movementOffsetScale * (0.000030517578125f * (f32)rand());
        rand();
        randomOffsetX = (f32)((f64)(0.000030517578125f * (f32)rand()) - 0.5);
        randomOffsetZ = (f32)((f64)(0.000030517578125f * (f32)rand()) - 0.5);
        particle = &particleTask->work;
        particleTask->task.unk24 = particle; particle->texture = emitterActor->textures;
        verticalRandomOffset = 0.000030517578125f * (f32)rand() - 0.5f;
        particle->position.y = movementY * (f32)parameters->verticalMotionScale + (parameters->verticalSpread * verticalRandomOffset + lbl_80347450->position.y);
        if (particle->position.y > 130.0f) particle->position.y = 130.0f;
        particleTask->task.unk20 = -64.0f;
        particle->angles[0] = particle->angles[1] = particle->angles[2] = 0;
        particle->scale.x = parameters->scaleX; particle->scale.y = parameters->scaleY; particle->scale.z = 1.0f;
        particle->peakAlpha = parameters->peakAlpha; particle->fadeInFrames = parameters->fadeInFrames;
        particle->fadeOutStartFrame = parameters->fadeOutStartFrame; particle->lifetimeFrames = parameters->lifetimeFrames;
        particle->vertexData = particle->vertices; particle->colorData = particle->colors;
        particle->uvData = particle->uv; particle->count = 4;
        particle->vertexData[0].x = -1.0f; particle->vertexData[0].y = -1.0f;
        particle->vertexData[1].x = 1.0f; particle->vertexData[1].y = -1.0f;
        particle->vertexData[2].x = 1.0f; particle->vertexData[2].y = 1.0f;
        particle->vertexData[3].x = -1.0f; particle->vertexData[3].y = 1.0f;
        particle->uvData[0].u = 0; particle->uvData[0].v = 0;
        particle->uvData[1].u = 256; particle->uvData[1].v = 0;
        particle->uvData[2].u = 256; particle->uvData[2].v = 256;
        particle->uvData[3].u = 0; particle->uvData[3].v = 256;
        for (vertexIndex = 0; vertexIndex < 4; vertexIndex++) { particle->vertexData[vertexIndex].z = 0.0f; particle->colorData[vertexIndex] = 0x00FFFFFF; }
        emissionAngle *= (u32)parameters->turnAngleScale;
        emissionAngle += (u32)(s32)(10430.380859375f * (f32)atan2(movementZ, movementX));
        horizontalSpeed = fn_80291A5C(movementX * movementX + movementZ * movementZ);
        directedMovementX = horizontalSpeed * njCos((s32)emissionAngle);
        directedMovementZ = horizontalSpeed * njSin((s32)emissionAngle);
        particle->position.x = randomOffsetX * parameters->spread + (directedMovementX * spawnOffsetScale + lbl_80347450->position.x);
        particle->position.z = randomOffsetZ * parameters->spread + (directedMovementZ * spawnOffsetScale + lbl_80347450->position.z);
        particle->velocity.x = (-directedMovementX * parameters->driftSpeed) / horizontalSpeed; particle->velocity.y = 0.0f;
        particle->velocity.z = (-directedMovementZ * parameters->driftSpeed) / horizontalSpeed;
        emitterActor->particleCount = (s32)((u32)emitterActor->particleCount + 1U);
        particle->ownerCount = &emitterActor->particleCount;
        break;
    case 255:
        if (emitterActor->textures != 0) texListRelease(emitterActor->textures, 0);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}
