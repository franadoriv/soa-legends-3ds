#ifndef GAME_FIELD_FLD_ITEM_PROXIMITY_H
#define GAME_FIELD_FLD_ITEM_PROXIMITY_H
#include "game/graphics/draw2d.h"
/* [V] Widths/offsets from 800EAAAC-800EB58C; field meanings are inferred [I]. */
typedef struct fldProximityVector { f32 x, y, z; } fldProximityVector;
typedef struct fldItemProximityParameters { u8 pad0[0x24]; u32 pickupFlagIndex, detectionRange; } fldItemProximityParameters;
typedef struct fldItemProximityResource {
    u8 pad0[0x10]; fldItemProximityParameters *parameters;
    u8 pad14[0xC]; void *textureList;
} fldItemProximityResource;
typedef struct fldProximityActorWork {
    u8 pad0[0x38]; fldProximityVector position;
    u8 pad44[0x184]; fldItemProximityResource *resource;
    u8 pad1CC[0x21]; u8 unk1ED;
    u8 pad1EE[0xE]; s16 spriteFrame, unk1FE, spriteFrameTimer, soundTimer, rumbleTimer, soundDelayJitter, rumbleStartTimer;
    u8 pad20A[0x32]; u32 soundHandle;
    u8 pad240[0xC]; f32 playerDistance, distanceStep;
} fldProximityActorWork;
typedef struct fldProximityBandValues { s16 values[5]; } fldProximityBandValues;
typedef struct fldProximityFrameDurations { s16 values[15]; } fldProximityFrameDurations;
typedef struct fldProximitySpriteTiles { spriteTile values[15]; } fldProximitySpriteTiles;
typedef struct fldProximityCueTables {
    fldProximityFrameDurations frameDurations; u8 pad1E[2];
    fldProximitySpriteTiles tiles;
    fldProximityBandValues rumbleDurations; u8 pad156[2];
    fldProximityBandValues rumblePeriods; u8 pad162[2];
    fldProximityBandValues rumbleStrengths;
} fldProximityCueTables;
typedef struct fldProximityDialogState { u8 pad0[0x15C8]; s32 dialogActive; } fldProximityDialogState;
typedef struct fldProximityInputState { u8 pad0[8]; u32 buttons; } fldProximityInputState;
void esahaiti(UnkTask *);
s32 fldUpdateItemProximityCue(fldProximityActorWork *, fldProximityActorWork *);
void advertise_exit(UnkTask *);
#endif
