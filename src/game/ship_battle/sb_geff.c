#include "game/ship_battle/sb_geff.h"

/* [V] Complete bodies and owned numeric/string records reconstructed from
 * 801491CC-8014B6F8, 802B3918-802B39B8 and 8034A6E0-8034A740.
 * [I] Type/field names describe access layouts rather than recovered source. */
const sb_geffVector sb_geffZeroVector = {0.0f,0.0f,0.0f};
const sb_geffVector sb_geffParticleOrigins[2] = {{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f}};
const struct {
    char duplicateInit[48],textureLoadFailed[36],particleTaskFailed[36]; u32 unk78;
} sb_geffDiagnostics = {
    "ERROR:sb_geff_scptTskInit twice call!! #%d (%s)",
    "eff_smoke3: Texture Load failed.",
    "Effect: Particle task make failed.",0
};

typedef struct sb_geffScriptHandlerEntry { sb_geffScriptCallback callback; u32 unk4; } sb_geffScriptHandlerEntry;
typedef struct sb_geffSceneView { u32 unk0; s32 sceneId; } sb_geffSceneView;
typedef struct sb_geffCameraAnglesView { u8 unk0[0x1C]; s32 pitch,yaw; } sb_geffCameraAnglesView;
extern const sb_geffScriptHandlerEntry lbl_802B4118[47];
extern sb_geffSceneView lbl_80311AC0;
extern sb_geffCameraAnglesView lbl_80311970;

extern void debugPrintf(const char *,...);
extern void *memCallocField(s32,u32);
extern void memZeroFill(void *,u32);
extern void memFreeField(void *);
extern s32 strcmp(const char *,const char *);
extern void *memcpy(void *,const void *,u32);
extern s32 rand(void);
extern f64 __fabs(f64),pow(f64,f64),ceil(f64);
extern f32 fn_80291A5C(f32),njCos(s32),njSin(s32);
extern sb_geffTextureOrEventRecord *scptEventFindLowestOrderRecord(s32,u16);
extern void scptTskDestruct(void *);
extern s32 texLoadTexList(sb_geffTextureOrEventRecord *);
extern void texListRelease(sb_geffTextureOrEventRecord *,s32);
extern sb_geffNodeView *mldGetChunkPayload(sb_geffNodeView *);
extern sb_geffNodeView *mldFindNodeBySpecularColor(sb_geffNodeView *,u32);
extern s32 fldVisibilityGetIdSide(u16),fldVisibilityGetIdKey(u16),fldVisibilityGetIdDigit(u16),fldVisibilityIsEncodedId(u16);
extern UnkTask *mldFindTaskById(u32);
extern s32 effGetParentTaskStateIndex(sb_geffWork *);
extern void scptTskReleaseActor(sb_geffWork *);
extern s32 scptTskInit(UnkTask *);
extern void effScriptDrawNoOp(void),effFinishEffectCycle(void);
extern void effInitAttachmentFromParameters(sb_geffWork *);
extern void motionSetByIndex(sb_geffWork *,s32,f32),motionSetSecondaryByIndex(sb_geffWork *,s32);
extern sb_geffTextureOrEventRecord *eff_getTexture(sb_geffWork *);
extern s32 scptTskUpdateActor(sb_geffWork *),scptTskConsumeActorTaskRequest(sb_geffWork *);
extern void effUpdateWorldTransformAndMatrix(sb_geffWork *,sb_geffMatrix *);
extern void fn_80299040(sb_geffTextureOrEventRecord *),drawStatePush(sb_geffDrawState *);
extern void effSetControllerTransform(sb_geffWork *,sb_geffParameterValue *);
extern void taskPoolDestroyTasks(sb_geffTaskPool *,s32);
extern void effResetEmissionPoints(sb_geffWork *);
extern UnkTask *effFindReusableTask(sb_geffTaskPool *,s32);
extern void effInitParticleFromEmitterTemplate(sb_geffSmokeEmitterController *,sb_geffSmokeParticle *);
extern void calcCirclePointXZ(sb_geffEmissionPoint *,const sb_geffVector *,s32,f32);
extern s32 effOffsetPointRadially(sb_geffVector *,const sb_geffVector *,s32,f32);
extern void effDestroyTaskPool(sb_geffTaskPool *,s32),effFreeWorkBuffers(sb_geffWork *);
extern void mapReleaseTaskRecordAndCollider(UnkTask *);
extern void drawStateInitDefault(sb_geffDrawState *);
extern void setBlendModeFactors(sb_geffDrawState *,s32,u8 *);
extern f32 effColorByteToSignedFloat(s32);
extern s32 effCountTextureFrameEntries(sb_geffWork *,s32),effGetTextureFrameDuration(u32 *,s32,s32),effGetTextureFrameId(u32 *,s32,s32);
extern s32 effUsesSpriteParticle(sb_geffWork *);
extern f32 effCalcScaledModelRadius(s32,sb_geffNodeView *,sb_geffVector *);
extern sb_geffTaskPool *effAllocTaskPool(s32);
extern void njCalcPoint(sb_geffMatrix *,sb_geffVector *,sb_geffVector *);
extern void effVecRotateXZAroundPoint(sb_geffVector *,sb_geffVector *,s32);
extern void taskPoolReleaseSlot(sb_geffTaskPool *,s32);
extern void drawStatePop(s32);
extern void njPushMatrixEx(void),fn_80286EE8(void),fn_8028B498(void),njPopMatrixEx(void);
extern void njUnitMatrix(sb_geffMatrix *);
extern void njSetMatrix(sb_geffMatrix *,sb_geffAngles *);
extern void njTranslateEx(sb_geffVector *);
extern void njRotateEx(sb_geffAngles *,s32);
extern void effMatrixToAnglesYXZ(sb_geffMatrix *,sb_geffAngles *);
extern void vecCalcDirectionAnglesMasked(sb_geffVector *,sb_geffVector *,sb_geffAngles *,s32,s32);
extern void effDrawModelAndAdvanceMotion(sb_geffWork *,s32,u32);
extern void fn_80298FE4(s32);
extern void fn_8028A8C0(sb_geffTexturedVertex *,s32,s32);

/* [V] The lookup is expanded at both manager states in the reference. */
#define SB_GEFF_STATUS(work,result) do { \
    sb_geffTextureOrEventRecord *texture; sb_geffEventRequestStatus *textureStatus; \
    if ((work) != 0 && (work)->resource != 0 && \
        (texture = scptEventFindLowestOrderRecord(9,(u16)(work)->resource->actorId)) != 0) { \
        textureStatus = texture->unkC; textureStatus->status = 2; \
        (result) = texture->unk8 >> 16; \
        if ((result) < 3) scptTskDestruct(textureStatus->scriptTask); \
    } else (result) = 0; \
} while (0)

/* [I] Auto-inlined normalization preserves the original first two literal slots;
 * the unreferenced out-of-line copy is eligible for linker dead stripping. */
static void sbGeffNormalize(sb_geffWork *work)
{
    if (work->colorOffsets.red == -1.0f && work->colorOffsets.green == -1.0f && work->colorOffsets.blue == -1.0f) {
        work->colorOffsets.blue = work->colorOffsets.green = work->colorOffsets.red = 0.0f;
    }
}

const char sb_geffManagerResourceName[4] = "man";

static inline s32 sbGeffScene(void)
{
    s32 result = 0;
    if (lbl_80311AC0.sceneId >= 500 && lbl_80311AC0.sceneId < 600) result = 1;
    return result;
}

#pragma dont_inline on

/* NON_MATCHING: sb_geff_man - manager switch, maximum-loop setup and work-pointer register scheduling differ */
void sb_geff_man(UnkTask *task)
{
    sb_geffWork *work = task->unk24;
    sb_geffWork *managerWork = work;
    sb_geffScheduleParameters *parameters;
    sb_geffScheduleEntry *entry;
    s32 parameterWordLimit,requestState;
    u32 lastTriggerFrame;
    s32 parameterWordIndex;
    switch (task->unk19[0]) {
    case 0:
        managerWork->phaseFrameCounter = 0;
        lastTriggerFrame = 0;
        parameters = (sb_geffScheduleParameters *)managerWork->resource->parameters;
        parameterWordLimit = parameters->wordCount - 1;
        entry = parameters->entries;
        for (parameterWordIndex = 1; (s32)parameterWordIndex < parameterWordLimit; ++entry,parameterWordIndex += 2) {
            if (entry->triggerFrame > lastTriggerFrame) lastTriggerFrame = entry->triggerFrame;
        }
        managerWork->scheduleEndOrParticleCount = lastTriggerFrame + 1;
        sb_geff_scptTskInit(task);
        work->initialized = 1;
        task->unk19[0] = 1;
    case 1:
        SB_GEFF_STATUS(work,requestState);
        switch (requestState) {
        case 0: break;
        case 1: task->unk19[0] = 2; break;
        case 2: sb_geffResetScheduledChildren(work); break;
        }
        break;
    case 2:
        if (sb_geffStepChildSchedule(managerWork,0) == 0) task->unk19[0] = 1;
        SB_GEFF_STATUS(work,requestState);
        if (requestState == 2) {
            sb_geffResetScheduledChildren(work);
            task->unk19[0] = 1;
        }
        break;
    case 3: break;
    case 4:
    case 255:
        sb_geffResetScheduledChildren(work);
        scptTskReleaseActor(work);
        task->unk18 |= 0x40;
        break;
    }
}

s32 sb_geff_scptTskInit(UnkTask *task)
{
    sb_geffWork *work = task->unk24;
    sb_geffScriptContext *scriptContext;
    s32 callbackIndex;
    u16 visibilityId;
    if (work->scriptContext != 0) {
        debugPrintf(sb_geffDiagnostics.duplicateInit,work->actorId,work->resource->name);
    }
    if (work->scriptContext == 0) {
        work->scriptContext = memCallocField(1,0x320);
        if (work->scriptContext == 0) return 0;
    }
    scriptContext = work->scriptContext;
    scriptContext->task = task;
    for (callbackIndex = 0; callbackIndex < 47; ++callbackIndex) scriptContext->callbacks[callbackIndex] = lbl_802B4118[callbackIndex].callback;
    scriptContext->finishCallback = 0;
    scriptContext->unk8 = 0;
    scriptContext->unk90 = 0;
    scriptContext->unk18 = -1;
    scriptContext->flags &= ~0x100;
    scriptContext->flags &= ~8;
    scriptContext->flags &= ~2;
    scriptContext->flags &= ~0x80;
    scriptContext->attachmentMode = 0;
    scriptContext->attachmentNode = 0;
    scriptContext->attachmentTargetId = 0;
    if (work->resource != 0 &&
        ((work->actorId >= 3000 && work->actorId <= 3999) ||
         (work->actorId >= 50100 && work->actorId <= 50999) ||
         strcmp(sb_geffManagerResourceName,work->resource->name) == 0)) {
        scriptContext->flags |= 0x80;
        scriptContext->unk19C = 1.0f;
    }
    scriptContext->unk1E = -1;
    scriptContext->unk6C = 0;
    scriptContext->unk70 = 1;
    scriptContext->unk74 = 0;
    if (work->resource->texture != 0) texLoadTexList(work->resource->texture);
    if (work->owner != 0) {
        visibilityId = work->owner->visibilityId;
        if (visibilityId == 0xFFFF) visibilityId = work->actorId;
    } else visibilityId = work->actorId;
    scriptContext->idSide = fldVisibilityGetIdSide(visibilityId);
    scriptContext->idKey = fldVisibilityGetIdKey(visibilityId);
    scriptContext->idDigit = fldVisibilityGetIdDigit(visibilityId);
    scriptContext->unkE = 0;
    if (fldVisibilityIsEncodedId(visibilityId)) scriptContext->flags |= 0x40;
    else scriptContext->flags &= ~0x40;
    if (scriptContext->flags & 0x40) {
        s32 mode = 0;
        if (scriptContext->idSide == 1) mode = 3;
        scriptContext->unkE = mode;
    }
    scriptContext->flags |= 0x10;
    scriptContext->redMarker = mldFindNodeBySpecularColor(mldGetChunkPayload(work->model),0xFF0000);
    scriptContext->greenMarker = mldFindNodeBySpecularColor(mldGetChunkPayload(work->model),0xFF00);
    scriptContext->blueMarker = mldFindNodeBySpecularColor(mldGetChunkPayload(work->model),0xFF);
    scriptContext->unkE0 = 0;
    scriptContext->unk12C = 0;
    scriptContext->unk94 = 0;
    scriptContext->unk124 = 0;
    scriptContext->unk170 = 0;
    scriptContext->unkD8 = 0;
    scriptContext->unkC = 0;
    memZeroFill(scriptContext->unk1A4,0xBC);
    if (scriptContext->redMarker != 0 && scriptContext->redMarker->child != 0) {
        scriptContext->redMarkerChildAngles.u[0] = scriptContext->redMarker->child->angleWords.u[0];
        scriptContext->redMarkerChildAngles.u[1] = scriptContext->redMarker->child->angleWords.u[1];
        scriptContext->redMarkerChildAngles.u[2] = scriptContext->redMarker->child->angleWords.u[2];
    }
    return 1;
}

void sb_geffResetScheduledChildren(sb_geffWork *work)
{
    sb_geffScheduleParameters *parameters = (sb_geffScheduleParameters *)work->resource->parameters;
    UnkTask *child;
    s32 parameterWordLimit;
    sb_geffScheduleEntry *entry;
    s32 parameterWordIndex;
    u32 actorIdOffset;
    if (parameters != 0) {
        parameterWordLimit = parameters->wordCount;
        parameterWordLimit = parameterWordLimit - 1;
        actorIdOffset = work->actorIdOffset;
        entry = parameters->entries;
        work->phaseFrameCounter = 0;
        for (parameterWordIndex = 1; parameterWordIndex < parameterWordLimit; ++entry,parameterWordIndex += 2) {
            child = mldFindTaskById(actorIdOffset + entry->actorIdOffset);
            if (child != 0 && ((sb_geffWork *)child->unk24)->initialized == 1 &&
                effGetParentTaskStateIndex(child->unk24) == 1) {
                ((sb_geffWork *)child->unk24)->resetRequested = 1;
                child->unk19[0] = 1;
            }
        }
    }
}

/* NON_MATCHING: sb_geffStepChildSchedule - parameter, base and iterator registers differ in the complete trigger and wrap paths */
s32 sb_geffStepChildSchedule(sb_geffWork *work,s32 unused)
{
    const sb_geffScheduleParameters *parameters = (const sb_geffScheduleParameters *)work->resource->parameters;
    const sb_geffScheduleEntry *entry;
    UnkTask *child;
    sb_geffWork *childWork;
    s32 parameterWordIndex,parameterWordLimit;
    u32 actorIdOffset;
    if (parameters == 0) return 0;
    actorIdOffset = work->actorIdOffset;
    entry = parameters->entries;
    parameterWordLimit = parameters->wordCount - 1;
    for (parameterWordIndex = 1; parameterWordIndex < parameterWordLimit; ++entry,parameterWordIndex += 2) {
        if (entry->actorIdOffset != 0 && (u32)(s32)work->phaseFrameCounter == entry->triggerFrame) {
            child = mldFindTaskById(actorIdOffset + entry->actorIdOffset);
            if (child != 0) {
                childWork = child->unk24;
                if ((childWork->initialized == 1) != 0 && child->unk19[0] == 1) {
                    childWork->startRequested = 1;
                    child->unk19[0] = 2;
                }
            }
        }
    }
    if (work->phaseFrameCounter == work->scheduleEndOrParticleCount) {
        work->phaseFrameCounter = 0;
        return parameters->playOnce == 0;
    }
    work->phaseFrameCounter++;
    return 1;
}

#pragma dont_inline off
/* NON_MATCHING: sb_geff_smoke3 - state/flag branches, inline child initialization and allocation reload scheduling differ */
void sb_geff_smoke3(UnkTask *task)
{
    sb_geffWork *work = task->unk24;
    sb_geffParameters *parameters = work->resource->parameters;
    sb_geffSmokeEmitterController *emitter;
    sb_geffScriptContext *scriptContext;
    sb_geffEmissionPoint *points,*point;
    sb_geffTaskPool *pool;
    UnkTask *child;
    UnkTask **slot;
    sb_geffWork *childWork;
    sb_geffResource *resource;
    sb_geffSmokeParticle *particle;
    s32 actorUpdateResult,spawnIntervalRange,randomLayout,pointIndex,poolSlotIndex;
    u16 flags;
    f32 emissionRadius,angleDegrees;
    if (task->unk18 & 0x60) task->unk19[0] = 255;
    switch (task->unk19[0]) {
    case 0:
        task->unk1B = 250;
        work->initialized = 1;
        if (work->resource->parameters->wordCount < 55) {
            task->unk19[0] = 4;
            break;
        }
        scptTskInit(task);
        if (work->scriptContext != 0) {
            work->scriptContext->drawBlocked = 0;
            work->scriptContext->callbacks[0] = effScriptDrawNoOp;
            work->scriptContext->finishCallback = effFinishEffectCycle;
        }
        effInitAttachmentFromParameters(work);
        motionSetByIndex(work,0,1.0f);
        motionSetSecondaryByIndex(work,1);
        work->texture = eff_getTexture(work);
        if (work->texture != 0 && texLoadTexList(work->texture) == -1)
            debugPrintf(sb_geffDiagnostics.textureLoadFailed);
        emitter = memCallocField(1,0x108);
        sb_geffInitSmokeEmitterController(work,emitter);
        work->effectState = emitter;
        if (parameters->values[17].u != 0) {
            ((sb_geffWork *)task->unk24)->startRequested = 1;
            task->unk19[0] = 2;
        } else {
            ((sb_geffWork *)task->unk24)->resetRequested = 1;
            task->unk19[0] = 1;
        }
    case 1:
        if (work->taskPool != 0) {
            if (work->taskPool->count != 0) {
                emitter = work->effectState;
                task->unk19[0] = 2;
                actorUpdateResult = scptTskUpdateActor(work);
                effUpdateWorldTransformAndMatrix(work,&emitter->particleTemplate.emitterMatrix);
                task->unk19[0] = 1;
                if (emitter->flags & 2) {
                    work->scheduleEndOrParticleCount = 0;
                    fn_80299040(work->texture);
                    drawStatePush(&emitter->drawState);
                }
            } else if (!sbGeffScene()) {
                actorUpdateResult = scptTskUpdateActor(work);
            }
        } else if (!sbGeffScene()) {
            actorUpdateResult = scptTskUpdateActor(work);
        }
        if (sbGeffScene()) return;
        if (actorUpdateResult != 0 && parameters->values[17].u != 0 && scptTskConsumeActorTaskRequest(work) == 1) {
            ((sb_geffWork *)task->unk24)->startRequested = 1;
            task->unk19[0] = 2;
        }
        break;
    case 2:
        emitter = work->effectState;
        scriptContext = work->scriptContext;
        if (work->startRequested != 0) {
            pointIndex = (s32)(f32)__fabs((f64)(f32)parameters->values[16].s);
            if (pointIndex == 1) effSetControllerTransform(work,&parameters->values[8]);
            else if (pointIndex == 0) scriptContext->attachmentMode = 0;
            if (work->taskPool != 0 && work->taskPool->count != 0)
                taskPoolDestroyTasks(work->taskPool,work->poolCapacity);
            work->unk1EC = 0;
            effResetEmissionPoints(work);
            work->startRequested = 0;
            points = work->emissionPoints;
        } else points = work->emissionPoints;
        scptTskUpdateActor(work);
        effUpdateWorldTransformAndMatrix(work,&emitter->particleTemplate.emitterMatrix);
        work->scaleStep.x = work->scale.x * (emitter->scaleRatio - 1.0f);
        work->scaleStep.y = work->scale.y * (emitter->scaleRatio - 1.0f);
        work->scaleStep.z = work->scale.z * (emitter->scaleRatio - 1.0f);
        if (work->phaseFrameCounter > 0) work->phaseFrameCounter--;
        else if (work->phaseFrameCounter == 0) {
            task->unk19[0] = 1;
            if (emitter->flags & 2) {
                work->scheduleEndOrParticleCount = 0;
                fn_80299040(work->texture);
                drawStatePush(&emitter->drawState);
            }
            break;
        }
        spawnIntervalRange = parameters->values[44].s - parameters->values[45].s;
        if (spawnIntervalRange < 0) spawnIntervalRange = 0;
        randomLayout = parameters->values[31].s;
        emissionRadius = parameters->values[25].f;
        for (pointIndex = 0,point = points; pointIndex < work->emissionPointCount; ++pointIndex,++point) {
            if (point->spawnDelay == 0) {
                child = 0;
                pool = work->taskPool;
                if (pool->count >= (u32)(work->poolCapacity - 1))
                    child = effFindReusableTask(pool,work->poolCapacity);
                if (child != 0) {
                    child->unk19[0] = 6;
                } else {
                    resource = work->resource;
                    flags = work->inheritedFlags;
                    child = taskCreateAfterParentWithWork(task,sb_geffSmokeParticleTask,0x270);
                    /* [V] The diagnostic does not abort this allocation path. */
                    if (child == 0) debugPrintf(sb_geffDiagnostics.particleTaskFailed);
                    child->unk18 |= 1;
                    child->unk24 = child + 1;
                    if (child != 0) {
                        childWork = child->unk24;
                        childWork->resource = resource;
                        if (resource->firstTask == 0) resource->firstTask = child;
                        childWork->scriptContext = 0;
                        childWork->unk268 = 0;
                        childWork->taskPool = 0;
                        childWork->effectState = 0;
                        childWork->emissionPoints = 0;
                        childWork->unk14 = -1;
                        childWork->flags = 0;
                        childWork->unk30 = 8;
                        childWork->unk34 = 6;
                        childWork->inheritedFlags = flags;
                        childWork->actorId = resource->actorId;
                        childWork->unk1BC = 0;
                        childWork->model = ((sb_geffWork *)task->unk24)->model;
                        childWork->renderFlags = ((sb_geffWork *)task->unk24)->renderFlags;
                    }
                    pool = work->taskPool;
                    slot = pool->tasks;
                    for (poolSlotIndex = 0; poolSlotIndex < work->poolCapacity; ++slot,++poolSlotIndex) {
                        if (*slot == 0) {
                            ((sb_geffWork *)child->unk24)->poolSlot = poolSlotIndex;
                            *slot = child;
                            work->taskPool->count++;
                            break;
                        }
                    }
                    if (poolSlotIndex == work->poolCapacity) child->unk19[0] = 255;
                }
                particle = memCallocField(1,0x80);
                ((sb_geffWork *)child->unk24)->effectState = particle;
                effInitParticleFromEmitterTemplate(emitter,((sb_geffWork *)child->unk24)->effectState);
                childWork = child->unk24;
                particle = childWork->effectState;
                if (emissionRadius != 0.0f) {
                    if (randomLayout != 0) {
                        angleDegrees = points->arcDegrees * (rand() * 0.000030517578f);
                        calcCirclePointXZ(point,&sb_geffParticleOrigins[1],(s32)angleDegrees,emissionRadius);
                        particle->heading = 182.04445f * (-angleDegrees - 90.0f);
                    } else particle->heading = -16384 - point->angle;
                    effOffsetPointRadially(&childWork->position,&sb_geffParticleOrigins[1],1,
                                work->spawnRadiusRandomRange * (rand() * 0.000030517578f));
                } else if (randomLayout == 0) particle->heading = -16384 - point->angle;
                /* [V] This copy follows and overwrites the position adjustment. */
                ((sb_geffWork *)child->unk24)->position = point->position;
                point->spawnDelay = (s16)parameters->values[45].s +
                    (s32)((f32)spawnIntervalRange * (rand() * 0.000030517578f));
                if (point->spawnDelay == 0) point->spawnDelay = 1;
            } else point->spawnDelay--;
        }
        if (emitter->flags & 2) {
            work->scheduleEndOrParticleCount = 0;
            fn_80299040(work->texture);
            drawStatePush(&emitter->drawState);
        }
        break;
    case 3:
    case 255:
        scptTskReleaseActor(work);
        effDestroyTaskPool(work->taskPool,work->poolCapacity);
        if (work->texture != 0 && work->texture->unk0->unk8 != 0)
            texListRelease(work->texture,0);
        effFreeWorkBuffers(work);
        work->taskPool = 0;
        work->effectState = 0;
        work->emissionPoints = 0;
        mapReleaseTaskRecordAndCollider(task);
        break;
    case 4:
        if (work->resource->parameters->wordCount >= 55) task->unk19[0] = 0;
        break;
    }
}

#pragma dont_inline off
/* NON_MATCHING: sb_geffInitSmokeEmitterController - conversion-stack slots, reciprocal branches and capacity temporaries differ */
void sb_geffInitSmokeEmitterController(sb_geffWork *work,sb_geffSmokeEmitterController *emitter)
{
    sb_geffParameters *parameters = work->resource->parameters;
    sb_geffEmissionPoint *points;
    /* [V] Mode 1 of setBlendModeFactors can read the incoming stack byte. */
    u8 blendAlpha,red,green,blue;
    f32 arcDegrees,minimumSpawnInterval,spawnRate,effectiveLifetime,requiredParticleSlots,scaleYSquared;
    s32 pitchDegrees,pitchAngle,poolCapacity;
    s16 initialSpawnDelayRange;
    if (work->emissionPoints != 0) {
        memFreeField(work->emissionPoints);
        work->emissionPoints = 0;
    }
    drawStateInitDefault(&emitter->drawState);
    setBlendModeFactors(&emitter->drawState,parameters->values[19].s,&blendAlpha);
    emitter->sprite.color.r = red = parameters->values[20].u;
    emitter->sprite.color.g = green = parameters->values[21].u;
    emitter->sprite.color.b = blue = parameters->values[22].u;
    if (emitter->sprite.color.r != 0 || emitter->sprite.color.g != 0 ||
        emitter->sprite.color.b != 0) emitter->sprite.useTint = 1;
    else emitter->sprite.useTint = 0;
    work->colorOffsets.red = effColorByteToSignedFloat(red);
    work->colorOffsets.green = effColorByteToSignedFloat(green);
    work->colorOffsets.blue = effColorByteToSignedFloat(blue);
    sbGeffNormalize(work);
    work->unk176 = parameters->values[23].u != 0 ? 0 : 3;
    emitter->orientationMode = parameters->values[24].s;
    arcDegrees = parameters->values[26].f;
    if (arcDegrees == 0.0f) arcDegrees = 360.0f;
    work->emissionPointCount = parameters->values[30].u;
    if (work->emissionPointCount > 0) work->emissionPoints = memCallocField(1,work->emissionPointCount * sizeof(*points));
    else work->emissionPoints = 0;
    points = work->emissionPoints;
    if (points == 0) return;
    points->arcDegrees = arcDegrees;
    work->spawnRadiusRandomRange = parameters->values[32].f;
    emitter->particleTemplate.speed = parameters->values[33].f;
    emitter->speedRandomRange = parameters->values[34].f;
    emitter->particleTemplate.acceleration = parameters->values[35].f;
    emitter->accelerationRandomRange = parameters->values[36].f;
    emitter->particleTemplate.orbitStep = 182.04445f * parameters->values[37].f;
    emitter->orbitAcceleration = 182.04445f * parameters->values[38].f;
    pitchDegrees = parameters->values[39].s;
    emitter->pitch = 182.04445f * -(f32)pitchDegrees;
    emitter->fadeInFrames = parameters->values[41].s;
    emitter->lifetime = parameters->values[42].s;
    emitter->fadeOutFrames = parameters->values[43].s;
    emitter->fadeInStep = emitter->fadeInFrames == 0 ? 1.0f : 1.0f / (f32)emitter->fadeInFrames;
    emitter->fadeOutStep = emitter->fadeOutFrames == 0 ? 1.0f : 1.0f / (f32)emitter->fadeOutFrames;
    emitter->scaleRatio = parameters->values[48].f;
    if (emitter->scaleRatio == 0.0f) emitter->scaleRatio = 1.0f;
    emitter->rollStep = 182.04445f * parameters->values[51].f;
    if (parameters->values[52].u != 0) emitter->flags |= 1;
    pitchAngle = 182.04445f * (f32)pitchDegrees;
    emitter->verticalSpeedFactor = njCos(pitchAngle);
    emitter->radialSpeedFactor = njSin(pitchAngle);
    emitter->textureFrames = &parameters->values[54].u;
    emitter->textureFrameCount = effCountTextureFrameEntries(work,54);
    emitter->particleTemplate.textureFrame = 0;
    emitter->particleTemplate.age = 0;
    emitter->particleTemplate.textureTicks = effGetTextureFrameDuration(emitter->textureFrames,0,emitter->textureFrameCount);
    if (emitter->textureFrameCount >= 1) emitter->flags |= 4;
    emitter->sprite.unk1A = 0;
    emitter->sprite.unk18 = 0;
    emitter->sprite.texture = work->texture;
    emitter->sprite.unkA = 0;
    parameters = work->resource->parameters;
    emitter->alphaFactor = (f32)blendAlpha * 0.003921569f;
    emitter->drawState.renderFlags = work->renderFlags;
    emitter->sprite.premultiplyAlpha = parameters->values[19].s == 3 ? 1 : 0;
    if (effUsesSpriteParticle(work) != 0) emitter->flags |= 2;
    if (emitter->flags & 2) {
        scaleYSquared = pow(work->scale.y,2.0);
        emitter->particleTemplate.clipRadius = fn_80291A5C(scaleYSquared + (f32)pow(work->scale.x,2.0));
    } else emitter->particleTemplate.clipRadius = effCalcScaledModelRadius(7,mldGetChunkPayload(work->model),&work->scale);
    initialSpawnDelayRange = parameters->values[46].s;
    work->initialSpawnDelayRange = initialSpawnDelayRange;
    minimumSpawnInterval = (f32)parameters->values[45].u;
    if ((s32)minimumSpawnInterval <= 0) minimumSpawnInterval = 1.0f;
    spawnRate = 1.0f / minimumSpawnInterval;
    if (parameters->values[53].u != 0) {
        if ((u32)(s32)emitter->lifetime > parameters->values[53].u) effectiveLifetime = (f32)parameters->values[53].u;
        else effectiveLifetime = (f32)emitter->lifetime;
    } else effectiveLifetime = (f32)emitter->lifetime;
    requiredParticleSlots = (f32)initialSpawnDelayRange + effectiveLifetime;
    requiredParticleSlots = 2.0f + requiredParticleSlots;
    requiredParticleSlots = (f32)(work->emissionPointCount + 1) * requiredParticleSlots;
    requiredParticleSlots = spawnRate * requiredParticleSlots;
    poolCapacity = 1.0f + (f32)ceil(requiredParticleSlots);
    if (poolCapacity < work->emissionPointCount) poolCapacity = work->emissionPointCount;
    work->taskPool = effAllocTaskPool(poolCapacity);
    work->poolCapacity = poolCapacity;
}

#pragma dont_inline on

/* NON_MATCHING: sb_geffSmokeParticleTask - scratch-register choice and zero-scale float comparison scheduling remain different after timed permutation and three source-shape attempts */
void sb_geffSmokeParticleTask(UnkTask *task)
{
    sb_geffParameters *parameters;
    UnkTask *parentTask;
    sb_geffWork *work = task->unk24;
    sb_geffWork *emitterWork;
    sb_geffSmokeParticle *particle;
    sb_geffSmokeEmitterController *emitter = 0;
    sb_geffVector localPosition,radialOrigin;
    f32 randomScale,scaleFactor,radialDistance,randomFraction;
    s32 drawBlocked,hasRadialDirection;
    parameters = work->resource->parameters;
    particle = work->effectState;
    parentTask = task->unk8;
    if (task->unk18 & 0x20) task->unk19[0] = 255;
    else if (parentTask->unk18 & 0x40) {
        if (task->unk19[0] == 3) task->unk19[0] = 5;
        else task->unk19[0] = 255;
    } else {
        emitterWork = parentTask->unk24;
        emitter = emitterWork->effectState;
    }
    switch (task->unk19[0]) {
    case 0:
        task->unk1B = 251;
        work->texture = emitterWork->texture;
        work->unk176 = emitterWork->unk176;
        task->unk19[0] = 6;
    case 6:
        memcpy(&particle->emitterMatrix,&emitter->particleTemplate.emitterMatrix,0x40);
        particle->localPosition = work->position;
        work->worldPosition = emitterWork->worldPosition;
        work->worldAngles = emitterWork->worldAngles;
        if (emitter->orientationMode == 3) particle->emitterAngles = emitterWork->angles;
        work->scale = emitterWork->scale;
        work->colorOffsets = emitterWork->colorOffsets;
        particle->clipRadiusStep = (emitter->scaleRatio - 1.0f) * particle->clipRadius;
        randomScale = parameters->values[47].f;
        if (randomScale >= 0.001f) {
            randomFraction = rand() * 0.000030517578f;
            scaleFactor = (randomScale - 1.0f) * randomFraction + 1.0f;
            work->scale.x *= scaleFactor;
            work->scale.y *= scaleFactor;
            work->scale.z *= scaleFactor;
            particle->clipRadius *= scaleFactor;
        }
        if (emitter->fadeInFrames > 0) work->colorOffsets.alpha = -1.0f;
        else work->colorOffsets.alpha = 0.0f;
        work->phaseFrameCounter = parameters->values[40].s;
        if (parameters->values[49].u != 0) work->angles.z = 65536.0f * (rand() * 0.000030517578f);
        else work->angles.z = 182.04445f * parameters->values[50].f;
        if (emitterWork->motion != 0) {
            work->motion = emitterWork->motion;
            work->motionFrame = 0.0f;
            work->motionSpeed = emitterWork->motionSpeed;
            work->unk19C = 1;
        }
        if (emitterWork->unkEC != 0) work->unkEC = emitterWork->unkEC;
        task->unk19[0] = 1;
    case 1:
        if (parameters->values[16].s <= -1) {
            memcpy(&particle->emitterMatrix,&emitter->particleTemplate.emitterMatrix,0x40);
            work->worldPosition = emitterWork->worldPosition;
            work->worldAngles = emitterWork->worldAngles;
            if (emitter->orientationMode == 3) particle->emitterAngles = emitterWork->angles;
        }
        if (particle->age < emitter->fadeInFrames)
            work->colorOffsets.alpha = emitter->fadeInStep * (f32)particle->age + -1.0f;
        else if (particle->age == emitter->fadeInFrames) work->colorOffsets.alpha = 0.0f;
        else if (particle->age > emitter->lifetime - emitter->fadeOutFrames)
            work->colorOffsets.alpha = emitter->fadeOutStep * (f32)(emitter->lifetime - particle->age) + -1.0f;
        else if (particle->age == emitter->lifetime) work->colorOffsets.alpha = -1.0f;
        if (emitterWork->scriptContext != 0) drawBlocked = emitterWork->scriptContext->drawBlocked;
        else drawBlocked = 1;
        if (drawBlocked == 0) {
            if (work->unk184 == 0) {
                localPosition = particle->localPosition;
                if (parameters->values[27].u != 0) {
                    localPosition.x *= parameters->values[28].f;
                    localPosition.z *= parameters->values[29].f;
                }
                njCalcPoint(&particle->emitterMatrix,&localPosition,&work->position);
                work->position.x += work->worldPosition.x;
                work->position.y += work->worldPosition.y;
                work->position.z += work->worldPosition.z;
            }
            if (work->phaseFrameCounter == 0) sb_geffDrawSmokeParticle(work,emitterWork);
        }
        radialOrigin = sb_geffParticleOrigins[0];
        hasRadialDirection = 0;
        particle->localPosition.y += particle->speed * emitter->verticalSpeedFactor;
        radialDistance = particle->speed * emitter->radialSpeedFactor;
        if (__fabs((f64)radialDistance) >= 0.0010000000474974513) {
            if (parameters->values[24].u == 0 || parameters->values[24].u == 4)
                hasRadialDirection = effOffsetPointRadially(&particle->localPosition,&radialOrigin,0,radialDistance);
            else {
                radialOrigin.y = particle->localPosition.y;
                hasRadialDirection = effOffsetPointRadially(&particle->localPosition,&radialOrigin,1,radialDistance);
            }
        }
        particle->speed += particle->acceleration;
        if ((particle->orbitStep != 0 || emitter->orbitAcceleration != 0) && hasRadialDirection != 0) {
            effVecRotateXZAroundPoint(&particle->localPosition,&radialOrigin,particle->orbitStep);
            particle->heading -= particle->orbitStep;
            particle->orbitStep += emitter->orbitAcceleration;
        }
        work->scale.x += emitterWork->scaleStep.x;
        work->scale.y += emitterWork->scaleStep.y;
        work->scale.z += emitterWork->scaleStep.z;
        particle->clipRadius += particle->clipRadiusStep;
        if (work->scale.x < 0.0f) work->scale.x = 0.0f;
        if (work->scale.y < 0.0f) work->scale.y = 0.0f;
        if (work->scale.z < 0.0f) work->scale.z = 0.0f;
        if (work->scale.x == 0.0f && work->scale.y == 0.0f && work->scale.z == 0.0f) {
            task->unk19[0] = 4;
            break;
        }
        if ((emitter->flags & 4) && work->phaseFrameCounter == 0) {
            if (particle->textureTicks == 0 && particle->textureFrame < emitter->textureFrameCount) {
                particle->textureFrame++;
                if (particle->textureFrame == emitter->textureFrameCount && (emitter->flags & 1))
                    particle->textureFrame = 0;
                if (particle->textureFrame < emitter->textureFrameCount)
                    particle->textureTicks = (s16)effGetTextureFrameDuration(emitter->textureFrames,particle->textureFrame,emitter->textureFrameCount) - 1;
            } else if (particle->textureFrame != emitter->textureFrameCount) particle->textureTicks--;
            if (particle->textureFrame == emitter->textureFrameCount && particle->textureFrame > 0)
                particle->textureFrame = emitter->textureFrameCount - 1;
        }
        if (particle->age == emitter->lifetime) {
            if (parentTask->unk19[0] != 1) task->unk19[0] = 4;
            else task->unk19[0] = 2;
            break;
        }
        if (work->phaseFrameCounter == 0) particle->age++;
        else work->phaseFrameCounter--;
        break;
    case 4:
        if (particle != 0) memFreeField(particle);
        work->taskPool = 0;
        work->effectState = 0;
        work->emissionPoints = 0;
        task->unk19[0] = 3;
        break;
    case 2:
        taskPoolReleaseSlot(emitterWork->taskPool,work->poolSlot);
    case 255:
        if (particle != 0) memFreeField(particle);
        work->taskPool = 0;
        work->effectState = 0;
        work->emissionPoints = 0;
        task->unk19[0] = 5;
    case 5:
        mapReleaseTaskRecordAndCollider(task);
        break;
    case 254:
        break;
    default:
        if (parentTask->unk19[0] == 1) {
            taskPoolReleaseSlot(emitterWork->taskPool,work->poolSlot);
            task->unk19[0] = 5;
        }
        break;
    }
    if (emitter != 0 && task->unk19[0] != 5) emitterWork->scheduleEndOrParticleCount++;
    if (emitter != 0 && (u32)(s32)emitterWork->scheduleEndOrParticleCount == emitterWork->taskPool->count &&
        (emitter->flags & 2)) drawStatePop(0);
}

#define SB_GEFF_PUSH() do { njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); } while (0)

void sb_geffDrawSmokeParticle(sb_geffWork *work,sb_geffWork *emitterWork)
{
    s32 savedRoll = work->angles.z;
    sb_geffSmokeEmitterController *emitter = emitterWork->effectState;
    sb_geffSmokeParticle *particle = work->effectState;
    s32 particleRoll;
    sb_geffTexturedQuad *quad;
    sb_geffAngles spritePitchHeading,spriteHeading,modelPitchHeading,modelHeading;
    u32 drawFlags;
    particleRoll = savedRoll + emitter->rollStep * particle->age;
    if (emitter->flags & 2) {
        if (work->texture == 0) goto restore;
        quad = &emitter->sprite;
        quad->width = work->scale.x;
        quad->height = work->scale.y;
        quad->textureIndex = effGetTextureFrameId(emitter->textureFrames,particle->textureFrame,emitter->textureFrameCount);
        quad->color.a = (s32)(255.0f * (1.0f + work->colorOffsets.alpha));
        quad->color.a = (s32)((f32)quad->color.a * emitter->alphaFactor);
        switch (emitter->orientationMode) {
        default:
        case 0:
            work->angles.x = lbl_80311970.pitch;
            work->angles.y = lbl_80311970.yaw;
            work->angles.z = particleRoll;
            break;
        case 1:
            SB_GEFF_PUSH();
            spritePitchHeading.z = 0;
            spritePitchHeading.y = particle->heading;
            spritePitchHeading.x = emitter->pitch;
            njUnitMatrix(0);
            njRotateEx(&work->worldAngles,0);
            njRotateEx(&spritePitchHeading,0);
            effMatrixToAnglesYXZ(0,&work->angles);
            work->angles.z += particleRoll;
            njPopMatrixEx();
            break;
        case 2:
            SB_GEFF_PUSH();
            spriteHeading.z = 0;
            spriteHeading.x = 0;
            spriteHeading.y = particle->heading;
            njUnitMatrix(0);
            njRotateEx(&work->worldAngles,0);
            njRotateEx(&spriteHeading,0);
            effMatrixToAnglesYXZ(0,&work->angles);
            work->angles.z += particleRoll;
            njPopMatrixEx();
            break;
        case 3:
            work->angles = particle->emitterAngles;
            work->angles.z += particleRoll;
            break;
        case 4:
            SB_GEFF_PUSH();
            njUnitMatrix(0);
            njTranslateEx(&work->worldPosition);
            njRotateEx(&work->worldAngles,0);
            vecCalcDirectionAnglesMasked(&work->position,&work->worldPosition,&work->angles,0,2);
            work->angles.x = emitter->pitch;
            work->angles.z = particleRoll;
            njPopMatrixEx();
            break;
        }
        SB_GEFF_PUSH();
        njTranslateEx(&work->position);
        njRotateEx(&work->angles,1);
        drawCenteredTexturedQuad(quad);
        njPopMatrixEx();
    } else {
        switch (emitter->orientationMode) {
        default:
        case 0:
            work->angles.x = lbl_80311970.pitch;
            work->angles.y = lbl_80311970.yaw;
            work->angles.z = particleRoll;
            break;
        case 1:
            SB_GEFF_PUSH();
            modelPitchHeading.z = 0;
            modelPitchHeading.y = particle->heading;
            modelPitchHeading.x = emitter->pitch;
            njUnitMatrix(0);
            njRotateEx(&work->worldAngles,0);
            njRotateEx(&modelPitchHeading,0);
            effMatrixToAnglesYXZ(0,&work->angles);
            work->angles.z += particleRoll;
            njPopMatrixEx();
            break;
        case 2:
            SB_GEFF_PUSH();
            modelHeading.z = 0;
            modelHeading.x = 0;
            modelHeading.y = particle->heading;
            njUnitMatrix(0);
            njRotateEx(&work->worldAngles,0);
            njRotateEx(&modelHeading,0);
            effMatrixToAnglesYXZ(0,&work->angles);
            work->angles.z += particleRoll;
            njPopMatrixEx();
            break;
        case 3:
            work->angles.x = particle->emitterAngles.x;
            work->angles.y = particle->emitterAngles.y;
            work->angles.z = particle->emitterAngles.z + particleRoll;
            break;
        case 4:
            SB_GEFF_PUSH();
            njUnitMatrix(0);
            njTranslateEx(&work->worldPosition);
            njRotateEx(&work->worldAngles,0);
            vecCalcDirectionAnglesMasked(&work->position,&work->worldPosition,&work->angles,0,2);
            work->angles.x = emitter->pitch;
            work->angles.z = particleRoll;
            njPopMatrixEx();
            break;
        }
        drawFlags = work->texture != 0 ? work->texture->unk4 : 0;
        if (emitter->textureFrames != 0) {
            effDrawModelAndAdvanceMotion(work,effGetTextureFrameId(emitter->textureFrames,particle->textureFrame,emitter->textureFrameCount),drawFlags);
        } else effDrawModelAndAdvanceMotion(work,0,drawFlags);
    }
restore:
    work->angles.z = savedRoll;
}

/* NON_MATCHING: drawCenteredTexturedQuad - color conversion stack slots and grouped vertex stores are scheduled differently */
void drawCenteredTexturedQuad(sb_geffTexturedQuad *quad)
{
    sb_geffColorWord color;
    sb_geffTexturedVertex vertices[4];
    u8 alpha = quad->color.a;
    f32 halfWidth = 0.5f * quad->width;
    f32 halfHeight = 0.5f * quad->height;
    f32 alphaFraction;
    s16 textureIndex;
    color.c.a = alpha;
    if (quad->useTint != 0) {
        color.c.r = quad->color.r;
        color.c.g = quad->color.g;
        color.c.b = quad->color.b;
    } else {
        color.c.b = 255;
        color.c.g = 255;
        color.c.r = 255;
    }
    if (quad->premultiplyAlpha != 0) {
        alphaFraction = 0.003921569f * (f32)alpha;
        color.c.r = (s32)((f32)color.c.r * alphaFraction);
        color.c.g = (s32)((f32)color.c.g * alphaFraction);
        color.c.b = (s32)((f32)color.c.b * alphaFraction);
    }
    if (quad->texture != 0) {
        textureIndex = quad->textureIndex;
        if (quad->texture->unk4 <= (u32)(s32)textureIndex) textureIndex = quad->texture->unk4 - 1;
        fn_80298FE4(textureIndex);
        vertices[2].x = vertices[3].x = halfWidth;
        vertices[0].y = vertices[3].y = halfHeight;
        halfWidth *= -1.0f;
        halfHeight *= -1.0f;
        vertices[0].u = vertices[1].u = 0.0f;
        vertices[2].v = vertices[1].v = vertices[3].u = vertices[2].u = 1.0f;
        vertices[1].z = vertices[3].z = vertices[2].z = vertices[0].z = 0.0f;
        vertices[0].v = vertices[3].v = 0.0f;
        vertices[1].x = vertices[0].x = halfWidth;
        vertices[1].y = vertices[2].y = halfHeight;
        vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = color.u;
        fn_8028A8C0(vertices,4,1);
    }
}
