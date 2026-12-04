#include "game/script/scpt_event_table.h"
#include "game/memory.h"

EventRecordState scptEventTable;
struct { u32 index, reserved; } scptEventSearchCursor;

/* NON_MATCHING: scptEventFindRecordAtOrAfterOrder - pass 1: separate state-address load and exchanged bestOrder/result registers after two forms. */
EventRecord *scptEventFindRecordAtOrAfterOrder(u32 kind, u32 id, u32 minimumOrder)
{
    EventRecord *record = scptEventTable.records;
    u32 bestOrder = 0xFFFF;
    s32 recordCount = scptEventTable.recordCount;
    EventRecord *result = 0;
    for (scptEventSearchCursor.index = 0; (s32) scptEventSearchCursor.index < recordCount;
         scptEventSearchCursor.index++, record++) {
        if (kind == record->key.kind && id == record->key.id &&
            (u16) record->key.packedOrder >= minimumOrder && (u16) record->key.packedOrder <= bestOrder) {
            result = record;
            bestOrder = (u16) record->key.packedOrder;
        }
    }
    return result;
}

/* NON_MATCHING: scptEventFindLowestOrderRecord - pass 1: separate state-address load and exchanged bestOrder/result registers after two forms. */
EventRecord *scptEventFindLowestOrderRecord(u32 kind, u32 id)
{
    EventRecord *record = scptEventTable.records;
    u32 bestOrder = 0xFFFF;
    s32 recordCount = scptEventTable.recordCount;
    EventRecord *result = 0;
    for (scptEventSearchCursor.index = 0; (s32) scptEventSearchCursor.index < recordCount;
         scptEventSearchCursor.index++, record++) {
        if (kind == record->key.kind && id == record->key.id && (u16) record->key.packedOrder <= bestOrder) {
            result = record;
            bestOrder = (u16) record->key.packedOrder;
        }
    }
    return result;
}

EventRecord *scptEventFindLowestOrderMatchUpTo(EventRecordPredicate matchesKey, EventRecordKey *key, u32 maximumOrder)
{
    EventRecord *record;
    EventRecord *result = 0;
    if (matchesKey != 0 && key != 0) {
        record = scptEventTable.records;
        for (scptEventSearchCursor.index = 0; (s32) scptEventSearchCursor.index < scptEventTable.recordCount;
             scptEventSearchCursor.index++, record++) {
            if (matchesKey(&record->key, key) != 0 && (u16) record->key.packedOrder <= maximumOrder) {
                result = record;
                maximumOrder = (u16) record->key.packedOrder;
            }
        }
    }
    return result;
}

EventRecord *scptEventFindLowestOrderMatch(EventRecordPredicate matchesKey, EventRecordKey *key)
{
    EventRecord *record;
    EventRecord *result = 0;
    u32 bestOrder = 0xFFFF;
    if (matchesKey != 0 && key != 0) {
        record = scptEventTable.records;
        for (scptEventSearchCursor.index = 0; (s32) scptEventSearchCursor.index < scptEventTable.recordCount;
             scptEventSearchCursor.index++, record++) {
            if (matchesKey(&record->key, key) != 0 && (u16) record->key.packedOrder <= bestOrder) {
                result = record;
                bestOrder = (u16) record->key.packedOrder;
            }
        }
    }
    return result;
}

EventRecord *scptEventFindFirstRecord(u32 kind, u32 id)
{
    s32 recordCount;
    EventRecord *record = scptEventTable.records;
    recordCount = scptEventTable.recordCount;
    for (scptEventSearchCursor.index = 0; (s32) scptEventSearchCursor.index < recordCount;
         scptEventSearchCursor.index++, record++) {
        if (kind == record->key.kind && id == record->key.id) return record;
    }
    return 0;
}

/* NON_MATCHING: scptEventRemoveRecordByKey - pass 1: typed record compaction loop scheduling. */
s32 scptEventRemoveRecordByKey(u32 kind, u32 id, u32 packedOrder)
{
    s32 remaining;
    EventRecord *record = scptEventTable.records;
    for (remaining = scptEventTable.recordCount; remaining > 0; remaining--, record++) {
        if (kind == record->key.kind && id == record->key.id && packedOrder == record->key.packedOrder) {
            for (remaining--; remaining > 0; remaining--, record++) *record = record[1];
            scptEventTable.recordCount = (s16) (scptEventTable.recordCount - 1);
            scptEventTable.totalCount = (s16) (scptEventTable.recordCount + scptEventTable.pendingCount);
            return 1;
        }
    }
    return 0;
}

/* NON_MATCHING: scptEventRemoveFirstRecord - pass 1: typed record compaction loop scheduling. */
s32 scptEventRemoveFirstRecord(u32 kind, u32 id)
{
    s32 remaining;
    EventRecord *record = scptEventTable.records;
    for (remaining = scptEventTable.recordCount; remaining > 0; remaining--, record++) {
        if (kind == record->key.kind && id == record->key.id) {
            for (remaining--; remaining > 0; remaining--, record++) *record = record[1];
            scptEventTable.recordCount = (s16) (scptEventTable.recordCount - 1);
            scptEventTable.totalCount = (s16) (scptEventTable.recordCount + scptEventTable.pendingCount);
            return 1;
        }
    }
    return 0;
}

/* NON_MATCHING: scptEventRemoveFirstRecordByKind - pass 1: typed record compaction loop scheduling. */
s32 scptEventRemoveFirstRecordByKind(u32 kind)
{
    s32 remaining;
    EventRecord *record = scptEventTable.records;
    for (remaining = scptEventTable.recordCount; remaining > 0; remaining--, record++) {
        if (kind == record->key.kind) {
            for (remaining--; remaining > 0; remaining--, record++) *record = record[1];
            scptEventTable.recordCount = (s16) (scptEventTable.recordCount - 1);
            scptEventTable.totalCount = (s16) (scptEventTable.recordCount + scptEventTable.pendingCount);
            return 1;
        }
    }
    return 0;
}

s32 scptEventTryAddRecord(u32 kind, u32 id, u32 packedOrder, void *data)
{
    EventRecord *record;
    if (scptEventTable.totalCount < scptEventTable.capacity) {
        record = &scptEventTable.records[scptEventTable.recordCount];
        record->key.kind = kind;
        record->key.id = id;
        record->key.packedOrder = packedOrder;
        record->data = data;
        scptEventTable.recordCount = (s16) (scptEventTable.recordCount + 1);
        scptEventTable.totalCount = (s16) (scptEventTable.recordCount + scptEventTable.pendingCount);
        return 1;
    }
    return 0;
}

void scptEventFreeRecords(void)
{
    if (scptEventTable.records != 0) memFreeField(scptEventTable.records);
    scptEventTable.records = 0;
    scptEventTable.totalCount = 0;
    scptEventTable.pendingCount = 0;
    scptEventTable.recordCount = 0;
    scptEventTable.capacity = 0;
}

void scptEventFlushPendingRecords(void)
{
    EventRecord *destination, *source;
    s32 remaining;
    s16 recordCount;
    if (scptEventTable.pendingCount != 0) {
        remaining = scptEventTable.pendingCount;
        source = scptEventTable.pendingRecords;
        destination = &scptEventTable.records[scptEventTable.recordCount];
        do {
            remaining--;
            *destination++ = *source++;
        } while (remaining > 0);
        recordCount = (s16) (scptEventTable.recordCount + scptEventTable.pendingCount);
        scptEventTable.pendingCount = 0;
        scptEventTable.recordCount = recordCount;
        scptEventTable.totalCount = recordCount;
    }
}

void scptEventInitRecords(s16 capacity)
{
    EventRecord *records = memCallocField(capacity * 2, 0x10);
    scptEventTable.records = records;
    if (records != 0) {
        scptEventTable.capacity = capacity;
        scptEventTable.pendingRecords = records + capacity;
    } else {
        scptEventTable.capacity = 0;
    }
    scptEventTable.recordCount = 0;
    scptEventTable.pendingCount = 0;
    scptEventTable.totalCount = 0;
}
