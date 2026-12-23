/* The screen that prepares a ship: naval_prepare.h. Six drawers of places, a list of pieces for each place, and the four
 * fits (the harbour's three and one's own). The bottom screen holds what is chosen; the top one says what it does and
 * what would change. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "naval_prepare.h"
#include "naval_words.h"
#include "port_host.h"

enum { OWN = NAVAL_FITS, STYLES }; /* after the harbour's fits */
enum { ID_DONE = 1, ID_FITS, ID_BACK, ID_UP, ID_DOWN, ID_CLEAR, ID_TAB = 20, ID_STYLE = 40, ID_PLACE = 60, ID_ROW = 100 };
enum { ROWS = 5, ROW_H = 38 };
typedef enum Why { FITS_IN, NOT_FOR_IT, POST_TAKEN, TOO_HEAVY } Why;

static const struct { const char *name, *icon; int first, count; const char *story; } tabs[] = {
    {NAVAL_SAYS("Guns"), "order-cannon-small", NAVAL_FIT_GUNS, NAVAL_MOUNTS,
     NAVAL_SAYS("Four guns. Each fires once in a turn, so four different orders come from four guns. A great cannon, where the ship has one, is its own and weighs nothing.")},
    {NAVAL_SAYS("Parts"), "part-deck-small", NAVAL_FIT_FIGUREHEAD, 3, NAVAL_SAYS("A figurehead against magic, an engine to dodge, a deck against guns. They work all through the battle.")},
    {NAVAL_SAYS("Locker"), "order-item-small", NAVAL_FIT_LOCKER, NAVAL_PLACES, NAVAL_SAYS("Bombs, repair kits and tonics. Each has its uses in a battle, and they cost no spirit.")},
    {NAVAL_SAYS("Magic"), "order-magic-small", NAVAL_FIT_SPELLS, NAVAL_PLACES, NAVAL_SAYS("Four spells. The officer of the phase casts them, and has only so many in a battle.")},
    {NAVAL_SAYS("Crew"), "order-crew-small", NAVAL_FIT_CREW, NAVAL_PLACES, NAVAL_SAYS("Four mates of different posts. Some help all the time; some do one great thing in a battle, by an order.")},
    {NAVAL_SAYS("Officers"), "officer-small", NAVAL_FIT_OFFICERS, NAVAL_PHASES, NAVAL_SAYS("Who gives the orders of each phase. Put who shoots well where you mean to shoot, and who casts well where you mean to cast.")}
};
#define TABS ((int)(sizeof tabs / sizeof tabs[0]))
static const char *const style_names[STYLES] = {NAVAL_SAYS("Steady"), NAVAL_SAYS("Guns"), NAVAL_SAYS("Magic"), NAVAL_SAYS("Mine")};
static const char *const style_stories[STYLES] = {
    NAVAL_SAYS("A bit of everything: good guns, armour, repairs, and a spell or two. To begin with."),
    NAVAL_SAYS("Heavier guns and what makes them hit. Little to mend with."),
    NAVAL_SAYS("Spells and bombs, with light guns beside them."),
    NAVAL_SAYS("What you put on it yourself the last time.")
};

/* What each ship carries, as the file holds it. */
static struct {
    int read;
    struct { uint8_t style, any; NavalFit own; } ship[NAVAL_SHIPS];
} kept;

static struct {
    int ship;
    NavalKnown known;
    NavalFit fit;
    int style, tab;
    int place;                  /* whose list is open, -1 none */
    int fits;                   /* the fits are chosen from */
    uint8_t list[NAVAL_PIECES]; /* the pieces for the place: 0 "nothing" */
    int count, first;
    int repeat;                 /* frames up or down has been held in the list */
    NavalUi ui;
    int changed;
    char load[TABS][12];
} p;

/* -- the file ------------------------------------------------------------------------------------------- */

static int path_of(char *path, size_t room)
{
    const char *card = port_setting("SOAL_CARD", "saves/card-a.raw"), *slash = strrchr(card, '/');

    if (!strcmp(card, "none")) return 0;
    snprintf(path, room, "%.*snaval-fits.txt", slash ? (int)(slash - card) + 1 : 0, card);
    return 1;
}

/* A line for each ship prepared: its number, the fit's style, and the 23 places of the captain's own (naval_gear.h). */
static void read_kept(void)
{
    char path[256], line[256];
    FILE *file;

    if (kept.read) return;
    kept.read = 1;
    if (!path_of(path, sizeof path) || !(file = fopen(path, "r"))) return;
    if (fgets(line, sizeof line, file) && !strcmp(line, "naval fits 1\n"))
        while (fgets(line, sizeof line, file)) {
            char *at = line, *end;
            long values[2 + NAVAL_FIT_PLACES];
            int i, any = 0;
            for (i = 0; i < 2 + NAVAL_FIT_PLACES; i++, at = end) {
                values[i] = strtol(at, &end, 10);
                if (end == at) break;
            }
            if (i < 2 + NAVAL_FIT_PLACES || values[0] < 0 || values[0] >= NAVAL_SHIPS || values[1] < 0 || values[1] >= STYLES) continue;
            for (i = 0; i < NAVAL_FIT_PLACES; i++) {
                long piece = values[2 + i];
                kept.ship[values[0]].own.place[i] = (uint8_t)(piece > 0 && piece < NAVAL_PIECES ? piece : 0);
                any |= piece > 0;
            }
            kept.ship[values[0]].any = (uint8_t)any;
            kept.ship[values[0]].style = (uint8_t)(values[1] == OWN && !any ? NAVAL_FIT_STEADY : values[1]);
        }
    fclose(file);
}

/* Written whole beside the old one, then put in its place. */
static void write_kept(void)
{
    char path[256], fresh[264];
    FILE *file;
    int ship, i, whole;

    if (!path_of(path, sizeof path)) return;
    snprintf(fresh, sizeof fresh, "%s.new", path);
    if (!(file = fopen(fresh, "w"))) {
        port_log("naval: %s cannot be written: the ships' fits are not kept", fresh);
        return;
    }
    fprintf(file, "naval fits 1\n");
    for (ship = 0; ship < NAVAL_SHIPS; ship++) {
        if (!kept.ship[ship].any && kept.ship[ship].style == NAVAL_FIT_STEADY) continue;
        fprintf(file, "%d %d", ship, kept.ship[ship].style);
        for (i = 0; i < NAVAL_FIT_PLACES; i++) fprintf(file, " %d", kept.ship[ship].own.place[i]);
        fprintf(file, "\n");
    }
    whole = !ferror(file);
    if (fclose(file) != 0) whole = 0;
    if (whole) {
        remove(path); /* the SD card's file system does not put one file over another */
        whole = rename(fresh, path) == 0;
    }
    if (!whole) port_log("naval: the ships' fits could not be kept in %s", path);
}

static void known_only(int ship, const NavalKnown *known, NavalFit *fit)
{
    int i;
    for (i = 0; i < NAVAL_FIT_PLACES; i++)
        if (fit->place[i] && !naval_knows(known, fit->place[i])) fit->place[i] = 0;
    naval_fit_mend(ship, fit);
}

static void fit_of(int ship, int style, const NavalKnown *known, NavalFit *fit)
{
    if (style == OWN) *fit = kept.ship[ship].own;
    else naval_harbour_fit(ship, style, fit);
    known_only(ship, known, fit);
}

void naval_prepared(int ship, const NavalKnown *known, NavalFit *fit)
{
    read_kept();
    if (ship < 0 || ship >= NAVAL_SHIPS) ship = 0;
    fit_of(ship, kept.ship[ship].style, known, fit);
}

const char *naval_prepared_name(int ship)
{
    read_kept();
    return ship >= 0 && ship < NAVAL_SHIPS ? naval_word(style_names[kept.ship[ship].style]) : "";
}

/* -- putting on and taking off -------------------------------------------------------------------------- */

static int tab_of(int place)
{
    int i;
    for (i = 0; i < TABS - 1 && place >= tabs[i + 1].first; i++) {}
    return i;
}

/* The fit with this piece in this place. What is on the ship already, but for the guns, comes from its other place, and
 * what was in this one goes there. */
static Why with_piece(int place, int piece, NavalFit *out)
{
    int sort = naval_place_sort(place), i;

    *out = p.fit;
    for (i = 0; piece && sort != NAVAL_GUN_PIECE && i < NAVAL_FIT_PLACES; i++)
        if (i != place && naval_place_sort(i) == sort && p.fit.place[i] == piece) out->place[i] = p.fit.place[place];
    out->place[place] = (uint8_t)piece;
    if (!naval_piece_goes(p.ship, NULL, place, piece)) return NOT_FOR_IT;
    if (!naval_piece_goes(p.ship, out, place, piece)) return POST_TAKEN;
    return naval_fit_load(out) > NAVAL_LOAD ? TOO_HEAVY : FITS_IN;
}

static void open_list(int place)
{
    int piece, at = 0;

    p.place = place;
    p.count = 0;
    for (piece = 0; piece < NAVAL_PIECES; piece++) {
        if (piece && !naval_knows(&p.known, piece)) continue;
        if (!naval_piece_goes(p.ship, NULL, place, piece)) continue;
        if (piece == p.fit.place[place]) at = p.count;
        p.list[p.count++] = (uint8_t)piece;
    }
    p.first = at < ROWS ? 0 : at - ROWS / 2;
    if (p.first > p.count - ROWS) p.first = p.count > ROWS ? p.count - ROWS : 0;
    p.ui.focus = ID_ROW + at;
}

static void close_list(void)
{
    p.ui.focus = ID_PLACE + p.place;
    p.place = -1;
}

void naval_prepare_open(int ship, const NavalKnown *known)
{
    memset(&p, 0, sizeof p);
    read_kept();
    p.ship = ship, p.known = *known;
    p.style = kept.ship[ship].style;
    fit_of(ship, p.style, known, &p.fit);
    p.place = -1;
    p.ui.focus = ID_TAB;
    p.ui.touched = -1;
    p.ui.was_down = 1; /* the touch that opened it chooses nothing */
    p.ui.sound = NAVAL_SOUND_NONE;
    p.changed = 1;
}

/* -- what is chosen ------------------------------------------------------------------------------------- */

static void things(void)
{
    NavalUi *ui = &p.ui;
    NavalItem *t;
    int i;

    naval_ui_clear(ui);
    if (p.fits) {
        for (i = 0; i < STYLES; i++) {
            t = naval_ui_add(ui, ID_STYLE + i, NAVAL_PLATE, 20, 12 + 44 * i, 280, 40, naval_word(style_names[i]));
            t->off = i == OWN && !kept.ship[p.ship].any && p.style != OWN;
        }
        naval_ui_add(ui, ID_BACK, NAVAL_PLATE, 6, 200, 108, 36, naval_word("Back"));
        naval_ui_add(ui, ID_CLEAR, NAVAL_PLATE, 176, 200, 138, 36, naval_word("Take all off"));
        return;
    }
    if (p.place >= 0) {
        int more = p.count > ROWS;
        for (i = p.first; i < p.count && i < p.first + ROWS; i++)
            naval_ui_add(ui, ID_ROW + i, NAVAL_BARE, 4, 4 + ROW_H * (i - p.first), more ? 270 : 312, ROW_H - 2, NULL);
        if (more) {
            t = naval_ui_add(ui, ID_UP, NAVAL_SQUARE, 278, 4, 38, 93, "^"), t->off = !p.first;
            t = naval_ui_add(ui, ID_DOWN, NAVAL_SQUARE, 278, 99, 38, 93, "v"), t->off = p.first + ROWS >= p.count;
        }
        naval_ui_add(ui, ID_BACK, NAVAL_PLATE, 6, 200, 108, 36, naval_word("Back"));
        return;
    }
    {   /* alike, or, when a word is too long for that, each as its own word asks */
        int width[TABS], all = 0, longest = 0, x = 2;
        for (i = 0; i < TABS; i++) {
            all += width[i] = naval_text_width(naval_word(tabs[i].name), 0);
            if (width[i] > longest) longest = width[i];
        }
        for (i = 0; i < TABS; i++) {
            int w = longest <= 48 ? 51 : width[i] + (306 - all) / TABS;
            naval_ui_add(ui, ID_TAB + i, NAVAL_BARE, x, 2, w, 38, NULL);
            x += w + 2;
        }
    }
    for (i = 0; i < tabs[p.tab].count; i++) naval_ui_add(ui, ID_PLACE + tabs[p.tab].first + i, NAVAL_BARE, 4, 44 + ROW_H * i, 312, ROW_H - 2, NULL);
    naval_ui_add(ui, ID_FITS, NAVAL_PLATE, 6, 200, 88, 36, naval_word("Fits..."));
    naval_ui_add(ui, ID_DONE, NAVAL_PLATE, 226, 200, 88, 36, naval_word("Done"));
}

static void keep(void)
{
    p.style = OWN;
    kept.ship[p.ship].own = p.fit;
    kept.ship[p.ship].any = 1;
}

static int chosen(int id)
{
    if (id < 0) return 0;
    p.changed = 1;
    if (p.fits) {
        if (id >= ID_STYLE && id < ID_STYLE + STYLES) fit_of(p.ship, p.style = id - ID_STYLE, &p.known, &p.fit);
        else if (id == ID_CLEAR) {
            memset(p.fit.place, 0, NAVAL_FIT_OFFICERS);
            keep();
        }
        p.fits = 0;
        p.ui.focus = ID_FITS;
        return 0;
    }
    if (p.place >= 0) {
        if (id == ID_BACK) close_list();
        else if (id == ID_UP || id == ID_DOWN) {
            p.first += id == ID_UP ? -ROWS : ROWS;
            if (p.first > p.count - ROWS) p.first = p.count - ROWS;
            if (p.first < 0) p.first = 0;
        } else if (id >= ID_ROW) {
            NavalFit fit;
            if (with_piece(p.place, p.list[id - ID_ROW], &fit) != FITS_IN) p.ui.sound = NAVAL_SOUND_BACK;
            else {
                if (memcmp(&fit, &p.fit, sizeof fit)) p.fit = fit, keep();
                close_list();
            }
        }
        return 0;
    }
    if (id == ID_DONE) {
        kept.ship[p.ship].style = (uint8_t)p.style;
        write_kept();
        return 1;
    }
    if (id == ID_FITS) p.fits = 1, p.ui.focus = ID_STYLE + p.style;
    else if (id >= ID_PLACE) open_list(id - ID_PLACE);
    else if (id >= ID_TAB) {
        p.tab = id - ID_TAB;
    }
    return 0;
}

int naval_prepare_step(const NavalInput *in)
{
    NavalInput input = *in;
    int focus = p.ui.focus, touched = p.ui.touched, first = p.first, id, done;
    uint32_t keys = in->pressed;

    things();
    if (p.place >= 0) { /* up and down go along the whole list, past what is shown; L and R by whole pages */
        int at = p.ui.focus - ID_ROW, step = 0;
        if (at >= 0 && at < p.count) {
            uint32_t way = in->held & (NAVAL_KEY_UP | NAVAL_KEY_DOWN);
            p.repeat = way ? p.repeat + 1 : 0;
            if (p.repeat > 24 && p.repeat % 5 == 0) keys |= way;
            input.held &= ~(uint32_t)(NAVAL_KEY_UP | NAVAL_KEY_DOWN);
            if (keys & (NAVAL_KEY_L | NAVAL_KEY_R)) step = keys & NAVAL_KEY_L ? -ROWS : ROWS;
            else if (keys & NAVAL_KEY_DOWN && at < p.count - 1) step = 1;
            else if (keys & NAVAL_KEY_UP && at > 0) step = -1;
        }
        if (step) {
            at += step;
            at = at < 0 ? 0 : at >= p.count ? p.count - 1 : at;
            if (at < p.first || step == -ROWS || step == ROWS) p.first = at;
            else if (at >= p.first + ROWS) p.first = at - ROWS + 1;
            if (p.first > p.count - ROWS) p.first = p.count - ROWS;
            if (p.first < 0) p.first = 0;
            p.ui.focus = ID_ROW + at, p.ui.sound = NAVAL_SOUND_MOVE, p.changed = 1;
            things(); /* what is drawn next */
            return 0;
        }
    } else if (!p.fits && keys & (NAVAL_KEY_L | NAVAL_KEY_R)) {
        p.tab = (p.tab + (keys & NAVAL_KEY_L ? TABS - 1 : 1)) % TABS;
        p.ui.focus = ID_TAB + p.tab, p.ui.sound = NAVAL_SOUND_MOVE, p.changed = 1;
        things();
        return 0;
    }
    if (keys & NAVAL_KEY_B) {
        id = p.fits || p.place >= 0 ? ID_BACK : ID_DONE;
        done = chosen(id);
        p.ui.sound = NAVAL_SOUND_BACK;
    } else {
        id = naval_ui_step(&p.ui, &input);
        if (id == ID_BACK) p.ui.sound = NAVAL_SOUND_BACK;
        done = chosen(id);
        /* a drawer opens when the buttons come to it: its places are what is below */
        if (!p.fits && p.place < 0 && p.ui.focus >= ID_TAB && p.ui.focus < ID_TAB + TABS) p.tab = p.ui.focus - ID_TAB;
    }
    things();
    if (p.ui.focus != focus || p.ui.touched != touched || p.first != first) p.changed = 1;
    return done;
}

int naval_prepare_changed(void)
{
    int changed = p.changed;
    p.changed = 0;
    return changed;
}

int naval_prepare_sound(void)
{
    int sound = p.ui.sound;
    p.ui.sound = NAVAL_SOUND_NONE;
    return sound;
}

/* -- the bottom screen ---------------------------------------------------------------------------------- */

#define RED_INK 0xA01008
#define GREEN_INK 0x1C6418

static const char *place_name(int place, char out[32])
{
    static const char *const names[] = {NAVAL_SAYS("Figurehead"), NAVAL_SAYS("Engine"), NAVAL_SAYS("Deck")};
    int tab = tab_of(place);

    if (tab == 1) snprintf(out, 32, "%s", naval_word(names[place - NAVAL_FIT_FIGUREHEAD]));
    else if (tab == TABS - 1) snprintf(out, 32, naval_word("Phase %s"), naval_phase_names[place - NAVAL_FIT_OFFICERS]);
    else {
        static const char *const ones[] = {NAVAL_SAYS("Gun %d"), "", NAVAL_SAYS("Locker %d"), NAVAL_SAYS("Spell %d"), NAVAL_SAYS("Mate %d")};
        snprintf(out, 32, naval_word(ones[tab]), place - tabs[tab].first + 1);
    }
    return out;
}

static void draw_load(NavalCanvas *c, int x, int y, int load, uint32_t rgb)
{
    char text[8];
    snprintf(text, sizeof text, "%d", load);
    naval_put(c, "load-small", x - 40, y + 3);
    naval_text(c, x, y, text, rgb, NAVAL_BIG | NAVAL_RIGHT);
}

/* A place, or a piece of its list. */
static void draw_row(NavalCanvas *c, const NavalItem *t, int place, int piece, int listed)
{
    int lit = naval_ui_lit(&p.ui, t->id), x = t->x, y = t->y + (p.ui.touched == t->id), off = 0;
    const char *icon = naval_piece_icon(piece), *name = piece ? naval_piece_name(piece, p.ship) : "";
    char words[64], place_words[32];
    uint32_t soft = NAVAL_INK_SOFT;
    NavalFit fit;
    Why why = FITS_IN;

    words[0] = 0;
    if (listed && (why = with_piece(place, piece, &fit)) != FITS_IN) off = 1;
    naval_stretch(c, lit ? "square-on" : "square", x, y, t->w, t->h, 6, 6, 6, 6, off ? 170 : 255);
    if (!icon) icon = tabs[tab_of(place)].icon;
    {
        const NavalPicture *picture = naval_picture(icon);
        if (picture) naval_draw(c, picture, x + 18 - picture->w / 2, y + 18 - picture->h / 2, piece ? off ? 130 : 255 : 90, piece && !off ? 0 : NAVAL_GREY);
    }
    if (!piece) name = naval_word(listed ? "Nothing" : "Empty");
    if (why == TOO_HEAVY) snprintf(words, sizeof words, naval_word("too heavy by %d"), naval_fit_load(&fit) - NAVAL_LOAD), soft = RED_INK;
    else if (why == POST_TAKEN) snprintf(words, sizeof words, "%s", naval_word("a mate has that post already")), soft = RED_INK;
    else if (piece) {
        char figures[64];
        naval_piece_figures(p.ship, &p.fit, piece, figures);
        snprintf(words, sizeof words, "%s", figures);
        if (place >= NAVAL_FIT_OFFICERS && !listed) naval_text(c, x + t->w - 8, y + 5, place_name(place, place_words), NAVAL_INK_SOFT, NAVAL_RIGHT);
    } else snprintf(words, sizeof words, "%s", place_name(place, place_words));
    naval_text(c, x + 36, y + 5, name[0] ? name : "?", off ? 0x4E3F28 : NAVAL_INK, 0);
    naval_text(c, x + 36, y + 19, words, soft, 0);
    if (piece && place < NAVAL_FIT_OFFICERS) draw_load(c, x + t->w - 8, y + 6, naval_pieces[piece].load, why == TOO_HEAVY ? RED_INK : NAVAL_INK);
    if (listed && piece && p.fit.place[place] == piece) naval_put(c, "sign-check", x + t->w - (place < NAVAL_FIT_OFFICERS ? 68 : 26), y); /* beside the name: the figures may be long */
}

static void draw_gauge(NavalCanvas *c, int x, int y, int w, int load)
{
    char text[16];
    int i, step = (w - 24) / NAVAL_LOAD;

    naval_put(c, "load-small", x, y);
    for (i = 0; i < NAVAL_LOAD; i++) {
        naval_fill(c, x + 22 + i * step, y + 3, step - 1, 12, 0x14100C, 255);
        if (i < load) naval_fill(c, x + 23 + i * step, y + 4, step - 3 > 0 ? step - 3 : 1, 10, load == NAVAL_LOAD ? 0xE8A830 : 0x58B848, 255);
        else naval_fill(c, x + 23 + i * step, y + 4, step - 3 > 0 ? step - 3 : 1, 10, 0x584C38, 255);
    }
    snprintf(text, sizeof text, "%d/%d", load, NAVAL_LOAD);
    naval_text(c, x + 22 + NAVAL_LOAD * step / 2, y + 18, text, NAVAL_CREAM, NAVAL_CENTRE | NAVAL_SHADOW);
}

void naval_prepare_bottom(NavalCanvas *c)
{
    int i;

    naval_clip_none(c);
    naval_put(c, "sheet-bottom", 0, 0);
    naval_ui_draw(&p.ui, c);
    if (p.fits) return;
    for (i = 0; i < p.ui.count; i++) {
        const NavalItem *t = &p.ui.item[i];
        if (t->style != NAVAL_BARE) continue;
        if (t->id >= ID_ROW) draw_row(c, t, p.place, p.list[t->id - ID_ROW], 1);
        else if (t->id >= ID_PLACE) draw_row(c, t, t->id - ID_PLACE, p.fit.place[t->id - ID_PLACE], 0);
        else { /* a drawer */
            int tab = t->id - ID_TAB, open = tab == p.tab;
            const NavalPicture *icon = naval_picture(tabs[tab].icon);
            naval_stretch(c, open ? "square-on" : "square", t->x, t->y, t->w, open ? t->h + 2 : t->h, 6, 6, 6, 6, open ? 255 : 200);
            if (icon) naval_draw(c, icon, t->x + (t->w - icon->w) / 2, t->y + 4, 255, 0);
            naval_text(c, t->x + t->w / 2, t->y + 23, naval_word(tabs[tab].name), open ? NAVAL_INK : NAVAL_INK_SOFT, NAVAL_CENTRE);
            if (naval_ui_lit(&p.ui, t->id)) naval_outline(c, t->x, t->y, t->w, t->h + 2, NAVAL_GOLD);
        }
    }
    if (p.place >= 0) draw_gauge(c, 126, 204, 184, naval_fit_load(&p.fit));
    else draw_gauge(c, 98, 204, 126, naval_fit_load(&p.fit));
}

/* -- the top screen ------------------------------------------------------------------------------------- */

static void figure(NavalCanvas *c, int y, const char *name, int now, int then, const char *after)
{
    char text[16];

    naval_text(c, 18, y, naval_word(name), NAVAL_INK, 0);
    snprintf(text, sizeof text, "%d%s", then, after);
    naval_text(c, 130, y, text, then > now ? GREEN_INK : then < now ? RED_INK : NAVAL_INK, NAVAL_RIGHT);
    if (then == now) return;
    snprintf(text, sizeof text, "%+d", then - now);
    naval_text(c, 164, y, text, then > now ? GREEN_INK : RED_INK, NAVAL_RIGHT);
}

void naval_prepare_top(NavalCanvas *c)
{
    static const char *const moons[4] = {"stone-0-small", "stone-4-small", "stone-2-small", "stone-3-small"}; /* red, purple, blue, yellow */
    int focus = p.ui.focus, place = p.place, piece = -1, i, y = 52, load;
    NavalFit then = p.fit;
    NavalShip a, b;
    Why why = FITS_IN;
    char text[NAVAL_STORY], figures[64];
    const char *name = naval_ship_name(p.ship), *title, *story = NULL, *icon = NULL;

    if (p.place >= 0 && focus >= ID_ROW && focus - ID_ROW < p.count) piece = p.list[focus - ID_ROW], why = with_piece(place, piece, &then);
    else if (p.fits && focus >= ID_STYLE && focus < ID_STYLE + STYLES) fit_of(p.ship, focus - ID_STYLE, &p.known, &then);
    else if (p.fits && focus == ID_CLEAR) memset(then.place, 0, NAVAL_FIT_OFFICERS);
    else if (!p.fits && p.place < 0 && focus >= ID_PLACE) place = focus - ID_PLACE, piece = p.fit.place[place];
    naval_fit_ship(p.ship, &p.fit, &a);
    naval_fit_ship(p.ship, &then, &b);
    load = naval_fit_load(&then);

    naval_clip_none(c);
    naval_put(c, "sheet-top", 0, 0);
    naval_card(c, 0, 8, 176, 34);
    naval_text(c, 88, naval_text_width(name, NAVAL_BIG) < 164 ? 13 : 19, name, NAVAL_INK, (naval_text_width(name, NAVAL_BIG) < 164 ? NAVAL_BIG : 0) | NAVAL_CENTRE);
    naval_card(c, 6, 46, 168, 188);
    figure(c, y, NAVAL_SAYS("Hull"), (int)a.hull, (int)b.hull, ""), y += 15;
    figure(c, y, NAVAL_SAYS("Armour"), a.defence, b.defence, ""), y += 15;
    figure(c, y, NAVAL_SAYS("Magic armour"), a.shield, b.shield, ""), y += 15;
    figure(c, y, NAVAL_SAYS("Dodge"), a.dodge, b.dodge, ""), y += 15;
    figure(c, y, NAVAL_SAYS("Spirit"), a.spirit_most, b.spirit_most, ""), y += 15;
    figure(c, y, NAVAL_SAYS("  each turn"), a.spirit_gain, b.spirit_gain, ""), y += 15;
    figure(c, y, NAVAL_SAYS("Spells"), a.magic, b.magic, "%"), y += 15;
    figure(c, y, NAVAL_SAYS("Critical"), a.sharp, b.sharp, "%"), y += 18;
    naval_fill(c, 16, y - 3, 148, 1, 0x8A6C40, 255);
    naval_text(c, 18, y, naval_word("Harm it takes from"), NAVAL_INK_SOFT, 0);
    for (i = 0; i < 4; i++) {
        int takes = b.resist[NAVAL_RED + i], x = 18 + i * 37;
        naval_put(c, moons[i], x + 3, y + 14);
        snprintf(text, sizeof text, "%d%%", takes);
        naval_text(c, x + 15, y + 39, text, takes > 100 ? RED_INK : takes < 100 ? GREEN_INK : NAVAL_INK, NAVAL_CENTRE);
    }

    /* what it is about */
    naval_card(c, 182, 8, 212, 178);
    figures[0] = text[0] = 0;
    if (piece >= 0) {
        char where[32];
        icon = naval_piece_icon(piece);
        title = piece ? naval_piece_name(piece, p.ship) : naval_word("Nothing");
        naval_text(c, 384, 14, place_name(place, where), NAVAL_INK_SOFT, NAVAL_RIGHT);
        naval_piece_figures(p.ship, &then, piece, figures);
        naval_piece_story(p.ship, piece, text);
        story = text;
    } else if (p.fits) {
        int style = focus >= ID_STYLE && focus < ID_STYLE + STYLES ? focus - ID_STYLE : -1;
        title = naval_word(style >= 0 ? style_names[style] : focus == ID_CLEAR ? "Take all off" : "Fits");
        story = naval_word(style >= 0 ? style_stories[style] : focus == ID_CLEAR ? "Begin from an empty ship." : "Go back without a change.");
    } else if (p.place < 0 && focus >= ID_TAB && focus < ID_TAB + TABS) {
        icon = tabs[focus - ID_TAB].icon;
        title = naval_word(tabs[focus - ID_TAB].name);
        story = naval_word(tabs[focus - ID_TAB].story);
    } else if (focus == ID_FITS) {
        title = naval_word("Fits"), story = naval_word("Three fits of the harbour, ready to sail, and the last one of your own.");
    } else {
        title = naval_word(style_names[p.style]);
        story = naval_word("Every ship bears the same load, whoever its captain is. What you carry is seen by the other captain once the battle begins.");
    }
    {
        const NavalPicture *picture = icon ? naval_picture(icon) : NULL;
        int x = 192, big;
        if (picture) naval_draw(c, picture, x + 12 - picture->w / 2, 40 - picture->h / 2, 255, 0), x += 28;
        big = naval_text_width(title, NAVAL_BIG) <= 386 - x;
        naval_text(c, x, big ? 28 : 34, title, NAVAL_INK, big ? NAVAL_BIG : 0);
    }
    y = 58;
    if (figures[0]) y += naval_paragraph(c, 192, y, 194, figures, GREEN_INK, 0) + 6;
    if (story) y += naval_paragraph(c, 192, y, 194, story, NAVAL_INK, 0);
    if (why == TOO_HEAVY) naval_paragraph(c, 192, 156, 194, naval_word("Too heavy: take something else off first."), RED_INK, 0);
    else if (why == POST_TAKEN) naval_paragraph(c, 192, 156, 194, naval_word("Only one mate for each post."), RED_INK, 0);

    naval_card(c, 182, 190, 212, 44);
    {
        int left = NAVAL_LOAD - load;
        naval_put(c, "load", 188, 197);
        snprintf(text, sizeof text, naval_word("Load %d/%d"), load, NAVAL_LOAD);
        naval_text(c, 226, 198, text, left < 0 ? RED_INK : NAVAL_INK, 0);
        if (left > 0) snprintf(text, sizeof text, naval_word("room for %d"), left);
        else snprintf(text, sizeof text, "%s", naval_word(left ? "too much" : "full"));
        naval_text(c, 386, 198, text, left < 0 ? RED_INK : NAVAL_INK_SOFT, NAVAL_RIGHT);
        for (i = 0; i < NAVAL_LOAD; i++) {
            int now = i < naval_fit_load(&p.fit), will = i < load;
            naval_fill(c, 226 + i * 8, 214, 7, 12, 0x14100C, 255);
            naval_fill(c, 227 + i * 8, 215, 5, 10, left < 0 ? 0xD04028 : now && will ? 0x58B848 : will ? 0xE8C040 : now ? 0x8A9A60 : 0x584C38, 255);
        }
    }
}
