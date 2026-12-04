#ifndef GAME_BATTLE_B_COMMAND_MENU_LIFECYCLE_H
#define GAME_BATTLE_B_COMMAND_MENU_LIFECYCLE_H

#include "game/task.h"

/* [V] Task byte access and callback ABI checked against GEAE8P
 * bRequestCloseCommandMenuTask-bCreateCommandMenu. [I] Original parameter names are unknown. */
void bRequestCloseCommandMenuTask(UnkTask *task);
void bRequestCloseAllCommandMenus(void);
void bCreateCommandMenu(void);

#endif
