#include "game/battle/battle_transition.h"
#include "game/memory.h"

#pragma pool_data off

/* [V] The closed dispatcher domain supplies nonzero impulse depths and
 * vertex counts 3 or 4. Detailed assembly/data and conversion evidence is in
 * ignored build/w55-semantic-proof.txt. Code differences keep assembly fallback.
 * The compiler generates the dispatch table and numeric literal pool. */

typedef struct BattleTransitionDrawState {
    u32 unknown0;
    s32 unknown4;
    u32 flags;
    f32 red, green, blue, alpha;
    s32 unknown1C, unknown20, unknown24;
} BattleTransitionDrawState;
typedef struct BattleTransitionCamera {
    f32 x, y, z, targetX, targetY, targetZ;
    u16 angle, fieldOfView;
    s32 mode;
} BattleTransitionCamera;
typedef struct BattleTransitionCommand {
    s16 wait, opcode, object, parameter;
    const void *params;
} BattleTransitionCommand;
typedef struct BattleTransitionSequence { const BattleTransitionCommand *commands; s32 pieceVertexCount; } BattleTransitionSequence;
typedef struct BattleTransitionObjects { BattleTransitionObject *objects; u32 unused; } BattleTransitionObjects;
typedef struct BattleTransitionView { f32 unknown0[6], depth, unknown1C[5]; } BattleTransitionView;
typedef struct BattleTransitionTextureList { void *textures; u32 count; } BattleTransitionTextureList;

extern const BattleTransitionSequence lbl_802E0CB4[], lbl_802E0D04[];
extern BattleTransitionModel lbl_802F60B0;
extern BattleTransitionView lbl_80345878;
extern s32 lbl_803473F4;
extern BattleTransitionTextureList lbl_80347568;
/* [V] Old declarations outside this unit conflict: save/save_menu.c describes
 * 80347568 as one pointer, while symbols.txt and this use require two words.
 * Several older render units also declare 801CAC7C/801CAC1C as void, although
 * the original callees explicitly return a success flag. No shared files are
 * changed by this job. */
extern void *memcpy(void *, const void *, u32);
extern void *memset(void *, s32, u32);
extern s32 rand(void);
extern f64 atan2(f64, f64), __fabs(f64);
extern void DCStoreRange(void *, u32);
extern void drawStateInit(s32, BattleTransitionDrawState *);
extern s32 drawStatePush(BattleTransitionDrawState *);
extern s32 drawStatePop(BattleTransitionDrawState *);
extern void fn_8028BB90(BattleTransitionCamera *), cameraApplyView(BattleTransitionCamera *);
extern void njControl3D(u32), njSetConstantAttr(s32, u32);
extern s32 njPushMatrixEx(void), njPopMatrixEx(void);
extern void fn_80286EE8(void), fn_8028B498(void);
extern void njUnitMatrix(void *);
extern void njTranslate(void *, f32, f32, f32), njScale(void *, f32, f32, f32);
extern void njRotateXYZ(void *, s32, s32, s32), njRotateZXY(void *, s32, s32, s32);
extern void njCalcPoint(void *, const BattleTransitionVec *, BattleTransitionVec *);
extern f32 njCos(s32), njSin(s32);
extern void fn_80299040(BattleTransitionTextureList *), fn_80287B38(BattleTransitionModel *);
extern void njSetConstantMaterial(const f32 *);
#ifdef PORT_GUEST
/* The pieces drawn as one (port/host/ninja_fast.c, SOAL_NINJA_JOIN; the flush is Ninja's, ninja_802A44F0.c). */
extern void port_nj_join_begin(s32 screen);
extern void port_nj_join_flush(s32 end);
#endif

/* Keep the two private states outside the first-use data pool. */
BattleTransitionCamera battleTransitionCamera;
BattleTransitionDrawState battleTransitionDrawState;
/* [V] MWCC emits these small tentative definitions in reverse source order. */
BattleTransitionObjects battleTransitionObjectState;
BattleTransitionParticle *battleTransitionVertexParticlePool;
BattleTransitionParticle *battleTransitionVertexParticleCursor;
BattleTransitionPiece *battleTransitionPiecePool;
BattleTransitionPiece *battleTransitionPieceCursor;
f32 battleTransitionVertexDepthRamp;
s16 battleTransitionPieceVertexCount;
BattleTransitionParticle *battleTransitionParticlePool;
BattleTransitionParticle *battleTransitionParticleStart;
BattleTransitionParticle *battleTransitionParticleCursor;
s32 battleTransitionParticleCount;
BattleTransitionParticle *battleTransitionRootParticle;
const BattleTransitionCommand *battleTransitionCommandCursor;
s32 battleTransitionCommandWaitFrames;
s32 battleTransitionSequenceIndex;
const BattleTransitionOrbit *battleTransitionOrbitParams;
s16 battleTransitionRootRotateZxy;
s16 battleTransitionParticleRotateZxy;

/* NON_MATCHING: battleTransitionUpdate - pass 1: structured vertex loop and literal-pool scheduling differ. */
s32 battleTransitionUpdate(s32 selection)
{
    const BattleTransitionSequence *sequence;
    BattleTransitionObject *object;
    BattleTransitionParticle *vertexParticle;
    s32 vertexIndex, sequenceIndex, count;
    f32 x, y;
    switch (lbl_803473F4) {
    case 0:
        njControl3D(0x810);
        njSetConstantAttr(-1, 0x800);
        fn_8028BB90(&battleTransitionCamera);
        drawStateInit(1, &battleTransitionDrawState);
        battleTransitionDrawState.flags |= 0x100;
        if (selection < 0) {
            sequenceIndex = (s32)(10.0f * (0.000030517578f * (f32)rand()));
            battleTransitionSequenceIndex = sequenceIndex;
            if (selection == -1) sequence = &lbl_802E0D04[sequenceIndex];
            else sequence = &lbl_802E0CB4[sequenceIndex];
        } else {
            battleTransitionSequenceIndex = selection;
            sequence = &lbl_802E0CB4[selection];
        }
        battleTransitionPieceVertexCount = sequence->pieceVertexCount;
        battleTransitionVertexDepthRamp = 0.0f;
        battleTransitionCommandCursor = sequence->commands;
        battleTransitionCommandWaitFrames = 1;
        lbl_803473F4 = 1;
        battleTransitionInitPools();
        /* fall through */
    case 1:
        drawStatePush(&battleTransitionDrawState);
        battleTransitionStepCommandScript();
        battleTransitionUpdateParticles(battleTransitionRootParticle, 1);
        object = battleTransitionObjectState.objects;
        if (object->particleCount != 0) {
            if (object->vertexCount != 0 && object->vertexMode == 0) {
                vertexParticle = object->vertexParticles;
                count = object->vertexCount;
                for (vertexIndex = 0; vertexIndex < count; vertexIndex++, vertexParticle++) {
                    y = vertexParticle->values[1] / 30.0f;
                    x = vertexParticle->values[0] / 30.0f;
                    vertexParticle->values[2] = battleTransitionVertexDepthRamp * (x * x) + battleTransitionVertexDepthRamp * (y * y);
                    vertexParticle->vertex->position.z = vertexParticle->values[2];
                }
            }
            if (battleTransitionOrbitParams != 0) battleTransitionUpdateSwirlParticles(object->particles, object->particleCount);
            battleTransitionUpdateParticles(object->particles, object->particleCount);
        }
        battleTransitionDrawParticles(battleTransitionRootParticle);
        drawStatePop(0);
        battleTransitionVertexDepthRamp += 2.0f;
        if (battleTransitionVertexDepthRamp >= 90.0f) lbl_803473F4 = 2;
        break;
    case 2:
        memFree(battleTransitionObjectState.objects);
        battleTransitionObjectState.objects = 0;
        memFree(battleTransitionVertexParticlePool);
        battleTransitionVertexParticlePool = 0;
        memFree(battleTransitionPiecePool);
        battleTransitionPiecePool = 0;
        memFree(battleTransitionParticlePool);
        battleTransitionParticlePool = 0;
        lbl_803473F4 = 3;
        return 1;
    case 3:
        return 1;
    }
    return 0;
}

/* NON_MATCHING: battleTransitionStepCommandScript - pass 1: typed command dispatch and structured loops change register allocation. */
void battleTransitionStepCommandScript(void)
{
    s16 wait, opcode, parameter;
    s32 entryIndex, count;
    BattleTransitionObject *object;
    const BattleTransitionModel *model;
    BattleTransitionGeometry *geometry;
    BattleTransitionParticle *particle;
    BattleTransitionPiece *piece;
    const void *params;
    u32 size;
    f32 opacity;
    if (battleTransitionCommandCursor == 0) return;
    if (battleTransitionCommandWaitFrames != 0) battleTransitionCommandWaitFrames--;
    if (battleTransitionCommandWaitFrames > 0) return;
    do {
        opcode = battleTransitionCommandCursor->opcode;
        object = &battleTransitionObjectState.objects[battleTransitionCommandCursor->object];
        parameter = battleTransitionCommandCursor->parameter;
        wait = battleTransitionCommandCursor->wait;
        params = battleTransitionCommandCursor->params;
        battleTransitionCommandCursor++;
        switch (opcode) {
        case 0:
            battleTransitionCommandCursor = 0;
            return;
        case 7:
            battleTransitionRootParticle->active = 0;
            break;
        case 2:
            if (parameter < 0) model = &lbl_802F60B0;
            else model = &battleTransitionObjectState.objects[parameter].model;
            object->vertices = &object->vertexBuffer.data;
            object->mesh = &object->meshBuffer.data;
            object->model.geometry = &object->geometry;
            geometry = model->geometry;
            memcpy(&object->model, model, 0x34);
            memcpy(&object->geometry, geometry, 0x18);
            memcpy(object->mesh, geometry->mesh, 0x18);
            memcpy(object->vertices, geometry->vertices, 0x20);
            object->model.geometry = &object->geometry;
            object->geometry.vertices = object->vertices;
            object->geometry.mesh = object->mesh;
            size = model->geometry->vertices->wordCount * 4;
            memcpy(object->vertices->vertices, model->geometry->vertices->vertices, size);
            DCStoreRange(object->vertices->vertices, size);
            size = (model->geometry->mesh->wordCount + 1) * 2;
            memcpy(object->mesh->indices, model->geometry->mesh->indices, size);
            DCStoreRange(object->mesh->indices, size);
            particle = battleTransitionParticleCursor;
            object->active = 1;
            object->particleCount = 1;
            object->particles = particle;
            battleTransitionParticleCursor++;
            battleTransitionParticleCount++;
            memset(particle, 0, 0xB4);
            particle->model = &object->model;
            particle->active = 1;
            DCStoreRange(particle, 0xB4);
            object->mesh->flags |= 0x400;
            object->mesh->render4 = -1;
            object->mesh->render8 = -1;
            break;
        case 3:
            if (parameter < 0) model = &lbl_802F60B0;
            else model = &battleTransitionObjectState.objects[parameter].model;
            particle = battleTransitionParticleCursor;
            geometry = model->geometry;
            object->active = 1;
            object->particleCount = 1;
            object->particles = particle;
            battleTransitionParticleCursor++;
            battleTransitionParticleCount++;
            memset(particle, 0, 0xB4);
            particle->model = (BattleTransitionModel *)model;
            particle->active = 1;
            DCStoreRange(particle, 0xB4);
            object->vertices = geometry->vertices;
            object->mesh = geometry->mesh;
            break;
        case 4:
            /* [V] r4 still contains the signed command parameter at 80098374. */
            battleTransitionAllocVertexParticles(object, parameter);
            break;
        case 17:
            object->mesh->render4 = 0x1FFFFFF;
            opacity = (f32)parameter / 100.0f;
            object->mesh->render8 = 0;
            object->mesh->flags |= 0x800;
            particle = object->particles;
            count = object->particleCount;
            for (entryIndex = 0; entryIndex < count; entryIndex++, particle++) particle->values[7] = opacity;
            break;
        case 5:
            if (parameter < 0) model = &lbl_802F60B0;
            else model = &battleTransitionObjectState.objects[parameter].model;
            piece = battleTransitionPieceCursor;
            for (entryIndex = 0; entryIndex < 0x600; entryIndex++, piece++) {
                piece->vertices = &piece->vertexBuffer.data;
                piece->mesh = &piece->meshBuffer.data;
                piece->model.geometry = &piece->geometry;
                geometry = model->geometry;
                memcpy(&piece->model, model, 0x34);
                memcpy(&piece->geometry, geometry, 0x18);
                memcpy(piece->mesh, geometry->mesh, 0x18);
                memcpy(piece->vertices, geometry->vertices, 0x20);
                piece->model.geometry = &piece->geometry;
                piece->geometry.vertices = piece->vertices;
                piece->geometry.mesh = piece->mesh;
            }
            count = battleTransitionSplitModelIntoPieces(battleTransitionPieceCursor, model);
            battleTransitionInitParticlesFromPieces(object, battleTransitionPieceCursor, count);
            battleTransitionPieceCursor += count;
            break;
        case 6:
            battleTransitionAddParticleChannelMotion(battleTransitionRootParticle, 1, params);
            break;
        case 10:
            battleTransitionApplyParticleImpulse(object->particles, object->particleCount, params);
            break;
        case 16:
            count = object->particleCount;
            particle = object->particles;
            battleTransitionOrbitParams = params;
            for (entryIndex = 0; entryIndex < count; entryIndex++, particle++) {
                particle->age = 0;
                particle->jitter = (f64)((const BattleTransitionOrbit *)params)->jitterRange *
                    ((f64)(0.000030517578f * (f32)rand()) - 0.5);
            }
            break;
        case 11:
            battleTransitionAddPositionBasedDelay(object->particles, object->particleCount, params);
            break;
        case 12:
            count = object->particleCount;
            particle = object->particles;
            if (parameter == 0) {
                for (entryIndex = 0; entryIndex < count; entryIndex++, particle++) particle->delay = entryIndex;
            }
            break;
        case 13:
            battleTransitionAddParticleChannelMotion(object->particles, object->particleCount, params);
            break;
        case 9:
            battleTransitionParticleRotateZxy = parameter;
            break;
        case 8:
            battleTransitionRootRotateZxy = parameter;
            break;
        case 1: case 14: case 15: default:
            break;
        }
    } while (wait == 0);
    battleTransitionCommandWaitFrames = wait;
}

void battleTransitionInitParticlesFromPieces(BattleTransitionObject *object, BattleTransitionPiece *pieces, s32 count)
{
    BattleTransitionParticle *particle = battleTransitionParticleCursor;
    s32 pieceIndex = 0;
    s32 total = count;
    object->active = 1;
    object->particleCount = count;
    object->particles = particle;
    battleTransitionParticleCursor += count;
    battleTransitionParticleCount += count;
    for (; pieceIndex < total; pieceIndex++, particle++, pieces++) {
        if (pieces->active != 0) {
            memset(particle, 0, 0xB4);
            particle->model = &pieces->model;
            particle->active = 1;
            particle->values[0] = pieces->centerX;
            particle->values[1] = pieces->centerY;
        }
    }
}

s16 battleTransitionAllocVertexParticles(BattleTransitionObject *object, s32 mode)
{
    BattleTransitionParticle *particle = battleTransitionVertexParticleCursor;
    s16 count;
    BattleTransitionVertex *vertex;
    s32 vertexIndex = 0;
    BattleTransitionVertexData *vertexData;
    object->vertexMode = mode;
    vertexData = object->model.geometry->vertices;
    count = vertexData->vertexCount;
    vertex = vertexData->vertices;
    for (; vertexIndex < count; vertexIndex++, particle++, vertex++) {
        memset(particle, 0, 0xB4);
        particle->active = 1;
        particle->vertex = vertex;
        particle->values[0] = vertex->position.x;
        particle->values[1] = vertex->position.y;
        particle->values[2] = vertex->position.z;
        particle->values[3] = vertex->normal.x;
        particle->values[4] = vertex->normal.y;
        particle->values[5] = vertex->normal.z;
        DCStoreRange(particle, 0xB4);
    }
    object->vertexCount = count;
    object->vertexParticles = battleTransitionVertexParticleCursor;
    battleTransitionVertexParticleCursor = particle;
    return count;
}

/* NON_MATCHING: battleTransitionApplyParticleImpulse - pass 1: closed-domain vector initialization and defined integer conversions change register allocation. */
void battleTransitionApplyParticleImpulse(BattleTransitionParticle *particles, s32 count, const BattleTransitionImpulse *params)
{
    BattleTransitionVec impulse, rotatedImpulse;
    f32 amount = params->amount;
    f32 amountDepthProduct;
    f32 depth = params->depth;
    f32 sign = 1.0f;
    f32 distance;
    s32 particleIndex, tilt, angle;
    s32 total = count;
    BattleTransitionParticle *particle = particles;
    if (amount < 0.0f) {
        sign = -1.0f;
        amount = -amount;
    }
    /* [V] Every reachable opcode-10 parameter has nonzero depth. */
    impulse.x = 0.0f;
    impulse.y = 0.0f;
    impulse.z = amount;
    amountDepthProduct = amount * depth;
    for (particleIndex = 0; particleIndex < total; particleIndex++, particle++) {
        particle->active = 1;
        angle = (s32)(10430.381f * (f32)atan2(particle->values[1], particle->values[0]));
        tilt = (s32)(10430.381f * (f32)atan2(particle->values[0] / njCos(angle), depth));
        distance = depth / njCos(tilt);
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        njUnitMatrix(0);
        impulse.z = amountDepthProduct / distance;
        njRotateXYZ(0, 0, tilt, angle);
        njCalcPoint(0, &impulse, &rotatedImpulse);
        njPopMatrixEx();
        particle->channels[0].velocity += rotatedImpulse.x;
        particle->channels[1].velocity += rotatedImpulse.y;
        particle->channels[2].velocity += rotatedImpulse.z * sign;
        particle->channels[0].active = 1;
        particle->channels[1].active = 1;
        particle->channels[2].active = 1;
        particle->channels[4].velocity += 100.0f * rotatedImpulse.x * sign;
        particle->channels[4].acceleration += rotatedImpulse.x * sign;
        particle->channels[4].active = 1;
        particle->channels[3].velocity = -((100.0f * rotatedImpulse.y * sign) - particle->channels[3].velocity);
        particle->channels[3].acceleration = -((rotatedImpulse.y * sign) - particle->channels[3].acceleration);
        particle->channels[3].active = 1;
    }
}

/* NON_MATCHING: battleTransitionAddPositionBasedDelay - Signed-word casts restored; delay registers, comparison operands and constant multiply folding differ. */
void battleTransitionAddPositionBasedDelay(BattleTransitionParticle *particles, s32 count, const BattleTransitionDelayParams *params)
{
    f32 yDivisor = params->yDivisor;
    f32 xDivisor = params->xDivisor;
    f32 yRandom = params->yRandom;
    f32 xRandom = params->xRandom;
    f32 sign = 1.0f;
    s32 particleIndex;
    s32 total = count;
    BattleTransitionParticle *particle = particles;
    if (xDivisor < 0.0f) { sign = -1.0f; xDivisor = -xDivisor; }
    if (yDivisor < 0.0f) { sign = -1.0f; yDivisor = -yDivisor; }
    for (particleIndex = 0; particleIndex < total; particleIndex++, particle++) {
        if (yDivisor != 0.0f) particle->delay += (s32)((1.0f * particle->values[1] + 256.0f) / yDivisor);
        if (yRandom != 0.0f) particle->delay += (s32)(yRandom * (0.000030517578f * (f32)rand()));
        if (xDivisor != 0.0f) particle->delay += (s32)((sign * particle->values[0] + 256.0f) / xDivisor);
        if (xRandom != 0.0f) particle->delay += (s32)(xRandom * (0.000030517578f * (f32)rand()));
    }
}

/* NON_MATCHING: battleTransitionAddParticleChannelMotion - Declaration-order permutation improves allocation; input registers, bias comparison operands and channel increment scheduling still differ. */
void battleTransitionAddParticleChannelMotion(BattleTransitionParticle *particles, s32 count, const BattleTransitionChannelParams *params)
{
    s32 particleIndex, channelIndex;
    BattleTransitionChannel *channel;
    const BattleTransitionChannelParams *base = params;
    BattleTransitionParticle *particle = particles;
    const BattleTransitionChannelParams *parameter;
    s32 total = count;
    f32 bias;
    for (particleIndex = 0; particleIndex < total; particleIndex++, particle++) {
        parameter = base;
        particle->active = 1;
        channel = particle->channels;
        for (channelIndex = 0; channelIndex < 8; channelIndex++, parameter++, channel++) {
            if (parameter->active != 0) {
                channel->active = 1;
                channel->acceleration += parameter->accelerationRange * (0.000030517578f * (f32)rand()) + parameter->accelerationBase;
                bias = parameter->accelerationBias;
                if (bias != 0.0f) {
                    if (channel->acceleration > 0.0f) channel->acceleration += bias;
                    if (channel->acceleration < 0.0f) channel->acceleration -= parameter->accelerationBias;
                }
                channel->velocity += parameter->velocityRange * (0.000030517578f * (f32)rand()) + parameter->velocityBase;
                channel->limit = parameter->limit;
            }
        }
    }
}

/* NON_MATCHING: battleTransitionDrawParticles - GQR5 stores restored; quantization scratch, angle-array stores and rendering registers differ. */
void battleTransitionDrawParticles(BattleTransitionParticle *root)
{
    BattleTransitionObject *object = battleTransitionObjectState.objects;
    BattleTransitionParticle *particle;
    s16 angles[3];
    f32 opacity[4];
    s16 rootX, rootY, rootZ, particleX, particleY, particleZ;
    register s16 *quantized;
    register f32 rootAngleX, rootAngleY, rootAngleZ;
    register f32 particleAngleX, particleAngleY, particleAngleZ;
    s32 particleIndex;
    f32 x, y, z, scale;
#ifdef PORT_GUEST
    s32 lightsPlaced = 0;
#endif
    cameraApplyView(&battleTransitionCamera);
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njUnitMatrix(0);
    njTranslate(0, root->values[0], root->values[1], root->values[2] - lbl_80345878.depth);
    rootAngleX = root->values[3];
    quantized = &rootX;
    asm { psq_st rootAngleX, 0(quantized), 1, 5 }
    angles[0] = rootX;
    rootAngleY = root->values[4];
    quantized = &rootY;
    asm { psq_st rootAngleY, 0(quantized), 1, 5 }
    angles[1] = rootY;
    rootAngleZ = root->values[5];
    quantized = &rootZ;
    asm { psq_st rootAngleZ, 0(quantized), 1, 5 }
    angles[2] = rootZ;
    if (battleTransitionRootRotateZxy != 0) njRotateZXY(0, angles[0], angles[1], angles[2]);
    else njRotateXYZ(0, angles[0], angles[1], angles[2]);
    fn_80299040(&lbl_80347568);
    if (object->mesh != 0 && (object->mesh->flags & 0x800)) {
        opacity[0] = root->values[7];
        opacity[1] = 1.0f;
        opacity[2] = 1.0f;
        opacity[3] = 1.0f;
        njSetConstantMaterial(opacity);
    }
#ifdef PORT_GUEST
    port_nj_join_begin(1);
#endif
    if (object->particleCount != 0) {
        particle = object->particles;
        for (particleIndex = 0; particleIndex < object->particleCount; particleIndex++, particle++) {
            if (particle->active != 0) {
                x = particle->values[0];
                y = particle->values[1];
                z = particle->values[2];
                /* [V] The ordered upper-Z branch at 80098F34 also rejects NaN. */
                if (x < -1200.0f || x > 1200.0f || y < -1200.0f || y > 1200.0f || z < -1200.0f || !(z <= 1200.0f)) {
                    particle->active = 0;
                } else {
                    njPushMatrixEx();
#ifdef PORT_GUEST
                    /* The lights by the root's matrix: the same for every piece, so placed once. */
                    if (!lightsPlaced)
#endif
                    {
                        fn_80286EE8();
                        fn_8028B498();
                    }
#ifdef PORT_GUEST
                    lightsPlaced = 1;
#endif
                    if (particle->delay <= 0) {
                        njTranslate(0, particle->values[0], particle->values[1], particle->values[2]);
                        particleAngleX = particle->values[3];
                        quantized = &particleX;
                        asm { psq_st particleAngleX, 0(quantized), 1, 5 }
                        angles[0] = particleX;
                        particleAngleY = particle->values[4];
                        quantized = &particleY;
                        asm { psq_st particleAngleY, 0(quantized), 1, 5 }
                        angles[1] = particleY;
                        particleAngleZ = particle->values[5];
                        quantized = &particleZ;
                        asm { psq_st particleAngleZ, 0(quantized), 1, 5 }
                        angles[2] = particleZ;
                        if (battleTransitionParticleRotateZxy != 0) njRotateZXY(0, angles[0], angles[1], angles[2]);
                        else njRotateXYZ(0, angles[0], angles[1], angles[2]);
                        scale = 1.0f + particle->values[6];
                        njScale(0, scale, scale, scale);
                    } else {
                        njTranslate(0, particle->values[0], particle->values[1], particle->values[2]);
                        njScale(0, 0.9090909f, 1.0f, 1.0f);
                    }
                    fn_80287B38(particle->model);
                    njPopMatrixEx();
                }
            }
        }
    }
#ifdef PORT_GUEST
    port_nj_join_flush(1);
#endif
    njPopMatrixEx();
}

/* NON_MATCHING: battleTransitionUpdateParticles - pass 1: comparison operands and paired-channel instruction scheduling differ after two attempts. */
void battleTransitionUpdateParticles(BattleTransitionParticle *particles, s32 count)
{
    s32 particleIndex, channelIndex;
    BattleTransitionParticle *particle = particles;
    BattleTransitionChannel *channel;
    f32 *value;
    for (particleIndex = 0; particleIndex < count; particleIndex++, particle++) {
        if (particle->delay > 0) particle->delay--;
        else if (particle->active != 0) {
            value = particle->values;
            channel = particle->channels;
            for (channelIndex = 0; channelIndex < 8; channelIndex++, value++, channel++) {
                if (channel->active != 0) {
                    channel->velocity += channel->acceleration;
                    *value += channel->velocity;
                    if (channel->limit != 0.0f && (f32)__fabs(channel->velocity) >= channel->limit) {
                        channel->acceleration = (f64)channel->acceleration * 0.5;
                    }
                }
            }
        }
    }
}

/* NON_MATCHING: battleTransitionUpdateSwirlParticles - Signed-word casts restored; orbit registers, signed-zero calculation and instruction scheduling differ. */
void battleTransitionUpdateSwirlParticles(BattleTransitionParticle *particles, s32 count)
{
    BattleTransitionParticle *particle = particles;
    s32 particleIndex = 0;
    f32 radius = battleTransitionOrbitParams->radius;
    f32 turn = battleTransitionOrbitParams->turn;
    f32 contraction = battleTransitionOrbitParams->contraction;
    f32 rise = battleTransitionOrbitParams->rise;
    f32 width = battleTransitionOrbitParams->width;
    s16 ramp = battleTransitionOrbitParams->rampFrames;
    s16 age;
    s32 angle, nextAngle;
    f32 distance, delta, weight, power, factor, nextRadius, angleFloat, signedZero;
    for (; particleIndex < count; particleIndex++, particle++) {
        if (particle->delay > 0) particle->delay--;
        else if (particle->active != 0) {
            angle = (s32)(10430.381f * (f32)atan2(particle->values[1], particle->values[0]));
            angleFloat = (f32)angle;
            distance = particle->values[0] / njCos((s32)(f32)angle);
            age = particle->age;
            distance *= 1.0f + particle->jitter;
            delta = distance - radius;
            factor = (width - (f32)__fabs(delta)) / width;
            weight = factor * factor;
            power = weight * weight;
            power *= power;
            if (age < ramp) {
                weight = weight * (f32)age / (f32)ramp;
                particle->age = age + 1;
                power = power * (f32)age / (f32)ramp;
            }
            if (delta >= 0.0f) {
                nextRadius = -(contraction * weight - distance);
                if (nextRadius < radius) nextRadius = radius;
            } else nextRadius = distance;
            nextAngle = (s32)(turn * weight + angleFloat);
            particle->values[0] = nextRadius * njCos(nextAngle);
            particle->values[1] = nextRadius * njSin(nextAngle);
            signedZero = 0.0f;
            if (rise < 0.0f) signedZero = -signedZero;
            if (rise == 0.0f) signedZero = 0.0f;
            particle->values[2] += rise * power + signedZero;
        }
    }
}

/* NON_MATCHING: battleTransitionSplitModelIntoPieces - pass 1: typed strip construction changes register allocation; the closed domain proves the divisor is 1 or 2. */
s32 battleTransitionSplitModelIntoPieces(BattleTransitionPiece *pieces, const BattleTransitionModel *model)
{
    BattleTransitionPiece *piece = pieces;
    s32 pieceCount = 0, stripIndex, partIndex, pieceVertexIndex;
    const BattleTransitionGeometry *geometry = model->geometry;
    const BattleTransitionMeshData *mesh = geometry->mesh;
    u16 strips = mesh->stripCount;
    const u16 *scan = mesh->indices;
    const u16 *indices, *stripVertex;
    const BattleTransitionVertex *vertices = geometry->vertices->vertices;
    s32 rawCount, vertexCount, parts, winding, step;
    u32 reversed;
    s16 outputCount;
    u16 index, textureU, textureV;
    s32 numerator, divisor;
    for (stripIndex = 0; stripIndex < strips; stripIndex++) {
        rawCount = *scan++;
        reversed = rawCount & 0x8000;
        vertexCount = rawCount;
        /* [V] 80099498 negates the full zero-extended word without a later
         * halfword truncation. m2c's u16 temporary would change this path. */
        if (reversed != 0) vertexCount = -rawCount;
        winding = battleTransitionPieceVertexCount;
        indices = scan;
        numerator = vertexCount - 2;
        divisor = winding - 2;
        /* [V] The sole caller dispatches with a table-selected count of 3 or 4. */
        parts = numerator / divisor;
        scan += vertexCount * 3;
        if (reversed != 0) winding = -winding;
        for (partIndex = 0; partIndex < parts; partIndex++) {
            stripVertex = indices;
            index = 0;
            piece->vertexCursor = piece->vertices->vertices;
            piece->vertexStart = piece->vertexCursor;
            piece->indexCursor = piece->mesh->indices;
            piece->stripStart = piece->indexCursor;
            piece->indexCursor++;
            piece->vertexCount = 0;
            piece->stripCount = 0;
            piece->indexCount = 0;
            piece->winding = winding;
            for (pieceVertexIndex = 0; pieceVertexIndex < battleTransitionPieceVertexCount; pieceVertexIndex++) {
                textureU = stripVertex[1];
                textureV = stripVertex[2];
                outputCount = (s16)stripVertex[0];
                stripVertex += 3;
                *piece->indexCursor++ = index;
                *piece->indexCursor++ = textureU;
                *piece->indexCursor++ = textureV;
                piece->indexCount++;
                memcpy(piece->vertexCursor, &vertices[outputCount], 0x18);
                winding = -winding;
                index++;
                piece->vertexCursor++;
                piece->vertexCount++;
            }
            battleTransitionCenterPieceVertices(piece);
            piece->stripCount++;
            outputCount = piece->indexCount;
            if (piece->winding < 0) outputCount = -outputCount;
            *piece->stripStart = outputCount;
            piece->vertices->vertexCount = piece->vertexCount;
            *(u32 *)piece->vertexCursor = 0xFF;
            piece->vertices->wordCount = piece->vertexCount * 6 + 1;
            if ((u32)piece->indexCursor & 2) *piece->indexCursor++ = 0;
            piece->mesh->wordCount = ((u32)((u8 *)piece->indexCursor - (u8 *)piece->mesh->indices) >> 1) + 1;
            piece->mesh->stripCount = piece->stripCount;
            *piece->indexCursor++ = 0xFF;
            piece->active = 1;
            pieceCount++;
            piece++;
            if (pieceCount >= 0x600) return pieceCount;
            step = battleTransitionPieceVertexCount - 2;
            indices += step * 3;
        }
    }
    return pieceCount;
}

void battleTransitionCenterPieceVertices(BattleTransitionPiece *piece)
{
    f32 sumX = 0.0f, sumY = 0.0f;
    BattleTransitionVertex *start = piece->vertexStart;
    BattleTransitionVertex *vertex = start;
    s32 vertexIndex;
    f32 centerX, centerY;
    for (vertexIndex = 0; vertexIndex < battleTransitionPieceVertexCount; vertexIndex++, vertex++) {
        sumX += vertex->position.x;
        sumY += vertex->position.y;
    }
    /* [V] Count zero executes both floating divides at 800997E4/EC and
     * stores their NaN results without entering the subtraction loop. */
    centerX = sumX / (f32)battleTransitionPieceVertexCount;
    centerY = sumY / (f32)battleTransitionPieceVertexCount;
    vertex = start;
    for (vertexIndex = 0; vertexIndex < battleTransitionPieceVertexCount; vertexIndex++, vertex++) {
        vertex->position.x -= centerX;
        vertex->position.y -= centerY;
    }
    piece->centerX = centerX;
    piece->centerY = centerY;
}

/* NON_MATCHING: battleTransitionInitPools - pass 1: root/next pointer register assignment differs after two attempts. */
void battleTransitionInitPools(void)
{
    BattleTransitionParticle *root, *next;
    battleTransitionObjectState.objects = fn_801E1C7C(0xBB1C);
    memset(battleTransitionObjectState.objects, 0, 0xBB1C);
    battleTransitionVertexParticlePool = fn_801E1C7C(0x459C1);
    memset(battleTransitionVertexParticlePool, 0, 0x459C1);
    battleTransitionVertexParticleCursor = battleTransitionVertexParticlePool;
    battleTransitionPiecePool = fn_801E1C7C(0x90000);
    memset(battleTransitionPiecePool, 0, 0x90000);
    battleTransitionPieceCursor = battleTransitionPiecePool;
    battleTransitionParticlePool = fn_801E1C7C(0x43969);
    memset(battleTransitionParticlePool, 0, 0x43969);
    root = battleTransitionParticlePool;
    battleTransitionParticleCount = 0;
    next = root + 1;
    battleTransitionRootParticle = root;
    battleTransitionParticleStart = next;
    battleTransitionParticleCursor = next;
    battleTransitionOrbitParams = 0;
}

/* [V] Four unused zero bytes end the assigned pool at 80348C38. */
#ifdef __MWERKS__
__declspec(section ".sdata2")
#endif
const f32 battleTransitionPoolTail = 0.0f;
