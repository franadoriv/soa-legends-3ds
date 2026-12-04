#ifndef GAME_SYSTEM_GAME_STATE_H
#define GAME_SYSTEM_GAME_STATE_H

#include "types.h"
#include "game/system/character_record.h"

/* The game state: what a save holds. The memory card code copies 0x16A0 bytes from and to it.
 * [V] Offsets and widths follow the loads and stores of the files that use it; the sizes are checked
 * below. [I] The names are readings of that code, gathered from what were some forty partial
 * declarations, one per group of files; a name ending in an offset is a field nobody has read yet.
 * The inventories are in the order of the item tables: items 0 to 79 are weapons, then armour,
 * accessories, items and key items, eighty each; then the ship's weapons (40), accessories (40) and
 * items (30), which are stored before the other two. */
typedef struct InventoryEntry {
    s16 item;
    s8 count;
    u8 reserved;
} InventoryEntry;

typedef union InventoryStore {
    InventoryEntry entries[510];
    struct InventoryGroups {
        InventoryEntry weapons[0x50];
        InventoryEntry armor[0x50];
        InventoryEntry accessories[0x50];
        InventoryEntry items[0x50];
        InventoryEntry keyItems[0x50];
        InventoryEntry shipItems[0x1E];
        InventoryEntry shipWeapons[0x28];
        InventoryEntry shipAccessories[0x28];
    } groups;
} InventoryStore;

typedef struct PartyRecord {
    s8 members[5];
    u8 count;
    u8 kind;
    s8 stage;
    s8 progress;
    u8 name[17];
    s16 value1A;
    s16 value1C;
    s16 value1E;
    s16 value20;
    u8 reserved22[2];
    u32 money;
    u32 value28;
    InventoryStore inventory;
    u8 trailing[8];
} PartyRecord;

typedef struct ShipRecord {
    s8 id;
    s8 level;
    u8 name[17];
    u8 unk13;
    s32 currentHp;
    s16 cannons[5];
    s16 accessories[3];
} ShipRecord;

typedef struct GameState {
    CharacterRecord characters[8];  /* 0x0000 */
    u8 unk2E0[0x48];
    s8 party[8];                    /* 0x0328 */
    u8 unk330;
    char companionName[0x13];       /* 0x0331 */
    s16 victoryCount;               /* 0x0344 */
    s16 escapeCount;                /* 0x0346 */
    s16 rankScore;                  /* 0x0348 */
    u8 unk34A[2];
    s32 money;                      /* 0x034C */
    s32 defeatedEnemyCount;         /* 0x0350 */
    InventoryStore inventory;       /* 0x0354 */
    u8 eventB4C;
    u8 proximityLevel;              /* 0x0B4D */
    u8 unkB4E;
    u8 transition;                  /* 0x0B4F */
    u8 flagsB50;
    u8 unkB51[0xF7];
    PartyRecord backup;             /* 0x0C48 */
    u8 unk1474[0xF4];
    ShipRecord ship;                /* 0x1568 */
    u8 unk1590[0x110];
} GameState;

typedef char InventoryStoreSizeCheck[sizeof(InventoryStore) == 0x7F8 ? 1 : -1];
typedef char PartyRecordSizeCheck[sizeof(PartyRecord) == 0x82C ? 1 : -1];
typedef char ShipRecordSizeCheck[sizeof(ShipRecord) == 0x28 ? 1 : -1];
typedef char GameStateSizeCheck[sizeof(GameState) == 0x16A0 ? 1 : -1];

extern GameState gameState;

#endif
