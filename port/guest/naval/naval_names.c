/* The game's names of ships and of what goes on them, from its tables. */
#include "game/ship_battle/sb_command_simulation.h"
#include "game/system/gameplay_utilities.h"
#include "naval.h"

typedef struct ThingRecord { char name[0x1E]; s8 attribute; u8 rest[5]; } ThingRecord;            /* lbl_802D8A2C, lbl_802D8E64 */
typedef struct SpellRecord { char name[0x11]; s8 attribute; u8 rest[0x1E]; } SpellRecord;       /* lbl_802C4BF0 */
typedef struct CharacterName { char name[0x98]; } CharacterName;                                  /* lbl_802C4860 */

extern shipDefinition lbl_802D6740[];
extern ThingRecord lbl_802D8A2C[], lbl_802D8E64[]; /* the ship's items from 480, the crew */
extern SpellRecord lbl_802C4BF0[];
extern CharacterName lbl_802C4860[];
extern const char *itemGetName(s16);
extern const void *port_text(const void *text);

enum { FIRST_THING = 480, FIRST_GREAT = 430 };

static void copyName(const char *text, char name[NAVAL_TEXT])
{
    s32 i;

    text = port_text(text);
    for (i = 0; i < NAVAL_TEXT - 1 && text != 0 && text[i] != 0; i++) name[i] = text[i];
    name[i] = 0;
}

void navalOwnShipName(s32 definition, char name[0x11])
{
    const char *text = (const char *)&lbl_802D6740[definition];
    s32 i;

    for (i = 0; i < 0x10; i++) name[i] = text[i];
    name[0x10] = 0;
}

const char *navalOwnGreat(s32 definition) { return itemGetName((s16)(FIRST_GREAT + (definition >= 2))); }

/* A piece of naval_gear.h's by its sort and the game's number of it. */
void navalPieceName(s32 sort, s32 number, char name[NAVAL_TEXT])
{
    name[0] = 0;
    if (number < 0) return;
    if (sort >= NAVAL_GUN_PIECE && sort <= NAVAL_ITEM) copyName(itemGetName((s16)number), name);
    else if (sort == NAVAL_SPELL) copyName(lbl_802C4BF0[number].name, name);
    else if (sort == NAVAL_MATE) copyName(lbl_802D8E64[number].name, name);
    else if (sort == NAVAL_OFFICER_PIECE) copyName(lbl_802C4860[number].name, name);
}

/* The moon an order's effects take their colour from. */
s32 navalAttribute(s32 sort, s32 number)
{
    if (sort == NAVAL_ITEM) return lbl_802D8A2C[number - FIRST_THING].attribute;
    if (sort == NAVAL_SPELL) return lbl_802C4BF0[number].attribute;
    return lbl_802D8E64[number].attribute;
}
