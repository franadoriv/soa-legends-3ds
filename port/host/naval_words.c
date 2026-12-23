/* What the naval battles' screens say of pieces, orders and states: naval_words.h. */
#include <stdio.h>
#include <string.h>

#include "naval_words.h"

const char *const naval_phase_names[NAVAL_PHASES] = {"I", "II", "III", "IV"};

static const struct { const char *name, *icon, *story; } states[NAVAL_STATES] = {
    {"Stronger", "state-stronger", "Your ship hits harder and takes less."},
    {"Weaker", "state-weaker", "The other ship hits softer and takes more."},
    {"Silenced", "state-silenced", "The other ship casts no spells."},
    {"Quick", "state-quick", "Your ship acts first and is harder to hit."},
    {"First blow", "state-primed", "Much more damage and aim, and less taken."},
    {"Sharp", "state-sharp", "Critical hits come far more often."},
    {"Thrifty", "state-thrifty", "Every order costs half the spirit."},
    {"Second wind", "state-recovers", "Each turn gives twice the spirit."},
    {"Shell", "state-shell", "No gun does damage to your ship."},
    {"Ward", "state-ward", "No spell or moon's bomb does damage to your ship."}
};
static const char *const element_names[NAVAL_ELEMENTS] = {"green", "red", "purple", "blue", "yellow", "silver"};
static const char *const post_names[11] = {
    "Helm", "Hull", "Gunner", "Lookout", "Hold", "Engine room", "Galley", "Deck", "Sick bay", "Watch", "Signals"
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

void naval_thing_words(const NavalShip *ship, const NavalThing *thing, int32_t harm, char out[32])
{
    switch (thing->effect) {
    case NAVAL_HARM: snprintf(out, 32, "%s %d", naval_word("about"), (int)harm); break;
    case NAVAL_MEND: snprintf(out, 32, "+%d %s", (int)(ship->hull * thing->amount / 100), naval_word("hull")); break;
    case NAVAL_GIVE_SPIRIT:
        if (thing->amount == NAVAL_ALL) snprintf(out, 32, "%s", naval_word("all the spirit"));
        else snprintf(out, 32, "+%d %s", thing->amount, naval_word("spirit"));
        break;
    case NAVAL_GIVE_MAGIC: snprintf(out, 32, "+%d %s", thing->amount, naval_word("magic each")); break;
    case NAVAL_SET_STATE:
        snprintf(out, 32, "%s, %d %s", naval_state_name(thing->state), thing->turns, naval_word(thing->turns == 1 ? "turn" : "turns"));
        break;
    default: out[0] = 0; break;
    }
}

static void gift(char *out, size_t room, size_t *used, const char *what, int value)
{
    if (value && *used < room) *used += (size_t)snprintf(out + *used, room - *used, "%s%s %+d%%", *used ? " " : "", what, value);
}

void naval_piece_figures(int ship, const NavalFit *with, int piece, char out[48])
{
    const NavalPiece *p = &naval_pieces[piece];
    NavalFit fit;
    NavalShip made;
    size_t used = 0;

    out[0] = 0;
    if (with) fit = *with;
    else memset(&fit, 0, sizeof fit);
    switch (p->sort) {
    case NAVAL_GUN_PIECE: {
        const NavalWeapon *w = &made.weapon[0];
        fit.place[0] = (uint8_t)piece;
        naval_fit_ship(ship, &fit, &made);
        snprintf(out, 48, "%s %d  %s %d  %s %d", naval_word("power"), w->power, naval_word("aim"), w->accuracy, naval_word("spirit"), w->cost);
        break;
    }
    case NAVAL_FIGUREHEAD: snprintf(out, 48, "%s +%d", naval_word("magic armour"), p->power); break;
    case NAVAL_ENGINE: snprintf(out, 48, "%s +%d", naval_word("dodge"), p->power); break;
    case NAVAL_DECK: snprintf(out, 48, "%s +%d", naval_word("armour"), p->power); break;
    case NAVAL_ITEM: case NAVAL_SPELL: case NAVAL_MATE: {
        char words[32];
        if (p->help) {
            static const char *const helps[] = {"", "armour", "magic armour", "dodge", "turns quick", "spirit when focusing", "critical",
                                                "% with cannons", "% with batteries", "torpedo aim", "% great cannon", "use of each thing"};
            snprintf(out, 48, "+%d%s%s", p->power, helps[p->help][0] == '%' ? "" : " ", naval_word(helps[p->help]));
            break;
        }
        naval_fit_ship(ship, &fit, &made);
        if (p->thing.effect == NAVAL_HARM) snprintf(words, sizeof words, "%s %d", naval_word("power"), p->thing.amount * (p->sort == NAVAL_SPELL ? 100 + made.magic : 100) / 100);
        else naval_thing_words(&made, &p->thing, 0, words);
        if (p->sort == NAVAL_ITEM) snprintf(out, 48, "%s  x%d", words, p->thing.uses);
        else snprintf(out, 48, "%s  %s %d", words, naval_word("spirit"), p->thing.cost);
        break;
    }
    case NAVAL_OFFICER_PIECE: {
        const NavalOfficer *o = &p->officer;
        gift(out, 48, &used, naval_word("guns"), o->guns), gift(out, 48, &used, naval_word("magic"), o->magic);
        gift(out, 48, &used, naval_word("crit"), o->sharp), gift(out, 48, &used, naval_word("harm"), -o->cover);
        break;
    }
    default: break;
    }
}

void naval_piece_story(int ship, int piece, char out[200])
{
    const NavalPiece *p = &naval_pieces[piece];
    int moon = p->sort == NAVAL_GUN_PIECE ? p->element : p->thing.element;
    const char *element = moon < NAVAL_ELEMENTS ? naval_word(element_names[moon]) : NULL;

    (void)ship;
    out[0] = 0;
    switch (p->sort) {
    case NAVAL_NOTHING: snprintf(out, 200, "%s", naval_word("Nothing: the place stays empty and weighs nothing.")); break;
    case NAVAL_GUN_PIECE:
        if (p->kind == NAVAL_CANNON) snprintf(out, 200, "%s", naval_word("A cannon: one strong volley in its phase."));
        else if (p->kind == NAVAL_BATTERY) snprintf(out, 200, "%s %d %s", naval_word("A battery: fires in its phase and may go on for"), p->reach,
                                                    naval_word(p->reach == 1 ? "phase more, paying each time." : "phases more, paying each time."));
        else snprintf(out, 200, "%s %d %s", naval_word("A torpedo: hits in a later phase, at most"), p->reach, naval_word("after it leaves."));
        if (element) snprintf(out + strlen(out), 200 - strlen(out), "\n%s %s %s", naval_word("It burns with the"), element, naval_word("moon: some ships fear it, some do not."));
        break;
    case NAVAL_FIGUREHEAD: snprintf(out, 200, "%s", naval_word("Magic armour: spells and the moons' bombs do less to the ship.")); break;
    case NAVAL_ENGINE: snprintf(out, 200, "%s", naval_word("An engine: the other captain's guns miss more.")); break;
    case NAVAL_DECK: snprintf(out, 200, "%s", naval_word("Armour: guns and plain bombs do less to the ship.")); break;
    case NAVAL_OFFICER_PIECE:
        snprintf(out, 200, "%s\n%s %d", naval_word("Gives the orders of one phase in every turn, and lends it these gifts."), naval_word("Spells in a battle:"), p->officer.points);
        break;
    default: {
        const NavalThing *t = &p->thing;
        const char *lead = p->sort == NAVAL_MATE ? post_names[p->kind % 11] : NULL;
        if (lead) snprintf(out, 200, "%s. ", naval_word(lead));
        if (p->help) snprintf(out + strlen(out), 200 - strlen(out), "%s", naval_word("Helps the whole battle without an order."));
        else if (t->effect == NAVAL_HARM && element) snprintf(out + strlen(out), 200 - strlen(out), "%s %s %s", naval_word("The"), element, naval_word("moon's harm: it never misses, and only magic armour stops it."));
        else if (t->effect == NAVAL_HARM) snprintf(out + strlen(out), 200 - strlen(out), "%s", naval_word("A bomb: it never misses; armour holds it back."));
        else if (t->effect == NAVAL_MEND) snprintf(out + strlen(out), 200 - strlen(out), "%s %d%% %s", naval_word("Gives back"), t->amount, naval_word("of the hull."));
        else if (t->effect == NAVAL_GIVE_SPIRIT) snprintf(out + strlen(out), 200 - strlen(out), "%s", naval_word("Gives spirit at once."));
        else if (t->effect == NAVAL_GIVE_MAGIC) snprintf(out + strlen(out), 200 - strlen(out), "%s", naval_word("Every officer may cast a few spells more."));
        else if (t->effect == NAVAL_SET_STATE) snprintf(out + strlen(out), 200 - strlen(out), "%s", naval_word(states[t->state].story));
        if (p->sort == NAVAL_MATE && !p->help) snprintf(out + strlen(out), 200 - strlen(out), "\n%s", naval_word("Once in a battle, by an order."));
        if (p->sort == NAVAL_SPELL) snprintf(out + strlen(out), 200 - strlen(out), "\n%s", naval_word("Takes one of the officer's spells each time."));
        break;
    }
    }
}
