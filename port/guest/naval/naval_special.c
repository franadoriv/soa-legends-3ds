/* The great cannons' scenes (docs/naval-battles.md, "The great cannons"). The story tells each in the script of the scene
 * its ship fights in: a part named _SP_ATTACK that the scene's own part calls every frame, and that does something when the
 * engine asks for a great cannon: 1 to load and 2 to show the captain's, 3 and 4 the rival's. A match's scene is another
 * one, so the scripts of the two ships are kept beside it, and what is asked for goes to the script of the ship that
 * fires. A ship that changes sides changes its numbers there too, as naval_models.c does with its pieces. */
#include "naval.h"
#include "game/memory.h"
#include "game/model/mld_group.h"
#include "game/script/rdt_scriptact.h"
#include "game/system/fio.h"

extern s32 sprintf(char *, const char *, ...);
extern s32 strcmp(const char *, const char *);
extern const char lbl_802B2364[]; /* a scene's script: folder, number, letter */
extern char *lbl_8034746C;        /* the folder */

enum {
    ASKED = 0x10A, /* the script's byte with what is asked for */
    RIVAL = 9000, PIECES = 100,
    FOLLOWED = 8,                    /* the piece an effect follows, of its parameters; by which node, the next one: 0 none */
    NUMBER = 0x04000000, END = 0x1D, /* a number in a script: NUMBER, the number, END */
    CAPTAIN = 0x5000000A,            /* the captain's ship, a variable of the scripts... */
    PLAYER = 0xFFFF,                 /* ... that holds this, not the ship's number: a script waits for ever for a ship 0 */
    OTHER = 75,                      /* a variable no script uses */
    ENTER = 0x1A, PLACE = 0x1F, LEAVE = 0x29 /* what a script does with a piece */
};

typedef struct Label { u32 at; char name[16]; } Label;

static struct { u8 *file; u32 *attack; s32 changed; } special[2]; /* the other captain's and this one's */
static s32 firing;                                                /* whose is under way */

static u32 *part(const Label *label, s32 count, u8 *code, const char *name)
{
    for (; count > 0; count--, label++) {
        if (strcmp(label->name, name) == 0) return (u32 *)(code + (label->at & ~3));
    }
    return 0;
}

/* The ships change sides: the numbers from 9000 on are the captain's, and those of the captain's pieces the rival's. */
static void changeSides(scptWord *word, s32 count, s32 toCaptain)
{
    s32 i, number;

    for (i = 1; i + 2 < count; i++) {
        if (word[i].word == CAPTAIN && word[i + 1].word == END) word[i].word = CAPTAIN - 10 + OTHER;
        if (word[i].word != NUMBER || word[i + 2].word != END) continue;
        if (!(word[i + 1].floatValue > 0.0f && word[i + 1].floatValue < (f32)(RIVAL + PIECES))) continue;
        number = (s32)word[i + 1].floatValue;
        if (number >= RIVAL) {
            if (number == RIVAL) word[i + 1].floatValue = (f32)PLAYER;
            else if (toCaptain) word[i + 1].floatValue = (f32)(number - RIVAL);
        } else if (!toCaptain && number < PIECES && (word[i - 1].word == ENTER || word[i - 1].word == PLACE || word[i - 1].word == LEAVE))
            word[i + 1].floatValue = (f32)(number + RIVAL);
    }
}

static void loadOne(s32 own)
{
    char path[0x40];
    akFioFile *file;
    u32 size;
    s32 count, there = port_naval_ship(own, NAVAL_ASK_RIVAL_THERE);
    u8 *code;
    s32 akFioReadToBuffer();

    sprintf(path, lbl_802B2364, lbl_8034746C, port_naval_ship(own, NAVAL_ASK_SCENE), 'a');
    file = fioOpen(path);
    if (file == 0) return;
    size = (file->alignedOutputSize + 31) & ~31;
    special[own].file = memCallocField(1, size);
    if (special[own].file != 0) ((s32 (*)())akFioReadToBuffer)(file, special[own].file, size);
    fioClose(file);
    if (special[own].file == 0) return;
    count = *(s32 *)(special[own].file + 8);
    code = special[own].file + 12 + count * sizeof(Label);
    special[own].changed = there == own; /* the captain's ship was the rival's there, or the other way round */
    special[own].attack = part((const Label *)(special[own].file + 12), count, code, "_SP_ATTACK");
    if (there == own) changeSides((scptWord *)code, (s32)(size - (code - special[own].file)) / 4, there);
}

void navalLoadSpecials(void)
{
    s32 own;

    navalForgetSpecials();
    for (own = 0; own < 2; own++) {
        if (port_naval_ship(own, NAVAL_ASK_SPECIAL)) loadOne(own);
    }
}

void navalForgetSpecials(void)
{
    s32 own;

    for (own = 0; own < 2; own++) {
        if (special[own].file != 0) memFreeField(special[own].file);
        special[own].file = 0;
        special[own].attack = 0;
    }
}

/* A script calls a part of itself: where it goes. */
void *navalCall(void *to)
{
    s32 asked = lbl_80310A1C[ASKED];

    if (asked < 1 || asked > 4) return to;
    if (to != part(lbl_8030CEA0.labelTable, lbl_8030CEA0.labelCount, lbl_8030CEA0.bytecode, "_SP_ATTACK")) return to;
    firing = asked <= 2;
    if (special[firing].attack == 0) return to;
    lbl_8030CEA0.systemVariables[OTHER] = RIVAL;
    lbl_80310A1C[ASKED] = (asked - 1) % 2 + (port_naval_ship(firing, NAVAL_ASK_RIVAL_THERE) ? 3 : 1);
    return special[firing].attack;
}

/* The file of a great cannon's lights and smoke, just loaded: each follows a piece by its number, and the ships have
 * changed theirs. */
void navalSortSpecial(mldGroup *group)
{
    u32 i;
    s32 k, *number;

    if (!special[firing].changed) return;
    for (i = 0; i < group->count; i++) {
        mldParameters *parameters = group->entries[i].parameters;
        if (parameters == 0) continue;
        for (k = 0; k < parameters->count; k++) {
            number = &parameters->value[k].s;
            if (k == FOLLOWED && k + 1 < parameters->count && *number == 0 && number[1] != 0) *number = RIVAL;
            else if (*number >= RIVAL && *number < RIVAL + PIECES) *number -= RIVAL;
        }
    }
}
