#include "game/effect/eff_light_locus_screen_fx1.h"
#include "game/memory.h"

typedef effScreenEffectActor Actor;
typedef effLightLocusState Trail;
typedef effScreenFx1State Filter;
typedef effScreenEffectVec2 Vec2;
typedef effScreenEffectVec3 Vec3;
typedef effScreenEffectMatrix Matrix;
typedef effScreenEffectRenderState RenderState;
typedef effScreenFx1TextureVertex TextureVertex;

extern const s16 lbl_802B31E8[];
extern struct { f32 first, second; } lbl_80345850;
extern struct { u8 unk0[0x18]; f32 scale; } lbl_80345878;
extern f32 lbl_80349F98, lbl_80349F9C, lbl_80349FA0;
extern f32 lbl_80349FA4, lbl_80349FA8, lbl_80349FB0, lbl_80349FB4;
extern UnkTask *lbl_80347588;
extern Actor *scptTskGetControlledActor(Actor *);
extern Actor *taskGetWorkById(u32);
extern void scptTskDetachActor(Actor *);
extern void actorAttachToTargetNode(Actor *, u32, u32, Vec3 *, Vec3 *);
extern void scptTskInit(UnkTask *);
extern void scptTskSetActorCallback(Actor *, s32, s32 (*)(void));
extern s32 effLightLocusCleanupNoOp(void);
extern s32 scptTskUpdateActor(Actor *);
extern void scptTskReleaseActor(Actor *);
extern void fn_80291C44(Matrix *);
extern void njCalcVector(Matrix *, Vec3 *, Vec3 *);
extern void njGetTranslation(Matrix *, Vec3 *);
extern void njProjectScreen(Matrix *, Vec3 *, Vec2 *);
extern f32 fn_80291A5C(f32);
extern void drawStateInitDefault(RenderState *);
extern s32 drawStatePush(RenderState *);
extern void drawStatePop(s32);
extern f32 priorityToDepth(f32);
extern void fn_80290ED4(effLightLocusColorVertex *, s32, s32);
extern void fn_80291064(TextureVertex *, s32, s32);
extern void fn_80290EA8(s32);
extern void gfxCaptureFrameToTexture(void);
extern void setBlendModeFactors(RenderState *, s32, u8 *);
extern void fn_80296ED4(u32);
extern void fn_80297DC8(u32);
extern void fn_802978F4(void *);
extern void effScreenFx1DrawFilter(UnkTask *);

/* NON_MATCHING: effInitTrailFromParameters - pass 1: typed parameter accesses and numeric literal pool scheduling differ from the fresh draft. */
void effInitTrailFromParameters(Actor *actor, Trail *trail)
{
    effLightLocusParameters *parameters;
    Vec3 offset, rotation;
    s16 targetIdOffset = actor->target;
    trail->flags = 0;
    if (actor->record->parameters->trail.rotationX != 0) trail->flags |= 1;
    if (actor->record->parameters->trail.rotationY != 0) trail->flags |= 2;
    if (actor->record->parameters->trail.rotationZ != 0) trail->flags |= 0x10;
    if (actor->record->parameters->trail.followDepth != 0) trail->flags |= 0x20;
    if (actor->record->parameters->trail.perspectiveWidth != 0) trail->flags |= 0x40;
    trail->flags |= 0x100;
    trail->width = actor->record->parameters->trail.width;
    trail->count = actor->record->parameters->trail.historyCount;
    if (trail->count == 0) trail->count = 1;
    trail->sourceBlend = actor->record->parameters->trail.sourceBlend;
    trail->destinationBlend = actor->record->parameters->trail.destinationBlend;
    trail->alpha = actor->record->parameters->trail.alpha;
    trail->red = actor->record->parameters->trail.red;
    trail->green = actor->record->parameters->trail.green;
    trail->blue = actor->record->parameters->trail.blue;
    trail->endAlpha = actor->record->parameters->trail.endAlpha;
    trail->endRed = actor->record->parameters->trail.endRed;
    trail->endGreen = actor->record->parameters->trail.endGreen;
    trail->endBlue = actor->record->parameters->trail.endBlue;
    trail->depth = actor->record->parameters->trail.depth;
    parameters = &actor->record->parameters->trail;
    offset = parameters->offset;
    rotation.x = 0.0054931640625f * (f32)parameters->rotationX;
    rotation.y = 0.0054931640625f * (f32)parameters->rotationY;
    rotation.z = 0.0054931640625f * (f32)parameters->rotationZ;
    actorAttachToTargetNode(taskGetWorkById((u16)(actor->id + targetIdOffset)), parameters->model, parameters->modelFlags, &offset, &rotation);
}

/* [V] i+1 < count <= 65535 and channels are 0..255. Fused interpolation
 * remains within (-1,256), so every signed cast is defined. */
static u32 trailColor(Trail *trail, f32 ratio)
{
    f32 green = (f32)trail->endGreen - (f32)trail->green;
    f32 red = (f32)trail->endRed - (f32)trail->red;
    f32 blue = (f32)trail->endBlue - (f32)trail->blue;
    f32 alpha = (f32)trail->endAlpha - (f32)trail->alpha;
    return ((u32)(u8)(s32)(ratio * red + (f32)trail->red) << 24) |
           ((u32)(u8)(s32)(ratio * green + (f32)trail->green) << 16) |
           ((u32)(u8)(s32)(ratio * blue + (f32)trail->blue) << 8) |
           (u8)(s32)(ratio * alpha + (f32)trail->alpha);
}

/* NON_MATCHING: effLightLocusUpdateAndDraw - History-loop scheduling, color interpolation temporaries and stack layout still differ. */
s32 effLightLocusUpdateAndDraw(Actor *actor)
{
    Actor *controlledActor = scptTskGetControlledActor(actor);
    effScreenEffectContext *scriptContext = controlledActor->context;
    Trail *trail = actor->effect.trail;
    Matrix cameraMatrix, drawMatrix;
    RenderState state;
    Vec3 cameraPosition, cameraTranslation;
    Vec2 corners[4];
    u32 colors[4];
    effLightLocusColorVertex vertices[4];
    f32 cameraDepth, halfWidth, screenDeltaX, screenDeltaY, segmentLength, perpendicularX, perpendicularY, segmentHalfWidth, colorRatio, offsetX, offsetY, drawDepth;
    s32 historyIndex;
    if (scriptContext->task->unk19[0] == 1) {
        if (trail != 0 && (trail->flags & 0x100)) {
            if (trail->screenHistory != 0) { memFreeField(trail->screenHistory); trail->screenHistory = 0; }
            if (trail->worldHistory != 0) { memFreeField(trail->worldHistory); trail->worldHistory = 0; }
            trail->flags &= ~0x100U;
            scptTskDetachActor(taskGetWorkById((u16)((u32)actor->id + (u32)actor->target)));
        }
        return 0;
    }
    if (trail->flags & 0x200) { trail->flags &= ~0x200U; return 0; }
    if (trail->count == 0 || trail->width == 0) return 0;
    trail->position = &controlledActor->position;
    trail->position->x += controlledActor->offset.x;
    trail->position->y += controlledActor->offset.y;
    trail->position->z += controlledActor->offset.z;
    fn_80291C44(&cameraMatrix);
    njCalcVector(&cameraMatrix, trail->position, &cameraPosition);
    njGetTranslation(&cameraMatrix, &cameraTranslation);
    cameraPosition.z += cameraTranslation.z;
    cameraPosition.x += cameraTranslation.x;
    cameraPosition.y += cameraTranslation.y;
    cameraDepth = cameraPosition.z;
    if (cameraDepth < 0.0f) return 0;
    njProjectScreen(0, trail->position, &trail->screen);
    if (!(trail->flags & 0x400)) {
        for (historyIndex = 0; historyIndex < trail->count; historyIndex++) {
            trail->screenHistory[historyIndex] = trail->screen;
            trail->worldHistory[historyIndex] = *trail->position;
        }
        trail->flags |= 0x400;
    }
    for (historyIndex = trail->count - 1; historyIndex > 0; historyIndex--) {
        trail->screenHistory[historyIndex] = trail->screenHistory[historyIndex - 1];
        trail->worldHistory[historyIndex] = trail->worldHistory[historyIndex - 1];
    }
    trail->screenHistory[0] = trail->screen;
    trail->worldHistory[0] = *trail->position;
    if (trail->flags & 0x10) {
        drawStateInitDefault(&state);
        state.sourceBlend = trail->sourceBlend;
        state.destinationBlend = trail->destinationBlend;
        drawStatePush(&state);
    }
    fn_80291C44(&drawMatrix);
    if (trail->flags & 0x40) {
        f32 depthScaleSum = lbl_80345850.second + lbl_80345850.first;
        halfWidth = 0.1f * (lbl_80345878.scale * ((f32)trail->width * (1.0f / ((cameraDepth / depthScaleSum) * depthScaleSum))));
    } else halfWidth = (f32)trail->width;
    for (historyIndex = 0; historyIndex < trail->count - 1; historyIndex++) {
        Vec2 *segmentStart = &trail->screenHistory[historyIndex];
        Vec2 *segmentEnd = &trail->screenHistory[historyIndex + 1];
        screenDeltaY = segmentEnd->y - segmentStart->y; screenDeltaX = segmentEnd->x - segmentStart->x;
        segmentLength = fn_80291A5C(screenDeltaX * screenDeltaX + screenDeltaY * screenDeltaY);
        perpendicularX = (segmentEnd->y - segmentStart->y) / segmentLength; perpendicularY = (segmentEnd->x - segmentStart->x) / segmentLength;
        if (historyIndex != 0 && trail->previousLength != 0.0f) {
            corners[0] = corners[3]; corners[1] = corners[2];
            colors[0] = colors[3]; colors[1] = colors[2];
        } else {
            segmentHalfWidth = -halfWidth * ((f32)historyIndex / (f32)trail->count) + halfWidth;
            colorRatio = (f32)(historyIndex + 1) / (f32)trail->count;
            offsetX = perpendicularX * segmentHalfWidth; offsetY = perpendicularY * segmentHalfWidth;
            corners[0].x = segmentStart->x + offsetX; corners[0].y = segmentStart->y - offsetY;
            corners[1].x = segmentStart->x - offsetX; corners[1].y = segmentStart->y + offsetY;
            colors[0] = colors[1] = trailColor(trail, colorRatio);
        }
        trail->previousLength = segmentLength;
        colorRatio = (f32)(historyIndex + 1) / (f32)trail->count;
        segmentHalfWidth = -halfWidth * ((f32)(historyIndex + 1) / (f32)trail->count) + halfWidth;
        offsetX = perpendicularX * segmentHalfWidth; offsetY = perpendicularY * segmentHalfWidth;
        corners[2].x = segmentEnd->x - offsetX; corners[2].y = segmentEnd->y + offsetY;
        corners[3].x = segmentEnd->x + offsetX; corners[3].y = segmentEnd->y - offsetY;
        colors[2] = colors[3] = trailColor(trail, colorRatio);
        if (scriptContext->hidden != 1) {
            if (trail->flags & 0x20) {
                f32 depthScaleSum;
                njCalcVector(&drawMatrix, &trail->worldHistory[historyIndex], &cameraPosition);
                njGetTranslation(&drawMatrix, &cameraTranslation);
                cameraPosition.z += cameraTranslation.z;
                depthScaleSum = lbl_80345850.second + lbl_80345850.first;
                drawDepth = -(cameraPosition.z / depthScaleSum) * depthScaleSum;
            } else drawDepth = trail->depth;
            if (trail->flags & 1) {
                s32 vertexOrder[4] = { 0, 3, 1, 2 };
                drawDepth = priorityToDepth(drawDepth);
                vertices[0].x = corners[vertexOrder[0]].x; vertices[0].y = corners[vertexOrder[0]].y;
                vertices[0].z = drawDepth;
                vertices[0].color = (u32)(f32)colors[vertexOrder[0]];
                vertices[1].x = corners[vertexOrder[1]].x; vertices[1].y = corners[vertexOrder[1]].y;
                vertices[1].z = drawDepth;
                vertices[1].color = (u32)(f32)colors[vertexOrder[1]];
                vertices[2].x = corners[vertexOrder[2]].x; vertices[2].y = corners[vertexOrder[2]].y;
                vertices[2].z = drawDepth;
                vertices[2].color = (u32)(f32)colors[vertexOrder[2]];
                vertices[3].x = corners[vertexOrder[3]].x; vertices[3].y = corners[vertexOrder[3]].y;
                vertices[3].z = drawDepth;
                vertices[3].color = (u32)(f32)colors[vertexOrder[3]];
                fn_80290ED4(vertices, 4, 1);
            }
        }
    }
    if (trail->flags & 0x10) drawStatePop(0);
    return 1;
}

/* NON_MATCHING: Eff_LightLocus - pass 1: typed state dispatch and allocation scheduling differ; state 3 and forced FF retain distinct cleanup behavior. */
void Eff_LightLocus(UnkTask *task)
{
    Actor *actor = task->unk24;
    Trail *trail;
    if (task->unk18 & 0x20) task->unk19[0] = 0xFF;
    switch (task->unk19[0]) {
    case 4:
        if (actor != 0 && actor->record->parameters->trail.count >= 31) task->unk19[0] = 0;
        break;
    case 0:
        task->unk1B = 250; actor->scriptEnabled = 1;
        if (actor->record->parameters->trail.count < 31) { task->unk19[0] = 4; break; }
        trail = memCallocField(1, sizeof(Trail));
        trail->screenHistory = 0; trail->worldHistory = 0;
        actor->effect.trail = trail; actor->initialize = 0;
        scptTskInit(task);
        scptTskSetActorCallback(actor, 13, effLightLocusCleanupNoOp);
        actor->context->hidden = 0; task->unk19[0] = 1;
        break;
    case 1: scptTskUpdateActor(actor); break;
    case 2:
        trail = actor->effect.trail;
        if (actor->initialize == 1) {
            effInitTrailFromParameters(actor, trail); actor->initialize = 0;
            trail->screenHistory = memCallocField(1, trail->count * sizeof(Vec2));
            trail->worldHistory = memCallocField(1, trail->count * sizeof(Vec3));
            trail->flags |= 0x200;
        }
        if (scptTskUpdateActor(actor) == 0) effLightLocusUpdateAndDraw(actor);
        break;
    case 3:
        trail = actor->effect.trail;
        if (trail != 0) {
            if (trail->screenHistory != 0) { memFreeField(trail->screenHistory); trail->screenHistory = 0; }
            if (trail->worldHistory != 0) { memFreeField(trail->worldHistory); trail->worldHistory = 0; }
            if (actor->effect.trail != 0) { memFreeField(actor->effect.trail); actor->effect.trail = 0; }
        }
        scptTskReleaseActor(actor);
        break;
    }
}

/* NON_MATCHING: effInitFilterFromParameters - pass 1: typed filter fields and explicit unsigned byte packing alter register allocation. */
void effInitFilterFromParameters(Actor *actor, Filter *filter)
{
    effScreenFx1Parameters *parameters;
    u32 red, green, blue, alpha;
    filter->mode = actor->record->parameters->filter.mode;
    filter->firstDepth = lbl_80349FB0 / actor->record->parameters->filter.firstDepth;
    filter->secondDepth = lbl_80349FB0 / actor->record->parameters->filter.secondDepth;
    parameters = &actor->record->parameters->filter;
    red = (u8)parameters->red; green = (u8)parameters->green; blue = (u8)parameters->blue; alpha = (u8)parameters->alpha;
    if (alpha == 255) filter->translucent = 0;
    else if (alpha == 0) filter->translucent = 0;
    else filter->translucent = 1;
    filter->color = (red << 24) | (green << 16) | (blue << 8) | alpha;
    filter->firstSelector = actor->record->parameters->filter.firstSelector;
    filter->secondSelector = actor->record->parameters->filter.secondSelector;
    filter->unk8C = lbl_80349FB4;
    filter->width = actor->record->parameters->filter.widthIndex;
    filter->height = actor->record->parameters->filter.heightIndex;
    if (filter->width > 10) filter->width = 10;
    filter->width = lbl_802B31E8[filter->width];
    if (filter->height > 9) filter->height = 9;
    filter->height = lbl_802B31E8[filter->height];
    filter->bufferBytes = (u32)(filter->width * filter->height) * 2U;
    filter->flags = 0;
    if (actor->record->parameters->filter.mirror != 0 && filter->height == filter->width) filter->flags |= 1;
    if (actor->record->parameters->filter.blend != 0) filter->flags |= 2;
    if (actor->record->parameters->filter.depthTest != 0) filter->flags |= 4;
    if (actor->record->parameters->filter.grayscale != 0) filter->flags |= 8;
    filter->mirroredPixels = 0; filter->pixels = 0;
}

s32 effScreenFx1CleanupNoOp(void) { return 1; }

/* NON_MATCHING: Eff_ScreenFX1 - pass 1: structured dispatch and typed task extension alter branch and register scheduling; work is loaded before forced cleanup. */
void Eff_ScreenFX1(UnkTask *task)
{
    Actor *actor = task->unk24;
    Filter *filter = actor->effect.filter;
    UnkTask *drawTask;
    if (task->unk18 & 0x20) task->unk19[0] = 0xFF;
    switch (task->unk19[0]) {
    case 4:
        if (actor != 0 && actor->record->parameters->filter.count >= 23) task->unk19[0] = 0;
        break;
    case 0:
        task->unk1B = 250; actor->scriptEnabled = 1;
        if (actor->record->parameters->filter.count < 23) { task->unk19[0] = 4; break; }
        actor->effect.filter = memCallocField(1, sizeof(Filter));
        actor->initialize = 0;
        scptTskInit(task);
        scptTskSetActorCallback(actor, 0, effScreenFx1DrawNoOp);
        scptTskSetActorCallback(actor, 13, effScreenFx1CleanupNoOp);
        actor->context->hidden = 0; task->unk19[0] = 1;
        break;
    case 1: scptTskUpdateActor(actor); break;
    case 2:
        if (actor->initialize == 1) {
            effInitFilterFromParameters(actor, filter);
            drawTask = taskCreateAfterParentWithWork(lbl_80347588, effScreenFx1Draw, 0x30);
            if (drawTask == 0) drawTask = 0;
            else {
                drawTask->unk24 = filter;
                ((effScreenFx1DrawTask *)drawTask)->links.owner = task->unk24;
                ((effScreenFx1DrawTask *)drawTask)->links.ownerTask = task;
            }
            actor->drawTask = drawTask;
            filter->initialized = 0; actor->initialize = 0;
        }
        scptTskUpdateActor(actor);
        break;
    case 255:
        if (actor->effect.filter != 0) { memFreeField(actor->effect.filter); actor->effect.filter = 0; }
        scptTskReleaseActor(actor); task->unk18 |= 0x40;
        break;
    }
}

s32 effScreenFx1DrawNoOp(void) { return 1; }

/* NON_MATCHING: effScreenFx1Draw - pass 1: typed quad and mode tests change stack/branch layout; external D2D8 remains the original coupled renderer. */
void effScreenFx1Draw(UnkTask *task)
{
    u8 alpha = 255;
    Filter *filter;
    RenderState state;
    TextureVertex quad[4];
    if (task->unk18 & 0x20) { task->unk18 |= 0x40; return; }
    filter = task->unk24;
    fn_80290EA8(12);
    if (((effScreenFx1DrawTask *)task)->links.ownerTask->unk19[0] == 2) {
        gfxCaptureFrameToTexture(); drawStateInitDefault(&state);
        setBlendModeFactors(&state, 0, &alpha); drawStatePush(&state);
        quad[1].x = quad[0].x = lbl_80349FA0;
        quad[3].x = quad[2].x = lbl_80349F98;
        quad[2].y = quad[0].y = lbl_80349FA0;
        quad[3].y = quad[1].y = lbl_80349F9C;
        quad[3].z = quad[2].z = quad[1].z = quad[0].z = filter->firstDepth;
        quad[1].u = quad[0].u = lbl_80349FA0;
        quad[3].u = quad[2].u = lbl_80349FA4;
        quad[2].v = quad[0].v = lbl_80349FA0;
        quad[3].v = quad[1].v = lbl_80349FA8;
        quad[3].color = quad[2].color = quad[1].color = quad[0].color = 0xFFFFFFFF;
        fn_80296ED4(0); fn_80297DC8(99998); fn_80291064(quad, 4, 0);
        fn_80296ED4(0x2000); drawStatePop(0);
        if (filter->mode == 0) effScreenFx1DrawFilter(task);
    } else {
        if (filter->mode >= 0 && filter->mode < 2) {
            if (filter->pixels != 0) { memFreeField(filter->pixels); filter->pixels = 0; }
            if (filter->mirroredPixels != 0) { memFreeField(filter->mirroredPixels); filter->mirroredPixels = 0; }
            fn_802978F4(&((Filter *)task->unk24)->textureObject);
        }
        task->unk18 |= 0x40;
    }
}
