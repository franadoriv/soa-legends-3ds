#include "game/effect/eff_spark_particle_trail.h"
#include "game/model/model_effects_and_appends.h"
#include "game/effect/eff_support.h"
#include "game/effect/eff_helpers.h"
#include "game/script/scpt_actor_movement.h"
#include "game/model/object_resource_helpers.h"
#include "game/memory.h"

typedef effSparkParticleTrailWork Work;
typedef effSparkParticleTrailGroup Group;
typedef effSparkParticleTrailParameters Parameters;
typedef effSparkParticleTrailPoint Particle;
typedef effParticleDrawVector Vec;

extern Vec lbl_802B10D8, lbl_802B10E4;
extern EffectArea lbl_80311AC0;
__declspec(section ".sdata2") extern const f32 lbl_80348DE0, lbl_80348DE4, lbl_80348DF0;
__declspec(section ".sdata2") extern const f32 lbl_80348E10, lbl_80348E14, lbl_80348E18, lbl_80348E1C;
__declspec(section ".sdata2") extern const f32 lbl_80348E28, lbl_80348E2C, lbl_80348E30, lbl_80348E34;
__declspec(section ".sdata2") extern const f64 lbl_80348E20;
extern s32 rand(void);
extern f64 pow(f64, f64), __fabs(f64);
extern f32 fn_80291A5C(f32);
extern void njUnitMatrix(EffectMatrix *);
extern void njRotateXYZ(EffectMatrix *, s32, s32, s32);
extern void njCalcPoint(EffectMatrix *, const Vec *, Vec *);

/* ORIGINAL_BUG: effSparkParticleTrailTask - area 500-599 skips ground (f26) before positive-count stores; the blend helper can read the unwritten blendAlpha byte, and zero visible points divides by zero. */
/* NON_MATCHING: effSparkParticleTrailTask - structured particle loops and typed copies change register allocation, stack layout and loop unrolling; all state paths reviewed against the original. */
void effSparkParticleTrailTask(EffectTask *task)
{
    EffectMatrix matrix;
    GfxDrawState render;
    Vec velocity = lbl_802B10D8;
    Vec displacement = lbl_802B10E4;
    u8 blendAlpha;
    Work *work = (Work *)task->work;
    Work *parent;
    Parameters *parameters = work->config->parameters;
    Group *group = work->groups;
    Particle *particle, *pointHistories, *drawPoints, *historyCursor;
    u32 *textureFrames;
    s32 textureFrameCount;
    s32 groupIndex, pointIndex, visiblePointCount, finishedGroupCount = 0, angleX, angleZ;
    s32 lifetime, fade, frame, end;
    u32 spread;
    f32 ground, motionSpeed, spreadAngle, randomScale, scaleYPower, factor, bounce;
    void *pointAllocation, *groupAllocation;

    if (task->parent->flags & 0x40) {
        task->state = 0xFF;
    } else {
        parent = (Work *)task->parent->work;
        textureFrameCount = effCountTextureFrameEntries((effWork *)parent, 0x31);
        work->textureFrameCount = textureFrameCount;
        textureFrames = effGetParameterWord((effWork *)parent, 0x31);
        work->sprite = parent->config->parameters->useModel == 0 || parent->model == 0;
    }
    if (task->flags & 0x20) task->state = 0xFF;

    switch (task->state) {
    case 0:
        task->priority = 0xFB;
        if (parameters->speed == lbl_80348DF0) {
            task->state = 2;
            return;
        }
        if (parameters->enableCustomColor != 0 && (u32)parent->config->parameters->wordCount >= 0xB1U)
            work->colored = 1;
        else
            work->colored = 0;
        work->texture = parent->texture;
        motionSpeed = parameters->motionSpeed;
        if (mldFindMotionWithAppends((mldAppendWorkView *)work, 0) != 0)
            actorRestartMotionById(0, (scptMoveActor *)work, motionSpeed);
        if (mldFindMotionWithAppends((mldAppendWorkView *)work, 1) != 0)
            actorSetSecondaryMotionById(1, (scptMoveActor *)work);
        work->flags |= 0x1000;
        work->drawFlags = parameters->unk50 == 1 ? 0 : 3;
        work->position = parent->position;
        work->rotation = parent->rotation;
        drawPoints = memCallocField(1, work->trailPointCount * 0x34U);
        particle = memCallocField(1, (u32)work->groupCount * work->trailPointCount * 0x34U);
        work->drawPoints = drawPoints;
        work->storage.particles = particle;
        work->opacity = 0xFF;
        if (!(lbl_80311AC0.sceneId >= 500 && lbl_80311AC0.sceneId < 600)) {
            displacement = work->position;
            work->groundId = snapPositionToGround((scptMoveVector *)&displacement);
            ground = displacement.y;
        }
        spread = 100;
        if (parameters->spreadReductionPercent <= 100) spread = parameters->spreadReductionPercent;
        spreadAngle = lbl_80348E10 * (f32)(100U - spread);
        for (groupIndex = 0; groupIndex < work->groupCount; groupIndex++, group++) {
            group->inactive = 0;
            group->pointCount = work->trailPointCount;
            group->lifetimeFrames = (s16)parameters->lifetimeFrames +
                (s16)(s32)((f32)(s16)parameters->lifetimeVariationFrames * (lbl_80348E14 * (f32)rand()));
            group->fadeFrames = (s16)parameters->fadeFrames;
            if (group->lifetimeFrames < 0) group->lifetimeFrames = 0;
            lifetime = group->lifetimeFrames;
            if (group->fadeFrames > lifetime) group->fadeFrames = lifetime - 1;
            if (group->fadeFrames < 0) group->fadeFrames = 0;
            group->age = 0;
            group->alpha = 0xFF;
            angleX = (s32)(lbl_80348E18 * (spreadAngle * (lbl_80348E14 * (f32)rand())));
            angleZ = (s32)(lbl_80348E18 * (lbl_80348E1C * (lbl_80348E14 * (f32)rand())));
            velocity.y = lbl_80348DF0;
            velocity.x = lbl_80348DF0;
            velocity.z = parameters->speedVariation * (lbl_80348E14 * (f32)rand()) + parameters->speed;
            njUnitMatrix(&matrix);
            njRotateXYZ(&matrix, work->rotation.x, work->rotation.y, work->rotation.z);
            njRotateXYZ(&matrix, angleX, 0, angleZ);
            njCalcPoint(&matrix, &velocity, &group->velocity);
            if (parameters->scaleVelocity != 0) {
                group->velocity.x *= parameters->velocityScaleX;
                group->velocity.y *= parameters->velocityScaleY;
                group->velocity.z *= parameters->velocityScaleZ;
            }
            group->gravityVelocity = lbl_80348DF0;
            for (pointIndex = 0; pointIndex < work->trailPointCount; pointIndex++, particle++) {
                if (parameters->randomScaleEndpoint <= lbl_80348DF0) randomScale = lbl_80348DF0;
                else randomScale = parameters->randomScaleEndpoint - lbl_80348DE0;
                randomScale *= lbl_80348E14 * (f32)rand();
                if (pointIndex == 0) {
                    particle->rotation = parameters->initialRotation;
                    if (parameters->randomizeRotation != 0) {
                        particle->rotation.x = (s32)(lbl_80348E18 * (lbl_80348E1C * (lbl_80348E14 * (f32)rand())));
                        particle->rotation.y = (s32)(lbl_80348E18 * (lbl_80348E1C * (lbl_80348E14 * (f32)rand())));
                        particle->rotation.z = (s32)(lbl_80348E18 * (lbl_80348E1C * (lbl_80348E14 * (f32)rand())));
                    }
                    particle->motionFrame = work->motionFrame;
                    factor = lbl_80348DE0 + randomScale;
                    particle->scale.x = parent->scale.x * factor;
                    particle->scale.y = parent->scale.y * factor;
                    particle->scale.z = parent->scale.z * factor;
                    if (particle->scale.x < lbl_80348DF0) particle->scale.x = lbl_80348DF0;
                    if (particle->scale.y < lbl_80348DF0) particle->scale.y = lbl_80348DF0;
                    if (particle->scale.z < lbl_80348DF0) particle->scale.z = lbl_80348DF0;
                    particle->textureFrameTimer = (s32)((u32)effGetTextureFrameDuration(textureFrames, 0, textureFrameCount) + 1U);
                    particle->textureFrameIndex = 0;
                }
                if (work->config->parameters->useModel == 0 || work->model == 0) {
                    scaleYPower = (f32)pow(particle->scale.y, lbl_80348E20);
                    group->radius = fn_80291A5C((f32)pow(particle->scale.x, lbl_80348E20) + scaleYPower);
                    group->groundHeight = lbl_80348E28 * group->radius + ground;
                } else {
                    group->radius = effCalcScaledModelRadius(7, mldGetChunkPayload(work->model), (effVectorView *)&particle->scale);
                    group->groundHeight = ground + group->radius;
                }
            }
        }
        if (work->colored != 0) {
            work->red = parameters->red;
            work->green = parameters->green;
            work->blue = parameters->blue;
            if (work->red == 0 && work->green == 0 && work->blue == 0) {
                work->blue = 0xFF;
                work->green = 0xFF;
                work->red = 0xFF;
            }
            work->color.x = effColorByteToSignedFloat(work->red);
            work->color.y = effColorByteToSignedFloat(work->green);
            work->color.z = effColorByteToSignedFloat(work->blue);
        }
        parent->childCount++;
        task->state = 1;
        if (work->config->parameters->wordCount > 3) spread = work->config->parameters->sortDepthMode;
        else spread = 0;
        task->sortDepth = spread == 0 ? lbl_80348E2C : lbl_80348E30;
        return;

    case 1:
        drawPoints = work->drawPoints;
        pointHistories = work->storage.particles;
        group = work->groups;
        if (parameters->attachmentMode <= -1) {
            work->position = parent->position;
            work->rotation = parent->rotation;
        }
        if (work->config->parameters->useModel == 0 || work->model == 0) {
            drawStateInitDefault(&render);
            render.fogEnabled = work->renderMode;
            setBlendModeFactors((effBlendFactors *)&render, parameters->blendMode, &blendAlpha);
            work->renderState = &render;
            drawStatePush(&render);
        }
        for (groupIndex = 0; groupIndex < work->groupCount; groupIndex++, group++) {
            visiblePointCount = 0;
            particle = pointHistories + groupIndex * work->trailPointCount;
            if (group->inactive == 0) {
                frame = group->age;
                if (frame >= group->lifetimeFrames) {
                    group->pointCount = (s32)((u32)group->pointCount - 1U);
                    if (group->pointCount <= 0) {
                        group->inactive = 1;
                    } else {
                        historyCursor = particle;
                        group->age = (s32)((u32)group->age + 1U);
                        end = group->pointCount;
                        for (pointIndex = 0; pointIndex < end; historyCursor++) {
                            visiblePointCount++;
                            if (historyCursor->position.x == lbl_80348DF0 && historyCursor->position.y == lbl_80348DF0 && historyCursor->position.z == lbl_80348DF0)
                                pointIndex = end;
                            else pointIndex++;
                        }
                        factor = (f32)((s32)work->opacity / visiblePointCount);
                        for (pointIndex = 0; pointIndex < visiblePointCount; pointIndex++) {
                            drawPoints[pointIndex].position.x = particle[pointIndex].position.x + work->position.x;
                            drawPoints[pointIndex].position.y = particle[pointIndex].position.y + work->position.y;
                            drawPoints[pointIndex].position.z = particle[pointIndex].position.z + work->position.z;
                            drawPoints[pointIndex].alpha = (u8)(s32)(factor * (f32)(visiblePointCount - pointIndex));
                        }
                    }
                } else {
                    group->age = (s32)((u32)frame + 1U);
                    for (pointIndex = group->pointCount - 1; pointIndex >= 1; pointIndex--)
                        particle[pointIndex] = particle[pointIndex - 1];
                    factor = calcPowerEaseFactor(group->age, (s32)((u32)group->lifetimeFrames + work->trailPointCount - 1U), 0x20101, lbl_80348DF0);
                    displacement.x = group->velocity.x * factor;
                    displacement.y = group->velocity.y * factor;
                    displacement.z = group->velocity.z * factor;
                    displacement.y = group->gravityVelocity * factor + displacement.y;
                    if (!(lbl_80311AC0.sceneId >= 500 && lbl_80311AC0.sceneId < 600) && work->groundId != -1) {
                        if (work->position.y + (displacement.y + particle->position.y) < group->groundHeight && parameters->ignoreGround == 0) {
                            bounce = (f32)((f64)((work->position.y + particle->position.y) - group->groundHeight) / __fabs(displacement.y));
                            displacement.x *= bounce;
                            displacement.y *= bounce;
                            displacement.z *= bounce;
                            group->velocity.y *= lbl_80348E34;
                            group->gravityVelocity *= lbl_80348E34;
                        }
                    }
                    group->gravityVelocity -= parameters->gravityAcceleration;
                    particle->position.x += displacement.x;
                    particle->position.y += displacement.y;
                    particle->position.z += displacement.z;
                    particle->rotation.x = (s32)((u32)particle->rotation.x + (u32)parameters->rotationStep.x);
                    particle->rotation.y = (s32)((u32)particle->rotation.y + (u32)parameters->rotationStep.y);
                    particle->rotation.z = (s32)((u32)particle->rotation.z + (u32)parameters->rotationStep.z);
                    end = group->pointCount;
                    for (pointIndex = 0; pointIndex < end;) {
                        historyCursor = particle + pointIndex;
                        visiblePointCount++;
                        if (historyCursor->position.x == lbl_80348DF0 && historyCursor->position.y == lbl_80348DF0 && historyCursor->position.z == lbl_80348DF0)
                            pointIndex = end;
                        else pointIndex++;
                    }
                    factor = (f32)((s32)work->opacity / visiblePointCount);
                    for (pointIndex = 0; pointIndex < visiblePointCount; pointIndex++) {
                        drawPoints[pointIndex].position.x = particle[pointIndex].position.x + work->position.x;
                        drawPoints[pointIndex].position.y = particle[pointIndex].position.y + work->position.y;
                        drawPoints[pointIndex].position.z = particle[pointIndex].position.z + work->position.z;
                        drawPoints[pointIndex].alpha = (u8)(s32)(factor * (f32)(visiblePointCount - pointIndex));
                    }
                }
                if (group->inactive == 0) {
                    if (textureFrameCount != 0) {
                        if (particle->textureFrameTimer == 0 && particle->textureFrameIndex < textureFrameCount) {
                            particle->textureFrameIndex = (s32)((u32)particle->textureFrameIndex + 1U);
                            if (particle->textureFrameIndex == textureFrameCount && parameters->loopTexture != 0) particle->textureFrameIndex = 0;
                            if (particle->textureFrameIndex < textureFrameCount)
                                particle->textureFrameTimer = (s32)((u32)effGetTextureFrameDuration(textureFrames, particle->textureFrameIndex, textureFrameCount) - 1U);
                        } else if (particle->textureFrameIndex != textureFrameCount) {
                            particle->textureFrameTimer = (s32)((u32)particle->textureFrameTimer - 1U);
                        }
                        if (particle->textureFrameIndex == textureFrameCount && particle->textureFrameIndex > 0)
                            particle->textureFrameIndex = textureFrameCount - 1;
                    } else particle->textureFrameIndex = 0;
                    for (pointIndex = 0; pointIndex < visiblePointCount; pointIndex++, particle++) {
                        drawPoints[pointIndex].textureFrameIndex = particle->textureFrameIndex;
                        drawPoints[pointIndex].motionFrame = particle->motionFrame;
                        drawPoints[pointIndex].rotation = particle->rotation;
                        drawPoints[pointIndex].scale = particle->scale;
                        if (parent->script != 0) frame = parent->script->hidden;
                        else frame = 1;
                        if (frame == 0) {
                            work->radius = group->radius;
                            work->alphaOffset = effColorByteToSignedFloat(group->alpha);
                            effDrawParticleAndAdvanceMotion((effParticleDrawWork *)work, (effParticleDrawWork *)parent, (effParticleDrawRecord *)&drawPoints[pointIndex]);
                        }
                    }
                }
                frame = group->age;
                fade = group->fadeFrames;
                end = (s32)((u32)group->lifetimeFrames + work->trailPointCount - 1U);
                if ((s32)((u32)frame + (u32)fade) >= end)
                    group->alpha = (u8)(s32)((lbl_80348DE4 / (f32)(s32)((u32)fade + 1U)) * (f32)(s32)((u32)end - (u32)frame));
            } else finishedGroupCount++;
            if (finishedGroupCount >= work->groupCount) task->state = 2;
        }
        if (work->config->parameters->useModel == 0 || work->model == 0) drawStatePop(0);
        return;

    case 2:
        parent->childCount--;
        if (parent->childCount == 0xFFFF) parent->childCount = 0;
        taskPoolReleaseSlot((effTaskPool *)parent->storage.pool, work->poolIndex);
        /* fallthrough */
    case 0xFF:
        drawPoints = work->drawPoints;
        pointAllocation = work->storage.particles;
        groupAllocation = work->groups;
        if (drawPoints != 0) memFreeField(drawPoints);
        if (groupAllocation != 0) {
            memFreeField(groupAllocation);
            if (pointAllocation != 0) memFreeField(pointAllocation);
        }
        work->drawPoints = 0;
        work->storage.particles = 0;
        work->groups = 0;
        work->renderState = 0;
        effClearTaskCallback((effTaskView *)task);
        break;
    }
}
