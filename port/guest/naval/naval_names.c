/* The game's names of the captain's own ships and their weapons, from its table of ships. */
#include "game/system/gameplay_utilities.h"
#include "naval.h"

extern shipDefinition lbl_802D6740[];

void navalOwnShipName(s32 definition, char name[0x11])
{
    const char *text = (const char *)&lbl_802D6740[definition];
    s32 i;

    for (i = 0; i < 0x10; i++) name[i] = text[i];
    name[0x10] = 0;
}

s32 navalOwnWeapon(s32 definition, s32 slot)
{
    /* The story's two ships carry what the player fits: here a cannon, a battery, a torpedo and the great cannon each is
     * known for, as naval_ships.h orders them. */
    static const s16 fitted[2][4] = {{401, 409, 418, 427}, {405, 413, 422, 428}};
    return slot >= 0 && slot < 4 ? fitted[definition >= 2][slot] : -1;
}
