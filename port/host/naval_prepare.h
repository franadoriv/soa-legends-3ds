/* "Prepare the ship" (docs/naval-battles.md, "Preparing the ship"): the dock's screen where a captain puts on a ship what
 * it bears, and what each captain's ships carried last time, kept in a small file beside the memory card. */
#ifndef NAVAL_PREPARE_H
#define NAVAL_PREPARE_H

#include "naval_gear.h"
#include "naval_ui.h"

/* What this ship was last prepared with, else the harbour's steady fit; without the pieces this captain does not know. */
void naval_prepared(int ship, const NavalKnown *known, NavalFit *fit);
const char *naval_prepared_name(int ship); /* "Steady", "Guns", "Magic" or "Mine" */

void naval_prepare_open(int ship, const NavalKnown *known);
int naval_prepare_step(const NavalInput *in); /* 1: done, naval_prepared gives the new fit */
int naval_prepare_changed(void); /* since this was last asked: the pictures are to be drawn again */
int naval_prepare_sound(void);
void naval_prepare_top(NavalCanvas *c);
void naval_prepare_bottom(NavalCanvas *c);

#endif
