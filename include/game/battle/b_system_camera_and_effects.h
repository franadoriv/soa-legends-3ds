#ifndef GAME_BATTLE_B_SYSTEM_CAMERA_AND_EFFECTS_H
#define GAME_BATTLE_B_SYSTEM_CAMERA_AND_EFFECTS_H

#include "game/task.h"

/* [V] Callback arguments and accesses were checked against the GEAE8P unit.
 * [I] The helpers' work layouts and original semantic names remain unknown. */
void bCameraSystemTask(UnkTask *);
void bCameraSelectClearPairArc(void *);
void bCameraInitShotFraming(void *);
f32 bCameraGetHighestActorPoint(UnkTask *, s8 *, void *);
f32 bCameraGetWidestActorPairEndpoints(UnkTask *, s8 *, void *, void *);
void bCameraUpdateGroupOrbitShot(void *);
void bCameraUpdateActorTransitionShot(void *);
void bCameraUpdateClearPairArcShot(void *);
void bCameraUpdateElevatedPairShot(void *);
void bCameraUpdatePairArcShot(void *);
void bCameraUpdateTargetPanShot(void *);
void bCameraUpdateOffsetActorShot(void *);
void bCameraUpdateContinuousActorOrbitShot(void *);
void bCameraStartActionShot(s32, s32);
f32 bCameraCalcHighActorVerticalOffset(void *);
void bEffectRangeHitTask(UnkTask *);
void bEffectActorShadowTask(UnkTask *);
void bEffectTimedTargetActionSubtypeTask(UnkTask *);
void bEffectTimedTargetActionTask(UnkTask *);
void bEffectActorFadeOutTask(UnkTask *);
void bCameraGetActorRadialView(void *, void *, UnkTask *, f32);
BOOL bEffectEnsureScreenCapture(void);
void bEffectTemporaryActorOffsetTask(UnkTask *);

#endif
