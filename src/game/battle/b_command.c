#include "game/battle/b_command.h"
#include "game/memory.h"
#include "game/battle/b_effect_commands.h"
#include "game/battle/b_std_category5_commands.h"
#include "game/battle/b_action_match.h"

extern s32 bStdIsActorEffectCommandAllowed(u32, UnkTask *);
extern s32 memAllocFilled(void **, u32, u8);

s32 bCommandDispatchAll(UnkTask *task, bCommandEntry *entries) {
    return bCommandDispatchRange(task, entries, 0);
}

/* NON_MATCHING: bCommandDispatchRange - pass 1: filter equality lowering, counter narrowing and register allocation differ after two forms; dispatch paths reviewed. */
s32 bCommandDispatchRange(UnkTask *task, bCommandEntry *entries, bCommandRange *range) {
    s16 index = 0;
    u32 count = 0;
    bCommandEntry *entry;
    if (range != 0) index = range->startIndex;
    if (entries != 0) {
        entry = entries + index;
        do {
            s16 id = entry->commandId;
            s16 category = entry->category;
            s16 filter;
            bCommandActorView *actor;
            s32 allowed;
            if (id < 0) break;
            filter = lbl_8030A10C.categoryFilter;
            actor = ((bCommandWorkView *)task->unk24)->actor;
            if (filter != 0 && category != filter) {
                allowed = id == 0x36;
            } else if (actor->motionFlags & 0x8000) {
                switch ((s32)(((u32)(s32)category << 16) | (u32)(s32)id)) {
                case 0x30009: case 0x3001F: case 0x3002A: case 0x30036:
                case 0x3003B: case 0x30042: case 0x30058:
                    allowed = 0; break;
                default: allowed = 1; break;
                }
            } else allowed = 1;
            if (allowed != 0) {
                s32 command = (s32)(((u32)(s32)category << 16) | (u32)(s32)id);
                s32 result = 0;
                if (bStdIsActorEffectCommandAllowed(command, task) != 0) {
                    switch (command) {
                    case 0x30007: case 0x30032: case 0x30041: case 0x3004E: break;
                    default: result = bEffectDispatchCommand(command, entry, task); break;
                    }
                }
                if (result == 0) result = bStdDispatchCategory5Command(command, entry, task);
                if (result != 0) count++;
            }
            entry++;
            index = (s16)((u16)index + 1U);
        } while (range == 0 || index < range->endIndex);
    }
    return (s32)count;
}

/* NON_MATCHING: bCommandDispatchMatchingRanges - pass 1: register allocation and an extra count move differ after two forms; signed-halfword accumulation reviewed. */
s32 bCommandDispatchMatchingRanges(UnkTask *task, s16 actionKind, s16 actionSubtype, bCommandEntry *entries, bCommandRange *range) {
    s32 count = 0;
    bCommandRange *node = range;
    if (range == 0) return bCommandDispatchRangeForAction(task, actionKind, actionSubtype, entries, 0, 0);
    for (; node != 0; node = node->next) {
        if (bActionMatches(node->actionKind, node->actionSubtype, actionKind, actionSubtype) != 0) {
            s32 result;
            if (node != 0) result = (s16)bCommandDispatchRange(task, entries, node);
            else result = bCommandDispatchRange(task, entries, 0);
            count = (s16)((u32)count + (u32)result);
        }
    }
    return count;
}

/* NON_MATCHING: bCommandDispatchActionRanges - pass 1: register allocation and an extra count move differ after two forms; signed-halfword accumulation reviewed. */
s32 bCommandDispatchActionRanges(UnkTask *task, s16 actionKind, s16 actionSubtype, bCommandEntry *entries, bCommandRange *range) {
    s32 count = 0;
    bCommandRange *node = range;
    if (range == 0) return bCommandDispatchRangeForAction(task, actionKind, actionSubtype, entries, 0, 0);
    for (; node != 0; node = node->next) {
        if (bActionMatches(node->actionKind, node->actionSubtype, actionKind, actionSubtype) != 0)
            count = (s16)((u32)count + (u32)bCommandDispatchRangeForAction(task, actionKind, actionSubtype, entries, node, 0));
    }
    return count;
}

s32 bCommandDispatchAllForAction(UnkTask *task, s16 actionKind, s16 actionSubtype, bCommandEntry *entries) {
    return bCommandDispatchRangeForAction(task, actionKind, actionSubtype, entries, 0, 0);
}

/* NON_MATCHING: bCommandDispatchRangeForAction - pass 1: result narrowing and rangeMode-branch layout differ after two forms; selector restoration and reverse cleanup reviewed. */
s32 bCommandDispatchRangeForAction(UnkTask *task, s16 actionKind, s16 actionSubtype, bCommandEntry *entries, bCommandRange *range, u8 rangeMode) {
    bCommandActorView *actor;
    s16 savedActionKind, savedActionSubtype;
    s32 result;
    if (entries == 0) return 0;
    actor = ((bCommandWorkView *)task->unk24)->actor;
    savedActionKind = actor->actionKind;
    savedActionSubtype = actor->actionSubtype;
    actor->actionKind = actionKind;
    actor->actionSubtype = actionSubtype;
    if (range != 0) {
        if (range != 0) result = (s16)bCommandDispatchRange(task, entries, range);
        else result = bCommandDispatchRange(task, entries, 0);
    } else if (rangeMode == 1) {
        bCommandRange *generated = bCommandAllocActionRange(entries, actionKind, actionSubtype);
        if (generated != 0) {
            bCommandRange *tail;
            if (generated != 0) result = (s16)bCommandDispatchRange(task, entries, generated);
            else result = bCommandDispatchRange(task, entries, 0);
            tail = generated;
            while (tail != 0) {
                if (tail->next == 0) break;
                tail = tail->next;
            }
            while (tail != 0) {
                generated = tail->previous;
                memFree(tail);
                tail = generated;
            }
        } else result = bCommandDispatchRange(task, entries, 0);
    } else result = bCommandDispatchRange(task, entries, 0);
    actor->actionKind = savedActionKind;
    actor->actionSubtype = savedActionSubtype;
    return result;
}

bCommandRange *bCommandBuildRangeList(bCommandEntry *entries) {
    bCommandRange *head = 0;
    bCommandRange *tail = 0;
    s32 nextIndex;
    bCommandCondition *condition;
    s16 startIndex, endIndex;
    if (entries != 0) {
        if (entries->commandId < 0) return 0;
        condition = entries->payload.pointer;
        nextIndex = bCommandFindActionRange(entries, condition->actionKind, condition->actionSubtype, &startIndex, &endIndex, 0);
        while ((s16)nextIndex != 0) {
            if (head == 0) {
                memAllocFilled((void **)&head, sizeof(*head), 0);
                tail = head;
            } else {
                bCommandRange *previous;
                memAllocFilled((void **)&tail->next, sizeof(*tail), 0);
                previous = tail;
                tail = tail->next;
                tail->previous = previous;
            }
            tail->actionKind = condition->actionKind;
            tail->actionSubtype = condition->actionSubtype;
            tail->startIndex = startIndex;
            tail->endIndex = endIndex;
            if ((s16)entries[(s16)nextIndex].commandId < 0) break;
            condition = entries[(s16)nextIndex].payload.pointer;
            nextIndex = bCommandFindActionRange(entries, condition->actionKind, condition->actionSubtype, &startIndex, &endIndex, nextIndex);
        }
        return head;
    }
    return 0;
}

bCommandRange *bCommandAllocActionRange(bCommandEntry *entries, s16 actionKind, s16 actionSubtype) {
    bCommandRange *range = 0;
    s16 startIndex, endIndex;
    if (entries != 0) {
        if ((s16)bCommandFindActionRange(entries, actionKind, actionSubtype, &startIndex, &endIndex, 0) != 0) {
            if (memAllocFilled((void **)&range, sizeof(*range), 0) != 0) {
                range->actionKind = actionKind;
                range->actionSubtype = actionSubtype;
                range->startIndex = startIndex;
                range->endIndex = endIndex;
                return range;
            } else return 0;
        } else return 0;
    } else return 0;
}

s32 bCommandFindActionRange(bCommandEntry *entries, s16 actionKind, s16 actionSubtype, s16 *startIndex, s16 *endIndex, s32 firstIndex) {
    bCommandEntry *entry = entries + (s16)firstIndex;
    s32 found = 0;
    u32 index = (u32)firstIndex;
    *startIndex = firstIndex;
    for (;;) {
        bCommandCondition *condition;
        if (entry->commandId < 0) {
            *endIndex = (s16)index;
            break;
        }
        condition = entry->payload.pointer;
        if (bActionMatches(condition->actionKind, condition->actionSubtype, actionKind, actionSubtype) != 0) {
            if (found == 0) {
                *startIndex = (s16)index;
                found = 1;
            }
        } else if (found == 1) {
            *endIndex = (s16)index;
            return (s32)index;
        }
        entry++;
        index++;
    }
    return (s32)(index & (u32)((s32)((0U - (u32)found) | (u32)found) >> 31));
}
