/* UNIT_STATUS: Matching */
#include "game/battle/b_actor_node_selection.h"

extern void nodeCopyFlagsBySelection(bActorModelNode *, bActorModelNode *, s16, s16);

void bActorApplyModelNodeSelection(UnkTask *task, s16 selectedNodeIndex)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    nodeCopyFlagsBySelection(work->resource->modelNodes, actor->modelNodes, work->nodeCount, selectedNodeIndex);
    if (selectedNodeIndex == -1) actor->actionFlags &= ~0x02000000;
    else actor->actionFlags |= 0x02000000;
}
