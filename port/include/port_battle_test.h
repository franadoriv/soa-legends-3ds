/* Battles for tests, so that every fighter's moves can be seen without playing up to them (port/host/debug.c,
 * SOAL_BATTLE and SOAL_BATTLE_ORDERS). Read by the game's code too (under PORT_GUEST): plain types only. */
#ifndef PORT_BATTLE_TEST_H
#define PORT_BATTLE_TEST_H

int port_battle_enemy(void);          /* the one enemy to fight, instead of the formation's: its number; -1 none */
int port_battle_enemy_turn(int slot); /* at each of its turns: 0, 1, 2...; -1: the enemy decides, as in the game */
void port_battle_enemy_move(int slot, int move, int moves, int action); /* the log: its move of so many, the action */
int port_battle_orders_on(void);      /* a list of orders: the enemies then lose 1 at a blow, and last */
/* At the start of a round, for each of the party's slots: 1 when it has an order, then what it is. */
enum { PORT_ORDER_KIND, PORT_ORDER_ACTION, PORT_ORDER_TARGET };
int port_battle_order(int slot);
int port_battle_order_part(int which);

#endif
