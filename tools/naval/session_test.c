/* Checks of a match between two captains (port/host/naval_session.c): two processes joined by a pair of sockets that
 * keep messages whole, each captain a planner that also changes its mind, surrenders, asks for another match or goes
 * back to the dock. Both must come to the same matches; the lines they print are compared.
 *   cc -std=gnu99 -O2 -I port/host tools/naval/session_test.c port/host/naval_session.c port/host/naval_rules.c \
 *      port/host/naval_ships.c port/host/naval_gear.c port/host/naval_random.c -o session_test && ./session_test [MATCHES] [SEED] [practice]
 * With -DREAL_LINK and port/host/naval_link.c: ./session_test MATCHES SEED WAY host|CODE, over the real link. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "naval_link.h"
#include "naval_session.h"

static int host_here;

#ifndef REAL_LINK
static int line = -1, over;

int naval_link_is_host(void) { return host_here; }
NavalLinkState naval_link_state(void) { return over ? NAVAL_LINK_FAILED : NAVAL_LINK_LINKED; }
NavalProblem naval_link_problem(void) { return over ? NAVAL_PROBLEM_LEFT : NAVAL_PROBLEM_NONE; }
void naval_link_poll(uint32_t now_ms) { (void)now_ms; }
void naval_link_close(void) { close(line); }
int naval_link_send(const void *message, unsigned size)
{
    return send(line, message, size, MSG_NOSIGNAL) == (ssize_t)size || errno == EPIPE;
}
unsigned naval_link_receive(void *message, unsigned room)
{
    ssize_t size = recv(line, message, room, MSG_DONTWAIT);
    if (size == 0) over = 1;
    return size > 0 ? (unsigned)size : 0;
}
#endif

static uint32_t luck;
static unsigned chance(unsigned most)
{
    luck ^= luck << 13, luck ^= luck >> 17, luck ^= luck << 5;
    return (luck >> 4) % most;
}

/* Any ship with anything on it: the session takes off what it cannot bear. */
static void choose(void)
{
    NavalFit fit;
    int i, ship = (int)chance(NAVAL_SHIPS);

    if (chance(3)) naval_harbour_fit(ship, (int)chance(NAVAL_FITS), &fit);
    else for (i = 0; i < NAVAL_FIT_PLACES; i++) fit.place[i] = (uint8_t)chance(NAVAL_PIECES);
    naval_session_choose(ship, &fit);
}

static uint32_t real_ms(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint32_t)(now.tv_sec * 1000 + now.tv_nsec / 1000000);
}

static void pause_a_little(void)
{
    struct timespec wait = {0, 50000};
    nanosleep(&wait, NULL);
}

#define CHECK_FIT(ship, fit) if (!naval_fit_right(ship, fit)) { fprintf(stderr, "a fit that is not right was played\n"); return 1; }

/* 0 when all went well. Prints a line a match: how it ended, the digest and both ships. */
static int captain(int matches, int practice, FILE *out)
{
    uint32_t start = real_ms();
    int done = 0, fresh = 1, wait = 0;

    naval_session_start(host_here ? "Host" : "Guest", practice ? "Harbour captain" : NULL, 2, real_ms());
    while (done < matches) {
        NavalStage stage;
        naval_session_poll(real_ms());
        stage = naval_session_stage();
        if (stage == NAVAL_STAGE_BROKEN) {
            fprintf(stderr, "%s: broken, trouble %d after %d matches\n", host_here ? "host" : "guest", naval_session_trouble(), done);
            return 1;
        }
        if (real_ms() - start > 50000) {
            fprintf(stderr, "%s: too long, at stage %d after %d matches\n", host_here ? "host" : "guest", stage, done);
            return 1;
        }
        if (stage < NAVAL_STAGE_OVER) fresh = 1;
        if (wait > 0) { wait--; pause_a_little(); continue; }
        wait = (int)chance(4);
        switch (stage) {
        case NAVAL_STAGE_DOCK:
            switch (chance(6)) {
            case 0: choose(); break;
            case 1: naval_session_ready(!naval_session_am_ready()); break;
            case 2:
                if (naval_session_is_host() && !chance(3)) naval_session_set_rules((NavalRules){(uint8_t)chance(2)});
                break;
            default: naval_session_ready(1); break;
            }
            break;
        case NAVAL_STAGE_PLANNING: {
            NavalOrders orders;
            naval_plan(naval_session_match(), naval_session_side(), (int)chance(4), &luck, &orders);
            if (!chance(200)) naval_session_surrender();
            else naval_session_order(&orders);
            naval_session_say((int)chance(NAVAL_PHRASES));
            break;
        }
        case NAVAL_STAGE_SHOWING: if (!chance(3)) naval_session_shown(); break;
        case NAVAL_STAGE_OVER:
            if (fresh) {
                const NavalMatch *match = naval_session_match();
                uint8_t digest[32];
                int i;
                naval_match_digest(match, digest);
                CHECK_FIT(naval_session_my_ship(), naval_session_my_fit());
                CHECK_FIT(naval_session_their_ship(), naval_session_their_fit());
                fprintf(out, "%d %d %d-%d ", match->end, match->winner, match->side[0].ship.id, match->side[1].ship.id);
                for (i = 0; i < 8; i++) fprintf(out, "%02x", digest[i]);
                fprintf(out, " turn %d\n", match->turn);
                fresh = 0, done++;
            } else if (chance(3)) naval_session_again();
            else if (!chance(3)) naval_session_to_dock();
            break;
        default: break;
        }
        while (naval_session_heard() >= 0) {}
    }
    /* Stay until the other has everything. */
    for (wait = 0; wait < 4000 && !practice; wait++) { naval_session_poll(real_ms()); pause_a_little(); }
    return 0;
}

int main(int count, char **words)
{
    int matches = count > 1 ? atoi(words[1]) : 20;
    uint32_t seed = count > 2 ? (uint32_t)atoi(words[2]) : 1;
#ifdef REAL_LINK
    NavalWay way = (NavalWay)(count > 3 ? atoi(words[3]) : 0);
    host_here = count > 4 && !strcmp(words[4], "host");
    luck = seed * 2 + (uint32_t)host_here + 77;
    naval_link_services(getenv("NAVAL_RELAY"), getenv("NAVAL_STUN"));
    if (host_here) naval_link_host(way, "Host", real_ms());
    else naval_link_join(way, words[4], "Guest", real_ms());
    while (naval_link_state() != NAVAL_LINK_LINKED) {
        static int told;
        naval_link_poll(real_ms());
        if (naval_link_state() == NAVAL_LINK_FAILED) { fprintf(stderr, "no link: problem %d\n", naval_link_problem()); return 2; }
        if (host_here && !told && naval_link_state() == NAVAL_LINK_WAITING) { fprintf(stderr, "code %s\n", naval_link_code()); told = 1; }
        pause_a_little();
    }
    return captain(matches, 0, stdout);
#else
    int pair[2], status, result;
    FILE *mine;
    char a[4096 * 8], b[sizeof a];
    int answers[2];
    pid_t child;

    if (count > 3) { luck = seed; host_here = 1; return captain(matches, 1, stdout); }
    if (socketpair(AF_UNIX, SOCK_SEQPACKET, 0, pair) || pipe(answers)) return 2;
    mine = tmpfile();
    child = fork();
    host_here = child != 0;
    line = pair[host_here], close(pair[!host_here]);
    luck = seed * 2654435761u + (uint32_t)host_here * 77777 + 1;
    if (!child) {
        FILE *back = fdopen(answers[1], "w");
        close(answers[0]);
        result = captain(matches, 0, back);
        fclose(back);
        exit(result);
    }
    close(answers[1]);
    result = captain(matches, 0, mine);
    rewind(mine);
    a[fread(a, 1, sizeof a - 1, mine)] = '\0';
    {
        FILE *theirs = fdopen(answers[0], "r");
        b[fread(b, 1, sizeof b - 1, theirs)] = '\0';
    }
    waitpid(child, &status, 0);
    if (result || status || strcmp(a, b)) {
        printf("FAILED seed %u: host %d guest %d\n--- host\n%s--- guest\n%s", seed, result, status, a, b);
        return 1;
    }
    printf("seed %u: %d matches the same on both sides\n", seed, matches);
    return 0;
#endif
}
