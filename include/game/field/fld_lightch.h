#ifndef GAME_FIELD_FLD_LIGHTCH_H
#define GAME_FIELD_FLD_LIGHTCH_H
#include "game/task.h"

/* [V] Field widths/offsets from 800F0A18-800F0C68; names are descriptive [I]. */
typedef struct fldLightchSample { f32 sampleX, sampleZ, ambientRed, ambientGreen, ambientBlue, directionalRed, directionalGreen, directionalBlue, directionX, directionY, directionZ; } fldLightchSample;
typedef struct fldLightchParameters { u32 kind; fldLightchSample samples[7]; } fldLightchParameters;
typedef struct fldLightchResource { u8 pad0[0x10]; fldLightchParameters *parameters; } fldLightchResource;
typedef struct fldLightchWork {
    u8 pad0[0x38];
    f32 positionX, positionY, positionZ;
    u8 pad44[0x184];
    fldLightchResource *resource;
} fldLightchWork;
void fldLightch(UnkTask *task);
#endif
