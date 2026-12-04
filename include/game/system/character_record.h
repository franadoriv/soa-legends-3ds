#ifndef GAME_SYSTEM_CHARACTER_RECORD_H
#define GAME_SYSTEM_CHARACTER_RECORD_H

#include "types.h"

/* One playable character's record, 0x5C bytes. The game state begins with an array of them.
 * [V] Widths and offsets follow the loads and stores of the files that use the record; the size is
 * checked below. [I] The field names are readings of that code, gathered here from what were seven
 * partial declarations of this record, one per group of files. Where two of them read a byte with a
 * different sign, the reader that disagrees with the type below says so with a cast. */
typedef struct CharacterRecord {
    u8 name[11];
    s8 level;
    u8 unkC;
    s8 currentMp;
    s8 maximumMp;
    u8 weaponElement;
    s16 weaponId;
    s16 armorId;
    s16 accessoryId;
    s16 tier;
    s16 currentHp;
    s16 maximumHp;
    s16 spiritGain;
    s16 stat1E;
    s16 stat20;
    s16 stat22;
    u32 experience;
    f32 mpGrowth;
    u8 learnedSkillBits[8];
    s8 skillLevels[6];
    s16 stats[5];
    s32 skillExperience[6];
} CharacterRecord;

typedef char CharacterRecordSizeCheck[sizeof(CharacterRecord) == 0x5C ? 1 : -1];

#endif
