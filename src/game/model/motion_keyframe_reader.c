#include "game/model/motion_keyframe_reader.h"

typedef motionKeyframe Key;
typedef motionKeyValue Value;
typedef motionNodeChannels Channels;
typedef motionKeyEvaluator Evaluate;

extern motionReaderState lbl_80316940;
extern u16 lbl_80347898, lbl_8034789A, lbl_8034789C;
extern void njMultiMatrix(void *, void *);

Evaluate motionVectorInterpolators[2] = {motionInterpolateVectorLinear, motionInterpolateVectorCatmullRom};
Evaluate motionRotationInterpolators[2] = {motionInterpolateRotationLinear, motionInterpolateRotationCatmullRom};

typedef struct motionInterpolationDivisors { f32 value[2]; } Divisors;
const Divisors motionVectorLinearDivisorDefaults = {{1.0f, 1.0f}};
const Divisors motionRotationLinearDivisorDefaults = {{1.0f, 1.0f}};
const Divisors motionVectorSplineDivisorDefaults = {{1.0f, 1.0f}};
const Divisors motionRotationSplineDivisorDefaults = {{1.0f, 1.0f}};

/* [V] The reference forms each unsigned remainder as dividend minus
 * quotient times count. At count0 that product is0 for any DIVWU result.
 * A nonzero divisor preserves this value without undefined C division. */
static inline u32 key_remainder(u32 dividend, u32 count)
{
    u32 divisor = count + (count == 0);
    return dividend - (dividend / divisor) * count;
}

/* NON_MATCHING: motionInterpolateRotationCatmullRom - Seven forms retain index/register/pool layout differences; the defined unsigned remainder preserves count0 and the ordered four-key FMA and native FCTIWZ cascade was reviewed. */
void motionInterpolateRotationCatmullRom(Key *keys, u32 index, u32 count, Value *out)
{
    Divisors divisors = motionRotationSplineDivisorDefaults;
    Key *current = &keys[index];
    Key *next = &keys[key_remainder(index + 1, count)];
    u32 firstFrame = current->frame;
    motionReaderState *state = &lbl_80316940;
    u32 frameSpan = next->frame - firstFrame;
    f32 fraction, fractionSquared, fractionCubed;
    f32 afterWeight, nextWeight, previousWeight, currentWeight;
    Key *after;
    Key *previous;

    divisors.value[1] = (f32)frameSpan;
    fraction = (state->time - (f32)firstFrame) / divisors.value[(s32)frameSpan > 0];
    previous = &keys[key_remainder(index + (count - 1), count)];
    after = &keys[key_remainder(index + 2, count)];
    fractionSquared = fraction * fraction;
    fractionCubed = fractionSquared * fraction;
    previousWeight = 0.5f * ((-fractionCubed + 2.0f * fractionSquared) - fraction);
    currentWeight = 1.0f;
    currentWeight += 1.5f * fractionCubed - 2.5f * fractionSquared;
    nextWeight = 0.5f * fraction + (-1.5f * fractionCubed + 2.0f * fractionSquared);
    afterWeight = 0.5f * (fractionCubed - fractionSquared);
    out->angles.x = afterWeight * (f32)after->value.angles.x +
               (nextWeight * (f32)next->value.angles.x +
                (previousWeight * (f32)previous->value.angles.x + currentWeight * (f32)current->value.angles.x));
    out->angles.y = afterWeight * (f32)after->value.angles.y +
               (nextWeight * (f32)next->value.angles.y +
                (previousWeight * (f32)previous->value.angles.y + currentWeight * (f32)current->value.angles.y));
    out->angles.z = afterWeight * (f32)after->value.angles.z +
               (nextWeight * (f32)next->value.angles.z +
                (previousWeight * (f32)previous->value.angles.z + currentWeight * (f32)current->value.angles.z));
}

/* NON_MATCHING: motionInterpolateVectorCatmullRom - Seven forms retain index/register/pool layout differences; the defined unsigned remainder preserves count0 and every ordered single-precision weight and four-key FMA output was reviewed. */
void motionInterpolateVectorCatmullRom(Key *keys, u32 index, u32 count, Value *out)
{
    Divisors divisors = motionVectorSplineDivisorDefaults;
    Key *current = &keys[index];
    Key *next = &keys[key_remainder(index + 1, count)];
    u32 firstFrame = current->frame;
    motionReaderState *state = &lbl_80316940;
    u32 frameSpan = next->frame - firstFrame;
    f32 fraction, fractionSquared, fractionCubed;
    struct motionSplineWeights { f32 current, previous, next, after; } weights;
    Key *previous;
    Key *after;

    divisors.value[1] = (f32)frameSpan;
    fraction = (state->time - (f32)firstFrame) / divisors.value[(s32)frameSpan > 0];
    previous = &keys[key_remainder(index + (count - 1), count)];
    after = &keys[key_remainder(index + 2, count)];
    fractionSquared = fraction * fraction;
    fractionCubed = fractionSquared * fraction;
    weights.previous = 0.5f * ((-fractionCubed + 2.0f * fractionSquared) - fraction);
    weights.current = 1.0f;
    weights.current += 1.5f * fractionCubed - 2.5f * fractionSquared;
    weights.next = 0.5f * fraction + (-1.5f * fractionCubed + 2.0f * fractionSquared);
    weights.after = 0.5f * (fractionCubed - fractionSquared);
    out->vector.x = weights.after * after->value.vector.x +
               (weights.next * next->value.vector.x +
                (weights.previous * previous->value.vector.x + weights.current * current->value.vector.x));
    out->vector.y = weights.after * after->value.vector.y +
               (weights.next * next->value.vector.y +
                (weights.previous * previous->value.vector.y + weights.current * current->value.vector.y));
    out->vector.z = weights.after * after->value.vector.z +
               (weights.next * next->value.vector.z +
                (weights.previous * previous->value.vector.z + weights.current * current->value.vector.z));
}

/* NON_MATCHING: motionInterpolateRotationLinear - Signed-word linear evaluation, wrapped indices and signed-positive divisor selection are complete. Scalar/record divisor copies, explicit frame/index temporaries and conversion expressions leave pointer, save-register and scheduling differences. */
void motionInterpolateRotationLinear(Key *keys, u32 index, u32 count, Value *out)
{
    Divisors divisors = motionRotationLinearDivisorDefaults;
    Key *current = &keys[index];
    u32 nextIndex = (index + 1) % count;
    Key *next = keys + nextIndex;
    u32 firstFrame = current->frame;
    u32 frameSpan = next->frame - firstFrame;
    f32 frameOffset = lbl_80316940.time - (f32)firstFrame;
    f32 fraction, inverseFraction;

    divisors.value[1] = (f32)frameSpan;
    fraction = frameOffset / divisors.value[(s32)frameSpan > 0];
    inverseFraction = 1.0f - fraction;
    out->angles.x = (f32)current->value.angles.x * inverseFraction + (f32)next->value.angles.x * fraction;
    out->angles.y = (f32)current->value.angles.y * inverseFraction + (f32)next->value.angles.y * fraction;
    out->angles.z = (f32)current->value.angles.z * inverseFraction + (f32)next->value.angles.z * fraction;
}

/* NON_MATCHING: motionInterpolateVectorLinear - Float linear evaluation preserves next times fraction followed by current times inverseFraction fused accumulation. Divisor-copy, pointer/index and frame/frameOffset forms leave temporary-register/load scheduling and pair-symbol reference differences. */
void motionInterpolateVectorLinear(Key *keys, u32 index, u32 count, Value *out)
{
    Divisors divisors = motionVectorLinearDivisorDefaults;
    Key *current = &keys[index];
    u32 nextIndex = (index + 1) % count;
    Key *next = keys + nextIndex;
    u32 firstFrame = current->frame;
    u32 frameSpan = next->frame - firstFrame;
    f32 frameOffset = lbl_80316940.time - (f32)firstFrame;
    f32 fraction, inverseFraction;

    divisors.value[1] = (f32)frameSpan;
    fraction = frameOffset / divisors.value[(s32)frameSpan > 0];
    inverseFraction = 1.0f - fraction;
    out->vector.x = current->value.vector.x * inverseFraction + next->value.vector.x * fraction;
    out->vector.y = current->value.vector.y * inverseFraction + next->value.vector.y * fraction;
    out->vector.z = current->value.vector.z * inverseFraction + next->value.vector.z * fraction;
}

void motionAdvanceNode(void)
{
    switch (lbl_8034789C) {
    case 1:
        lbl_80316940.cursor = (Channels *)((u8 *)lbl_80316940.cursor + sizeof(motionNodeChannels1));
        break;
    case 2:
        lbl_80316940.cursor = (Channels *)((u8 *)lbl_80316940.cursor + sizeof(motionNodeChannels2));
        break;
    case 3:
        lbl_80316940.cursor = (Channels *)((u8 *)lbl_80316940.cursor + sizeof(motionNodeChannels3));
        break;
    case 4:
        lbl_80316940.cursor = (Channels *)((u8 *)lbl_80316940.cursor + sizeof(motionNodeChannels4));
        break;
    }
    if (lbl_80316940.matrix != 0) {
        njMultiMatrix(0, lbl_80316940.matrix);
    }
}

/* [V] The encoded block has all key pointers first, then the matching counts.
 * The original leaves the previous bindings intact for unrecognized formats. */
#define BIND_CHANNELS() \
    switch (lbl_8034789C) { \
    case 1: { \
        motionReaderState *state = &lbl_80316940; \
        Channels *channels = state->cursor; \
        state->keys = (Key **)channels; \
        state->counts = channels->one.count; \
        break; \
    } \
    case 2: { \
        motionReaderState *state = &lbl_80316940; \
        Channels *channels = state->cursor; \
        state->keys = (Key **)channels; \
        state->counts = channels->two.count; \
        break; \
    } \
    case 3: { \
        motionReaderState *state = &lbl_80316940; \
        Channels *channels = state->cursor; \
        state->keys = (Key **)channels; \
        state->counts = channels->three.count; \
        break; \
    } \
    case 4: { \
        motionReaderState *state = &lbl_80316940; \
        Channels *channels = state->cursor; \
        state->keys = (Key **)channels; \
        state->counts = channels->four.count; \
        break; \
    } \
    }

s32 motionSampleScale(Value *out, u32 interpolationMode)
{
    u32 channel = 0;
    Key *keys;
    u32 count;
    u32 low;
    u32 high;
    u32 frame;
    u32 *keyCounts;
    Key **keyTables;

    if (lbl_8034789A & 1) channel = 1;
    if (lbl_8034789A & 2) channel++;
    BIND_CHANNELS();
    low = 0;
    keyCounts = lbl_80316940.counts;
    keyTables = lbl_80316940.keys;
    keys = keyTables[channel];
    count = keyCounts[channel];
    high = count;
    frame = (u32)lbl_80316940.time;
    while (high - low > 1) {
        u32 middle = (low + high) / 2;
        if (frame >= keys[middle].frame) {
            low = middle;
        } else {
            high = middle;
        }
    }
    if (keys != 0) {
        motionVectorInterpolators[interpolationMode](keys, low, count, out);
        return 1;
    }
    out->vector.x = 1.0f;
    out->vector.y = 1.0f;
    out->vector.z = 1.0f;
    return 0;
}

/* NON_MATCHING: motionSampleRotation - Channel/cursor register allocation differs; format binding, unsigned binary search, integer defaults and indirect dispatch follow the reference. */
s32 motionSampleRotation(Value *out, u32 interpolationMode)
{
    u32 channel = lbl_8034789A & 1;
    Key *selectedKeys;
    Key *keys;
    u32 count;
    u32 low;
    u32 high;
    u32 frame;
    u32 *keyCounts;
    Key **keyTables;

    BIND_CHANNELS();
    low = 0;
    keyCounts = lbl_80316940.counts;
    keyTables = lbl_80316940.keys;
    selectedKeys = keyTables[channel];
    count = keyCounts[channel];
    keys = selectedKeys;
    high = count;
    frame = (u32)lbl_80316940.time;
    while (high - low > 1) {
        u32 middle = (low + high) / 2;
        if (frame >= keys[middle].frame) {
            low = middle;
        } else {
            high = middle;
        }
    }
    if (keys != 0) {
        motionRotationInterpolators[interpolationMode](keys, low, count, out);
        return 1;
    }
    out->angles.x = 0;
    out->angles.y = 0;
    out->angles.z = 0;
    return 0;
}

s32 motionSampleTranslation(Value *out, u32 interpolationMode)
{
    Key *keys;
    u32 count;
    u32 low;
    u32 high;
    u32 frame;
    u32 *keyCounts;
    Key **keyTables;

    BIND_CHANNELS();
    low = 0;
    keyCounts = lbl_80316940.counts;
    keyTables = lbl_80316940.keys;
    keys = keyTables[0];
    count = keyCounts[0];
    high = count;
    frame = (u32)lbl_80316940.time;
    while (high - low > 1) {
        u32 middle = (low + high) / 2;
        if (frame >= keys[middle].frame) {
            low = middle;
        } else {
            high = middle;
        }
    }
    if (keys != 0) {
        motionVectorInterpolators[interpolationMode](keys, low, count, out);
        return 1;
    }
    out->vector.x = 0.0f;
    out->vector.y = 0.0f;
    out->vector.z = 0.0f;
    return 0;
}

void motionInitTrackReader(motionTrack *track, f32 time)
{
    if (track != 0) {
        if (time >= (f32)track->duration) {
            return;
        }
        lbl_8034789C = track->format & ~0xC0;
        lbl_80347898 = (s32)(track->format & 0xC0) > 0;
        lbl_8034789A = track->flags;
        lbl_80316940.cursor = track->channels;
        lbl_80316940.duration = track->duration;
    } else {
        lbl_8034789C = 0;
        lbl_80347898 = 0;
        lbl_8034789A = 0;
    }
    lbl_80316940.time = time;
    lbl_80316940.unk14 = 0;
    lbl_80316940.matrix = 0;
}

/* [V] The owned pool ends with a typed float zero after the default vector. */
const f32 lbl_8034805C = 0.0f;
