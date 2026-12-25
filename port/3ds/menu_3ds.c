/* The port's menu on the 3DS: the Captain's Quarters.
 *
 * A panel on the top screen over the last picture (screens_3ds.c), opened by L, R and START together and closed by
 * them or, from its first page, by B. While it is open the game waits: the drawing thread and the GPU finish what they
 * have, the sound stops where it is, and nothing runs on the game's thread but the menu. After it closes the game gets
 * no buttons until every button is let go. Up and down pick a row, left and right (or A) change it. The buttons the PC
 * holds (remote.py press) work it too: their clock goes on while the game waits.
 *
 * Its first page holds the port's settings. The language (port/host/lang.c), the two bottom maps (the field's minimap
 * and the chart in flight, each on or off), the first person (Y on foot: walking, or only looking as in the original,
 * port_first_person.h), the random encounters' multipliers and the cheats are kept for later starts
 * (sdmc:/3ds/soal/choices.txt). The language: the console's, the American text, or one of the language pack's. The game
 * takes it from the start (its scripts, font and text), so a new one asks for a restart: X starts the program again in
 * it, else the next start has it. The multipliers (port/host/debug.c), one for the field and one for the sky map, 0.0x
 * to 3.0x by quarters, act at once.
 *
 * Its last row opens the page of the cheats (port_cheats.h): those that stay on until they are turned off, then the
 * gifts, given at once by A and kept in the save, which wait until the party walks or flies with no menu open. B goes
 * back to the first page.
 *
 * The menu speaks the language the game runs in (words, below). */
#include <3ds.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_host.h"
#include "bottom_map.h"
#include "menu_3ds.h"
#include "naval_battle.h"
#include "port_cheats.h"
#include "port_first_person.h"

#define MENU_KEYS (KEY_L | KEY_R | KEY_START)
#define BUTTON_KEYS (KEY_A | KEY_B | KEY_X | KEY_Y | KEY_L | KEY_R | KEY_ZL | KEY_ZR | KEY_START | KEY_SELECT | KEY_DUP | KEY_DDOWN | KEY_DLEFT | KEY_DRIGHT)

int gfx_pica_wide(int on); /* gfx_pica.c */
int gfx_pica_wide_now(void);
void gfx_pica_picture_width(int width);
int gfx_pica_picture_width_now(void);
int gfx_pica_quiet(void);
int port_font_on(void); /* port/host/font_port.c: the port's letters (1) or the game's */
void port_font_set(int on);
void gfx_fifo_drain(void); /* port/host/gfx_fifo.c */
extern int port_3ds_fps;   /* screens_3ds.c: the frames a second shown */
void port_3ds_remote_pad(PortPad *pad); /* remote_3ds.c */
void port_3ds_remote_pause(void);
const char *port_3ds_remote_where(void);
int port_3ds_remote_wants_restart(void);
int port_3ds_restart_self(void);
void port_3ds_poll_apt(void); /* sys_3ds.c */
int port_3ds_keep_choice(const char *name, const char *value);

/* -- the words --------------------------------------------------------------------------------------- */

/* English (the American text's too), French, Spanish, German. A row's label and value have PORT_MENU_LETTERS letters
 * between them, a line at the foot 40; the title 20. */
enum {
    SAY_TITLE, SAY_CHEATS, SAY_HELP, SAY_HELP_CHEAT, SAY_HELP_GIFT, SAY_RESTART,
    SAY_LANGUAGE, SAY_RESOLUTION, SAY_FONT, SAY_WIDTH, SAY_FPS, SAY_MAP_FIELD, SAY_MAP_SKY, SAY_VIEW, SAY_FIELD, SAY_SKY,
    SAY_WALKING, SAY_ON, SAY_OFF, SAY_ORIGINAL, SAY_ALL, SAY_SYSTEM, SAY_NONE, SAY_SOME, SAY_DONE,
    SAY_AMERICAN, SAY_ENGLISH, SAY_FRENCH, SAY_SPANISH, SAY_GERMAN,
    SAY_CHEAT, /* PORT_CHEATS of them, then the rewards */
    SAY_REWARDS = SAY_CHEAT + PORT_CHEATS,
    SAY_GIFT, /* PORT_GIFTS */
    SAY_CHEAT_NOTE = SAY_GIFT + PORT_GIFTS,
    SAY_REWARDS_NOTE = SAY_CHEAT_NOTE + PORT_CHEATS,
    SAY_GIFT_NOTE,
    SAY_NOT_NOW = SAY_GIFT_NOTE + PORT_GIFTS,
    SAY_NOT_IN_MATCH,
    SAYINGS
};

static const char *const words[SAYINGS][4] = {
    [SAY_TITLE] = {"Captain's Quarters", "Cabine du capitaine", "Camarote del capitán", "Kapitänskajüte"},
    [SAY_CHEATS] = {"Cheats", "Triches", "Trucos", "Cheats"},
    [SAY_HELP] = {"D-pad: choose  A: change  B: close", "Croix : choisir  A : changer  B : fermer",
                  "Cruz: elegir  A: cambiar  B: cerrar", "Kreuz: wählen  A: ändern  B: schließen"},
    [SAY_HELP_CHEAT] = {"D-pad: choose  A: change  B: back", "Croix : choisir  A : changer  B : retour",
                        "Cruz: elegir  A: cambiar  B: atrás", "Kreuz: wählen  A: ändern  B: zurück"},
    [SAY_HELP_GIFT] = {"A: give (your save keeps it)  B: back", "A : donner (sauvegardé)  B : retour",
                       "A: dar (queda en la partida)  B: atrás", "A: geben (im Spielstand)  B: zurück"},
    [SAY_RESTART] = {"X: restart in %s now", "X : redémarrer en %s", "X: reiniciar en %s", "X: neu starten auf %s"},
    [SAY_LANGUAGE] = {"Language", "Langue", "Idioma", "Sprache"},
    [SAY_RESOLUTION] = {"Resolution", "Résolution", "Resolución", "Auflösung"},
    [SAY_FONT] = {"Font", "Police", "Letra", "Schrift"},
    [SAY_WIDTH] = {"Picture width", "Largeur de l'image", "Ancho de la imagen", "Bildbreite"},
    [SAY_FPS] = {"FPS counter", "Compteur d'images/s", "Contador de FPS", "FPS-Anzeige"},
    [SAY_MAP_FIELD] = {"Bottom map (field)", "Carte en bas (à pied)", "Mapa abajo (a pie)", "Karte unten (zu Fuß)"},
    [SAY_MAP_SKY] = {"Bottom map (sky)", "Carte en bas (ciel)", "Mapa abajo (cielo)", "Karte unten (Himmel)"},
    [SAY_VIEW] = {"First person (Y)", "Vue subjective (Y)", "Primera persona (Y)", "Ego-Ansicht (Y)"},
    [SAY_FIELD] = {"Encounters (field)", "Rencontres (à pied)", "Encuentros (a pie)", "Zufallskämpfe (zu Fuß)"},
    [SAY_SKY] = {"Encounters (sky)", "Rencontres (ciel)", "Encuentros (cielo)", "Zufallskämpfe (Himmel)"},
    [SAY_WALKING] = {"walking", "en marchant", "andando", "im Gehen"},
    [SAY_ON] = {"on", "oui", "sí", "an"},
    [SAY_OFF] = {"off", "non", "no", "aus"},
    [SAY_ORIGINAL] = {"original", "originale", "original", "original"},
    [SAY_ALL] = {"all", "tout", "todo", "ganz"},
    [SAY_SYSTEM] = {"System: %s", "Système : %s", "Consola: %s", "System: %s"},
    [SAY_NONE] = {"none", "aucune", "ninguno", "keine"},
    [SAY_SOME] = {"%d on", "%d actives", "%d activos", "%d aktiv"},
    [SAY_DONE] = {"given", "donné", "hecho", "fertig"},
    [SAY_AMERICAN] = {"American", "américain", "americano", "Amerikanisch"},
    [SAY_ENGLISH] = {"English (EU)", "anglais (UE)", "inglés (UE)", "Englisch (EU)"},
    [SAY_FRENCH] = {"French", "français", "francés", "Französisch"},
    [SAY_SPANISH] = {"Spanish", "espagnol", "español", "Spanisch"},
    [SAY_GERMAN] = {"German", "allemand", "alemán", "Deutsch"},

    [SAY_CHEAT + PORT_CHEAT_HEALTH] = {"Endless health", "PV illimités", "Vida infinita", "Endlose HP"},
    [SAY_CHEAT + PORT_CHEAT_MAGIC] = {"Endless magic", "PM illimités", "Magia infinita", "Endlose MP"},
    [SAY_CHEAT + PORT_CHEAT_SPIRIT] = {"Full spirit", "Esprit au maximum", "Espíritu al máximo", "Voller Spirit"},
    [SAY_CHEAT + PORT_CHEAT_DAMAGE] = {"9999 damage", "9999 de dégâts", "9999 de daño", "9999 Schaden"},
    [SAY_REWARDS] = {"Battle rewards", "Gains des combats", "Recompensas", "Kampfgewinne"},
    [SAY_GIFT + PORT_GIFT_HEAL] = {"Heal everyone", "Tout soigner", "Curar a todos", "Alle heilen"},
    [SAY_GIFT + PORT_GIFT_GOLD] = {"Gold", "Or", "Oro", "Gold"},
    [SAY_GIFT + PORT_GIFT_LEVEL] = {"Party's level", "Niveau de l'équipe", "Nivel del grupo", "Stufe der Gruppe"},
    [SAY_GIFT + PORT_GIFT_SPELLS] = {"All the magic", "Toute la magie", "Toda la magia", "Alle Zauber"},
    [SAY_GIFT + PORT_GIFT_BERRIES] = {"Moonberries", "Baiesdelune", "Moonberries", "Moonberries"},
    [SAY_GIFT + PORT_GIFT_ITEMS] = {"All the items", "Tous les objets", "Todos los objetos", "Alle Gegenstände"},
    [SAY_GIFT + PORT_GIFT_GEAR] = {"All the equipment", "Tout l'équipement", "Todo el equipo", "Ganze Ausrüstung"},
    [SAY_GIFT + PORT_GIFT_RANK] = {"Rank", "Rang", "Rango", "Rang"},

    [SAY_CHEAT_NOTE + PORT_CHEAT_HEALTH] = {"The party and the ship take no damage", "Ni l'équipe ni le navire ne souffrent",
                                            "Ni el grupo ni el barco pierden vida", "Gruppe und Schiff verlieren keine HP"},
    [SAY_CHEAT_NOTE + PORT_CHEAT_MAGIC] = {"Spells take no magic points", "Les sorts ne coûtent aucun PM",
                                           "Los hechizos no gastan PM", "Zauber kosten keine MP"},
    [SAY_CHEAT_NOTE + PORT_CHEAT_SPIRIT] = {"Full at the start of every turn", "Plein au début de chaque tour",
                                            "Lleno al empezar cada turno", "Voll zu Beginn jeder Runde"},
    [SAY_CHEAT_NOTE + PORT_CHEAT_DAMAGE] = {"Every blow that lands, the ship's too", "Chaque coup au but, au navire aussi",
                                            "Cada golpe que acierta, también el barco", "Jeder Treffer, auch der des Schiffs"},
    [SAY_REWARDS_NOTE] = {"Experience and gold of each battle", "Expérience et or de chaque combat",
                          "Experiencia y oro de cada combate", "Erfahrung und Gold jedes Kampfes"},
    [SAY_GIFT_NOTE + PORT_GIFT_HEAL] = {"Health, magic and the ship's hull", "PV, PM et la coque du navire",
                                        "Vida, magia y el casco del barco", "HP, MP und der Schiffsrumpf"},
    [SAY_GIFT_NOTE + PORT_GIFT_GOLD] = {"100,000 more each time", "100 000 de plus à chaque fois",
                                        "100.000 más cada vez", "Jedes Mal 100.000 mehr"},
    [SAY_GIFT_NOTE + PORT_GIFT_LEVEL] = {"One more level for the party", "Un niveau de plus pour l'équipe",
                                         "Un nivel más para el grupo", "Eine Stufe mehr für die Gruppe"},
    [SAY_GIFT_NOTE + PORT_GIFT_SPELLS] = {"The six moons at their highest rank", "Les six lunes à leur plus haut rang",
                                          "Las seis lunas a su rango más alto", "Die sechs Monde auf höchster Stufe"},
    [SAY_GIFT_NOTE + PORT_GIFT_BERRIES] = {"99, to learn the S.Moves with", "99, pour apprendre les Super Att.",
                                           "99, para aprender los Súper M.", "99, um die S-Züge zu lernen"},
    [SAY_GIFT_NOTE + PORT_GIFT_ITEMS] = {"99 of each, the ship's too", "99 de chaque, ceux du navire aussi",
                                         "99 de cada uno, también los del barco", "Je 99, auch die des Schiffs"},
    [SAY_GIFT_NOTE + PORT_GIFT_GEAR] = {"One of each, the ship's too", "Un de chaque, celui du navire aussi",
                                        "Uno de cada, también el del barco", "Je eins, auch für das Schiff"},
    [SAY_GIFT_NOTE + PORT_GIFT_RANK] = {"The captain's fame at its highest", "La renommée du capitaine au maximum",
                                        "La fama del capitán, al máximo", "Der höchste Ruhm des Kapitäns"},
    [SAY_NOT_NOW] = {"Not now: only while walking or flying", "Pas maintenant : à pied ou en vol",
                     "Ahora no: solo andando o volando", "Nicht jetzt: nur zu Fuß oder im Flug"},
    [SAY_NOT_IN_MATCH] = {"Cheats do nothing in Naval Battles", "Sans effet dans les batailles navales",
                          "En las batallas navales no hacen nada", "In den Seeschlachten ohne Wirkung"},
};

static const char *say(int what)
{
    int language = port_language();
    return words[what][language < 0 ? 0 : language];
}

/* -- the pages --------------------------------------------------------------------------------------- */

enum { MENU_LANGUAGE, MENU_RESOLUTION, MENU_FONT, MENU_WIDTH, MENU_FPS, MENU_MAP_FIELD, MENU_MAP_SKY, MENU_VIEW, MENU_FIELD, MENU_SKY,
       MENU_CHEATS, MENU_ITEMS };
enum { CHEATS_REWARDS = PORT_CHEATS, CHEATS_GIFTS, CHEATS_ITEMS = CHEATS_GIFTS + PORT_GIFTS };
enum { VALUE_ROOM = 48 };

static int item, cheat;  /* the row picked in each page */
static int in_cheats;    /* the page shown */
static uint32_t given;   /* the gifts given since the menu was opened, a bit each */
static int quiet;        /* the game gets no buttons until they are let go */
static int language = -3; /* the language chosen (lang.c's choices), once read */

/* Whether the pack holds any language: without one, the language's row cannot change. */
static int languages_any(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (port_language_available(i)) return 1;
    }
    return 0;
}

/* The language chosen differs from the one the game runs in: it needs a restart. */
static int language_pending(void)
{
    return language != -3 && port_language_resolve(language) != port_language();
}

/* A language's name in the menu's own (-1 the American text, then lang.c's). */
static const char *language_name(int which) { return say(SAY_AMERICAN + which + 1); }

static void page_settings(void)
{
    static const uint8_t labels_say[MENU_ITEMS] = {SAY_LANGUAGE, SAY_RESOLUTION, SAY_FONT, SAY_WIDTH, SAY_FPS,
                                                   SAY_MAP_FIELD, SAY_MAP_SKY, SAY_VIEW, SAY_FIELD, SAY_SKY, SAY_CHEATS};
    char width[VALUE_ROOM], note[64], spoken[VALUE_ROOM], field[16], sky[16], cheats[VALUE_ROOM];
    const char *labels[MENU_ITEMS], *values[MENU_ITEMS];
    int w = gfx_pica_picture_width_now(), count = port_cheats_count(), i;
    PortMenuPage page = {say(SAY_TITLE), labels, values, MENU_ITEMS, item, 0, say(SAY_HELP), NULL};

    for (i = 0; i < MENU_ITEMS; i++) labels[i] = say(labels_say[i]);
    if (language == -3) language = port_language_choice();
    if (!languages_any()) {
        snprintf(spoken, sizeof spoken, port_language_pack() < 0 ? "American (old pack)" : "American (no pack)");
    } else if (language == PORT_LANGUAGE_SYSTEM) {
        snprintf(spoken, sizeof spoken, say(SAY_SYSTEM), language_name(port_language_resolve(language)));
    } else {
        snprintf(spoken, sizeof spoken, "%s", language_name(language));
    }
    values[MENU_LANGUAGE] = spoken;
    values[MENU_RESOLUTION] = gfx_pica_wide_now() ? "800x240" : "400x240";
    values[MENU_FONT] = port_font_on() ? "3DS" : say(SAY_ORIGINAL);
    if (w == 400) snprintf(width, sizeof width, "%d (%s)", w, say(SAY_ALL));
    else snprintf(width, sizeof width, "%d%s", w, w == 320 ? " (4:3)" : "");
    values[MENU_WIDTH] = width;
    values[MENU_FPS] = say(port_3ds_fps > 0 ? SAY_ON : SAY_OFF);
    values[MENU_MAP_FIELD] = say(port_minimap_enabled() ? SAY_ON : SAY_OFF);
    values[MENU_MAP_SKY] = say(port_bottom_enabled() ? SAY_ON : SAY_OFF);
    values[MENU_VIEW] = say(port_first_person() ? SAY_WALKING : SAY_ORIGINAL);
    snprintf(field, sizeof field, "%s", port_encounter_shown(port_encounter_quarters(0)));
    snprintf(sky, sizeof sky, "%s", port_encounter_shown(port_encounter_quarters(1)));
    values[MENU_FIELD] = field;
    values[MENU_SKY] = sky;
    snprintf(cheats, sizeof cheats - 4, count ? say(SAY_SOME) : say(SAY_NONE), count);
    strcat(cheats, " ►");
    values[MENU_CHEATS] = cheats;
    if (language_pending()) {
        snprintf(note, sizeof note, say(SAY_RESTART), language_name(port_language_resolve(language)));
        page.note = note;
    } else if (port_3ds_remote_where()) {
        snprintf(note, sizeof note, "remote %s", port_3ds_remote_where());
        page.note = note;
    }
    port_3ds_modal_draw(&page);
}

/* A figure with its thousands apart, as the language writes them. */
static void grouped(char *out, size_t size, int figure)
{
    static const char *const apart[4] = {",", " ", ".", "."};
    const char *mark = apart[port_language() < 0 ? 0 : port_language()];

    if (figure >= 1000000) snprintf(out, size, "%d%s%03d%s%03d", figure / 1000000, mark, figure / 1000 % 1000, mark, figure % 1000);
    else if (figure >= 1000) snprintf(out, size, "%d%s%03d", figure / 1000, mark, figure % 1000);
    else snprintf(out, size, "%d", figure);
}

/* The game's text (Windows-1252 with a European disc's, else plain letters) as the panel's UTF-8, cut to `most` letters. */
static void from_game(char *out, const char *text, int most)
{
    for (; *text && most > 0; text++, most--) {
        unsigned char c = (unsigned char)*text;
        if (c == 0x92) c = '\'';
        if (c < 0x80) *out++ = (char)c;
        else *out++ = (char)(0xC0 | c >> 6), *out++ = (char)(0x80 | (c & 0x3F));
    }
    *out = '\0';
}

static void page_cheats(void)
{
    char figures[PORT_GIFTS][VALUE_ROOM], rewards[16];
    const char *labels[CHEATS_ITEMS], *values[CHEATS_ITEMS];
    int ready = port_gifts_ready(), i;
    PortMenuPage page = {say(SAY_CHEATS), labels, values, CHEATS_ITEMS, cheat, 0, NULL, NULL};

    for (i = 0; i < PORT_CHEATS; i++) {
        labels[i] = say(SAY_CHEAT + i);
        values[i] = say(port_cheat_chosen(i) ? SAY_ON : SAY_OFF);
    }
    snprintf(rewards, sizeof rewards, "%dx", port_cheat_rewards_chosen());
    labels[CHEATS_REWARDS] = say(SAY_REWARDS);
    values[CHEATS_REWARDS] = rewards;
    for (i = 0; i < PORT_GIFTS; i++) {
        int shown = port_gift_shown(i);
        labels[CHEATS_GIFTS + i] = say(SAY_GIFT + i);
        if (shown >= 0) grouped(figures[i], sizeof figures[i], shown);
        else if (i == PORT_GIFT_RANK) from_game(figures[i], port_gift_rank(), PORT_MENU_LETTERS - 2 - port_3ds_letters(say(SAY_GIFT + i)));
        else snprintf(figures[i], sizeof figures[i], "%s", given >> i & 1 ? say(SAY_DONE) : "");
        values[CHEATS_GIFTS + i] = figures[i];
        if (!ready) page.dimmed |= 1u << (CHEATS_GIFTS + i);
    }
    page.help = say(cheat < CHEATS_GIFTS ? SAY_HELP_CHEAT : SAY_HELP_GIFT);
    if (port_naval_scene()) page.note = say(SAY_NOT_IN_MATCH);
    else if (cheat < CHEATS_GIFTS) page.note = say(SAY_CHEAT_NOTE + cheat); /* the rewards' follows them */
    else page.note = say(ready ? SAY_GIFT_NOTE + cheat - CHEATS_GIFTS : SAY_NOT_NOW);
    port_3ds_modal_draw(&page);
}

static void draw(void)
{
    if (in_cheats) page_cheats();
    else page_settings();
}

static void change_setting(int step)
{
    if (item == MENU_LANGUAGE) {
        int choice = language, i;
        if (!languages_any()) return;
        for (i = 0; i < 6; i++) { /* the console's, American, then the pack's languages, round */
            choice = (choice + 2 + 6 + step) % 6 - 2;
            if (choice < 0 || port_language_available(choice)) break;
        }
        language = choice;
        port_3ds_keep_choice("SOAL_LANG", port_language_code(choice));
        port_log("menu: the language %s (%s), kept for later starts", port_language_code(choice),
                 port_language_shown(port_language_resolve(choice)));
    } else if (item == MENU_RESOLUTION) {
        int on = gfx_pica_wide(!gfx_pica_wide_now());
        port_log("menu: the top screen %s", on ? "800 pixels wide" : "400 pixels wide");
    } else if (item == MENU_FONT) {
        port_font_set(!port_font_on());
        port_log("menu: the %s letters", port_font_on() ? "port's own" : "game's own");
    } else if (item == MENU_WIDTH) {
        int width = gfx_pica_picture_width_now() + 10 * step;
        if (width > 400) width = 320; /* A goes round */
        gfx_pica_picture_width(width);
        port_log("menu: the picture %d pixels wide", gfx_pica_picture_width_now());
    } else if (item == MENU_MAP_FIELD) {
        port_minimap_enable(!port_minimap_enabled());
        port_3ds_keep_choice("SOAL_BOTTOM_MINIMAP", port_minimap_enabled() ? "1" : "0");
        port_log("menu: the field's minimap %s, kept for later starts",
                 port_minimap_enabled() ? "on the bottom screen" : "on the top screen");
    } else if (item == MENU_MAP_SKY) {
        port_bottom_enable(!port_bottom_enabled());
        port_3ds_keep_choice("SOAL_BOTTOM_MAP", port_bottom_enabled() ? "1" : "0");
        port_log("menu: the chart in flight %s, kept for later starts",
                 port_bottom_enabled() ? "on the bottom screen" : "off (the game's map)");
    } else if (item == MENU_VIEW) {
        port_first_person_set(!port_first_person());
        port_3ds_keep_choice("SOAL_FIRST_PERSON", port_first_person() ? "1" : "0");
        port_log("menu: first person %s, kept for later starts", port_first_person() ? "walking" : "as in the original");
    } else if (item == MENU_FPS) {
        port_3ds_fps = port_3ds_fps <= 0;
        port_log("menu: the frames a second %s", port_3ds_fps ? "shown" : "hidden");
    } else if (item == MENU_FIELD || item == MENU_SKY) {
        int sky = item == MENU_SKY, quarters = port_encounter_quarters(sky) + step;
        char value[16];
        if (quarters > PORT_ENCOUNTER_MOST) quarters = 0; /* round both ways */
        if (quarters < 0) quarters = PORT_ENCOUNTER_MOST;
        port_encounter_set_quarters(sky, quarters);
        snprintf(value, sizeof value, "%s", port_encounter_shown(quarters));
        value[strcspn(value, "x")] = '\0';
        port_3ds_keep_choice(sky ? "SOAL_ENCOUNTERS_SKY" : "SOAL_ENCOUNTERS_FIELD", value);
        port_log("menu: random encounters %s %sx, kept for later starts", sky ? "on the sky map" : "in the field", value);
    } else if (item == MENU_CHEATS && step > 0) {
        in_cheats = 1;
        port_log("menu: the cheats");
    }
}

/* `step` -1 left, 1 right, 0 A. Only A gives. */
static void change_cheat(int step)
{
    if (cheat < CHEATS_GIFTS) {
        if (cheat == CHEATS_REWARDS) port_cheat_choose_rewards(step < 0 ? -1 : 1);
        else port_cheat_choose(cheat, !port_cheat_chosen(cheat));
        port_3ds_keep_choice("SOAL_CHEATS", port_cheats_kept());
    } else if (step == 0 && port_gift(cheat - CHEATS_GIFTS)) {
        given |= 1u << (cheat - CHEATS_GIFTS);
    }
}

/* -- its run ------------------------------------------------------------------------------------------ */

/* Whether holding the key repeats it: the arrows up and down, and A where a gift adds a little each time. */
static int repeats(u32 key)
{
    if (key == KEY_A) return in_cheats && (cheat == CHEATS_GIFTS + PORT_GIFT_GOLD || cheat == CHEATS_GIFTS + PORT_GIFT_LEVEL);
    return 1;
}

/* The menu, the game waiting, until it is closed. `last`: the keys held when it was opened. */
static void run(u32 last)
{
    enum { REPEAT_AFTER = 30, REPEAT_EVERY = 5 }; /* refreshes */
    int eyes, held = 0;

    gfx_fifo_drain();
    eyes = gfx_pica_quiet();
    if (!port_3ds_modal_begin(eyes)) {
        port_log("menu: no memory for it, or the top screen is not BGR8");
        return;
    }
    port_bottom_suspend();
    port_3ds_hold(1);
    port_log("menu: open at retrace %u, the game waiting", port_frame);
    in_cheats = 0;
    given = 0;
    draw();
    for (;;) {
        static const u32 repeated[] = {KEY_DUP, KEY_DDOWN, KEY_A};
        PortPad remote;
        u32 keys, down;
        int changed = 0, i;

        gspWaitForVBlank();
        port_3ds_remote_pause();
        port_3ds_poll_apt();
        if (port_3ds_remote_wants_restart()) {
            port_log("restarting, as the PC asked (remote.py), from the menu");
            port_3ds_bottom_stop();
            exit(5);
        }
        hidScanInput();
        memset(&remote, 0, sizeof remote);
        port_3ds_remote_pad(&remote);
        keys = hidKeysHeld() | port_3ds_keys_of(remote.buttons);
        down = keys & ~last;
        held = keys == last && (keys & (KEY_DUP | KEY_DDOWN | KEY_A)) ? held + 1 : 0;
        last = keys;
        if (held >= REPEAT_AFTER) {
            held -= REPEAT_EVERY;
            for (i = 0; i < 3; i++) {
                if ((keys & repeated[i]) && repeats(repeated[i])) down |= repeated[i];
            }
        }
        if ((keys & (KEY_START | KEY_SELECT)) == (KEY_START | KEY_SELECT)) {
            port_log("stopped by SELECT and START in the menu");
            port_3ds_bottom_stop();
            exit(4);
        }
        if ((keys & MENU_KEYS) == MENU_KEYS && (down & MENU_KEYS)) break;
        if (down & KEY_B) {
            if (!in_cheats) break;
            in_cheats = 0;
            changed = 1;
        } else if ((down & KEY_X) && !in_cheats && language_pending()) {
            port_log("menu: restarting in %s", port_language_shown(port_language_resolve(language)));
            if (port_3ds_restart_self()) {
                port_3ds_bottom_stop();
                exit(5);
            }
        } else if (down & (KEY_DUP | KEY_DDOWN)) {
            int *row = in_cheats ? &cheat : &item, count = in_cheats ? CHEATS_ITEMS : MENU_ITEMS;
            *row = (*row + (down & KEY_DUP ? count - 1 : 1)) % count;
            changed = 1;
        } else if (down & (KEY_DLEFT | KEY_DRIGHT | KEY_A)) {
            int step = down & KEY_DLEFT ? -1 : 1;
            if (in_cheats) change_cheat(down & KEY_A ? 0 : step);
            else change_setting(step);
            changed = 1;
        }
        if (changed) draw();
    }
    port_3ds_modal_end();
    port_3ds_hold(0);
    quiet = 1;
    port_log("menu: closed, the game goes on");
}

/* Whether the game gets no buttons this retrace (`held` now, `down` since the last): the menu opened and closed, or
 * buttons still held from it. */
int port_3ds_menu_keys(uint32_t held, uint32_t down)
{
    if ((held & MENU_KEYS) == MENU_KEYS && (down & MENU_KEYS)) {
        run(held);
        return 1;
    }
    if (quiet && (held & BUTTON_KEYS)) return 1;
    quiet = 0;
    return 0;
}

uint32_t port_3ds_keys_of(unsigned buttons)
{
    static const struct { unsigned bit; u32 key; } map[] = {
        {0x1000, KEY_START}, {0x0100, KEY_A}, {0x0200, KEY_B}, {0x0400, KEY_X}, {0x0800, KEY_Y}, {0x0010, KEY_ZR},
        {0x0040, KEY_L}, {0x0020, KEY_R}, {0x0001, KEY_DLEFT}, {0x0002, KEY_DRIGHT}, {0x0004, KEY_DDOWN}, {0x0008, KEY_DUP}};
    u32 keys = 0;
    size_t i;

    for (i = 0; i < sizeof map / sizeof map[0]; i++) {
        if (buttons & map[i].bit) keys |= map[i].key;
    }
    return keys;
}
