#ifndef GAME_BATTLE_BATTLE_TRANSITION_H
#define GAME_BATTLE_BATTLE_TRANSITION_H

#include "types.h"

/* [V] Layouts follow loads, stores, copies and allocation strides in
 * 80097CEC-800998F4. [I] Descriptive names are not recovered source names. */
typedef struct BattleTransitionVec { f32 x, y, z; } BattleTransitionVec;
typedef struct BattleTransitionVertex { BattleTransitionVec position, normal; } BattleTransitionVertex;
typedef struct BattleTransitionVertexData {
    u16 wordCount, chunkTypeFlags;
    s16 vertexCount;
    u16 vertexBufferIndex;
    BattleTransitionVertex vertices[1];
} BattleTransitionVertexData;
typedef struct BattleTransitionMeshData {
    u32 unknown0, render4, render8, unknownC;
    u16 flags, wordCount, stripCount;
    u16 indices[1];
} BattleTransitionMeshData;
typedef struct BattleTransitionGeometry {
    BattleTransitionVertexData *vertices;
    BattleTransitionMeshData *mesh;
    u32 unknown8[4];
} BattleTransitionGeometry;
typedef struct BattleTransitionModel {
    u32 flags;
    BattleTransitionGeometry *geometry;
    u8 unknown8[0x2C];
} BattleTransitionModel;
typedef struct BattleTransitionChannel {
    s32 active;
    f32 acceleration, velocity, limit;
} BattleTransitionChannel;
typedef struct BattleTransitionParticle {
    s16 active, delay;
    BattleTransitionModel *model;
    BattleTransitionVertex *vertex;
    BattleTransitionChannel channels[8];
    f32 values[8];
    s16 age, unknownAE;
    f32 jitter;
} BattleTransitionParticle;
typedef struct BattleTransitionObject {
    s32 active;
    BattleTransitionModel model;
    BattleTransitionGeometry geometry;
    BattleTransitionVertexData *vertices;
    BattleTransitionMeshData *mesh;
    union { BattleTransitionVertexData data; u8 storage[0x94C0]; } vertexBuffer;
    union { BattleTransitionMeshData data; u8 storage[0x25F0]; } meshBuffer;
    s32 particleCount;
    BattleTransitionParticle *particles;
    s32 vertexMode, vertexCount;
    BattleTransitionParticle *vertexParticles;
} BattleTransitionObject;
typedef struct BattleTransitionPiece {
    s32 active;
    BattleTransitionModel model;
    BattleTransitionGeometry geometry;
    BattleTransitionVertexData *vertices;
    BattleTransitionMeshData *mesh;
    union { BattleTransitionVertexData data; u8 storage[0xA0]; } vertexBuffer;
    union { BattleTransitionMeshData data; u8 storage[0x60]; } meshBuffer;
    BattleTransitionVertex *vertexCursor, *vertexStart;
    u16 *stripStart, *indexCursor;
    s32 vertexCount, stripCount, indexCount;
    s16 winding, unknown176;
    f32 centerX, centerY;
} BattleTransitionPiece;
typedef struct BattleTransitionChannelParams {
    s32 active;
    f32 accelerationRange, accelerationBase, accelerationBias;
    f32 limit, velocityRange, velocityBase;
    u32 unknown1C;
} BattleTransitionChannelParams;
typedef struct BattleTransitionImpulse { f32 depth, amount; } BattleTransitionImpulse;
typedef struct BattleTransitionDelayParams { f32 xDivisor, xRandom, yDivisor, yRandom; } BattleTransitionDelayParams;
typedef struct BattleTransitionOrbit {
    f32 radius, turn, contraction, rise, width, unknown14, jitterRange;
    s16 rampFrames, unknown1E;
} BattleTransitionOrbit;

#ifdef __MWERKS__
typedef char BattleTransitionModelSize[sizeof(BattleTransitionModel) == 0x34 ? 1 : -1];
typedef char BattleTransitionParticleSize[sizeof(BattleTransitionParticle) == 0xB4 ? 1 : -1];
typedef char BattleTransitionObjectSize[sizeof(BattleTransitionObject) == 0xBB1C ? 1 : -1];
typedef char BattleTransitionPieceSize[sizeof(BattleTransitionPiece) == 0x180 ? 1 : -1];
#endif

s32 battleTransitionUpdate(s32 selection);
void battleTransitionStepCommandScript(void);
void battleTransitionInitParticlesFromPieces(BattleTransitionObject *object, BattleTransitionPiece *pieces, s32 count);
s16 battleTransitionAllocVertexParticles(BattleTransitionObject *object, s32 mode);
/* [V] Dispatcher-only entry; all reachable command parameters have nonzero depth. */
void battleTransitionApplyParticleImpulse(BattleTransitionParticle *particles, s32 count, const BattleTransitionImpulse *params);
void battleTransitionAddPositionBasedDelay(BattleTransitionParticle *particles, s32 count, const BattleTransitionDelayParams *params);
void battleTransitionAddParticleChannelMotion(BattleTransitionParticle *particles, s32 count, const BattleTransitionChannelParams *params);
void battleTransitionDrawParticles(BattleTransitionParticle *root);
void battleTransitionUpdateParticles(BattleTransitionParticle *particles, s32 count);
void battleTransitionUpdateSwirlParticles(BattleTransitionParticle *particles, s32 count);
/* [V] Dispatcher-only entry after selection sets the private vertex count to 3 or 4. */
s32 battleTransitionSplitModelIntoPieces(BattleTransitionPiece *pieces, const BattleTransitionModel *model);
void battleTransitionCenterPieceVertices(BattleTransitionPiece *piece);
void battleTransitionInitPools(void);

#endif
