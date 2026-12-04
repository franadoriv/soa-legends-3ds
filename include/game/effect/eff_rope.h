#ifndef GAME_EFFECT_EFF_ROPE_H
#define GAME_EFFECT_EFF_ROPE_H

#include "game/task.h"

/* [V] Accessed offsets and array extents checked against this unit's five
 * functions. [I] These are partial layouts, not historical declarations. */
typedef struct effRopeVector { f32 x, y, z; } effRopeVector;
typedef struct effRopeState {
    effRopeVector points[50];
    effRopeVector previousPoints[50];
    effRopeVector velocities[50];
    effRopeVector startPosition, unk714, endPosition, initialOrigin;
    f32 segmentLength;
    /* [V] scptTskGetControlledActor returns an input/nested pointer; effGetNodeTransformWithOffset
     * dereferences the returned value at +0x1C8 and +0x104. */
    void *startActor, *endActor;
} effRopeState;
typedef struct effRopeParameters {
    u32 count;
    u8 unk4[0x20];
    s32 startTaskId, startNodeSelector;
    effRopeVector startOffset;
    s32 endTaskId, endNodeSelector;
    effRopeVector endOffset;
    f32 u0, v0, u1, v1;
} effRopeParameters;
typedef struct effRopeResource {
    u8 unk0[0x10];
    effRopeParameters *parameters;
    u8 unk14[0xC];
    u32 textureList;
} effRopeResource;
typedef struct effRopeWork {
    u8 unk0[0x54];
    f32 segmentLength;
    u8 unk58[0xA8];
    u32 textureList;
    u8 unk104[0xC4];
    effRopeResource *resource;
    u8 unk1CC[0x40];
    s32 startTaskId, endTaskId;
    u8 unk214[0x48];
    effRopeState *rope;
    u8 unk260[0xC];
    u8 unk26C;
} effRopeWork;

void eff_ropeResetPoints(effRopeWork *);
void drawTexturedRibbonFromPoints(effRopeVector *, s32, f32, f32, f32, f32);
void effRopeUpdateAndDraw(effRopeWork *);
void eff_ropeInitState(effRopeWork *);
void eff_ropeact(UnkTask *);

#endif
