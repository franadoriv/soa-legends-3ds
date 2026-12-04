#ifndef GAME_FIELD_FLD_FISH_H
#define GAME_FIELD_FLD_FISH_H

#include "types.h"
#include "game/task.h"
#include "game/field/fld_utilities.h"
#include "game/field/fld_screen_transition.h"

typedef fldVector3 fldFishVector3;
typedef fldIntVector3 fldFishGridCell;
typedef struct fldFishAngles { u32 x, y, z; } fldFishAngles;
typedef struct fldFishDisplay fldFishDisplay;
typedef struct fldFishModelSource fldFishModelSource;
typedef struct fldFishAnimation { u32 kind, frameCount; } fldFishAnimation;
typedef struct fldFishAnimationList {
    s32 count;
    fldFishAnimation *entries[4];
} fldFishAnimationList;
typedef struct fldFishTextureBinding { u8 pad00[0xC]; s32 *textureId; } fldFishTextureBinding;
typedef struct fldFishTextureEntries {
    u8 pad00[8];
    fldFishTextureBinding *normalTexture;
    u8 pad0C[8];
    fldFishTextureBinding *specialTexture;
} fldFishTextureEntries;
typedef struct fldFishTextureList { fldFishTextureEntries *entries; u32 count; } fldFishTextureList;
typedef struct fldFishGroupSettings {
    u32 version;
    s32 count, pickupRadius;
    u32 normalWord;
    u32 normalCount;
    s32 wanderExtent, height, width;
    u32 specialWord;
    s32 specialCount;
    u32 fleeDelayFrames;
    s32 randomRange, normalItemId, specialItemId;
} fldFishGroupSettings;
typedef struct fldFishGroupDescriptor {
    u8 pad00[0x10];
    fldFishGroupSettings *settings;
    void *models;
    u8 pad18[4];
    fldFishAnimationList *animations;
    fldFishTextureList *textureList;
} fldFishGroupDescriptor;
typedef struct fldFishGroupActor {
    u8 pad00[8];
    u32 drawMode;
    f32 nearPlane, farPlane;
    u8 pad14[0x18];
    u32 projection;
    u8 pad30[8];
    fldFishVector3 position;
    fldFishAngles rotation;
    u8 pad50[0x94];
    fldFishModelSource *model;
    u8 padE8[4];
    fldFishAnimation *animation;
    u8 padF0[0x10];
    fldFishTextureList *textureList;
    fldFishVector3 basePosition;
    u8 pad110[0x5A];
    u8 sectorX, sectorZ;
    u8 pad16C[0x5C];
    fldFishGroupDescriptor *descriptor;
    u8 pad1CC[0x20];
    s8 texturesLoaded;
    u8 pad1ED[0x1F];
    s32 fadeFrames;
    u32 fleeSignal;
    u8 pad214[0x38];
    f32 offsetX, offsetZ, velocityX, velocityZ;
    u8 pad25C[4];
    s32 *abortFlag;
} fldFishGroupActor;
typedef struct fldFishWork {
    UnkTask *groupTask;
    fldFishDisplay *display;
    fldFishTextureList *textureList;
    fldFishAnimation *animation;
    fldFishAnimation *extraAnimation;
    fldFishVector3 *groupPosition;
    fldFishVector3 positionOffset, velocity;
    f32 wanderExtent;
    fldFishAngles *groupRotation;
    fldFishAngles rotation;
    fldFishVector3 scale;
    f32 animationFrame, animationFrameStep, pickupRadius, wanderSpeedRange;
    s32 popupTextureId;
    u32 count, remainingFrames, fleeDelayFrames, word;
    s32 movementMode, itemId;
    u32 itemReceived;
    s32 *fadeFrames;
    u32 *fleeSignal;
} fldFishWork;

#ifdef __MWERKS__
typedef char fldFishGroupActorSize[sizeof(fldFishGroupActor) == 0x264 ? 1 : -1];
typedef char fldFishWorkSize[sizeof(fldFishWork) == 0x88 ? 1 : -1];
typedef char fldFishGroupSettingsSize[sizeof(fldFishGroupSettings) == 0x38 ? 1 : -1];
#endif

void fldFish2(UnkTask *task);
void fldFish1(UnkTask *task);
void fldFishUpdateChild(UnkTask *task);
void fldDrawFishPickupPopup(u32 textureId, u32 alpha, s32 pickupCount, u32 shadowAlpha,
    f32 screenY, f32 labelScale, f32 digitScale);

#endif
