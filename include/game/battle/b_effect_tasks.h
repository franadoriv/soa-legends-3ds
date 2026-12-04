#ifndef GAME_BATTLE_B_EFFECT_TASKS_H
#define GAME_BATTLE_B_EFFECT_TASKS_H

#include "game/task.h"

/* [V] Callback arguments and access widths checked against 80055558-800583D4.
 * [I] Work/actor/command layouts remain partial; the source uses byte offsets. */
void bEffectRangeFadeTask(UnkTask *);
void bEffectSoundSequenceTask(UnkTask *);
void bEffectNoOpTask(UnkTask *);
void bEffectFreeAuxWorkTask(UnkTask *);
void bEffectParticleFieldTask(UnkTask *);
void bEffectExpandingWedgeHitTask(UnkTask *);
void bEffectScreenCaptureTask(UnkTask *);
s32 bEffectStepFadeIn(f32 *, s16);
void bEffectInitFadeIn(f32 *, s16);
s32 bEffectStepFadeOut(f32 *, s16);
void bEffectDriftingSpriteParticleTask(UnkTask *);
void bEffectStatusPanelControlTask(UnkTask *);
void bEffectTargetMatrixBindTask(UnkTask *);
void bEffectTargetScaleBounceTask(UnkTask *);
void bEffectStaggeredAreaMotionTask(UnkTask *);

#endif
