/* What a captain puts on a ship: naval_gear.h. The loads come from `tools/naval/rules_test --prices`: ships with fits made
 * by lot against each other, and what each piece brought the ones that had it. */
#include <string.h>

#include "naval_gear.h"

#define NO_THING {0, 0, 0, 0, 0, 0, 0, 0}
#define NO_OFFICER {0, 0, 0, 0, 0, 0}

const NavalPiece naval_pieces[NAVAL_PIECES] = {
    /* sort, load, common, step, small, great, kind, reach, element, accuracy, cost, power, help,
     * {piece, effect, state, turns, element, cost, uses, amount}, {who, guns, magic, sharp, cover, points} */
    /*   0 */ {NAVAL_NOTHING, 0, 1, 0, 0, 0, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, NO_THING, NO_OFFICER},
    /*   1 */ {NAVAL_GUN_PIECE, 0, 1, 1, 400, 405, NAVAL_CANNON, 0, NAVAL_PLAIN, 0, 0, 100, 0, NO_THING, NO_OFFICER},
    /*   2 */ {NAVAL_GUN_PIECE, 1, 1, 2, 401, 406, NAVAL_CANNON, 0, NAVAL_PLAIN, 3, 0, 108, 0, NO_THING, NO_OFFICER},
    /*   3 */ {NAVAL_GUN_PIECE, 1, 0, 3, 402, 407, NAVAL_CANNON, 0, NAVAL_PLAIN, 0, 1, 122, 0, NO_THING, NO_OFFICER},
    /*   4 */ {NAVAL_GUN_PIECE, 2, 0, 4, 403, 408, NAVAL_CANNON, 0, NAVAL_PLAIN, 5, 0, 118, 0, NO_THING, NO_OFFICER},
    /*   5 */ {NAVAL_GUN_PIECE, 3, 0, 5, 404, 409, NAVAL_CANNON, 0, NAVAL_PLAIN, 4, 2, 138, 0, NO_THING, NO_OFFICER},
    /*   6 */ {NAVAL_GUN_PIECE, 3, 0, 0, 432, 432, NAVAL_CANNON, 0, NAVAL_PLAIN, 10, 1, 128, 0, NO_THING, NO_OFFICER},
    /*   7 */ {NAVAL_GUN_PIECE, 3, 0, 0, -1, 435, NAVAL_CANNON, 0, NAVAL_RED, 10, 0, 104, 0, NO_THING, NO_OFFICER},
    /*   8 */ {NAVAL_GUN_PIECE, 3, 0, 0, -1, 438, NAVAL_CANNON, 0, NAVAL_PURPLE, -18, 0, 142, 0, NO_THING, NO_OFFICER},
    /*   9 */ {NAVAL_GUN_PIECE, 0, 1, 1, 410, 414, NAVAL_BATTERY, 1, NAVAL_PLAIN, 0, 0, 100, 0, NO_THING, NO_OFFICER},
    /*  10 */ {NAVAL_GUN_PIECE, 1, 1, 2, 411, 415, NAVAL_BATTERY, 2, NAVAL_PLAIN, 4, 0, 106, 0, NO_THING, NO_OFFICER},
    /*  11 */ {NAVAL_GUN_PIECE, 1, 0, 3, 412, 416, NAVAL_BATTERY, 1, NAVAL_PLAIN, 2, 1, 124, 0, NO_THING, NO_OFFICER},
    /*  12 */ {NAVAL_GUN_PIECE, 1, 0, 4, 413, 418, NAVAL_BATTERY, 3, NAVAL_PLAIN, 2, 0, 104, 0, NO_THING, NO_OFFICER},
    /*  13 */ {NAVAL_GUN_PIECE, 2, 0, 5, -1, 417, NAVAL_BATTERY, 2, NAVAL_PLAIN, 3, 1, 122, 0, NO_THING, NO_OFFICER},
    /*  14 */ {NAVAL_GUN_PIECE, 3, 0, 6, -1, 419, NAVAL_BATTERY, 2, NAVAL_PLAIN, 4, 1, 126, 0, NO_THING, NO_OFFICER},
    /*  15 */ {NAVAL_GUN_PIECE, 1, 0, 0, 439, 436, NAVAL_BATTERY, 2, NAVAL_BLUE, 14, 0, 104, 0, NO_THING, NO_OFFICER},
    /*  16 */ {NAVAL_GUN_PIECE, 4, 0, 0, 433, 433, NAVAL_BATTERY, 3, NAVAL_PLAIN, 8, 0, 112, 0, NO_THING, NO_OFFICER},
    /*  17 */ {NAVAL_GUN_PIECE, 0, 1, 1, 420, 424, NAVAL_TORPEDO, 2, NAVAL_PLAIN, 0, 0, 100, 0, NO_THING, NO_OFFICER},
    /*  18 */ {NAVAL_GUN_PIECE, 1, 1, 2, 421, 427, NAVAL_TORPEDO, 2, NAVAL_PLAIN, 12, 0, 98, 0, NO_THING, NO_OFFICER},
    /*  19 */ {NAVAL_GUN_PIECE, 1, 0, 3, 422, 426, NAVAL_TORPEDO, 2, NAVAL_PLAIN, -3, 0, 120, 0, NO_THING, NO_OFFICER},
    /*  20 */ {NAVAL_GUN_PIECE, 1, 0, 4, 423, 428, NAVAL_TORPEDO, 3, NAVAL_PLAIN, 4, 1, 118, 0, NO_THING, NO_OFFICER},
    /*  21 */ {NAVAL_GUN_PIECE, 2, 0, 5, -1, 425, NAVAL_TORPEDO, 3, NAVAL_PLAIN, -8, -1, 104, 0, NO_THING, NO_OFFICER},
    /*  22 */ {NAVAL_GUN_PIECE, 2, 0, 6, -1, 429, NAVAL_TORPEDO, 2, NAVAL_PLAIN, -5, 1, 128, 0, NO_THING, NO_OFFICER},
    /*  23 */ {NAVAL_GUN_PIECE, 1, 0, 0, -1, 437, NAVAL_TORPEDO, 3, NAVAL_YELLOW, -4, -3, 136, 0, NO_THING, NO_OFFICER},
    /*  24 */ {NAVAL_GUN_PIECE, 4, 0, 0, 434, 434, NAVAL_TORPEDO, 3, NAVAL_PLAIN, 8, -2, 122, 0, NO_THING, NO_OFFICER},
    /*  25 */ {NAVAL_FIGUREHEAD, 1, 1, 1, 440, 445, 0, 0, NAVAL_PLAIN, 0, 0, 14, 0, NO_THING, NO_OFFICER},
    /*  26 */ {NAVAL_FIGUREHEAD, 2, 1, 2, 441, 446, 0, 0, NAVAL_PLAIN, 0, 0, 26, 0, NO_THING, NO_OFFICER},
    /*  27 */ {NAVAL_FIGUREHEAD, 3, 0, 3, 442, 447, 0, 0, NAVAL_PLAIN, 0, 0, 38, 0, NO_THING, NO_OFFICER},
    /*  28 */ {NAVAL_FIGUREHEAD, 4, 0, 4, 443, 448, 0, 0, NAVAL_PLAIN, 0, 0, 50, 0, NO_THING, NO_OFFICER},
    /*  29 */ {NAVAL_FIGUREHEAD, 4, 0, 5, 444, 449, 0, 0, NAVAL_PLAIN, 0, 0, 64, 0, NO_THING, NO_OFFICER},
    /*  30 */ {NAVAL_ENGINE, 1, 1, 1, 450, 455, 0, 0, NAVAL_PLAIN, 0, 0, 3, 0, NO_THING, NO_OFFICER},
    /*  31 */ {NAVAL_ENGINE, 2, 1, 2, 451, 456, 0, 0, NAVAL_PLAIN, 0, 0, 6, 0, NO_THING, NO_OFFICER},
    /*  32 */ {NAVAL_ENGINE, 3, 0, 3, 452, 457, 0, 0, NAVAL_PLAIN, 0, 0, 8, 0, NO_THING, NO_OFFICER},
    /*  33 */ {NAVAL_ENGINE, 5, 0, 4, 453, 458, 0, 0, NAVAL_PLAIN, 0, 0, 11, 0, NO_THING, NO_OFFICER},
    /*  34 */ {NAVAL_ENGINE, 6, 0, 5, 454, 459, 0, 0, NAVAL_PLAIN, 0, 0, 14, 0, NO_THING, NO_OFFICER},
    /*  35 */ {NAVAL_DECK, 1, 1, 1, 460, 465, 0, 0, NAVAL_PLAIN, 0, 0, 7, 0, NO_THING, NO_OFFICER},
    /*  36 */ {NAVAL_DECK, 2, 1, 2, 461, 466, 0, 0, NAVAL_PLAIN, 0, 0, 13, 0, NO_THING, NO_OFFICER},
    /*  37 */ {NAVAL_DECK, 3, 0, 3, 462, 467, 0, 0, NAVAL_PLAIN, 0, 0, 20, 0, NO_THING, NO_OFFICER},
    /*  38 */ {NAVAL_DECK, 4, 0, 4, 463, 468, 0, 0, NAVAL_PLAIN, 0, 0, 26, 0, NO_THING, NO_OFFICER},
    /*  39 */ {NAVAL_DECK, 6, 0, 5, 464, 469, 0, 0, NAVAL_PLAIN, 0, 0, 33, 0, NO_THING, NO_OFFICER},
    /*  40 */ {NAVAL_ITEM, 1, 1, 1, 480, 480, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_PLAIN, 0, 3, 72}, NO_OFFICER},
    /*  41 */ {NAVAL_ITEM, 2, 1, 2, 481, 481, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_PLAIN, 0, 2, 96}, NO_OFFICER},
    /*  42 */ {NAVAL_ITEM, 4, 0, 3, 482, 482, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_PLAIN, 0, 2, 116}, NO_OFFICER},
    /*  43 */ {NAVAL_ITEM, 4, 0, 4, 483, 483, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_PLAIN, 0, 1, 155}, NO_OFFICER},
    /*  44 */ {NAVAL_ITEM, 2, 1, 0, 484, 484, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_RED, 0, 2, 116}, NO_OFFICER},
    /*  45 */ {NAVAL_ITEM, 2, 0, 0, 485, 485, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_PURPLE, 0, 2, 116}, NO_OFFICER},
    /*  46 */ {NAVAL_ITEM, 1, 0, 0, 486, 486, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_SILENCED, 2, NAVAL_PLAIN, 0, 2, 0}, NO_OFFICER},
    /*  47 */ {NAVAL_ITEM, 1, 0, 0, 487, 487, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_YELLOW, 0, 2, 116}, NO_OFFICER},
    /*  48 */ {NAVAL_ITEM, 3, 0, 0, 488, 488, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_WEAKENED, 2, NAVAL_PLAIN, 0, 1, 0}, NO_OFFICER},
    /*  49 */ {NAVAL_ITEM, 2, 0, 0, 489, 489, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_BLUE, 0, 2, 112}, NO_OFFICER},
    /*  50 */ {NAVAL_ITEM, 3, 1, 1, 490, 490, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_MEND, 0, 0, NAVAL_PLAIN, 0, 3, 7}, NO_OFFICER},
    /*  51 */ {NAVAL_ITEM, 5, 0, 2, 491, 491, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_MEND, 0, 0, NAVAL_PLAIN, 0, 2, 12}, NO_OFFICER},
    /*  52 */ {NAVAL_ITEM, 7, 0, 3, 493, 493, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_MEND, 0, 0, NAVAL_PLAIN, 0, 1, 26}, NO_OFFICER},
    /*  53 */ {NAVAL_ITEM, 1, 1, 1, 494, 494, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_GIVE_SPIRIT, 0, 0, NAVAL_PLAIN, 0, 2, 8}, NO_OFFICER},
    /*  54 */ {NAVAL_ITEM, 2, 0, 2, 495, 495, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_GIVE_SPIRIT, 0, 0, NAVAL_PLAIN, 0, 1, NAVAL_ALL}, NO_OFFICER},
    /*  55 */ {NAVAL_ITEM, 2, 1, 1, 497, 497, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_BOOSTED, 2, NAVAL_PLAIN, 0, 1, 0}, NO_OFFICER},
    /*  56 */ {NAVAL_ITEM, 4, 0, 2, 498, 498, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_BOOSTED, 4, NAVAL_PLAIN, 0, 1, 0}, NO_OFFICER},
    /*  57 */ {NAVAL_ITEM, 1, 1, 1, 499, 499, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_QUICK, 2, NAVAL_PLAIN, 0, 1, 0}, NO_OFFICER},
    /*  58 */ {NAVAL_ITEM, 1, 0, 2, 504, 504, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_QUICK, 4, NAVAL_PLAIN, 0, 1, 0}, NO_OFFICER},
    /*  59 */ {NAVAL_ITEM, 2, 0, 0, 500, 500, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_PRIMED, 1, NAVAL_PLAIN, 0, 1, 0}, NO_OFFICER},
    /*  60 */ {NAVAL_ITEM, 1, 0, 0, 501, 501, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_SHARP, 2, NAVAL_PLAIN, 0, 1, 0}, NO_OFFICER},
    /*  61 */ {NAVAL_ITEM, 1, 0, 0, 502, 502, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_THRIFTY, 2, NAVAL_PLAIN, 0, 1, 0}, NO_OFFICER},
    /*  62 */ {NAVAL_ITEM, 3, 0, 0, 503, 503, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_RECOVERS, 3, NAVAL_PLAIN, 0, 1, 0}, NO_OFFICER},
    /*  63 */ {NAVAL_ITEM, 2, 0, 0, 505, 505, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_SHELLED, 1, NAVAL_PLAIN, 0, 1, 0}, NO_OFFICER},
    /*  64 */ {NAVAL_ITEM, 1, 0, 0, 506, 506, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_WARDED, 2, NAVAL_PLAIN, 0, 1, 0}, NO_OFFICER},
    /*  65 */ {NAVAL_SPELL, 1, 1, 1, 0, 0, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_BOOSTED, 2, NAVAL_PLAIN, 4, 255, 0}, NO_OFFICER},
    /*  66 */ {NAVAL_SPELL, 1, 0, 2, 1, 1, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_BOOSTED, 4, NAVAL_PLAIN, 7, 255, 0}, NO_OFFICER},
    /*  67 */ {NAVAL_SPELL, 1, 1, 0, 2, 2, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_SILENCED, 3, NAVAL_PLAIN, 2, 255, 0}, NO_OFFICER},
    /*  68 */ {NAVAL_SPELL, 4, 0, 1, 4, 4, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_WEAKENED, 2, NAVAL_PLAIN, 3, 255, 0}, NO_OFFICER},
    /*  69 */ {NAVAL_SPELL, 5, 0, 2, 5, 5, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_WEAKENED, 4, NAVAL_PLAIN, 6, 255, 0}, NO_OFFICER},
    /*  70 */ {NAVAL_SPELL, 1, 1, 1, 6, 6, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_MEND, 0, 0, NAVAL_PLAIN, 2, 255, 5}, NO_OFFICER},
    /*  71 */ {NAVAL_SPELL, 2, 0, 2, 7, 7, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_MEND, 0, 0, NAVAL_PLAIN, 4, 255, 9}, NO_OFFICER},
    /*  72 */ {NAVAL_SPELL, 3, 0, 3, 9, 9, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_MEND, 0, 0, NAVAL_PLAIN, 6, 255, 12}, NO_OFFICER},
    /*  73 */ {NAVAL_SPELL, 1, 0, 0, 13, 13, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_QUICK, 3, NAVAL_PLAIN, 2, 255, 0}, NO_OFFICER},
    /*  74 */ {NAVAL_SPELL, 1, 0, 1, 20, 20, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_BLUE, 2, 255, 60}, NO_OFFICER},
    /*  75 */ {NAVAL_SPELL, 1, 0, 2, 21, 21, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_BLUE, 4, 255, 85}, NO_OFFICER},
    /*  76 */ {NAVAL_SPELL, 2, 0, 3, 31, 31, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_BLUE, 6, 255, 106}, NO_OFFICER},
    /*  77 */ {NAVAL_SPELL, 4, 0, 4, 22, 22, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_BLUE, 8, 255, 126}, NO_OFFICER},
    /*  78 */ {NAVAL_SPELL, 1, 1, 1, 23, 23, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_RED, 2, 255, 62}, NO_OFFICER},
    /*  79 */ {NAVAL_SPELL, 1, 1, 2, 24, 24, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_RED, 4, 255, 88}, NO_OFFICER},
    /*  80 */ {NAVAL_SPELL, 2, 0, 3, 25, 25, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_RED, 6, 255, 112}, NO_OFFICER},
    /*  81 */ {NAVAL_SPELL, 4, 0, 4, 30, 30, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_RED, 9, 255, 140}, NO_OFFICER},
    /*  82 */ {NAVAL_SPELL, 1, 1, 1, 26, 26, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_PURPLE, 1, 255, 46}, NO_OFFICER},
    /*  83 */ {NAVAL_SPELL, 1, 0, 2, 27, 27, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_PURPLE, 2, 255, 62}, NO_OFFICER},
    /*  84 */ {NAVAL_SPELL, 1, 0, 3, 28, 28, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_PURPLE, 3, 255, 78}, NO_OFFICER},
    /*  85 */ {NAVAL_SPELL, 1, 0, 4, 29, 29, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_PURPLE, 4, 255, 92}, NO_OFFICER},
    /*  86 */ {NAVAL_SPELL, 1, 0, 1, 32, 32, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_YELLOW, 2, 255, 62}, NO_OFFICER},
    /*  87 */ {NAVAL_SPELL, 1, 0, 2, 33, 33, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_YELLOW, 4, 255, 88}, NO_OFFICER},
    /*  88 */ {NAVAL_SPELL, 1, 0, 3, 34, 34, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_YELLOW, 6, 255, 110}, NO_OFFICER},
    /*  89 */ {NAVAL_SPELL, 3, 0, 4, 35, 35, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_HARM, 0, 0, NAVAL_YELLOW, 8, 255, 132}, NO_OFFICER},
    /*  90 */ {NAVAL_MATE, 1, 1, 0, 0, 0, 0, 0, NAVAL_PLAIN, 0, 0, 3, NAVAL_HELPS_QUICK, NO_THING, NO_OFFICER},
    /*  91 */ {NAVAL_MATE, 2, 1, 0, 1, 1, 0, 0, NAVAL_PLAIN, 0, 0, 6, NAVAL_HELPS_DODGE, NO_THING, NO_OFFICER},
    /*  92 */ {NAVAL_MATE, 2, 1, 0, 2, 2, 1, 0, NAVAL_PLAIN, 0, 0, 13, NAVAL_HELPS_DEFENCE, NO_THING, NO_OFFICER},
    /*  93 */ {NAVAL_MATE, 1, 0, 0, 3, 3, 1, 0, NAVAL_PLAIN, 0, 0, 16, NAVAL_HELPS_SHIELD, NO_THING, NO_OFFICER},
    /*  94 */ {NAVAL_MATE, 3, 0, 0, 4, 4, 2, 0, NAVAL_PLAIN, 0, 0, 16, NAVAL_HELPS_BATTERIES, NO_THING, NO_OFFICER},
    /*  95 */ {NAVAL_MATE, 2, 1, 0, 5, 5, 2, 0, NAVAL_PLAIN, 0, 0, 11, NAVAL_HELPS_CANNONS, NO_THING, NO_OFFICER},
    /*  96 */ {NAVAL_MATE, 2, 0, 0, 6, 6, 3, 0, NAVAL_PLAIN, 0, 0, 18, NAVAL_HELPS_TORPEDOES, NO_THING, NO_OFFICER},
    /*  97 */ {NAVAL_MATE, 1, 0, 0, 7, 7, 3, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_SHARP, 3, NAVAL_PLAIN, 3, 1, 0}, NO_OFFICER},
    /*  98 */ {NAVAL_MATE, 3, 0, 0, 8, 8, 4, 0, NAVAL_PLAIN, 0, 0, 1, NAVAL_HELPS_LOCKER, NO_THING, NO_OFFICER},
    /*  99 */ {NAVAL_MATE, 1, 0, 0, 9, 9, 4, 0, NAVAL_PLAIN, 0, 0, 10, NAVAL_HELPS_SHARP, NO_THING, NO_OFFICER},
    /* 100 */ {NAVAL_MATE, 3, 0, 0, 10, 10, 5, 0, NAVAL_PLAIN, 0, 0, 12, NAVAL_HELPS_GREAT, NO_THING, NO_OFFICER},
    /* 101 */ {NAVAL_MATE, 6, 0, 0, 11, 11, 5, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_MEND, 0, 0, NAVAL_PLAIN, 5, 1, 26}, NO_OFFICER},
    /* 102 */ {NAVAL_MATE, 1, 1, 0, 12, 12, 6, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_GIVE_MAGIC, 0, 0, NAVAL_PLAIN, 2, 1, 4}, NO_OFFICER},
    /* 103 */ {NAVAL_MATE, 1, 0, 0, 13, 13, 6, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_GIVE_SPIRIT, 0, 0, NAVAL_PLAIN, 6, 1, NAVAL_ALL}, NO_OFFICER},
    /* 104 */ {NAVAL_MATE, 2, 0, 0, 14, 14, 7, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_BOOSTED, 4, NAVAL_PLAIN, 6, 1, 0}, NO_OFFICER},
    /* 105 */ {NAVAL_MATE, 3, 0, 0, 15, 15, 7, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_PRIMED, 2, NAVAL_PLAIN, 6, 1, 0}, NO_OFFICER},
    /* 106 */ {NAVAL_MATE, 2, 0, 0, 16, 16, 8, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_RECOVERS, 3, NAVAL_PLAIN, 4, 1, 0}, NO_OFFICER},
    /* 107 */ {NAVAL_MATE, 2, 0, 0, 17, 17, 8, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_THRIFTY, 3, NAVAL_PLAIN, 4, 1, 0}, NO_OFFICER},
    /* 108 */ {NAVAL_MATE, 1, 1, 0, 18, 18, 9, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_QUICK, 4, NAVAL_PLAIN, 1, 1, 0}, NO_OFFICER},
    /* 109 */ {NAVAL_MATE, 1, 0, 0, 19, 19, 9, 0, NAVAL_PLAIN, 0, 0, 1, NAVAL_HELPS_FOCUS, NO_THING, NO_OFFICER},
    /* 110 */ {NAVAL_MATE, 1, 0, 0, 20, 20, 10, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_WARDED, 3, NAVAL_PLAIN, 5, 1, 0}, NO_OFFICER},
    /* 111 */ {NAVAL_MATE, 1, 0, 0, 21, 21, 10, 0, NAVAL_PLAIN, 0, 0, 0, 0, {0, NAVAL_SET_STATE, NAVAL_SHELLED, 1, NAVAL_PLAIN, 3, 1, 0}, NO_OFFICER},
    /* 112 */ {NAVAL_OFFICER_PIECE, 0, 1, 0, 0, 0, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, NO_THING, {0, 5, 4, 2, 3, 3}},
    /* 113 */ {NAVAL_OFFICER_PIECE, 0, 1, 0, 1, 1, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, NO_THING, {1, 2, 8, 7, 3, 4}},
    /* 114 */ {NAVAL_OFFICER_PIECE, 0, 1, 0, 2, 2, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, NO_THING, {2, 0, 12, 3, 2, 6}},
    /* 115 */ {NAVAL_OFFICER_PIECE, 0, 1, 0, 3, 3, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, NO_THING, {3, 9, 0, 0, 5, 2}},
    /* 116 */ {NAVAL_OFFICER_PIECE, 0, 0, 0, 4, 4, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, NO_THING, {4, 3, 9, 3, 2, 4}},
    /* 117 */ {NAVAL_OFFICER_PIECE, 0, 0, 0, 5, 5, 0, 0, NAVAL_PLAIN, 0, 0, 0, 0, NO_THING, {5, 6, 2, 5, 3, 3}},
};

int naval_place_sort(int place)
{
    if (place < 0 || place >= NAVAL_FIT_PLACES) return NAVAL_NOTHING;
    if (place < NAVAL_FIT_FIGUREHEAD) return NAVAL_GUN_PIECE;
    if (place < NAVAL_FIT_LOCKER) return NAVAL_FIGUREHEAD + place - NAVAL_FIT_FIGUREHEAD;
    return place < NAVAL_FIT_SPELLS ? NAVAL_ITEM : place < NAVAL_FIT_CREW ? NAVAL_SPELL : place < NAVAL_FIT_OFFICERS ? NAVAL_MATE : NAVAL_OFFICER_PIECE;
}

int naval_piece_number(const NavalPiece *piece, int ship) { return naval_classes[ship].great ? piece->great : piece->small; }

int naval_piece_goes(int ship, const NavalFit *fit, int place, int piece)
{
    const NavalPiece *p;
    int i, sort = naval_place_sort(place);

    if (sort == NAVAL_NOTHING || piece < 0 || piece >= NAVAL_PIECES) return 0;
    if (!piece) return sort != NAVAL_OFFICER_PIECE;
    p = &naval_pieces[piece];
    if (p->sort != sort || naval_piece_number(p, ship) < 0) return 0;
    if (sort == NAVAL_GUN_PIECE) return naval_classes[ship].gun[p->kind].power > 0; /* as many alike as one likes */
    if (sort == NAVAL_MATE && p->help == NAVAL_HELPS_GREAT && !naval_classes[ship].gun[NAVAL_GREAT].power) return 0;
    for (i = 0; fit && i < NAVAL_FIT_PLACES; i++) {
        const NavalPiece *other = &naval_pieces[fit->place[i] < NAVAL_PIECES ? fit->place[i] : 0];
        if (i == place || other->sort != sort) continue;
        if (fit->place[i] == piece || (sort == NAVAL_MATE && other->kind == p->kind)) return 0;
    }
    return 1;
}

int naval_fit_load(const NavalFit *fit)
{
    int i, load = 0;
    for (i = 0; i < NAVAL_FIT_PLACES; i++) load += fit->place[i] < NAVAL_PIECES ? naval_pieces[fit->place[i]].load : 0;
    return load;
}

int naval_fit_right(int ship, const NavalFit *fit)
{
    int i;
    if (ship < 0 || ship >= NAVAL_SHIPS || naval_fit_load(fit) > NAVAL_LOAD) return 0;
    for (i = 0; i < NAVAL_FIT_PLACES; i++)
        if (!naval_piece_goes(ship, fit, i, fit->place[i])) return 0;
    return 1;
}

void naval_fit_mend(int ship, NavalFit *fit)
{
    int i, k;

    for (i = 0; i < NAVAL_FIT_OFFICERS; i++)
        if (!naval_piece_goes(ship, fit, i, fit->place[i])) fit->place[i] = 0;
    for (i = NAVAL_FIT_OFFICERS; i < NAVAL_FIT_PLACES; i++) {
        if (naval_piece_goes(ship, fit, i, fit->place[i])) continue;
        for (k = 1; k < NAVAL_PIECES; k++) { /* the first officer who has no phase yet */
            if (!naval_piece_goes(ship, fit, i, k)) continue;
            fit->place[i] = (uint8_t)k;
            break;
        }
    }
    for (i = NAVAL_FIT_OFFICERS - 1; i >= 0 && naval_fit_load(fit) > NAVAL_LOAD; i--)
        if (naval_pieces[fit->place[i]].load) fit->place[i] = 0;
}

void naval_known_common(NavalKnown *known)
{
    int i;
    memset(known, 0, sizeof *known);
    for (i = 0; i < NAVAL_PIECES; i++)
        if (naval_pieces[i].common) known->bits[i / 8] |= (uint8_t)(1 << i % 8);
}

int naval_knows(const NavalKnown *known, int piece)
{
    return piece >= 0 && piece < NAVAL_PIECES && known->bits[piece / 8] >> piece % 8 & 1;
}

void naval_known_add(NavalKnown *known, int sort, int number)
{
    const NavalPiece *p;
    int piece, i;

    for (piece = 1; piece < NAVAL_PIECES; piece++) {
        p = &naval_pieces[piece];
        if (p->sort == sort && number >= 0 && (p->small == number || p->great == number)) break;
    }
    if (piece == NAVAL_PIECES) return;
    known->bits[piece / 8] |= (uint8_t)(1 << piece % 8);
    for (i = 1; i < NAVAL_PIECES; i++) {
        const NavalPiece *q = &naval_pieces[i];
        if (q->sort == sort && q->step && q->step < p->step && q->kind == p->kind && q->thing.effect == p->thing.effect &&
            q->thing.state == p->thing.state && q->thing.element == p->thing.element) known->bits[i / 8] |= (uint8_t)(1 << i % 8);
    }
}

static int percent(int value, int by) { return (value * by + 50) / 100; }

void naval_fit_ship(int ship, const NavalFit *fit, NavalShip *out)
{
    const NavalClass *class_;
    int help[NAVAL_HELPS_LOCKER + 1] = {0}, i;

    if (ship < 0 || ship >= NAVAL_SHIPS) ship = 0;
    class_ = &naval_classes[ship];
    memset(out, 0, sizeof *out);
    out->id = (int16_t)ship;
    out->hull = class_->hull, out->defence = class_->defence, out->dodge = class_->dodge, out->shield = class_->shield;
    out->spirit_most = class_->spirit_most, out->spirit_gain = class_->spirit_gain, out->magic = class_->magic;
    for (i = 0; i < NAVAL_ELEMENTS; i++) out->resist[i] = i >= NAVAL_RED && i <= NAVAL_YELLOW ? class_->resist[i - NAVAL_RED] : 100;
    for (i = 0; i < NAVAL_PLACES; i++) {
        const NavalPiece *mate = &naval_pieces[fit->place[NAVAL_FIT_CREW + i]];
        help[mate->help] += mate->power;
    }
    out->shield = (int16_t)(out->shield + naval_pieces[fit->place[NAVAL_FIT_FIGUREHEAD]].power + help[NAVAL_HELPS_SHIELD]);
    out->dodge = (int16_t)(out->dodge + naval_pieces[fit->place[NAVAL_FIT_ENGINE]].power + help[NAVAL_HELPS_DODGE]);
    out->defence = (int16_t)(out->defence + naval_pieces[fit->place[NAVAL_FIT_DECK]].power + help[NAVAL_HELPS_DEFENCE]);
    out->quick = (uint8_t)help[NAVAL_HELPS_QUICK], out->focus = (uint8_t)help[NAVAL_HELPS_FOCUS], out->sharp = (uint8_t)help[NAVAL_HELPS_SHARP];
    for (i = 0; i < NAVAL_WEAPONS; i++) {
        static const uint8_t helps[4] = {NAVAL_HELPS_CANNONS, NAVAL_HELPS_BATTERIES, NAVAL_NO_HELP, NAVAL_HELPS_GREAT};
        NavalWeapon *weapon = &out->weapon[i];
        const NavalPiece *piece = &naval_pieces[i < NAVAL_MOUNTS ? fit->place[NAVAL_FIT_GUNS + i] : 0];
        int kind = i < NAVAL_MOUNTS ? piece->kind : NAVAL_GREAT, power, accuracy, more = 100;
        const NavalGun *gun = &class_->gun[kind];
        weapon->kind = NAVAL_NO_WEAPON, weapon->element = NAVAL_PLAIN;
        if ((i < NAVAL_MOUNTS && piece->sort != NAVAL_GUN_PIECE) || !gun->power) continue;
        power = percent(gun->power, class_->handicap), accuracy = gun->accuracy;
        if (i < NAVAL_MOUNTS) {
            power = percent(power, piece->power), accuracy += piece->accuracy;
            weapon->reach = piece->reach, weapon->element = piece->element, weapon->piece = fit->place[NAVAL_FIT_GUNS + i];
        }
        if (helps[kind] != NAVAL_NO_HELP) more += help[helps[kind]];
        if (kind == NAVAL_TORPEDO) accuracy += help[NAVAL_HELPS_TORPEDOES];
        weapon->kind = (uint8_t)kind, weapon->slot = gun->slot;
        weapon->cost = (uint8_t)(gun->cost + piece->cost);
        weapon->accuracy = (uint8_t)(gun->accuracy == 255 ? 255 : accuracy > 120 ? 120 : accuracy);
        weapon->power = (int16_t)percent(power, more);
    }
    for (i = 0; i < NAVAL_THINGS; i++) {
        static const uint8_t from[3] = {NAVAL_FIT_LOCKER, NAVAL_FIT_SPELLS, NAVAL_FIT_CREW};
        int number = fit->place[from[i / NAVAL_PLACES] + i % NAVAL_PLACES];
        out->thing[i] = naval_pieces[number].thing;
        out->thing[i].piece = (uint8_t)number;
        if (number && i < NAVAL_SPELL_BOOK) out->thing[i].uses = (uint8_t)(out->thing[i].uses + help[NAVAL_HELPS_LOCKER]);
    }
    for (i = 0; i < NAVAL_PHASES; i++) out->officer[i] = naval_pieces[fit->place[NAVAL_FIT_OFFICERS + i]].officer;
}

void naval_harbour_fit(int ship, int style, NavalFit *fit)
{
    /* the guns by kind, the first and the second of it; then the places after them */
    static const struct { uint8_t gun[3][2], rest[NAVAL_FIT_PLACES - NAVAL_MOUNTS]; } fits[NAVAL_FITS] = {
        {{{2, 1}, {10, 9}, {17, 18}},
         {25, 31, 35, 50, 41, 53, 0, 78, 65, 70, 0, 95, 92, 90, 0, 112, 113, 114, 115}},
        {{{2, 2}, {10, 10}, {18, 18}},
         {25, 31, 36, 50, 41, 0, 0, 0, 0, 0, 0, 95, 92, 91, 0, 115, 112, 113, 114}},
        {{{1, 1}, {9, 9}, {17, 17}},
         {26, 31, 36, 50, 44, 53, 0, 79, 78, 70, 65, 102, 92, 90, 0, 114, 113, 112, 115}}
    };
    static const uint8_t mixes[8][NAVAL_MOUNTS] = { /* the four guns' kinds, by which of battery, torpedo the class has */
        {0, 0, 0, 0}, {0, 0, 1, 1}, {0, 0, 2, 2}, {0, 0, 1, 2}
    };
    const NavalClass *class_ = &naval_classes[ship];
    int mix = (class_->gun[NAVAL_BATTERY].power > 0) + 2 * (class_->gun[NAVAL_TORPEDO].power > 0), used[3] = {0}, i;

    if (style < 0 || style >= NAVAL_FITS) style = 0;
    for (i = 0; i < NAVAL_MOUNTS; i++) {
        int kind = mixes[mix][i];
        fit->place[i] = fits[style].gun[kind][used[kind]++ & 1];
    }
    memcpy(fit->place + NAVAL_MOUNTS, fits[style].rest, sizeof fits[style].rest);
}
