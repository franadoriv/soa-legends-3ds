/* The gifts of the port's cheats (port_cheats.h), given with the game's own functions: what they change is what an inn, a
 * chest, a battle won or a shop would. Called where the main loop reads the pad, between two frames. */
#include "game/system/game_state.h"
#include "game/system/gameplay_utilities.h"
#include "port_cheats.h"

typedef struct ProgressionTables { s32 experience[6][99]; } ProgressionTables;
typedef struct RankName { char name[0x19]; u8 most; u8 rest[8]; } RankName;

extern ProgressionTables *lbl_803474D8;
extern RankName lbl_802C8E54[];
extern shipStatsStateView lbl_8030B4D4;
extern s32 lbl_803475CC;      /* the program's mode: 6 the field and the flight */
extern s32 taskPriorityLimit; /* lowered while a menu or a shop stops the field */
extern s32 lbl_803473E4, lbl_80347444, lbl_803473B4; /* the status menu, the pause menu, the save screen */

extern s32 playerCalcRank(void);
extern s32 partyRecalcDerivedStats(void);
extern s32 inventoryGetItemCount(s16 item);
extern void inventoryAddItem(s16 item);
extern s32 characterSetExperienceAndLevelUp(s32 index, u32 experience);
extern void characterSetSkillExperience(s32 index, s32 skill, s32 experience);
extern const void *port_text(const void *text);

enum { MODE_FIELD = 6, NO_LIMIT = 0x7FFFFFFF, MOONBERRY = 0x102, MOST = 99, MOST_GOLD = 99999999, MOST_RATING = 255 };

typedef struct Range { s16 first, last; } Range;

/* Things used up. Left out: Moonberries (a gift of their own), the Chams Cupil eats and Chom, which undoes them, and the
 * records without a name. The game's things to use, then the ship's. */
static const Range usedUp[] = {{0xF0, 0x101}, {0x104, 0x120}, {0x123, 0x12D}, {0x131, 0x13F}, {0x1E0, 0x1FC}};

/* Things worn and carried. Left out: Cupil's forms, which are what he has eaten; the Harpoon and the Moonstone Cannon,
 * which belong to their ships; the ships' furnishings, which the crew brings; the key items, which the story counts. */
static const Range worn[] = {{0x00, 0x1F}, {0x30, 0x49}, {0x50, 0x8A}, {0xA0, 0xDE}, {0x190, 0x1AD}, {0x1B0, 0x1B7},
                             {0x1B8, 0x1D5}};

int portGiftsReady(void)
{
    return lbl_803475CC == MODE_FIELD && taskPriorityLimit == NO_LIMIT && lbl_803473E4 == 0 && lbl_80347444 == 0 &&
           lbl_803473B4 == 0 && lbl_803474D8 != 0 && gameState.party[0] != -1;
}

static void giveAll(const Range *ranges, s32 count, s32 most)
{
    s32 i, item, have;

    for (i = 0; i < count; i++) {
        for (item = ranges[i].first; item <= ranges[i].last; item++) {
            for (have = inventoryGetItemCount((s16)item); have < most; have++) inventoryAddItem((s16)item);
        }
    }
}

static void heal(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        CharacterRecord *character;
        if (gameState.party[i] == -1) continue;
        character = &gameState.characters[gameState.party[i]];
        character->currentHp = character->maximumHp;
        character->currentMp = character->maximumMp;
    }
    if (gameState.ship.currentHp < lbl_8030B4D4.ship.maxHp) gameState.ship.currentHp = lbl_8030B4D4.ship.maxHp;
}

/* The experience the next level asks for, as a battle would give it. */
static void levelUp(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        s32 index = gameState.party[i];
        s32 level;
        if (index == -1) continue;
        level = gameState.characters[index].level;
        if (level < 0 || level >= MOST) continue;
        characterSetExperienceAndLevelUp(index, (u32)lbl_803474D8->experience[index][level]);
    }
}

static void learnSpells(void)
{
    s32 i, moon;

    for (i = 0; i < 4; i++) {
        if (gameState.party[i] == -1) continue;
        for (moon = 0; moon < 6; moon++) characterSetSkillExperience(gameState.party[i], moon, 9999);
    }
}

void portGift(int gift)
{
    static const Range berries[] = {{MOONBERRY, MOONBERRY}};

    switch (gift) {
    case PORT_GIFT_HEAL: heal(); break;
    case PORT_GIFT_GOLD:
        gameState.money = gameState.money > MOST_GOLD - PORT_GIFT_GOLD_STEP ? MOST_GOLD : gameState.money + PORT_GIFT_GOLD_STEP;
        break;
    case PORT_GIFT_LEVEL: levelUp(); break;
    case PORT_GIFT_SPELLS: learnSpells(); break;
    case PORT_GIFT_BERRIES: giveAll(berries, 1, MOST); break;
    case PORT_GIFT_ITEMS: giveAll(usedUp, sizeof usedUp / sizeof usedUp[0], MOST); break;
    case PORT_GIFT_GEAR: giveAll(worn, sizeof worn / sizeof worn[0], 1); break;
    case PORT_GIFT_RANK: gameState.rankScore = MOST_RATING; break;
    }
    partyRecalcDerivedStats();
}

int portGiftShown(int gift)
{
    s32 i, lowest = -1;

    switch (gift) {
    case PORT_GIFT_GOLD: return gameState.money;
    case PORT_GIFT_BERRIES: return inventoryGetItemCount(MOONBERRY);
    case PORT_GIFT_LEVEL:
        for (i = 0; i < 4; i++) {
            s32 level;
            if (gameState.party[i] == -1) continue;
            level = gameState.characters[gameState.party[i]].level;
            if (lowest < 0 || level < lowest) lowest = level;
        }
        return lowest;
    }
    return -1;
}

const char *portGiftRank(void) { return port_text(lbl_802C8E54[(s8)playerCalcRank()].name); }
