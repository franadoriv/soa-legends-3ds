/* Checks of the naval battles' rules (port/host/naval_rules.c, naval_gear.c), and the matches their balance comes from:
 *   cc -std=gnu99 -O2 -I port/host tools/naval/rules_test.c port/host/naval_rules.c port/host/naval_ships.c \
 *      port/host/naval_gear.c -lm -o rules_test
 *   ./rules_test            the checks; the last line is a digest that every build and machine must share
 *   ./rules_test --balance [MATCHES [SKILL]]  each ship against each other with the harbour's fits (60 a pair and round), and the
 *                           handicaps that even them out
 *   ./rules_test --prices [MATCHES [FIRST]]  ships with fits made by lot, whatever they weigh: what each piece brings, in
 *                           chances of winning
 *   ./rules_test --fits [MATCHES [SKILL]]  the harbour's fits and fits made by lot of the whole load, against each other
 *   ./rules_test --skills [MATCHES]  how often each of the planner's skills beats each
 *   ./rules_test --match A B [NUMBER]  one match between two planners, told */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "naval_gear.h"

static int failures;

#define CHECK(condition, ...) \
    do { if (!(condition)) { failures++; printf("FAILED line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void seed_of(uint32_t number, uint8_t seed[NAVAL_SEED])
{
    uint8_t digest[32];
    naval_sha256(&(uint8_t[4]){(uint8_t)number, (uint8_t)(number >> 8), (uint8_t)(number >> 16), (uint8_t)(number >> 24)},
                 4, digest);
    memcpy(seed, digest, NAVAL_SEED);
}

static void check_sha(void)
{
    static const struct { const char *text; const char *digest; } known[] = {
        {"", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
        {"abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"},
        {"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
         "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"}};
    unsigned i, k;
    for (i = 0; i < 3; i++) {
        uint8_t digest[32];
        char text[65];
        naval_sha256(known[i].text, (unsigned)strlen(known[i].text), digest);
        for (k = 0; k < 32; k++) sprintf(text + 2 * k, "%02x", digest[k]);
        CHECK(!strcmp(text, known[i].digest), "SHA-256 of \"%s\": %s", known[i].text, text);
    }
}

/* A match between two planners: the winner, or 2. */
static int match_between(const NavalShip *a, const NavalShip *b, uint32_t number, int skill, int other, int *turns)
{
    uint8_t seed[NAVAL_SEED];
    uint32_t luck = number * 2654435761u | 1;
    NavalMatch match;
    NavalOrders orders[2];
    NavalTurn turn;

    seed_of(number, seed);
    naval_match_start(&match, seed, a, b);
    while (!match.end) {
        naval_plan(&match, 0, skill, &luck, &orders[0]);
        naval_plan(&match, 1, other, &luck, &orders[1]);
        naval_play(&match, orders, &turn);
    }
    if (turns) *turns += match.turn;
    return match.end == NAVAL_DRAW ? 2 : match.winner;
}

static int match_of(const NavalShip *a, const NavalShip *b, uint32_t number, int skill, int *turns)
{
    return match_between(a, b, number, skill, skill, turns);
}

static uint32_t lot(uint32_t *luck, uint32_t most)
{
    *luck ^= *luck << 13, *luck ^= *luck >> 17, *luck ^= *luck << 5;
    return *luck % most;
}

/* A fit by lot: of any weight, a place empty one time in four; or of no more than the load, filled while something goes. */
static void fit_by_lot(int ship, int heavy, uint32_t *luck, NavalFit *fit)
{
    int i, tries;

    memset(fit, 0, sizeof *fit);
    for (i = NAVAL_FIT_OFFICERS; i < NAVAL_FIT_PLACES; i++)
        while (!fit->place[i]) {
            int piece = 1 + (int)lot(luck, NAVAL_PIECES - 1);
            if (naval_piece_goes(ship, fit, i, piece)) fit->place[i] = (uint8_t)piece;
        }
    if (heavy) {
        for (i = 0; i < NAVAL_FIT_OFFICERS; i++) {
            if (lot(luck, 4) == 0) continue;
            for (tries = 0; tries < 2000 && !fit->place[i]; tries++) {
                int piece = 1 + (int)lot(luck, NAVAL_PIECES - 1);
                if (naval_piece_goes(ship, fit, i, piece)) fit->place[i] = (uint8_t)piece;
            }
        }
        return;
    }
    for (i = 0; i < NAVAL_MOUNTS; i++) /* four guns, plain ones at first */
        while (!fit->place[i]) {
            int piece = 1 + (int)lot(luck, NAVAL_PIECES - 1);
            if (!naval_pieces[piece].load && naval_piece_goes(ship, fit, i, piece)) fit->place[i] = (uint8_t)piece;
        }
    for (tries = 0; tries < 3000 && naval_fit_load(fit) < NAVAL_LOAD; tries++) {
        int place = (int)lot(luck, NAVAL_FIT_OFFICERS), piece = 1 + (int)lot(luck, NAVAL_PIECES - 1), before = fit->place[place];
        if ((before && place >= NAVAL_MOUNTS) || !naval_piece_goes(ship, fit, place, piece)) continue;
        fit->place[place] = (uint8_t)piece;
        if (naval_fit_load(fit) > NAVAL_LOAD) fit->place[place] = (uint8_t)before;
    }
}

static void check_rules(void)
{
    uint8_t all[32], digest[32], seed[NAVAL_SEED];
    uint8_t chain[64];
    uint32_t luck = 12345, number;
    int side, phase, i, crossed = 0, kept_firing = 0, used = 0, stopped = 0, failed = 0;

    memset(all, 0, sizeof all);
    for (number = 0; number < 3000; number++) {
        NavalMatch match, mirror;
        NavalShip ship[2];
        NavalTurn turn, other;
        int a = (int)(number * 7 % NAVAL_SHIPS), b = (int)(number * 13 / 3 % NAVAL_SHIPS);

        seed_of(number, seed);
        for (side = 0; side < 2; side++) {
            NavalFit fit;
            fit_by_lot(side ? b : a, number & 1, &luck, &fit);
            CHECK(number & 1 || naval_fit_right(side ? b : a, &fit), "seed %u: a fit by lot is not right", number);
            naval_fit_ship(side ? b : a, &fit, &ship[side]);
        }
        naval_match_start(&match, seed, &ship[0], &ship[1]);
        while (!match.end) {
            NavalOrders orders[2];
            int before[2] = {match.side[0].hull, match.side[1].hull}, from, sent;
            NavalComing coming[2][NAVAL_PHASES];
            NavalWind next[NAVAL_PHASES];
            int32_t hurt[2] = {0, 0}, mended[2] = {0, 0};
            for (side = 0; side < 2; side++) { /* the wind's sums are equal */
                int aim = 0, rival = 0, harm = 0, harm_rival = 0;
                for (phase = 0; phase < NAVAL_PHASES; phase++) {
                    aim += match.wind[phase].aim[side], rival += match.wind[phase].aim[side ^ 1];
                    harm += match.wind[phase].harm[side], harm_rival += match.wind[phase].harm[side ^ 1];
                }
                CHECK(aim == rival && harm == harm_rival, "seed %u turn %d: a wind that favours a side", number, match.turn);
            }
            for (side = 0; side < 2; side++) { /* any bytes at all as orders */
                uint8_t *bytes = (uint8_t *)&orders[side];
                for (i = 0; i < (int)sizeof orders[side]; i++) {
                    luck = luck * 1103515245 + 12345;
                    bytes[i] = number & 1 ? (uint8_t)(luck >> 24) : (uint8_t)((luck >> 20) % (number & 2 ? 5 : 9));
                }
                if (number % 3 == 0) naval_plan(&match, side, (int)(number % 4), &luck, &orders[side]);
                naval_orders_mend(&match, side, &orders[side]);
                for (phase = 0; phase < NAVAL_PHASES; phase++)
                    CHECK(naval_order_refused(&match, side, &orders[side], phase, &orders[side].phase[phase]) == NAVAL_ALLOWED,
                          "seed %u: a mended order is refused", number);
            }
            mirror = match;
            for (side = 0; side < 2; side++) memcpy(coming[side], match.side[side].coming, sizeof coming[side]);
            memcpy(next, match.wind + NAVAL_PHASES, sizeof next);
            naval_play(&match, orders, &turn);
            naval_play(&mirror, orders, &other);
            CHECK(!memcmp(&turn, &other, sizeof turn) && !memcmp(&match, &mirror, sizeof match), "seed %u: not repeated", number);
            for (phase = 0; phase < turn.phases; phase++) {
                for (side = 0; side < 2; side++) {
                    const NavalAct *act = &turn.act[phase][side];
                    for (i = 0; i < act->shots; i++) {
                        hurt[side ^ 1] += act->shot[i].damage;
                        stopped += act->shot[i].result == NAVAL_STOPPED;
                        CHECK(act->shot[i].result == NAVAL_HIT || act->shot[i].result == NAVAL_CRITICAL ? act->shot[i].damage > 0 : !act->shot[i].damage, "a hit without harm");
                    }
                    mended[side] += act->mended;
                    used += act->done && act->kind == NAVAL_USE, failed += act->failed;
                }
            }
            for (side = 0; side < 2; side++) {
                int32_t left = before[side] - hurt[side] + mended[side];
                CHECK((left <= 0 && !match.side[side].hull) || left == match.side[side].hull,
                      "seed %u turn %d side %d: %d - %d + %d is not %d", number, match.turn, side, before[side], hurt[side],
                      mended[side], match.side[side].hull);
                CHECK(match.side[side].spirit >= 0 && match.side[side].spirit <= match.side[side].ship.spirit_most, "spirit");
            }
            for (side = 0; side < 2; side++) { /* each torpedo of the turn before hits or misses once, in its phase; a battery fires in none after its last; those of this turn are kept */
                for (from = 0; from < NAVAL_PHASES; from++) {
                    const NavalComing *was = &coming[side][from], *is = &match.side[side].coming[from];
                    int told = 0, battery = was->weapon && match.side[side].ship.weapon[was->weapon - 1].kind == NAVAL_BATTERY;
                    int due = was->weapon && !battery && was->phase < turn.phases && turn.act[was->phase][side].done;
                    for (phase = 0; phase < turn.phases; phase++)
                        for (i = 0; i < turn.act[phase][side].shots; i++)
                            if (turn.act[phase][side].shot[i].from == NAVAL_PHASES + from) told += battery ? phase <= was->phase ? 0 : 100 : phase == was->phase ? 1 : 100;
                    CHECK(told == due, "seed %u turn %d: a shot of the turn before came %d times, not %d", number, match.turn, told, due);
                    if (match.end) continue;
                    sent = turn.act[from][side].launched > NAVAL_PHASES ? turn.act[from][side].launched - NAVAL_PHASES : 0;
                    if (sent) CHECK(is->weapon == turn.act[from][side].what + 1 && is->phase == sent - 1, "seed %u turn %d: a torpedo for the next turn is lost", number, match.turn);
                    else if (is->weapon) {
                        CHECK(match.side[side].ship.weapon[is->weapon - 1].kind == NAVAL_BATTERY, "seed %u turn %d: a torpedo from nowhere", number, match.turn);
                        kept_firing++;
                    }
                    crossed += sent > 0;
                }
                for (i = 0; i < NAVAL_THINGS; i++) CHECK(match.side[side].left[i] <= match.side[side].ship.thing[i].uses, "uses");
                for (i = 0; i < NAVAL_PHASES; i++) CHECK(match.side[side].points[i] <= match.side[side].ship.officer[i].points, "magic points");
                CHECK(!match.side[side].state[NAVAL_BOOSTED] || !match.side[side].state[NAVAL_WEAKENED], "boosted and weakened");
            }
            if (!match.end) CHECK(!memcmp(next, match.wind, sizeof next), "seed %u turn %d: the next turn's wind was another", number, match.turn);
            naval_match_digest(&match, digest);
            memcpy(chain, all, 32), memcpy(chain + 32, digest, 32);
            naval_sha256(chain, 64, all);
        }
        CHECK(match.turn <= NAVAL_TURNS, "a match of %d turns", match.turn);
    }
    CHECK(crossed > 300 && kept_firing > 300 && used > 3000 && stopped > 100 && failed > 20, "too little of something was tried");
    for (i = 0; i < 32; i++) printf("%02x", all[i]);
    printf("\n3000 matches: %d torpedoes and %d batteries into a next turn, %d things used, %d shots stopped, %d spells silenced\n", crossed, kept_firing,
           used, stopped, failed);
}

static void check_gear(void)
{
    int ship, style, i, k;
    uint32_t luck = 77;

    for (i = 1; i < NAVAL_PIECES; i++) {
        const NavalPiece *p = &naval_pieces[i];
        CHECK(p->sort > NAVAL_NOTHING && p->sort <= NAVAL_OFFICER_PIECE, "piece %d is of no sort", i);
        CHECK(p->small != -1 || p->great != -1, "piece %d is for no ship", i);
        CHECK(p->load <= NAVAL_LOAD / 2, "piece %d weighs %d", i, p->load);
        for (k = 1; k < i; k++)
            CHECK(naval_pieces[k].sort != p->sort || naval_pieces[k].small != p->small || p->small < 0, "pieces %d and %d are one", k, i);
    }
    for (ship = 0; ship < NAVAL_SHIPS; ship++) {
        for (style = 0; style < NAVAL_FITS; style++) {
            NavalFit fit;
            naval_harbour_fit(ship, style, &fit);
            CHECK(naval_fit_right(ship, &fit), "ship %d: the harbour's fit %d is not right", ship, style);
            CHECK(naval_fit_load(&fit) == NAVAL_LOAD, "ship %d: the harbour's fit %d weighs %d", ship, style, naval_fit_load(&fit));
            for (i = 0; i < NAVAL_FIT_PLACES; i++) CHECK(naval_pieces[fit.place[i]].common, "ship %d: fit %d has a piece no guest has", ship, style);
        }
        for (k = 0; k < 300; k++) { /* any bytes at all, mended */
            NavalFit fit;
            for (i = 0; i < NAVAL_FIT_PLACES; i++) fit.place[i] = (uint8_t)lot(&luck, k & 1 ? 256 : NAVAL_PIECES);
            naval_fit_mend(ship, &fit);
            CHECK(naval_fit_right(ship, &fit), "ship %d: a mended fit is not right", ship);
        }
    }
}

static void balance(int each, int skill)
{
    double power[NAVAL_SHIPS];
    int round, a, b, i;

    for (a = 0; a < NAVAL_SHIPS; a++) power[a] = naval_classes[a].handicap;
    for (round = skill < 3 ? 0 : 23; round < 24; round++) { /* the best planner is slow: only looked at */
        double won[NAVAL_SHIPS] = {0}, played[NAVAL_SHIPS] = {0}, worst = 0, worst_pair = 0;
        NavalShip ship[NAVAL_SHIPS][NAVAL_FITS];
        int turns = 0, matches = 0, draws = 0, first = 0;
        for (a = 0; a < NAVAL_SHIPS; a++) for (b = 0; b < NAVAL_FITS; b++) {
            NavalFit fit;
            naval_harbour_fit(a, b, &fit);
            naval_fit_ship(a, &fit, &ship[a][b]);
            for (i = 0; i < NAVAL_WEAPONS; i++) ship[a][b].weapon[i].power = (int16_t)(ship[a][b].weapon[i].power * power[a] / naval_classes[a].handicap + 0.5);
        }
        for (a = 0; a < NAVAL_SHIPS; a++) {
            for (b = 0; b < a; b++) {
                double pair = 0, was = won[b];
                int k;
                for (k = 0; k < each; k++) {
                    int turned = k & 1, one = turned ? b : a, two = turned ? a : b;
                    /* mostly the steady fit, as most captains will sail */
                    int winner = match_of(&ship[one][k % 6 == 2], &ship[two][k % 6 == 3 ? 1 : 0], (uint32_t)(round * 100000 + a * 5000 + b * 200 + k), skill, &turns);
                    double score = winner == 2 ? 0.5 : (winner == turned) ? 1 : 0;
                    pair += score, matches++, draws += winner == 2, first += winner == 0;
                }
                won[a] += pair, won[b] += each - pair, played[a] += each, played[b] += each;
                pair = fabs(pair / each - 0.5);
                if (round == 23 && pair > 0.15) printf("ships %d and %d: the second wins %.0f%%\n", a, b, 100 * (won[b] - was) / each);
                if (pair > worst_pair) worst_pair = pair;
            }
        }
        for (a = 0; a < NAVAL_SHIPS; a++) {
            double off = won[a] / played[a] - 0.5;
            if (fabs(off) > worst) worst = fabs(off);
            if (round == 23) printf("ship %2d: wins %.1f%%, handicap %.0f\n", a, 100 * won[a] / played[a], power[a]);
            else power[a] *= 1 - off * (round < 8 ? 0.3 : 0.1);
        }
        printf("round %d: the ship furthest from half by %.1f%%, the pair by %.1f%%; %.1f turns, %.1f%% draws, side 0 wins %.1f%%\n",
               round, 100 * worst, 100 * worst_pair, (double)turns / matches, 100.0 * draws / matches, 100.0 * first / matches);
    }
}

/* Least squares: a match's result against what one ship has and the other has not. */
static void prices(int matches, uint32_t first)
{
    static double square[NAVAL_PIECES][NAVAL_PIECES + 1];
    static int seen[NAVAL_PIECES];
    int n, i, k, j, turns = 0;

    for (n = 0; n < matches; n++) {
        uint32_t luck = (first + (uint32_t)n) * 2654435761u | 1;
        double has[NAVAL_PIECES] = {0}, score;
        NavalShip ship[2];
        int winner;
        for (i = 0; i < 2; i++) {
            NavalFit fit;
            int class_ = (int)lot(&luck, NAVAL_SHIPS);
            fit_by_lot(class_, 1, &luck, &fit);
            naval_fit_ship(class_, &fit, &ship[i]);
            for (k = 0; k < NAVAL_FIT_PLACES; k++) if (fit.place[k]) has[fit.place[k]] += i ? -1 : 1, seen[fit.place[k]]++;
        }
        winner = match_of(&ship[0], &ship[1], first + (uint32_t)n, 2, &turns);
        score = winner == 2 ? 0 : winner ? -0.5 : 0.5;
        for (i = 1; i < NAVAL_PIECES; i++) {
            if (has[i] == 0) continue;
            for (k = 1; k < NAVAL_PIECES; k++) square[i][k] += has[i] * has[k];
            square[i][NAVAL_PIECES] += has[i] * score;
        }
    }
    for (i = 1; i < NAVAL_PIECES; i++) square[i][i] += 1;
    for (i = 1; i < NAVAL_PIECES; i++)
        for (k = 1; k < NAVAL_PIECES; k++) {
            double by = square[k][i] / square[i][i];
            if (k == i || by == 0) continue;
            for (j = i; j <= NAVAL_PIECES; j++) square[k][j] -= by * square[i][j];
        }
    for (i = 1; i < NAVAL_PIECES; i++)
        printf("piece %3d sort %d small %3d great %3d load %d: %+.2f%%  (%d)\n", i, naval_pieces[i].sort, naval_pieces[i].small, naval_pieces[i].great,
               naval_pieces[i].load, 100 * square[i][NAVAL_PIECES] / square[i][i], seen[i]);
    printf("%d matches, %.1f turns\n", matches, (double)turns / matches);
}

static void fits(int matches, int skill)
{
    static const char *const names[NAVAL_FITS + 1] = {"steady", "gunner", "mage", "by lot"};
    double won[NAVAL_FITS + 1][NAVAL_FITS + 1] = {{0}};
    int a, b, n;

    for (a = 0; a <= NAVAL_FITS; a++)
        for (b = 0; b <= NAVAL_FITS; b++)
            for (n = 0; n < matches; n++) {
                uint32_t luck = (uint32_t)(n * 31 + a * 7 + b) * 2654435761u | 1;
                NavalShip ship[2];
                int i, winner;
                for (i = 0; i < 2; i++) {
                    NavalFit fit;
                    int class_ = (n * (i ? 5 : 1) + i * 3) % NAVAL_SHIPS, style = i ? b : a;
                    if (style < NAVAL_FITS) naval_harbour_fit(class_, style, &fit);
                    else fit_by_lot(class_, 0, &luck, &fit);
                    naval_fit_ship(class_, &fit, &ship[i]);
                }
                winner = match_of(&ship[0], &ship[1], (uint32_t)(n + 1000003 * (a * 4 + b)), skill, NULL);
                won[a][b] += winner == 2 ? 0.5 : winner == 0;
            }
    for (a = 0; a <= NAVAL_FITS; a++) {
        printf("%-7s", names[a]);
        for (b = 0; b <= NAVAL_FITS; b++) printf("  against %s %.1f%%", names[b], 50 * (won[a][b] + matches - won[b][a]) / matches);
        printf("\n");
    }
}

/* The practice rival's tempers: how often each beats each, with ships and harbour fits of all kinds. */
static void skills(int matches)
{
    int a, b, n;

    for (a = 0; a < 4; a++) {
        printf("skill %d", a);
        for (b = 0; b < 4; b++) {
            double won = 0;
            for (n = 0; n < matches; n++) {
                NavalShip ship[2];
                NavalFit fit;
                int i, winner;
                for (i = 0; i < 2; i++) {
                    int class_ = (n * (i ? 5 : 1) + i * 3) % NAVAL_SHIPS;
                    naval_harbour_fit(class_, (n / (i ? 3 : 1)) % NAVAL_FITS, &fit);
                    naval_fit_ship(class_, &fit, &ship[i]);
                }
                winner = match_between(&ship[0], &ship[1], (uint32_t)n, a, b, NULL);
                won += winner == 2 ? 0.5 : winner == 0;
            }
            printf("  against %d %.1f%%", b, 100 * won / matches);
        }
        printf("\n");
    }
}

static void tell(int a, int b, uint32_t number)
{
    static const char *const kinds[] = {"focus", "guard", "fires", "uses"}, *const results[] = {"misses", "hits", "CRITICAL", "stopped"};
    uint8_t seed[NAVAL_SEED];
    uint32_t luck = number | 1;
    NavalMatch match;
    NavalShip ship[2];
    NavalOrders orders[2];
    NavalTurn turn;
    int now;

    seed_of(number, seed);
    for (now = 0; now < 2; now++) {
        NavalFit fit;
        naval_harbour_fit(now ? b : a, (int)(number >> now * 2) % NAVAL_FITS, &fit);
        naval_fit_ship(now ? b : a, &fit, &ship[now]);
    }
    naval_match_start(&match, seed, &ship[0], &ship[1]);
    while (!match.end) {
        int phase, side, i;
        now = match.turn;
        naval_plan(&match, 0, 3, &luck, &orders[0]), naval_plan(&match, 1, 3, &luck, &orders[1]);
        printf("turn %d: %d/%d against %d/%d\n", now, match.side[0].hull, match.side[0].spirit, match.side[1].hull, match.side[1].spirit);
        naval_play(&match, orders, &turn);
        for (phase = 0; phase < turn.phases; phase++) {
            const NavalWind *wind = &turn.wind[phase];
            printf("  phase %d (aim %d/%d harm %d/%d)", phase + 1, wind->aim[0], wind->aim[1], wind->harm[0], wind->harm[1]);
            for (side = 0; side < 2; side++) {
                const NavalAct *act = &turn.act[phase][side];
                printf(" | %c %s", 'A' + side, act->done ? kinds[act->kind] : "-");
                if (act->done && act->kind >= NAVAL_FIRE) printf(" %d", act->what);
                if (act->failed) printf(" (silenced)");
                if (act->launched) printf(" for %d", act->launched);
                for (i = 0; i < act->shots; i++) printf(" [%d %s %d]", act->shot[i].weapon, results[act->shot[i].result], act->shot[i].damage);
                if (act->mended) printf(" +%d", act->mended);
                if (act->spirit) printf(" %+ds", act->spirit);
            }
            printf("\n");
        }
    }
    printf("end %d, side %c, %d against %d\n", match.end, 'A' + match.winner, match.side[0].hull, match.side[1].hull);
}

int main(int count, char **words)
{
    if (count > 1 && !strcmp(words[1], "--balance")) { balance(count > 2 ? atoi(words[2]) : 60, count > 3 ? atoi(words[3]) : 2); return 0; }
    if (count > 1 && !strcmp(words[1], "--prices")) { prices(count > 2 ? atoi(words[2]) : 100000, count > 3 ? (uint32_t)atoi(words[3]) : 1); return 0; }
    if (count > 1 && !strcmp(words[1], "--fits")) { fits(count > 2 ? atoi(words[2]) : 4000, count > 3 ? atoi(words[3]) : 2); return 0; }
    if (count > 1 && !strcmp(words[1], "--skills")) { skills(count > 2 ? atoi(words[2]) : 2000); return 0; }
    if (count > 3 && !strcmp(words[1], "--match")) { tell(atoi(words[2]), atoi(words[3]), count > 4 ? (uint32_t)atoi(words[4]) : 1); return 0; }
    check_sha();
    check_gear();
    check_rules();
    printf(failures ? "%d FAILED\n" : "all right\n", failures);
    return failures != 0;
}
