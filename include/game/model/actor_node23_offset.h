#ifndef GAME_MODEL_ACTOR_NODE23_OFFSET_H
#define GAME_MODEL_ACTOR_NODE23_OFFSET_H

#include "types.h"

/* [V] Field offsets and four-byte pointers checked in this unit's GEAE8P
 * instructions. [I] These are partial access layouts, not recovered names. */
typedef struct modelNode23Vector { f32 x, y, z; } modelNode23Vector;
typedef struct modelNode23Angles { s32 x, y, z; } modelNode23Angles;
typedef struct modelNode23Object modelNode23Object;
struct modelNode23Object {
    u32 evalFlags;
    void *model;
    modelNode23Vector position;
    modelNode23Angles rotation;
    modelNode23Vector scale;
    modelNode23Object *child, *sibling;
};
typedef struct modelNode23Motion {
    void *data;
    u32 frameCount;
    u16 channelMask, format;
} modelNode23Motion;
typedef struct actorNode23Work {
    u8 unk0[0xE4];
    void *model;
    modelNode23Motion *motion;
    u8 unkEC[0xA0];
    f32 frame;
} actorNode23Work;
typedef struct modelNode23MotionContext {
    u32 *record;
    void **keyTables;
    u32 *keyCounts;
    f32 frame;
    u32 frameCount, unk14;
    void *matrix;
    u32 unk1C;
} modelNode23MotionContext;
typedef struct modelNode23VectorKey { u32 frame; modelNode23Vector value; } modelNode23VectorKey;
typedef struct modelNode23RotationKey { u32 frame; modelNode23Angles value; } modelNode23RotationKey;

void actorGetNode23Offset(actorNode23Work *, modelNode23Vector *, s32);
void modelWalkForNode23Offset(modelNode23Object *, modelNode23Motion *, modelNode23Vector *, f32);
BOOL modelNode23SampleScale(modelNode23Vector *, s32);
void modelNode23AdvanceMotionRecord(void);
BOOL modelNode23SampleRotation(modelNode23Angles *, s32);
BOOL modelNode23SamplePosition(modelNode23Vector *, s32);
void modelNode23InitMotion(modelNode23Motion *, f32);
BOOL modelNode23HasMotionChannel(modelNode23Motion *, u32, s32);
void modelNode23InterpolateRotationSpline(modelNode23RotationKey *, u32, u32, modelNode23Angles *);
void modelNode23InterpolateRotationLinear(modelNode23RotationKey *, u32, u32, modelNode23Angles *);
void modelNode23InterpolateVectorLinear(modelNode23VectorKey *, u32, u32, modelNode23Vector *);
void modelNode23InterpolateVectorSpline(modelNode23VectorKey *, u32, u32, modelNode23Vector *);

#endif
