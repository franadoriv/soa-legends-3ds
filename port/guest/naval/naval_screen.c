/* "Naval Battles" in the title (docs/naval-battles.md, "Flow"): what the game's side does for the screens of
 * port/host/naval_menu.c. The top screen's picture is a texture drawn over the whole screen; the sounds, the music and the
 * fades are the game's. */
#include "game/ship_battle/sb_menu_gauge.h"
#include "naval.h"

extern void *fn_801E1C7C(u32 size);
extern void memFree(void *);
extern void *memZeroFill(void *, u32);
extern void fadeInitTasks(void), fadeSetTransparent(void), fadeSetOpaque(void), fadeRequestTaskStop(void);
extern void fadeStartIn(f32 frames), fadeStartOut(f32 frames);
extern void taskUpdateAll(void);
extern f32 priorityToDepth(f32);
extern void port_hud_anchor(s32 percent);
extern u32 sndPlaySequence(s32, s32, s32);
extern void sndFadeOutHandle(u32, s32);
extern void sndLoadBank(const char *), sndLoadBankAsync(const char *), sndWaitForBankLoad(void);
extern void sndUnloadBankAndLaterGroups(s32);
extern s32 sndIsBankLoaderIdle(void), sndQueueMusicSequence(s32, s32, s32);
extern void scptClearSavedVariables(void), partyInitNewGameState(void), scptSetSystemVar15(s32);
extern void partyInsertCharacter(s32);
extern void mapPrepareWarpByName(const char *), mainSetMode(s32);
extern int sprintf(char *, const char *, ...);
extern void njColorBlendingMode(s32, s32), fn_8029CB74(void), fn_80296F28(void);
extern void DCStoreRange(void *, u32);
extern void GXClearVtxDesc(void), GXSetVtxDesc(u32, u32), GXSetVtxAttrFmt(u32, u32, u32, u32, u8);
extern void GXInitTexObj(void *, void *, u16, u16, u32, u32, u32, u8), GXLoadTexObj(void *, u32);
extern void GXInitTexObjLOD(void *, u32, u32, f32, f32, f32, u8, u8, u32);
extern void GXSetNumChans(u8), GXSetNumTexGens(u8), GXSetNumTevStages(u8), GXSetTevDirect(u32);
extern void GXSetTexCoordGen2(u32, u32, u32, u32, u32, u32), GXSetTevOrder(u32, u32, u32, u32), GXSetTevSwapMode(u32, u32, u32);
extern void GXSetTevColorIn(u32, u32, u32, u32, u32), GXSetTevColorOp(u32, u32, u32, u32, u32, u32);
extern void GXSetTevAlphaIn(u32, u32, u32, u32, u32), GXSetTevAlphaOp(u32, u32, u32, u32, u32, u32);
extern void GXSetChanCtrl(u32, u8, u32, u32, u32, u32, u32), GXBegin(u32, u32, u16);

extern s32 lbl_803475D4, lbl_80347508; /* a new game; the fade: 1 while it goes on */
extern u8 lbl_8030A794[];

enum { WIDTH = 512, HEIGHT = 256, PICTURE = WIDTH * HEIGHT * 2, FADE = 15 };
enum { OPENING, SHOWN, CLOSING, GONE };

static struct {
    void *memory;
    u8 *picture[2]; /* the one drawn now, and the one the next is made in: the graphics may still read the first */
    s32 now, any, state, next;
    s32 song, playing, quiet; /* the music's bank, 0 none yet; it has been asked for; frames for the one before to fade */
    u32 texture[8]; /* GXTexObj */
} w;

/* The game's names of the ships and of all that goes on them, for the menus and the order table. */
static void giveNames(void)
{
    MenuActor actor;
    char name[NAVAL_TEXT];
    s32 ship, slot, piece, great;

    for (ship = 0; ship < NAVAL_SHIPS; ship++) {
        memZeroFill(&actor, sizeof actor);
        navalLoadNames(&actor, port_naval_class(ship, NAVAL_ASK_DEFINITION));
        port_naval_name(ship, 0, actor.text);
        slot = port_naval_class_slot(ship);
        port_naval_name(ship, 1, slot >= 0 ? actor.actions[slot].text : "");
    }
    for (piece = 1; piece < NAVAL_PIECES; piece++)
        for (great = 0; great < 2; great++) {
            navalPieceName(port_naval_piece(piece, NAVAL_ASK_SORT), port_naval_piece(piece, great ? NAVAL_ASK_GREAT : NAVAL_ASK_SMALL), name);
            port_naval_piece_name(piece, great, name);
        }
}

/* The music, once a frame: the song the screen wants (port_naval_song) is a bank of the disc's own, "m0" and its number, whose
 * first digit is the place the game gives it (sndBankSlotFromPath). It is read while the screen goes on; one that takes
 * another's place lets it fade first. */
enum { MUSIC = 1, FADE_MS = 400, QUIET = 25 }; /* MUSIC: the handle of what sndQueueMusicSequence plays */

static void music(void)
{
    s32 song = port_naval_song();

    if (w.quiet > 0) w.quiet--;
    if (song == 0) return;
    if (song != w.song) {
        char path[24];
        if (w.playing) {
            sndFadeOutHandle(MUSIC, FADE_MS);
            w.playing = 0;
            w.quiet = QUIET;
        }
        if (w.quiet > 0 || !sndIsBankLoaderIdle()) return;
        sprintf(path, "/sound/m0%03d", song);
        sndLoadBankAsync(path);
        w.song = song;
    } else if (!w.playing && sndIsBankLoaderIdle()) {
        w.playing = 1;
        sndQueueMusicSequence(0, song / 100, 0);
    }
}

void navalMenuOpen(void)
{
    u32 at;

    memZeroFill(&w, sizeof w);
    w.memory = fn_801E1C7C(2 * PICTURE + 32);
    at = ((u32)w.memory + 31) & ~31u;
    w.picture[0] = (u8 *)at;
    w.picture[1] = (u8 *)(at + PICTURE);
    memZeroFill(w.picture[0], 2 * PICTURE);
    giveNames();
    port_naval_menu_open();
    music();
    fadeInitTasks();
    fadeSetTransparent();
    fadeSetOpaque();
    fadeStartIn((f32)FADE);
}

static void corner(f32 x, f32 y, f32 depth, f32 u, f32 v)
{
    *(volatile f32 *)0xCC008000 = x;
    *(volatile f32 *)0xCC008000 = y;
    *(volatile f32 *)0xCC008000 = depth;
    *(volatile f32 *)0xCC008000 = u;
    *(volatile f32 *)0xCC008000 = v;
}

/* The state of a picture of `height` rows in a texture 512 wide: its texels as they are, over what is drawn. */
static void beginPicture(u32 *texture, void *texels, s32 height)
{
    njColorBlendingMode(0, 8);
    njColorBlendingMode(1, 6);
    fn_8029CB74();
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(7, 9, 1, 4, 0);
    GXSetVtxAttrFmt(7, 13, 1, 4, 0);
    GXInitTexObj(texture, texels, WIDTH, height, 4, 0, 0, 0); /* R5G6B5, clamped */
    GXInitTexObjLOD(texture, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    GXLoadTexObj(texture, 7);
    GXSetNumChans(0);
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GXSetTevDirect(0);
    GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
    GXSetTevOrder(0, 0, 7, 0xFF);
    GXSetTevSwapMode(0, 0, 0);
    GXSetTevColorIn(0, 15, 15, 15, 8);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(0, 7, 7, 7, 4);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
    GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
}

/* The picture is 400x240 for the 3DS's whole top screen: 800 of the console's points across, 80 past each side of its
 * 640. */
static void draw(void)
{
    static const f32 left = 4.0f / 512.0f, right = 404.0f / 512.0f, bottom = 240.0f / 256.0f;
    f32 depth = priorityToDepth(-2.0f); /* the fade is at -1 */

    beginPicture(w.texture, w.picture[w.now], HEIGHT);
    GXBegin(0x80, 7, 4);
    corner(-80.0f, 0.0f, depth, left, 0.0f);
    corner(720.0f, 0.0f, depth, right, 0.0f);
    corner(720.0f, 480.0f, depth, right, bottom);
    corner(-80.0f, 480.0f, depth, left, bottom);
    fn_80296F28();
}

/* -- the captains' plates over the battle ---------------------------------------------------------------- */

enum { PLATES_HEIGHT = 64, PLATES = WIDTH * PLATES_HEIGHT * 2 };
static struct {
    void *memory;
    u8 *picture[2];
    s32 now;
    u32 texture[8];
} plates;

static void drawPlate(f32 x, f32 y, f32 depth, s32 column)
{
    f32 w2 = (f32)(NAVAL_PLATE_WIDTH * 2), h2 = (f32)(NAVAL_PLATE_HEIGHT * 2);
    f32 u0 = (f32)column / 512.0f, u1 = (f32)(column + NAVAL_PLATE_WIDTH) / 512.0f, v1 = (f32)NAVAL_PLATE_HEIGHT / (f32)PLATES_HEIGHT;

    GXBegin(0x80, 7, 4);
    corner(x, y, depth, u0, 0.0f);
    corner(x + w2, y, depth, u1, 0.0f);
    corner(x + w2, y + h2, depth, u1, v1);
    corner(x, y + h2, depth, u0, v1);
}

void navalDrawPlates(void)
{
    s32 down = port_naval_plates();
    f32 depth, y;

    if (down == 0) return;
    if (plates.memory == 0) {
        u32 at;
        plates.memory = fn_801E1C7C(2 * PLATES + 32);
        if (plates.memory == 0) return;
        at = ((u32)plates.memory + 31) & ~31u;
        plates.picture[0] = (u8 *)at;
        plates.picture[1] = (u8 *)(at + PLATES);
        port_naval_plates_picture(0);
    }
    if (port_naval_plates_picture(plates.picture[plates.now ^ 1])) {
        plates.now ^= 1;
        DCStoreRange(plates.picture[plates.now], PLATES);
    }
    depth = priorityToDepth(-1.5f);
    y = 10.0f - (f32)(12 - down) * 9.0f;
    beginPicture(plates.texture, plates.picture[plates.now], PLATES_HEIGHT);
    port_hud_anchor(-100);
    drawPlate(10.0f, y, depth, 4);
    port_hud_anchor(100);
    drawPlate(630.0f - (f32)(NAVAL_PLATE_WIDTH * 2), y, depth, 4 + NAVAL_PLATE_WIDTH);
    port_hud_anchor(0);
    fn_80296F28();
}

void navalForgetPlates(void)
{
    if (plates.memory != 0) memFree(plates.memory);
    plates.memory = 0;
}

/* The match's battle: a new game with the captain's four officers, since the ship battle has four crew members give the
 * orders, in the match's scene. The captain's saved game is not touched. */
static void sail(void)
{
    char scene[16];
    s32 i;

    port_naval_sail();
    scptClearSavedVariables();
    partyInitNewGameState();
    memZeroFill(lbl_8030A794, 0xCC0);
    scptSetSystemVar15(0);
    lbl_803475D4 = 1;
    for (i = 0; i < 4; i++) partyInsertCharacter(port_naval_officer(i));
    sprintf(scene, "ME%03dA.sct", port_naval_arena());
    mapPrepareWarpByName(scene);
    mainSetMode(6);
}

int navalMenuUpdate(void)
{
    s32 sound;

    if (w.state == OPENING || w.state == SHOWN) {
        s32 next = port_naval_menu_step();
        if (w.state == OPENING && lbl_80347508 != 1) w.state = SHOWN;
        if (port_naval_menu_picture(w.picture[w.now ^ 1])) {
            w.now ^= 1;
            w.any = 1;
            DCStoreRange(w.picture[w.now], PICTURE);
        }
        sound = port_naval_sound();
        if (sound >= 0) sndPlaySequence(1, 1, sound);
        if (next != NAVAL_NEXT_STAYS) {
            w.next = next;
            w.state = CLOSING;
            fadeSetTransparent();
            fadeStartOut((f32)FADE);
            if (w.playing) sndFadeOutHandle(MUSIC, FADE_MS);
        } else music();
    } else if (w.state == CLOSING && lbl_80347508 != 1) {
        sndWaitForBankLoad();
        if (w.song > 0) sndUnloadBankAndLaterGroups(w.song / 100);
        port_naval_menu_close();
        memFree(w.memory);
        w.memory = 0;
        w.state = GONE;
        fadeRequestTaskStop();
        taskUpdateAll();
        taskUpdateAll();
        if (w.next == NAVAL_NEXT_BATTLE) sail();
        return w.next;
    }
    if (w.any) draw();
    taskUpdateAll();
    return NAVAL_NEXT_STAYS;
}
