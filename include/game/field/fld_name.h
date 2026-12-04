#ifndef GAME_FIELD_FLD_NAME_H
#define GAME_FIELD_FLD_NAME_H
#include "game/task.h"
/* [V] Offsets/access widths from 800E126C-800E1A24. Names are descriptive [I]. */
typedef struct fldNameVector { f32 x, y, z; } fldNameVector;
typedef struct fldNameCamera { fldNameVector position, forward; } fldNameCamera;
typedef struct fldNameEntry {
    u32 unk0; const char *text; s32 actorId; u32 labelFlagIndex; f32 activationRadius;
} fldNameEntry;
typedef struct fldNameLabelDisplayState {
    u8 visibilityMode, pad1[7]; s8 fadeDirection; u8 pad9[3];
    f32 screenX, screenY, unk14;
} fldNameLabelDisplayState;
typedef struct fldNamePanel { u8 pad0[0x14]; f32 x, y; } fldNamePanel;
typedef struct fldNameInput { u8 pad0[8]; u32 buttons; } fldNameInput;
typedef struct fldNameActorWork {
    u8 pad0[0x38]; fldNameVector position;
    u8 pad44[0x136]; u16 actorId;
    u8 pad17C[0xDC]; f32 labelAlpha;
} fldNameActorWork;
s32 fldNameUpdateInteraction(fldNameActorWork *);
void fldNameDrawLabel(fldNameLabelDisplayState *, fldNameActorWork *);
void fldNameUpdateLabelPositionAndFade(fldNameLabelDisplayState *, fldNameActorWork *);
s32 cameraIsActorWithinViewAngles(fldNameCamera *, fldNameActorWork *);
#endif
