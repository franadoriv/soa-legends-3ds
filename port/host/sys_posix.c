/* What differs between systems, for Linux (and WSL): the fixed memory mapping, fault reports and the
 * search of a disc file. Host code. The Windows counterpart is sys_windows.c. */
#ifndef _WIN32
#define _GNU_SOURCE
#include <dirent.h>
#include <execinfo.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>

#include "port_host.h"

static void *thread_main(void *run)
{
    ((void (*)(void))run)();
    return NULL;
}

int port_sys_thread(void (*run)(void))
{
    pthread_t thread;
    return pthread_create(&thread, NULL, thread_main, (void *)run) == 0;
}

void port_sys_pause(void)
{
    sched_yield();
}

/* The sound processor's work stays on the game's thread here. */
int port_sys_sound_thread(void (*run)(void))
{
    (void)run;
    return 0;
}
void port_sys_sound_sleep(void) {}
void port_sys_sound_wake(void) {}
void port_sys_sound_mixed(void) {}
void port_sys_sound_mixed_wait(uint64_t ns) { (void)ns; }

/* The disc's reads are made in the call here (dvd.c). */
int port_sys_io_thread(void (*run)(void))
{
    (void)run;
    return 0;
}

int port_sys_reader(void (*run)(void))
{
    (void)run;
    return 0;
}
void port_time_guest_push(int kind) { (void)kind; }
void port_time_guest_pop(void) {}
void port_sys_io_sleep(void) {}
void port_sys_io_wake(void) {}

double port_sys_seconds(void)
{
    struct timespec now;

    clock_gettime(CLOCK_MONOTONIC, &now);
    return (double)now.tv_sec + (double)now.tv_nsec / 1.0e9;
}

void port_sys_backtrace(void)
{
    void *frames[48];
    int count = backtrace(frames, 48);
    backtrace_symbols_fd(frames, count, STDERR_FILENO);
}

static void on_fault(int number, siginfo_t *info, void *context)
{
    ucontext_t *uc = context;
    fprintf(stderr, "[port] FATAL: signal %d (%s) at address %p, pc %p, frame %u\n", number,
            strsignal(number), info->si_addr, (void *)uc->uc_mcontext.gregs[REG_EIP], port_frame);
    port_sys_backtrace();
    _exit(3);
}

void port_sys_catch_faults(void)
{
    struct sigaction action;
    memset(&action, 0, sizeof action);
    action.sa_sigaction = on_fault;
    action.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &action, NULL);
    sigaction(SIGBUS, &action, NULL);
    sigaction(SIGFPE, &action, NULL);
    sigaction(SIGILL, &action, NULL);
}

static void map_fixed(uint32_t address, uint32_t size, int fd, const char *what)
{
    int flags = MAP_FIXED_NOREPLACE | (fd >= 0 ? MAP_SHARED : MAP_PRIVATE | MAP_ANONYMOUS);
    void *result = mmap((void *)address, size, PROT_READ | PROT_WRITE, flags, fd, 0);
    if (result != (void *)address) port_fatal("cannot map %s at %08X", what, address);
}

void port_sys_map_memory(void)
{
    int fd = memfd_create("soal-ram", 0);
    if (fd < 0 || ftruncate(fd, GUEST_RAM_SIZE) != 0) port_fatal("cannot create the RAM image");
    map_fixed(GUEST_RAM_BASE, GUEST_RAM_SIZE, fd, "RAM");
#ifndef PORT_LOW_MEMORY /* there the mirror is the RAM itself */
    map_fixed(GUEST_UNCACHED_BASE, GUEST_RAM_SIZE, fd, "the uncached RAM mirror");
#endif
    map_fixed(GUEST_HW_BASE, GUEST_HW_SIZE, -1, "the hardware register area");
    close(fd);
}

void port_sys_make_folder_for(const char *path)
{
    char folder[1024];
    size_t i;

    for (i = 0; path[i] && i + 1 < sizeof folder; i++) {
        if (path[i] == '/' && i > 0) {
            memcpy(folder, path, i);
            folder[i] = '\0';
            mkdir(folder, 0777); /* fails when it exists, which is fine */
        }
    }
}

/* The PC's language is not the game's business: the American text unless SOAL_LANG asks (lang.c). */
int port_sys_language(void)
{
    return -1;
}

/* Names on the disc compare without case; the file system here does not, so each directory on the
 * way is searched. */
int port_sys_find_file(const char *root, const char *path, char *host, size_t size, uint32_t *bytes, int *directory)
{
    char rest[256], *token, *save = NULL;
    struct stat info;

    snprintf(host, size, "%s", root);
    snprintf(rest, sizeof rest, "%s", path);
    for (token = strtok_r(rest, "/", &save); token; token = strtok_r(NULL, "/", &save)) {
        DIR *folder = opendir(host);
        struct dirent *item;
        int found = 0;
        if (!folder) return 0;
        while ((item = readdir(folder)) != NULL) {
            if (strcasecmp(item->d_name, token) == 0) {
                strncat(host, "/", size - strlen(host) - 1);
                strncat(host, item->d_name, size - strlen(host) - 1);
                found = 1;
                break;
            }
        }
        closedir(folder);
        if (!found) return 0;
    }
    if (stat(host, &info) != 0) return 0;
    *bytes = (uint32_t)info.st_size;
    *directory = S_ISDIR(info.st_mode);
    return 1;
}
#endif

