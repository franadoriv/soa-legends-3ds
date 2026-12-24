/* What the naval battles' screens are made of: naval_ui.h. */
#include <string.h>

#include "naval_ui.h"
#include "port_host.h"

void naval_ui_clear(NavalUi *ui) { ui->count = 0; }

NavalItem *naval_ui_add(NavalUi *ui, int id, NavalStyle style, int x, int y, int w, int h, const char *text)
{
    static NavalItem spare;
    NavalItem *item = ui->count < NAVAL_ITEMS ? &ui->item[ui->count++] : &spare;

    memset(item, 0, sizeof *item);
    item->id = (int16_t)id, item->style = (uint8_t)style, item->text = text;
    item->x = (int16_t)x, item->y = (int16_t)y, item->w = (int16_t)w, item->h = (int16_t)h;
    return item;
}

static const NavalItem *find(const NavalUi *ui, int id)
{
    int i;
    for (i = 0; i < ui->count; i++)
        if (ui->item[i].id == id) return &ui->item[i];
    return NULL;
}

int naval_ui_lit(const NavalUi *ui, int id) { return ui->touched >= 0 ? ui->touched == id : ui->focus == id; }

/* The nearest thing straight that way, the best in line of those as near; with none, the nearest askew. Past the edge: the
 * farthest one on the other side. */
static int toward(const NavalUi *ui, int dx, int dy)
{
    const NavalItem *from = find(ui, ui->focus);
    int best = -1, least = 0, askew = -1, least_askew = 0, round = -1, most = 0, i, x, y;

    if (!from) return -1;
    x = 2 * from->x + from->w, y = 2 * from->y + from->h;
    for (i = 0; i < ui->count; i++) {
        const NavalItem *to = &ui->item[i];
        int ahead = dx * (2 * to->x + to->w - x) + dy * (2 * to->y + to->h - y);
        int across = dx ? 2 * to->y + to->h - y : 2 * to->x + to->w - x;
        int size = dx ? to->h + from->h : to->w + from->w, beside, far;
        if (to == from || to->off) continue;
        if (across < 0) across = -across;
        beside = across < size; /* in part: straight ahead */
        far = beside ? 8 * ahead + across : ahead + 3 * (across - size);
        if (ahead > 0 && beside && (best < 0 || far < least)) best = to->id, least = far;
        if (ahead > 0 && !beside && (askew < 0 || far < least_askew)) askew = to->id, least_askew = far;
        if (ahead < 0 && beside && (round < 0 || -ahead > most)) round = to->id, most = -ahead;
    }
    return best >= 0 ? best : askew >= 0 ? askew : round;
}

int naval_ui_step(NavalUi *ui, const NavalInput *in)
{
    static const uint8_t ways[4] = {NAVAL_KEY_LEFT, NAVAL_KEY_RIGHT, NAVAL_KEY_DOWN, NAVAL_KEY_UP};
    uint32_t keys = in->pressed;
    const NavalItem *item;
    int i, chosen = -1;

    /* A direction held goes on after a while. */
    if (in->held & 15) {
        if (++ui->repeat > 24 && ui->repeat % 6 == 0) keys |= in->held & 15;
    } else ui->repeat = 0;

    item = find(ui, ui->focus);
    if (!item || item->off) {
        ui->focus = -1;
        for (i = 0; i < ui->count && ui->focus < 0; i++)
            if (!ui->item[i].off) ui->focus = ui->item[i].id;
    }
    for (i = 0; i < 4; i++) {
        int to;
        if (!(keys & ways[i])) continue;
        to = toward(ui, (i == 1) - (i == 0), (i == 2) - (i == 3));
        if (to >= 0) ui->focus = to, ui->sound = NAVAL_SOUND_MOVE;
        break;
    }
    if (in->pressed & NAVAL_KEY_A) chosen = ui->focus;

    if (in->down) {
        int under = -1;
        for (i = 0; i < ui->count; i++) {
            const NavalItem *t = &ui->item[i];
            if (!t->off && in->x >= t->x && in->x < t->x + t->w && in->y >= t->y && in->y < t->y + t->h) under = t->id;
        }
        if (!ui->was_down) ui->touched = under;
        else if (under != ui->touched) ui->touched = -1; /* slid off: nothing is chosen */
        if (ui->touched >= 0) ui->focus = ui->touched;
    } else {
        if (ui->was_down && ui->touched >= 0 && find(ui, ui->touched)) chosen = ui->touched;
        ui->touched = -1;
    }
    ui->was_down = in->down;
    if (chosen >= 0 && (item = find(ui, chosen)) && item->shut) chosen = -1;
    if (chosen >= 0) ui->sound = NAVAL_SOUND_CHOOSE;
    return chosen;
}

void naval_card(NavalCanvas *c, int x, int y, int w, int h) { naval_stretch(c, "label", x, y, w, h, 8, 6, 8, 6, 255); }

void naval_heading(NavalCanvas *c, int x, int y, const char *text)
{
    int w = naval_text_width(text, NAVAL_BIG) + 28;
    naval_card(c, x, y, w, 32);
    naval_text(c, x + 14, y + 4, text, NAVAL_INK, NAVAL_BIG);
}

void naval_bar(NavalCanvas *c, int x, int y, int w, int h, int part, int whole, uint32_t rgb)
{
    int full = whole > 0 ? (int)((int64_t)(w - 2) * part / whole) : 0;

    if (full > w - 2) full = w - 2;
    if (full < 0) full = 0;
    if (part > 0 && !full) full = 1;
    naval_fill(c, x, y, w, h, 0x14100C, 255);
    naval_fill(c, x + 1, y + 1, w - 2, h - 2, 0x40382C, 255);
    naval_fill(c, x + 1, y + 1, full, h - 2, rgb, 255);
    naval_fill(c, x + 1, y + 1, full, 1, 0xFFFFFF, 90);
    naval_fill(c, x + 1, y + h - 2, full, 1, 0x000000, 70);
}

/* A plate's words begin at `left` and end `right` from its end; alone, they may reach over its leaves. */
static int fits_large(const NavalItem *t, int left, int right)
{
    return naval_text_width(t->text, NAVAL_BIG) <= t->w - left - (t->icon || t->note ? right : 12);
}

void naval_ui_alike(NavalUi *ui, int from)
{
    int i, small = 0;

    for (i = from; i < ui->count; i++) small |= !fits_large(&ui->item[i], 10, 20);
    for (i = from; i < ui->count; i++) ui->item[i].small = (uint8_t)small;
}

static void draw_item(const NavalUi *ui, NavalCanvas *c, const NavalItem *t)
{
    int lit = !t->off && naval_ui_lit(ui, t->id), sunk = ui->touched == t->id && !t->shut, off = t->off || t->shut;
    int x = t->x, y = t->y + sunk, left = 10, right = t->style != NAVAL_PLATE ? 6 : t->note ? 30 : 20;
    uint32_t ink = off ? 0x8A7C64 : NAVAL_INK;
    const NavalPicture *icon = t->icon ? naval_picture(t->icon) : NULL;

    if (t->style == NAVAL_BARE) return;
    if (t->style == NAVAL_SQUARE) {
        naval_stretch(c, lit ? "square-on" : "square", x, y, t->w, t->h, 6, 6, 6, 6, t->off ? 150 : 255);
        if (icon) naval_draw(c, icon, x + (t->w - icon->w) / 2, y + (t->h - icon->h) / 2, t->off ? 110 : 255, t->off ? NAVAL_GREY : 0);
        else if (t->text) naval_text(c, x + t->w / 2, y + (t->h - 24) / 2, t->text, ink, NAVAL_BIG | NAVAL_CENTRE);
        return;
    }
    naval_stretch(c, lit ? "plate-on" : off ? "plate-off" : "plate", x, y, t->w, t->h, 8, 10, 30, 10, 255);
    if (icon) {
        naval_draw(c, icon, x + 6, y + (t->h - icon->h) / 2, off ? 120 : 255, off ? NAVAL_GREY : 0);
        left = 12 + icon->w;
    }
    if (t->text) {
        int room = t->w - left - right, big = !t->small && fits_large(t, left, right);
        int w = naval_text_width(t->text, big ? NAVAL_BIG : NAVAL_SMALL);
        int at = icon || t->note ? x + left : x + (t->w - 8 - w) / 2;
        if (t->note && t->note[0]) {
            int wide = w + naval_text_width(t->note, 0), edge = wide + 8 <= room ? right : right - 4;
            if (wide + 4 <= t->w - left - edge) { /* beside it, nearer the leaves if it must, else below it */
                naval_text(c, at, y + (t->h - (big ? 24 : 12)) / 2, t->text, ink, big ? NAVAL_BIG : 0);
                naval_text(c, x + t->w - edge, y + (t->h - 12) / 2 + (big ? 2 : 0), t->note, NAVAL_INK_SOFT, NAVAL_RIGHT);
            } else {
                naval_text(c, at, y + t->h / 2 - 13, t->text, ink, 0);
                naval_text(c, at, y + t->h / 2 + 1, t->note, NAVAL_INK_SOFT, 0);
            }
        } else naval_text(c, at, y + (t->h - (big ? 24 : 12)) / 2, t->text, ink, big ? NAVAL_BIG : 0);
    }
}

void naval_ui_draw(const NavalUi *ui, NavalCanvas *c)
{
    int i;
    for (i = 0; i < ui->count; i++) draw_item(ui, c, &ui->item[i]);
}

/* -- words ---------------------------------------------------------------------------------------------- */

typedef struct NavalWord { const char *english, *other[3]; } NavalWord; /* French, Spanish, German: one byte a letter */
extern const NavalWord naval_words[]; /* by the English's bytes; made by tools/naval/words.py */
extern const int naval_words_count;

const char *naval_word(const char *english)
{
    static int language = -2;
    int low = 0, high = naval_words_count - 1;

    if (language == -2) language = port_language();
    while (language > 0 && low <= high) {
        int middle = (low + high) / 2, order = strcmp(english, naval_words[middle].english);
        if (!order) return naval_words[middle].other[language - 1];
        if (order < 0) high = middle - 1;
        else low = middle + 1;
    }
    return english;
}
