#include "game/effect/eff_particle_tasks.h"
#include "game/effect/eff_screen_edges.h"
#pragma dont_inline on

extern EffectTransformDefaults lbl_802B0FD0;
extern EffectVec lbl_802B0FDC, lbl_802B0FE8, lbl_802B0FF4, lbl_802B1018, lbl_802B103C, lbl_802B10C0;
extern char lbl_802B10FC[];
extern EffectVec lbl_803119E0;
extern EffectArea lbl_80311AC0;
extern s32 lbl_80311AD4[], lbl_80347530;
extern f32 lbl_80348DE0, lbl_80348DE4, lbl_80348DE8, lbl_80348DEC, lbl_80348DF0, lbl_80348DF8;
extern f64 lbl_80348E00, lbl_80348E08;
extern f32 lbl_80348E10, lbl_80348E14, lbl_80348E18, lbl_80348E1C;
extern f32 lbl_80348E2C, lbl_80348E30, lbl_80348E34, lbl_80348E38, lbl_80348E3C;
extern void *memCallocField(s32, u32);
extern void memFreeField(void *);
extern s32 rand(void);
extern f64 ceil(f64), fabs(f64), __fabs(f64);
extern EffectTask *effCreateParticleTask(EffectTask *, void (*)(EffectTask *), u16, EffectConfig *);
extern EffectTask *effFindReusableTask(EffectPool *, s32);
extern void taskRunList(EffectTask *), effClearTaskCallback(EffectTask *), effDestroyTaskPool(EffectPool *, s32), taskPoolReleaseSlot(EffectPool *, s32);
extern s16 taskPoolInsertFirstFree(EffectPool *, EffectTask *, s32);
extern EffectPool *effAllocTaskPool(s32);
extern void setBlendModeFactors(EffectRenderState *, u32, u8 *);
extern void *effCreateUvSnapshot(void *);
extern EffectWork *motionSetSecondaryByIndex(EffectWork *, s32);
extern EffectWork *motionSetByIndex(EffectWork *, s32, f32);
extern s32 fldScrollEffectModelUV(void *, s32, s32, s32);
extern void effDrawModelAndAdvanceMotion(EffectWork *, u16, u32);
/* [V] All eight ADED0 and nine ADF98 callers discard R3; these wrappers
 * and their nested calls need no C result. DCA8's incidental R3 is work
 * when script==0, otherwise the full new ID before the state-3 store. */
extern void effSetControllerTransform(EffectWork *, EffectParameterWord *);
extern f32 effCalcScaledModelRadius(s32, void *, void *);
extern void attachWorkToTargetNode(EffectWork *);
extern void updateWorkWorldTransform(EffectWork *);
extern f32 calcPowerEaseFactor(s32, s32, s32, f32);
extern s32 effGetTextureFrameDuration(u32 *, s32, s32);
extern u16 effGetTextureFrameId(u32 *, s32, s32);
extern void vecExtendFromOrigin(void *, const void *, f32);
extern void calcCirclePointXZ(void *, const void *, s32, f32), vecRotateXZAroundPoint(void *, const void *, s32);
extern void effMatrixToAnglesYXZ(EffectMatrix *, void *), effMatrixToAnglesZYX(EffectMatrix *, void *), effCopyCameraAnglesMasked(void *, void *, u8);
extern u32 *effGetParameterWord(EffectWork *, u32);
extern s32 effCountTextureFrameEntries(EffectWork *, u32);
extern EffectTexture *eff_getTexture(EffectWork *);
extern void effDrawScreenPolygon(EffectQuad *, s32, u16, s32, f32);
extern void spriteDrawBillboard(EffectBillboard *, void *, s32, void *, u16, s32);
extern void effSparkParticleTrailTask(EffectTask *), fldEnvUpdateActorVisibility(EffectWork *), mapReleaseTaskRecordAndCollider(EffectTask *);
extern s32 scptTskInit(EffectTask *), scptTskUpdateActor(EffectWork *);
extern void scptTskSetActorCallback(EffectWork *, s32, EffectCallback), scptTskReleaseActor(EffectWork *);
extern EffectWork *scptTskGetControlledActor(EffectWork *);
extern void actorMatrixToAnglesXYZ(EffectMatrix *, void *), actorSetSecondaryMotionById(s32, EffectWork *), actorRestartMotionById(s32, EffectWork *, f32);
extern s8 snapPositionToGround(EffectVec *);
extern s32 mldFindMotionWithAppends(EffectWork *, s32);
extern void *mldGetChunkPayload(void *);
extern void drawStateInitDefault(EffectRenderState *), drawStatePush(EffectRenderState *), drawStatePop(s32);
extern void drawSubmitLineStreams(EffectGeometry *, s32, s32, s32), debugPrintf(const char *, ...);
extern void actorDrawTextureRange(EffectWork *, u16, u32), modelClearTextureClamp(void *), modelRestoreUvAndFreeSnapshot(void *);
extern void motionSampleTransformAtFrame(EffectMotion *, EffectVec *, EffectAngles *, EffectVec *, f32);
extern void vecDirectionToPitchYaw(void *, void *), texListRelease(EffectTexture *, s32), texLoadTexList(EffectTexture *);
extern f32 njCos(s32), njSin(s32);
extern void njCalcPoint(EffectMatrix *, const void *, void *), njProjectScreen(EffectMatrix *, const void *, void *);
extern void njRotateXYZ(EffectMatrix *, s32, s32, s32), njRotateZXY(EffectMatrix *, s32, s32, s32);
extern void njSetMatrix(EffectMatrix *, const EffectMatrix *);
extern void njTranslate(EffectMatrix *, f32, f32, f32), njUnitMatrix(EffectMatrix *);
extern void fn_80296E4C(u32), fn_80296EEC(s32, s32, s32), fn_80298FE4(s32), fn_80299040(EffectTexture *);

/* Interpret a PowerPC word without an out-of-range unsigned-to-signed cast. */
static s32 EffectSignedWord(u32 value) {
    if (value <= 0x7fffffffU) return (s32)value;
    return -1 - (s32)~value;
}

static s32 EffectAddWord(u32 left, u32 right) {
    return EffectSignedWord(left + right);
}

static s32 EffectSubWord(u32 left, u32 right) {
    return EffectSignedWord(left - right);
}

static s32 EffectMultiplyWord(u32 left, u32 right) {
    return EffectSignedWord(left * right);
}

/* extsh, including after a word conversion or a wrapping halfword store. */
static s16 EffectSignedHalf(u32 value) {
    s32 low = (s32)(value & 0xffffU);
    if (low >= 0x8000) low -= 0x10000;
    return (s16)low;
}

/* NON_MATCHING: effSparkTrailTask - pass 1: structured trail loops and typed allocations change register/stack layout. */
void effSparkTrailTask(EffectTask *task) {
    EffectVec displacement = lbl_802B10C0;
    EffectVec velocity;
    EffectMatrix matrix, localMatrix;
    EffectRenderState render;
    EffectWork *work = task->work;
    EffectTask *parentTask = task->parent;
    EffectWork *parent;
    EffectParameters *parameters = work->config->parameters;
    EffectTrail *trails = work->effectData;
    EffectTrail *trail;
    EffectTrailPoint *points;
    EffectDraw *draw;
    EffectGeometry *geometry;
    EffectVec *positions;
    EffectColor *colors;
    s32 i, j, visible, finished = 0, angleX, angleZ;
    u32 alpha, mode;
    f32 speed, spread, factor, ground, bounce;

    /* The parent is not read after the forced-FF branch. */
    if (parentTask->flags & 0x40) task->state = 0xFF;
    else parent = parentTask->work;
    if (task->flags & 0x20) task->state = 0xFF;
    switch (task->state) {
    case 0:
        task->priority = 0xFB;
        draw = memCallocField(1, (work->unk234 + 1) * 0x14 + 0x20);
        draw->geometry = (EffectGeometry *)(draw + 1);
        draw->geometry->positions = (EffectVec *)(draw->geometry + 1);
        draw->geometry->colors = (EffectColor *)(draw->geometry->positions + work->unk234 + 1);
        draw->geometry->uv = draw->geometry->colors + (work->unk234 + 1) * 2;
        mode = parameters->unk7C.u;
        work->unk21C = mode == 2 || mode == 3 ? 255 : 128;
        work->unk25C = draw;
        alpha = 100;
        if (parameters->unk6C.u <= 100) alpha = parameters->unk6C.u;
        trails->spreadFactor = lbl_80348E10 * (f32)(100 - alpha);
        trails->red = parameters->unk60.u;
        trails->green = parameters->unk64.u;
        trails->blue = parameters->unk68.u;
        factor = lbl_80348DE0 / (f32)work->unk234;
        trails->redStep = (f32)(u8)parameters->unk60.u * factor;
        trails->greenStep = (f32)(u8)parameters->unk64.u * factor;
        trails->blueStep = (f32)(u8)parameters->unk68.u * factor;
        draw->primitiveFlags = 0x62;
        task->state = 6;
        task->sortDepth = (parameters->wordCount.s > 3 ? parameters->unk10.u : 0) == 0 ? lbl_80348E2C : lbl_80348E30;
        return;
    case 6:
        work->worldPositionX = parent->worldPositionX; work->worldPositionY = parent->worldPositionY; work->worldPositionZ = parent->worldPositionZ;
        work->worldRotationX = parent->worldRotationX; work->worldRotationY = parent->worldRotationY; work->worldRotationZ = parent->worldRotationZ;
        njUnitMatrix(&matrix);
        njRotateXYZ(&matrix, work->worldRotationX, work->worldRotationY, work->worldRotationZ);
        if (!(lbl_80311AC0.sceneId >= 500 && lbl_80311AC0.sceneId < 600)) {
            displacement.x = work->worldPositionX; displacement.y = work->worldPositionY; displacement.z = work->worldPositionZ;
            work->groundId = snapPositionToGround(&displacement); work->unk258 = displacement.y;
        }
        velocity.x = velocity.y = lbl_80348DF0;
        speed = parameters->unk4C.f; spread = parameters->unk50.f;
        points = memCallocField(1, ((u32)work->unk234 + 1U) * (u32)work->unk206 * 0x14U);
        for (i = 0, trail = trails; i < work->unk206; i++, trail++) {
            trail->points = points; trail->finished = 0; trail->pointCount = work->unk234;
            points += work->unk234 + 1;
            trail->lifetime = (s16)(parameters->unk58.u) + (s16)((s32)(((f32)(s16)(parameters->unk5C.u) * (lbl_80348E14 * (f32)rand()))));
            if (trail->lifetime < 0) trail->lifetime = 0;
            trail->age = 0;
            angleX = (s32)((lbl_80348E18 * (trails->spreadFactor * (lbl_80348E14 * (f32)rand()))));
            angleZ = (s32)((lbl_80348E18 * (lbl_80348E1C * (lbl_80348E14 * (f32)rand()))));
            velocity.z = spread * (lbl_80348E14 * (f32)rand()) + speed;
            njSetMatrix(&localMatrix, &matrix);
            njRotateXYZ(&localMatrix, angleX, 0, angleZ);
            njCalcPoint(&localMatrix, &velocity, &trail->velocityX);
            trail->gravityVelocity = lbl_80348DF0;
        }
        parent->childCount++;
        task->state = 1;
        /* fallthrough */
    case 1:
        drawStateInitDefault(&render); render.renderMode = work->renderMode;
        switch ((s32)parameters->unk7C.u) {
            case 0: render.blendSource = 10; render.blendDestination = 10; break;
            case 1: render.blendSource = 8; render.blendDestination = 6; break;
            case 2: render.blendSource = 8; render.blendDestination = 6; break;
            case 3: render.blendSource = 11; render.blendDestination = 7; break;
            default: render.blendSource = 10; render.blendDestination = 10; break;
        }
        drawStatePush(&render); draw = work->unk25C;
        if (parameters->unk44.s <= -1) {
            work->worldPositionX = parent->worldPositionX; work->worldPositionY = parent->worldPositionY; work->worldPositionZ = parent->worldPositionZ;
            work->worldRotationX = parent->worldRotationX; work->worldRotationY = parent->worldRotationY; work->worldRotationZ = parent->worldRotationZ;
        }
        for (i = 0, trail = trails; i < work->unk206; i++, trail++) {
            visible = 0; points = trail->points;
            if (trail->finished == 0) {
                if (trail->age >= trail->lifetime) {
                    trail->pointCount = (s32)((u32)(trail->pointCount) - (u32)(1U));
                    if (trail->pointCount <= 1) trail->finished = 1;
                    else {
                        for (j = 0; j < trail->pointCount; ) {
                            visible++;
                            if (points[j].x == lbl_80348DF0 && points[j].y == lbl_80348DF0 && points[j].z == lbl_80348DF0) j = trail->pointCount;
                            else j++;
                        }
                        if (visible > 1) {
                            geometry = draw->geometry; positions = geometry->positions; colors = geometry->colors;
                            for (j = 0; j < visible; j++) {
                                positions[j].x = points[j].x + work->worldPositionX;
                                positions[j].y = points[j].y + work->worldPositionY;
                                positions[j].z = points[j].z + work->worldPositionZ;
                                if (j == visible - 1) {
                                    if (parameters->unk7C.u == 2 || parameters->unk7C.u == 1) {
                                        colors[j].r = (u8)(s32)((trails->redStep * (f32)trail->pointCount));
                                        colors[j].g = (u8)(s32)((trails->greenStep * (f32)trail->pointCount));
                                        colors[j].b = (u8)(s32)((trails->blueStep * (f32)trail->pointCount));
                                    } else { colors[j].a = 0; colors[j].r = 0; colors[j].g = 0; colors[j].b = 0; }
                                    colors[j].a = 0;
                                } else {
                                    colors[j].a = work->unk21C;
                                    colors[j].r = (u8)(s32)((trails->redStep * (f32)trail->pointCount));
                                    colors[j].g = (u8)(s32)((trails->greenStep * (f32)trail->pointCount));
                                    colors[j].b = (u8)(s32)((trails->blueStep * (f32)trail->pointCount));
                                }
                            }
                        }
                    }
                } else {
                    trail->age = (s32)((u32)(trail->age) + (u32)(1U));
                    for (j = (s32)((u32)(trail->pointCount) - (u32)(1U)); j >= 1; j--) {
                        points[j].x = points[j-1].x; points[j].y = points[j-1].y; points[j].z = points[j-1].z;
                    }
                    factor = calcPowerEaseFactor(trail->age, trail->lifetime, 0x30101, lbl_80348DF0);
                    displacement.x = trail->velocityX * factor;
                    displacement.y = trail->velocityY * factor;
                    displacement.z = trail->velocityZ * factor;
                    displacement.y = trail->gravityVelocity * factor + displacement.y;
                    if (!(lbl_80311AC0.sceneId >= 500 && lbl_80311AC0.sceneId < 600) && work->groundId != -1) {
                        ground = work->unk258;
                        if (work->worldPositionY + (displacement.y + points->y) < ground && parameters->unk80.u == 0) {
                            bounce = (f32)((f64)((points->y + work->worldPositionY) - ground) / __fabs(displacement.y));
                            displacement.x *= bounce; displacement.y *= bounce; displacement.z *= bounce;
                            trail->velocityY *= lbl_80348E34; trail->gravityVelocity *= lbl_80348E34;
                        }
                    }
                    trail->gravityVelocity -= parameters->unk70.f;
                    points->x += displacement.x; points->y += displacement.y; points->z += displacement.z;
                    for (j = 0; j < trail->pointCount; ) {
                        visible++;
                        if (points[j].x != lbl_80348DF0 || points[j].y != lbl_80348DF0 || points[j].z != lbl_80348DF0) j++;
                        else j = trail->pointCount;
                    }
                    if (visible > 1) {
                        geometry = draw->geometry; positions = geometry->positions; colors = geometry->colors;
                        for (j = 0; j < visible; j++) {
                            positions[j].x = points[j].x + work->worldPositionX;
                            positions[j].y = points[j].y + work->worldPositionY;
                            positions[j].z = points[j].z + work->worldPositionZ;
                            if (j == visible - 1) {
                                if (parameters->unk7C.u == 2 || parameters->unk7C.u == 1) {
                                    colors[j].r = trails->red; colors[j].g = trails->green; colors[j].b = trails->blue;
                                } else { colors[j].r = 0; colors[j].g = 0; colors[j].b = 0; }
                                colors[j].a = 0;
                            }
                            else { colors[j].a = work->unk21C; colors[j].r = trails->red; colors[j].g = trails->green; colors[j].b = trails->blue; }
                        }
                    }
                }
                draw->geometry->count = visible; draw->vertexCount = visible; draw->unkC = 0;
                if (visible > 1 && (parent->script ? parent->script->hidden : 1) == 0)
                drawSubmitLineStreams(draw->geometry, (s32)(draw->vertexCount), (s32)(draw->primitiveFlags), 0x85000);
            } else finished++;
            if (finished >= work->unk206) {
                parent->childCount--;
                if (parent->childCount == 0xFFFF) parent->childCount = 0;
                if (trails->points) { memFreeField(trails->points); trails->points = 0; }
                task->state = 3;
            }
        }
        drawStatePop(0); return;
    case 2:
        taskPoolReleaseSlot(parent->taskPool, work->poolIndex);
        /* fallthrough */
    case 255:
        if (work->unk25C) memFreeField(work->unk25C);
        if (trails) {
            if (trails->points) { memFreeField(trails->points); trails->points = 0; }
            memFreeField(trails);
        }
        work->taskPool = 0; work->effectData = 0; work->unk25C = 0;
        effClearTaskCallback(task); return;
        case 254: return;
    default:
        if (parentTask->state == 1) task->state = 2;
    }
}

/* NON_MATCHING: effUpdatePutModel2Animation - pass 1: aggregate stack locals and signed animation-table arguments change allocation; all branches reviewed. */
void effUpdatePutModel2Animation(EffectWork *work, EffectAnimation *animation) {
    EffectMatrix matrix;
    EffectAngles motionRotation;
    EffectAngles rotation;
    EffectVec worldOffset;
    EffectVec motionScale;
    EffectVec motionPosition;
    EffectVec cameraAngles;
    EffectVec scale;
    EffectVec cameraDirection;
    EffectVec cameraPosition;
    EffectVec offset;
    f32 cameraOffsetDistance;
    f32 component;
    s32 currentTextureFrame;
    s32 parentRotationZ;
    s32 parentRotationY;
    s32 parentRotationX;
    s32 textureFrameIndex;
    s32 textureFrameCount;
    s32 scrollStepV;
    s32 scrollStepU;
    s32 rotationFrames;
    s32 completedRotationFrames;
    s32 uvMode;
    s32 usesBillboard;
    s32 sampleMotion;
    s32 billboard;
    u32 motionGeometryMode;
    u32 translationAge;
    u32 translationFrames;
    u32 scaleStart;
    u32 secondScaleStart;
    u32 fadeOutStart;
    u32 geometryMode;
    u32 rotationMode;
    u32 rollStart;
    u32 rotationStart;
    u32 translationEnd;
    u32 completedTranslationFrames;
    u32 fadeOutAge;
    u32 rotationAge;
    u32 translationStart;
    u32 scaleAge;
    u32 secondScaleAge;
    u32 fadeInAge;
    u32 rollAge;
    u32 rotationEnd;
    u32 fadeInDuration;
    u32 rollEnd;
    u32 fadeInStart;
    EffectWork *parentWork;
    EffectMotion *motion2;
    EffectParameters *parameters2;
    EffectParameters *parameters3;
    EffectParameters *parameters4;
    EffectParameters *parameters5;
    EffectParameters *parameters6;
    EffectParameters *parameters7;
    EffectParameters *parameters8;
    EffectParameters *parameters9;
    EffectParameters *parameters10;
    EffectParameters *parameters11;
    EffectParameters *parameters12;

    offset.x = lbl_802B0FD0.putModel2Offset.x;
    offset.z = lbl_802B0FD0.putModel2Offset.z;
    offset.y = lbl_802B0FD0.putModel2Offset.y;
    parentWork = animation->parentTask->work;
    scale.x = lbl_802B0FD0.putModel2Scale.x;
    cameraOffsetDistance = parentWork->config->parameters->unk90.f;
    scale.y = lbl_802B0FD0.putModel2Scale.y;
    scale.z = lbl_802B0FD0.putModel2Scale.z;
    rotation.x = lbl_802B0FD0.putModel2Rotation.x;
    rotation.y = lbl_802B0FD0.putModel2Rotation.y;
    rotation.z = lbl_802B0FD0.putModel2Rotation.z;
    if (cameraOffsetDistance < lbl_80348DF0) {
        cameraOffsetDistance *= lbl_80348E34;
    }
    work->positionX = (f32) parentWork->worldPositionX;
    work->positionY = (f32) parentWork->worldPositionY;
    work->positionZ = (f32) parentWork->worldPositionZ;
    parentRotationX = parentWork->worldRotationX;
    parentRotationY = parentWork->worldRotationY;
    parentRotationZ = parentWork->worldRotationZ;
    cameraPosition.x = lbl_803119E0.x;
    cameraPosition.y = lbl_803119E0.y;
    cameraPosition.z = lbl_803119E0.z;
    vecExtendFromOrigin(&work->positionX, &cameraPosition, -cameraOffsetDistance);
    sampleMotion = 0;
    component = cameraPosition.y;
    cameraDirection.x = cameraPosition.x - parentWork->worldPositionX;
    cameraDirection.y = component - parentWork->worldPositionY;
    cameraDirection.z = cameraPosition.z - parentWork->worldPositionZ;
    motionGeometryMode = animation->parentTask->work->config->parameters->unk48.u;
    if ((motionGeometryMode == 0U) || ((motionGeometryMode == 1U) && ((void *) work->model == 0))) {
        sampleMotion = 1;
    }
    if (sampleMotion != 0) {
        motion2 = work->motion;
        if (motion2 != 0) {
            motionPosition.x = lbl_802B0FD0.motionPosition.x;
            motionPosition.y = lbl_802B0FD0.motionPosition.y;
            motionPosition.z = lbl_802B0FD0.motionPosition.z;
            motionRotation.x = lbl_802B0FD0.motionRotation.x;
            motionRotation.y = lbl_802B0FD0.motionRotation.y;
            motionRotation.z = lbl_802B0FD0.motionRotation.z;
            motionScale.x = lbl_802B0FD0.motionScale.x;
            motionScale.y = lbl_802B0FD0.motionScale.y;
            motionScale.z = lbl_802B0FD0.motionScale.z;
            motionSampleTransformAtFrame(motion2, &motionPosition, &motionRotation, &motionScale, work->motionFrame);
            component = motionScale.x;
            offset.x = motionPosition.x;
            offset.y = motionPosition.y;
            offset.z = motionPosition.z;
            rotation.z = motionRotation.z;
            scale.x = component;
            scale.y = motionScale.y;
            scale.z = motionScale.z;
        }
    }
    translationAge = animation->age;
    parameters6 = parentWork->config->parameters;
    translationStart = parameters6->unk70.u;
    translationEnd = parameters6->unk74.u;
    if ((translationAge >= translationStart) && ((translationAge < translationEnd) || (translationEnd == 0U))) {
        offset.x += parameters6->unk94.f * (f32) ((translationAge - translationStart) + 1);
        translationFrames = (animation->age - translationStart) + 1;
        parameters2 = parentWork->config->parameters;
        offset.y += parameters2->unk98.f * (f32) translationFrames;
        component = parameters2->unk9C.f;
        offset.z += component * (f32) translationFrames;
    } else if ((translationAge >= translationStart) && (translationAge >= translationEnd) && (translationEnd != 0U)) {
        completedTranslationFrames = (translationEnd - translationStart) + 1;
        offset.x += parameters6->unk94.f * (f32) completedTranslationFrames;
        parameters3 = parentWork->config->parameters;
        offset.y += parameters3->unk98.f * (f32) completedTranslationFrames;
        component = parameters3->unk9C.f;
        offset.z += component * (f32) completedTranslationFrames;
    }
    scaleAge = animation->age;
    parameters7 = parentWork->config->parameters;
    scaleStart = parameters7->unk78.u;
    if ((scaleAge >= scaleStart) && (scaleAge < (u32) (scaleStart + (parameters7->unk7C.u + 1)))) {
        work->scaleX = (f32) (work->scaleX + parameters7->unkAC.f);
        work->scaleY = (f32) (work->scaleY + parentWork->config->parameters->unkB0.f);
        work->scaleZ = (f32) (work->scaleZ + parentWork->config->parameters->unkB4.f);
    }
    if (work->scaleX < lbl_80348DF0) {
        work->scaleX = (f32) lbl_80348DF0;
    }
    if (work->scaleY < lbl_80348DF0) {
        work->scaleY = (f32) lbl_80348DF0;
    }
    if (work->scaleZ < lbl_80348DF0) {
        work->scaleZ = (f32) lbl_80348DF0;
    }
    secondScaleAge = animation->age;
    parameters8 = parentWork->config->parameters;
    secondScaleStart = parameters8->unk80.u;
    if ((secondScaleAge >= secondScaleStart) && (secondScaleAge < (u32) (secondScaleStart + (parameters8->unk84.u + 1)))) {
        work->scaleX = (f32) (work->scaleX + parameters8->unkB8.f);
        work->scaleY = (f32) (work->scaleY + parentWork->config->parameters->unkBC.f);
        work->scaleZ = (f32) (work->scaleZ + parentWork->config->parameters->unkC0.f);
    }
    if (work->scaleX < lbl_80348DF0) {
        work->scaleX = (f32) lbl_80348DF0;
    }
    if (work->scaleY < lbl_80348DF0) {
        work->scaleY = (f32) lbl_80348DF0;
    }
    if (work->scaleZ < lbl_80348DF0) {
        work->scaleZ = (f32) lbl_80348DF0;
    }
    fadeInAge = animation->age;
    parameters4 = parentWork->config->parameters;
    fadeInStart = parameters4->unk60.u;
    fadeInDuration = parameters4->unk64.u + 1;
    if ((fadeInAge >= fadeInStart) && (fadeInAge < (u32) (fadeInStart + fadeInDuration))) {
        component = lbl_80348DE0 / (f32) fadeInDuration;
        work->alphaOffset = (f32) ((component * (f32) ((fadeInAge - fadeInStart) + 1)) + lbl_80348E34);
    } else if (fadeInAge < fadeInStart) {
        work->alphaOffset = (f32) lbl_80348E34;
    } else {
        work->alphaOffset = (f32) lbl_80348DF0;
    }
    parameters5 = parentWork->config->parameters;
    fadeOutStart = parameters5->unk6C.u;
    if (fadeOutStart != 0U) {
        fadeOutAge = animation->age;
        if (fadeOutAge > fadeOutStart) {
            component = (f32) lbl_80348E00;
            work->alphaOffset = (f32) ((lbl_80348E34 / (f32) (parameters5->unk68.u + 1)) * (f32) (fadeOutAge - fadeOutStart));
        }
    }
    if (work->alphaOffset < lbl_80348E34) {
        work->alphaOffset = (f32) lbl_80348E34;
    }
    if ((u32) work->texture != 0U) {
        if (((s32) animation->textureFrameTimer == 0) && (textureFrameIndex = animation->textureFrameIndex, ((textureFrameIndex < (s32) animation->textureFrameCount) != 0))) {
            animation->textureFrameIndex = (s32) (EffectAddWord(textureFrameIndex, 1U));
            if (((s32) animation->textureFrameIndex == (s32) animation->textureFrameCount) && ((s32) animation->loopTexture == 1)) {
                animation->textureFrameIndex = 0;
            }
            if ((s32) animation->textureFrameIndex < (s32) animation->textureFrameCount) {
                animation->textureFrameTimer = (s32) (EffectSubWord(effGetTextureFrameDuration(animation->textureFrames, animation->textureFrameIndex, animation->textureFrameCount), 1U));
            }
        } else if ((s32) animation->textureFrameIndex != (s32) animation->textureFrameCount) {
            animation->textureFrameTimer = (s32) (EffectSubWord(animation->textureFrameTimer, 1U));
        }
        currentTextureFrame = animation->textureFrameIndex;
        textureFrameCount = animation->textureFrameCount;
        if ((currentTextureFrame == textureFrameCount) && (currentTextureFrame > 0)) {
            animation->textureFrameIndex = (s32) (EffectSubWord(textureFrameCount, 1U));
        }
    }
    billboard = 0;
    parameters11 = animation->parentTask->work->config->parameters;
    geometryMode = parameters11->unk48.u;
    if ((geometryMode == 0U) || ((geometryMode == 1U) && ((void *) work->model == 0))) {
        billboard = 1;
    }
    if ((billboard != 0) || (rotationMode = parameters11->unk54.u, ((rotationMode == 1U) != 0))) {
        rollAge = animation->age;
        parameters9 = parentWork->config->parameters;
        rollStart = parameters9->unk88.u;
        rollEnd = parameters9->unk8C.u;
        if ((rollAge >= rollStart) && ((rollAge < rollEnd) || (rollEnd == 0U))) {
            rotation.z = EffectAddWord(rotation.z, parameters9->unkA8.u * ((rollAge - rollStart) + 1));
        } else if ((rollAge >= rollStart) && (rollAge >= rollEnd) && (rollEnd != 0U)) {
            rotation.z = EffectAddWord(rotation.z, parameters9->unkA8.u * ((rollEnd - rollStart) + 1));
        }
    } else if (rotationMode == 0U) {
        rotationAge = animation->age;
        parameters12 = parentWork->config->parameters;
        rotationStart = parameters12->unk88.s;
        rotationEnd = parameters12->unk8C.u;
        if ((rotationAge >= rotationStart) && ((rotationAge < rotationEnd) || (rotationEnd == 0U))) {
            rotationFrames = EffectSignedWord((rotationAge - rotationStart) + 1);
            rotation.x = EffectSignedWord(parameters12->unkA0.u * rotationFrames);
            rotation.y = EffectSignedWord(parameters12->unkA4.u * rotationFrames);
            rotation.z = EffectSignedWord(parameters12->unkA8.u * rotationFrames);
        } else if ((rotationAge >= rotationStart) && (rotationAge >= rotationEnd) && (rotationEnd != 0U)) {
            completedRotationFrames = EffectSignedWord((rotationEnd - rotationStart) + 1);
            rotation.x = EffectSignedWord(parameters12->unkA0.u * completedRotationFrames);
            rotation.y = EffectSignedWord(parameters12->unkA4.u * completedRotationFrames);
            rotation.z = EffectSignedWord(parameters12->unkA8.u * completedRotationFrames);
        }
    }
    uvMode = -1;
    usesBillboard = 0;
    parameters10 = parentWork->config->parameters;
    scrollStepU = parameters10->unkC4.s;
    scrollStepV = parameters10->unkC8.s;
    if ((geometryMode == 0U) || ((geometryMode == 1U) && ((void *) work->model == 0))) {
        usesBillboard = 1;
    }
    if (usesBillboard == 0) {
        if (((u16)scrollStepU != 0) && ((u16)scrollStepV != 0)) {
            uvMode = 2;
        } else if ((u16)scrollStepU != 0) {
            uvMode = 0;
        } else if ((u16)scrollStepV != 0) {
            uvMode = 1;
        }
        if (uvMode != -1) {
            modelClearTextureClamp(work->model);
        }
        fldScrollEffectModelUV(work->model, (s32) EffectSignedHalf((u16)scrollStepU), (s32) EffectSignedHalf((u16)scrollStepV), uvMode);
    }
    worldOffset.x = lbl_802B0FD0.putModel2WorldOffset.x;
    worldOffset.y = lbl_802B0FD0.putModel2WorldOffset.y;
    worldOffset.z = lbl_802B0FD0.putModel2WorldOffset.z;
    njUnitMatrix(&matrix);
    vecDirectionToPitchYaw(&cameraDirection, &cameraAngles);
    njRotateXYZ(&matrix, parentRotationX, parentRotationY, parentRotationZ);
    njCalcPoint(&matrix, &offset, &worldOffset);
    work->positionX = (f32) (work->positionX + worldOffset.x);
    work->positionY = (f32) (work->positionY + worldOffset.y);
    work->positionZ = (f32) (work->positionZ + worldOffset.z);
    njUnitMatrix(&matrix);
    njRotateXYZ(&matrix, rotation.x, rotation.y, rotation.z);
    effMatrixToAnglesYXZ(&matrix, &work->rotationX);
    work->motionScaleX = scale.x;
    work->motionScaleY = scale.y;
    work->motionScaleZ = scale.z;
}

/* NON_MATCHING: effUpdatePutModelAnimation - pass 1: aggregate stack locals and signed rotation conversions change allocation; all branches reviewed. */
void effUpdatePutModelAnimation(EffectWork *work, EffectAnimation *animation) {
    EffectMatrix matrix;
    EffectVec offset = lbl_802B0FD0.putModelOffset;
    EffectAngles rotation = lbl_802B0FD0.putModelRotation;
    EffectVec worldOffset;
    EffectVec cameraAngles;
    EffectVec cameraDirection;
    EffectVec cameraPosition;
    f32 cameraOffsetDistance;
    f32 component;
    s32 currentTextureFrame;
    s32 scrollStepV;
    s32 parentRotationZ;
    s32 parentRotationY;
    s32 parentRotationX;
    s32 scrollStepU;
    s32 textureFrameIndex;
    s32 textureFrameCount;
    s32 rotationFrames;
    s32 completedRotationFrames;
    s32 usesBillboard;
    s32 billboard;
    s32 uvMode;
    u32 translationAge;
    u32 translationFrames;
    u32 scaleStart;
    u32 secondScaleStart;
    u32 fadeOutAge;
    u32 geometryMode;
    u32 translationEnd;
    u32 completedTranslationFrames;
    u32 rotationMode;
    u32 translationStart;
    u32 scaleAge;
    u32 secondScaleAge;
    u32 fadeInAge;
    u32 fadeOutStart;
    u32 rotationAge;
    u32 fadeInDuration;
    u32 rollAge;
    u32 fadeInStart;
    u32 rollStart;
    u32 rollEnd;
    u32 rotationStart;
    u32 rotationEnd;
    EffectWork *parentWork;
    EffectParameters *parameters2;
    EffectParameters *parameters3;
    EffectParameters *parameters4;
    EffectParameters *parameters5;
    EffectParameters *parameters6;
    EffectParameters *parameters7;
    EffectParameters *parameters8;
    EffectParameters *parameters9;
    EffectParameters *parameters10;
    EffectParameters *parameters11;
    EffectParameters *parameters12;

    parentWork = animation->parentTask->work;
    cameraOffsetDistance = parentWork->config->parameters->unk6C.f;
    if (cameraOffsetDistance < lbl_80348DF0) {
        cameraOffsetDistance *= lbl_80348E34;
    }
    work->positionX = (f32) parentWork->worldPositionX;
    work->positionY = (f32) parentWork->worldPositionY;
    work->positionZ = (f32) parentWork->worldPositionZ;
    parentRotationX = parentWork->worldRotationX;
    parentRotationY = parentWork->worldRotationY;
    parentRotationZ = parentWork->worldRotationZ;
    cameraPosition.x = lbl_803119E0.x;
    cameraPosition.y = lbl_803119E0.y;
    cameraPosition.z = lbl_803119E0.z;
    vecExtendFromOrigin(&work->positionX, &cameraPosition, -cameraOffsetDistance);
    component = cameraPosition.y;
    cameraDirection.x = cameraPosition.x - parentWork->worldPositionX;
    cameraDirection.y = component - parentWork->worldPositionY;
    cameraDirection.z = cameraPosition.z - parentWork->worldPositionZ;
    translationAge = animation->age;
    parameters8 = parentWork->config->parameters;
    translationStart = parameters8->unk4C.u;
    translationEnd = parameters8->unk50.u;
    if ((translationAge >= translationStart) && ((translationAge < translationEnd) || (translationEnd == 0U))) {
        offset.x = parameters8->unk70.f * (f32) ((translationAge - translationStart) + 1);
        translationFrames = (animation->age - translationStart) + 1;
        parameters4 = parentWork->config->parameters;
        component = parameters4->unk74.f;
        offset.y = component * (f32) translationFrames;
        offset.z = parameters4->unk78.f * (f32) translationFrames;
    } else if ((translationAge >= translationStart) && (translationAge >= translationEnd) && (translationEnd != 0U)) {
        completedTranslationFrames = (translationEnd - translationStart) + 1;
        offset.x = parameters8->unk70.f * (f32) completedTranslationFrames;
        parameters5 = parentWork->config->parameters;
        component = parameters5->unk74.f;
        offset.y = component * (f32) completedTranslationFrames;
        offset.z = parameters5->unk78.f * (f32) completedTranslationFrames;
    }
    scaleAge = animation->age;
    parameters9 = parentWork->config->parameters;
    scaleStart = parameters9->unk54.u;
    if ((scaleAge >= scaleStart) && (scaleAge < (u32) (scaleStart + (parameters9->unk58.u + 1)))) {
        work->scaleX = (f32) (work->scaleX + parameters9->unk94.f);
        work->scaleY = (f32) (work->scaleY + parentWork->config->parameters->unk98.f);
        work->scaleZ = (f32) (work->scaleZ + parentWork->config->parameters->unk9C.f);
    }
    if (work->scaleX < lbl_80348DF0) {
        work->scaleX = (f32) lbl_80348DF0;
    }
    if (work->scaleY < lbl_80348DF0) {
        work->scaleY = (f32) lbl_80348DF0;
    }
    if (work->scaleZ < lbl_80348DF0) {
        work->scaleZ = (f32) lbl_80348DF0;
    }
    secondScaleAge = animation->age;
    parameters10 = parentWork->config->parameters;
    secondScaleStart = parameters10->unk5C.u;
    if ((secondScaleAge >= secondScaleStart) && (secondScaleAge < (u32) (secondScaleStart + (parameters10->unk60.u + 1)))) {
        work->scaleX = (f32) (work->scaleX + parameters10->unkA0.f);
        work->scaleY = (f32) (work->scaleY + parentWork->config->parameters->unkA4.f);
        work->scaleZ = (f32) (work->scaleZ + parentWork->config->parameters->unkA8.f);
    }
    if (work->scaleX < lbl_80348DF0) {
        work->scaleX = (f32) lbl_80348DF0;
    }
    if (work->scaleY < lbl_80348DF0) {
        work->scaleY = (f32) lbl_80348DF0;
    }
    if (work->scaleZ < lbl_80348DF0) {
        work->scaleZ = (f32) lbl_80348DF0;
    }
    fadeInAge = animation->age;
    parameters6 = parentWork->config->parameters;
    fadeInStart = parameters6->unk3C.u;
    fadeInDuration = parameters6->unk40.u + 1;
    if ((fadeInAge >= fadeInStart) && (fadeInAge < (u32) (fadeInStart + fadeInDuration))) {
        component = lbl_80348DE0 / (f32) fadeInDuration;
        work->alphaOffset = (f32) ((component * (f32) ((fadeInAge - fadeInStart) + 1)) + lbl_80348E34);
    } else if (fadeInAge < fadeInStart) {
        work->alphaOffset = (f32) lbl_80348E34;
    } else {
        work->alphaOffset = (f32) lbl_80348DF0;
    }
    fadeOutAge = animation->age;
    parameters7 = parentWork->config->parameters;
    fadeOutStart = parameters7->unk48.u;
    if (fadeOutAge > fadeOutStart) {
        component = (f32) lbl_80348E00;
        work->alphaOffset = (f32) ((lbl_80348E34 / (f32) (parameters7->unk44.u + 1)) * (f32) (fadeOutAge - fadeOutStart));
    }
    if ((u32) work->texture != 0U) {
        if (((s32) animation->textureFrameTimer == 0) && (textureFrameIndex = animation->textureFrameIndex, ((textureFrameIndex < (s32) animation->textureFrameCount) != 0))) {
            animation->textureFrameIndex = (s32) ((s32)((u32)(textureFrameIndex) + (u32)(1U)));
            if (((s32) animation->textureFrameIndex == (s32) animation->textureFrameCount) && ((s32) animation->loopTexture == 1)) {
                animation->textureFrameIndex = 0;
            }
            if ((s32) animation->textureFrameIndex < (s32) animation->textureFrameCount) {
                animation->textureFrameTimer = (s32) ((s32)((u32)(effGetTextureFrameDuration(animation->textureFrames, animation->textureFrameIndex, animation->textureFrameCount)) - (u32)(1U)));
            }
        } else if ((s32) animation->textureFrameIndex != (s32) animation->textureFrameCount) {
            animation->textureFrameTimer = (s32) ((s32)((u32)(animation->textureFrameTimer) - (u32)(1U)));
        }
        currentTextureFrame = animation->textureFrameIndex;
        textureFrameCount = animation->textureFrameCount;
        if ((currentTextureFrame == textureFrameCount) && (currentTextureFrame > 0)) {
            animation->textureFrameIndex = (s32) ((s32)((u32)(textureFrameCount) - (u32)(1U)));
        }
    }
    billboard = 0;
    parameters12 = animation->parentTask->work->config->parameters;
    geometryMode = parameters12->unk24.u;
    if ((geometryMode == 0U) || ((geometryMode == 1U) && ((void *) work->model == 0))) {
        billboard = 1;
    }
    if ((billboard != 0) || (rotationMode = parameters12->unk30.u, ((rotationMode == 1U) != 0))) {
        rollAge = animation->age;
        parameters2 = parentWork->config->parameters;
        rollStart = parameters2->unk64.s;
        rollEnd = parameters2->unk68.u;
        if ((rollAge >= rollStart) && ((rollAge < rollEnd) || (rollEnd == 0U))) {
            rotation.z = (s32)((u32)((s32)((lbl_80348E18 * (f32) parameters2->unk84.s))) * (u32)(((rollAge - rollStart) + 1)));
        } else if ((rollAge >= rollStart) && (rollAge >= rollEnd) && (rollEnd != 0U)) {
            rotation.z = (s32)((u32)((s32)((lbl_80348E18 * (f32) parameters2->unk84.s))) * (u32)(((rollEnd - rollStart) + 1)));
        }
    } else if (rotationMode == 0U) {
        rotationAge = animation->age;
        parameters3 = parentWork->config->parameters;
        rotationStart = parameters3->unk64.u;
        rotationEnd = parameters3->unk68.u;
        if ((rotationAge >= rotationStart) && ((rotationAge < rotationEnd) || (rotationEnd == 0U))) {
            rotationFrames = (s32)((rotationAge - rotationStart) + 1);
            rotation.x = (s32)((u32)((s32)((lbl_80348E18 * (f32) parameters3->unk7C.s))) * (u32)(rotationFrames));
            rotation.y = (s32)((u32)((s32)((lbl_80348E18 * (f32) parameters3->unk80.s))) * (u32)(rotationFrames));
            rotation.z = (s32)((u32)((s32)((lbl_80348E18 * (f32) parameters3->unk84.s))) * (u32)(rotationFrames));
        } else if ((rotationAge >= rotationStart) && (rotationAge >= rotationEnd) && (rotationEnd != 0U)) {
            completedRotationFrames = (s32)((rotationEnd - rotationStart) + 1);
            rotation.x = (s32)((u32)((s32)((lbl_80348E18 * (f32) parameters3->unk7C.s))) * (u32)(completedRotationFrames));
            rotation.y = (s32)((u32)((s32)((lbl_80348E18 * (f32) parameters3->unk80.s))) * (u32)(completedRotationFrames));
            rotation.z = (s32)((u32)((s32)((lbl_80348E18 * (f32) parameters3->unk84.s))) * (u32)(completedRotationFrames));
        }
    }
    usesBillboard = 0;
    if ((geometryMode == 0U) || ((geometryMode == 1U) && ((void *) work->model == 0))) {
        usesBillboard = 1;
    }
    if (usesBillboard == 0) {
        uvMode = -1;
        parameters11 = parentWork->config->parameters;
        scrollStepU = parameters11->unkAC.s;
        scrollStepV = parameters11->unkB0.s;
        if (((u16)scrollStepU != 0) && ((u16)scrollStepV != 0)) {
            uvMode = 2;
        } else if ((u16)scrollStepU != 0) {
            uvMode = 0;
        } else if ((u16)scrollStepV != 0) {
            uvMode = 1;
        }
        if (uvMode != -1) {
            fldScrollEffectModelUV(work->model, (s32) (s16)((u16)scrollStepU), (s32) (s16)((u16)scrollStepV), uvMode);
        }
    }
    worldOffset = lbl_802B0FD0.putModelWorldOffset;
    njUnitMatrix(&matrix);
    vecDirectionToPitchYaw(&cameraDirection, &cameraAngles);
    njRotateXYZ(&matrix, parentRotationX, parentRotationY, parentRotationZ);
    njCalcPoint(&matrix, &offset, &worldOffset);
    work->positionX = (f32) (work->positionX + worldOffset.x);
    work->positionY = (f32) (work->positionY + worldOffset.y);
    work->positionZ = (f32) (work->positionZ + worldOffset.z);
    work->rotationX = rotation.x;
    work->rotationY = rotation.y;
    work->rotationZ = rotation.z;
}

/* NON_MATCHING: effPutModel2ChildTask - pass 1: typed render state and ordered/unordered float paths change allocation; all states reviewed. */
void effPutModel2ChildTask(EffectTask *task) {
    EffectRenderState renderState;
    EffectMatrix matrix;
    EffectVec viewPosition;
    f32 motionScaleX;
    f32 motionScaleY;
    f32 motionFrame;
    f32 motionSpeed;
    f32 currentMotionFrame;
    f64 conversionBias;
    s16 scrollU;
    s16 wrappedScrollU;
    s16 scrollV;
    s16 wrappedScrollV;
    s32 savedModelDrawMode;
    s32 savedRotationZ;
    s32 savedRotationY;
    s32 savedRotationX;
    s32 priority;
    s32 drawPriority;
    s32 hidden;
    s32 billboard;
    u32 geometryMode;
    u32 motionFrameCount;
    u32 textureCount;
    u8 state;
    u8 motionEndState;
    EffectTexture *texture2;
    EffectAnimation *animation;
    EffectWork *work;
    EffectTexture *texture3;
    EffectBillboard *billboard2;
    EffectTexture *texture4;
    EffectTexture *texture5;
    EffectMotion *motion2;
    EffectWork *work2;
    EffectWork *work3;
    EffectTexture *texture6;
    EffectParameters *parameters2;
    EffectParameters *parameters3;
    EffectScript *script2;
    EffectParameters *parameters4;
    EffectWork *work4;
    EffectWork *work5;
    EffectParameters *parameters5;
    EffectWork *work6;

    work = task->work;
    animation = work->effectData;
    if (task->parent->flags & 0x40) {
        task->state = 0xFFU;
    }
    if (task->flags & 0x20) {
        task->state = 0xFFU;
    }
    state = task->state;
    switch ((s32) state) {                        /* irregular */
    case 0x0:
        task->priority = 0xFB;
        texture2 = animation->texture;
        if (texture2 != 0) {
            work->texture = texture2;
        } else {
            work->texture = eff_getTexture(work);
            animation->texture = (void *) work->texture;
        }
        texture3 = work->texture;
        if (texture3 != 0) {
            texLoadTexList(texture3);
        }
        work->scaleX = (f32) animation->parentTask->work->scaleX;
        work->scaleY = (f32) animation->parentTask->work->scaleY;
        work->scaleZ = (f32) animation->parentTask->work->scaleZ;
        work->rotationZ = 0;
        work->rotationY = 0;
        work->rotationX = 0;
        work->scrollV = 0;
        work->scrollU = 0;
        work->flags = (s32) (work->flags | 0x1000);
        parameters5 = animation->parentTask->work->config->parameters;
        motionSetByIndex(work, 0, parameters5->unkD0.f);
        motionSetSecondaryByIndex(work, 1);
        work->drawFlags = (u16)(work->drawFlags & 0xFF00);
        if ((u32) animation->parentTask->work->config->parameters->unk50.u == 0U) {
            work->drawFlags = (u16)(work->drawFlags | 3);
        }
        if ((u32) animation->parentTask->work->config->parameters->unk4C.u != 0U) {
            work->blendSource = 8;
            work->blendDestination = 0xA;
        }
        parameters2 = work->config->parameters;
        if (parameters2->wordCount.s > 3) {
            priority = parameters2->unk10.s;
        } else {
            priority = 0;
        }
        if (priority >= 0) {
            conversionBias = lbl_80348E08;
            task->sortDepth = (f32) (lbl_80348E38 + (f32) priority);
        }
        task->state = 1U;
        /* fallthrough */
    case 0x1:
        if ((u8)animation->parentTask->state == 1) {
            task->state = 2U;
        }
        effUpdatePutModel2Animation(work, animation);
        parameters3 = work->config->parameters;
        if (parameters3->wordCount.s > 3) {
            drawPriority = parameters3->unk10.s;
        } else {
            drawPriority = 0;
        }
        if (drawPriority == 0) {
            njCalcPoint(0, &work->positionX, &viewPosition);
            task->sortDepth = (f32) (lbl_80348E3C + viewPosition.z);
        }
        work4 = animation->parentTask->work;
        script2 = work4->script;
        if (script2 != 0) {
            hidden = script2->hidden;
        } else {
            hidden = 1;
        }
        if (hidden == 0) {
            billboard = 0;
            parameters4 = work4->config->parameters;
            geometryMode = parameters4->unk48.u;
            if ((geometryMode == 0U) || ((geometryMode == 1U) && ((u32) work->model == 0U))) {
                billboard = 1;
            }
            if (billboard != 0) {
                if ((void *) work->texture != 0) {
                    work->scrollU = EffectSignedHalf((work->scrollU + EffectSignedHalf(parameters4->unkC4.u)));
                    work->scrollV = EffectSignedHalf((work->scrollV + EffectSignedHalf(animation->parentTask->work->config->parameters->unkC8.u)));
                    scrollU = work->scrollU;
                    if (scrollU < -0xFF) {
                        work->scrollU = EffectSignedHalf((scrollU + 0x1FE));
                    }
                    wrappedScrollU = work->scrollU;
                    if (wrappedScrollU > 0xFF) {
                        work->scrollU = EffectSignedHalf((wrappedScrollU - 0x1FE));
                    }
                    scrollV = work->scrollV;
                    if (scrollV < -0xFF) {
                        work->scrollV = EffectSignedHalf((scrollV + 0x1FE));
                    }
                    wrappedScrollV = work->scrollV;
                    if (wrappedScrollV > 0xFF) {
                        work->scrollV = EffectSignedHalf((wrappedScrollV - 0x1FE));
                    }
                    billboard2 = memCallocField(1, 0x20U);
                    billboard2->width = (f32) work->scaleX;
                    billboard2->height = (f32) work->scaleY;
                    motionScaleX = work->motionScaleX;
                    if (lbl_80348DF0 != motionScaleX) {
                        billboard2->width = (f32) (billboard2->width * motionScaleX);
                    }
                    motionScaleY = work->motionScaleY;
                    if (lbl_80348DF0 != motionScaleY) {
                        billboard2->height = (f32) (billboard2->height * motionScaleY);
                    }
                    billboard2->scrollU = EffectSignedHalf(work->scrollU);
                    billboard2->scrollV = EffectSignedHalf(work->scrollV);
                    if ((u32) animation->textureFrames != 0U) {
                        billboard2->textureFrame = effGetTextureFrameId(animation->textureFrames, animation->textureFrameIndex, animation->textureFrameCount);
                    } else {
                        billboard2->textureFrame = 0U;
                    }
                    billboard2->alpha = (u8)(s32)((lbl_80348DE4 * (lbl_80348DE0 + work->alphaOffset)));
                    billboard2->premultiply = 0;
                    billboard2->colored = 0;
                    billboard2->texture = (void *) work->texture;
                    drawStateInitDefault(&renderState);
                    if ((u32) animation->parentTask->work->config->parameters->unk4C.u != 0U) {
                        renderState.blendSource = 8;
                        renderState.blendDestination = 0xA;
                    }
                    renderState.renderMode = work->renderMode;
                    drawStatePush(&renderState);
                    fn_80296E4C(0U);
                    if (work->config->parameters->unk18.u & 0x80000) {
                        spriteDrawBillboard(billboard2, &work->positionX, work->rotationZ, &work->scaleX, work->drawFlags, 1);
                    } else {
                        spriteDrawBillboard(billboard2, &work->positionX, work->rotationZ, &work->scaleX, work->drawFlags, 0);
                    }
                    if ((void *) work->motion != 0) {
                        work->motionFrame = (f32) (work->motionFrame + work->motionSpeed);
                        if (lbl_80348DF0 > work->motionSpeed) {
                            if (lbl_80348DF0 > work->motionFrame) {
                                work->motionEnded = 1;
                                work->motionFrame = (f32) ((f32) work->motion->frameCount - lbl_80348DE0);
                            }
                        } else if (work->motionFrame > ((f32) work->motion->frameCount - lbl_80348DE0)) {
                            work->motionEnded = 1;
                            work->motionFrame = (f32) lbl_80348DF0;
                        }
                    }
                    drawStatePop(0);
                    if (billboard2 != 0) {
                        memFreeField(billboard2);
                    }
                }
            } else {
                if ((u32) parameters4->unk54.u == 1U) {
                    njUnitMatrix(&matrix);
                    effCopyCameraAnglesMasked(&work->positionX, &work->rotationX, 3);
                }
                texture4 = work->texture;
                if (texture4 != 0) {
                    fn_80299040(texture4);
                    if ((u32) animation->textureFrames != 0U) {
                        fn_80298FE4(effGetTextureFrameId(animation->textureFrames, animation->textureFrameIndex, animation->textureFrameCount));
                    } else {
                        fn_80298FE4(0);
                    }
                }
                savedRotationX = work->rotationX;
                savedRotationY = work->rotationY;
                savedRotationZ = work->rotationZ;
                njUnitMatrix(&matrix);
                work6 = animation->parentTask->work;
                if ((u32) work6->config->parameters->unk54.u == 0U) {
                    njRotateXYZ(&matrix, work6->worldRotationX, work6->worldRotationY, work6->worldRotationZ);
                }
                njRotateZXY(&matrix, work->rotationX, work->rotationY, work->rotationZ);
                effMatrixToAnglesYXZ(&matrix, &work->rotationX);
                savedModelDrawMode = lbl_80347530;
                lbl_80347530 = 1;
                texture5 = work->texture;
                if (texture5 != 0) {
                    textureCount = texture5->count;
                } else {
                    textureCount = 0;
                }
                if ((u32) animation->textureFrames != 0U) {
                    effDrawModelAndAdvanceMotion(work, effGetTextureFrameId(animation->textureFrames, animation->textureFrameIndex, animation->textureFrameCount), textureCount);
                } else {
                    effDrawModelAndAdvanceMotion(work, 0, textureCount);
                }
                lbl_80347530 = savedModelDrawMode;
                work->rotationX = savedRotationX;
                work->rotationY = savedRotationY;
                work->rotationZ = savedRotationZ;
            }
        }
        if (((u32) animation->age > (u32) animation->parentTask->work->config->parameters->unk6C.u) && (lbl_80348E34 == work->alphaOffset)) {
            task->state = 2U;
        } else {
            animation->age = (u32) (animation->age + 1);
        }
        if ((u32) animation->parentTask->work->config->parameters->unk58.u == 0U) {
            motion2 = work->motion;
            if (motion2 != 0) {
                motionEndState = work->motionEndState;
                if (motionEndState != 3) {
                    if (motionEndState == 1) {
                        work->motionFrame = (f32) lbl_80348DF0;
                    } else if (motionEndState == 2) {
                        work->motionFrame = (f32) ((f32) motion2->frameCount - lbl_80348DE0);
                    }
                    motionSpeed = work->motionSpeed;
                    if (lbl_80348DF0 < motionSpeed) {
                        motionFrameCount = work->motion->frameCount;
                        currentMotionFrame = work->motionFrame;
                        if (currentMotionFrame >= ((f32) motionFrameCount - lbl_80348DF8)) {
                            work->motionSpeed = (f32) lbl_80348DF0;
                            work->motionEndState = 3U;
                        } else if ((currentMotionFrame + motionSpeed) > ((f32) motionFrameCount - lbl_80348DE0)) {
                            work->motionEndState = 2U;
                        }
                    } else {
                        motionFrame = work->motionFrame;
                        if (motionFrame < fabs(motionSpeed)) {
                            if (lbl_80348DF0 != motionFrame) {
                                work->motionEndState = 1U;
                            } else {
                                work->motionSpeed = (f32) lbl_80348DF0;
                                work->motionEndState = 3U;
                            }
                        } else if ((motionFrame + motionSpeed) < lbl_80348DF0) {
                            work->motionEndState = 1U;
                        }
                    }
                }
            }
        }
        work2 = scptTskGetControlledActor(animation->parentTask->work);
        work2->motionFrame = (f32) work->motionFrame;
        work2->motionSpeed = (f32) work->motionSpeed;
        work2->blendDisabled = (s32) work->blendDisabled;
        work2->motionEnded = (s32) work->motionEnded;
        return;
    case 0x2:
        work5 = animation->parentTask->work;
        work5->childCount = (u16)(work5->childCount - 1);
        work3 = animation->parentTask->work;
        if ((u16)work3->childCount == 0xFFFFU) {
            work3->childCount = 0U;
        }
        taskPoolReleaseSlot(animation->parentTask->work->taskPool, (s32) work->poolIndex);
        /* fallthrough */
    case 0xFF:
        texture6 = work->texture;
        if ((texture6 != 0) && ((u32) texture6->entries->unk8 != 0U)) {
            texListRelease(texture6, 0);
        }
        if (animation != 0) {
            memFreeField(animation);
        }
        work->taskPool = 0;
        work->effectData = 0;
        work->unk25C = 0;
        effClearTaskCallback(task);
        return;
    }
}

/* NON_MATCHING: effPutModelChildTask - pass 1: typed render state changes stack/register layout; all states reviewed. */
void effPutModelChildTask(EffectTask *task) {
    EffectRenderState renderState;
    EffectMatrix matrix;
    s32 textureMissing;
    s32 savedRoll;
    s32 savedRotationZ;
    s32 savedRotationY;
    s32 savedRotationX;
    s32 hidden;
    s32 modelHidden;
    s32 billboard;
    u16 scrollU;
    u16 scrollV;
    u32 geometryMode;
    u32 age;
    u8 state;
    EffectTexture *texture2;
    EffectAnimation *animation;
    EffectWork *work;
    EffectTexture *texture3;
    EffectScript *script2;
    EffectBillboard *billboard2;
    EffectTexture *texture4;
    EffectScript *script3;
    EffectWork *work2;
    EffectTexture *texture5;
    EffectWork *work3;
    EffectWork *work4;
    EffectParameters *parameters2;
    EffectWork *work5;

    work = task->work;
    animation = work->effectData;
    if (task->parent->flags & 0x40) {
        task->state = 0xFFU;
    }
    if (task->flags & 0x20) {
        task->state = 0xFFU;
    }
    state = task->state;
    switch ((s32) state) {                        /* irregular */
    case 0x0:
        task->priority = 0xFB;
        texture2 = animation->texture;
        textureMissing = texture2 == 0;
        if (textureMissing == 0) {
            if (textureMissing == 0) {
                work->texture = texture2;
            } else {
                work->texture = eff_getTexture(work);
                animation->texture = (void *) work->texture;
            }
            texture3 = work->texture;
            if (texture3 != 0) {
                texLoadTexList(texture3);
            }
        }
        work->scaleX = (f32) animation->parentTask->work->config->parameters->unk88.f;
        work->scaleY = (f32) animation->parentTask->work->config->parameters->unk8C.f;
        work->scaleZ = (f32) animation->parentTask->work->config->parameters->unk90.f;
        work->rotationZ = 0;
        work->rotationY = 0;
        work->rotationX = 0;
        if ((u32) animation->parentTask->work->config->parameters->unk2C.u == 1U) {
            work->drawFlags = 0;
        } else {
            work->drawFlags = 1;
        }
        if ((u32) animation->parentTask->work->config->parameters->unk28.u == 1U) {
            work->blendSource = 8;
            work->blendDestination = 0xA;
        }
        task->state = 1U;
        /* fallthrough */
    case 0x1:
        effUpdatePutModelAnimation(work, animation);
        billboard = 0;
        work4 = animation->parentTask->work;
        parameters2 = work4->config->parameters;
        geometryMode = parameters2->unk24.u;
        if ((geometryMode == 0U) || ((geometryMode == 1U) && ((u32) work->model == 0U))) {
            billboard = 1;
        }
        if (billboard != 0) {
            if ((void *) work->texture != 0) {
                script2 = work4->script;
                if (script2 != 0) {
                    hidden = script2->hidden;
                } else {
                    hidden = 1;
                }
                if (hidden == 0) {
                    age = animation->age;
                    scrollU = (u16)parameters2->unkAC.u * age;
                    scrollV = (u16)parameters2->unkB0.u * age;
                    billboard2 = memCallocField(1, 0x20U);
                    billboard2->width = (f32) (animation->baseWidth * work->scaleX);
                    billboard2->height = (f32) (animation->baseHeight * work->scaleY);
                    billboard2->scrollU = EffectSignedHalf(scrollU);
                    billboard2->scrollV = EffectSignedHalf(scrollV);
                    if ((u32) animation->textureFrames != 0U) {
                        billboard2->textureFrame = effGetTextureFrameId(animation->textureFrames, animation->textureFrameIndex, animation->textureFrameCount);
                    } else {
                        billboard2->textureFrame = 0U;
                    }
                    billboard2->alpha = (u8)(s32)((lbl_80348DE4 * (lbl_80348DE0 + work->alphaOffset)));
                    billboard2->premultiply = 0;
                    billboard2->colored = 0;
                    billboard2->texture = (void *) work->texture;
                    drawStateInitDefault(&renderState);
                    if ((u32) animation->parentTask->work->config->parameters->unk28.u == 1U) {
                        renderState.blendSource = 8;
                        renderState.blendDestination = 0xA;
                    }
                    renderState.renderMode = work->renderMode;
                    drawStatePush(&renderState);
                    spriteDrawBillboard(billboard2, &work->positionX, work->rotationZ, &work->scaleX, 0U, 0);
                    drawStatePop(0);
                    if (billboard2 != 0) {
                        memFreeField(billboard2);
                    }
                }
            }
        } else {
            if ((u32) parameters2->unk30.u == 1U) {
                njUnitMatrix(&matrix);
                savedRoll = work->rotationZ;
                effCopyCameraAnglesMasked(&work->positionX, &work->rotationX, 3);
                work->rotationZ = savedRoll;
                njRotateZXY(&matrix, work->rotationX, work->rotationY, work->rotationZ);
                effMatrixToAnglesZYX(&matrix, &work->rotationX);
            }
            texture4 = work->texture;
            if (texture4 != 0) {
                fn_80299040(texture4);
                if ((u32) animation->textureFrames != 0U) {
                    fn_80298FE4(effGetTextureFrameId(animation->textureFrames, animation->textureFrameIndex, animation->textureFrameCount));
                } else {
                    fn_80298FE4(0);
                }
            }
            savedRotationX = work->rotationX;
            savedRotationY = work->rotationY;
            savedRotationZ = work->rotationZ;
            njUnitMatrix(&matrix);
            work5 = animation->parentTask->work;
            if ((u32) work5->config->parameters->unk30.u == 0U) {
                njRotateXYZ(&matrix, work5->worldRotationX, work5->worldRotationY, work5->worldRotationZ);
            }
            njRotateXYZ(&matrix, work->rotationX, work->rotationY, work->rotationZ);
            effMatrixToAnglesZYX(&matrix, &work->rotationX);
            script3 = animation->parentTask->work->script;
            if (script3 != 0) {
                modelHidden = script3->hidden;
            } else {
                modelHidden = 1;
            }
            if (modelHidden == 0) {
                if ((u32) animation->textureFrames != 0U) {
                    actorDrawTextureRange(work, effGetTextureFrameId(animation->textureFrames, animation->textureFrameIndex, animation->textureFrameCount), work->texture->count);
                } else {
                    actorDrawTextureRange(work, 0U, work->texture->count);
                }
            }
            work->rotationX = savedRotationX;
            work->rotationY = savedRotationY;
            work->rotationZ = savedRotationZ;
        }
        if (((u32) animation->age > (u32) animation->parentTask->work->config->parameters->unk48.u) && (lbl_80348E34 == work->alphaOffset)) {
            task->state = 2U;
            return;
        }
        animation->age = (u32) (animation->age + 1);
        return;
    case 0x2:
        work3 = animation->parentTask->work;
        work3->childCount = (u16)(work3->childCount - 1);
        work2 = animation->parentTask->work;
        if ((u16)work2->childCount == 0xFFFFU) {
            work2->childCount = 0U;
        }
        /* fallthrough */
    case 0xFF:
        texture5 = work->texture;
        if ((texture5 != 0) && ((u32) texture5->entries->unk8 != 0U)) {
            texListRelease(texture5, 0);
        }
        if (animation != 0) {
            memFreeField(animation);
        }
        work->taskPool = 0;
        work->effectData = 0;
        work->unk25C = 0;
        effClearTaskCallback(task);
        return;
    }
}

/* NON_MATCHING: effSmoke2ParticleTask - pass 1: typed particle state and unsigned cleanup index change allocation; all states reviewed. */
void effSmoke2ParticleTask(EffectTask *task) {
    EffectMatrix matrix;
    EffectVec viewPosition;
    EffectVec origin;
    EffectScreen screenPosition;
    f32 speed;
    f32 screenMinimum;
    f32 screenRadius;
    f32 parentScaleX;
    f32 parentScaleY;
    f32 parentScaleZ;
    s32 fadeInFrames;
    s32 currentTextureFrame;
    s32 textureFrameIndex;
    s32 textureFrameCount;
    s32 currentAge;
    s32 age;
    s32 lifetime;
    s32 fadeOutFrames;
    s32 hidden;
    u16 *remainingChildCount;
    u16 *childCount;
    u16 *cleanupChildCount;
    u16 frameId;
    u16 textureFrame;
    u8 state;
    EffectTexture *texture2;
    EffectParticle *particle;
    EffectWork *work;
    EffectTask *parentTask;
    EffectTexture *texture3;
    EffectScript *script2;
    EffectTexture *texture4;
    EffectWork *parentWork;

    parentTask = task->parent;
    work = task->work;
    particle = work->effectData;
    if (parentTask->flags & 0x40) {
        task->state = 0xFFU;
    } else {
        parentWork = parentTask->work;
        fldEnvUpdateActorVisibility(parentWork);
    }
    if (task->flags & 0x20) {
        task->state = 0xFFU;
    }
    state = task->state;
    switch ((s32) state) {                        /* irregular */
    case 0x0:
        task->priority = 0xFB;
        work->worldPositionX = (f32) parentWork->worldPositionX;
        work->worldPositionY = (f32) parentWork->worldPositionY;
        work->worldPositionZ = (f32) parentWork->worldPositionZ;
        work->worldRotationX = (s32) parentWork->worldRotationX;
        work->worldRotationY = (s32) parentWork->worldRotationY;
        work->worldRotationZ = (s32) parentWork->worldRotationZ;
        particle->offsetX = (f32) (work->positionX - work->worldPositionX);
        particle->offsetY = (f32) (work->positionY - work->worldPositionY);
        particle->offsetZ = (f32) (work->positionZ - work->worldPositionZ);
        childCount = particle->childCount;
        *childCount += 1;
        texture2 = particle->texture;
        if (texture2 != 0) {
            work->texture = texture2;
        }
        if ((s32) particle->fadeInFrames > 0) {
            work->alphaOffset = (f32) lbl_80348E34;
        } else {
            work->alphaOffset = (f32) lbl_80348DF0;
        }
        work->scaleX = (f32) parentWork->scaleX;
        work->scaleY = (f32) parentWork->scaleY;
        work->scaleZ = (f32) parentWork->scaleZ;
        work->flags = (s32) (work->flags | 0x1000);
        work->drawFlags = 3;
        work->unk16E = 1;
        task->state = 1U;
        /* fallthrough */
    case 0x1:
        if (parentWork->config->parameters->unk44.s <= -1) {
            work->worldPositionX = (f32) parentWork->worldPositionX;
            work->worldPositionY = (f32) parentWork->worldPositionY;
            work->worldPositionZ = (f32) parentWork->worldPositionZ;
            work->worldRotationX = (s32) parentWork->worldRotationX;
            work->worldRotationY = (s32) parentWork->worldRotationY;
            work->worldRotationZ = (s32) parentWork->worldRotationZ;
        }
        texture3 = work->texture;
        if (texture3 != 0) {
            fn_80299040(texture3);
            if ((u32) particle->textureFrames != 0U) {
                textureFrame = effGetTextureFrameId(particle->textureFrames, particle->textureFrameIndex, particle->textureFrameCount);
                frameId = textureFrame;
                texture4 = work->texture;
                if (frameId < (u32) texture4->count) {
                    fn_80298FE4((s32) frameId);
                } else {
                    debugPrintf(lbl_802B10FC, frameId, texture4);
                }
            } else {
                fn_80298FE4(0);
            }
        }
        age = particle->age;
        fadeInFrames = particle->fadeInFrames;
        if (age < fadeInFrames) {
            work->alphaOffset = (f32) (((lbl_80348DE0 / (f32) fadeInFrames) * (f32) age) + lbl_80348E34);
        } else if (age == fadeInFrames) {
            work->alphaOffset = (f32) lbl_80348DF0;
        } else {
            fadeOutFrames = particle->fadeOutFrames;
            lifetime = particle->lifetime;
            if (age > (s32) (EffectSubWord(lifetime, fadeOutFrames))) {
                work->alphaOffset = (f32) (((lbl_80348DE0 / (f32) fadeOutFrames) * (f32) (EffectSubWord(lifetime, age))) + lbl_80348E34);
            } else if (age == lifetime) {
                work->alphaOffset = (f32) lbl_80348E34;
            }
        }
        script2 = parentWork->script;
        if (script2 != 0) {
            hidden = script2->hidden;
        } else {
            hidden = 1;
        }
        if (hidden == 0) {
            if ((s32) work->drawSuppressed == 0) {
                njUnitMatrix(&matrix);
                njRotateXYZ(&matrix, work->worldRotationX, work->worldRotationY, work->worldRotationZ);
                njCalcPoint(&matrix, &particle->offsetX, &work->positionX);
                work->positionX = (f32) (work->positionX + work->worldPositionX);
                work->positionY = (f32) (work->positionY + work->worldPositionY);
                work->positionZ = (f32) (work->positionZ + work->worldPositionZ);
            }
            screenRadius = effCalcScaledModelRadius(7, mldGetChunkPayload(work->model), &work->scaleX);
            njProjectScreen(0, &work->positionX, &screenPosition);
            screenPosition.x = effScreenPlace(screenPosition.x);
            njCalcPoint(0, &work->positionX, &viewPosition);
            task->sortDepth = (f32) (lbl_80348E3C + viewPosition.z);
            if (screenPosition.x < (lbl_80348DE8 + screenRadius)) {
                screenMinimum = -screenRadius;
                if ((screenPosition.x > screenMinimum) && (screenPosition.y < (lbl_80348DEC + screenRadius)) && (screenPosition.y > screenMinimum)) {
                    fn_80296EEC(1, 3, 0);
                    if ((u32) particle->textureFrames != 0U) {
                        actorDrawTextureRange(work, effGetTextureFrameId(particle->textureFrames, particle->textureFrameIndex, particle->textureFrameCount), work->texture->count);
                    } else {
                        actorDrawTextureRange(work, 0U, work->texture->count);
                    }
                    fn_80296EEC(1, 3, 1);
                }
            }
        }
        origin.x = lbl_802B103C.x;
        origin.y = lbl_802B103C.y;
        origin.z = lbl_802B103C.z;
        particle->offsetY = (f32) ((particle->speed * njCos((s32)((lbl_80348E18 * (f32) particle->launchAngleDegrees)))) + particle->offsetY);
        vecExtendFromOrigin(&particle->offsetX, &origin, (particle->speed * njSin((s32)((lbl_80348E18 * (f32) particle->launchAngleDegrees)))));
        speed = particle->speed;
        particle->speed = (f32) (speed + particle->acceleration);
        vecRotateXZAroundPoint(&particle->offsetX, &origin, particle->orbitAngle);
        particle->orbitAngle = (s32) (EffectAddWord(particle->orbitAngle, particle->orbitStep));
        parentScaleX = parentWork->scaleX;
        work->scaleX = (f32) (work->scaleX + ((parentScaleX * particle->scaleFactor) - parentScaleX));
        parentScaleY = parentWork->scaleY;
        work->scaleY = (f32) (work->scaleY + ((parentScaleY * particle->scaleFactor) - parentScaleY));
        parentScaleZ = parentWork->scaleZ;
        work->scaleZ = (f32) (work->scaleZ + ((parentScaleZ * particle->scaleFactor) - parentScaleZ));
        if (work->scaleX < lbl_80348DF0) {
            work->scaleX = (f32) lbl_80348DF0;
        }
        if (work->scaleY < lbl_80348DF0) {
            work->scaleY = (f32) lbl_80348DF0;
        }
        if (work->scaleZ < lbl_80348DF0) {
            work->scaleZ = (f32) lbl_80348DF0;
        }
        if (((s32) particle->textureFrameTimer == 0) && (textureFrameIndex = particle->textureFrameIndex, ((textureFrameIndex < (s32) particle->textureFrameCount) != 0))) {
            particle->textureFrameIndex = (s32) (EffectAddWord(textureFrameIndex, 1U));
            if (((s32) particle->textureFrameIndex == (s32) particle->textureFrameCount) && ((s32) particle->loopTexture == 1)) {
                particle->textureFrameIndex = 0;
            }
            if ((s32) particle->textureFrameIndex < (s32) particle->textureFrameCount) {
                particle->textureFrameTimer = (s32) (EffectSubWord(effGetTextureFrameDuration(particle->textureFrames, particle->textureFrameIndex, particle->textureFrameCount), 1U));
            }
        } else if ((s32) particle->textureFrameIndex != (s32) particle->textureFrameCount) {
            particle->textureFrameTimer = (s32) (EffectSubWord(particle->textureFrameTimer, 1U));
        }
        currentTextureFrame = particle->textureFrameIndex;
        textureFrameCount = particle->textureFrameCount;
        if ((currentTextureFrame == textureFrameCount) && (currentTextureFrame > 0)) {
            particle->textureFrameIndex = (s32) (EffectSubWord(textureFrameCount, 1U));
        }
        currentAge = particle->age;
        if (currentAge == (s32) particle->lifetime) {
            task->state = 2U;
            return;
        }
        particle->age = (s32) (EffectAddWord(currentAge, 1U));
        return;
    case 0x2:
        cleanupChildCount = particle->childCount;
        *cleanupChildCount -= 1;
        remainingChildCount = particle->childCount;
        if ((u16)*remainingChildCount == 0xFFFFU) {
            *remainingChildCount = 0;
        }
        taskPoolReleaseSlot(parentWork->taskPool, (s32) work->poolIndex);
        /* fallthrough */
    case 0xFF:
        if (particle != 0) {
            memFreeField(particle);
        }
        work->taskPool = 0;
        work->effectData = 0;
        work->unk25C = 0;
        effClearTaskCallback(task);
        return;
    }
}

/* NON_MATCHING: effSmokeParticleTask - pass 1: typed particle state changes allocation; all states reviewed. */
void effSmokeParticleTask(EffectTask *task) {
    EffectMatrix matrix;
    EffectVec origin;
    f32 positionZ;
    f32 parentScaleX;
    f32 parentScaleY;
    f32 parentScaleZ;
    s32 fadeInFrames;
    s32 currentTextureFrame;
    s32 textureFrameIndex;
    s32 textureFrameCount;
    s32 currentAge;
    s32 age;
    s32 lifetime;
    s32 fadeOutFrames;
    s32 hidden;
    u16 *remainingChildCount;
    u16 *childCount;
    u16 *cleanupChildCount;
    u8 state;
    EffectTexture *texture2;
    EffectParticle *particle;
    EffectWork *work;
    EffectTask *parentTask;
    EffectTexture *texture3;
    EffectTexture *texture4;
    EffectScript *script2;
    EffectTexture *texture5;
    EffectAngles *originRotation2;
    EffectVec *origin2;
    EffectWork *parentWork;

    parentTask = task->parent;
    work = task->work;
    particle = work->effectData;
    if (parentTask->flags & 0x40) {
        task->state = 0xFFU;
    } else {
        parentWork = parentTask->work;
    }
    if (task->flags & 0x20) {
        task->state = 0xFFU;
    }
    state = task->state;
    switch ((s32) state) {                        /* irregular */
    case 0x0:
        task->priority = 0xFB;
        particle->offsetX = (f32) (work->positionX - particle->origin->x);
        particle->offsetY = (f32) (work->positionY - particle->origin->y);
        particle->offsetZ = (f32) (work->positionZ - particle->origin->z);
        childCount = particle->childCount;
        *childCount += 1;
        texture2 = particle->texture;
        if (texture2 != 0) {
            work->texture = texture2;
        } else {
            work->texture = eff_getTexture(work);
            particle->texture = (void *) work->texture;
        }
        texture3 = work->texture;
        if (texture3 != 0) {
            texLoadTexList(texture3);
        }
        if ((s32) particle->fadeInFrames > 0) {
            work->alphaOffset = (f32) lbl_80348E34;
        } else {
            work->alphaOffset = (f32) lbl_80348DF0;
        }
        work->scaleX = (f32) parentWork->scaleX;
        work->scaleY = (f32) parentWork->scaleY;
        work->scaleZ = (f32) parentWork->scaleZ;
        work->drawFlags = (u16)(work->drawFlags & 0xFF00);
        work->drawFlags = (u16)(work->drawFlags | 1);
        task->state = 1U;
        /* fallthrough */
    case 0x1:
        texture4 = work->texture;
        if (texture4 != 0) {
            fn_80299040(texture4);
            if ((u32) particle->textureFrames != 0U) {
                fn_80298FE4(effGetTextureFrameId(particle->textureFrames, particle->textureFrameIndex, particle->textureFrameCount));
            } else {
                fn_80298FE4(0);
            }
        }
        age = particle->age;
        fadeInFrames = particle->fadeInFrames;
        if (age < fadeInFrames) {
            work->alphaOffset = (f32) (((lbl_80348DE0 / (f32) fadeInFrames) * (f32) age) + lbl_80348E34);
        } else if (age == fadeInFrames) {
            work->alphaOffset = (f32) lbl_80348DF0;
        } else {
            fadeOutFrames = particle->fadeOutFrames;
            lifetime = particle->lifetime;
            if (age > (s32) (EffectSubWord(lifetime, fadeOutFrames))) {
                work->alphaOffset = (f32) (((lbl_80348DE0 / (f32) fadeOutFrames) * (f32) (EffectSubWord(lifetime, age))) + lbl_80348E34);
            } else if (age == lifetime) {
                work->alphaOffset = (f32) lbl_80348E34;
            }
        }
        script2 = parentWork->script;
        if (script2 != 0) {
            hidden = script2->hidden;
        } else {
            hidden = 1;
        }
        if (hidden == 0) {
            njUnitMatrix(&matrix);
            originRotation2 = particle->originRotation;
            njRotateXYZ(&matrix, originRotation2->x, originRotation2->y, originRotation2->z);
            njCalcPoint(&matrix, &particle->offsetX, &work->positionX);
            work->positionX = (f32) (work->positionX + particle->origin->x);
            work->positionY = (f32) (work->positionY + particle->origin->y);
            origin2 = particle->origin;
            positionZ = work->positionZ;
            work->positionZ = (f32) (positionZ + origin2->z);
            effCopyCameraAnglesMasked(&work->positionX, &work->rotationX, 3);
            if ((u32) particle->textureFrames != 0U) {
                actorDrawTextureRange(work, effGetTextureFrameId(particle->textureFrames, particle->textureFrameIndex, particle->textureFrameCount), work->texture->count);
            } else {
                actorDrawTextureRange(work, 0U, work->texture->count);
            }
        }
        origin.x = lbl_802B1018.x;
        origin.y = lbl_802B1018.y;
        origin.z = lbl_802B1018.z;
        particle->offsetY = (f32) ((particle->speed * njCos((s32)((lbl_80348E18 * (f32) particle->launchAngleDegrees)))) + particle->offsetY);
        vecExtendFromOrigin(&particle->offsetX, &origin, (particle->speed * njSin((s32)((lbl_80348E18 * (f32) particle->launchAngleDegrees)))));
        particle->speed = (f32) (particle->speed + particle->acceleration);
        particle->unk34 = (s32) (EffectAddWord(particle->unk34, particle->unk38));
        parentScaleX = parentWork->scaleX;
        work->scaleX = (f32) (work->scaleX + ((parentScaleX * particle->scaleFactor) - parentScaleX));
        parentScaleY = parentWork->scaleY;
        work->scaleY = (f32) (work->scaleY + ((parentScaleY * particle->scaleFactor) - parentScaleY));
        parentScaleZ = parentWork->scaleZ;
        work->scaleZ = (f32) (work->scaleZ + ((parentScaleZ * particle->scaleFactor) - parentScaleZ));
        if (work->scaleX < lbl_80348DF0) {
            work->scaleX = (f32) lbl_80348DF0;
        }
        if (work->scaleY < lbl_80348DF0) {
            work->scaleY = (f32) lbl_80348DF0;
        }
        if (work->scaleZ < lbl_80348DF0) {
            work->scaleZ = (f32) lbl_80348DF0;
        }
        if (((s32) particle->textureFrameTimer == 0) && (textureFrameIndex = particle->textureFrameIndex, ((textureFrameIndex < (s32) particle->textureFrameCount) != 0))) {
            particle->textureFrameIndex = (s32) (EffectAddWord(textureFrameIndex, 1U));
            if (((s32) particle->textureFrameIndex == (s32) particle->textureFrameCount) && ((s32) particle->loopTexture == 1)) {
                particle->textureFrameIndex = 0;
            }
            if ((s32) particle->textureFrameIndex < (s32) particle->textureFrameCount) {
                particle->textureFrameTimer = (s32) (EffectSubWord(effGetTextureFrameDuration(particle->textureFrames, particle->textureFrameIndex, particle->textureFrameCount), 1U));
            }
        } else if ((s32) particle->textureFrameIndex != (s32) particle->textureFrameCount) {
            particle->textureFrameTimer = (s32) (EffectSubWord(particle->textureFrameTimer, 1U));
        }
        currentTextureFrame = particle->textureFrameIndex;
        textureFrameCount = particle->textureFrameCount;
        if ((currentTextureFrame == textureFrameCount) && (currentTextureFrame > 0)) {
            particle->textureFrameIndex = (s32) (EffectSubWord(textureFrameCount, 1U));
        }
        currentAge = particle->age;
        if (currentAge == (s32) particle->lifetime) {
            task->state = 2U;
            return;
        }
        particle->age = (s32) (EffectAddWord(currentAge, 1U));
        return;
    case 0x2:
        cleanupChildCount = particle->childCount;
        *cleanupChildCount -= 1;
        remainingChildCount = particle->childCount;
        if ((u16)*remainingChildCount == 0xFFFFU) {
            *remainingChildCount = 0;
        }
        /* fallthrough */
    case 0xFF:
        texture5 = work->texture;
        if ((texture5 != 0) && ((u32) texture5->entries->unk8 != 0U)) {
            texListRelease(texture5, 0);
        }
        if (particle != 0) {
            memFreeField(particle);
        }
        work->taskPool = 0;
        work->effectData = 0;
        work->unk25C = 0;
        effClearTaskCallback(task);
        return;
    }
}

/* NON_MATCHING: eff_Sprite2D - pass 1: typed quad/color interpolation changes allocation and literal order; all states reviewed. */
void eff_Sprite2D(EffectTask *task) {
    EffectRenderState renderState;
    u8 blendAlpha;
    f32 depth;
    f32 fadeStep;
    f64 fadeCalculation;
    s16 scrollU;
    s16 wrappedScrollU;
    s16 currentScrollV;
    s16 wrappedScrollV;
    s16 interpolationFrame;
    s16 positionInterpolationFrame;
    s16 age;
    s16 interpolationDelayFrame;
    s16 scrollInterpolationFrame;
    s16 currentAge;
    s16 colorInterpolationFrame;
    s16 scrollV;
    s16 scrollStepV;
    s16 scrollStepU;
    s32 textureFrameIndex;
    s32 textureFrameCount;
    s32 frameCount;
    s32 triangle;
    s32 drawFlags;
    s32 nextTextureFrame;
    s32 verticesRemaining;
    s32 parameterFlags;
    s32 hidden;
    s32 shipBattleScene;
    u8 vertexAlpha;
    u16 savedDrawFlags;
    EffectParameters *parameters2;
    EffectParameters *parameters3;
    EffectParameters *parameters4;
    EffectParameters *parameters5;
    EffectParameters *parameters6;
    EffectParameters *parameters7;
    EffectParameters *parameters8;
    EffectParameters *parameters9;
    EffectParameters *parameters10;
    EffectParameters *parameters11;
    EffectParameters *parameters12;
    EffectParameters *parameters13;
    EffectParameters *parameters14;
    EffectParameters *parameters15;
    EffectParameters *parameters16;
    EffectParameters *parameters17;
    EffectParameters *parameters18;
    EffectParameters *parameters19;
    EffectParameters *parameters20;
    EffectParameters *parameters21;
    EffectParameters *parameters22;
    EffectParameters *parameters23;
    EffectParameters *parameters24;
    EffectParameters *parameters25;
    EffectParameters *parameters26;
    EffectParameters *parameters27;
    EffectParameters *parameters28;
    EffectParameters *parameters29;
    u32 cycleFrames;
    u32 fadeInFrames;
    u32 lifetime;
    u32 fadeOutFrames;
    u32 interpolationFrames;
    u8 state;
    EffectTexture *texture2;
    EffectTexture *texture3;
    EffectQuad *quad2;
    EffectQuad *quad;
    EffectWork *work;
    EffectScript *script2;
    EffectScript *script3;
    EffectQuadVertex *vertex;

    work = task->work;
    work->unk172 = 0;
    work->unk170 = 0;
    if (task->flags & 0x20) {
        task->state = 0xFF;
    }
    state = task->state;
    switch ((s32) state) {                        /* irregular */
    case 0x0:
        task->priority = 0xFA;
        work->scriptEnabled = 1;
        if ((u32) work->config->parameters->wordCount.u < 0x42U) {
            task->state = 4;
            return;
        }
        work->cycleComplete = 0;
        work->needsReset = 1U;
        work->childCount = 0;
        work->unk22E = 0;
        work->unk206 = 0;
        work->unk204 = 0;
        work->unk202 = 0;
        work->unk200 = 0;
        work->scrollV = 0;
        work->scrollU = 0;
        work->unk218 = 0;
        work->unk1FC = 0;
        work->unk25C = memCallocField(1, 0x44U);
        work->texture = eff_getTexture(work);
        texture2 = work->texture;
        if (texture2 != 0) {
            texLoadTexList(texture2);
        }
        scptTskInit(task);
        scptTskSetActorCallback(work, 0, effScriptDrawNoOp);
        scptTskSetActorCallback(work, 0xD, effFinishEffectCycle);
        script3 = work->script;
        if (script3 != 0) {
            script3->hidden = 0;
        }
        task->sortDepth = (-0.03125f * (f32) work->config->parameters->unk54.u) + -1.5f;
        task->state = 1;
    case 0x1:
        scptTskUpdateActor(work);
        return;
    case 0x2:
        quad = work->unk25C;
        if ((s32) work->needsReset == 1) {
            work->cycleComplete = 0;
            work->needsReset = 1U;
            work->childCount = 0;
            work->unk22E = 0;
            work->unk206 = 0;
            work->unk204 = 0;
            work->unk202 = 0;
            work->unk200 = 0;
            work->scrollV = 0;
            work->scrollU = 0;
            work->unk218 = 0;
            work->unk1FC = 0;
            work->needsReset = 0U;
        }
        age = work->unk1FC;
        parameters3 = work->config->parameters;
        fadeInFrames = parameters3->unk40.u;
        if ((u32) age < fadeInFrames) {
            fadeCalculation = lbl_80348E08;
            fadeStep = lbl_80348DE0 / (f32) fadeInFrames;
            work->alphaOffset = (f32) ((fadeStep * (f32) age) + lbl_80348E34);
        } else if ((u32) age == fadeInFrames) {
            work->alphaOffset = (f32) lbl_80348DF0;
        } else {
            fadeOutFrames = parameters3->unk48.u;
            lifetime = parameters3->unk44.u;
            if (((u32) age > (u32) (EffectSubWord(lifetime, fadeOutFrames))) && (lifetime != 0U)) {
                fadeStep = (f32) lbl_80348E00;
                fadeCalculation = (f64) (lbl_80348DE0 / (f32) fadeOutFrames);
                work->alphaOffset = (f32) (((f32) fadeCalculation * (f32) (lifetime - age)) + lbl_80348E34);
            } else if ((u32) age == lifetime) {
                work->alphaOffset = (f32) lbl_80348E34;
            }
        }
        if (work->texture != 0) {
            if (((u16)work->unk234 == 0) && (nextTextureFrame = work->unk218, ((nextTextureFrame < effCountTextureFrameEntries(work, 0x41)) != 0))) {
                work->unk218 = (s32) (EffectAddWord(nextTextureFrame, 1U));
                if (((s32) work->unk218 == effCountTextureFrameEntries(work, 0x41)) && ((u32) work->config->parameters->unk34.u == 1U)) {
                    work->unk218 = 0;
                }
                if ((s32) work->unk218 < effCountTextureFrameEntries(work, 0x41)) {
                    textureFrameCount = effCountTextureFrameEntries(work, 0x41);
                    work->unk234 = (u16)(EffectSubWord(effGetTextureFrameDuration(effGetParameterWord(work, 0x41), work->unk218, textureFrameCount), 1U));
                }
            } else if ((s32) work->unk218 != effCountTextureFrameEntries(work, 0x41)) {
                work->unk234 = (u16)(work->unk234 - 1);
            }
            textureFrameIndex = work->unk218;
            if ((textureFrameIndex == effCountTextureFrameEntries(work, 0x41)) && (textureFrameIndex > 0)) {
                work->unk218 = (s32) (EffectSubWord(effCountTextureFrameEntries(work, 0x41), 1U));
            }
        }
        parameters4 = work->config->parameters;
        if ((u32) parameters4->unk28.u == 1U) {
            quad->vertices[0].x = (f32) lbl_80348DF0;
            quad->vertices[0].y = (f32) lbl_80348DF0;
            quad->vertices[1].x = (f32) lbl_80348DE8;
            quad->vertices[1].y = (f32) lbl_80348DF0;
            quad->vertices[2].x = (f32) lbl_80348DE8;
            quad->vertices[2].y = (f32) lbl_80348DEC;
            quad->vertices[3].x = (f32) lbl_80348DF0;
            quad->vertices[3].y = (f32) lbl_80348DEC;
        } else {
            quad->vertices[0].x = (f32) parameters4->unk58.f;
            quad->vertices[0].y = (f32) work->config->parameters->unk5C.f;
            quad->vertices[1].x = (f32) work->config->parameters->unk6C.f;
            quad->vertices[1].y = (f32) work->config->parameters->unk70.f;
            quad->vertices[2].x = (f32) work->config->parameters->unk80.f;
            quad->vertices[2].y = (f32) work->config->parameters->unk84.f;
            quad->vertices[3].x = (f32) work->config->parameters->unk94.f;
            quad->vertices[3].y = (f32) work->config->parameters->unk98.f;
            parameters13 = work->config->parameters;
            if (EffectSignedHalf(work->unk200) >= EffectSignedHalf(parameters13->unkA8.u)) {
                positionInterpolationFrame = work->unk202;
                if (positionInterpolationFrame != 0) {
                    quad->vertices[0].x = (f32) (((f32) positionInterpolationFrame * ((parameters13->unkB8.f - parameters13->unk58.f) / (f32) parameters13->unkAC.u)) + quad->vertices[0].x);
                    parameters14 = work->config->parameters;
                    quad->vertices[0].y = (f32) (((f32) work->unk202 * ((parameters14->unkBC.f - parameters14->unk5C.f) / (f32) parameters14->unkAC.u)) + quad->vertices[0].y);
                    parameters15 = work->config->parameters;
                    quad->vertices[1].x = (f32) (((f32) work->unk202 * ((parameters15->unkCC.f - parameters15->unk6C.f) / (f32) parameters15->unkAC.u)) + quad->vertices[1].x);
                    parameters16 = work->config->parameters;
                    quad->vertices[1].y = (f32) (((f32) work->unk202 * ((parameters16->unkD0.f - parameters16->unk70.f) / (f32) parameters16->unkAC.u)) + quad->vertices[1].y);
                    parameters17 = work->config->parameters;
                    quad->vertices[2].x = (f32) (((f32) work->unk202 * ((parameters17->unkE0.f - parameters17->unk80.f) / (f32) parameters17->unkAC.u)) + quad->vertices[2].x);
                    parameters18 = work->config->parameters;
                    quad->vertices[2].y = (f32) (((f32) work->unk202 * ((parameters18->unkE4.f - parameters18->unk84.f) / (f32) parameters18->unkAC.u)) + quad->vertices[2].y);
                    parameters8 = work->config->parameters;
                    quad->vertices[3].x = (f32) (((f32) work->unk202 * ((parameters8->unkF4.f - parameters8->unk94.f) / (f32) parameters8->unkAC.u)) + quad->vertices[3].x);
                    parameters9 = work->config->parameters;
                    quad->vertices[3].y = (f32) (((f32) work->unk202 * ((parameters9->unkF8.f - parameters9->unk98.f) / (f32) parameters9->unkAC.u)) + quad->vertices[3].y);
                }
            }
        }
        if ((u32) work->config->parameters->unk2C.u == 2U) {
            quad->vertices[1].x = (f32) quad->vertices[2].x;
            quad->vertices[1].y = (f32) quad->vertices[0].y;
            quad->vertices[3].x = (f32) quad->vertices[0].x;
            quad->vertices[3].y = (f32) quad->vertices[2].y;
        }
        quad->vertices[0].x = (f32) ((1.1f * (quad->vertices[0].x - 320.0f)) + 320.0f);
        quad->vertices[1].x = (f32) ((1.1f * (quad->vertices[1].x - 320.0f)) + 320.0f);
        quad->vertices[2].x = (f32) ((1.1f * (quad->vertices[2].x - 320.0f)) + 320.0f);
        quad->vertices[3].x = (f32) ((1.1f * (quad->vertices[3].x - 320.0f)) + 320.0f);
#ifdef PORT_GUEST
        {
            f32 rows[4];
            s32 corner;
            for (corner = 0; corner < 4; corner++) rows[corner] = quad->vertices[corner].y;
            effScreenReach(&quad->vertices[0].x, &quad->vertices[1].x, &quad->vertices[2].x, &quad->vertices[3].x, rows,
                           work->config->parameters->unk2C.u == 1U);
        }
#endif
        parameters5 = work->config->parameters;
        if ((u32) parameters5->unk3C.u == 1U) {
            quad->vertices[0].color.r = (u8)parameters5->unk60.u;
            quad->vertices[0].color.g = (u8)work->config->parameters->unk64.u;
            quad->vertices[0].color.b = (u8)work->config->parameters->unk68.u;
            quad->vertices[1].color.r = (u8)work->config->parameters->unk74.u;
            quad->vertices[1].color.g = (u8)work->config->parameters->unk78.u;
            quad->vertices[1].color.b = (u8)work->config->parameters->unk7C.u;
            quad->vertices[2].color.r = (u8)work->config->parameters->unk88.u;
            quad->vertices[2].color.g = (u8)work->config->parameters->unk8C.u;
            quad->vertices[2].color.b = (u8)work->config->parameters->unk90.u;
            quad->vertices[3].color.r = (u8)work->config->parameters->unk9C.u;
            quad->vertices[3].color.g = (u8)work->config->parameters->unkA0.u;
            quad->vertices[3].color.b = (u8)work->config->parameters->unkA4.u;
            parameters19 = work->config->parameters;
            if (EffectSignedHalf(work->unk200) >= EffectSignedHalf(parameters19->unkA8.u)) {
                colorInterpolationFrame = work->unk202;
                if (colorInterpolationFrame != 0) {
                    quad->vertices[0].color.r = (u8)(s32)((((f32) colorInterpolationFrame * ((f32) ((u8)parameters19->unkC0.u - (u8)parameters19->unk60.u) / (f32) parameters19->unkAC.u)) + (f32) quad->vertices[0].color.r));
                    parameters20 = work->config->parameters;
                    quad->vertices[0].color.g = (u8)(s32)((((f32) work->unk202 * ((f32) ((u8)parameters20->unkC4.u - (u8)parameters20->unk64.u) / (f32) parameters20->unkAC.u)) + (f32) quad->vertices[0].color.g));
                    parameters22 = work->config->parameters;
                    quad->vertices[0].color.b = (u8)(s32)((((f32) work->unk202 * ((f32) ((u8)parameters22->unkC8.u - (u8)parameters22->unk68.u) / (f32) parameters22->unkAC.u)) + (f32) quad->vertices[0].color.b));
                    parameters23 = work->config->parameters;
                    quad->vertices[1].color.r = (u8)(s32)((((f32) work->unk202 * ((f32) ((u8)parameters23->unkD4.u - (u8)parameters23->unk74.u) / (f32) parameters23->unkAC.u)) + (f32) quad->vertices[1].color.r));
                    parameters24 = work->config->parameters;
                    quad->vertices[1].color.g = (u8)(s32)((((f32) work->unk202 * ((f32) ((u8)parameters24->unkD8.u - (u8)parameters24->unk78.u) / (f32) parameters24->unkAC.u)) + (f32) quad->vertices[1].color.g));
                    parameters25 = work->config->parameters;
                    quad->vertices[1].color.b = (u8)(s32)((((f32) work->unk202 * ((f32) ((u8)parameters25->unkDC.u - (u8)parameters25->unk7C.u) / (f32) parameters25->unkAC.u)) + (f32) quad->vertices[1].color.b));
                    parameters26 = work->config->parameters;
                    quad->vertices[2].color.r = (u8)(s32)((((f32) work->unk202 * ((f32) ((u8)parameters26->unkE8.u - (u8)parameters26->unk88.u) / (f32) parameters26->unkAC.u)) + (f32) quad->vertices[2].color.r));
                    parameters27 = work->config->parameters;
                    quad->vertices[2].color.g = (u8)(s32)((((f32) work->unk202 * ((f32) ((u8)parameters27->unkEC.u - (u8)parameters27->unk8C.u) / (f32) parameters27->unkAC.u)) + (f32) quad->vertices[2].color.g));
                    parameters28 = work->config->parameters;
                    quad->vertices[2].color.b = (u8)(s32)((((f32) work->unk202 * ((f32) ((u8)parameters28->unkF0.u - (u8)parameters28->unk90.u) / (f32) parameters28->unkAC.u)) + (f32) quad->vertices[2].color.b));
                    parameters29 = work->config->parameters;
                    quad->vertices[3].color.r = (u8)(s32)((((f32) work->unk202 * ((f32) ((u8)parameters29->unkFC.u - (u8)parameters29->unk9C.u) / (f32) parameters29->unkAC.u)) + (f32) quad->vertices[3].color.r));
                    parameters21 = work->config->parameters;
                    quad->vertices[3].color.g = (u8)(s32)((((f32) work->unk202 * ((f32) ((u8)parameters21->unk100.u - (u8)parameters21->unkA0.u) / (f32) parameters21->unkAC.u)) + (f32) quad->vertices[3].color.g));
                    parameters6 = work->config->parameters;
                    quad->vertices[3].color.b = (u8)(s32)((((f32) work->unk202 * ((f32) ((u8)parameters6->unk104.u - (u8)parameters6->unkA4.u) / (f32) parameters6->unkAC.u)) + (f32) quad->vertices[3].color.b));
                }
            }
        } else {
            quad->vertices[0].color.b = 0xFFU;
            quad->vertices[0].color.g = 0xFFU;
            quad->vertices[0].color.r = 0xFFU;
            quad->vertices[1].color.b = 0xFFU;
            quad->vertices[1].color.g = 0xFFU;
            quad->vertices[1].color.r = 0xFFU;
            quad->vertices[2].color.b = 0xFFU;
            quad->vertices[2].color.g = 0xFFU;
            quad->vertices[2].color.r = 0xFFU;
            quad->vertices[3].color.b = 0xFFU;
            quad->vertices[3].color.g = 0xFFU;
            quad->vertices[3].color.r = 0xFFU;
        }
        vertex = &quad->vertices[0];
        vertexAlpha = (u8)(s32)((lbl_80348DE4 * (lbl_80348DE0 + work->alphaOffset)));
        quad->vertices[3].color.a = vertexAlpha;
        quad->vertices[2].color.a = vertexAlpha;
        quad->vertices[1].color.a = vertexAlpha;
        quad->vertices[0].color.a = vertexAlpha;
        verticesRemaining = 4;
        do {
            if ((u32) work->config->parameters->unk30.u == 3U) {
                vertex->color.r = (u8)(s32)(((f32) vertex->color.r * (lbl_80348DE0 + work->alphaOffset)));
                vertex->color.g = (u8)(s32)(((f32) vertex->color.g * (lbl_80348DE0 + work->alphaOffset)));
                vertex->color.b = (u8)(s32)(((f32) vertex->color.b * (lbl_80348DE0 + work->alphaOffset)));
            }
            vertex++;
            verticesRemaining -= 1;
        } while (verticesRemaining != 0);
        if ((u32) work->config->parameters->unk24.u == 1U) {
            quad->texture = work->texture;
        } else {
            quad->texture = 0;
        }
        frameCount = effCountTextureFrameEntries(work, 0x41);
        quad->textureFrame = effGetTextureFrameId(effGetParameterWord(work, 0x41), work->unk218, frameCount);
        quad->scrollU = EffectSignedHalf(work->scrollU);
        parameters7 = work->config->parameters;
        if (parameters7->wordCount.s > 4) {
            parameterFlags = parameters7->unk14.s;
        } else {
            parameterFlags = 0;
        }
        if (parameterFlags & 4) {
            scrollV = -2;
        } else {
            scrollV = work->scrollV;
        }
        quad->scrollV = scrollV;
        quad->alpha = (u8)work->config->parameters->unk38.u;
        if ((u8)quad->alpha > 0x64U) {
            quad->alpha = 0x64U;
        }
        quad->alpha = (u8)(s32)((lbl_80348DE4 * ((f32) quad->alpha / 100.0f)));
        blendAlpha = quad->alpha;
        drawStateInitDefault(&renderState);
        setBlendModeFactors(&renderState, work->config->parameters->unk30.u, &blendAlpha);
        quad->alpha = blendAlpha;
        renderState.renderMode = work->renderMode;
        parameters2 = work->config->parameters;
        depth = (-0.03125f * (f32) parameters2->unk54.u) + -1.5f;
        if (depth < -2.0f) {
            depth = -2.0f;
        }
        script2 = work->script;
        triangle = parameters2->unk2C.u == 1;
        if (script2 != 0) {
            hidden = script2->hidden;
        } else {
            hidden = 1;
        }
        if (hidden == 0) {
            drawStatePush(&renderState);
            fn_80296E4C(0U);
            drawFlags = work->config->parameters->unk18.s;
            if (drawFlags & 0x80000) {
                work->drawFlags = (u16)drawFlags;
                effDrawScreenPolygon(quad, triangle, work->drawFlags, 1, depth);
            } else {
                shipBattleScene = 0;
                if (((s32) lbl_80311AC0.sceneId >= 0x1F4) && ((s32) lbl_80311AC0.sceneId < 0x258)) {
                    shipBattleScene = 1;
                }
                if (((u32) (-shipBattleScene | shipBattleScene) >> 0x1FU) != 0) {
                    savedDrawFlags = work->drawFlags;
                    work->drawFlags = (u16)(savedDrawFlags | 0x5000);
                    effDrawScreenPolygon(quad, triangle, work->drawFlags, 1, depth);
                    work->drawFlags = savedDrawFlags;
                } else {
                    effDrawScreenPolygon(quad, triangle, work->drawFlags, 0, depth);
                }
            }
            drawStatePop(0);
        }
        scptTskUpdateActor(work);
        parameters10 = work->config->parameters;
        scrollStepU = EffectSignedHalf(parameters10->unk4C.u);
        scrollStepV = EffectSignedHalf(parameters10->unk50.u);
        if (EffectSignedHalf(work->unk200) >= EffectSignedHalf(parameters10->unkA8.u)) {
            scrollInterpolationFrame = work->unk202;
            if (scrollInterpolationFrame != 0) {
                interpolationFrames = parameters10->unkAC.u;
                scrollStepU = EffectSignedHalf((s32)((((f32) scrollInterpolationFrame * ((f32) (EffectSignedHalf(parameters10->unkB0.u) - scrollStepU) / (f32) interpolationFrames)) + (f32) scrollStepU)));
                scrollStepV = EffectSignedHalf((s32)((((f32) scrollInterpolationFrame * ((f32) (EffectSignedHalf(parameters10->unkB4.u) - scrollStepV) / (f32) interpolationFrames)) + (f32) scrollStepV)));
            }
        }
        work->scrollU = EffectSignedHalf((work->scrollU + scrollStepU));
        work->scrollV = EffectSignedHalf((work->scrollV + scrollStepV));
        scrollU = work->scrollU;
        if (scrollU < -0x100) {
            work->scrollU = EffectSignedHalf((scrollU + 0x200));
        }
        wrappedScrollU = work->scrollU;
        if (wrappedScrollU > 0xFF) {
            work->scrollU = EffectSignedHalf((wrappedScrollU - 0x200));
        }
        currentScrollV = work->scrollV;
        if (currentScrollV < -0x100) {
            work->scrollV = EffectSignedHalf((currentScrollV + 0x200));
        }
        wrappedScrollV = work->scrollV;
        if (wrappedScrollV > 0xFF) {
            work->scrollV = EffectSignedHalf((wrappedScrollV - 0x200));
        }
        currentAge = work->unk1FC;
        parameters11 = work->config->parameters;
        cycleFrames = parameters11->unk44.u;
        if (((u32) currentAge >= cycleFrames) && (cycleFrames != 0U)) {
            work->unk1FC = 0;
            work->needsReset = 1U;
            task->state = 1;
        } else if ((((u32) currentAge < (u32) parameters11->unk40.u) && (cycleFrames == 0U)) || (cycleFrames != 0U)) {
            work->unk1FC = EffectSignedHalf((work->unk1FC + 1));
        }
        interpolationDelayFrame = work->unk200;
        parameters12 = work->config->parameters;
        if ((u32) interpolationDelayFrame < (u32) parameters12->unkA8.u) {
            work->unk200 = EffectSignedHalf((interpolationDelayFrame + 1));
            return;
        }
        interpolationFrame = work->unk202;
        if ((u32) interpolationFrame < (u32) parameters12->unkAC.u) {
            work->unk202 = EffectSignedHalf((interpolationFrame + 1));
            return;
        }
        return;
    case 0xFF:
    case 0x3:
        quad2 = work->unk25C;
        scptTskReleaseActor(work);
        texture3 = work->texture;
        if ((texture3 != 0) && ((u32) texture3->entries->unk8 != 0U)) {
            texListRelease(texture3, 0);
        }
        if (quad2 != 0) {
            memFreeField(quad2);
        }
        work->taskPool = 0;
        work->effectData = 0;
        work->unk25C = 0;
        mapReleaseTaskRecordAndCollider(task);
        return;
    case 0x4:
        if ((u32) work->config->parameters->wordCount.u >= 0x42U) {
            task->state = 0;
        }
        break;
    }
}

/* [V] E8B0 count<=0 returns incoming R31 without side effects. Both call
* sites below have this work pointer in R31 (B298, B3D4, B62C). */
/* NON_MATCHING: eff_sparcAnim - pass 1: explicit nonpositive allocator return changes control flow; all paths reviewed. */
void eff_sparcAnim(EffectTask *task) {
    EffectTask *childTask;
    s16 spawnCount;
    s32 attachmentMode;
    s32 attachmentState;
    s32 initialPoolCapacity;
    s32 restartPoolCapacity;
    s32 spawnIntervalDivisor;
    s32 restartIntervalDivisor;
    s32 particleCount;
    s32 shipBattleScene;
    u16 spawnInterval;
    u16 spawnTimer;
    EffectParameters *parameters2;
    EffectParameters *parameters3;
    EffectParameters *parameters4;
    EffectParameters *parameters5;
    u32 spawnLimit;
    u8 state;
    EffectTexture *texture2;
    EffectTexture *texture3;
    EffectScript *script;
    EffectWork *parentWork;
    EffectWork *work;
    EffectWork *work2;
    EffectScript *script2;

    work = task->work;
    work->unk172 = 0;
    work->unk170 = 0;
    if (task->flags & 0x20) {
        task->state = 0xFF;
    }
    state = task->state;
    switch ((s32) state) {                        /* irregular */
    case 0x0:
        task->priority = 0xFA;
        work->scriptEnabled = 1;
        if ((u32) work->config->parameters->wordCount.u < 0x32U) {
            task->state = 4;
        } else {
            work->cycleComplete = 0U;
            work->needsReset = 1U;
            work->childCount = 0U;
            work->unk22E = 0U;
            work->unk234 = (u16)(work->config->parameters->unk74.u + 1);
            work->unk1FC = 0;
            parameters5 = work->config->parameters;
            spawnIntervalDivisor = parameters5->unkC0.s;
            if (spawnIntervalDivisor <= 0) {
                spawnIntervalDivisor = 1;
            }
            initialPoolCapacity = EffectMultiplyWord((s32)((f32) ceil((f64) ((f32) (parameters5->unk7C.u + (parameters5->unk80.u + work->unk234)) / (f32) spawnIntervalDivisor))), 2U);
            work->taskPool = initialPoolCapacity > 0 ? effAllocTaskPool(initialPoolCapacity) : (EffectPool *)work;
            work->poolCapacity = (u16)initialPoolCapacity;
            scptTskInit(task);
            script2 = work->script;
            if (script2 != 0) {
                script2->hidden = 0;
                script2->drawCallback = effScriptDrawNoOp;
                script2->cleanupCallback = effFinishEffectCycle;
            }
            parameters2 = work->config->parameters;
            if ((s32)((f32) fabs((f32) parameters2->unk44.s)) == 1) {
                effSetControllerTransform(work, &parameters2->unk24);
            }
            work->texture = eff_getTexture(work);
            texture2 = work->texture;
            if (texture2 != 0) {
                texLoadTexList(texture2);
            }
            task->state = 1;
        case 0x1:
            shipBattleScene = 0;
            if (((s32) lbl_80311AC0.sceneId >= 0x1F4) && ((s32) lbl_80311AC0.sceneId < 0x258)) {
                shipBattleScene = 1;
            }
            if (((u32) (-shipBattleScene | shipBattleScene) >> 0x1FU) == 0) {
                scptTskUpdateActor(work);
            }
        }
        break;
    case 0x2:
        script = work->script;
        if ((u8) work->needsReset != 0) {
            parameters3 = work->config->parameters;
            attachmentMode = (s32)((f32) fabs((f32) parameters3->unk44.s));
            if (attachmentMode == 1) {
                effSetControllerTransform(work, &parameters3->unk24);
            } else if ((attachmentMode == 0) && ((attachmentState = script->attachmentState, ((attachmentState == 1) != 0)) || (attachmentState == 3))) {
                if ((u8) work->needsReset == 0) {
                    script->attachmentState = 2;
                    attachWorkToTargetNode(work);
                }
                script->attachmentState = 0;
                work->localTransform = 0;
            }
            effDestroyTaskPool(work->taskPool, work->poolCapacity);
            work->taskPool = 0;
            work->cycleComplete = 0U;
            work->needsReset = 1U;
            work->childCount = 0U;
            work->unk22E = 0U;
            work->unk234 = (u16)(work->config->parameters->unk74.u + 1);
            work->unk1FC = 0;
            parameters4 = work->config->parameters;
            restartIntervalDivisor = parameters4->unkC0.s;
            if (restartIntervalDivisor <= 0) {
                restartIntervalDivisor = 1;
            }
            restartPoolCapacity = EffectMultiplyWord((s32)((f32) ceil((f64) ((f32) (parameters4->unk7C.u + (parameters4->unk80.u + work->unk234)) / (f32) restartIntervalDivisor))), 2U);
            work->taskPool = restartPoolCapacity > 0 ? effAllocTaskPool(restartPoolCapacity) : (EffectPool *)work;
            work->poolCapacity = (u16)restartPoolCapacity;
            work->needsReset = 0U;
            work->unk230 = (u16)work->config->parameters->unkC0.u;
        }
        scptTskUpdateActor(work);
        updateWorkWorldTransform(work);
        if ((u8) work->cycleComplete != 0) {
            if ((u16)work->childCount == 0) {
                work->unk1FC = 0;
                work->unk22E = (u16)work->unk230;
                work->needsReset = 1U;
                task->state = 1;
            }
        } else {
            spawnTimer = work->unk22E;
            if (spawnTimer != 0) {
                work->unk22E = (u16)(spawnTimer - 1);
            } else {
                parentWork = task->work;
                particleCount = parentWork->config->parameters->unk64.s;
                if (particleCount <= 0) {
                    particleCount = 1;
                }
                childTask = effCreateParticleTask(task, effSparkParticleTrailTask, parentWork->unk178, parentWork->config);
                childTask->work->effectData = memCallocField(1, (u32)particleCount * 0x4CU);
                childTask->work->poolIndex = taskPoolInsertFirstFree(parentWork->taskPool, childTask, parentWork->poolCapacity);
                childTask->work->unk206 = EffectSignedHalf(particleCount);
                childTask->work->unk234 = (u16)parentWork->unk234;
                childTask->work->unk204 = EffectSignedHalf(parentWork->config->parameters->unk7C.u);
                work2 = childTask->work;
                if (EffectSignedHalf(work2->unk204) < 0) {
                    work2->unk204 = 0;
                }
                work->unk1FC = EffectSignedHalf((work->unk1FC + 1));
                spawnCount = work->unk1FC;
                spawnLimit = work->config->parameters->unkC4.u;
                if (((spawnCount >= EffectSignedHalf(spawnLimit)) && (spawnLimit != 0U)) || ((spawnInterval = work->unk230, ((spawnInterval == 0) != 0)) && (spawnCount == 1))) {
                    work->cycleComplete = 1U;
                } else {
                    work->unk22E = spawnInterval;
                }
            }
        }
        break;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        effDestroyTaskPool(work->taskPool, work->poolCapacity);
        texture3 = work->texture;
        if ((texture3 != 0) && ((u32) texture3->entries->unk8 != 0U)) {
            texListRelease(texture3, 0);
        }
        work->taskPool = 0;
        work->effectData = 0;
        work->unk25C = 0;
        mapReleaseTaskRecordAndCollider(task);
        break;
    case 0x4:
        if ((u32) work->config->parameters->wordCount.u >= 0x32U) {
            task->state = 0;
        }
        break;
    }
    taskRunList(task->children);
}

/* NON_MATCHING: effSpawnSparkTrailTask - pass 1: typed child factory and signed count narrowing change allocation; reuse/new paths reviewed. */
void effSpawnSparkTrailTask(EffectTask *parentTask) {
    EffectTask *childTask;
    s32 trailCount;
    EffectWork *parentWork;
    EffectWork *childWork;

    parentWork = parentTask->work;
    childTask = effFindReusableTask(parentWork->taskPool, (s32) parentWork->poolCapacity);
    if (childTask != 0) {
        childTask->state = 6;
    } else {
        trailCount = parentWork->config->parameters->unk48.s;
        if (trailCount <= 0) {
            trailCount = 1;
        }
        childTask = effCreateParticleTask(parentTask, effSparkTrailTask, parentWork->unk178, parentWork->config);
        childTask->work->effectData = memCallocField(1, (u32)trailCount << 7);
        childTask->work->poolIndex = taskPoolInsertFirstFree(parentWork->taskPool, childTask, parentWork->poolCapacity);
        childTask->work->unk206 = EffectSignedHalf(trailCount);
    }
    childTask->work->unk234 = (u16)parentWork->unk234;
    childTask->work->unk204 = EffectSignedHalf(parentWork->config->parameters->unk58.u);
    childWork = childTask->work;
    if (EffectSignedHalf(childWork->unk204) < 0) {
        childWork->unk204 = 0;
    }
}

/* [V] ABAA4/ABD40 put the computed count in original R31; E8B0 returns
* that word as a pointer when count<=0. Do not call it on that path. */
/* NON_MATCHING: eff_sparcLine - pass 1: explicit count-as-pointer fallback changes control flow; all paths reviewed. */
void eff_sparcLine(EffectTask *task) {
    s16 spawnCount;
    s32 attachmentMode;
    s32 attachmentState;
    s32 initialPoolCapacity;
    s32 restartPoolCapacity;
    s32 spawnIntervalDivisor;
    s32 restartIntervalDivisor;
    s32 shipBattleScene;
    u16 spawnInterval;
    u16 spawnTimer;
    EffectParameters *parameters2;
    EffectParameters *parameters3;
    EffectParameters *parameters4;
    EffectParameters *parameters5;
    EffectParameters *parameters6;
    u32 spawnLimit;
    u8 state;
    EffectWork *work;
    EffectScript *script;
    EffectScript *script2;

    work = task->work;
    work->unk172 = 0;
    work->unk170 = 0;
    if (task->flags & 0x20) {
        task->state = 0xFF;
    }
    if ((s32) lbl_80311AD4[6] == 0xF) {
        task->state = 0xFF;
    }
    state = task->state;
    switch ((s32) state) {                        /* irregular */
    case 0x0:
        task->priority = 0xFA;
        work->scriptEnabled = 1;
        if ((u32) work->config->parameters->wordCount.u < 0x20U) {
            task->state = 4;
        } else {
            work->cycleComplete = 0U;
            work->needsReset = 1U;
            work->childCount = 0U;
            work->unk22E = 0U;
            work->unk234 = (u16)(work->config->parameters->unk54.u + 2);
            work->unk1FC = 0;
            parameters6 = work->config->parameters;
            spawnIntervalDivisor = parameters6->unk74.s;
            if (spawnIntervalDivisor <= 0) {
                spawnIntervalDivisor = 1;
            }
            initialPoolCapacity = EffectMultiplyWord((s32)((f32) ceil((f64) ((f32) (parameters6->unk58.u + (parameters6->unk5C.u + work->unk234)) / (f32) spawnIntervalDivisor))), 2U);
            work->taskPool = initialPoolCapacity > 0 ? effAllocTaskPool(initialPoolCapacity) : (EffectPool *)(u32)initialPoolCapacity;
            work->poolCapacity = (u16)initialPoolCapacity;
            scptTskInit(task);
            script2 = work->script;
            if (script2 != 0) {
                script2->hidden = 0;
                script2->drawCallback = effScriptDrawNoOp;
                script2->cleanupCallback = effFinishEffectCycle;
            }
            parameters2 = work->config->parameters;
            if ((s32)((f32) fabs((f32) parameters2->unk44.s)) == 1) {
                effSetControllerTransform(work, &parameters2->unk24);
            }
            task->state = 1;
        case 0x1:
            shipBattleScene = 0;
            if (((s32) lbl_80311AC0.sceneId >= 0x1F4) && ((s32) lbl_80311AC0.sceneId < 0x258)) {
                shipBattleScene = 1;
            }
            if (((u32) (-shipBattleScene | shipBattleScene) >> 0x1FU) == 0) {
                scptTskUpdateActor(work);
            }
            if ((u8) work->cycleComplete != 0) {
                work->cycleComplete = 0U;
            }
        }
        break;
    case 0x2:
        script = work->script;
        if ((u8) work->needsReset != 0) {
            parameters3 = work->config->parameters;
            if ((s32)((f32) fabs((f32) parameters3->unk44.s)) == 1) {
                effSetControllerTransform(work, &parameters3->unk24);
            }
            effDestroyTaskPool(work->taskPool, work->poolCapacity);
            parameters4 = work->config->parameters;
            attachmentMode = (s32)((f32) fabs((f32) parameters4->unk44.s));
            if (attachmentMode == 1) {
                effSetControllerTransform(work, &parameters4->unk24);
            } else if ((attachmentMode == 0) && ((attachmentState = script->attachmentState, ((attachmentState == 1) != 0)) || (attachmentState == 3))) {
                if ((u8) work->needsReset == 0) {
                    script->attachmentState = 2;
                    attachWorkToTargetNode(work);
                }
                script->attachmentState = 0;
                work->localTransform = 0;
            }
            work->cycleComplete = 0U;
            work->needsReset = 1U;
            work->childCount = 0U;
            work->unk22E = 0U;
            work->unk234 = (u16)(work->config->parameters->unk54.u + 2);
            work->unk1FC = 0;
            parameters5 = work->config->parameters;
            restartIntervalDivisor = parameters5->unk74.s;
            if (restartIntervalDivisor <= 0) {
                restartIntervalDivisor = 1;
            }
            restartPoolCapacity = EffectMultiplyWord((s32)((f32) ceil((f64) ((f32) (parameters5->unk58.u + (parameters5->unk5C.u + work->unk234)) / (f32) restartIntervalDivisor))), 2U);
            work->taskPool = restartPoolCapacity > 0 ? effAllocTaskPool(restartPoolCapacity) : (EffectPool *)(u32)restartPoolCapacity;
            work->poolCapacity = (u16)restartPoolCapacity;
            work->unk230 = (u16)work->config->parameters->unk74.u;
            work->needsReset = 0U;
        }
        scptTskUpdateActor(work);
        updateWorkWorldTransform(work);
        if ((u8) work->cycleComplete != 0) {
            if ((u16)work->childCount == 0) {
                work->unk1FC = 0;
                work->unk22E = (u16)work->unk230;
                work->needsReset = 1U;
                task->state = 1;
            }
        } else {
            spawnTimer = work->unk22E;
            if (spawnTimer != 0) {
                work->unk22E = (u16)(spawnTimer - 1);
            } else {
                effSpawnSparkTrailTask(task);
                work->unk1FC = EffectSignedHalf((work->unk1FC + 1));
                spawnCount = work->unk1FC;
                spawnLimit = work->config->parameters->unk78.u;
                if (((spawnCount >= EffectSignedHalf(spawnLimit)) && (spawnLimit != 0U)) || ((spawnInterval = work->unk230, ((spawnInterval == 0) != 0)) && (spawnCount == 1))) {
                    work->cycleComplete = 1U;
                } else {
                    work->unk22E = spawnInterval;
                }
            }
        }
        break;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        effDestroyTaskPool(work->taskPool, work->poolCapacity);
        work->taskPool = 0;
        work->effectData = 0;
        work->unk25C = 0;
        mapReleaseTaskRecordAndCollider(task);
        break;
    case 0x4:
        if ((u32) work->config->parameters->wordCount.u >= 0x20U) {
            task->state = 0;
        }
        break;
    }
    taskRunList(task->children);
}

void *effFinishEffectCycle(void *taskInput, void *unused) {
    EffectTask *task = taskInput;
    task->work->cycleComplete = 1;
    task->state = 1;
    return task;
}

void *effScriptDrawNoOp(void *actor, void *unused) { return actor; }

/* NON_MATCHING: effInitPutModel2Work - pass 1: typed halfword flags and forwarded geometry argument change allocation. */
void effInitPutModel2Work(EffectWork *work) {
    EffectParameters *parameters;
    void *model;

    work->cycleComplete = 0;
    work->needsReset = 1;
    work->childCount = 0;
    work->unk21C = 0;
    parameters = work->config->parameters;
    if ((u32) parameters->unk44.u == 1U) {
        work->localPositionX = (f32) parameters->unk2C.f;
        work->localPositionY = (f32) work->config->parameters->unk30.f;
        work->localPositionZ = (f32) work->config->parameters->unk34.f;
        work->localRotationX = work->config->parameters->unk38.s;
        work->localRotationY = work->config->parameters->unk3C.s;
        work->localRotationZ = work->config->parameters->unk40.s;
        work->localTransform = 1;
    } else {
        work->localPositionZ = (f32) lbl_80348DF0;
        work->localPositionY = (f32) lbl_80348DF0;
        work->localPositionX = (f32) lbl_80348DF0;
        work->localRotationZ = 0;
        work->localRotationY = 0;
        work->localRotationX = 0;
        work->localTransform = 0;
    }
    work->unk1FC = 0;
    /* [V] BF78-BF90 supplies the positive constant 8 to E8B0. */
    work->poolCapacity = 8U;
    if ((void *) work->taskPool == 0) {
        work->taskPool = effAllocTaskPool((s32) work->poolCapacity);
    }
    model = work->model;
    if ((model != 0) && ((u32) work->unk25C == 0U)) {
        work->unk25C = effCreateUvSnapshot(mldGetChunkPayload(model));
    }
}

/* NON_MATCHING: eff_putmodel2 - pass 1: typed factory/animation calls and shared literal relocations differ; all states reviewed. */
void eff_putmodel2(EffectTask *task) {
    EffectTask *childTask;
    f32 motionSpeed;
    s32 attachmentMode;
    s32 attachmentState;
    s32 priority;
    EffectParameters *parameters2;
    EffectParameters *parameters3;
    EffectParameters *parameters4;
    u8 state;
    EffectAnimation *animation;
    EffectScript *script;
    EffectWork *parentWork;
    EffectWork *work;
    EffectScript *script2;
    void *uvSnapshot;
    void *cleanupUvSnapshot;
    EffectWork *work2;

    work = task->work;
    work->unk172 = 0;
    work->unk170 = 0;
    if (task->flags & 0x20) {
        task->state = 0xFF;
    }
    if ((s32) lbl_80311AD4[6] == 0xF) {
        task->state = 0xFF;
    }
    state = task->state;
    switch ((s32) state) {                        /* irregular */
    case 0x0:
        task->priority = 0xFA;
        work->scriptEnabled = 1;
        effInitPutModel2Work(work);
        scptTskInit(task);
        scptTskSetActorCallback(work, 0, effScriptDrawNoOp);
        scptTskSetActorCallback(work, 0xD, effFinishEffectCycle);
        script2 = work->script;
        if (script2 != 0) {
            script2->hidden = 0;
        }
        parameters3 = work->config->parameters;
        if ((s32)((f32) fabs((f32) parameters3->unk44.s)) == 1) {
            effSetControllerTransform(work, &parameters3->unk24);
        }
        task->state = 1;
        /* fallthrough */
    case 0x1:
        if ((void *) work->taskPool != 0) {
            effDestroyTaskPool(work->taskPool, work->poolCapacity);
            work->taskPool = 0;
            motionSpeed = work->config->parameters->unkD0.f;
            if (mldFindMotionWithAppends(work, 0) != 0) {
                actorRestartMotionById(0, work, motionSpeed);
            }
            if (mldFindMotionWithAppends(work, 1) != 0) {
                actorSetSecondaryMotionById(1, work);
            }
        }
        uvSnapshot = work->unk25C;
        if (uvSnapshot != 0) {
            modelRestoreUvAndFreeSnapshot(uvSnapshot);
            work->unk25C = 0;
        }
        scptTskUpdateActor(work);
        break;
    case 0x2:
        parameters4 = work->config->parameters;
        script = work->script;
        attachmentMode = (s32)((f32) fabs((f32) parameters4->unk44.s));
        if (attachmentMode == 1) {
            effSetControllerTransform(work, &parameters4->unk24);
        } else if ((attachmentMode == 0) && ((attachmentState = script->attachmentState, ((attachmentState == 1) != 0)) || (attachmentState == 3))) {
            if ((u8) work->needsReset == 0) {
                script->attachmentState = 2;
                attachWorkToTargetNode(work);
            }
            script->attachmentState = 0;
            work->localTransform = 0;
        }
        scptTskUpdateActor(work);
        updateWorkWorldTransform(work);
        if ((s32) work->needsReset == 1) {
            effInitPutModel2Work(work);
            childTask = effCreateParticleTask(task, effPutModel2ChildTask, work->unk178, work->config);
            childTask->work->effectData = memCallocField(1, 0x2CU);
            childTask->work->unk25C = task;
            animation = childTask->work->effectData;
            childTask->work->poolIndex = taskPoolInsertFirstFree(work->taskPool, childTask, work->poolCapacity);
            parentWork = task->work;
            if ((parentWork != 0) && (animation != 0)) {
                animation->parentTask = task;
                animation->loopTexture = parentWork->config->parameters->unk5C.s;
                animation->texture = eff_getTexture(parentWork);
                animation->textureFrameCount = effCountTextureFrameEntries(parentWork, 0x35);
                animation->textureFrames = effGetParameterWord(parentWork, 0x35);
                animation->textureFrameIndex = 0;
                animation->age = 0;
                animation->textureFrameTimer = (s32) (EffectAddWord(effGetTextureFrameDuration(animation->textureFrames, animation->textureFrameIndex, animation->textureFrameCount), 1U));
                animation->baseWidth = (f32) parentWork->scaleX;
                animation->baseHeight = (f32) parentWork->scaleY;
            }
            priority = 0;
            work->needsReset = 0U;
            work->childCount = (u16)(work->childCount + 1);
            work2 = childTask->work;
            work2->drawFlags = EffectSignedHalf(work2->config->parameters->unk18.u);
            parameters2 = work->config->parameters;
            if (parameters2->wordCount.s > 3) {
                priority = parameters2->unk10.s;
            }
            if (priority >= 0) {
                childTask->sortDepth = -1000.0f;
            }
        }
        if ((u16)work->childCount == 0) {
            work->cycleComplete = 1;
            work->needsReset = 1U;
            task->state = 1;
        }
        break;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        effDestroyTaskPool(work->taskPool, work->poolCapacity);
        cleanupUvSnapshot = work->unk25C;
        if (cleanupUvSnapshot != 0) {
            modelRestoreUvAndFreeSnapshot(cleanupUvSnapshot);
        }
        work->taskPool = 0;
        work->effectData = 0;
        work->unk25C = 0;
        mapReleaseTaskRecordAndCollider(task);
        break;
    case 0x4:
        if ((u32) work->config->parameters->wordCount.u >= 0x36U) {
            task->state = 0;
        }
        break;
    }
    taskRunList(task->children);
}

void *effFinishPutModelChild(void *taskInput, void *unused) {
    EffectTask *task = taskInput;
    EffectTask *child;
    task->state = 1;
    child = task->work->unk25C;
    if (child->state == 1) child->state = 2;
    return child;
}

/* NON_MATCHING: eff_putmodel - pass 1: typed animation/factory calls change allocation; all states reviewed. */
void eff_putmodel(EffectTask *task) {
    EffectTask *childTask;
    u8 state;
    EffectAnimation *animation;
    EffectWork *parentWork;
    EffectWork *work;
    EffectScript *script2;

    work = task->work;
    work->unk172 = 0;
    work->unk170 = 0;
    if (task->flags & 0x20) {
        task->state = 0xFF;
    }
    if ((s32) lbl_80311AD4[6] == 0xF) {
        task->state = 0xFF;
    }
    state = task->state;
    switch ((s32) state) {                        /* irregular */
    case 0x0:
        task->priority = 0xFA;
        work->scriptEnabled = 1;
        work->cycleComplete = 0;
        work->needsReset = 1U;
        work->childCount = 0U;
        work->unk21C = 0;
        work->unk1FC = 0;
        scptTskInit(task);
        scptTskSetActorCallback(work, 0, effScriptDrawNoOp);
        scptTskSetActorCallback(work, 0xD, effFinishPutModelChild);
        script2 = work->script;
        if (script2 != 0) {
            script2->hidden = 0;
        }
        task->state = 1;
        /* fallthrough */
    case 0x1:
        updateWorkWorldTransform(work);
        if (scptTskUpdateActor(work) == 0) {
            work->cycleComplete = 0;
        }
        break;
    case 0x2:
        updateWorkWorldTransform(work);
        if ((s32) work->needsReset == 1) {
            childTask = effCreateParticleTask(task, effPutModelChildTask, work->unk178, work->config);
            childTask->work->effectData = memCallocField(1, 0x2CU);
            childTask->work->unk25C = task;
            parentWork = task->work;
            animation = childTask->work->effectData;
            if ((parentWork != 0) && (animation != 0)) {
                animation->parentTask = task;
                animation->loopTexture = parentWork->config->parameters->unk38.s;
                animation->texture = eff_getTexture(parentWork);
                animation->textureFrameCount = effCountTextureFrameEntries(parentWork, 0x2F);
                animation->textureFrames = effGetParameterWord(parentWork, 0x2F);
                animation->textureFrameIndex = 0;
                animation->age = 0;
                animation->textureFrameTimer = (s32) (EffectAddWord(effGetTextureFrameDuration(animation->textureFrames, animation->textureFrameIndex, animation->textureFrameCount), 1U));
                animation->baseWidth = (f32) parentWork->scaleX;
                animation->baseHeight = (f32) parentWork->scaleY;
            }
            work->unk25C = childTask;
            work->needsReset = 0U;
            work->childCount = (u16)(work->childCount + 1);
        }
        if ((u16)work->childCount == 0) {
            work->cycleComplete = 1;
            work->needsReset = 1U;
            task->state = 1;
        } else {
            scptTskUpdateActor(work);
            updateWorkWorldTransform(work);
        }
        break;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        work->taskPool = 0;
        work->effectData = 0;
        work->unk25C = 0;
        mapReleaseTaskRecordAndCollider(task);
        break;
    case 0x4:
        if ((u32) work->config->parameters->wordCount.u >= 0x30U) {
            task->state = 0;
        }
        break;
    }
    taskRunList(task->children);
}

/* [V] Original R31 remains &lbl_802B0FF4 from AC944 through CBA0. */
/* NON_MATCHING: effInitSmoke2Emitters - pass 1: explicit external-address allocator fallback and typed emitter loop differ. */
void effInitSmoke2Emitters(EffectWork *work, EffectParticle *particleTemplate) {
    s32 poolCapacity;
    EffectParameters * parameters2;

    EffectVec origin;
    f32 emitterRadius;
    s32 randomPlacement;
    s32 angleDegrees;
    s32 emitterIndex;
    u16 emitterCount;
    u32 emissionDuration;
    u32 duration;
    EffectParameters *parameters3;
    EffectParameters *parameters4;
    EffectParameters *parameters5;
    EffectEmitter *emitter;

    parameters3 = work->config->parameters;
    emitterRadius = parameters3->unk48.f;
    work->unk22C = (u16)parameters3->unk4C.u;
    emitterCount = work->unk22C;
    if (emitterCount != 0) {
        work->unk25C = memCallocField(1, emitterCount * 0x18);
    }
    emitter = work->unk25C;
    parameters4 = work->config->parameters;
    randomPlacement = parameters4->unk50.s;
    work->unk258 = (f32) parameters4->unk54.f;
    work->unk22E = (u16)work->config->parameters->unk80.u;
    work->unk230 = (u16)work->config->parameters->unk84.u;
    if ((u16)work->unk22E == 0) {
        work->unk22E = 1U;
    }
    duration = -1U;
    emissionDuration = work->config->parameters->unk90.u;
    if (emissionDuration != 0U) {
        duration = emissionDuration;
    }
    work->unk1FC = EffectSignedHalf(duration);
    particleTemplate->speed = (f32) work->config->parameters->unk58.f;
    particleTemplate->speedSpread = (f32) work->config->parameters->unk5C.f;
    particleTemplate->acceleration = (f32) work->config->parameters->unk60.f;
    particleTemplate->accelerationSpread = (f32) work->config->parameters->unk64.f;
    particleTemplate->orbitAngle = (s32)((lbl_80348E18 * work->config->parameters->unk68.f));
    particleTemplate->orbitStep = (s32)((lbl_80348E18 * work->config->parameters->unk6C.f));
    particleTemplate->launchAngleDegrees = work->config->parameters->unk70.s;
    particleTemplate->fadeInFrames = work->config->parameters->unk74.s;
    particleTemplate->lifetime = work->config->parameters->unk78.s;
    particleTemplate->fadeOutFrames = work->config->parameters->unk7C.s;
    particleTemplate->scaleFactor = (f32) work->config->parameters->unk88.f;
    if (lbl_80348DF0 == particleTemplate->scaleFactor) {
        particleTemplate->scaleFactor = (f32) lbl_80348DE0;
    }
    parameters5 = work->config->parameters;
    particleTemplate->loopTexture = parameters5->unk8C.s;
    particleTemplate->textureFrames = effGetParameterWord(work, 0x24);
    particleTemplate->textureFrameCount = effCountTextureFrameEntries(work, 0x24);
    particleTemplate->texture = work->texture;
    particleTemplate->textureFrameIndex = 0;
    particleTemplate->age = 0;
    particleTemplate->textureFrameTimer = effGetTextureFrameDuration(particleTemplate->textureFrames, particleTemplate->textureFrameIndex, particleTemplate->textureFrameCount);
    particleTemplate->unk74 = 16.0f;
    emitterIndex = 0;
    particleTemplate->unk78 = 16.0f;
    angleDegrees = 0;
    particleTemplate->origin = (void *) (&work->worldPositionX);
    particleTemplate->originRotation = (void *) (&work->worldRotationX);
    work->childCount = 0;
    particleTemplate->childCount = (void *) (&work->childCount);
    work->cycleComplete = 0;
    work->needsReset = 0;
    while (emitterIndex < (s32) work->unk22C) {
        origin.x = lbl_802B0FF4.x;
        origin.y = lbl_802B0FF4.y;
        origin.z = lbl_802B0FF4.z;
        if (emitterIndex == 0) {
            emitter->spawnTimer = 0;
        } else {
            emitter->spawnTimer = (s32)(((f32) work->unk230 * (lbl_80348E14 * (f32) rand())));
        }
        if (randomPlacement == 1) {
            calcCirclePointXZ(emitter, &origin, (s32)((lbl_80348E1C * (lbl_80348E14 * (f32) rand()))), emitterRadius);
        } else {
            calcCirclePointXZ(emitter, &origin, angleDegrees, emitterRadius);
            /* [V] Loop entry bounds this unsigned halfword to 1..65535;
            * calcCirclePointXZ only writes the emitter vector. */
            angleDegrees += 0x168 / (s32) work->unk22C;
        }
        emitter++;
        emitterIndex += 1;
    }
    parameters2 = work->config->parameters;
    if ((u32) parameters2->unk44.u == 1U) {
        work->localPositionX = (f32) parameters2->unk2C.f;
        work->localPositionY = (f32) work->config->parameters->unk30.f;
        work->localPositionZ = (f32) work->config->parameters->unk34.f;
        work->localRotationX = work->config->parameters->unk38.s;
        work->localRotationY = work->config->parameters->unk3C.s;
        work->localRotationZ = work->config->parameters->unk40.s;
        work->localTransform = 1;
    } else {
        work->localPositionZ = (f32) lbl_80348DF0;
        work->localPositionY = (f32) lbl_80348DF0;
        work->localPositionX = (f32) lbl_80348DF0;
        work->localRotationZ = 0;
        work->localRotationY = 0;
        work->localRotationX = 0;
        work->localTransform = 0;
    }
    poolCapacity = (s32)((f32) ceil((f64) ((lbl_80348DE0 + (f32) ceil((f64) ((f32) particleTemplate->lifetime / (f32) work->unk22E))) * (f32) work->unk22C)));
    work->taskPool = poolCapacity > 0 ? effAllocTaskPool(poolCapacity) : (EffectPool *)&lbl_802B0FF4;
    work->poolCapacity = EffectSignedHalf(poolCapacity);
}

/* NON_MATCHING: eff_smoke2 - pass 1: typed aggregate copy and cached emitter loops change allocation; all states reviewed. */
void eff_smoke2(EffectTask *task) {
    s32 cleanupEmittersMissing;
    s32 templateMissing;
    f32 randomValue;
    f32 emitterRadius;
    f32 savedPositionZ;
    f32 savedPositionY;
    f32 savedPositionX;
    void * cleanupTemplate;
    EffectTask * childTask;
    s32 savedRotationZ;
    s32 savedRotationY;
    s32 savedRotationX;
    EffectParticle * childParticle;
    u32 emissionDuration;
    s32 spawnTimer;
    EffectTexture *texture2;
    void * cleanupEmitters;
    EffectParameters * parameters2;
    u32 duration;
    s32 spawnEmitterIndex;
    EffectEmitter * emitter;

    EffectVec origin;
    EffectEmitter *emitters;
    s16 emissionTimer;
    s32 emittersMissing;
    s32 attachmentMode;
    s32 attachmentState;
    s32 emitterIndex;
    EffectParameters *parameters3;
    EffectParameters *parameters4;
    u8 state;
    EffectTexture *texture3;
    EffectScript *script;
    EffectParticle *particleTemplate;
    EffectWork *work;
    EffectScript *script2;
    EffectParticle *newTemplate;
    void *oldEmitters;
    EffectEmitter *resetEmitter;

    work = task->work;
    work->unk172 = 0;
    work->unk170 = 0;
    if (task->flags & 0x20) {
        task->state = 0xFF;
    }
    if ((s32) lbl_80311AD4[6] == 0xF) {
        task->state = 0xFF;
    }
    state = task->state;
    switch ((s32) state) {                        /* irregular */
    case 0x0:
        task->priority = 0xFA;
        work->scriptEnabled = 1;
        if ((u32) work->config->parameters->wordCount.u < 0x25U) {
            task->state = 4;
        } else {
            scptTskInit(task);
            scptTskSetActorCallback(work, 0, effScriptDrawNoOp);
            scptTskSetActorCallback(work, 0xD, effFinishEffectCycle);
            script2 = work->script;
            if (script2 != 0) {
                script2->hidden = 0;
            }
            parameters3 = work->config->parameters;
            if ((s32)((f32) fabs((f32) parameters3->unk44.s)) == 1) {
                effSetControllerTransform(work, &parameters3->unk24);
            }
            work->texture = eff_getTexture(work);
            texture3 = work->texture;
            if (texture3 != 0) {
                texLoadTexList(texture3);
            }
            newTemplate = memCallocField(1, 0x7CU);
            effInitSmoke2Emitters(work, newTemplate);
            work->unk25C = 0;
            work->taskPool = 0;
            work->effectData = newTemplate;
            task->state = 1;
        case 0x1:
            oldEmitters = work->unk25C;
            emittersMissing = oldEmitters == 0;
            if (emittersMissing == 0) {
                if (emittersMissing == 0) {
                    memFreeField(oldEmitters);
                    work->unk25C = 0;
                }
                work->unk25C = 0;
            }
            scptTskUpdateActor(work);
        }
        break;
    case 0x2:
        emitters = work->unk25C;
        parameters4 = work->config->parameters;
        particleTemplate = work->effectData;
        script = work->script;
        attachmentMode = (s32)((f32) fabs((f32) parameters4->unk44.s));
        if (attachmentMode == 1) {
            effSetControllerTransform(work, &parameters4->unk24);
        } else if ((attachmentMode == 0) && ((attachmentState = script->attachmentState, ((attachmentState == 1) != 0)) || (attachmentState == 3))) {
            if ((u8) work->needsReset == 0) {
                script->attachmentState = 2;
                attachWorkToTargetNode(work);
            }
            script->attachmentState = 0;
            work->localTransform = 0;
        }
        scptTskUpdateActor(work);
        if ((s32) work->needsReset == 1) {
            effDestroyTaskPool(work->taskPool, work->poolCapacity);
            effInitSmoke2Emitters(work, particleTemplate);
            emitters = work->unk25C;
            work->needsReset = 0U;
        }
        updateWorkWorldTransform(work);
        emissionTimer = work->unk1FC;
        if (emissionTimer > 0) {
            work->unk1FC = EffectSignedHalf((EffectSubWord(emissionTimer, 1U)));
            goto block_52;
        }
        if (emissionTimer == 0) {
            if ((u16)work->childCount == 0) {
                resetEmitter = emitters;
                emitterIndex = 0;
                while (emitterIndex < (s32) work->unk22C) {
                    if (emitterIndex == 0) {
                        resetEmitter->spawnTimer = 0;
                    } else {
                        resetEmitter->spawnTimer = (s32)(((f32) work->unk230 * (lbl_80348E14 * (f32) rand())));
                    }
                    resetEmitter++;
                    emitterIndex += 1;
                }
                duration = -1U;
                emissionDuration = work->config->parameters->unk90.u;
                if (emissionDuration != 0U) {
                    duration = emissionDuration;
                }
                work->unk1FC = EffectSignedHalf(duration);
                work->cycleComplete = 1;
                work->needsReset = 1U;
                task->state = 1;
            }
        } else {
            block_52:
            emitter = emitters;
            spawnEmitterIndex = 0;
            while (spawnEmitterIndex < (s32) work->unk22C) {
                spawnTimer = emitter->spawnTimer;
                if (spawnTimer == 0) {
                    savedPositionX = work->positionX;
                    savedPositionY = work->positionY;
                    savedPositionZ = work->positionZ;
                    savedRotationX = work->rotationX;
                    savedRotationY = work->rotationY;
                    savedRotationZ = work->rotationZ;
                    childTask = effCreateParticleTask(task, effSmoke2ParticleTask, work->unk178, work->config);
                    childTask->work->effectData = memCallocField(1, 0x7CU);
                    childTask->work->poolIndex = taskPoolInsertFirstFree(work->taskPool, childTask, work->poolCapacity);
                    childParticle = childTask->work->effectData;
                    *childParticle = *particleTemplate;
                    childParticle->age = 0;
                    childParticle->textureFrameTimer = (s32) particleTemplate->textureFrameTimer;
                    childParticle->speed = (f32) ((childParticle->speedSpread * (lbl_80348E14 * (f32) rand())) + childParticle->speed);
                    childParticle->acceleration = (f32) ((childParticle->accelerationSpread * (lbl_80348E14 * (f32) rand())) + childParticle->acceleration);
                    childTask->sortDepth = lbl_80348E3C;
                    parameters2 = work->config->parameters;
                    if ((u32) parameters2->unk50.u == 1U) {
                        emitterRadius = parameters2->unk48.f;
                        origin.x = lbl_802B0FE8.x;
                        origin.y = lbl_802B0FE8.y;
                        origin.z = lbl_802B0FE8.z;
                        calcCirclePointXZ(emitter, &origin, (s32)((lbl_80348E1C * (lbl_80348E14 * (f32) rand()))), emitterRadius);
                    }
                    childTask->work->positionX = (f32) (work->worldPositionX + emitter->x);
                    childTask->work->positionY = (f32) (work->worldPositionY + emitter->y);
                    childTask->work->positionZ = (f32) (work->worldPositionZ + emitter->z);
                    particleTemplate->origin = (EffectVec *) (&work->worldPositionX);
                    particleTemplate->originRotation = (void *) (&work->worldRotationX);
                    randomValue = (f32) rand();
                    vecExtendFromOrigin(&childTask->work->positionX, particleTemplate->origin, (work->unk258 * (lbl_80348E14 * randomValue)));
                    childTask->work->unk25C = task;
                    emitter->spawnTimer = (s32) work->unk22E;
                    work->positionX = savedPositionX;
                    work->positionY = savedPositionY;
                    work->positionZ = savedPositionZ;
                    work->rotationX = savedRotationX;
                    work->rotationY = savedRotationY;
                    work->rotationZ = savedRotationZ;
                } else {
                    emitter->spawnTimer = (s32) (EffectSubWord(spawnTimer, 1U));
                }
                emitter++;
                spawnEmitterIndex += 1;
            }
        }
        break;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        effDestroyTaskPool(work->taskPool, work->poolCapacity);
        texture2 = work->texture;
        if ((texture2 != 0) && ((u32) texture2->entries->unk8 != 0U)) {
            texListRelease(texture2, 0);
        }
        cleanupEmitters = work->unk25C;
        cleanupTemplate = work->effectData;
        cleanupEmittersMissing = cleanupEmitters == 0;
        if ((cleanupEmittersMissing == 0) && (cleanupEmittersMissing == 0)) {
            memFreeField(cleanupEmitters);
        }
        templateMissing = cleanupTemplate == 0;
        if ((templateMissing == 0) && (templateMissing == 0)) {
            memFreeField(cleanupTemplate);
        }
        work->taskPool = 0;
        work->effectData = 0;
        work->unk25C = 0;
        mapReleaseTaskRecordAndCollider(task);
        break;
    case 0x4:
        if ((u32) work->config->parameters->wordCount.u >= 0x25U) {
            task->state = 0;
        }
        break;
    }
    taskRunList(task->children);
}

/* NON_MATCHING: effResetSmokeEmission - Callback parameter typing changes register allocation. */
void *effResetSmokeEmission(void *taskInput, void *unused) {
    EffectTask *task = taskInput;
    u32 emissionDuration;
    u32 duration;
    EffectWork *work;

    work = task->work;
    duration = -1U;
    emissionDuration = work->config->parameters->unk6C.u;
    if (emissionDuration != 0U) {
        duration = emissionDuration;
    }
    work->unk1FC = (s16)(duration);
    task->state = 1;
    return task;
}

/* NON_MATCHING: effEmitSmokeFromActor - pass 1: typed emitter loops and explicit original R3 returns change allocation; all branches reviewed. */
void *effEmitSmokeFromActor(void *actorInput, void *unused) {
    EffectWork *actor = actorInput;
    EffectMatrix matrix;
    EffectVec origin;
    EffectTask *ownerTask;
    EffectTask *childTask;
    f32 randomValue;
    s32 spawnTimer;
    s32 emitterIndex;
    EffectParticle *particleTemplate;
    EffectScript *script;
    EffectWork *ownerWork;
    EffectWork *childWork;
    EffectEmitter *emitter;

    emitterIndex = 0;
    script = actor->script;
    if (script != 0) {
        ownerTask = script->task;
        if (ownerTask != 0) {
            ownerWork = ownerTask->work;
            particleTemplate = ownerWork->effectData;
            if ((u8)ownerTask->state != 1) {
                emitter = ownerWork->unk25C;
                while (emitterIndex < (s32) ownerTask->work->unk22C) {
                    spawnTimer = emitter->spawnTimer;
                    if (spawnTimer == 0) {
                        childTask = effCreateParticleTask(ownerTask, effSmokeParticleTask, actor->unk178, actor->config);
                        childTask->work->effectData = memCallocField(1, 0x7CU);
                        effParticleCopyRandomized(particleTemplate, childTask->work->effectData);
                        origin.x = lbl_802B0FDC.x;
                        origin.y = lbl_802B0FDC.y;
                        origin.z = lbl_802B0FDC.z;
                        njUnitMatrix(&matrix);
                        njTranslate(&matrix, actor->positionX, actor->positionY, actor->positionZ);
                        njRotateXYZ(&matrix, actor->rotationX, actor->rotationY, actor->rotationZ);
                        njTranslate(&matrix, actor->localPositionX, actor->localPositionY, actor->localPositionZ);
                        njRotateXYZ(&matrix, actor->localRotationX, actor->localRotationY, actor->localRotationZ);
                        njCalcPoint(&matrix, &origin, &ownerTask->work->worldPositionX);
                        actorMatrixToAnglesXYZ(&matrix, &ownerTask->work->worldRotationX);
                        childTask->work->positionX = (f32) (ownerTask->work->worldPositionX + emitter->x);
                        childTask->work->positionY = (f32) (ownerTask->work->worldPositionY + emitter->y);
                        childTask->work->positionZ = (f32) (ownerTask->work->worldPositionZ + emitter->z);
                        particleTemplate->origin = (EffectVec *) (&ownerTask->work->worldPositionX);
                        particleTemplate->originRotation = (void *) (&ownerTask->work->worldRotationX);
                        randomValue = (f32) rand();
                        vecExtendFromOrigin(&childTask->work->positionX, particleTemplate->origin, (ownerTask->work->unk258 * (lbl_80348E14 * randomValue)));
                        childTask->work->unk25C = ownerTask;
                        if (actor->config->parameters->unk18.u & 0x80000) {
                            childWork = childTask->work;
                            childWork->drawFlags = EffectSignedHalf(childWork->config->parameters->unk18.u);
                        }
                        emitter->spawnTimer = (s32) ownerTask->work->unk22E;
                    } else {
                        emitter->spawnTimer = (s32) (EffectSubWord(spawnTimer, 1U));
                    }
                    emitter++;
                    emitterIndex += 1;
                }
            }
            return ownerTask->work;
        }
        return script;
    }
    return 0;
}


/* NON_MATCHING: effParticleCopyRandomized - pass 1: typed particle pointer fields change allocation; complete copy and randomization reviewed. */
void effParticleCopyRandomized(EffectParticle *particleTemplate, EffectParticle *particle) {
    particle->speed = (f32) particleTemplate->speed;
    particle->speedSpread = (f32) particleTemplate->speedSpread;
    particle->acceleration = (f32) particleTemplate->acceleration;
    particle->accelerationSpread = (f32) particleTemplate->accelerationSpread;
    particle->unk34 = (s32) particleTemplate->unk34;
    particle->unk38 = (s32) particleTemplate->unk38;
    particle->launchAngleDegrees = (s32) particleTemplate->launchAngleDegrees;
    particle->fadeInFrames = (s32) particleTemplate->fadeInFrames;
    particle->lifetime = (s32) particleTemplate->lifetime;
    particle->fadeOutFrames = (s32) particleTemplate->fadeOutFrames;
    particle->scaleFactor = (f32) particleTemplate->scaleFactor;
    particle->loopTexture = (s32) particleTemplate->loopTexture;
    particle->textureFrames = particleTemplate->textureFrames;
    particle->textureFrameCount = (s32) particleTemplate->textureFrameCount;
    particle->texture = particleTemplate->texture;
    particle->textureFrameIndex = (s32) particleTemplate->textureFrameIndex;
    particle->unk74 = (f32) particleTemplate->unk74;
    particle->unk78 = (f32) particleTemplate->unk78;
    particle->origin = particleTemplate->origin;
    particle->originRotation = particleTemplate->originRotation;
    particle->childCount = particleTemplate->childCount;
    particle->age = 0;
    particle->textureFrameTimer = (s32) particleTemplate->textureFrameTimer;
    particle->speed = (f32) ((particle->speedSpread * (lbl_80348E14 * (f32) rand())) + particle->speed);
    particle->acceleration = (f32) ((particle->accelerationSpread * (lbl_80348E14 * (f32) rand())) + particle->acceleration);
}

/* NON_MATCHING: effInitSmokeEmitters - pass 1: typed emitter loop and shared math literal relocations differ; positive divisor proved. */
void effInitSmokeEmitters(EffectWork *work, EffectParticle *particleTemplate) {
    EffectVec origin;
    f32 randomUnitScale;
    f32 emitterRadius;
    s32 randomPlacement;
    s32 angleDegrees;
    s32 emitterIndex;
    u16 emitterCount;
    u32 emissionDuration;
    u32 duration;
    EffectParameters *parameters2;
    EffectParameters *parameters3;
    EffectParameters *parameters4;
    EffectEmitter *emitter;

    parameters2 = work->config->parameters;
    emitterRadius = parameters2->unk24.f;
    work->unk22C = (u16)parameters2->unk28.u;
    emitterCount = work->unk22C;
    if (emitterCount != 0) {
        work->unk25C = memCallocField(1, emitterCount * 0x18);
    }
    emitter = work->unk25C;
    parameters3 = work->config->parameters;
    randomPlacement = parameters3->unk2C.s;
    work->unk258 = (f32) parameters3->unk30.f;
    work->unk22E = (u16)work->config->parameters->unk5C.u;
    work->unk230 = (u16)work->config->parameters->unk60.u;
    if ((u16)work->unk22E == 0) {
        work->unk22E = 1U;
    }
    duration = -1U;
    emissionDuration = work->config->parameters->unk6C.u;
    if (emissionDuration != 0U) {
        duration = emissionDuration;
    }
    work->unk1FC = EffectSignedHalf(duration);
    particleTemplate->speed = (f32) work->config->parameters->unk34.f;
    particleTemplate->speedSpread = (f32) work->config->parameters->unk38.f;
    particleTemplate->acceleration = (f32) work->config->parameters->unk3C.f;
    particleTemplate->accelerationSpread = (f32) work->config->parameters->unk40.f;
    particleTemplate->unk34 = work->config->parameters->unk44.s;
    particleTemplate->unk38 = work->config->parameters->unk48.s;
    particleTemplate->launchAngleDegrees = work->config->parameters->unk4C.s;
    particleTemplate->fadeInFrames = work->config->parameters->unk50.s;
    particleTemplate->lifetime = work->config->parameters->unk54.s;
    particleTemplate->fadeOutFrames = work->config->parameters->unk58.s;
    particleTemplate->scaleFactor = (f32) work->config->parameters->unk64.f;
    parameters4 = work->config->parameters;
    particleTemplate->loopTexture = parameters4->unk68.s;
    particleTemplate->textureFrames = effGetParameterWord(work, 0x1B);
    particleTemplate->textureFrameCount = effCountTextureFrameEntries(work, 0x1B);
    particleTemplate->texture = eff_getTexture(work);
    particleTemplate->textureFrameIndex = 0;
    particleTemplate->age = 0;
    particleTemplate->textureFrameTimer = effGetTextureFrameDuration(particleTemplate->textureFrames, particleTemplate->textureFrameIndex, particleTemplate->textureFrameCount);
    particleTemplate->unk74 = 16.0f;
    particleTemplate->unk78 = 16.0f;
    emitterIndex = 0;
    randomUnitScale = lbl_80348E14;
    angleDegrees = 0;
    work->worldPositionX = (f32) work->positionX;
    work->worldPositionY = (f32) work->positionY;
    work->worldPositionZ = (f32) work->positionZ;
    particleTemplate->origin = (void *) (&work->worldPositionX);
    work->worldRotationX = (s32) work->rotationX;
    work->worldRotationY = (s32) work->rotationY;
    work->worldRotationZ = (s32) work->rotationZ;
    particleTemplate->originRotation = (void *) (&work->worldRotationX);
    work->childCount = 0;
    particleTemplate->childCount = (void *) (&work->childCount);
    work->cycleComplete = 0;
    work->needsReset = 0;
    while (emitterIndex < (s32) work->unk22C) {
        origin.x = lbl_802B0FD0.smokeOrigin.x;
        origin.y = lbl_802B0FD0.smokeOrigin.y;
        origin.z = lbl_802B0FD0.smokeOrigin.z;
        emitter->spawnTimer = (s32)(((f32) work->unk230 * (randomUnitScale * (f32) rand())));
        if (randomPlacement == 1) {
            calcCirclePointXZ(emitter, &origin, (s32)((lbl_80348E1C * (lbl_80348E14 * (f32) rand()))), emitterRadius);
        } else {
            calcCirclePointXZ(emitter, &origin, angleDegrees, emitterRadius);
            /* [V] Loop entry bounds this unsigned halfword to 1..65535;
            * calcCirclePointXZ only writes the emitter vector. */
            angleDegrees += 0x168 / (s32) work->unk22C;
        }
        emitter++;
        emitterIndex += 1;
    }
}

/* NON_MATCHING: eff_smoke - pass 1: structured emitter loops and typed factory calls differ; all states reviewed. */
void eff_smoke(EffectTask *task) {
    f32 randomValue;
    f32 savedPositionZ;
    f32 savedPositionY;
    f32 savedPositionX;
    void * cleanupTemplate;
    s32 savedRotationZ;
    s32 savedRotationY;
    s32 savedRotationX;
    EffectTask *childTask;
    u32 emissionDuration;
    s32 spawnTimer;
    void * cleanupEmitters;
    EffectWork *work2;
    u32 duration;
    s32 spawnEmitterIndex;
    EffectEmitter *emitter;

    s16 emissionTimer;
    s32 emitterIndex;
    u8 state;
    EffectParticle *particleTemplate;
    EffectWork *work;
    EffectParticle *newTemplate;
    EffectScript *script;
    EffectEmitter *resetEmitter;

    work = task->work;
    work->unk172 = 0;
    work->unk170 = 0;
    if (task->flags & 0x20) {
        task->state = 0xFF;
    }
    if ((s32) lbl_80311AD4[6] == 0xF) {
        task->state = 0xFF;
    }
    state = task->state;
    switch ((s32) state) {                        /* irregular */
    case 0x0:
        task->priority = 0xFA;
        work->scriptEnabled = 1;
        if ((u32) work->config->parameters->wordCount.u < 0x1CU) {
            task->state = 4;
        } else {
            newTemplate = memCallocField(1, 0x7CU);
            effInitSmokeEmitters(work, newTemplate);
            work->effectData = newTemplate;
            scptTskInit(task);
            scptTskSetActorCallback(work, 0, effEmitSmokeFromActor);
            scptTskSetActorCallback(work, 0xD, effResetSmokeEmission);
            script = work->script;
            if (script != 0) {
                script->hidden = 0;
            }
            task->state = 1;
        case 0x1:
            if (scptTskUpdateActor(work) == 0) {
                work->cycleComplete = 0;
            }
        }
        break;
    case 0x2:
        emissionTimer = work->unk1FC;
        resetEmitter = work->unk25C;
        particleTemplate = work->effectData;
        if (emissionTimer > 0) {
            work->unk1FC = EffectSignedHalf((EffectSubWord(emissionTimer, 1U)));
            goto block_35;
        }
        if (emissionTimer == 0) {
            if ((u16)work->childCount == 0) {
                emitterIndex = 0;
                while (emitterIndex < (s32) work->unk22C) {
                    if (emitterIndex == 0) {
                        resetEmitter->spawnTimer = 0;
                    } else {
                        resetEmitter->spawnTimer = (s32)(((f32) work->unk230 * (lbl_80348E14 * (f32) rand())));
                    }
                    resetEmitter++;
                    emitterIndex += 1;
                }
                duration = -1U;
                emissionDuration = work->config->parameters->unk6C.u;
                if (emissionDuration != 0U) {
                    duration = emissionDuration;
                }
                work->unk1FC = EffectSignedHalf(duration);
                work->cycleComplete = 1;
                work->needsReset = 1;
                task->state = 1;
            }
        } else {
            block_35:
            if (scptTskUpdateActor(work) == 0) {
                emitter = resetEmitter;
                spawnEmitterIndex = 0;
                while (spawnEmitterIndex < (s32) work->unk22C) {
                    spawnTimer = emitter->spawnTimer;
                    if (spawnTimer == 0) {
                        savedPositionX = work->positionX;
                        savedPositionY = work->positionY;
                        savedPositionZ = work->positionZ;
                        savedRotationX = work->rotationX;
                        savedRotationY = work->rotationY;
                        savedRotationZ = work->rotationZ;
                        childTask = effCreateParticleTask(task, effSmokeParticleTask, work->unk178, work->config);
                        childTask->work->effectData = memCallocField(1, 0x7CU);
                        effParticleCopyRandomized(particleTemplate, childTask->work->effectData);
                        childTask->work->positionX = (f32) (work->positionX + emitter->x);
                        childTask->work->positionY = (f32) (work->positionY + emitter->y);
                        childTask->work->positionZ = (f32) (work->positionZ + emitter->z);
                        particleTemplate->origin = (EffectVec *) (&work->worldPositionX);
                        particleTemplate->originRotation = (void *) (&work->worldRotationX);
                        randomValue = (f32) rand();
                        vecExtendFromOrigin(&childTask->work->positionX, particleTemplate->origin, (work->unk258 * (lbl_80348E14 * randomValue)));
                        childTask->work->unk25C = task;
                        if (work->config->parameters->unk18.u & 0x80000) {
                            work2 = childTask->work;
                            work2->drawFlags = EffectSignedHalf(work2->config->parameters->unk18.u);
                        }
                        emitter->spawnTimer = (s32) work->unk22E;
                        work->positionX = savedPositionX;
                        work->positionY = savedPositionY;
                        work->positionZ = savedPositionZ;
                        work->rotationX = savedRotationX;
                        work->rotationY = savedRotationY;
                        work->rotationZ = savedRotationZ;
                    } else {
                        emitter->spawnTimer = (s32) (EffectSubWord(spawnTimer, 1U));
                    }
                    emitter++;
                    spawnEmitterIndex += 1;
                }
            }
        }
        break;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        cleanupEmitters = work->unk25C;
        cleanupTemplate = work->effectData;
        if (cleanupEmitters != 0) {
            memFreeField(cleanupEmitters);
        }
        if (cleanupTemplate != 0) {
            memFreeField(cleanupTemplate);
        }
        work->taskPool = 0;
        work->effectData = 0;
        work->unk25C = 0;
        mapReleaseTaskRecordAndCollider(task);
        break;
    case 0x4:
        if ((u32) work->config->parameters->wordCount.u >= 0x1CU) {
            task->state = 0;
        }
        break;
    }
    taskRunList(task->children);
}

/* NON_MATCHING: effUpdateAttachmentFromParameters - An out-of-line fabs call and register allocation differ; all eight callers ignore the incidental R3 result. */
void effUpdateAttachmentFromParameters(EffectWork *work, EffectScript *script) {
    s32 attachmentMode;
    s32 attachmentState;
    EffectParameters *parameters;

    parameters = work->config->parameters;
    attachmentMode = (s32)((f32) fabs((f32) parameters->unk44.s));
    switch (attachmentMode) {                              /* irregular */
    case 1:
        effSetControllerTransform(work, &parameters->unk24);
        return;
    case 0:
        attachmentState = script->attachmentState;
        if ((attachmentState == 1) || (attachmentState == 3)) {
            if ((u8) work->needsReset == 0) {
                script->attachmentState = 2;
                attachWorkToTargetNode(work);
            }
            script->attachmentState = 0;
            work->localTransform = 0;
        }
        return;
    }
}

/* NON_MATCHING: effInitAttachmentFromParameters - Signed-to-float literal relocation differs. */
void effInitAttachmentFromParameters(EffectWork *work) {
    EffectParameters *parameters;

    parameters = work->config->parameters;
    if ((s32)((f32) __fabs((f32) parameters->unk44.s)) == 1) {
        effSetControllerTransform(work, &parameters->unk24);
    }
}
