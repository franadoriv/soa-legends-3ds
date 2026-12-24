/* The cheats of the menu opened by L, R and START (tools/3ds/README.md, "The cheats"). Read by the game's code too
 * (under PORT_GUEST): plain types only. port/host/cheats.c keeps them, port/guest/game/cheats.c gives the gifts. */
#ifndef PORT_CHEATS_H
#define PORT_CHEATS_H

/* What stays on until it is turned off. */
enum {
    PORT_CHEAT_HEALTH, /* the party and its ship lose no health */
    PORT_CHEAT_MAGIC,  /* spells take no magic points */
    PORT_CHEAT_SPIRIT, /* the spirit is full at the start of every turn */
    PORT_CHEAT_DAMAGE, /* each blow that lands does 9999, a ship's 9990 */
    PORT_CHEATS
};

/* What is given at once, and stays in the save. */
enum {
    PORT_GIFT_HEAL,    /* health and magic points of the party, the ship's hull */
    PORT_GIFT_GOLD,    /* PORT_GIFT_GOLD_STEP more */
    PORT_GIFT_LEVEL,   /* a level more for each of the party */
    PORT_GIFT_SPELLS,  /* the six moons' ranks full for each of the party: all the spells */
    PORT_GIFT_BERRIES, /* 99 Moonberries, which the special moves are learned with */
    PORT_GIFT_ITEMS,   /* 99 of each thing that is used up, the ship's included */
    PORT_GIFT_GEAR,    /* one of each weapon, armour and accessory not owned, the ship's included */
    PORT_GIFT_RANK,    /* the captain's rating at its highest */
    PORT_GIFTS
};
enum { PORT_GIFT_GOLD_STEP = 100000 };

/* On now, for the game's code: never in a naval match. */
int port_cheat(int which);
int port_cheat_rewards(void); /* a battle's experience, magic experience and gold: this many times (1, 2, 5 or 10) */

/* As the menu shows and sets them. */
int port_cheat_chosen(int which);
int port_cheat_rewards_chosen(void);
int port_cheats_count(void); /* how many are on, the rewards' included */
void port_cheat_choose(int which, int on);
void port_cheat_choose_rewards(int step); /* the next of its values, or the one before; it goes round */
const char *port_cheats_kept(void);       /* SOAL_CHEATS' value for them */

/* Gifts: only in the field or in flight, with none of the game's menus or shops open. port_gift gives one and logs it;
 * port_gift_shown is what the menu shows beside it (the gold, the lowest level of the party, the Moonberries), -1 none. */
int port_gifts_ready(void);
int port_gift(int gift);
int port_gift_shown(int gift);
const char *port_gift_rank(void); /* the captain's title, in the game's own letters */
void port_cheats_frame(void);     /* SOAL_GIFTS, a testing aid */

/* port/guest/game/cheats.c */
int portGiftsReady(void);
void portGift(int gift);
int portGiftShown(int gift);
const char *portGiftRank(void);

#endif
