/* Checks of the naval battles' rules (port/host/naval_rules.c), and the matches their balance comes from. Runs anywhere:
 *   cc -std=gnu99 -O2 -I port/host tools/naval/rules_test.c port/host/naval_rules.c port/host/naval_ships.c -o rules_test
 *   ./rules_test            the checks; the last line is a digest that every build and machine must share
 *   ./rules_test --balance [MATCHES]  each ship against each other (60 a pair and round), and the handicaps that even them out
 *   ./rules_test --match A B  one match between two planners, told */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "naval_ships.h"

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
static int match_of(int a, int b, uint32_t number, int skill, const double power[2], int *turns)
{
    uint8_t seed[NAVAL_SEED];
    uint32_t luck = number * 2654435761u | 1;
    NavalMatch match;
    NavalShip ship[2];
    NavalOrders orders[2];
    NavalTurn turn;
    int i, k;

    seed_of(number, seed);
    naval_fair_ship(a, &ship[0]), naval_fair_ship(b, &ship[1]);
    for (i = 0; i < 2; i++) {
        for (k = 0; k < NAVAL_WEAPONS; k++)
            ship[i].weapon[k].power = (int16_t)(naval_classes[i ? b : a].fair.weapon[k].power * power[i] / 100 + 0.5);
    }
    naval_match_start(&match, seed, &ship[0], &ship[1]);
    while (!match.end) {
        naval_plan(&match, 0, skill, &luck, &orders[0]);
        naval_plan(&match, 1, skill, &luck, &orders[1]);
        naval_play(&match, orders, &turn);
    }
    if (turns) *turns += match.turn;
    return match.end == NAVAL_DRAW ? 2 : match.winner;
}

static void check_rules(void)
{
    uint8_t all[32], digest[32], seed[NAVAL_SEED];
    uint8_t chain[64];
    uint32_t luck = 12345, number;
    int side, phase, i, crossed = 0;

    memset(all, 0, sizeof all);
    for (number = 0; number < 3000; number++) {
        NavalMatch match, mirror;
        NavalShip ship[2];
        NavalTurn turn, other;
        int a = (int)(number * 7 % NAVAL_SHIPS), b = (int)(number * 13 / 3 % NAVAL_SHIPS);

        seed_of(number, seed);
        naval_fair_ship(a, &ship[0]), naval_fair_ship(b, &ship[1]);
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
                    for (i = 0; i < act->shots; i++) hurt[side ^ 1] += act->shot[i].damage;
                    mended[side] += act->repaired;
                }
            }
            for (side = 0; side < 2; side++) {
                int32_t left = before[side] - hurt[side] + mended[side];
                CHECK((left <= 0 && !match.side[side].hull) || left == match.side[side].hull,
                      "seed %u turn %d side %d: %d - %d + %d is not %d", number, match.turn, side, before[side], hurt[side],
                      mended[side], match.side[side].hull);
                CHECK(match.side[side].spirit >= 0 && match.side[side].spirit <= match.side[side].ship.spirit_most, "spirit");
            }
            for (side = 0; side < 2; side++) { /* each torpedo of the turn before hits or misses once, in its phase; those of this one are kept */
                for (from = 0; from < NAVAL_PHASES; from++) {
                    int told = 0, due = coming[side][from].weapon && coming[side][from].phase < turn.phases &&
                                         turn.act[coming[side][from].phase][side].done;
                    for (phase = 0; phase < turn.phases; phase++)
                        for (i = 0; i < turn.act[phase][side].shots; i++)
                            if (turn.act[phase][side].shot[i].from == NAVAL_PHASES + from) told += phase == coming[side][from].phase ? 1 : 100;
                    CHECK(told == due, "seed %u turn %d: a torpedo of the turn before came %d times, not %d", number, match.turn, told, due);
                    if (match.end) continue;
                    sent = turn.act[from][side].launched > NAVAL_PHASES ? turn.act[from][side].launched - NAVAL_PHASES : 0;
                    CHECK(sent ? match.side[side].coming[from].weapon == turn.act[from][side].weapon + 1 && match.side[side].coming[from].phase == sent - 1
                               : !match.side[side].coming[from].weapon, "seed %u turn %d: a torpedo for the next turn is lost", number, match.turn);
                    crossed += sent > 0;
                }
            }
            if (!match.end) CHECK(!memcmp(next, match.wind, sizeof next), "seed %u turn %d: the next turn's wind was another", number, match.turn);
            naval_match_digest(&match, digest);
            memcpy(chain, all, 32), memcpy(chain + 32, digest, 32);
            naval_sha256(chain, 64, all);
        }
        CHECK(match.turn <= NAVAL_TURNS, "a match of %d turns", match.turn);
    }
    CHECK(crossed > 300, "only %d torpedoes into a next turn", crossed);
    for (i = 0; i < 32; i++) printf("%02x", all[i]);
    printf("  3000 matches, %d torpedoes into a next turn\n", crossed);
}

static void balance(int each)
{
    
    double power[NAVAL_SHIPS];
    int round, a, b;

    for (a = 0; a < NAVAL_SHIPS; a++) power[a] = naval_classes[a].handicap;
    for (round = 0; round < 24; round++) {
        double won[NAVAL_SHIPS] = {0}, played[NAVAL_SHIPS] = {0}, worst = 0, worst_pair = 0;
        int turns = 0, matches = 0, draws = 0, first = 0;
        for (a = 0; a < NAVAL_SHIPS; a++) {
            for (b = 0; b < a; b++) {
                double pair = 0;
                int k;
                for (k = 0; k < each; k++) {
                    int turned = k & 1;
                    double both[2] = {power[turned ? b : a], power[turned ? a : b]};
                    int winner = match_of(turned ? b : a, turned ? a : b, (uint32_t)(round * 100000 + a * 5000 + b * 200 + k),
                                          2 + (k >> 1 & 1), both, &turns);
                    double score = winner == 2 ? 0.5 : (winner == turned) ? 1 : 0;
                    pair += score, matches++, draws += winner == 2, first += winner == 0;
                }
                won[a] += pair, won[b] += each - pair, played[a] += each, played[b] += each;
                pair = pair / each - 0.5;
                if (pair < 0) pair = -pair;
                if (pair > worst_pair) worst_pair = pair;
            }
        }
        for (a = 0; a < NAVAL_SHIPS; a++) {
            double off = won[a] / played[a] - 0.5;
            if ((off < 0 ? -off : off) > worst) worst = off < 0 ? -off : off;
            if (round == 23) printf("ship %2d: wins %.1f%%, handicap %.0f\n", a, 100 * won[a] / played[a], power[a]);
            else power[a] *= 1 - off * (round < 8 ? 0.3 : 0.1);
        }
        printf("round %d: the ship furthest from half by %.1f%%, the pair by %.1f%%; %.1f turns, %.1f%% draws, side 0 wins %.1f%%\n",
               round, 100 * worst, 100 * worst_pair, (double)turns / matches, 100.0 * draws / matches, 100.0 * first / matches);
    }
}

static void tell(int a, int b, uint32_t number)
{
    static const char *const kinds[] = {"focus", "guard", "repair", "fires"}, *const results[] = {"misses", "hits", "CRITICAL"};
    uint8_t seed[NAVAL_SEED];
    uint32_t luck = number | 1;
    NavalMatch match;
    NavalShip ship[2];
    NavalOrders orders[2];
    NavalTurn turn;

    seed_of(number, seed);
    naval_fair_ship(a, &ship[0]), naval_fair_ship(b, &ship[1]);
    naval_match_start(&match, seed, &ship[0], &ship[1]);
    while (!match.end) {
        int phase, side, i, now = match.turn;
        naval_plan(&match, 0, 3, &luck, &orders[0]), naval_plan(&match, 1, 3, &luck, &orders[1]);
        printf("turn %d: %d/%d against %d/%d\n", now, match.side[0].hull, match.side[0].spirit, match.side[1].hull, match.side[1].spirit);
        naval_play(&match, orders, &turn);
        for (phase = 0; phase < turn.phases; phase++) {
            const NavalWind *wind = &turn.wind[phase];
            printf("  phase %d (aim %d/%d harm %d/%d)", phase + 1, wind->aim[0], wind->aim[1], wind->harm[0], wind->harm[1]);
            for (side = 0; side < 2; side++) {
                const NavalAct *act = &turn.act[phase][side];
                printf(" | %c %s", 'A' + side, act->done ? kinds[act->kind] : "-");
                if (act->done && act->kind == NAVAL_FIRE) printf(" %d", act->weapon);
                if (act->launched) printf(" for %d", act->launched);
                for (i = 0; i < act->shots; i++) printf(" [%d %s %d]", act->shot[i].weapon, results[act->shot[i].result], act->shot[i].damage);
                if (act->repaired) printf(" +%d", act->repaired);
            }
            printf("\n");
        }
    }
    printf("end %d, side %c, %d against %d\n", match.end, 'A' + match.winner, match.side[0].hull, match.side[1].hull);
}

int main(int count, char **words)
{
    if (count > 1 && !strcmp(words[1], "--balance")) { balance(count > 2 ? atoi(words[2]) : 60); return 0; }
    if (count > 3 && !strcmp(words[1], "--match")) { tell(atoi(words[2]), atoi(words[3]), count > 4 ? (uint32_t)atoi(words[4]) : 1); return 0; }
    check_sha();
    check_rules();
    printf(failures ? "%d FAILED\n" : "all right\n", failures);
    return failures != 0;
}
