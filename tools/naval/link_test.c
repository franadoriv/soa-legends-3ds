/* The test of the link between two captains (port/host/naval_link.c), run by tools/naval/test_link.sh:
 *
 *   link_test CASE [relay.py]     exit 0 when it passed; without a case, the list of them
 *
 * The captains are real processes, each with a link of its own, over real sockets of this machine. naval_link.c is
 * built with NAVAL_LINK_TEST, whose functions shorten the long waits, make bad weather for the UDP packets and put
 * bytes into the parsers. A case that needs a relay starts its own on a free port, so all cases can run at the same
 * time. */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "naval_link.h"

void naval_link_test_set(unsigned percent, unsigned loss, unsigned doubled, unsigned delay, int door, uint16_t port);
void naval_link_test_cut(void);
void naval_link_test_packet(const uint8_t *bytes, unsigned size, int sign);
void naval_link_test_stun(const uint8_t *bytes, unsigned size, int right);
void naval_link_test_relay(const uint8_t *bytes, unsigned size, int shaking);
uint64_t naval_link_test_siphash(uint64_t k0, uint64_t k1, const void *data, unsigned size);
void naval_link_test_accept(const char *key, char out[32]);
extern void (*naval_link_test_tap)(const uint8_t *packet, unsigned size);

/* -- this process ----------------------------------------------------------------------------------------- */

static const char *who = "test";
static const char *relay_path = "tools/naval/relay.py";
static int to_parent = -1, from_parent = -1;
static uint32_t clock_offset; /* the links' clocks start anywhere, and one passes 0 on the way */

static uint32_t now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint32_t)(t.tv_sec * 1000 + t.tv_nsec / 1000000) + clock_offset;
}

static void rest(void) { usleep(400); }

static void stop(const char *file, int at, const char *format, ...) __attribute__((noreturn, format(printf, 3, 4)));
static void stop(const char *file, int at, const char *format, ...)
{
    va_list list;
    char text[512];
    va_start(list, format);
    vsnprintf(text, sizeof text, format, list);
    va_end(list);
    printf("  %s: FAILED at %s:%d: %s (state %d, problem %d)\n", who, file, at, text, naval_link_state(),
           naval_link_problem());
    fflush(stdout);
    _exit(1);
}
#define CHECK(right, ...)                                          \
    do {                                                           \
        if (!(right)) stop("link_test.c", __LINE__, __VA_ARGS__);  \
    } while (0)

void port_log(const char *format, ...) __attribute__((format(printf, 1, 2)));
void port_log(const char *format, ...)
{
    static uint32_t start;
    va_list list;
    if (!getenv("NAVAL_TEST_LOG")) return;
    if (!start) start = now();
    printf("  %s %5u: ", who, now() - start);
    va_start(list, format);
    vprintf(format, list);
    va_end(list);
    printf("\n");
    fflush(stdout);
}

/* -- processes: each captain talks with the parent in lines ------------------------------------------------- */

typedef struct Process {
    const char *name;
    pid_t pid;
    int in, out; /* what it says; what it is told */
} Process;

static void tell(int file, const char *format, ...) __attribute__((format(printf, 2, 3)));
static void tell(int file, const char *format, ...)
{
    va_list list;
    char text[256];
    int n;
    va_start(list, format);
    n = vsnprintf(text, sizeof text, format, list);
    va_end(list);
    text[n++] = '\n';
    if (write(file, text, (size_t)n) != n) _exit(3);
}

/* A line, waiting at most so many ms; 0 when none came. */
static int hear(int file, char *text, size_t size, int wait)
{
    size_t used = 0;
    struct pollfd watch = {file, POLLIN, 0};
    while (poll(&watch, 1, used ? 1000 : wait) > 0) {
        char c;
        if (read(file, &c, 1) != 1) return 0;
        if (c == '\n') {
            text[used] = '\0';
            return 1;
        }
        if (used + 1 < size) text[used++] = c;
    }
    return 0;
}

static Process start(const char *name, void (*play)(const void *), const void *plan)
{
    Process process = {name, 0, -1, -1};
    int up[2], down[2];

    fflush(stdout);
    if (pipe2(up, O_CLOEXEC) || pipe2(down, O_CLOEXEC)) stop("link_test.c", __LINE__, "no pipes");
    process.pid = fork();
    if (process.pid == 0) {
        prctl(PR_SET_PDEATHSIG, SIGKILL);
        close(up[0]), close(down[1]);
        to_parent = up[1], from_parent = down[0];
        who = name;
        clock_offset = strcmp(name, "host") == 0 ? 0xFFFFFFFFu - now() - 1500 : 0x7FFFFFFFu - now() - 1500;
        play(plan);
        fflush(stdout);
        exit(0);
    }
    close(up[1]), close(down[0]);
    process.in = up[0], process.out = down[1];
    return process;
}

/* Waits for a line that starts with `word`; the rest of it goes to `text`. */
static void expect(Process *process, const char *word, char *text, size_t size, int wait)
{
    char heard[256];
    while (hear(process->in, heard, sizeof heard, wait)) {
        if (strncmp(heard, word, strlen(word)) != 0) continue;
        if (text) snprintf(text, size, "%s", heard + strlen(word));
        return;
    }
    stop("link_test.c", __LINE__, "%s did not say \"%s\"", process->name, word);
}

static void finish(Process *process, int wait)
{
    uint32_t begin = now();
    int status = 0;
    while (waitpid(process->pid, &status, WNOHANG) == 0) {
        CHECK(now() - begin < (uint32_t)wait, "%s is not done after %d ms", process->name, wait);
        usleep(2000);
    }
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0, "%s ended with status %x", process->name, status);
    close(process->in), close(process->out);
}

static void end(Process *process)
{
    kill(process->pid, SIGKILL);
    waitpid(process->pid, NULL, 0);
    close(process->in), close(process->out);
}

/* -- services --------------------------------------------------------------------------------------------- */

static int bound(int type, uint16_t *port)
{
    struct sockaddr_in address = {.sin_family = AF_INET, .sin_port = htons(*port)};
    socklen_t length = sizeof address;
    int s = socket(AF_INET, type | SOCK_CLOEXEC, 0), one = 1;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (type == SOCK_STREAM) setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    CHECK(s >= 0 && bind(s, (struct sockaddr *)&address, sizeof address) == 0, "bind: %s", strerror(errno));
    getsockname(s, (struct sockaddr *)&address, &length);
    *port = ntohs(address.sin_port);
    return s;
}

static uint16_t free_port(int type)
{
    uint16_t port = 0;
    close(bound(type, &port));
    return port;
}

/* The port for rooms near, in every program of a case: below those the system and the links take for themselves, which
 * other cases do all the time. */
static uint16_t near_free(void)
{
    static uint32_t turn;
    for (;;) {
        struct sockaddr_in address = {.sin_family = AF_INET};
        int s = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0), fine;
        uint16_t port = (uint16_t)(10000 + ((uint32_t)getpid() * 7u + turn++) % 20000);
        address.sin_port = htons(port);
        fine = bind(s, (struct sockaddr *)&address, sizeof address) == 0;
        close(s);
        if (fine) return port;
    }
}

typedef struct Relay {
    Process process;
    uint16_t port, stun_port;
    const char *more[4];
    char service[32], stun[32];
} Relay;

static void relay_play(const void *plan)
{
    const Relay *relay = plan;
    char port[8], stun[8];
    snprintf(port, sizeof port, "%u", relay->port);
    snprintf(stun, sizeof stun, "%u", relay->stun_port);
    dup2(to_parent, 1), dup2(to_parent, 2);
    execlp("python3", "python3", relay_path, "--host", "127.0.0.1", "--port", port, "--stun-port", stun,
           relay->more[0], relay->more[1], relay->more[2], relay->more[3], (char *)NULL);
    _exit(127);
}

static void relay_start(Relay *relay)
{
    if (!relay->port) {
        relay->port = free_port(SOCK_STREAM), relay->stun_port = free_port(SOCK_DGRAM);
        snprintf(relay->service, sizeof relay->service, "127.0.0.1:%u", relay->port);
        snprintf(relay->stun, sizeof relay->stun, "127.0.0.1:%u", relay->stun_port);
    }
    relay->process = start("relay", relay_play, relay);
    {   /* its log's first line: "HH:MM:SS the harbour is open..." */
        char text[256];
        CHECK(hear(relay->process.in, text, sizeof text, 15000) && strstr(text, "harbour is open"), "no relay");
    }
}

/* The relay's log since then must hold neither a code nor an address. */
static void relay_log_checked(Relay *relay, const char *code)
{
    char text[256];
    while (hear(relay->process.in, text, sizeof text, 50)) {
        CHECK(!strstr(text, code) && !strstr(text, "127.0"), "the relay logged: %s", text);
    }
}

/* -- captains --------------------------------------------------------------------------------------------- */

typedef struct Plan {
    NavalWay way;
    const char *relay, *stun, *name;
    unsigned count;                                /* messages each way */
    unsigned percent, loss, doubled, delay;        /* naval_link_test_set */
    int door, crossing, near;                      /* near: the port for rooms near */
    int guest_closes, away;                        /* away: must have been seen away at least so often */
    unsigned chatter;                              /* a pause of so many ms after each message sent */
    int busy;                                      /* polls, but reads its messages only every other 300 ms */
    NavalProblem problem;                          /* what must come instead of a link */
    int never;                                     /* the other vanishes: AWAY, then LOST */
} Plan;

static unsigned message_make(int from_host, uint32_t number, uint8_t out[NAVAL_MESSAGE_MOST])
{
    uint32_t luck = (number + 1) * 2654435761u ^ (from_host ? 0x5bd1e995u : 0), i;
    unsigned size;
    luck ^= luck >> 15;
    size = number == 0 ? 1 : number == 1 ? NAVAL_MESSAGE_MOST : 1 + luck % NAVAL_MESSAGE_MOST;
    for (i = 0; i < size; i++) {
        luck = luck * 1664525u + 1013904223u;
        out[i] = (uint8_t)(luck >> 24);
    }
    return size;
}

static void set(const Plan *plan)
{
    naval_link_test_set(plan->percent ? plan->percent : 100, plan->loss, plan->doubled, plan->delay, plan->door,
                        (uint16_t)plan->near);
    naval_link_services(plan->relay, plan->stun);
}

static void wait_for(NavalLinkState state, uint32_t most)
{
    uint32_t begin = now();
    while (naval_link_state() != state) {
        CHECK(now() - begin < most, "state %d did not come within %u ms", state, most);
        CHECK(naval_link_state() != NAVAL_LINK_FAILED, "failed on the way to state %d", state);
        naval_link_poll(now());
        rest();
    }
}

static void wait_for_problem(NavalProblem problem, uint32_t most)
{
    uint32_t begin = now();
    while (naval_link_state() != NAVAL_LINK_FAILED) {
        CHECK(now() - begin < most, "problem %d did not come within %u ms", problem, most);
        naval_link_poll(now());
        rest();
    }
    CHECK(naval_link_problem() == problem, "problem %d, not %d", naval_link_problem(), problem);
}

static void linger(uint32_t time)
{
    uint32_t begin = now();
    while (now() - begin < time) {
        naval_link_poll(now());
        rest();
    }
}

/* All the messages each way, compared; then each says that it has all, the guest that it knows so, and one closes. */
static void exchange(const Plan *plan)
{
    static uint8_t mine[NAVAL_MESSAGE_MOST], theirs[NAVAL_MESSAGE_MOST], right[NAVAL_MESSAGE_MOST];
    int host = naval_link_is_host(), away = 0, was_away = 0, closes = host != plan->guest_closes;
    uint32_t sent = 0, had = 0, begin = now(), last = begin, wait_until = begin, finals = closes ? 2 : 1, said = 0, i;
    unsigned size;

    while (had < plan->count + finals || sent < plan->count || said < 3 - finals) {
        naval_link_poll(now());
        CHECK(naval_link_state() == NAVAL_LINK_LINKED || naval_link_state() == NAVAL_LINK_AWAY,
              "over after %u sent and %u received", sent, had);
        CHECK(now() - last < 20000, "no progress: %u sent, %u received", sent, had);
        if (naval_link_state() == NAVAL_LINK_AWAY && !was_away) away++;
        was_away = naval_link_state() == NAVAL_LINK_AWAY;
        while (sent < plan->count && (!plan->chatter || (int32_t)(now() - wait_until) >= 0)) {
            if (!naval_link_send(mine, message_make(host, sent, mine))) break;
            sent++, wait_until = now() + plan->chatter;
        }
        for (i = 0; i < 16 && (!plan->busy || now() / 300 % 2) && (size = naval_link_receive(theirs, sizeof theirs));
             i++) {
            last = now();
            if (had < plan->count) {
                CHECK(size == message_make(!host, had, right) && memcmp(theirs, right, size) == 0,
                      "message %u is wrong (%u bytes)", had, size);
                if ((had + 1) % 100 == 0) tell(to_parent, "progress %u", had + 1);
            } else {
                CHECK(size == 5 && memcmp(theirs, "final", 5) == 0, "a message too many: %u, %u bytes", had, size);
            }
            had++;
        }
        if (sent == plan->count && said == 0 && had >= plan->count) said += naval_link_send("final", 5);
        if (said == 1 && !closes && had == plan->count + 1) said += naval_link_send("final", 5);
    }
    if (closes) {
        printf("  %s: %u messages each way in %u ms, round trip %u ms, away %d times\n", who, plan->count,
               now() - begin, naval_link_round_trip(), away);
        CHECK(naval_link_round_trip() > 0, "no round trip measured");
        naval_link_close();
        CHECK(naval_link_state() == NAVAL_LINK_CLOSED && naval_link_code()[0] == '\0', "not closed");
        linger(800);
    } else {
        wait_for_problem(NAVAL_PROBLEM_LEFT, 5000);
        naval_link_close();
    }
    CHECK(away >= plan->away, "seen away %d times only", away);
}

/* The other captain is killed: seen away, then lost; not before. */
static void left_alone(void)
{
    uint32_t begin = now();
    while (naval_link_state() == NAVAL_LINK_LINKED && now() - begin < 20000) naval_link_poll(now()), rest();
    CHECK(naval_link_state() == NAVAL_LINK_AWAY, "not away");
    begin = now();
    CHECK(naval_link_send("still there?", 12), "a message must be taken while the other is away");
    wait_for_problem(NAVAL_PROBLEM_LOST, 20000);
    printf("  %s: lost %u ms after away\n", who, now() - begin);
    CHECK(now() - begin > 2000, "lost too soon");
}

static void host_play(const void *argument)
{
    const Plan *plan = argument;
    char text[64];

    set(plan);
    CHECK(naval_link_host(plan->way, plan->name ? plan->name : "A captain", now()), "cannot host");
    if (plan->problem) {
        wait_for_problem(plan->problem, 20000);
        naval_link_close();
        return;
    }
    wait_for(NAVAL_LINK_WAITING, 10000);
    CHECK(naval_link_is_host() && !naval_link_wants_other_code(), "a host");
    tell(to_parent, "code %s", naval_link_code());
    if (plan->crossing) {
        while (!hear(from_parent, text, sizeof text, 0)) naval_link_poll(now()), rest();
        CHECK(naval_link_state() == NAVAL_LINK_WAITING, "the guest came in although its packets are refused");
        CHECK(!naval_link_other_code(naval_link_code(), now()), "the own code as the other's");
        CHECK(!naval_link_other_code("AAAA-AAAA-AAAA", now()), "a mistyped code");
        CHECK(naval_link_problem() == NAVAL_PROBLEM_BAD_CODE && naval_link_state() == NAVAL_LINK_WAITING, "goes on");
        CHECK(naval_link_other_code(text, now()), "the guest's code %s", text);
    }
    wait_for(NAVAL_LINK_LINKED, 30000);
    tell(to_parent, "linked");
    if (plan->never) {
        left_alone();
    } else {
        exchange(plan);
    }
}

static void guest_play(const void *argument)
{
    const Plan *plan = argument;
    char text[64];
    uint8_t byte;

    set(plan);
    if (plan->way == NAVAL_WAY_LOCAL) {
        NavalNear near[NAVAL_NEAR_MOST];
        uint32_t begin = now();
        int count, i, found = -1;
        CHECK(naval_link_search(now()), "cannot search");
        while (found < 0) {
            CHECK(now() - begin < 10000, "%s was not found", plan->name);
            naval_link_poll(now());
            count = naval_link_near(near);
            for (i = 0; i < count; i++) {
                if (strcmp(near[i].name, plan->name) == 0) found = i;
            }
            rest();
        }
        CHECK(!naval_link_join_near(near[found].id ^ 1, "B", now()), "joined a room that is not there");
        CHECK(naval_link_join_near(near[found].id, "Another captain", now()), "cannot join");
    } else {
        CHECK(hear(from_parent, text, sizeof text, 20000), "no code to join");
        CHECK(naval_link_join(plan->way, text, "Another captain", now()), "cannot join with %s", text);
    }
    if (plan->problem) {
        wait_for_problem(plan->problem, 20000);
        CHECK(!naval_link_send("x", 1) && !naval_link_receive(&byte, 1), "a message without a link");
        naval_link_close();
        return;
    }
    if (plan->crossing) {
        while (!naval_link_wants_other_code()) naval_link_poll(now()), rest();
        tell(to_parent, "mine %s", naval_link_code());
    }
    wait_for(NAVAL_LINK_LINKED, 20000);
    CHECK(!naval_link_is_host() && !naval_link_wants_other_code(), "a guest");
    tell(to_parent, "linked");
    if (plan->never) {
        left_alone();
    } else {
        exchange(plan);
    }
}

/* A host and a guest from the first word to the last. */
static void pair(Plan *plan)
{
    Process host = start("host", host_play, plan), guest;
    char code[64];
    expect(&host, "code ", code, sizeof code, 15000);
    guest = start("guest", guest_play, plan);
    tell(guest.out, "%s", code);
    if (plan->crossing) {
        char mine[64];
        expect(&guest, "mine ", mine, sizeof mine, 15000);
        tell(host.out, "%s", mine);
    }
    finish(&host, 45000);
    finish(&guest, 10000);
}

/* -- the harbour room ------------------------------------------------------------------------------------- */

static void case_room(void)
{
    Relay relay = {.port = 0};
    Plan plan = {.way = NAVAL_WAY_ROOM, .count = 2000};
    relay_start(&relay);
    plan.relay = relay.service;
    pair(&plan);
    end(&relay.process);
}

/* A name to look up, a wrong code, a third captain, a code used again after the end, the guest leaving. */
static void case_room_doors(void)
{
    Relay relay = {.port = 0};
    char name[48], code[64], wrong[64];
    Plan plan = {.way = NAVAL_WAY_ROOM, .count = 100, .guest_closes = 1, .chatter = 10, .busy = 1};
    Plan nobody = {.way = NAVAL_WAY_ROOM, .problem = NAVAL_PROBLEM_NO_ROOM};
    Plan third = {.way = NAVAL_WAY_ROOM, .problem = NAVAL_PROBLEM_FULL};
    Process host, guest, other;

    relay_start(&relay);
    snprintf(name, sizeof name, "ws://localhost:%u/room", relay.port);
    plan.relay = third.relay = nobody.relay = name;
    host = start("host", host_play, &plan);
    expect(&host, "code ", code, sizeof code, 15000);
    CHECK(strlen(code) == 6 && strspn(code, "012345") == 6, "a code of %s", code);
    snprintf(wrong, sizeof wrong, "%s", code);
    wrong[3] = wrong[3] == '5' ? '0' : wrong[3] + 1;
    other = start("wrong code", guest_play, &nobody);
    tell(other.out, "%s", wrong);
    finish(&other, 10000);
    guest = start("guest", guest_play, &plan);
    tell(guest.out, "%c%c-%c%c %s", code[0], code[1], code[2], code[3], code + 4);
    expect(&guest, "linked", NULL, 0, 10000);
    other = start("third", guest_play, &third);
    tell(other.out, "%s", code);
    finish(&other, 10000);
    finish(&guest, 20000);
    finish(&host, 10000);
    other = start("late", guest_play, &nobody);
    tell(other.out, "%s", code);
    finish(&other, 10000);
    relay_log_checked(&relay, code);
    end(&relay.process);
}

/* A TCP proxy that throws the connections away in the middle, with whatever is in them. */
typedef struct Cutter {
    uint16_t port, to;
    unsigned every;
} Cutter;

static void cutter_play(const void *argument)
{
    const Cutter *cutter = argument;
    struct sockaddr_in there = {.sin_family = AF_INET, .sin_port = htons(cutter->to)};
    struct linger hard = {1, 0};
    int ends[32][2], count = 0, i, k;
    uint16_t port = cutter->port;
    int server = bound(SOCK_STREAM, &port);
    uint32_t next = now() + cutter->every;
    unsigned cuts = 0;

    there.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    listen(server, 8);
    tell(to_parent, "ready");
    for (;;) {
        struct pollfd watch[65] = {{server, POLLIN, 0}};
        uint8_t bytes[3000];
        for (i = 0; i < count; i++) {
            watch[1 + 2 * i] = (struct pollfd){ends[i][0], POLLIN, 0};
            watch[2 + 2 * i] = (struct pollfd){ends[i][1], POLLIN, 0};
        }
        poll(watch, (nfds_t)(1 + 2 * count), 5);
        for (i = count - 1; i >= 0; i--) {
            int over = 0;
            for (k = 0; k < 2 && !over; k++) {
                ssize_t n;
                if (!watch[1 + 2 * i + k].revents) continue;
                n = recv(ends[i][k], bytes, sizeof bytes, 0);
                over = n <= 0 || send(ends[i][!k], bytes, (size_t)n, MSG_NOSIGNAL) != n;
            }
            if (!over && (int32_t)(now() - next) < 0) continue;
            for (k = 0; k < 2; k++) {
                if (!over) setsockopt(ends[i][k], SOL_SOCKET, SO_LINGER, &hard, sizeof hard);
                close(ends[i][k]);
            }
            if (!over) cuts++;
            memmove(&ends[i], &ends[i + 1], (size_t)(--count - i) * sizeof ends[0]);
        }
        if ((int32_t)(now() - next) >= 0) {
            next = now() + cutter->every / 2 + (cuts * 7919u) % cutter->every;
            tell(to_parent, "cut %u", cuts);
        }
        if ((watch[0].revents & POLLIN) && count < 32) {
            ends[count][0] = accept(server, NULL, NULL);
            ends[count][1] = socket(AF_INET, SOCK_STREAM, 0);
            if (connect(ends[count][1], (struct sockaddr *)&there, sizeof there) == 0) {
                count++;
            } else {
                close(ends[count][0]), close(ends[count][1]);
            }
        }
    }
}

static void case_room_cut(void)
{
    Relay relay = {.port = 0};
    Cutter cutter = {free_port(SOCK_STREAM), 0, 600};
    Plan plan = {.way = NAVAL_WAY_ROOM, .count = 2000, .away = 2};
    Process proxy;
    char service[32], text[64] = "0";

    relay_start(&relay);
    cutter.to = relay.port;
    proxy = start("cutter", cutter_play, &cutter);
    expect(&proxy, "ready", NULL, 0, 5000);
    snprintf(service, sizeof service, "127.0.0.1:%u", cutter.port);
    plan.relay = service;
    pair(&plan);
    while (hear(proxy.in, text, sizeof text, 0)) {}
    printf("  connections cut: %s\n", text);
    end(&proxy);
    end(&relay.process);
}

/* The relay itself killed, twice, and started again without a memory. */
static void case_room_restart(void)
{
    Relay relay = {.port = 0};
    Plan plan = {.way = NAVAL_WAY_ROOM, .count = 2000, .away = 2};
    Process host, guest;
    char code[64];
    int times;

    relay_start(&relay);
    plan.relay = relay.service;
    host = start("host", host_play, &plan);
    expect(&host, "code ", code, sizeof code, 15000);
    end(&relay.process); /* also while the host waits alone */
    relay_start(&relay);
    usleep(2500000); /* the host comes back at most 2 seconds after the relay (naval_link.c relay_dropped) */
    guest = start("guest", guest_play, &plan);
    tell(guest.out, "%s", code);
    for (times = 0; times < 2; times++) {
        expect(&host, times ? "progress 1300" : "progress 600", NULL, 0, 20000);
        end(&relay.process);
        usleep(400000);
        relay_start(&relay);
    }
    finish(&host, 45000);
    finish(&guest, 10000);
    end(&relay.process);
}

/* A captain whose program dies: the relay says so at once, and the place is given up in time; no service at all, and
 * one that says nothing or nonsense. */
static void mute_play(const void *argument)
{
    uint16_t port = *(const uint16_t *)argument;
    int server = bound(SOCK_STREAM, &port), client;
    listen(server, 4);
    tell(to_parent, "ready");
    client = accept(server, NULL, NULL);
    (void)client; /* never a word */
    for (;;) {
        client = accept(server, NULL, NULL);
        send(client, "HTTP/1.1 200 OK\r\nServer: something else\r\n\r\nhello", 49, MSG_NOSIGNAL);
        close(client);
    }
}

static void case_room_lost(void)
{
    Relay relay = {.port = 0};
    Plan plan = {.way = NAVAL_WAY_ROOM, .percent = 4, .never = 1};
    Plan nothing = {.way = NAVAL_WAY_ROOM, .percent = 10, .problem = NAVAL_PROBLEM_NO_SERVICE};
    Process host, guest, mute;
    uint16_t port = free_port(SOCK_STREAM);
    char code[64], service[32];
    int i;

    relay_start(&relay);
    plan.relay = relay.service;
    host = start("host", host_play, &plan);
    expect(&host, "code ", code, sizeof code, 15000);
    guest = start("guest", guest_play, &plan);
    tell(guest.out, "%s", code);
    expect(&host, "linked", NULL, 0, 10000);
    expect(&guest, "linked", NULL, 0, 10000);
    end(&guest);
    snprintf(service, sizeof service, "127.0.0.1:%u", port);
    nothing.relay = service;
    for (i = 0; i < 3; i++) { /* refused; accepted without a word; another kind of server */
        Process alone;
        if (i == 1) {
            mute = start("mute", mute_play, &port);
            expect(&mute, "ready", NULL, 0, 5000);
        }
        alone = start("host", host_play, &nothing);
        finish(&alone, 5000);
    }
    end(&mute);
    finish(&host, 20000);
    end(&relay.process);
}

/* The relay's own limits: codes cannot be searched, a place is given up, a room ends. */
static void one_wrong_code(const char *service, NavalProblem problem)
{
    naval_link_services(service, NULL);
    CHECK(naval_link_join(NAVAL_WAY_ROOM, "000000", "B", now()), "cannot join");
    wait_for_problem(problem, 5000);
    naval_link_close();
}

static const char asking[] = "GET /room HTTP/1.1\r\nHost: x\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                             "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n\r\n";

/* A room asked for, a word to nobody (so that its place is kept), and gone: the letter of the relay's answer. */
static int room_left_behind(uint16_t port)
{
    static const uint8_t frames[] = {0x82, 0x83, 0, 0, 0, 0, 1, 'H', 2, 0x82, 0x84, 0, 0, 0, 0, 1, 'S', 1, 0};
    struct sockaddr_in there = {.sin_family = AF_INET, .sin_port = htons(port)};
    int s = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
    uint8_t got[1024], *end_of_head = NULL;
    size_t used = 0;
    ssize_t n;

    there.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    CHECK(connect(s, (struct sockaddr *)&there, sizeof there) == 0, "no relay");
    send(s, asking, sizeof asking - 1, MSG_NOSIGNAL);
    send(s, frames, sizeof frames, MSG_NOSIGNAL);
    /* the answer (2 + 42 bytes, or 2 + 3), or the end */
    while (used < sizeof got && (n = recv(s, got + used, sizeof got - used, 0)) > 0) {
        used += (size_t)n;
        end_of_head = memmem(got, used, "\r\n\r\n", 4);
        if (end_of_head && used >= (size_t)(end_of_head - got) + 4 + 2 && got + used >= end_of_head + 4 + 2 + end_of_head[4 + 1]) break;
    }
    close(s);
    return end_of_head && used >= (size_t)(end_of_head - got) + 4 + 4 ? end_of_head[4 + 3] : 0;
}

static void case_room_limits(void)
{
    Relay relay = {.port = 0, .more = {"--grace", "1"}}, brief = {.port = 0, .more = {"--life", "2"}};
    Plan plan = {.way = NAVAL_WAY_ROOM, .never = 1}, nobody = {.way = NAVAL_WAY_ROOM, .problem = NAVAL_PROBLEM_NO_ROOM};
    Process host, other;
    char code[64];
    int i;

    relay_start(&relay);
    plan.relay = nobody.relay = relay.service;
    host = start("host", host_play, &plan);
    expect(&host, "code ", code, sizeof code, 15000);
    usleep(100000); /* its first ping: a captain who never said anything has no place to come back to */
    end(&host);
    usleep(1500000);
    other = start("after the grace", guest_play, &nobody);
    tell(other.out, "%s", code);
    finish(&other, 10000);
    if (strcmp(code, "000000") == 0) return; /* one in 46,656 */
    for (i = 0; i < 9; i++) one_wrong_code(relay.service, NAVAL_PROBLEM_NO_ROOM);
    one_wrong_code(relay.service, NAVAL_PROBLEM_NO_SERVICE);
    for (i = 0; i < 40 && room_left_behind(relay.port) == 'R'; i++) {}
    CHECK(i == 32, "%d rooms left behind by one address", i);
    usleep(1500000);
    CHECK(room_left_behind(relay.port) == 'R', "the rooms left behind are still there after the grace");
    end(&relay.process);

    relay_start(&brief);
    naval_link_services(brief.service, NULL);
    CHECK(naval_link_host(NAVAL_WAY_ROOM, "A", now()), "cannot host");
    wait_for(NAVAL_LINK_WAITING, 5000);
    wait_for_problem(NAVAL_PROBLEM_NO_ROOM, 5000);
    naval_link_close();
    end(&brief.process);
}

/* -- direct ----------------------------------------------------------------------------------------------- */

static void direct(Plan plan)
{
    Relay relay = {.port = 0};
    relay_start(&relay);
    plan.way = NAVAL_WAY_DIRECT;
    plan.stun = relay.stun;
    pair(&plan);
    end(&relay.process);
}

static void case_direct(void) { direct((Plan){.count = 2000, .near = near_free()}); }

static void case_direct_weather(void)
{
    direct((Plan){.count = 2000, .loss = 20, .doubled = 10, .delay = 40, .near = near_free()});
}

/* The host's router refuses the guest's packets until the host has sent to the guest: the codes cross. */
static void case_direct_crossing(void)
{
    direct((Plan){.count = 200, .loss = 5, .door = 1, .crossing = 1, .percent = 25, .busy = 1, .near = near_free()});
}

/* Codes that are none; one that nobody answers. */
static void case_direct_codes(void)
{
    static const char letters[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
    Relay relay = {.port = 0};
    char code[16], other[32];
    unsigned i, k, taken = 0, at = 0;

    relay_start(&relay);
    naval_link_test_set(5, 0, 0, 0, 0, near_free());
    naval_link_services(relay.service, relay.stun);
    CHECK(naval_link_host(NAVAL_WAY_DIRECT, "A", now()), "cannot host");
    CHECK(naval_link_state() == NAVAL_LINK_OPENING && !naval_link_code()[0], "a code before the answer");
    wait_for(NAVAL_LINK_WAITING, 5000);
    snprintf(code, sizeof code, "%s", naval_link_code());
    CHECK(strlen(code) == NAVAL_DIRECT_CODE && strspn(code, letters) == NAVAL_DIRECT_CODE, "a code of %s", code);
    naval_link_close();
    for (i = 0; i < NAVAL_DIRECT_CODE; i++) {
        for (k = 0; k < 32; k++) {
            snprintf(other, sizeof other, "%s", code);
            if (other[i] == letters[k]) continue;
            other[i] = letters[k];
            if (naval_link_join(NAVAL_WAY_DIRECT, other, "B", now())) {
                taken++;
            } else {
                CHECK(naval_link_problem() == NAVAL_PROBLEM_BAD_CODE && naval_link_state() == NAVAL_LINK_FAILED, "why");
            }
        }
    }
    CHECK(taken <= 3, "%u of 372 mistyped codes were taken", taken);
    {
        static const char *const bad[] = {"", "0", "UUUUUUUUUUUU", "000000000000", "0123456789ABC", "????????????",
                                          NULL};
        for (i = 0; i < sizeof bad / sizeof bad[0]; i++) {
            CHECK(!naval_link_join(NAVAL_WAY_DIRECT, bad[i], "B", now()), "took %s", bad[i] ? bad[i] : "NULL");
            CHECK(!naval_link_join(NAVAL_WAY_ROOM, bad[i], "B", now()), "took %s", bad[i] ? bad[i] : "NULL");
        }
        CHECK(!naval_link_join(NAVAL_WAY_ROOM, "012346", "B", now()), "took a 6");
        CHECK(!naval_link_join(NAVAL_WAY_LOCAL, "012345", "B", now()), "joined near by a code");
    }
    /* small letters, a space, dashes, l and o for 1 and 0; nobody is there any more */
    for (i = 0; i < NAVAL_DIRECT_CODE; i++) {
        char c = code[i];
        if (i % 4 == 0 && i) other[at++] = i == 4 ? '-' : ' ';
        other[at++] = c == '1' ? (i % 2 ? 'l' : 'I') : c == '0' ? 'o' : c >= 'A' && i % 2 ? (char)(c - 'A' + 'a') : c;
    }
    other[at] = '\0';
    CHECK(naval_link_join(NAVAL_WAY_DIRECT, other, "B", now()), "%s for %s", other, code);
    while (!naval_link_wants_other_code() && naval_link_state() != NAVAL_LINK_FAILED) naval_link_poll(now()), rest();
    CHECK(naval_link_wants_other_code() && strlen(naval_link_code()) == NAVAL_DIRECT_CODE &&
          strcmp(naval_link_code(), code) != 0, "the guest's own code");
    wait_for_problem(NAVAL_PROBLEM_NOT_REACHED, 10000);
    end(&relay.process);
    /* no STUN server: a host has no code to give */
    CHECK(naval_link_host(NAVAL_WAY_DIRECT, "A", now()), "cannot host");
    wait_for_problem(NAVAL_PROBLEM_NO_SERVICE, 10000);
    naval_link_close();
}

/* A STUN server that gives everybody the same address and ports where nobody is, as when the public address of a home
 * does not lead back into it: the two find each other on the local network. */
static void stun_play(const void *argument)
{
    uint16_t port = *(const uint16_t *)argument;
    int s = bound(SOCK_DGRAM, &port), dead = 0;
    uint16_t nobody = 0;
    dead = bound(SOCK_DGRAM, &nobody); /* a port that is taken and never read */
    (void)dead;
    tell(to_parent, "ready");
    for (;;) {
        uint8_t packet[600];
        struct sockaddr_in from;
        socklen_t length = sizeof from;
        ssize_t n = recvfrom(s, packet, sizeof packet, 0, (struct sockaddr *)&from, &length);
        if (n < 20) continue;
        packet[0] = 1, packet[1] = 1, packet[2] = 0, packet[3] = 12;
        packet[20] = 0, packet[21] = 1, packet[22] = 0, packet[23] = 8; /* MAPPED-ADDRESS, in the clear */
        packet[24] = 0, packet[25] = 1;
        packet[26] = (uint8_t)(nobody >> 8), packet[27] = (uint8_t)(nobody ^ (ntohs(from.sin_port) & 7));
        packet[28] = 127, packet[29] = 0, packet[30] = 0, packet[31] = 1;
        sendto(s, packet, 32, 0, (struct sockaddr *)&from, length);
    }
}

static void case_direct_same_router(void)
{
    uint16_t port = free_port(SOCK_DGRAM);
    char stun[32];
    Process server = start("stun", stun_play, &port);
    Plan plan = {.way = NAVAL_WAY_DIRECT, .count = 200, .stun = stun, .near = near_free()};
    snprintf(stun, sizeof stun, "127.0.0.1:%u", port);
    expect(&server, "ready", NULL, 0, 5000);
    pair(&plan);
    end(&server);
}

/* One of the two stands still for a while, twice (a scene loading, the HOME Menu): away, back, nothing lost. Then it is
 * killed. */
static void case_direct_away(void)
{
    Relay relay = {.port = 0};
    Plan plan = {.way = NAVAL_WAY_DIRECT, .count = 600, .percent = 15, .chatter = 4, .near = near_free()};
    Plan alone = {.way = NAVAL_WAY_DIRECT, .percent = 5, .never = 1, .near = plan.near};
    Process host, guest;
    char code[64];
    int times;

    relay_start(&relay);
    plan.stun = alone.stun = relay.stun;
    host = start("host", host_play, &plan);
    expect(&host, "code ", code, sizeof code, 15000);
    guest = start("guest", guest_play, &plan);
    tell(guest.out, "%s", code);
    for (times = 0; times < 2; times++) {
        expect(&host, times ? "progress 400" : "progress 100", NULL, 0, 20000);
        kill(guest.pid, SIGSTOP);
        usleep(1500000);
        kill(guest.pid, SIGCONT);
    }
    finish(&host, 30000);
    finish(&guest, 10000);

    host = start("host", host_play, &alone);
    expect(&host, "code ", code, sizeof code, 15000);
    guest = start("guest", guest_play, &alone);
    tell(guest.out, "%s", code);
    expect(&guest, "linked", NULL, 0, 10000);
    expect(&host, "linked", NULL, 0, 10000);
    end(&host);
    finish(&guest, 30000);
    end(&relay.process);
}

/* -- local ------------------------------------------------------------------------------------------------ */

static void case_local(void)
{
    Plan plan = {.way = NAVAL_WAY_LOCAL, .count = 1000, .loss = 10, .delay = 20, .name = "Captain A",
                 .near = near_free()};
    Plan other = {.way = NAVAL_WAY_LOCAL, .count = 1000, .name = "Captain B, a long name indeed", .near = plan.near};
    Plan searching = other;
    Process host = start("host", host_play, &plan), second = start("host", host_play, &other), guest, late;

    searching.name = "Captain B, a long name "; /* what fits in a NavalNear */
    expect(&host, "code ", NULL, 0, 10000);
    expect(&second, "code ", NULL, 0, 10000);
    late = start("guest", guest_play, &searching);
    guest = start("guest", guest_play, &plan);
    finish(&host, 45000);
    finish(&guest, 10000);
    finish(&second, 45000);
    finish(&late, 10000);
}

/* Two guests for one host: one comes in, the other is told so. */
static void race_play(const void *argument)
{
    const Plan *plan = argument;
    NavalNear near[NAVAL_NEAR_MOST];
    char text[8];

    set(plan);
    CHECK(naval_link_search(now()), "cannot search");
    while (naval_link_near(near) == 0) naval_link_poll(now()), rest();
    tell(to_parent, "found");
    while (!hear(from_parent, text, sizeof text, 0)) naval_link_poll(now()), rest();
    CHECK(naval_link_join_near(near[0].id, "B", now()), "cannot join");
    while (naval_link_state() == NAVAL_LINK_WAITING) naval_link_poll(now()), rest();
    if (naval_link_state() == NAVAL_LINK_LINKED) {
        tell(to_parent, "in");
        left_alone();
    } else {
        CHECK(naval_link_problem() == NAVAL_PROBLEM_FULL, "not told that it is full");
        tell(to_parent, "full");
    }
    naval_link_close();
}

static void case_local_race(void)
{
    Plan plan = {.way = NAVAL_WAY_LOCAL, .percent = 5, .never = 1, .name = "A", .near = near_free()};
    Process host = start("host", host_play, &plan), one, two;
    char first[16] = "", second[16] = "";

    expect(&host, "code ", NULL, 0, 10000);
    one = start("one", race_play, &plan), two = start("two", race_play, &plan);
    expect(&one, "found", NULL, 0, 10000);
    expect(&two, "found", NULL, 0, 10000);
    tell(one.out, "go"), tell(two.out, "go");
    CHECK(hear(one.in, first, sizeof first, 10000) && hear(two.in, second, sizeof second, 10000), "no answer");
    CHECK((strcmp(first, "in") == 0 && strcmp(second, "full") == 0) ||
          (strcmp(first, "full") == 0 && strcmp(second, "in") == 0), "%s and %s", first, second);
    end(&host);
    finish(&one, 20000);
    finish(&two, 20000);
}

/* -- one process: opening and closing, the parsers --------------------------------------------------------- */

static int open_files(void)
{
    DIR *folder = opendir("/proc/self/fd");
    int count = 0;
    while (readdir(folder)) count++;
    closedir(folder);
    return count;
}

/* Every way opened, left at any moment and opened again: nothing stays open, the state is as new. */
static void case_again(void)
{
    Relay relay = {.port = 0};
    char room[32], name[48];
    int before, i;
    uint8_t byte = 0;

    relay_start(&relay);
    snprintf(room, sizeof room, "127.0.0.1:%u", relay.port);
    snprintf(name, sizeof name, "localhost:%u", relay.port);
    naval_link_test_set(100, 0, 0, 0, 0, near_free());
    before = open_files();
    for (i = 0; i < 60; i++) {
        naval_link_services(i % 2 ? name : room, relay.stun);
        switch (i % 5) {
        case 0: naval_link_host(NAVAL_WAY_ROOM, "A", now()); break;
        case 1: naval_link_join(NAVAL_WAY_ROOM, "123451", "A", now()); break;
        case 2: naval_link_host(NAVAL_WAY_DIRECT, "A", now()); break;
        case 3: naval_link_host(NAVAL_WAY_LOCAL, "A", now()); break;
        case 4: naval_link_search(now()); break;
        }
        CHECK(!naval_link_send(&byte, 1) && !naval_link_receive(&byte, 1), "a message without a link");
        linger((uint32_t)(i % 7) * 5);
        if (i % 3) naval_link_close(); /* else the next one closes it */
        CHECK(i % 3 == 0 || (naval_link_state() == NAVAL_LINK_CLOSED && !naval_link_problem() &&
                             !naval_link_code()[0] && !naval_link_is_host() && !naval_link_round_trip()),
              "something stayed");
    }
    naval_link_close();
    naval_link_close();
    linger(2500);
    CHECK(open_files() == before, "%d files open, %d before", open_files(), before);
    end(&relay.process);
}

static void case_known(void)
{
    static const char *const services[] = {"nonsense", ":1", "a:0", "a:65536", "a:1x", "http://", "a:", ""};
    uint8_t data[15];
    char accept[32];
    unsigned i;
    for (i = 0; i < sizeof data; i++) data[i] = (uint8_t)i;
    CHECK(naval_link_test_siphash(0x0706050403020100ull, 0x0f0e0d0c0b0a0908ull, data, 15) == 0xa129ca6149be45e5ull,
          "SipHash-2-4's own example");
    naval_link_test_accept("dGhlIHNhbXBsZSBub25jZQ==", accept);
    CHECK(strcmp(accept, "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=") == 0, "RFC 6455's own example: %s", accept);
    for (i = 0; i < sizeof services / sizeof services[0]; i++) naval_link_services(services[i], services[i]);
}

static uint64_t luck = 88172645463325252ull;
static uint32_t chance(uint32_t most)
{
    luck ^= luck << 13, luck ^= luck >> 7, luck ^= luck << 17;
    return (uint32_t)(luck >> 16) % most;
}

static uint8_t announced[56], hello[40];
static void tap(const uint8_t *packet, unsigned size)
{
    if (size == sizeof announced && packet[3] == 3) memcpy(announced, packet, size);
    if (size == sizeof hello && packet[3] == 1) memcpy(hello, packet, size);
}

static void head(uint8_t *packet, unsigned kind)
{
    memset(packet, 0, 1101);
    memcpy(packet, "NV\1", 3);
    packet[3] = (uint8_t)kind;
}

static unsigned spoil(uint8_t *packet, unsigned size, unsigned most)
{
    unsigned i, times = chance(4);
    for (i = 0; i < times && size; i++) {
        unsigned at = chance(size);
        switch (chance(4)) {
        case 0: packet[at] = (uint8_t)chance(256); break;
        case 1: packet[at] ^= (uint8_t)(1u << chance(8)); break;
        case 2: packet[at] = chance(2) ? 0xFF : 0; break;
        case 3: size = chance(3) ? at : chance(most + 1); break;
        }
    }
    return size;
}

/* A link at one end only, whose other end is played here with packets put in directly. */
static void fuzz_hello(int as_host)
{
    uint8_t packet[1101];
    head(packet, 1);
    memset(packet + 12, 0x5A, 8);
    memcpy(packet + 20, announced + 12, 8);
    memcpy(packet + 28, announced + 12, 8);
    packet[36] = !as_host, packet[37] = NAVAL_WAY_LOCAL;
    naval_link_test_packet(packet, 40, 1);
}

static void put(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value, p[1] = (uint8_t)(value >> 8), p[2] = (uint8_t)(value >> 16), p[3] = (uint8_t)(value >> 24);
}

static void case_fuzz_packets(void)
{
    uint8_t packet[1101], message[NAVAL_MESSAGE_MOST];
    uint32_t begin = now(), round, links = 0, fine = 0, foreign = 0, got = 0, numbers = 0, time = 5;
    unsigned size, i;

    naval_link_test_tap = tap;
    naval_link_test_set(100, 0, 0, 0, 0, near_free());
    for (round = 0; now() - begin < 9000; round++) {
        if (naval_link_state() != NAVAL_LINK_LINKED) {
            CHECK(naval_link_host(NAVAL_WAY_LOCAL, "A", time), "cannot host");
            naval_link_poll(time);
            fuzz_hello(0);
            CHECK(naval_link_state() == NAVAL_LINK_LINKED, "the hello was not taken");
            numbers = 0, links++;
        }
        size = chance(1101) + 1;
        if (chance(10) == 0) { /* anything at all */
            for (i = 0; i < size; i++) packet[i] = (uint8_t)chance(256);
            if (chance(2)) memcpy(packet, "NV\1", 3);
        } else {
            unsigned kind = chance(20) == 0 ? 1 + chance(8) : chance(3) ? 5 : 4;
            head(packet, kind);
            put(packet + 12, chance(4) ? chance(20) : chance(0x7FFFFFFF) * 2);
            put(packet + 16, chance(65536) | chance(20) << 16);
            put(packet + 20, time - chance(50));
            put(packet + 24, time - chance(50));
            put(packet + 28, chance(100));
            put(packet + 32, chance(4) ? numbers + chance(20) - 2 : chance(0x7FFFFFFF) * 2);
            size = kind == 5 ? 36 + 1 + chance(1000) : kind == 1 ? 40 : kind == 2 ? 20 : kind == 3 ? 56 : 32;
            size = spoil(packet, size, 1100);
        }
        if (chance(3) == 0) { /* without the right check: nothing may come of it */
            NavalLinkState state = naval_link_state();
            for (i = 0; i < 8 && packet[3] >= 4; i++) packet[4 + i] = (uint8_t)chance(256);
            if (packet[3] >= 4) {
                foreign++;
                naval_link_test_packet(packet, size, 0);
                CHECK(naval_link_state() == state && !naval_link_receive(message, sizeof message),
                      "a stranger's packet was taken");
            }
            continue;
        }
        naval_link_test_packet(packet, size, 1);
        while ((size = naval_link_receive(message, sizeof message))) {
            CHECK(size <= NAVAL_MESSAGE_MOST, "a message of %u bytes", size);
            got++, numbers++;
        }
        if (chance(3) == 0) naval_link_send(message, 1 + chance(1000));
        if (chance(3) == 0) naval_link_poll(time += chance(40));
        if (naval_link_state() == NAVAL_LINK_LINKED) fine++;
    }
    printf("  %u packets, %u links, %u messages came out, %u from strangers\n", round, links, got, foreign);
    CHECK(got > 1000 && links > 10 && foreign > 1000 && fine > 1000, "the fuzzing reached too little");
    naval_link_close();

    /* a searching guest, then one that knocks */
    for (begin = now(), round = links = 0; now() - begin < 4000; round++) {
        NavalNear near[NAVAL_NEAR_MOST];
        int count;
        if (naval_link_state() != NAVAL_LINK_WAITING) CHECK(naval_link_search(time), "cannot search");
        head(packet, 3);
        put(packet + 12, 1 + chance(12)), put(packet + 20, chance(8) ? packet[12] : chance(12));
        packet[28] = NAVAL_WAY_LOCAL;
        for (i = 0; i < 24; i++) packet[32 + i] = (uint8_t)chance(256);
        naval_link_test_packet(packet, spoil(packet, 56, 1100), 1);
        count = naval_link_near(near);
        CHECK(count <= NAVAL_NEAR_MOST, "%d rooms near", count);
        for (i = 0; i < (unsigned)count; i++) {
            CHECK(memchr(near[i].name, 0, sizeof near[i].name), "a name without an end");
        }
        naval_link_poll(time += chance(100));
        if (count && chance(30) == 0 && naval_link_join_near(near[chance((uint32_t)count)].id, "B", time)) {
            unsigned tries, linked = 0;
            naval_link_poll(time += 200); /* it knocks, and the tap hears its id */
            for (tries = 0; tries < 50 && naval_link_state() != NAVAL_LINK_FAILED; tries++) {
                unsigned kind = chance(3) ? 1 : 1 + chance(6);
                head(packet, kind);
                memset(packet + 12, 0x5A, 8);
                if (kind == 2) memcpy(packet + 12, hello + 12, 8);
                if (kind >= 4) put(packet + 12, 0), put(packet + 16, 16 << 16), put(packet + 32, 0);
                if (kind == 1) memcpy(packet + 20, hello + 12, 8), memcpy(packet + 28, hello + 28, 8);
                packet[37] = NAVAL_WAY_LOCAL;
                size = kind == 1 ? 40 : kind == 2 ? 20 : kind == 3 ? 56 : kind == 5 ? 100 : 32;
                naval_link_test_packet(packet, chance(3) ? size : spoil(packet, size, 1100), 1);
                naval_link_poll(time += chance(100));
                linked |= naval_link_state() == NAVAL_LINK_LINKED;
            }
            links += linked;
            naval_link_close();
        }
    }
    printf("  %u announcements and hellos, linked %u times\n", round, links);
    CHECK(links > 100, "the fuzzing reached too little");
}

static unsigned frame(uint8_t *out, unsigned kind, const uint8_t *data, unsigned size)
{
    unsigned at = 2;
    out[0] = (uint8_t)kind;
    if (size < 126) {
        out[1] = (uint8_t)size;
    } else {
        out[1] = 126, out[2] = (uint8_t)(size >> 8), out[3] = (uint8_t)size;
        at = 4;
    }
    memcpy(out + at, data, size);
    return at + size;
}

static void case_fuzz_streams(void)
{
    static const char answer[] = "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                                 "Sec-WebSocket-Accept: s3pPLMBiTxaQ9kYGzzhZRbK+xOo=\r\n\r\n";
    uint8_t bytes[6000], data[1200];
    uint32_t begin = now(), round, rooms = 0, codes = 0, time = 5, shaken = 0;
    unsigned size, i, k;

    /* the relay's bytes; its connection leads to a port where nobody is, and is never tried */
    naval_link_services("127.0.0.1:1", "127.0.0.1:1");
    for (round = 0; now() - begin < 7000; round++) {
        if (naval_link_state() == NAVAL_LINK_CLOSED || naval_link_state() == NAVAL_LINK_FAILED || chance(200) == 0) {
            if (round % 2) {
                CHECK(naval_link_host(NAVAL_WAY_ROOM, "A", time), "cannot host");
            } else {
                CHECK(naval_link_join(NAVAL_WAY_ROOM, "123451", "A", time), "cannot join");
            }
            memcpy(bytes, answer, sizeof answer);
            size = sizeof answer - 1;
            if (chance(2)) size = spoil(bytes, size, 5000);
            naval_link_test_relay(bytes, size, 1);
            if (naval_link_state() == NAVAL_LINK_OPENING) shaken++;
        }
        for (i = size = 0; i < 1 + chance(3); i++) {
            unsigned n = 2 + chance(4), slot = chance(5), room = chance(3) == 0;
            memset(data, 0, sizeof data);
            data[0] = 1, data[1] = (uint8_t)"Rhagfn"[room ? 0 : chance(6)], data[2] = (uint8_t)slot;
            if (data[1] == 'R') {
                n = 42, data[2] = (uint8_t)(round % 2 ? 0 : 1);
                memcpy(data + 3, "123451", 6);
                data[41] = 3;
            }
            if (data[1] == 'n' && chance(20)) data[1] = 'h';
            if (data[1] == 'f') {
                n = 3 + chance(1100);
                for (k = 3; k < n; k++) data[k] = (uint8_t)chance(256);
                memcpy(data + 3, "NV\1\1", 4);
            }
            n = spoil(data, n, 1200);
            size += frame(bytes + size, chance(10) ? 0x82 : chance(16) << 4 | chance(16), data, n);
        }
        if (chance(4) == 0) size = spoil(bytes, size, sizeof bytes);
        for (i = 0; i < size; i += k) { /* in pieces, as TCP gives them */
            k = 1 + chance(size - i);
            naval_link_test_relay(bytes + i, k, 0);
        }
        if (naval_link_state() == NAVAL_LINK_WAITING) rooms++;
        if (naval_link_state() == NAVAL_LINK_FAILED || chance(50) == 0) naval_link_close();
        time += chance(10);
    }
    printf("  %u reads from the relay, %u handshakes taken, %u in a room\n", round, shaken, rooms);
    CHECK(rooms > 1000 && shaken > 100, "the fuzzing reached too little");
    naval_link_close();

    {   /* a relay of another version */
        static const uint8_t other[] = {0x82, 3, 2, 'n', 3}, same[] = {0x82, 3, 1, 'n', 3};
        CHECK(naval_link_host(NAVAL_WAY_ROOM, "A", time), "cannot host");
        naval_link_test_relay((const uint8_t *)answer, sizeof answer - 1, 1);
        naval_link_test_relay(other, sizeof other, 0);
        CHECK(naval_link_problem() == NAVAL_PROBLEM_VERSION, "another version");
        CHECK(naval_link_host(NAVAL_WAY_ROOM, "A", time), "cannot host");
        naval_link_test_relay((const uint8_t *)answer, sizeof answer - 1, 1);
        naval_link_test_relay(same, sizeof same, 0);
        CHECK(naval_link_problem() == NAVAL_PROBLEM_VERSION, "refused for the version");
        naval_link_close();
    }

    for (begin = now(), round = 0; now() - begin < 3000; round++) { /* STUN's answers */
        if (naval_link_state() == NAVAL_LINK_CLOSED || naval_link_state() == NAVAL_LINK_FAILED)
            CHECK(naval_link_host(NAVAL_WAY_DIRECT, "A", time), "cannot host");
        memset(bytes, 0, 64);
        bytes[0] = bytes[1] = 1, bytes[4] = 0x21, bytes[5] = 0x12, bytes[6] = 0xA4, bytes[7] = 0x42;
        for (size = 20, i = 0; i < 1 + chance(3); i++) {
            static const uint16_t types[] = {0x0020, 0x0001, 0x8020, 0x8022};
            unsigned type = types[chance(4)], length = chance(4) ? 8 : chance(24);
            bytes[size] = (uint8_t)(type >> 8), bytes[size + 1] = (uint8_t)type, bytes[size + 2] = 0;
            bytes[size + 3] = (uint8_t)length;
            for (k = 0; k < length; k++) bytes[size + 4 + k] = (uint8_t)chance(256);
            bytes[size + 5] = 1;
            size += 4 + ((length + 3) & ~3u);
        }
        bytes[2] = 0, bytes[3] = (uint8_t)(size - 20);
        size = spoil(bytes, size, 200);
        naval_link_test_stun(bytes, size, chance(20) != 0);
        if (naval_link_code()[0]) {
            codes++;
            CHECK(strlen(naval_link_code()) == NAVAL_DIRECT_CODE, "a code of %s", naval_link_code());
            if (chance(3) == 0) naval_link_close();
        }
    }
    printf("  %u STUN answers, %u gave a code\n", round, codes);
    CHECK(codes > 1000, "the fuzzing reached too little");
    naval_link_close();
}

static void fuzz_relay_log(Relay *relay, int wait)
{
    char text[256];
    while (hear(relay->process.in, text, sizeof text, wait)) {
        CHECK(strstr(text, "room ") && !strstr(text, "Error"), "the relay said: %s", text);
    }
}

/* Nonsense sent to the relay, by hundreds of connections; after it a match goes through it as before. */
static void case_fuzz_relay(void)
{
    Relay relay = {.port = 0};
    Plan plan = {.way = NAVAL_WAY_ROOM, .count = 100};
    struct sockaddr_in there = {.sin_family = AF_INET}, stun = {.sin_family = AF_INET};
    int round, s = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    unsigned i, k, size;
    uint8_t bytes[4000], data[1200];

    relay_start(&relay);
    there.sin_addr.s_addr = stun.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    there.sin_port = htons(relay.port), stun.sin_port = htons(relay.stun_port);
    for (round = 0; round < 1500; round++) {
        int c = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
        struct timeval wait = {0, 20000};
        struct sockaddr_in here = {.sin_family = AF_INET};
        /* from many addresses, else the relay would soon refuse to look at any code, the match's own too */
        here.sin_addr.s_addr = htonl(0x7F000100u + (uint32_t)(round / 8));
        CHECK(bind(c, (struct sockaddr *)&here, sizeof here) == 0, "no other address: %s", strerror(errno));
        CHECK(connect(c, (struct sockaddr *)&there, sizeof there) == 0, "the relay is gone: %s", strerror(errno));
        setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof wait);
        memcpy(bytes, asking, sizeof asking);
        size = sizeof asking - 1;
        if (chance(3) == 0) size = spoil(bytes, size, 3000);
        send(c, bytes, size, MSG_NOSIGNAL);
        for (i = 0; i < chance(6); i++) {
            unsigned n = chance(60), at, start_at;
            uint8_t mask[4] = {1, 2, 3, 4};
            if (chance(8) == 0) n = chance(1200);
            for (k = 0; k < n; k++) data[k] = (uint8_t)chance(256);
            data[0] = 1, data[1] = (uint8_t)"HJBSL"[i ? 3 + chance(2) : chance(3)], data[2] = (uint8_t)(2 + chance(3));
            if (data[1] == 'H') n = 3;
            if (data[1] == 'J') n = 8;
            if (data[1] == 'B') n = 42, data[2] = (uint8_t)chance(4), data[3] = 2, memcpy(data + 4, "123451", 6);
            size = frame(bytes, 0x82, data, n);
            start_at = size - n;
            memmove(bytes + start_at + 4, bytes + start_at, n);
            memcpy(bytes + start_at, mask, 4);
            bytes[1] |= 0x80;
            for (at = 0; at < n; at++) bytes[start_at + 4 + at] ^= mask[at & 3];
            size += 4;
            if (chance(3) == 0) size = spoil(bytes, size, 3000);
            send(c, bytes, size, MSG_NOSIGNAL);
        }
        if (chance(4) == 0) recv(c, bytes, sizeof bytes, 0);
        close(c);
        fuzz_relay_log(&relay, 0); /* also so that its pipe does not fill up */
        size = spoil(bytes, 20 + chance(20), 700);
        if (chance(2)) memcpy(bytes, "\0\1\0\0\x21\x12\xA4\x42", 8);
        sendto(s, bytes, size, 0, (struct sockaddr *)&stun, sizeof stun);
    }
    close(s);
    plan.relay = relay.service;
    pair(&plan);
    fuzz_relay_log(&relay, 200);
    end(&relay.process);
}

/* -- which ------------------------------------------------------------------------------------------------ */

static const struct {
    const char *name;
    void (*run)(void);
} cases[] = {
    {"known", case_known},
    {"room", case_room},
    {"room-doors", case_room_doors},
    {"room-cut", case_room_cut},
    {"room-restart", case_room_restart},
    {"room-lost", case_room_lost},
    {"room-limits", case_room_limits},
    {"direct", case_direct},
    {"direct-weather", case_direct_weather},
    {"direct-crossing", case_direct_crossing},
    {"direct-codes", case_direct_codes},
    {"direct-same-router", case_direct_same_router},
    {"direct-away", case_direct_away},
    {"local", case_local},
    {"local-race", case_local_race},
    {"again", case_again},
    {"fuzz-packets", case_fuzz_packets},
    {"fuzz-streams", case_fuzz_streams},
    {"fuzz-relay", case_fuzz_relay},
};

int main(int count, char **words)
{
    unsigned i;
    signal(SIGPIPE, SIG_IGN);
    if (count > 2) relay_path = words[2];
    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        if (count < 2) {
            printf("%s\n", cases[i].name);
        } else if (strcmp(words[1], cases[i].name) == 0) {
            cases[i].run();
            return 0;
        }
    }
    return count < 2 ? 0 : 2;
}
