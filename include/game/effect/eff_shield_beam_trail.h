#ifndef GAME_EFFECT_EFF_SHIELD_BEAM_TRAIL_H
#define GAME_EFFECT_EFF_SHIELD_BEAM_TRAIL_H

#include "game/effect/eff_screen_sprite_shield.h"

void effShieldUpdateActiveTask(UnkTask *, BWork *);
void effSilverShild(UnkTask *);
void effDrawFadedTrail(BWork *);
void effUpdateFadedTrail(BWork *);
void eff_polyBoard2(UnkTask *);
void effDrawBeam(BWork *);
void effUpdateBeamPath(BWork *);
void effRebuildBeamNodes(BWork *);
void eff_Grum(UnkTask *);
void effDrawTrailStrip(BWork *);
void effUpdateTrailStrip(BWork *);
void eff_polyBoard(UnkTask *);

#endif
