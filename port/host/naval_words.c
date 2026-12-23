/* What the naval battles' screens say of pieces, orders and states: naval_words.h. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "naval_words.h"

const char *const naval_phase_names[NAVAL_PHASES] = {"I", "II", "III", "IV"};

static const struct { const char *name, *icon, *story; } states[NAVAL_STATES] = {
    {NAVAL_SAYS("Stronger"), "state-stronger", NAVAL_SAYS("Your ship hits harder and takes less.")},
    {NAVAL_SAYS("Weaker"), "state-weaker", NAVAL_SAYS("The other ship hits softer and takes more.")},
    {NAVAL_SAYS("Silenced"), "state-silenced", NAVAL_SAYS("The other ship casts no spells.")},
    {NAVAL_SAYS("Quick"), "state-quick", NAVAL_SAYS("Your ship acts first and is harder to hit.")},
    {NAVAL_SAYS("First blow"), "state-primed", NAVAL_SAYS("Much more damage and aim, and less taken.")},
    {NAVAL_SAYS("Sharp"), "state-sharp", NAVAL_SAYS("Critical hits come far more often.")},
    {NAVAL_SAYS("Thrifty"), "state-thrifty", NAVAL_SAYS("Every order costs half the spirit.")},
    {NAVAL_SAYS("Second wind"), "state-recovers", NAVAL_SAYS("Each turn gives twice the spirit.")},
    {NAVAL_SAYS("Shell"), "state-shell", NAVAL_SAYS("No gun does damage to your ship.")},
    {NAVAL_SAYS("Ward"), "state-ward", NAVAL_SAYS("No spell or moon's bomb does damage to your ship.")}
};
static const char *const burns[NAVAL_ELEMENTS] = {
    NAVAL_SAYS("It burns with the green moon: some ships fear it, some do not."), NAVAL_SAYS("It burns with the red moon: some ships fear it, some do not."),
    NAVAL_SAYS("It burns with the purple moon: some ships fear it, some do not."), NAVAL_SAYS("It burns with the blue moon: some ships fear it, some do not."),
    NAVAL_SAYS("It burns with the yellow moon: some ships fear it, some do not."), NAVAL_SAYS("It burns with the silver moon: some ships fear it, some do not.")
};
static const char *const harms[NAVAL_ELEMENTS] = {
    NAVAL_SAYS("The green moon's harm: it never misses, and only magic armour stops it."), NAVAL_SAYS("The red moon's harm: it never misses, and only magic armour stops it."),
    NAVAL_SAYS("The purple moon's harm: it never misses, and only magic armour stops it."), NAVAL_SAYS("The blue moon's harm: it never misses, and only magic armour stops it."),
    NAVAL_SAYS("The yellow moon's harm: it never misses, and only magic armour stops it."), NAVAL_SAYS("The silver moon's harm: it never misses, and only magic armour stops it.")
};
static const char *const post_names[11] = {
    NAVAL_SAYS("Helm"), NAVAL_SAYS("Hull"), NAVAL_SAYS("Gunner"), NAVAL_SAYS("Lookout"), NAVAL_SAYS("Hold"), NAVAL_SAYS("Engine room"),
    NAVAL_SAYS("Galley"), NAVAL_SAYS("Deck"), NAVAL_SAYS("Sick bay"), NAVAL_SAYS("Watch"), NAVAL_SAYS("Signals")
};

const char *naval_state_name(int state) { return state >= 0 && state < NAVAL_STATES ? naval_word(states[state].name) : ""; }
const char *naval_state_icon(int state) { return state >= 0 && state < NAVAL_STATES ? states[state].icon : NULL; }

const char *naval_weapon_icon(int kind, int small)
{
    static const char *const icons[4][2] = {
        {"order-cannon", "order-cannon-small"}, {"order-battery", "order-battery-small"},
        {"order-torpedo", "order-torpedo-small"}, {"order-great", "order-great-small"}
    };
    return kind >= 0 && kind < 4 ? icons[kind][small != 0] : NULL;
}

const char *naval_piece_icon(int piece)
{
    static const char *const stones[NAVAL_ELEMENTS] = { /* as the room's stones are numbered */
        "stone-1-small", "stone-0-small", "stone-4-small", "stone-2-small", "stone-3-small", "stone-5-small"
    };
    const NavalPiece *p = &naval_pieces[piece > 0 && piece < NAVAL_PIECES ? piece : 0];
    static const char *const icons[] = {NULL, NULL, "part-prow-small", "part-engine-small", "part-deck-small", "order-item-small", "order-magic-small", "order-crew-small", "officer-small"};

    if (p->sort == NAVAL_GUN_PIECE) return naval_weapon_icon(p->kind, 1);
    if (p->sort == NAVAL_SPELL) {
        const NavalThing *t = &p->thing; /* a spell's moon: its own when it does harm, else the one such spells belong to */
        int moon = t->effect == NAVAL_HARM ? t->element : t->effect == NAVAL_MEND ? NAVAL_GREEN : t->state == NAVAL_BOOSTED ? NAVAL_RED
                 : t->state == NAVAL_SILENCED ? NAVAL_PURPLE : t->state == NAVAL_QUICK ? NAVAL_BLUE : NAVAL_YELLOW;
        return stones[moon];
    }
    return icons[p->sort];
}

const char *naval_order_icon(const NavalShip *ship, int kind, int what, int small)
{
    static const char *const uses[3][2] = {{"order-item", "order-item-small"}, {"order-magic", "order-magic-small"}, {"order-crew", "order-crew-small"}};

    if (kind == NAVAL_GUARD) return small ? "order-guard-small" : "order-guard";
    if (kind == NAVAL_USE && what < NAVAL_THINGS) return uses[what / NAVAL_PLACES][small != 0];
    if (kind == NAVAL_FIRE && what < NAVAL_WEAPONS && ship->weapon[what].kind != NAVAL_NO_WEAPON) return naval_weapon_icon(ship->weapon[what].kind, small);
    return small ? "order-focus-small" : "order-focus";
}

/* Adds to what `out` already says. */
static void __attribute__((format(printf, 3, 4))) add(char *out, size_t room, const char *format, ...)
{
    size_t used = strlen(out);
    va_list list;

    va_start(list, format);
    if (used < room) vsnprintf(out + used, room - used, format, list);
    va_end(list);
}

void naval_thing_words(const NavalShip *ship, const NavalThing *thing, int32_t harm, char out[32])
{
    switch (thing->effect) {
    case NAVAL_HARM: snprintf(out, 32, naval_word("about %d"), (int)harm); break;
    case NAVAL_MEND: snprintf(out, 32, naval_word("+%d hull"), (int)(ship->hull * thing->amount / 100)); break;
    case NAVAL_GIVE_SPIRIT:
        if (thing->amount == NAVAL_ALL) snprintf(out, 32, "%s", naval_word("all the spirit"));
        else snprintf(out, 32, naval_word("+%d spirit"), thing->amount);
        break;
    case NAVAL_GIVE_MAGIC: snprintf(out, 32, naval_word("+%d magic each"), thing->amount); break;
    case NAVAL_SET_STATE:
        snprintf(out, 32, "%s, ", naval_state_name(thing->state));
        add(out, 32, naval_word(thing->turns == 1 ? "%d turn" : "%d turns"), thing->turns);
        break;
    default: out[0] = 0; break;
    }
}

static void gift(char out[64], const char *what, int value)
{
    if (value && out[0]) add(out, 64, " ");
    if (value) add(out, 64, naval_word(what), value);
}

void naval_piece_figures(int ship, const NavalFit *with, int piece, char out[64])
{
    const NavalPiece *p = &naval_pieces[piece];
    NavalFit fit;
    NavalShip made;

    out[0] = 0;
    if (with) fit = *with;
    else memset(&fit, 0, sizeof fit);
    switch (p->sort) {
    case NAVAL_GUN_PIECE: {
        const NavalWeapon *w = &made.weapon[0];
        fit.place[0] = (uint8_t)piece;
        naval_fit_ship(ship, &fit, &made);
        snprintf(out, 64, naval_word("power %d  aim %d  spirit %d"), w->power, w->accuracy, w->cost);
        break;
    }
    case NAVAL_FIGUREHEAD: snprintf(out, 64, naval_word("magic armour +%d"), p->power); break;
    case NAVAL_ENGINE: snprintf(out, 64, naval_word("dodge +%d"), p->power); break;
    case NAVAL_DECK: snprintf(out, 64, naval_word("armour +%d"), p->power); break;
    case NAVAL_ITEM: case NAVAL_SPELL: case NAVAL_MATE: {
        char words[32];
        if (p->help) {
            static const char *const helps[] = {
                "", NAVAL_SAYS("+%d armour"), NAVAL_SAYS("+%d magic armour"), NAVAL_SAYS("+%d dodge"), NAVAL_SAYS("+%d turns quick"),
                NAVAL_SAYS("+%d spirit in focus"), NAVAL_SAYS("+%d critical"), NAVAL_SAYS("+%d%% with cannons"), NAVAL_SAYS("+%d%% with batteries"),
                NAVAL_SAYS("+%d torpedo aim"), NAVAL_SAYS("+%d%% great cannon"), NAVAL_SAYS("+%d use of each thing")
            };
            snprintf(out, 64, naval_word(helps[p->help]), p->power);
            break;
        }
        naval_fit_ship(ship, &fit, &made);
        if (p->thing.effect == NAVAL_HARM) snprintf(words, sizeof words, naval_word("power %d"), p->thing.amount * (p->sort == NAVAL_SPELL ? 100 + made.magic : 100) / 100);
        else naval_thing_words(&made, &p->thing, 0, words);
        if (p->sort == NAVAL_ITEM) snprintf(out, 64, "%s  x%d", words, p->thing.uses);
        else {
            snprintf(out, 64, "%s  ", words);
            add(out, 64, naval_word("spirit %d"), p->thing.cost);
        }
        break;
    }
    case NAVAL_OFFICER_PIECE: {
        const NavalOfficer *o = &p->officer;
        gift(out, NAVAL_SAYS("guns %+d%%"), o->guns), gift(out, NAVAL_SAYS("magic %+d%%"), o->magic);
        gift(out, NAVAL_SAYS("crit %+d%%"), o->sharp), gift(out, NAVAL_SAYS("harm %+d%%"), -o->cover);
        break;
    }
    default: break;
    }
}

void naval_piece_story(int ship, int piece, char out[NAVAL_STORY])
{
    const NavalPiece *p = &naval_pieces[piece];
    int moon = p->sort == NAVAL_GUN_PIECE ? p->element : p->thing.element;

    (void)ship;
    out[0] = 0;
    switch (p->sort) {
    case NAVAL_NOTHING: add(out, NAVAL_STORY, "%s", naval_word("Nothing: the place stays empty and weighs nothing.")); break;
    case NAVAL_GUN_PIECE:
        if (p->kind == NAVAL_CANNON) add(out, NAVAL_STORY, "%s", naval_word("A cannon: one strong volley in its phase."));
        else if (p->kind == NAVAL_BATTERY) add(out, NAVAL_STORY, naval_word(p->reach == 1 ? "A battery: fires in its phase and may go on for %d phase more, paying each time."
                                                                                             : "A battery: fires in its phase and may go on for %d phases more, paying each time."), p->reach);
        else add(out, NAVAL_STORY, naval_word("A torpedo: hits in a later phase, at most %d after it leaves."), p->reach);
        if (moon < NAVAL_ELEMENTS) add(out, NAVAL_STORY, "\n%s", naval_word(burns[moon]));
        break;
    case NAVAL_FIGUREHEAD: add(out, NAVAL_STORY, "%s", naval_word("Magic armour: spells and the moons' bombs do less to the ship.")); break;
    case NAVAL_ENGINE: add(out, NAVAL_STORY, "%s", naval_word("An engine: the other captain's guns miss more.")); break;
    case NAVAL_DECK: add(out, NAVAL_STORY, "%s", naval_word("Armour: guns and plain bombs do less to the ship.")); break;
    case NAVAL_OFFICER_PIECE:
        add(out, NAVAL_STORY, naval_word("Gives the orders of one phase in every turn, and lends it these gifts.\nSpells in a battle: %d"), p->officer.points);
        break;
    default: {
        const NavalThing *t = &p->thing;
        if (p->sort == NAVAL_MATE) add(out, NAVAL_STORY, "%s. ", naval_word(post_names[p->kind % 11]));
        if (p->help) add(out, NAVAL_STORY, "%s", naval_word("Helps the whole battle without an order."));
        else if (t->effect == NAVAL_HARM && moon < NAVAL_ELEMENTS) add(out, NAVAL_STORY, "%s", naval_word(harms[moon]));
        else if (t->effect == NAVAL_HARM) add(out, NAVAL_STORY, "%s", naval_word("A bomb: it never misses; armour holds it back."));
        else if (t->effect == NAVAL_MEND) add(out, NAVAL_STORY, naval_word("Gives back %d%% of the hull."), t->amount);
        else if (t->effect == NAVAL_GIVE_SPIRIT) add(out, NAVAL_STORY, "%s", naval_word("Gives spirit at once."));
        else if (t->effect == NAVAL_GIVE_MAGIC) add(out, NAVAL_STORY, "%s", naval_word("Every officer may cast a few spells more."));
        else if (t->effect == NAVAL_SET_STATE) add(out, NAVAL_STORY, "%s", naval_word(states[t->state].story));
        if (p->sort == NAVAL_MATE && !p->help) add(out, NAVAL_STORY, "\n%s", naval_word("Once in a battle, by an order."));
        if (p->sort == NAVAL_SPELL) add(out, NAVAL_STORY, "\n%s", naval_word("Takes one of the officer's spells each time."));
        break;
    }
    }
}
