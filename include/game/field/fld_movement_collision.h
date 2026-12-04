#ifndef GAME_FIELD_FLD_MOVEMENT_COLLISION_H
#define GAME_FIELD_FLD_MOVEMENT_COLLISION_H

#include "types.h"

/* [V] Field accesses and copy extents checked in 80114138-8011605C.
 * [I] Original declarations and unused fields remain unknown. */
typedef struct fldMoveVector { f32 x,y,z; } fldMoveVector;
typedef struct fldMoveAngles { s32 x,y,z; } fldMoveAngles;
typedef struct fldMoveCollisionPrefix {
    fldMoveVector unk0,unkC; fldMoveVector *unk18; void *unk1C; fldMoveAngles *unk20;
} fldMoveCollisionPrefix;
typedef struct fldMoveCollisionView {
    fldMoveCollisionPrefix prefix;
    u16 surfaceFlags,unk26;
    union { u32 word; struct { u16 slotId,objectId; } halves; } objectKey;
    s16 slotIndex,objectIndex; u16 options,polygonIndex;
} fldMoveCollisionView;
typedef struct fldMoveActor {
    u8 unk0[0x38]; fldMoveVector position; fldMoveAngles angles;
    u8 unk50[0x7C]; fldMoveVector backward,up;
    u8 unkE4[0xD4]; fldMoveCollisionView *groundContact,*bodyCollider;
} fldMoveActor;
typedef s32 (*fldMoveSurfaceFilter)(s32,fldMoveVector *,fldMoveCollisionView *,f32);

#ifdef __MWERKS__
typedef char fldMoveCollisionPrefixSize[sizeof(fldMoveCollisionPrefix)==0x24 ? 1 : -1];
typedef char fldMoveCollisionViewSize[sizeof(fldMoveCollisionView)==0x34 ? 1 : -1];
typedef char fldMoveActorSize[sizeof(fldMoveActor)==0x1C0 ? 1 : -1];
#endif

s32 fldMoveResolveSurfaceObstructions(fldMoveActor *,s32,fldMoveAngles *);
s32 fldMoveAlignToSurface(fldMoveActor *,s32,fldMoveAngles *);
s32 fldMoveAlongSurface(fldMoveActor *,s32,f32),fldShipIsPositionValid(fldMoveActor *);
s32 fldShipIsBlockingSurfaceHit(s32,fldMoveVector *,fldMoveCollisionView *,f32);
s32 fldShipIsPassableSurfaceHit(s32,fldMoveVector *,fldMoveCollisionView *,f32);
s32 fldMoveIsSurfacePointRejected(s32,fldMoveVector *,fldMoveCollisionView *,f32);
s32 fldMoveFindFilteredSurfaceEdge(fldMoveVector *,fldMoveVector *,fldMoveVector *,fldMoveCollisionView *,fldMoveSurfaceFilter,fldMoveSurfaceFilter);
s32 fldShipFindBlockingSurfaceEdge(fldMoveVector *,fldMoveVector *,fldMoveVector *,fldMoveCollisionView *);
s32 fldShipFindPassableSurfaceEdge(fldMoveVector *,fldMoveVector *,fldMoveVector *,fldMoveCollisionView *);
s32 fldShipResolveAxisObstructions(fldMoveVector *,fldMoveActor *);
s32 fldShipFindAlternateDestination(fldMoveVector *,fldMoveVector *,fldMoveVector *,fldMoveCollisionView *);
s32 fldMoveClampPointToGroundObjects(fldMoveVector *,u16 *,fldMoveCollisionView *);
s32 fldShipConstrainDestinationToSurface(fldMoveVector *,fldMoveVector *,fldMoveCollisionView *);
s32 fldShipResolveDestination(fldMoveActor *,fldMoveVector *,fldMoveVector *);
void fldPlayerSetFirstPersonToggleLock(s32);
f32 fldPlayerGetEyeHeight(void);

#endif
