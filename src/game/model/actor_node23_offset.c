#include "game/model/actor_node23_offset.h"

#pragma pool_data on

extern BOOL njPushMatrixEx(void);
extern BOOL njPopMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern void njUnitMatrix(void *);
extern void njRotateY(void *, s32);
extern void njTranslateEx(modelNode23Vector *);
extern void njRotateEx(modelNode23Angles *, s32);
extern void njScaleEx(modelNode23Vector *);
extern void njGetTranslation(void *, modelNode23Vector *);
extern void njMultiMatrix(void *, void *);

modelNode23MotionContext modelNode23MotionState;
void (*modelNode23VectorInterpolators[2])(modelNode23VectorKey *, u32, u32, modelNode23Vector *) = {
    modelNode23InterpolateVectorLinear, modelNode23InterpolateVectorSpline
};
void (*modelNode23RotationInterpolators[2])(modelNode23RotationKey *, u32, u32, modelNode23Angles *) = {
    modelNode23InterpolateRotationLinear, modelNode23InterpolateRotationSpline
};
/* [V] Tentative small-data definitions are emitted in reverse order. */
u32 *modelNode23OneChannelRecord;
u32 *modelNode23TwoChannelRecord;
u32 *modelNode23ThreeChannelRecord;
u32 *modelNode23FourChannelRecord;
s32 modelNode23SourceChannelCount;
s32 modelNode23InterpolationMode;
s32 modelNode23ChannelCount;
u32 modelNode23ChannelMask;
s32 modelNode23HasInterpolationFlags;
s32 modelNode23TraversalIndex;

typedef struct modelNode23DivisorPair { f32 values[2]; } modelNode23DivisorPair;
const modelNode23DivisorPair modelNode23VectorSplineDivisorInit = {{1.0f, 1.0f}};
const modelNode23DivisorPair modelNode23VectorLinearDivisorInit = {{1.0f, 1.0f}};
const modelNode23DivisorPair modelNode23RotationLinearDivisorInit = {{1.0f, 1.0f}};
const modelNode23DivisorPair modelNode23RotationSplineDivisorInit = {{1.0f, 1.0f}};

void actorGetNode23Offset(actorNode23Work *actor, modelNode23Vector *offset, s32 angleY)
{
    modelNode23Vector nodeOffset;
    modelNode23Object *node = (modelNode23Object *)((u8 *)actor->model + 8);
    if (actor->motion != 0) {
        modelNode23SourceChannelCount = actor->motion->format & 15;
        modelNode23InterpolationMode = actor->motion->format >> 6;
        switch (modelNode23SourceChannelCount) {
        case 1: modelNode23OneChannelRecord = actor->motion->data; break;
        case 2: modelNode23TwoChannelRecord = actor->motion->data; break;
        case 3: modelNode23ThreeChannelRecord = actor->motion->data; break;
        case 4: modelNode23FourChannelRecord = actor->motion->data; break;
        }
        modelNode23InitMotion(actor->motion, actor->frame);
    }
    modelNode23TraversalIndex = 0;
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njUnitMatrix(0);
    njRotateY(0, angleY);
    modelWalkForNode23Offset(node, actor->motion, &nodeOffset, actor->frame);
    njPopMatrixEx();
    offset->x = nodeOffset.x;
    offset->y = nodeOffset.y;
    offset->z = nodeOffset.z;
}

void modelWalkForNode23Offset(modelNode23Object *node, modelNode23Motion *motion, modelNode23Vector *offset, f32 frame)
{
    modelNode23Vector position;
    modelNode23Angles angle;
    modelNode23Vector scale;
    do {
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        if (modelNode23HasMotionChannel(motion, 1, 0)) {
            modelNode23SamplePosition(&position, modelNode23InterpolationMode);
        } else {
            position.x = node->position.x;
            position.y = node->position.y;
            position.z = node->position.z;
        }
        if (modelNode23HasMotionChannel(motion, 2, 1)) {
            modelNode23SampleRotation(&angle, modelNode23InterpolationMode);
        } else {
            angle.x = node->rotation.x;
            angle.y = node->rotation.y;
            angle.z = node->rotation.z;
        }
        if (modelNode23HasMotionChannel(motion, 4, 2)) {
            modelNode23SampleScale(&scale, modelNode23InterpolationMode);
        } else {
            scale.x = node->scale.x;
            scale.y = node->scale.y;
            scale.z = node->scale.z;
        }
        njTranslateEx(&position);
        njRotateEx(&angle, 0);
        njScaleEx(&scale);
        if (modelNode23TraversalIndex == 23) {
            njGetTranslation(0, offset);
        }
        if (motion != 0) {
            modelNode23AdvanceMotionRecord();
            switch (modelNode23SourceChannelCount) {
            case 1: modelNode23OneChannelRecord += 2; break;
            case 2: modelNode23TwoChannelRecord += 4; break;
            case 3: modelNode23ThreeChannelRecord += 6; break;
            case 4: modelNode23FourChannelRecord += 8; break;
            }
        }
        modelNode23TraversalIndex++;
        if (node->child != 0) {
            modelWalkForNode23Offset(node->child, motion, offset, frame);
        }
        njPopMatrixEx();
        node = node->sibling;
    } while (node != 0);
}

#define SELECT_COLUMNS() \
    switch (modelNode23ChannelCount) { \
    case 1: modelNode23MotionState.keyCounts = (u32 *)(modelNode23MotionState.keyTables = (void **)modelNode23MotionState.record) + 1; break; \
    case 2: modelNode23MotionState.keyCounts = (u32 *)(modelNode23MotionState.keyTables = (void **)modelNode23MotionState.record) + 2; break; \
    case 3: modelNode23MotionState.keyCounts = (u32 *)(modelNode23MotionState.keyTables = (void **)modelNode23MotionState.record) + 3; break; \
    case 4: modelNode23MotionState.keyCounts = (u32 *)(modelNode23MotionState.keyTables = (void **)modelNode23MotionState.record) + 4; break; \
    }

/* [V] Unsigned key search, including the original pre-null-check reads. */
#define FIND_KEY() \
    high = count; \
    time = (u32)modelNode23MotionState.frame; \
    while (high - low > 1) { \
        u32 middle = (low + high) >> 1; \
        if (time >= keys[middle].frame) { \
            low = middle; \
        } else { \
            high = middle; \
        } \
    }

/* NON_MATCHING: modelNode23SampleScale - Column-address formation and search registers differ after chained assignments, local pointers, load-order and register-local probes; all search paths reviewed. */
BOOL modelNode23SampleScale(modelNode23Vector *scale, s32 interpolationMode)
{
    u32 column = 0;
    u32 low, high, count, time;
    modelNode23VectorKey *keys;
    if (modelNode23ChannelMask & 1) column = 1;
    if (modelNode23ChannelMask & 2) column++;
    SELECT_COLUMNS();
    low = 0;
    count = modelNode23MotionState.keyCounts[column];
    keys = modelNode23MotionState.keyTables[column];
    FIND_KEY();
    if (keys != 0) {
        modelNode23VectorInterpolators[interpolationMode](keys, low, count, scale);
        return 1;
    }
    return 0;
}

void modelNode23AdvanceMotionRecord(void)
{
    switch (modelNode23ChannelCount) {
    case 1: modelNode23MotionState.record += 2; break;
    case 2: modelNode23MotionState.record += 4; break;
    case 3: modelNode23MotionState.record += 6; break;
    case 4: modelNode23MotionState.record += 8; break;
    }
    if (modelNode23MotionState.matrix != 0) {
        njMultiMatrix(0, modelNode23MotionState.matrix);
    }
}

/* NON_MATCHING: modelNode23SampleRotation - Column-address formation and search registers differ after chained assignments, local pointers, load-order and register-local probes; all search paths reviewed. */
BOOL modelNode23SampleRotation(modelNode23Angles *rotation, s32 interpolationMode)
{
    u32 column = modelNode23ChannelMask & 1;
    u32 low, high, count, time;
    modelNode23RotationKey *keys;
    SELECT_COLUMNS();
    low = 0;
    count = modelNode23MotionState.keyCounts[column];
    keys = modelNode23MotionState.keyTables[column];
    FIND_KEY();
    if (keys != 0) {
        modelNode23RotationInterpolators[interpolationMode](keys, low, count, rotation);
        return 1;
    }
    return 0;
}

/* NON_MATCHING: modelNode23SamplePosition - Column-address formation and search registers differ after chained assignments, local pointers, load-order and register-local probes; all search paths reviewed. */
BOOL modelNode23SamplePosition(modelNode23Vector *position, s32 interpolationMode)
{
    u32 low, high, count, time;
    modelNode23VectorKey *keys;
    SELECT_COLUMNS();
    low = 0;
    count = modelNode23MotionState.keyCounts[0];
    keys = modelNode23MotionState.keyTables[0];
    FIND_KEY();
    if (keys != 0) {
        modelNode23VectorInterpolators[interpolationMode](keys, low, count, position);
        return 1;
    }
    return 0;
}

void modelNode23InitMotion(modelNode23Motion *motion, f32 frame)
{
    if (motion != 0) {
        if (frame >= (f32)motion->frameCount) return;
        modelNode23ChannelCount = (u16)(motion->format & ~0xC0);
        modelNode23HasInterpolationFlags = (motion->format & 0xC0) > 0;
        modelNode23ChannelMask = motion->channelMask;
        modelNode23MotionState.record = motion->data;
        modelNode23MotionState.frameCount = motion->frameCount;
    } else {
        modelNode23ChannelCount = 0;
        modelNode23HasInterpolationFlags = 0;
        modelNode23ChannelMask = 0;
    }
    modelNode23MotionState.frame = frame;
    modelNode23MotionState.unk14 = 0;
    modelNode23MotionState.matrix = 0;
}

BOOL modelNode23HasMotionChannel(modelNode23Motion *motion, u32 channelMask, s32 channelIndex)
{
    if (motion != 0 && (motion->channelMask & channelMask)) {
        switch (modelNode23SourceChannelCount) {
        case 1: if (modelNode23OneChannelRecord[channelIndex] != 0) return 1; break;
        case 2: if (modelNode23TwoChannelRecord[channelIndex] != 0) return 1; break;
        case 3: if (modelNode23ThreeChannelRecord[channelIndex] != 0) return 1; break;
        case 4: if (modelNode23FourChannelRecord[channelIndex] != 0) return 1; break;
        }
    }
    return 0;
}

/* [V] The two-entry local initializer is emitted separately for each body.
 * Unsigned subtraction and remainder retain the original wrap behavior.
 * [V] The fallback divisor is selected when the signed time delta is <= 0. */
#define KEY_FACTOR(a, b, pool) \
    modelNode23DivisorPair divisor = pool; \
    u32 delta = (b)->frame - (a)->frame; \
    f32 factor = (divisor.values[1] = (f32)delta, \
        (modelNode23MotionState.frame - (f32)(a)->frame) / divisor.values[(s32)delta > 0])

/* [V] Keep the previous-key product first in the following two cubic bodies:
 * MWCC then fuses that product into the separately rounded current-key product,
 * as in the reference. Synthetic instruction execution checks extrapolation too. */
/* NON_MATCHING: modelNode23InterpolateRotationSpline - Cubic coefficient scheduling and integer-conversion registers differ after local-array, named-pair, coefficient-temporary and fused-expression probes; cyclic indexing and arithmetic reviewed. */
void modelNode23InterpolateRotationSpline(modelNode23RotationKey *keys, u32 keyIndex, u32 keyCount, modelNode23Angles *output)
{
    modelNode23RotationKey *currentKey = &keys[keyIndex];
    modelNode23RotationKey *followingKey = &keys[(keyIndex + 1) % keyCount];
    modelNode23RotationKey *previous = &keys[(keyIndex + (keyCount - 1)) % keyCount];
    modelNode23RotationKey *next = &keys[(keyIndex + 2) % keyCount];
    KEY_FACTOR(currentKey, followingKey, modelNode23RotationSplineDivisorInit);
    f32 square = factor * factor;
    f32 cube = square * factor;
    f32 c3 = 0.5f * (cube - square);
    f32 twice = 2.0f * square;
    f32 c0 = 1.0f + (1.5f * cube - 2.5f * square);
    f32 c1 = 0.5f * ((-cube + twice) - factor);
    f32 c2 = 0.5f * factor + (-1.5f * cube + twice);
    output->x = c1 * previous->value.x + c0 * currentKey->value.x + c2 * followingKey->value.x + c3 * next->value.x;
    output->y = c1 * previous->value.y + c0 * currentKey->value.y + c2 * followingKey->value.y + c3 * next->value.y;
    output->z = c1 * previous->value.z + c0 * currentKey->value.z + c2 * followingKey->value.z + c3 * next->value.z;
}

/* NON_MATCHING: modelNode23InterpolateRotationLinear - Integer-conversion allocation and initialization scheduling differ after local-array, named-pair and factor-expression probes; signed-delta selection and truncation reviewed. */
void modelNode23InterpolateRotationLinear(modelNode23RotationKey *keys, u32 keyIndex, u32 keyCount, modelNode23Angles *output)
{
    modelNode23RotationKey *currentKey = &keys[keyIndex];
    modelNode23RotationKey *followingKey = &keys[(keyIndex + 1) % keyCount];
    KEY_FACTOR(currentKey, followingKey, modelNode23RotationLinearDivisorInit);
    f32 remaining = 1.0f - factor;
    output->x = currentKey->value.x * remaining + followingKey->value.x * factor;
    output->y = currentKey->value.y * remaining + followingKey->value.y * factor;
    output->z = currentKey->value.z * remaining + followingKey->value.z * factor;
}

/* NON_MATCHING: modelNode23InterpolateVectorLinear - Pointer registers and initialization scheduling differ after local-array, named-pair and factor-expression probes; signed-delta selection and fused arithmetic reviewed. */
void modelNode23InterpolateVectorLinear(modelNode23VectorKey *keys, u32 keyIndex, u32 keyCount, modelNode23Vector *output)
{
    modelNode23VectorKey *currentKey = &keys[keyIndex];
    modelNode23VectorKey *followingKey = &keys[(keyIndex + 1) % keyCount];
    KEY_FACTOR(currentKey, followingKey, modelNode23VectorLinearDivisorInit);
    f32 remaining = 1.0f - factor;
    output->x = currentKey->value.x * remaining + followingKey->value.x * factor;
    output->y = currentKey->value.y * remaining + followingKey->value.y * factor;
    output->z = currentKey->value.z * remaining + followingKey->value.z * factor;
}

/* NON_MATCHING: modelNode23InterpolateVectorSpline - Cubic coefficient scheduling and pointer registers differ after local-array, named-pair, coefficient-temporary and fused-expression probes; cyclic indexing and arithmetic reviewed. */
void modelNode23InterpolateVectorSpline(modelNode23VectorKey *keys, u32 keyIndex, u32 keyCount, modelNode23Vector *output)
{
    modelNode23VectorKey *currentKey = &keys[keyIndex];
    modelNode23VectorKey *followingKey = &keys[(keyIndex + 1) % keyCount];
    modelNode23VectorKey *previous = &keys[(keyIndex + (keyCount - 1)) % keyCount];
    modelNode23VectorKey *next = &keys[(keyIndex + 2) % keyCount];
    KEY_FACTOR(currentKey, followingKey, modelNode23VectorSplineDivisorInit);
    f32 square = factor * factor;
    f32 cube = square * factor;
    f32 c3 = 0.5f * (cube - square);
    f32 twice = 2.0f * square;
    f32 c0 = 1.0f + (1.5f * cube - 2.5f * square);
    f32 c1 = 0.5f * ((-cube + twice) - factor);
    f32 c2 = 0.5f * factor + (-1.5f * cube + twice);
    output->x = c1 * previous->value.x + c0 * currentKey->value.x + c2 * followingKey->value.x + c3 * next->value.x;
    output->y = c1 * previous->value.y + c0 * currentKey->value.y + c2 * followingKey->value.y + c3 * next->value.y;
    output->z = c1 * previous->value.z + c0 * currentKey->value.z + c2 * followingKey->value.z + c3 * next->value.z;
}
