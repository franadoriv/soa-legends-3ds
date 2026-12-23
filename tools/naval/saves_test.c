/* Checks of the reader of saved games (port/host/naval_saves.c), on cards made here and damaged here.
 *   saves_test           the cases
 *   saves_test CARD...   the saved games of memory card images, and the same cards damaged in memory; the files are
 *                        only read
 * tools/naval/test_saves.sh builds and runs it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "naval_saves.h"
#include "naval_ships.h"

#define BLOCK 0x2000u
#define MEGABIT 0x20000u
#define DATA 0x1440u
#define MOST_CARD (128 * MEGABIT)

static uint8_t *card;
static uint32_t card_bytes; /* 0: no card */
static int failures, checks;

/* port/host/card.c's, over a card in memory. */
uint32_t port_card_id(int32_t channel)
{
    return channel == 0 ? card_bytes / MEGABIT : 0;
}

int port_card_read(int32_t channel, uint32_t address, void *target, uint32_t length)
{
    if (channel != 0 || address > card_bytes || length > card_bytes - address) return 0;
    memcpy(target, card + address, length);
    return 1;
}

#define CHECK(what) check((what) != 0, #what, __LINE__)

static void check(int right, const char *what, int line)
{
    checks++;
    if (right) return;
    failures++;
    printf("  line %d: not so: %s\n", line, what);
}

static void put16(uint8_t *at, uint32_t value)
{
    at[0] = (uint8_t)(value >> 8);
    at[1] = (uint8_t)value;
}

static void put32(uint8_t *at, uint32_t value)
{
    put16(at, value >> 16);
    put16(at + 2, value);
}

static uint32_t get32(const uint8_t *at)
{
    return (uint32_t)at[0] << 24 | (uint32_t)at[1] << 16 | (uint32_t)at[2] << 8 | at[3];
}

static void sums(const uint8_t *data, uint32_t length, uint8_t *out)
{
    uint32_t sum = 0, inverse = 0, i;

    for (i = 0; i < length; i += 2) {
        uint32_t half = (uint32_t)data[i] << 8 | data[i + 1];

        sum += half;
        inverse += half ^ 0xFFFF;
    }
    put16(out, (sum & 0xFFFF) == 0xFFFF ? 0 : sum);
    put16(out + 2, (inverse & 0xFFFF) == 0xFFFF ? 0 : inverse);
}

static uint8_t *directory(int copy)
{
    return card + (1 + copy) * BLOCK;
}

static uint8_t *map(int copy)
{
    return card + (3 + copy) * BLOCK;
}

static void sign(void)
{
    int copy;

    sums(card, 508, card + 508);
    for (copy = 0; copy < 2; copy++) {
        sums(directory(copy), BLOCK - 4, directory(copy) + BLOCK - 4);
        sums(map(copy) + 4, BLOCK - 4, map(copy));
    }
}

static void new_card(uint32_t megabits)
{
    int copy;

    card_bytes = megabits * MEGABIT;
    memset(card, 0xFF, card_bytes);
    memset(card, 0, 508);
    put16(card + 34, megabits);
    for (copy = 0; copy < 2; copy++) {
        put16(directory(copy) + BLOCK - 6, (uint32_t)copy);
        memset(map(copy), 0, BLOCK);
        put16(map(copy) + 4, (uint32_t)copy);
    }
    sign();
}

static uint8_t *file_data(int start)
{
    return card + (uint32_t)start * BLOCK + DATA;
}

static void sign_data(uint8_t *data)
{
    uint32_t sum = 0, i;

    for (i = 0; i < 0x31FC; i += 4) sum ^= get32(data + i);
    put32(data + 0x31FC, sum);
}

static void set_flag(uint8_t *flags, unsigned flag)
{
    uint8_t *word = flags + (flag >> 5) * 4;

    put32(word, get32(word) | 1u << (flag & 31));
}

/* A sound save, its three blocks one after the other. The day is its date. */
static uint8_t *add_save(int entry_number, int slot, int start, int day)
{
    uint8_t *entry, *file = card + (uint32_t)start * BLOCK, *data = file_data(start);
    int copy;

    for (copy = 0; copy < 2; copy++) {
        entry = directory(copy) + entry_number * 64;
        memset(entry, 0, 64);
        memcpy(entry, "GEAE8P", 6);
        sprintf((char *)entry + 8, "SA_LEGENDS.%03d", slot);
        put16(entry + 0x36, (uint32_t)start);
        put16(entry + 0x38, 3);
        put16(map(copy) + start * 2, (uint32_t)start + 1);
        put16(map(copy) + (start + 1) * 2, (uint32_t)start + 2);
        put16(map(copy) + (start + 2) * 2, 0xFFFF);
    }
    memset(file, 0, 3 * BLOCK);
    sprintf((char *)file + 0x20, "#%d Test Harbour %d", slot + 1, slot);
    strcpy((char *)data, "EA_LEGEND v1.01");
    strcpy((char *)data + 0x10, "Tester");
    data[0x1B] = (uint8_t)(10 + slot);
    put32(data + 0x31EC, 3600u * (uint32_t)slot + 60 * 7 + 5);
    if (day) {
        put16(data + 0x31F2, 2020);
        data[0x31F4] = 5;
        data[0x31F5] = (uint8_t)day;
    }
    sign_data(data);
    sign();
    return data;
}

static int read_all(NavalSave *saves)
{
    memset(saves, 0x55, NAVAL_SAVES * sizeof *saves);
    return naval_saves_read(saves, NAVAL_SAVES);
}

static void three_saves(void)
{
    new_card(16);
    add_save(0, 0, 5, 3);
    add_save(3, 4, 20, 9);
    add_save(9, 6, 11, 5);
}

static void case_empty(void)
{
    NavalSave saves[NAVAL_SAVES];

    card_bytes = 0;
    CHECK(read_all(saves) == 0);
    new_card(16);
    CHECK(read_all(saves) == 0);
    new_card(128);
    CHECK(read_all(saves) == 0);
    add_save(126, 2, 2045, 1);
    CHECK(read_all(saves) == 1 && saves[0].slot == 2);
}

static void case_fields(void)
{
    NavalSave saves[NAVAL_SAVES];
    uint8_t *data;

    three_saves();
    CHECK(read_all(saves) == 3);
    CHECK(saves[0].slot == 4 && saves[1].slot == 6 && saves[2].slot == 0);
    CHECK(!strcmp(saves[0].captain, "Tester") && !strcmp(saves[0].place, "Test Harbour 4"));
    CHECK(saves[0].level == 14 && saves[0].hours == 4 && saves[0].minutes == 7 && saves[0].ships == 0);
    CHECK(naval_saves_read(saves, 1) == 1 && saves[0].slot == 4);
    CHECK(naval_saves_read(saves, 0) == 0 && naval_saves_read(NULL, 7) == 0);

    new_card(16);
    add_save(0, 5, 5, 0);
    add_save(1, 1, 8, 0);
    add_save(2, 3, 11, 1);
    CHECK(read_all(saves) == 3 && saves[0].slot == 3 && saves[1].slot == 1 && saves[2].slot == 5);

    new_card(16);
    data = add_save(0, 0, 5, 1);
    memset(data + 0x10, 'x', 11); /* a name without an end */
    memset(data - DATA + 0x20, 'y', 32);
    put32(data + 0x31EC, 0x225432A);
    sign_data(data);
    CHECK(read_all(saves) == 1 && !strcmp(saves[0].captain, "xxxxxxxxxxx") && strlen(saves[0].place) == 31);
    CHECK(saves[0].hours == 9999 && saves[0].minutes == 0);
    memset(data + 0x10, 0, 11);
    data[0x1B] = 0xFF;
    memset(data - DATA + 0x20, 0, 32);
    memcpy(data - DATA + 0x20, "#1 \x01", 4);
    put32(data + 0x31EC, 0x225432B);
    sign_data(data);
    CHECK(read_all(saves) == 1 && saves[0].captain[0] && !saves[0].place[0] && saves[0].level == 0);
    CHECK(saves[0].hours == 9999 && saves[0].minutes == 59);
}

/* The flags each ship waits for, once more: a slip in the table must not pass. */
static const struct {
    uint16_t flag;
    uint8_t roams;
} expected[NAVAL_SHIPS] = {
    {0x37, 0}, {0x104, 0}, {0x236, 0}, {0xC8, 1}, {0x77, 0}, {0xDE, 1}, {0x102, 0}, {0x22E, 0}, {0xC8, 1}, {0xDE, 1},
    {0x1D5, 0}, {0xA1, 0}, {0xCD, 0}, {0x145, 0}, {0x146, 0}, {0x147, 0}, {0x161, 0}, {0x177, 0}, {0x236, 0},
    {0x17B, 1}, {0x22F, 0}, {0x231, 0},
};

static void case_ships(void)
{
    static uint8_t flags[NAVAL_FLAG_BYTES], variables[NAVAL_VARIABLE_BYTES];
    NavalSave saves[NAVAL_SAVES];
    uint32_t ships, before = 0;
    unsigned flag;
    uint8_t *data;
    int i;

    CHECK(naval_ships_from_flags(flags, variables) == 0);
    memset(variables, 0xFF, sizeof variables);
    CHECK(naval_ships_from_flags(flags, variables) == 0);
    for (i = 0; i < NAVAL_SHIPS; i++) {
        memset(flags, 0, sizeof flags);
        set_flag(flags, expected[i].flag);
        memset(variables, 0, sizeof variables);
        CHECK((int)(naval_ships_from_flags(flags, variables) >> i & 1) == !expected[i].roams);
        variables[0x6D] = 1;
        CHECK(naval_ships_from_flags(flags, variables) >> i & 1);
        memset(flags, 0xFF, sizeof flags);
        put32(flags + (expected[i].flag >> 5) * 4, ~(1u << (expected[i].flag & 31)));
        CHECK(!(naval_ships_from_flags(flags, variables) >> i & 1));
    }
    /* The story from its first flag to its last: ships are added, one never leaves. */
    memset(flags, 0, sizeof flags);
    for (flag = 0; flag < 0x240; flag++) {
        set_flag(flags, flag);
        ships = naval_ships_from_flags(flags, variables);
        CHECK((ships & before) == before);
        before = ships;
    }
    CHECK(before == (1u << NAVAL_SHIPS) - 1);

    three_saves();
    data = file_data(20);
    set_flag(data + 0x2370, 0x37);
    set_flag(data + 0x2370, 0x77);
    set_flag(data + 0x2370, 0xC8);
    sign_data(data);
    CHECK(read_all(saves) == 3 && saves[0].ships == 0x11 && !saves[1].ships && !saves[2].ships);
    data[0x30C8 + 0x6D] = 3;
    sign_data(data);
    CHECK(read_all(saves) == 3 && saves[0].ships == 0x119);
}

static int known_of(const NavalKnown *known, int sort, int number)
{
    int i;
    for (i = 1; i < NAVAL_PIECES; i++)
        if (naval_pieces[i].sort == sort && (naval_pieces[i].small == number || naval_pieces[i].great == number)) return naval_knows(known, i);
    return -1;
}

/* What a captain has had: each kind of thing from its own place in the state, and those before it in its line. */
static void case_pieces(void)
{
    static uint8_t state[NAVAL_STATE_BYTES], flags[NAVAL_FLAG_BYTES];
    NavalKnown known, common;
    int i, count = 0;

    naval_known_common(&common);
    for (i = 0; i < 8; i++) state[0x328 + i] = 0xFF;
    naval_pieces_from_state(state, flags, &known);
    CHECK(!memcmp(&known, &common, sizeof known));
    for (i = 0; i < NAVAL_PIECES; i++) count += naval_knows(&common, i);
    CHECK(count > 30 && count < 70);
    CHECK(!known_of(&known, NAVAL_GUN_PIECE, 403) && !known_of(&known, NAVAL_GUN_PIECE, 404) && !known_of(&known, NAVAL_GUN_PIECE, 435));
    put16(state + 0x354 + 430 * 4, 408), state[0x354 + 430 * 4 + 2] = 1; /* in the hold: the large ship's fourth gun */
    put16(state + 0x354 + 431 * 4, 435), state[0x354 + 431 * 4 + 2] = 0; /* none left of it */
    put16(state + 0xC74 + 400 * 4, 493), state[0xC74 + 400 * 4 + 2] = 2; /* the other half's */
    put16(state + 0x1580 + 4, 413);                                      /* mounted */
    put16(state + 0x158A, 452);
    state[2 * 0x5C + 0x2C + 1] = 1 << (9 - 8), state[5 * 0x5C + 0x2C + 4] = 1 << (35 - 32); /* learned: 9 by the third, 35 by the sixth */
    state[4 * 0x5C + 0x2C] = 1 << 5, state[0x328 + 3] = 2, state[0x328 + 4] = 5; /* the third and the sixth have joined, the fifth not */
    set_flag(flags, 0x40F + 21);
    naval_pieces_from_state(state, flags, &known);
    CHECK(known_of(&known, NAVAL_GUN_PIECE, 403) == 1 && known_of(&known, NAVAL_GUN_PIECE, 402) == 1);
    CHECK(!known_of(&known, NAVAL_GUN_PIECE, 404) && !known_of(&known, NAVAL_GUN_PIECE, 435) && !known_of(&known, NAVAL_GUN_PIECE, 423));
    CHECK(known_of(&known, NAVAL_ITEM, 493) == 1 && known_of(&known, NAVAL_ITEM, 491) == 1 && !known_of(&known, NAVAL_ITEM, 495));
    CHECK(known_of(&known, NAVAL_GUN_PIECE, 413) == 1 && known_of(&known, NAVAL_ENGINE, 452) == 1 && !known_of(&known, NAVAL_ENGINE, 453));
    CHECK(known_of(&known, NAVAL_SPELL, 9) == 1 && known_of(&known, NAVAL_SPELL, 7) == 1 && known_of(&known, NAVAL_SPELL, 34) == 1 && !known_of(&known, NAVAL_SPELL, 5) && !known_of(&known, NAVAL_SPELL, 22));
    CHECK(known_of(&known, NAVAL_MATE, 21) == 1 && !known_of(&known, NAVAL_MATE, 20));
    CHECK(known_of(&known, NAVAL_OFFICER_PIECE, 5) == 1 && !known_of(&known, NAVAL_OFFICER_PIECE, 4));
    set_flag(flags, 0x104);
    naval_pieces_from_state(state, flags, &known);
    CHECK(known_of(&known, NAVAL_OFFICER_PIECE, 4) == 1 && known_of(&known, NAVAL_SPELL, 5) == 1);
}

static void case_copies(void)
{
    NavalSave saves[NAVAL_SAVES];
    uint32_t block;
    int copy;

    /* The later copy counts; when it is broken, the other. */
    three_saves();
    memset(directory(1), 0xFF, 64);
    sign();
    CHECK(read_all(saves) == 2);
    directory(1)[100] ^= 1;
    CHECK(read_all(saves) == 3);
    for (block = 1; block < 5; block++) {
        three_saves();
        memset(card + block * BLOCK, 0, BLOCK);
        CHECK(read_all(saves) == 3);
    }
    for (copy = 0; copy < 2; copy++) {
        three_saves();
        memset(card + (1 + copy * 2) * BLOCK, 0x33, 2 * BLOCK);
        CHECK(read_all(saves) == 0);
    }
    three_saves();
    memset(card, 0, BLOCK);
    CHECK(read_all(saves) == 0);
}

static void case_damage(void)
{
    static const int next[] = {0, 4, 5, 256, 0xFFFF};
    NavalSave saves[NAVAL_SAVES];
    uint32_t at;
    unsigned i;
    uint8_t *entry;

    /* Any one byte of the data. */
    three_saves();
    for (at = 0; at < 0x3200; at += 7) {
        file_data(20)[at] ^= 0x10;
        CHECK(read_all(saves) == 2 && saves[0].slot == 6);
        file_data(20)[at] ^= 0x10;
    }
    CHECK(read_all(saves) == 3);
    /* A block chain that leaves the card, or turns back. */
    for (i = 0; i < sizeof next / sizeof next[0]; i++) {
        three_saves();
        put16(map(1) + 20 * 2, (uint32_t)next[i]);
        sign();
        CHECK(read_all(saves) == 2);
        three_saves();
        put16(directory(1) + 3 * 64 + 0x36, (uint32_t)next[i]);
        sign();
        CHECK(read_all(saves) == (next[i] == 5 ? 3 : 2));
    }
    /* Files that are no saves of the game: another's, another length, a name beyond the seven, one never finished. */
    for (i = 0; i < 7; i++) {
        three_saves();
        entry = directory(1) + 3 * 64;
        if (i == 0) entry[0] = 'X';
        if (i == 1) entry[5] = 'Z';
        if (i == 2) put16(entry + 0x38, 2);
        if (i == 3) entry[8 + 13] = '7';
        if (i == 4) entry[8 + 14] = '0';
        if (i == 5) put32(entry + 0x2C, 0xFFFFFFFF);
        if (i == 6) put32(entry + 0x3C, 0xFFFFFFFF);
        sign();
        CHECK(read_all(saves) == 2);
    }
    /* The same number twice counts once. */
    three_saves();
    entry = directory(1) + 9 * 64;
    entry[8 + 13] = '4';
    sign();
    CHECK(read_all(saves) == 2);
    /* Cut short. */
    three_saves();
    for (at = 16 * MEGABIT; at > 0; at -= at > 64 * BLOCK ? 5 * BLOCK : BLOCK / 2) {
        card_bytes = at;
        CHECK(read_all(saves) == (at == 16 * MEGABIT ? 3 : 0));
    }
}

static uint32_t next_random(uint32_t *state)
{
    *state = *state * 1664525u + 1013904223u;
    return *state >> 8;
}

/* Anything at all in the card's tables, with their checksums right: nothing read may reach outside it. */
static void case_noise(void)
{
    NavalSave saves[NAVAL_SAVES];
    uint32_t state = 1;
    int round, i, count, kept = 0;

    for (round = 0; round < 3000; round++) {
        three_saves();
        for (i = 0; i < 1 + round % 40; i++) {
            uint32_t place = BLOCK + next_random(&state) % (4 * BLOCK);

            if (next_random(&state) & 1) place = BLOCK * (1 + (next_random(&state) & 1)) + next_random(&state) % 640;
            card[place] = (uint8_t)next_random(&state);
        }
        sign();
        count = read_all(saves);
        CHECK(count >= 0 && count <= 3);
        for (i = 0; i < count; i++) CHECK(!strcmp(saves[i].captain, "Tester"));
        kept += count;
    }
    printf("  3000 cards, %d saves of 9000 still sound\n", kept);
}

static void show(const NavalSave *saves, int count)
{
    int i, ship;

    for (i = 0; i < count; i++) {
        printf("  %d: %s, level %d, %d:%02d, \"%s\", ships", saves[i].slot, saves[i].captain, saves[i].level,
               saves[i].hours, saves[i].minutes, saves[i].place);
        for (ship = 0; ship < NAVAL_SHIPS; ship++) {
            if (saves[i].ships >> ship & 1) printf(" %d", ship);
        }
        printf("%s; pieces no guest has:", saves[i].ships ? "" : " none");
        for (ship = 1; ship < NAVAL_PIECES; ship++)
            if (naval_knows(&saves[i].pieces, ship) && !naval_pieces[ship].common) printf(" %d/%d", naval_pieces[ship].sort, naval_pieces[ship].small);
        printf("\n");
    }
}

/* A card from a file: what it holds, then the same with each block zeroed in turn, and cut short. */
static int real_card(const char *path)
{
    NavalSave whole[NAVAL_SAVES], saves[NAVAL_SAVES];
    uint8_t kept[BLOCK];
    FILE *file = fopen(path, "rb");
    uint32_t length, block, lost = 0;
    int count, now;

    if (!file) {
        printf("%s: cannot be read\n", path);
        return 0;
    }
    length = (uint32_t)fread(card, 1, MOST_CARD, file);
    fclose(file);
    card_bytes = length;
    count = read_all(whole);
    printf("%s: %d saved games\n", path, count);
    show(whole, count);
    for (block = 0; block < length / BLOCK; block++) {
        memcpy(kept, card + block * BLOCK, BLOCK);
        memset(card + block * BLOCK, 0, BLOCK);
        now = read_all(saves);
        CHECK(now <= count);
        lost += now < count;
        memcpy(card + block * BLOCK, kept, BLOCK);
    }
    card_bytes = length / 2 + 100;
    CHECK(read_all(saves) == 0);
    card_bytes = length;
    CHECK(read_all(saves) == count && !memcmp(saves, whole, (size_t)count * sizeof *saves));
    printf("  a save is lost with %u of its %u blocks zeroed\n", (unsigned)lost, (unsigned)(length / BLOCK));
    return 1;
}

int main(int argc, char **argv)
{
    static const struct {
        const char *name;
        void (*run)(void);
    } cases[] = {{"empty", case_empty}, {"fields", case_fields}, {"ships", case_ships}, {"pieces", case_pieces},
                 {"copies", case_copies}, {"damage", case_damage}, {"noise", case_noise}};
    unsigned i;

    card = malloc(MOST_CARD);
    if (!card) return 1;
    if (argc > 1) {
        for (i = 1; i < (unsigned)argc; i++) failures += !real_card(argv[i]);
    } else {
        for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
            int failed = failures;

            printf("%s\n", cases[i].name);
            cases[i].run();
            if (failures > failed) printf("  FAILED\n");
        }
    }
    printf("%d checks, %d failed\n", checks, failures);
    free(card);
    return failures != 0;
}
