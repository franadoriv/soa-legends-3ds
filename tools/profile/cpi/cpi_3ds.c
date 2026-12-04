/* Times the kernels of kernels.o on a 3DS. For each case of plan.h (made by count.py under QEMU) it runs
 * the kernel's setup and then the same number of iterations QEMU counted, with the CPU at its normal
 * clock and, on a New 3DS, at its fast one with the L2 cache; the system tick around the run gives the
 * cycles, and the cycles over the counted instructions the cycles per instruction.
 *
 * The results show on the bottom screen and are served as text on TCP port 5000 (fetch.py reads them):
 * the PC connects to the console, so nothing on the PC has to accept a connection. START quits. */
#include <3ds.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <malloc.h>
#include <stdarg.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "cpi.h"

typedef struct {
    const char *kernel;
    uint32_t size, iterations;
    unsigned long long instructions;
    uint32_t checksum;
} Case;

static const Case plan[] = {
#include "plan.h"
};

#define PORT 5000
#define SOC_SIZE 0x100000
#define NORMAL_HZ 268111856.0 /* SYSCLOCK_ARM11: the CPU's normal clock and the rate of the system tick */

static char report[16384];
static size_t used;

static void say(const char *format, ...) __attribute__((format(printf, 1, 2)));
static void say(const char *format, ...) {
    va_list list;
    va_start(list, format);
    if (used < sizeof report)
        used += vsnprintf(report + used, sizeof report - used, format, list);
    va_end(list);
    va_start(list, format);
    vprintf(format, list);
    va_end(list);
}

static const ProbeKernel *find(const char *name) {
    int i;
    for (i = 0; i < probe_kernel_count; i++)
        if (strcmp(probe_kernels[i].name, name) == 0)
            return &probe_kernels[i];
    return NULL;
}

static uint32_t fpscr(void) {
    uint32_t value;
    __asm__ volatile("vmrs %0, fpscr" : "=r"(value));
    return value;
}

/* The ticks of the faster of two runs of a case, each after its own setup. */
static uint64_t time_case(const ProbeKernel *k, const Case *c, void *data, uint32_t *checksum) {
    uint64_t best = ~0ull;
    int attempt;
    for (attempt = 0; attempt < 2; attempt++) {
        uint64_t start, ticks;
        memset(data, 0, c->size);
        k->setup(data, c->size);
        start = svcGetSystemTick();
        *checksum = k->run(data, c->size, c->iterations);
        ticks = svcGetSystemTick() - start;
        if (ticks < best)
            best = ticks;
    }
    return best;
}

static void measure(int fast, double clock_hz) {
    size_t i;
    void *data = memalign(64, 4 << 20);
    if (!data) {
        say("# no memory for the data\n");
        return;
    }
    for (i = 0; i < sizeof plan / sizeof plan[0]; i++) {
        const Case *c = &plan[i];
        const ProbeKernel *k = find(c->kernel);
        uint32_t checksum = 0;
        uint64_t ticks;
        double cycles;
        if (!k)
            continue;
        ticks = time_case(k, c, data, &checksum);
        cycles = (double)ticks * (clock_hz / NORMAL_HZ);
        say("%s\t%lu\t%lu\t%llu\t%s\t%llu\t%.3f\t%s\n", c->kernel, (unsigned long)c->size,
            (unsigned long)c->iterations, c->instructions, fast ? "fast" : "normal",
            (unsigned long long)ticks, cycles / (double)c->instructions,
            checksum == c->checksum ? "same" : "DIFFERENT");
        gfxFlushBuffers();
        gfxSwapBuffers();
    }
    free(data);
}

static void serve(void) {
    static u32 *buffer;
    struct sockaddr_in address;
    int server, client;
    buffer = memalign(0x1000, SOC_SIZE);
    if (!buffer || socInit(buffer, SOC_SIZE) != 0) {
        printf("no network: read the results on this screen\n");
        return;
    }
    server = socket(AF_INET, SOCK_STREAM, 0);
    memset(&address, 0, sizeof address);
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = gethostid();
    if (server < 0 || bind(server, (struct sockaddr *)&address, sizeof address) != 0 || listen(server, 2) != 0) {
        printf("cannot listen on port %d\n", PORT);
        socExit();
        return;
    }
    fcntl(server, F_SETFL, fcntl(server, F_GETFL, 0) | O_NONBLOCK);
    printf("results on %s:%d; START quits\n", inet_ntoa(address.sin_addr), PORT);
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START)
            break;
        client = accept(server, NULL, NULL);
        if (client >= 0) {
            size_t sent = 0;
            fcntl(client, F_SETFL, fcntl(client, F_GETFL, 0) & ~O_NONBLOCK);
            while (sent < used) {
                ssize_t n = send(client, report + sent, used - sent, 0);
                if (n <= 0)
                    break;
                sent += (size_t)n;
            }
            close(client);
            printf("results sent\n");
        }
        gspWaitForVBlank();
    }
    close(server);
    socExit();
}

int main(void) {
    bool new3ds = false;
    gfxInitDefault();
    consoleInit(GFX_BOTTOM, NULL);
    APT_CheckNew3DS(&new3ds);
    say("# cpi_3ds: %s, FPSCR %08lx, %d cases\n", new3ds ? "New 3DS" : "3DS", (unsigned long)fpscr(),
        (int)(sizeof plan / sizeof plan[0]));
    say("# kernel\tbytes\titerations\tinstructions\tclock\tticks\tcycles_per_instruction\tchecksum\n");
    osSetSpeedupEnable(false);
    svcSleepThread(100000000);
    measure(0, NORMAL_HZ);
    if (new3ds) {
        osSetSpeedupEnable(true);
        svcSleepThread(100000000);
        measure(1, 3 * NORMAL_HZ);
        osSetSpeedupEnable(false);
    }
    say("# done\n");
    serve();
    gfxExit();
    return 0;
}
