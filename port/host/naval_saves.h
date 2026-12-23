/* The player's saved games as "Naval Battles" shows them (docs/naval-battles.md): whose each is, where it was left and
 * which ships its captain has met. The memory card is only read. */
#ifndef NAVAL_SAVES_H
#define NAVAL_SAVES_H

#include <stdint.h>

#include "naval_gear.h"

#define NAVAL_SAVES 7 /* the most the game keeps on a card */

typedef struct NavalSave {
    int slot;         /* the file's number: SA_LEGENDS.000 is 0 */
    char captain[16]; /* one byte a letter, as the text of the language it was saved in, accents too */
    char place[32];   /* the same; empty when the file does not say */
    int level;
    int hours, minutes; /* as the game's own list shows them: 9999:59 at most */
    uint32_t ships;     /* bit i: the ship naval_classes[i] has been met */
    NavalKnown pieces;  /* what the captain has had for a ship, has learned or has been joined by */
} NavalSave;

/* The sound saved games of the card, the newest first; those without a date last, by their number. Gives how many it
 * wrote, `most` at most; 0 without a card. On the game's thread: the card's image is the one the game writes to. */
int naval_saves_read(NavalSave *out, int most);

#define NAVAL_FLAG_BYTES 0xD58     /* the story's flags as a save holds them: big-endian words */
#define NAVAL_VARIABLE_BYTES 0x120 /* the story's byte variables */

/* The ships met by a captain whose story stands there. */
uint32_t naval_ships_from_flags(const uint8_t *flags, const uint8_t *variables);

#define NAVAL_STATE_BYTES 0x16A0 /* the game's state as a save holds it, big-endian */

/* The pieces known to a captain whose game stands there. */
void naval_pieces_from_state(const uint8_t *state, const uint8_t *flags, NavalKnown *known);

#endif
