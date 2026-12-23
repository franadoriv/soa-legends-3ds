/* A match between two captains in the game's own ship battle (docs/naval-battles.md, "In the game's engine"): what the
 * battle's code asks its arithmetic for is answered with the turn port/host/naval_rules.c has already played. Code for
 * the console's memory; port/host/naval_battle.c gives the figures, a whole number a call. The captain of this console
 * is always the battle's own ship (side 0, number 0), the other captain the rival (side 1). */
#include "game/ship_battle/sb_command_simulation.h"
#include "game/ship_battle/sb_menu_gauge.h"
#include "naval.h"

typedef struct NavalStatusView { /* lbl_80310A1C, the scripts' bytes */
    u8 unk0[0x105];
    s8 playerHpPercent, enemyHpPercent, turnCount;
} NavalStatusView;

extern sbCommandSimulation *lbl_8034727C;
extern sbCommandResultGroup sbExchangeResultGroups[2];
extern s32 lbl_80347278, lbl_8034728C, lbl_80347290, lbl_80347294, lbl_803472B4, lbl_803472D0, lbl_803472D8;
extern NavalStatusView lbl_80310A1C;
extern const char *itemGetName(s16);

extern MenuSnapshot *sbMenuGetSnapshot(void);
extern MenuActor *sbMenuGetEnemyShipStats(void);
extern void sbMenuInitEnemyShipStats(MenuActor *stats, s32 definition);
extern void mapRequestExitToTitle(void);
extern void *memZeroFill(void *, u32);
extern void memCopy(void *, void *, u32);
extern void memFree(void *);
extern void fadeResetIdleTimer(void);
extern void fadeStartOut(f32 frames);
extern u32 sndPlaySequence(s32, s32, s32);

enum { KIND_AWAITING = -1, KIND_SHIP_ITEM = 1, KIND_GUARD = 3, KIND_WEAPON = 4, KIND_SPELL = 5, KIND_FOCUS = 6, KIND_CREW = 7 };
enum { EFFECT_WEAPON = 0x6B, NO_ATTRIBUTE = 6 };
enum { MISSES = 0, HITS = 1, HITS_WELL = 2, LEAVES = 3, STOPPED = 4 }; /* a result's hitStatus */
enum { STATUS_AWAITING_ORDERS = 0, STATUS_ASSESSING_DAMAGE = 2 };

/* -- the two ships' figures ----------------------------------------------------------------------------- */

static void clearActor(MenuActor *actor)
{
    MenuAction actions[5];
    char text[0x11];
    s32 i;

    for (i = 0; i < 0x11; i++) text[i] = actor->text[i];
    for (i = 0; i < 5; i++) actions[i] = actor->actions[i];
    memZeroFill(actor, sizeof *actor);
    for (i = 0; i < 0x11; i++) actor->text[i] = text[i];
    for (i = 0; i < 5; i++) actor->actions[i] = actions[i];
}

/* The game's names of a ship and its great cannon, by naval_ships.h's definition. */
void navalLoadNames(MenuActor *actor, s32 definition)
{
    const char *great;
    s32 i;

    if (definition >= NAVAL_RIVAL) {
        sbMenuInitEnemyShipStats(actor, definition - NAVAL_RIVAL);
        return;
    }
    navalOwnShipName(definition, actor->text);
    great = navalOwnGreat(definition);
    for (i = 0; i < 0x10 && great[i] != 0; i++) actor->actions[NAVAL_GREAT].text[i] = great[i];
    for (; i < 0x11; i++) actor->actions[NAVAL_GREAT].text[i] = 0;
}

/* The game keeps a ship's temporary states as the turns left of four: attack and defence up, speed up, both down, magic
 * blocked. */
static void loadStates(MenuActor *actor, s32 phase, s32 acts, s32 own)
{
    actor->stat50 = port_naval_state(phase, acts, own, NAVAL_BOOSTED);
    actor->delta52 = port_naval_state(phase, acts, own, NAVAL_QUICK);
    actor->stat54 = port_naval_state(phase, acts, own, NAVAL_WEAKENED);
    actor->delta56 = port_naval_state(phase, acts, own, NAVAL_SILENCED);
}

static void loadShip(MenuActor *actor, s32 own)
{
    MenuAction *action;
    s32 i, slot, kind;

    navalLoadNames(actor, port_naval_ship(own, NAVAL_ASK_DEFINITION));
    clearActor(actor);
    actor->id = 0;
    actor->maximum = port_naval_ship(own, NAVAL_ASK_HULL_MOST);
    actor->current = port_naval_ship(own, NAVAL_ASK_HULL);
    actor->stat1C = port_naval_ship(own, NAVAL_ASK_DEFENCE);
    actor->stat20 = actor->stat1C;
    actor->stat40 = port_naval_ship(own, NAVAL_ASK_DODGE);
    for (i = 0; i < 6; i++) actor->stats[i] = 10;
    for (i = 0; i < 5; i++) actor->actions[i].type = -1, actor->actions[i].id = -1;
    loadStates(actor, 0, 0, own);
    for (i = 0; i < NAVAL_WEAPONS; i++) {
        kind = port_naval_weapon(own, i, NAVAL_ASK_KIND);
        if (kind < 0) continue;
        slot = port_naval_weapon(own, i, NAVAL_ASK_SLOT);
        action = &actor->actions[slot];
        action->type = kind;
        action->style = NO_ATTRIBUTE;
        action->cost = port_naval_weapon(own, i, NAVAL_ASK_POWER);   /* the game's `cost` is the power, */
        action->costDelta = 0;
        action->power = port_naval_weapon(own, i, NAVAL_ASK_ACCURACY); /* its `power` the accuracy */
        action->powerDelta = 0;
        action->element = port_naval_weapon(own, i, NAVAL_ASK_COST);
    }
}

static void loadSpirit(void)
{
    MenuSnapshot *snapshot = sbMenuGetSnapshot();

    snapshot->stat6 = port_naval_ship(1, NAVAL_ASK_SPIRIT_MOST);
    snapshot->stat8 = port_naval_ship(1, NAVAL_ASK_SPIRIT);
    snapshot->statC = port_naval_ship(1, NAVAL_ASK_SPIRIT_GAIN);
}

/* sbMenuLoadBattleSnapshot has read the party and the scene's rival: the match's ships take their place. */
void navalLoadShips(void)
{
    loadShip(&sbMenuGetSnapshot()->actor, 1);
    loadShip(sbMenuGetEnemyShipStats(), 0);
    loadSpirit();
}

/* -- a turn --------------------------------------------------------------------------------------------- */

/* The script asks for the turn's orders: they come from the order table (bottom screen) or the other console, not from
 * the game's command menu. The battle waits as it does for that menu. */
void navalBeginOrders(void)
{
    lbl_80347294 = 0;
    lbl_80347290 = 1;
    lbl_8034728C = 1;
    port_naval_open_table();
}

/* Once a frame, before the script looks: are both captains' orders in? */
void navalWaitForOrders(void)
{
    s32 sound = port_naval_sound(); /* the order table's */

    if (sound >= 0) sndPlaySequence(1, 1, sound);
    if (lbl_80347290 == 1 && port_naval_turn_ready()) lbl_80347294 = 1;
}

/* A turn has been shown whole and the next begins. */
void navalNextTurn(void)
{
    port_naval_turn_shown();
    loadSpirit();
    loadStates(&sbMenuGetSnapshot()->actor, 0, 0, 1);
    loadStates(sbMenuGetEnemyShipStats(), 0, 0, 0);
    lbl_8034727C->turnFlags[0] = 0;
    lbl_8034727C->turnFlags[1] = 0;
}

/* The battle's clock. The story's battles follow each volley with views of the two ships sailing, almost half of a
 * phase's 500 frames; between two captains the clock goes from the volley's end to the next one, as a cut in a film: the
 * ships' ways and the cameras are read by the clock's frame. */
typedef struct NavalPhaseTimes { /* sb_exchange_presentation.h's Phase, its first words */
    s32 phaseIndex, durationFrames, startFrame, firstCommand, firstResult, secondCommand, secondResult;
} NavalPhaseTimes;
extern NavalPhaseTimes *lbl_803472A4;
extern f32 lbl_803472E0, lbl_803472DC; /* the clock and its step: 0 while it stands */

enum {
    CLEARING = 5, /* frames before the next command (and a phase's end) in which the last effects are put away */
    FADING = 6,   /* before a turn's end: the scripts darken the screen */
    LEAVING = 15,
    SINKING = 50  /* after a result comes until the scripts are told of a sunken ship */
};

/* Frames an act's result stays to be read and its effects end. */
static s32 resultFrames(s32 phase, s32 own)
{
    s32 i, frames = 60, shots = port_naval_act(phase, own, NAVAL_ACT_SHOTS);

    if (!port_naval_act(phase, own, NAVAL_ACT_DONE)) return 1;
    if (port_naval_act(phase, own, NAVAL_ACT_KIND) == NAVAL_USE) frames = 90;
    for (i = 0; i < shots; i++) {
        s32 weapon = port_naval_shot(phase, own, i, NAVAL_SHOT_WEAPON);
        if (weapon < NAVAL_WEAPONS && port_naval_weapon(own, weapon, NAVAL_ASK_KIND) == NAVAL_GREAT) return 1000;
        frames = 90;
    }
    return frames;
}

s32 navalTempo(s32 frame)
{
    const NavalPhaseTimes *times = lbl_803472A4;
    s32 phase = lbl_803472B4, own = port_naval_first(phase), from, to;

    if (navalSinking()) return 0;
    if (frame < times->secondCommand) {
        from = times->firstResult + resultFrames(phase, own);
        to = times->secondCommand - CLEARING;
    } else {
        from = times->secondResult + resultFrames(phase, own ^ 1);
        to = times->startFrame + times->durationFrames - FADING;
    }
    return frame >= from && frame < to ? to - frame : 1;
}

/* Once a frame. The scripts start scenes of the story by the hulls and the turn they are told: full hulls and few turns.
 * The match ends by itself, once the shot that sinks a ship has been seen. */
void navalTellScript(void)
{
    static s32 loser;
    const NavalPhaseTimes *times = lbl_803472A4;
    s32 ended, acts = 0, frame = (s32)lbl_803472E0;

    lbl_80310A1C.playerHpPercent = lbl_80310A1C.enemyHpPercent = 100;
    if (lbl_80310A1C.turnCount > 1) lbl_80310A1C.turnCount = 1;
    fadeResetIdleTimer(); /* the game darkens a screen without a button pressed for five minutes; here it is watched */
    if (navalSinking()) {
        navalSink(loser);
        return;
    }
    if (times != 0 && lbl_803472DC != 0.0f)
        acts = (frame >= times->firstResult + SINKING) + (frame >= times->secondResult + SINKING);
    ended = port_naval_ended(lbl_803472B4, acts);
    if (ended == 3) navalLeaveBattle();
    else if (ended) navalSink(loser = ended == 1);
}

/* The game's own marks of a ship's states at the beginning of a phase. */
static s32 statusOf(s32 phase, s32 own)
{
    return (port_naval_state(phase, 0, own, NAVAL_BOOSTED) > 0) | (port_naval_state(phase, 0, own, NAVAL_QUICK) > 0) << 1 |
           (port_naval_state(phase, 0, own, NAVAL_WEAKENED) > 0) << 2 | (port_naval_state(phase, 0, own, NAVAL_SILENCED) > 0) << 3;
}

static void command(sbPhaseCommand *order, s32 phase, s32 own)
{
    s32 what, sort, kind = KIND_AWAITING;

    memZeroFill(order, sizeof *order);
    order->side = own ? 0 : 1;
    order->actorIndex = own ? phase : 0;
    order->actorDefinitionIndex = own ? sbMenuGetSnapshot()->party[phase] : 0;
    order->attribute = NO_ATTRIBUTE;
    order->endPhase = phase;
    if (port_naval_act(phase, own, NAVAL_ACT_DONE)) {
        switch (port_naval_act(phase, own, NAVAL_ACT_KIND)) {
        case NAVAL_FOCUS: kind = KIND_FOCUS; break;
        case NAVAL_GUARD: kind = KIND_GUARD; break;
        case NAVAL_USE:
            what = port_naval_act(phase, own, NAVAL_ACT_WHAT);
            sort = port_naval_thing(own, what, NAVAL_ASK_SORT);
            kind = sort == NAVAL_ITEM ? KIND_SHIP_ITEM : sort == NAVAL_SPELL ? KIND_SPELL : KIND_CREW;
            order->parameterId = port_naval_thing(own, what, NAVAL_ASK_THING);
            order->attribute = navalAttribute(sort, order->parameterId);
            break;
        case NAVAL_FIRE:
            kind = KIND_WEAPON;
            what = port_naval_act(phase, own, NAVAL_ACT_WHAT);
            order->mode = port_naval_weapon(own, what, NAVAL_ASK_KIND);
            order->actionIndex = port_naval_weapon(own, what, NAVAL_ASK_SLOT);
            order->parameterId = port_naval_weapon(own, what, NAVAL_ASK_NUMBER);
            order->effectId = EFFECT_WEAPON;
            if (order->mode == NAVAL_TORPEDO) order->endPhase = port_naval_act(phase, own, NAVAL_ACT_LAUNCHED) - 1;
            else if (order->mode == NAVAL_BATTERY) order->endPhase = NAVAL_PHASES - 1;
            break;
        }
    }
    order->kind = kind;
    order->startingSpirit = port_naval_act(phase, own, NAVAL_ACT_SPIRIT_BEFORE);
    order->remainingSpirit = order->startingSpirit;
    order->statusBefore = statusOf(phase, own);
}

/* sbAdvanceCommandResultBanks's place: this turn's orders, both ships'. */
void navalSetCommands(void)
{
    sbCommandPhase *row;
    s32 phase;

    for (phase = 0; phase < NAVAL_PHASES; phase++) {
        row = &lbl_8034727C->phaseRows[phase];
        command(&row->playerCommand, phase, 1);
        command(&row->enemyCommand, phase, 0);
        row->outcome = 0;
        row->firstSide = port_naval_first(phase) ? 1 : 2;
        memZeroFill(&lbl_8034727C->playerResults[phase], sizeof(sbCommandResultGroup));
        memZeroFill(&lbl_8034727C->enemyResults[phase], sizeof(sbCommandResultGroup));
        lbl_8034727C->playerResults[phase].spiritDelta = port_naval_act(phase, 1, NAVAL_ACT_SPIRIT);
        lbl_8034727C->enemyResults[phase].spiritDelta = port_naval_act(phase, 0, NAVAL_ACT_SPIRIT);
        lbl_8034727C->playerResults[phase].hpRecovery = port_naval_act(phase, 1, NAVAL_ACT_MENDED);
        lbl_8034727C->enemyResults[phase].hpRecovery = port_naval_act(phase, 0, NAVAL_ACT_MENDED);
    }
}

static sbCommandResult *addResult(sbCommandResultGroup *group, const sbPhaseCommand *order)
{
    sbCommandResult *result = &group->results[group->resultCount];

    group->resultCount++;
    result->kind = order->kind;
    result->side = order->side;
    result->actorIndex = order->actorIndex;
    result->actorDefinitionIndex = order->actorDefinitionIndex;
    result->mode = order->mode;
    result->actionIndex = order->actionIndex;
    result->attribute = order->attribute;
    result->parameterId = order->parameterId;
    result->effectId = order->effectId;
    result->hitStatus = 1;
    return result;
}

static void setHit(sbCommandResult *result, s32 phase, s32 own, s32 shot)
{
    static const s8 statuses[4] = {MISSES, HITS, HITS_WELL, STOPPED};

    result->hitStatus = statuses[port_naval_shot(phase, own, shot, NAVAL_SHOT_RESULT) & 3];
    result->damage = port_naval_shot(phase, own, shot, NAVAL_SHOT_DAMAGE);
}

/* What one ship does in a phase, as the battle shows it: its order first when that is not a shot of its own, then the
 * shots that hit or miss now. */
static void showAct(sbCommandResultGroup *group, s32 phase, s32 own)
{
    sbCommandPhase *row = &lbl_8034727C->phaseRows[phase];
    sbPhaseCommand shotOrder, *order = own ? &row->playerCommand : &row->enemyCommand;
    sbCommandResult *result, *ordered = 0;
    s32 i, weapon, shots = port_naval_act(phase, own, NAVAL_ACT_SHOTS);

    memZeroFill(group, sizeof *group);
    group->spiritDelta = port_naval_act(phase, own, NAVAL_ACT_SPIRIT);
    group->hpRecovery = port_naval_act(phase, own, NAVAL_ACT_MENDED);
    if (order->kind != KIND_WEAPON) {
        ordered = addResult(group, order);
        if (order->kind == KIND_AWAITING) ordered->parameterId = STATUS_ASSESSING_DAMAGE;
        if (port_naval_act(phase, own, NAVAL_ACT_FAILED)) ordered->hitStatus = MISSES;
    } else if (order->mode == NAVAL_TORPEDO) addResult(group, order)->hitStatus = LEAVES;
    for (i = 0; i < shots && group->resultCount < 8; i++) {
        weapon = port_naval_shot(phase, own, i, NAVAL_SHOT_WEAPON);
        if (weapon >= NAVAL_WEAPONS) { /* a spell's or a bomb's: the order's own result */
            if (ordered != 0) setHit(ordered, phase, own, i), group->damage += ordered->damage;
            continue;
        }
        shotOrder = *order;
        shotOrder.attribute = NO_ATTRIBUTE;
        shotOrder.kind = KIND_WEAPON;
        shotOrder.mode = port_naval_weapon(own, weapon, NAVAL_ASK_KIND);
        shotOrder.actionIndex = port_naval_weapon(own, weapon, NAVAL_ASK_SLOT);
        shotOrder.parameterId = port_naval_weapon(own, weapon, NAVAL_ASK_NUMBER);
        shotOrder.effectId = EFFECT_WEAPON;
        result = addResult(group, &shotOrder);
        setHit(result, phase, own, i);
        group->damage += result->damage;
    }
    if (group->resultCount == 0) { /* its order is a shot the ship sank before firing */
        result = addResult(group, order);
        result->kind = KIND_AWAITING;
        result->parameterId = STATUS_AWAITING_ORDERS;
    }
}

/* sbResolveExchangeAction's place, both calls: the phase's two groups, the ship that acts first in the first one, and
 * the hulls after them. */
void navalSetResults(void)
{
    MenuSnapshot *snapshot = sbMenuGetSnapshot();
    MenuActor *rival = sbMenuGetEnemyShipStats();
    s32 phase = lbl_803472B4, first = port_naval_first(phase) ? 1 : 0, last;

    showAct(&sbExchangeResultGroups[0], phase, first);
    showAct(&sbExchangeResultGroups[1], phase, first ^ 1);
    memCopy(&lbl_8034727C->exchangeResults, &sbExchangeResultGroups[1], sizeof(sbCommandResultGroup));
    lbl_8034727C->playerResults[phase].damage = sbExchangeResultGroups[first].damage;
    lbl_8034727C->enemyResults[phase].damage = sbExchangeResultGroups[first ^ 1].damage;
    if (phase < port_naval_phases()) {
        last = port_naval_act(phase, first ^ 1, NAVAL_ACT_DONE) ? first ^ 1 : first; /* says how the hulls stand */
        snapshot->actor.current = port_naval_act(phase, last, NAVAL_ACT_MY_HULL);
        rival->current = port_naval_act(phase, last, NAVAL_ACT_THEIR_HULL);
        snapshot->stat8 = port_naval_act(phase, 1, NAVAL_ACT_SPIRIT_BEFORE) + port_naval_act(phase, 1, NAVAL_ACT_SPIRIT);
    }
    if (snapshot->actor.current <= 0) lbl_8034727C->phaseRows[phase].outcome = 2, lbl_8034727C->outcome = lbl_80347278 = 3;
    else if (rival->current <= 0) lbl_8034727C->phaseRows[phase].outcome = 1, lbl_8034727C->outcome = lbl_80347278 = 1;
}

/* sbApplyTargetHpAndConditions, sbApplyActingShipRecoveryAndBuffs: one side's act is seen now, and what it did to both
 * ships' states with it. */
void navalSetStates(s32 side)
{
    s32 phase = lbl_803472B4, acts = 1 + (side != (port_naval_first(phase) ? 0 : 1));

    loadStates(&sbMenuGetSnapshot()->actor, phase, acts, 1);
    loadStates(sbMenuGetEnemyShipStats(), phase, acts, 0);
}

/* The match's battle has four phases whoever is in the party. */
void navalSetPhases(void)
{
    lbl_803472D0 = NAVAL_PHASES;
}

/* Neither won nor lost (a draw, or the other captain gone): the screen darkens and the title comes. */
void navalLeaveBattle(void)
{
    s32 frame = port_naval_leaving();

    if (frame == 1) fadeStartOut((f32)LEAVING);
    if (frame == LEAVING + 2) mapRequestExitToTitle();
}

/* The end of the battle's scene: nothing is won or lost in the saved game. */
void navalForgetBattle(void)
{
    memFree(lbl_8034727C);
    navalForgetEnding();
}
