/* The player's saved games, read from the memory card's image: naval_saves.h. A card is blocks of 8 KB: its header, two
 * copies of the directory, two of the block map, then the files. A saved game is three blocks: what the console's own
 * card screen shows (two lines of text, the pictures), then the game's data with a checksum of its own. Whatever does
 * not add up is left out. */
#include "naval_saves.h"

#include <stdlib.h>
#include <string.h>

#include "naval_ships.h"

/* port/host/card.c */
uint32_t port_card_id(int32_t channel); /* megabits; 0 without a card */
int port_card_read(int32_t channel, uint32_t address, void *target, uint32_t length);

#define BLOCK 0x2000u
#define FIRST_BLOCK 5u /* a file's */
#define ENTRIES 127
#define ENTRY 64
#define FILE_BLOCKS 3u

/* In the file. */
#define PLACE 0x20
#define DATA 0x1440
#define DATA_BYTES 0x3200

/* In the data. */
#define STATE 0x10
#define CAPTAIN 0x10
#define CAPTAIN_BYTES 11
#define LEVEL 0x1B
#define FLAGS 0x2370
#define VARIABLES 0x30C8
#define SECONDS 0x31EC
#define DATE 0x31F2 /* year (two bytes), month, day, hour, minute, second */
#define DATE_BYTES 7
#define SUM 0x31FC

typedef struct Card {
    uint32_t blocks;
    uint8_t directory[BLOCK], map[BLOCK], other[BLOCK];
    uint8_t file[FILE_BLOCKS * BLOCK];
} Card;

typedef struct Found {
    NavalSave save;
    uint8_t date[DATE_BYTES];
} Found;

static uint32_t be16(const uint8_t *at)
{
    return (uint32_t)at[0] << 8 | at[1];
}

static uint32_t be32(const uint8_t *at)
{
    return be16(at) << 16 | be16(at + 2);
}

/* When a ship counts as met. A battle of the story: the flag of the event that follows it, which only a victory leads
 * to. A ship that only roams the sky leaves no trace of its own when it is beaten: a flag from after a whole stretch of
 * the story with it about, and the count of roaming ships met not at zero. All are flags the game never clears. */
#define ROAMS 1
#define ROAMING_MET 0x6D /* the variable that counts them */

static const struct {
    uint16_t flag;
    uint8_t how;
} met[NAVAL_SHIPS] = {
    {0x037, 0},     /* the captain's first ship is his */
    {0x104, 0},     /* and the second */
    {0x236, 0},     /* 554, 570: in no battle of the story; the last stretch before its end */
    {0x0C8, ROAMS}, /* 553, 555, 560, 564 */
    {0x077, 0},     /* 501 */
    {0x0DE, ROAMS}, /* 556 */
    {0x102, 0},     /* 518 */
    {0x22E, 0},     /* 543 */
    {0x0C8, ROAMS}, /* 503, 550, 551, 552 */
    {0x0DE, ROAMS}, /* 559, 565, 568, 572 */
    {0x1D5, 0},     /* 573 */
    {0x0A1, 0},     /* 507 */
    {0x0CD, 0},     /* 509 */
    {0x145, 0},     /* 520 */
    {0x146, 0},     /* 521 */
    {0x147, 0},     /* 522 */
    {0x161, 0},     /* 525 */
    {0x177, 0},     /* 530 */
    {0x236, 0},     /* 567, 574: as 554 */
    {0x17B, ROAMS}, /* 566, 575 */
    {0x22F, 0},     /* 544 */
    {0x231, 0},     /* 545 */
};

static int flag_set(const uint8_t *flags, unsigned flag)
{
    return (int)(be32(flags + (flag >> 5) * 4) >> (flag & 31) & 1);
}

uint32_t naval_ships_from_flags(const uint8_t *flags, const uint8_t *variables)
{
    uint32_t ships = 0;
    int i;

    for (i = 0; i < NAVAL_SHIPS; i++) {
        if (!flag_set(flags, met[i].flag)) continue;
        if (met[i].how == ROAMS && !variables[ROAMING_MET]) continue;
        ships |= 1u << i;
    }
    return ships;
}

/* In the game's state. */
#define CHARACTER 0x5C /* bytes each */
#define LEARNED 0x2C   /* in a character: a bit for each spell, from the lowest */
#define PARTY 0x328
#define INVENTORY 0x354
#define SPLIT_INVENTORY (0xC48 + 0x2C) /* the other half's while the party is split */
#define INVENTORY_PLACES 510
#define SHIP_FITTED (0x1568 + 0x18) /* five guns, three parts */
#define RECRUITED 0x40F        /* the flag of the first of the crew */
#define BOTH_JOINED 1          /* who has this ship has sailed with all six officers */

static void add_goods(NavalKnown *known, int number)
{
    if (number >= 400 && number < 440) naval_known_add(known, NAVAL_GUN_PIECE, number);
    else if (number >= 440 && number < 470) naval_known_add(known, NAVAL_FIGUREHEAD + (number - 440) / 10, number);
    else if (number >= 480 && number < 510) naval_known_add(known, NAVAL_ITEM, number);
}

void naval_pieces_from_state(const uint8_t *state, const uint8_t *flags, NavalKnown *known)
{
    unsigned joined = 3; /* the first two; of those still to come the state holds what they will bring, spells too */
    int i, k;

    for (i = 0; i < 8; i++)
        if (state[PARTY + i] < 6) joined |= 1u << state[PARTY + i];
    if (flag_set(flags, met[BOTH_JOINED].flag)) joined = 0x3F;
    naval_known_common(known);
    for (k = 0; k < 2; k++)
        for (i = 0; i < INVENTORY_PLACES; i++) {
            const uint8_t *entry = state + (k ? SPLIT_INVENTORY : INVENTORY) + i * 4;
            if ((int8_t)entry[2] > 0) add_goods(known, (int)be16(entry));
        }
    for (i = 0; i < 8; i++) add_goods(known, (int)be16(state + SHIP_FITTED + i * 2));
    for (i = 0; i < 6; i++)
        for (k = 0; k < 36; k++)
            if (joined >> i & 1 && state[i * CHARACTER + LEARNED + k / 8] >> k % 8 & 1) naval_known_add(known, NAVAL_SPELL, k);
    for (i = 0; i < 22; i++)
        if (flag_set(flags, RECRUITED + (unsigned)i)) naval_known_add(known, NAVAL_MATE, i);
    for (i = 0; i < 6; i++)
        if (joined >> i & 1) naval_known_add(known, NAVAL_OFFICER_PIECE, i);
}

/* The card's own checksums: the sum of the halfwords and of their complements, never FFFF. */
static int sums_right(const uint8_t *data, uint32_t length, const uint8_t *sums)
{
    uint32_t sum = 0, inverse = 0, i;

    for (i = 0; i < length; i += 2) {
        sum += be16(data + i);
        inverse += ~be16(data + i) & 0xFFFF;
    }
    sum &= 0xFFFF;
    inverse &= 0xFFFF;
    if (sum == 0xFFFF) sum = 0;
    if (inverse == 0xFFFF) inverse = 0;
    return be16(sums) == sum && be16(sums + 2) == inverse;
}

static int directory_right(const uint8_t *data)
{
    return sums_right(data, BLOCK - 4, data + BLOCK - 4);
}

static int map_right(const uint8_t *data)
{
    return sums_right(data + 4, BLOCK - 4, data);
}

/* Of two copies the sound one, and of two sound ones the later: each write raises its count. */
static int read_current(Card *card, uint8_t *out, uint32_t block, uint32_t count_at, int (*right)(const uint8_t *))
{
    int first = port_card_read(0, block * BLOCK, out, BLOCK) && right(out);
    int second = port_card_read(0, (block + 1) * BLOCK, card->other, BLOCK) && right(card->other);

    if (second && (!first || (int16_t)be16(card->other + count_at) > (int16_t)be16(out + count_at))) {
        memcpy(out, card->other, BLOCK);
    }
    return first || second;
}

static int open_card(Card *card)
{
    uint32_t megabits = port_card_id(0);

    card->blocks = megabits * (0x20000 / BLOCK);
    if (card->blocks <= FIRST_BLOCK || card->blocks > BLOCK / 2) return 0;
    if (!port_card_read(0, 0, card->other, BLOCK) || !sums_right(card->other, 508, card->other + 508) ||
        be16(card->other + 34) != megabits) {
        return 0;
    }
    return read_current(card, card->directory, 1, BLOCK - 6, directory_right) &&
           read_current(card, card->map, 3, 4, map_right);
}

/* The number of a saved game of this game, or -1. */
static int slot_of(const uint8_t *entry)
{
    static const char owner[] = "GEAE8P", name[] = "SA_LEGENDS.00";
    int slot;

    if (memcmp(entry, owner, sizeof owner - 1) || memcmp(entry + 8, name, sizeof name - 1)) return -1;
    slot = entry[8 + sizeof name - 1] - '0';
    if (slot < 0 || slot >= NAVAL_SAVES || entry[8 + sizeof name]) return -1;
    /* A file whose making was cut short: the game sets these two last. */
    if (be32(entry + 0x2C) == 0xFFFFFFFF || be32(entry + 0x3C) == 0xFFFFFFFF) return -1;
    return be16(entry + 0x38) == FILE_BLOCKS ? slot : -1;
}

static int read_file(Card *card, const uint8_t *entry)
{
    uint32_t block = be16(entry + 0x36), i;

    for (i = 0; i < FILE_BLOCKS; i++) {
        if (block < FIRST_BLOCK || block >= card->blocks) return 0;
        if (!port_card_read(0, block * BLOCK, card->file + i * BLOCK, BLOCK)) return 0;
        block = be16(card->map + block * 2);
    }
    return 1;
}

static int data_right(const uint8_t *data)
{
    static const char mark[] = "EA_LEGEND v1.01";
    uint32_t sum = 0, i;

    if (memcmp(data, mark, sizeof mark)) return 0;
    for (i = 0; i < SUM; i += 4) sum ^= be32(data + i);
    return sum == be32(data + SUM);
}

/* Up to the first byte that is no letter. */
static void copy_text(char *out, size_t room, const uint8_t *text, size_t most)
{
    size_t i;

    for (i = 0; i < most && i + 1 < room && text[i] >= 0x20 && text[i] != 0x7F; i++) out[i] = (char)text[i];
    while (i > 0 && out[i - 1] == ' ') i--;
    out[i] = 0;
}

/* The line is "#", the file's number from 1, a space and the place. */
static void read_place(NavalSave *save, const uint8_t *line)
{
    size_t i = 0;

    if (line[0] == '#') {
        for (i = 1; i < 4 && line[i] >= '0' && line[i] <= '9'; i++) {}
        if (line[i] == ' ') i++;
    }
    copy_text(save->place, sizeof save->place, line + i, 32 - i);
}

static void describe(Found *found, int slot, const uint8_t *file)
{
    const uint8_t *data = file + DATA;
    NavalSave *save = &found->save;
    uint32_t seconds = be32(data + SECONDS);

    memset(found, 0, sizeof *found);
    save->slot = slot;
    copy_text(save->captain, sizeof save->captain, data + CAPTAIN, CAPTAIN_BYTES);
    if (!save->captain[0]) strcpy(save->captain, "Vyse");
    read_place(save, file + PLACE);
    save->level = data[LEVEL] < 0x80 ? data[LEVEL] : 0;
    save->hours = 9999;
    save->minutes = 59;
    if (seconds < 9999u * 3600 + 59) {
        save->hours = (int)(seconds / 3600);
        save->minutes = (int)(seconds / 60 % 60);
    }
    save->ships = naval_ships_from_flags(data + FLAGS, data + VARIABLES);
    naval_pieces_from_state(data + STATE, data + FLAGS, &save->pieces);
    memcpy(found->date, data + DATE, DATE_BYTES);
}

static int goes_before(const Found *a, const Found *b)
{
    int order = memcmp(a->date, b->date, DATE_BYTES);

    return order ? order > 0 : a->save.slot < b->save.slot;
}

int naval_saves_read(NavalSave *out, int most)
{
    Found found[NAVAL_SAVES], next;
    unsigned seen = 0;
    int count = 0, i, at, slot;
    Card *card;

    if (!out || most <= 0) return 0;
    card = malloc(sizeof *card);
    if (!card) return 0;
    if (open_card(card)) {
        for (i = 0; i < ENTRIES; i++) {
            const uint8_t *entry = card->directory + i * ENTRY;

            slot = slot_of(entry);
            if (slot < 0 || seen >> slot & 1) continue;
            seen |= 1u << slot;
            if (!read_file(card, entry) || !data_right(card->file + DATA)) continue;
            describe(&next, slot, card->file);
            for (at = count++; at > 0 && goes_before(&next, &found[at - 1]); at--) found[at] = found[at - 1];
            found[at] = next;
        }
    }
    free(card);
    if (count > most) count = most;
    for (i = 0; i < count; i++) out[i] = found[i].save;
    return count;
}
