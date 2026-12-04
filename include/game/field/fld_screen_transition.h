#ifndef GAME_FIELD_FLD_SCREEN_TRANSITION_H
#define GAME_FIELD_FLD_SCREEN_TRANSITION_H

#include "types.h"

/* [V] The render-state layout is written by drawStateInit and copied as
 * ten words by drawStatePush. Original type and field names are unknown [I]. */
typedef struct drawStateParams {
    u32 flags;
    s32 attributeAndMask;
    u32 attributeOrMask;
    f32 materialAlpha, materialRed, materialGreen, materialBlue;
    s32 sourceBlend, destinationBlend;
    u32 fogEnabled;
} drawStateParams;

/* [V] fn_8028BB90 initializes all 0x20 bytes with these access widths. */
typedef struct fldTransitionCamera {
    f32 position[3];
    f32 directionOrTarget[3];
    s16 roll, fieldOfView;
    s32 mode;
} fldTransitionCamera;

/* [V] fldUpdateScreenTransition reads the float at 0x18 of this 0x30-byte global. */
typedef struct njScreenProjectionParams {
    f32 unk0[6];
    f32 projectionDistance;
    f32 unk1C[5];
} njScreenProjectionParams;

typedef struct fldTransitionObject fldTransitionObject;
typedef struct fldTransitionTextureEntry fldTransitionTextureEntry;
typedef struct fldTransitionTextureList {
    fldTransitionTextureEntry *entries;
    u32 count;
} fldTransitionTextureList;

#ifdef __MWERKS__
typedef char drawStateParamsSize[sizeof(drawStateParams) == 0x28 ? 1 : -1];
typedef char fldTransitionCameraSize[sizeof(fldTransitionCamera) == 0x20 ? 1 : -1];
typedef char njScreenProjectionParamsSize[sizeof(njScreenProjectionParams) == 0x30 ? 1 : -1];
#endif

s32 fldUpdateScreenTransition(s32 effectSelection);
s32 fldUpdateScreenTransitionWithoutFog(s32 effectSelection);
void fldInitScreenTransitionDrawState(void);

#endif
