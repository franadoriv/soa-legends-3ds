/* The models of a match's battle (docs/naval-battles.md, "Any two ships"). The disc keeps each ship inside the scenes it
 * fights in, a captain's ship and a rival in each. A match's scene is one of the story's free battles, and its two
 * ships come from wherever they are: the files are loaded side by side, only the pieces wanted become objects, and a ship
 * that changes sides gets the numbers of its new side: 0 to 99 and shots 46000 on for this captain's, 9000 to 9099 and
 * shots 46500 on for the other's. */
#include "naval.h"
#include "game/model/mld_group.h"
#include "game/memory.h"

extern s32 strncmp(const char *, const char *, u32);
extern s32 sprintf(char *, const char *, ...);
extern void *memcpy(void *, const void *, u32);
extern mldGroup *mldTakeLoadedGroup(fioLoadHandle *);
extern fioLoadHandle *mldRequestGroupLoad(char *, u16);

extern const char lbl_802B2374[]; /* a scene's model file: folder, number, letter */
extern char *lbl_8034746C;        /* the folder */

enum {
    PIECES = 100, SHOTS = 500, CAPTAIN_SHOTS = 46000,
    RIVAL = 9000, RIVAL_SHOTS = CAPTAIN_SHOTS + SHOTS,
    LEADER = 14, /* a piece's parameter: its ship's number; of a ship, the game's definition */
    FILES = 2    /* besides the scene's own */
};

static fioLoadHandle *files[FILES];
static char paths[FILES][0x40];
static struct { mldGroup *group; void *table; } tables[FILES + 1];
static struct { mldEntry *entries; s32 count; } story; /* the scene's file as it is on the disc */

static s32 begins(const char *name, const char *with, s32 length) { return strncmp(name, with, length) == 0; }

/* Whose piece an entry is in its file: 1 the captain's ship, 2 the rival's, 0 the scene's. */
static s32 owner(const mldEntry *entry)
{
    s32 id = entry->id & 0xFFFF;

    if (begins(entry->name, "sb_root", 7) || begins(entry->name, "sb_croot", 8)) return 0;
    if (!begins(entry->name, "sb_", 3) && !begins(entry->name, "nametag", 7)) return 0;
    if (id < PIECES || (id >= CAPTAIN_SHOTS && id < CAPTAIN_SHOTS + SHOTS)) return 1;
    if ((id >= RIVAL && id < RIVAL + PIECES) || (id >= RIVAL_SHOTS && id < RIVAL_SHOTS + SHOTS)) return 2;
    return 0;
}

static s32 numberFor(s32 id, s32 own)
{
    if (id >= CAPTAIN_SHOTS) return CAPTAIN_SHOTS + (id - CAPTAIN_SHOTS) % SHOTS + (own ? 0 : SHOTS);
    return id % RIVAL + (own ? 0 : RIVAL);
}

static s32 isShot(s32 value) { return value >= CAPTAIN_SHOTS && value < RIVAL_SHOTS + SHOTS; }

/* A ship's piece for one of the two sides, its parameters copied to `room`; the room taken. */
static u32 piece(mldEntry *out, const mldEntry *entry, s32 own, u32 *room)
{
    const mldParameters *from = entry->parameters;
    mldParameters *to = (mldParameters *)room;
    u32 i, count = from->count;

    memcpy(out, entry, sizeof *out);
    out->id = numberFor(entry->id & 0xFFFF, own);
    out->parameters = to;
    for (i = 0; i < count; i++) {
        s32 value = from->value[i].s;
        if (i > LEADER && isShot(value)) value = numberFor(value, own);
        else if (i > LEADER && isShot(-value)) value = -numberFor(-value, own);
        to->value[i].s = value;
    }
    for (; i <= LEADER; i++) to->value[i].s = 0;
    to->count = i;
    if (begins(entry->name, "sb_ship", 7)) {
        s32 definition = port_naval_ship(own, NAVAL_ASK_DEFINITION);
        to->value[LEADER].s = own || definition < NAVAL_RIVAL ? 0 : definition - NAVAL_RIVAL;
    } else to->value[LEADER].s = own ? 0 : RIVAL;
    return i + 1;
}

/* A file is in memory and its objects are about to be made: what of it a match wants. */
void navalSortGroup(mldGroup *group, const char *path)
{
    const char *name = path, *at;
    s32 scene, own, pass, side;
    u32 i, count = 0, words = 0;
    mldEntry *out = 0;
    u32 *room = 0;

    for (at = path; *at; at++) {
        if (*at == '/') name = at + 1;
    }
    if ((name[0] == 'b' || name[0] == 'k') && name[1] >= '0' && name[1] <= '9') navalSortSpecial(group);
    if (name[0] != 'a' && name[0] != 'A') return;
    scene = (name[1] - '0') * 100 + (name[2] - '0') * 10 + (name[3] - '0');
    for (i = 0; i <= FILES && tables[i].group != 0; i++) {}
    if (i > FILES) return;
    side = i;
    for (pass = 0; pass < 2; pass++) { /* measured, then made */
        if (pass) {
            tables[side].table = fn_801E1C7C(count * sizeof *out + words * 4);
            tables[side].group = group;
            out = tables[side].table;
            room = (u32 *)(out + count);
            count = 0;
        }
        for (own = 1; own >= -1; own--) { /* this captain's ship, the other's, the scene's own objects */
            s32 wanted = own < 0 ? 0 : port_naval_ship(own, NAVAL_ASK_RIVAL_THERE) + 1;
            if (scene != (own < 0 ? port_naval_arena() : port_naval_ship(own, NAVAL_ASK_SCENE))) continue;
            for (i = 0; i < group->count; i++) {
                const mldEntry *entry = &group->entries[i];
                if (owner(entry) != wanted) continue;
                if (!pass) {
                    if (own >= 0) words += (entry->parameters->count > LEADER + 1 ? entry->parameters->count : LEADER + 1) + 1;
                } else {
                    if (own >= 0) room += piece(&out[count], entry, own, room);
                    else memcpy(&out[count], entry, sizeof *out);
                    out[count].index = count;
                }
                count++;
            }
        }
        if (count == 0) return;
    }
    if (scene == port_naval_arena()) {
        story.entries = group->entries;
        story.count = group->count;
    }
    group->entries = out;
    group->count = count;
}

static const mldVector *place(const mldEntry *entry) { return (const mldVector *)((const u8 *)entry + 0x44); }

static f32 size(f32 value) { return value < 0.0f ? -value : value; }

static f32 reach(const mldEntry *entries, s32 count, s32 side)
{
    f32 most = 1.0f;

    for (; count > 0; count--, entries++) {
        const mldVector *at = place(entries);
        if (owner(entries) != side || begins(entries->name, "nametag", 7) || begins(entries->name, "sb_ship", 7) ||
            begins(entries->name, "sb_point", 8) || (entries->id & 0xFFFF) >= CAPTAIN_SHOTS) continue;
        if (size(at->x) > most) most = size(at->x);
        if (size(at->y) > most) most = size(at->y);
        if (size(at->z) > most) most = size(at->z);
    }
    return most;
}

/* How far the pieces of a ship of this match stand from its middle. */
f32 navalShipReach(s32 own)
{
    f32 most = 1.0f, one;
    s32 i;

    for (i = 0; i <= FILES; i++) {
        if (tables[i].group == 0) continue;
        one = reach(tables[i].group->entries, tables[i].group->count, own ? 1 : 2);
        if (one > most) most = one;
    }
    return most;
}

static s32 gunSlot(const mldEntry *entry)
{
    return begins(entry->name, "sb_gun", 6) && entry->parameters->count > 15 ? entry->parameters->value[15].s : -1;
}

/* The scene's cameras look at pieces of the ships it had: for a piece of those, the one of today's ship that is most
 * like it, by its kind, its gun's place among the four and where it is. */
s32 navalCameraTarget(s32 id)
{
    s32 own = id < PIECES, side = own ? 1 : 2, i, k, best = own ? 0 : RIVAL;
    const mldEntry *was = 0;
    f32 bestFar = 1.0e9f, wasReach;

    if (!own && (id < RIVAL || id >= RIVAL + PIECES)) return id;
    if (port_naval_ship(own, NAVAL_ASK_SCENE) == port_naval_arena() && port_naval_ship(own, NAVAL_ASK_RIVAL_THERE) == !own) return id;
    for (i = 0; i < story.count; i++) {
        if ((s32)(story.entries[i].id & 0xFFFF) == id) was = &story.entries[i];
    }
    if (was == 0) return best;
    wasReach = reach(story.entries, story.count, side);
    for (k = 0; k <= FILES; k++) {
        const mldGroup *group = tables[k].group;
        f32 nowReach;
        if (group == 0) continue;
        nowReach = reach(group->entries, group->count, side);
        for (i = 0; i < (s32)group->count; i++) {
            const mldEntry *entry = &group->entries[i];
            const mldVector *a = place(entry), *b = place(was);
            f32 far;
            if (owner(entry) != side || (entry->id & 0xFFFF) >= CAPTAIN_SHOTS) continue;
            far = size(a->x / nowReach - b->x / wasReach) + size(a->y / nowReach - b->y / wasReach) + size(a->z / nowReach - b->z / wasReach);
            if (!begins(entry->name, was->name, 6)) far += 10.0f;
            if (gunSlot(entry) != gunSlot(was)) far += 5.0f;
            if (far < bestFar) bestFar = far, best = entry->id & 0xFFFF;
        }
    }
    return best;
}

/* The group's memory is about to go: its table with it. */
void navalForgetGroup(mldGroup *group)
{
    s32 i;

    for (i = 0; i <= FILES; i++) {
        if (tables[i].group != group || group == 0) continue;
        memFree(tables[i].table);
        story.count = 0;
        tables[i].group = 0;
        tables[i].table = 0;
    }
}

/* The ships that are not in the scene's own file, this captain's first: the battle's first ship is the captain's. */
void navalRequestModels(void)
{
    s32 i, scene, own = port_naval_ship(1, NAVAL_ASK_SCENE);

    for (i = 0; i < FILES; i++) {
        scene = i ? port_naval_ship(0, NAVAL_ASK_SCENE) : own;
        files[i] = 0;
        if (scene == port_naval_arena() || (i && scene == own)) continue;
        sprintf(paths[i], lbl_802B2374, lbl_8034746C, scene, 'a');
        files[i] = mldRequestGroupLoad(paths[i], 0x7FFF);
    }
    navalLoadSpecials();
}

s32 navalModelsLoaded(void)
{
    s32 i, waiting = 0;

    for (i = 0; i < FILES; i++) {
        if (files[i] == 0) continue;
        if (mldTakeLoadedGroup(files[i]) != 0) files[i] = 0;
        else waiting = 1;
    }
    return !waiting;
}
