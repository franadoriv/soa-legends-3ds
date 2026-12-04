#ifndef GAME_SHIP_BATTLE_SB_POINTS_H
#define GAME_SHIP_BATTLE_SB_POINTS_H

#include "game/effect/actor_burst_and_ship_projectiles.h"

/* [V] Widths, bank strides and copied extents checked in 80153DA8-80154B04.
 * [I] Original declarations and unnamed field meanings remain unknown. */
typedef struct sbPointActorWork sbPointActorWork;
typedef struct sbPointParameters { s32 count; u32 values[20]; } sbPointParameters;
typedef struct sbPointResource {
    u8 unk0[0x10]; sbPointParameters *parameters; u8 unk14[0x30];
    effBurstVec3 position,rotationDegrees;
} sbPointResource;
typedef struct sbPointMatrix { f32 elements[16]; } sbPointMatrix;
typedef struct sbPointState {
    s32 registered,kind,index; f32 width,height; s32 side; sbPointActorWork *leaderWork;
    sbPointMatrix *modelMatrix,*worldMatrix; s32 useWorldMatrix;
} sbPointState;
struct sbPointActorWork {
    u8 unk0[0x17A]; u16 id; u8 unk17C[0x4C]; sbPointResource *definition;
    u8 unk1CC[0x1C]; UnkTask *leaderTask; s8 targetSelected; u8 unk1ED[0x4F];
    sbPointState *pointState;
};
typedef struct sbPointSlot {
    s32 kind,index; f32 width,height; sbPointActorWork *work; s32 targetSelected;
} sbPointSlot;
typedef struct sbShipPointState {
    u32 taskHandle; sbPointActorWork *shipWork; u8 unk8[0xC];
    sbPointMatrix *modelMatrix,*worldMatrix; u8 unk1C[0x80];
    sbPointSlot unk9C,unkB4[8],hitPoints[8],hitPointPool[32],unk534[8];
    effBurstVec3 hitCenter; s32 hitGeometryValid;
} sbShipPointState;
typedef struct sbTargetPointSelection { u32 unk0; u8 targetPointIndices[1]; } sbTargetPointSelection;

#ifdef __MWERKS__
typedef char sbPointParametersSize[sizeof(sbPointParameters)==0x54 ? 1 : -1];
typedef char sbPointResourceSize[sizeof(sbPointResource)==0x5C ? 1 : -1];
typedef char sbPointStateSize[sizeof(sbPointState)==0x28 ? 1 : -1];
typedef char sbPointActorWorkSize[sizeof(sbPointActorWork)==0x240 ? 1 : -1];
typedef char sbPointSlotSize[sizeof(sbPointSlot)==0x18 ? 1 : -1];
typedef char sbShipPointStateSize[sizeof(sbShipPointState)==0x604 ? 1 : -1];
#endif

u8 sbGetTargetHitPoint(s32);
void sbSetTargetHitPoint(s32,u8),sb_point(UnkTask *);
void sbRegisterShipPoint(s32,s32,s32,sbPointActorWork *,f32,f32);
void sbUpdateShipHitCenter(s32);
s32 sbFindHitPointFarthestFromHeading(s32,s32);
void sbClearHitPointTargets(void),sbSelectHitPoint(s32,s32),sbGetShipHitBounds(s32,sbTamaHitBounds *);

#endif
