#ifndef GAME_FIELD_FLD_RAIN_H
#define GAME_FIELD_FLD_RAIN_H

#include "types.h"
#include "game/task.h"

/* [V] Field widths and offsets from fldRain. Names are inferred [I]. */
typedef struct fldRainOptions {
    u32 optionCount;
    f32 centerX, centerZ, halfExtent, maximumHeight, minimumHeight, lightningProbability;
    u32 shadeAlphaMaximum, flashAlphaMaximum, alphaStep;
} fldRainOptions;
typedef struct fldRainRecordView {
    u8 unknown0[0x10];
    fldRainOptions *options;
} fldRainRecordView;
typedef struct fldRainWork {
    u8 unknown0[0x1C8];
    fldRainRecordView *record;
    u8 unknown1CC[0x40];
    s32 lightningPhase;
    s32 flashActive;
    u32 overlayAlpha;
} fldRainWork;
typedef struct fldRainPlayerView {
    u8 unknown0[0x38];
    f32 x, y, z;
} fldRainPlayerView;
typedef struct fldRainVertex { f32 x, y, z; u32 color; } fldRainVertex;

#ifdef __MWERKS__
typedef char fldRainOptionsSize[sizeof(fldRainOptions) == 0x28 ? 1 : -1];
typedef char fldRainWorkSize[sizeof(fldRainWork) == 0x218 ? 1 : -1];
typedef char fldRainVertexSize[sizeof(fldRainVertex) == 0x10 ? 1 : -1];
#endif

void *mldRequestPlayerGroupLoad(void);
void fldRain(UnkTask *task);

#endif
