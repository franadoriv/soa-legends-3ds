#ifndef GAME_SCRIPT_SCPT_EVENT_TABLE_H
#define GAME_SCRIPT_SCPT_EVENT_TABLE_H

#include "types.h"

typedef struct EventRecordKey { u32 kind, id, packedOrder; } EventRecordKey;
typedef struct EventRecord { EventRecordKey key; void *data; } EventRecord;
typedef s32 (*EventRecordPredicate)(EventRecordKey *, EventRecordKey *);
typedef struct EventRecordState {
    EventRecord *records;
    EventRecord *pendingRecords;
    s16 capacity, recordCount, pendingCount, totalCount;
} EventRecordState;

EventRecord *scptEventFindRecordAtOrAfterOrder(u32 kind, u32 id, u32 minimumOrder);
EventRecord *scptEventFindLowestOrderRecord(u32 kind, u32 id);
EventRecord *scptEventFindLowestOrderMatchUpTo(EventRecordPredicate matchesKey, EventRecordKey *key, u32 maximumOrder);
EventRecord *scptEventFindLowestOrderMatch(EventRecordPredicate matchesKey, EventRecordKey *key);
EventRecord *scptEventFindFirstRecord(u32 kind, u32 id);
s32 scptEventRemoveRecordByKey(u32 kind, u32 id, u32 packedOrder);
s32 scptEventRemoveFirstRecord(u32 kind, u32 id);
s32 scptEventRemoveFirstRecordByKind(u32 kind);
s32 scptEventTryAddRecord(u32 kind, u32 id, u32 packedOrder, void *data);
void scptEventFreeRecords(void);
void scptEventFlushPendingRecords(void);
void scptEventInitRecords(s16 capacity);

#endif
