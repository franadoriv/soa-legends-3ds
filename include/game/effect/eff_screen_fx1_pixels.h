#ifndef GAME_EFFECT_EFF_SCREEN_FX1_PIXELS_H
#define GAME_EFFECT_EFF_SCREEN_FX1_PIXELS_H

#include "game/effect/eff_light_locus_screen_fx1.h"

/* [V] Only r3 and r6 are read. The grayscale sample is the fourth argument;
 * effScreenFx1DrawFilter supplies only the first argument. */
void effScreenFx1UpdatePixels(effScreenFx1State *);

#endif
