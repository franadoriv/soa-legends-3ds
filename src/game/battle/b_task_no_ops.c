#include "game/battle/b_task_no_ops.h"

/* UNIT_STATUS: Matching */

/* [V] Each complete original callback only returns, without reading its
 * argument or changing any state. These empty bodies reproduce all three
 * reference functions; neither callback registry is owned by this unit. */
void bTaskNoOpSlot6(UnkTask *task)
{
}

void bTaskNoOpSlot0(UnkTask *task)
{
}

void bTaskNoOpLast(UnkTask *task)
{
}
