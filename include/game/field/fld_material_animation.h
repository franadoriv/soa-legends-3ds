#ifndef GAME_FIELD_FLD_MATERIAL_ANIMATION_H
#define GAME_FIELD_FLD_MATERIAL_ANIMATION_H

#include "types.h"
#include "game/model/anim_frame_sequence.h"
#include "game/graphics/texture_animation.h"
#include "game/graphics/texture_cache.h"

/* [V] Loads, stores and record strides checked against 800C5C14-800C6310.
 * [I] Partial layouts and descriptive names; original declarations unknown. */
typedef struct fldMaterialColorKey {
    u8 unk0;
    u8 red, green, blue;
    s32 duration;
} fldMaterialColorKey;

typedef struct fldMaterialColorTrack {
    u8 unk0;
    u8 red, green, blue;
    s16 count;
    s16 unk6;
    fldMaterialColorKey keys[1];
} fldMaterialColorTrack;

typedef struct fldMaterialAlphaKey {
    s16 value;
    s16 duration;
} fldMaterialAlphaKey;

typedef struct fldMaterialAlphaTrack {
    u8 count;
    u8 initial;
    u8 unk2[2];
    fldMaterialAlphaKey keys[1];
} fldMaterialAlphaTrack;

typedef struct fldMaterialFrameTrack {
    s16 count;
    s16 unk2;
    animFrameSequenceEntry keys[1];
} fldMaterialFrameTrack;

typedef struct fldMaterialParameterBlock {
    s16 payloadWordCount;
    s16 kind;
    union {
        fldMaterialFrameTrack frames;
        fldMaterialAlphaTrack alpha;
        fldMaterialColorTrack colors;
        s16 uvScroll[2];
    } data;
} fldMaterialParameterBlock;

typedef struct fldMaterialParameters {
    u32 count;
    u8 unk4[0x24];
    s32 firstFrame;
    s32 lastFrame;
    s32 motionSpeedPercent;
    fldMaterialParameterBlock commands[1];
} fldMaterialParameters;

typedef struct fldMaterialMotionList {
    u32 count;
} fldMaterialMotionList;

typedef struct fldMaterialRecord {
    u8 unk0[0x10];
    fldMaterialParameters *parameters;
    u8 unk14[8];
    fldMaterialMotionList *motions;
    texList *textures;
} fldMaterialRecord;

typedef struct fldMaterialWork {
    u8 unk0[0x1C];
    f32 alpha;
    f32 red, green, blue;
    u8 unk2C[0xB8];
    void *model;
    void *motion;
    u8 unkEC[0x14];
    texList *textures;
    u8 unk104[0x84];
    u32 animationFlags;
    u8 unk18C[0x20];
    texAnimBinding *textureAnimation;
    animFrameSequence *frameSequence;
    u8 unk1B4[0x14];
    fldMaterialRecord *record;
    u8 unk1CC[0x30];
    s16 alphaKeyIndex;
    s16 alphaTicksRemaining;
    s16 colorKeyIndex;
    s16 colorTicksRemaining;
    s16 uvScrollMode;
    s16 uvScrollU;
    s16 uvScrollV;
    u8 unk20A[0x42];
    f32 targetAlpha;
    f32 targetRed, targetGreen, targetBlue;
    fldMaterialAlphaTrack *alphas;
    fldMaterialFrameTrack *frames;
    fldMaterialColorTrack *colors;
} fldMaterialWork;

#ifdef __MWERKS__
typedef char fldMaterialColorKeySize[sizeof(fldMaterialColorKey) == 8 ? 1 : -1];
typedef char fldMaterialAlphaKeySize[sizeof(fldMaterialAlphaKey) == 4 ? 1 : -1];
typedef char fldMaterialWorkSize[sizeof(fldMaterialWork) == 0x268 ? 1 : -1];
#endif

s32 fldActorStepMaterialColorKeys(fldMaterialWork *work);
s32 fldActorDrawAndStepMaterialAnimation(fldMaterialWork *work);
void fldActorInitMaterialAnimation(fldMaterialWork *work);

#endif
