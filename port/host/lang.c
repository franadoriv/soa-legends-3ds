/* The languages of the European disc (SOAL_LANG): English, French, German and Spanish.
 *
 * The European disc's field scripts hold the four languages: each message function and event comes in four copies
 * (MA0090000, MFA0090000, MGA0090000, MSA0090000), and each call is made under a test of the scripts' byte variable
 * 0x57 (0 English, 1 French, 2 Spanish, 3 German), which neither the American scripts nor the game's own code use.
 * Its text is one byte a letter (Windows-1252), drawn from FontData.EU (one group of 112 cells, two letters a cell,
 * for 0x20-0xFF), where the American text is ASCII and Shift-JIS drawn from FontData.US.
 *
 * In one of those languages the port runs the European scripts on the American program: the files of a language pack,
 * made from the player's European disc (tools/3ds/lang_pack.py), are looked for first (SOAL_LANG_DIR, dvd.c), the
 * scripts' variable 0x57 reads as the language (rdt_scriptact.c scptAnarize), and the text is decoded one byte a
 * letter and drawn from FontData.EU (text_font.c). In the American text nothing changes.
 *
 * The language: SOAL_LANG (system, us, en, fr, es, de); by default, or with "system", the console's when it is French,
 * Spanish or German and the pack holds it (port_sys_language: the 3DS's system settings; none on the PC), else the
 * American text. On the 3DS the menu keeps the player's choice in sdmc:/3ds/soal/choices.txt (menu_3ds.c). The
 * pack is read only when its stamp says it is of this program's format (SOAL_LANG_VERSION, port/3ds/data_title.h).
 *
 * The program's own text (names and descriptions of items, spells and ships, menus, the logbook) is the American
 * program's: the European program asks its .sot files for it instead. The pack's text/LANGUAGE.bin says which of the
 * American program's strings to replace by that language's (lang_pack.py): those with room enough are written over,
 * the others are put at the end of memory, where the console's loader leaves the disc's file table (unused here), and
 * the program's words that point at them are made to point there. A string the code names by its address (a label,
 * a format) and too short for its translation is moved too; the places that take the text ask port_text() for it.
 *
 * The pictures with text (menus, the battle's commands, the results, the title, the world map's place names) are the
 * European disc's files of the language, in the pack's folder of the language (port_language_folder) under the American
 * names; the pack's LANGUAGE/aliases.txt pairs the sums of their textures with the American ones', so that the port's
 * additions to an American picture go on the language's (gfx_tex.c gfx_texture_alias). */

#include "port_host.h"
#include "../3ds/data_title.h" /* SOAL_LANG_VERSION: the pack's format */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static const char *const file_names[4] = {"english", "french", "spanish", "german"};
static const char *const codes[6] = {"system", "us", "en", "fr", "es", "de"};       /* by choice + 2 */
static const char *const shown[6] = {"System", "American", "English (EU)", "French", "Spanish", "German"};

/* What SOAL_LANG asks for: PORT_LANGUAGE_SYSTEM (the console's language, also when it is not set), -1 the American
 * text (us), or a language of the pack (en, fr, es, de). */
int port_language_choice(void)
{
    static int choice = -3;
    if (choice == -3) {
        static const char *const names[6][3] = {
            {"system", "auto", ""}, {"us", "american", "none"}, {"en", "english", "0"}, {"fr", "french", "1"},
            {"es", "spanish", "2"}, {"de", "german", "3"}
        };
        const char *value = port_setting("SOAL_LANG", "system");
        int i, j;
        choice = PORT_LANGUAGE_SYSTEM;
        for (i = 0; i < 6; i++) {
            for (j = 0; j < 3; j++) {
                if (strcasecmp(value, names[i][j]) == 0) choice = i - 2, i = j = 6;
            }
        }
        if (i == 6) port_log("SOAL_LANG: \"%s\" is not one of system, us, en, fr, es, de: the console's language", value);
    }
    return choice;
}

/* The language pack's folder (SOAL_LANG_DIR), when it holds a pack of the format this program reads (its stamp,
 * written last by lang_pack.py), else NULL. On the 3DS, lang: is the add-on title soal-lang.cia (sys_3ds.c). */
static int pack_state; /* 0 not looked at, 1 none, 2 of another format, 3 read */

static const char *pack(void)
{
    static int checked;
    static const char *root;
    if (!checked) {
        static const char expected[] = SOAL_LANG_VERSION " ";
        const char *folder = port_setting("SOAL_LANG_DIR", "build/lang/files");
        char path[512], stamp[64] = "";
        FILE *file;
        checked = 1;
        snprintf(path, sizeof path, "%s/stamp", folder);
        file = fopen(path, "rb");
        pack_state = 1;
        if (!file) {
            port_log("languages: no pack in %s: the American text only", folder);
            return NULL;
        }
        if (!fgets(stamp, sizeof stamp, file)) stamp[0] = '\0';
        fclose(file);
        if (strncmp(stamp, expected, sizeof expected - 1) != 0) {
            stamp[strcspn(stamp, " \r\n")] = '\0';
            port_log("languages: the pack in %s is of format %s, this program reads format " SOAL_LANG_VERSION
                     ": make it again (lang_pack.py, or soal-lang.cia of this release)", folder, stamp);
            pack_state = 2;
            return NULL;
        }
        pack_state = 3;
        root = folder;
        port_log("languages: the pack in %s", root);
    }
    return root;
}

/* Whether a language pack is there and of this program's format: 1 yes, 0 none, -1 one of another format. */
int port_language_pack(void)
{
    pack();
    return pack_state == 3 ? 1 : pack_state == 2 ? -1 : 0;
}

/* Whether the pack holds this language (0 English, 1 French, 2 Spanish, 3 German). */
int port_language_available(int language)
{
    static signed char known[4] = {-1, -1, -1, -1};
    if (language < 0 || language > 3) return 0;
    if (known[language] < 0) {
        char path[512];
        FILE *file = NULL;
        if (pack()) {
            snprintf(path, sizeof path, "%s/text/%s.bin", pack(), file_names[language]);
            file = fopen(path, "rb");
        }
        known[language] = file != NULL;
        if (file) fclose(file);
    }
    return known[language];
}

/* The language a choice gives now: the console's for PORT_LANGUAGE_SYSTEM (port_sys_language: French, Spanish or
 * German; any other is the American text), and the American text for a language the pack does not hold. */
int port_language_resolve(int choice)
{
    int language = choice == PORT_LANGUAGE_SYSTEM ? port_sys_language() : choice;
    return language >= 0 && port_language_available(language) ? language : -1;
}

const char *port_language_code(int choice)
{
    return choice >= -2 && choice <= 3 ? codes[choice + 2] : "system";
}

const char *port_language_shown(int choice)
{
    return choice >= -2 && choice <= 3 ? shown[choice + 2] : "?";
}

/* The language of the European scripts for this run: 0 English, 1 French, 2 Spanish, 3 German; -1 for the American
 * text. Chosen once, at the first question: the scripts, the font and the program's text follow it from the start. */
int port_language(void)
{
    static int language = -2;
    if (language == -2) {
        int choice = port_language_choice();
        language = port_language_resolve(choice);
        if (language >= 0) {
            port_log("language: %s (asked: %s), the European scripts from %s", shown[language + 2], codes[choice + 2],
                     pack());
        } else if (choice >= 0) {
            port_log("language: %s asked, not in the pack: the American text", shown[choice + 2]);
        } else if (choice == PORT_LANGUAGE_SYSTEM && port_sys_language() >= 0) {
            port_log("language: the console's, %s, not in the pack: the American text", shown[port_sys_language() + 2]);
        }
    }
    return language;
}

/* The text is one byte a letter (the European disc's), not ASCII and Shift-JIS. */
int port_text_single_byte(void)
{
    return port_language() >= 0;
}

/* The folder of the language pack, looked for before the disc; NULL for the American text. */
const char *port_language_root(void)
{
    return port_language() >= 0 ? pack() : NULL;
}

/* The folder of the language's own files in the pack (the pictures with text, under the American disc's names), looked
 * for before the pack's other files; NULL for the American text. */
const char *port_language_folder(void)
{
    static char folder[512];
    if (port_language() < 0) return NULL;
    if (!folder[0]) snprintf(folder, sizeof folder, "%s/%s", port_language_root(), file_names[port_language()]);
    return folder;
}

/* The American strings moved for being too short for their translation, by address, and where they went. */
#define MOVED_MOST 256
static uint32_t moved_from[MOVED_MOST], moved_to[MOVED_MOST];
static int moved_count;

static void add_moved(uint32_t from, uint32_t to)
{
    int i;
    if (moved_count == MOVED_MOST) {
        port_log("language: more than %d strings moved for their length: the rest left in English", MOVED_MOST);
        return;
    }
    for (i = moved_count; i > 0 && moved_from[i - 1] > from; i--) { /* kept sorted */
        moved_from[i] = moved_from[i - 1], moved_to[i] = moved_to[i - 1];
    }
    moved_from[i] = from, moved_to[i] = to;
    moved_count++;
}

/* The text of the program at `text` in the chosen language: where a string too short for its translation went, or
 * `text` itself. Asked by the places that take text (text_font.c, the formats of vsprintf, itemGetName). */
const void *port_text(const void *text)
{
    uint32_t address = (uint32_t)(uintptr_t)text;
    int low = 0, high = moved_count - 1;
    while (low <= high) {
        int middle = (low + high) / 2;
        if (moved_from[middle] == address) return (const void *)(uintptr_t)moved_to[middle];
        if (moved_from[middle] < address) low = middle + 1;
        else high = middle - 1;
    }
    return text;
}

static int in_memory(uint32_t address, uint32_t size)
{
    address = GUEST_ADDR(address);
    return address >= GUEST_RAM_BASE && size <= GUEST_RAM_SIZE && address - GUEST_RAM_BASE <= GUEST_RAM_SIZE - size;
}

/* After the program is loaded: replace its text by the chosen language's (text/LANGUAGE.bin of the pack). */
void port_language_text(void)
{
    char path[1024];
    FILE *file;
    uint8_t *data, *p, *end;
    long size;
    uint32_t writes, strings, i, j, total = 0, at, top = GUEST_RAM_BASE + GUEST_RAM_SIZE;

    if (port_language() < 0) return;
    snprintf(path, sizeof path, "%s/text/%s.bin", port_language_root(), file_names[port_language()]);
    file = fopen(path, "rb");
    if (!file) {
        port_log("language: no %s: the program's own text stays American", path);
        return;
    }
    fseek(file, 0, SEEK_END);
    size = ftell(file);
    fseek(file, 0, SEEK_SET);
    data = malloc(size > 0 ? (size_t)size : 1);
    if (!data || size < 16 || fread(data, 1, (size_t)size, file) != (size_t)size || memcmp(data, "SOLT", 4) != 0 ||
        be32(data + 4) != 1) {
        port_log("language: %s is not a text file of version 1: the program's own text stays American", path);
        fclose(file);
        free(data);
        return;
    }
    fclose(file);
    end = data + size;
    writes = be32(data + 8), strings = be32(data + 12);

    /* the strings' room first: they go at the end of memory, and the arena ends below them */
    p = data + 16;
    for (i = 0; i < writes && p + 8 <= end; i++) p += 8 + ((be32(p + 4) + 3) & ~3u);
    for (i = 0; i < strings && p + 8 <= end; i++) {
        uint32_t length = be32(p), slots = be32(p + 4);
        total += (length + 3) & ~3u;
        p += 8 + slots * 4 + ((length + 3) & ~3u);
    }
    if (p > end || total > GUEST_RAM_SIZE / 4) {
        port_log("language: %s is cut short or damaged: the program's own text stays American", path);
        free(data);
        return;
    }
    at = (top - total) & ~0x1Fu;
    if (at < port_arena_hi) {
        port_log("language: the text takes %u KB of the arena", (unsigned)((port_arena_hi - at + 1023) / 1024));
        port_arena_hi = at;
    }

    p = data + 16;
    for (i = 0; i < writes; i++) {
        uint32_t address = be32(p), length = be32(p + 4);
        if (in_memory(address, length)) memcpy(GUEST_PTR(address), p + 8, length);
        p += 8 + ((length + 3) & ~3u);
    }
    for (i = 0; i < strings; i++) {
        uint32_t length = be32(p), slots = be32(p + 4);
        const uint8_t *text = p + 8 + slots * 4;
        memcpy(GUEST_PTR(at), text, length);
        for (j = 0; j < slots; j++) {
            uint32_t slot = be32(p + 8 + j * 4);
            if (slot & 1) add_moved(GUEST_ADDR(slot & ~1u), at);
            else if (in_memory(slot, 4)) put_be32(GUEST_PTR(slot), at);
        }
        at += (length + 3) & ~3u;
        p += 8 + slots * 4 + ((length + 3) & ~3u);
    }
    port_log("language: the program's text in %s: %u strings written over, %u moved (%u bytes, %d for their length)",
             file_names[port_language()], (unsigned)writes, (unsigned)strings, (unsigned)total, moved_count);
    free(data);
}
