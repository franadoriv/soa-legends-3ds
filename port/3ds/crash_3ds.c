/* Crash reports to a server that takes Sentry's events (Sentry itself, or a self-hosted one such as Rustrak), off
 * unless SOAL_CRASH_DSN names one: "http://KEY@HOST[:PORT]/PROJECT" or "https://...". Plain HTTP goes through the
 * sockets; HTTPS through the system's HTTP service (httpc), with the certificate not checked: the console's list of
 * roots is old, and a report holds nothing secret.
 *
 * At the start after a run that ended in a fatal error, the log of that run (sdmc:/3ds/soal/log-before.txt, kept by
 * sys_3ds.c at each start) has a "[port] FATAL:" line. Its error goes to the server as one event: the exception with
 * its pc, lr and the return addresses that follow it in the log, named from romfs:/symbols.txt (tools/3ds/symbols.py)
 * so that the server needs no ELF; the retrace and the game's frame; the log's last lines before the error as
 * breadcrumbs; and the log's last 64 KB as an attachment. A thread of its own makes and sends it, so the start does
 * not wait; it tries for about half a minute (the console's Wi-Fi may come up after the program starts), then gives
 * up and says so in the log. Only the run just before is reported: the next start keeps a newer log. */
#include <3ds.h>

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#include "port_host.h"

#define LOG_BEFORE "sdmc:/3ds/soal/log-before.txt"
#define SYMBOLS "romfs:/symbols.txt"
#define TAIL_BYTES (512 * 1024)   /* the part of the log read: the error is at its end */
#define ATTACHED_BYTES (64 * 1024) /* the log's end sent with the event */
#define CRUMBS 40                  /* log lines before the error, as breadcrumbs */
#define MAX_FRAMES 32

int port_3ds_sockets(void); /* sys_3ds.c */

static char dsn_key[64], dsn_host[128], dsn_project[32];
static int dsn_port, dsn_tls;

/* -- text that grows ----------------------------------------------------------------------------------------- */

typedef struct {
    char *bytes;
    size_t used, size;
} Text;

static void grow(Text *text, size_t more)
{
    if (text->used + more + 1 <= text->size) return;
    text->size = (text->used + more + 1) * 2;
    text->bytes = realloc(text->bytes, text->size);
    if (!text->bytes) port_fatal("crash report: no memory");
}

static void put(Text *text, const char *bytes, size_t length)
{
    grow(text, length);
    memcpy(text->bytes + text->used, bytes, length);
    text->used += length;
    text->bytes[text->used] = '\0';
}

static void puts_(Text *text, const char *bytes)
{
    put(text, bytes, strlen(bytes));
}

static void putf(Text *text, const char *format, ...) __attribute__((format(printf, 2, 3)));
static void putf(Text *text, const char *format, ...)
{
    char line[512];
    va_list arguments;
    int n;
    va_start(arguments, format);
    n = vsnprintf(line, sizeof line, format, arguments);
    va_end(arguments);
    if (n > 0) put(text, line, (size_t)n < sizeof line ? (size_t)n : sizeof line - 1);
}

/* A JSON string: the log's bytes past ASCII taken as Latin-1, so that the event is always valid UTF-8. */
static void put_string(Text *text, const char *bytes, size_t length)
{
    size_t i;
    put(text, "\"", 1);
    for (i = 0; i < length; i++) {
        unsigned char c = (unsigned char)bytes[i];
        if (c == '"' || c == '\\') {
            char escaped[2] = {'\\', (char)c};
            put(text, escaped, 2);
        } else if (c < 0x20 || c >= 0x7F) {
            putf(text, "\\u%04x", c);
        } else {
            put(text, (const char *)&c, 1);
        }
    }
    put(text, "\"", 1);
}

/* -- the log ------------------------------------------------------------------------------------------------- */

/* The last TAIL_BYTES of the log before, or NULL. */
static char *read_tail(size_t *length, long *whole)
{
    FILE *log = fopen(LOG_BEFORE, "rb");
    char *bytes;
    long size, from;
    if (!log) return NULL;
    fseek(log, 0, SEEK_END);
    size = ftell(log);
    from = size > TAIL_BYTES ? size - TAIL_BYTES : 0;
    fseek(log, from, SEEK_SET);
    bytes = malloc((size_t)(size - from) + 1);
    *length = bytes ? fread(bytes, 1, (size_t)(size - from), log) : 0;
    fclose(log);
    if (bytes) bytes[*length] = '\0';
    *whole = size;
    return bytes;
}

static const char *line_end(const char *at)
{
    const char *end = strchr(at, '\n');
    return end ? end : at + strlen(at);
}

/* -- symbols ------------------------------------------------------------------------------------------------- */

static char *symbols;

/* The function at ADDRESS from symbols.txt ("ADDRESS SIZE NAME", sorted): its name into NAME, the offset into it, 1;
 * or 0 when the address is in none. */
static int name_of(uint32_t address, char *name, size_t room, uint32_t *offset)
{
    const char *line = symbols, *best = NULL;
    uint32_t best_start = 0, best_size = 0, next_start = 0;
    if (!symbols || !address) return 0;
    while (*line) {
        unsigned long start = strtoul(line, NULL, 16);
        if (start > address) {
            next_start = (uint32_t)start;
            break;
        }
        best = line;
        best_start = (uint32_t)start;
        best_size = (uint32_t)strtoul(line + 9, NULL, 16);
        line = line_end(line);
        if (*line) line++;
    }
    if (!best) return 0;
    if (best_size ? address >= best_start + best_size : !next_start || address >= next_start) return 0;
    {
        const char *text = strchr(best + 9, ' '), *end;
        if (!text) return 0;
        text++;
        end = line_end(text);
        while (end > text && end[-1] == '\r') end--;
        if ((size_t)(end - text) >= room) end = text + room - 1;
        memcpy(name, text, (size_t)(end - text));
        name[end - text] = '\0';
    }
    *offset = address - best_start;
    return 1;
}

static void load_symbols(void)
{
    FILE *file = fopen(SYMBOLS, "rb");
    long size;
    if (!file) return;
    fseek(file, 0, SEEK_END);
    size = ftell(file);
    fseek(file, 0, SEEK_SET);
    symbols = malloc((size_t)size + 1);
    if (symbols) symbols[fread(symbols, 1, (size_t)size, file)] = '\0';
    fclose(file);
}

/* -- the event ----------------------------------------------------------------------------------------------- */

static const char *exception_name(int type)
{
    switch (type) {
    case ERRF_EXCEPTION_PREFETCH_ABORT: return "prefetch abort";
    case ERRF_EXCEPTION_DATA_ABORT: return "data abort";
    case ERRF_EXCEPTION_UNDEFINED: return "undefined instruction";
    case ERRF_EXCEPTION_VFP: return "VFP exception";
    default: return "exception";
    }
}

static const char *model_name(void)
{
    u8 model = 0xFF;
    static const char *names[] = {"Old 3DS", "Old 3DS XL", "New 3DS", "Old 2DS", "New 3DS XL", "New 2DS XL"};
    if (R_SUCCEEDED(cfguInit())) {
        CFGU_GetSystemModel(&model);
        cfguExit();
    }
    return model < sizeof names / sizeof names[0] ? names[model] : "unknown";
}

/* The build's time as a release name (soal-3ds@YYYY-MM-DD.HHMM), from the compiler's __DATE__ and __TIME__. */
static void release_name(char *out, size_t room)
{
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    const char *date = __DATE__, *at = strstr(months, (char[4]){date[0], date[1], date[2], 0});
    snprintf(out, room, "soal-3ds@%.4s-%02d-%02d.%.2s%.2s", date + 7, at ? (int)(at - months) / 3 + 1 : 0,
             atoi(date + 4), __TIME__, __TIME__ + 3);
}

static void frame_json(Text *json, uint32_t address, const char *what)
{
    char name[96];
    uint32_t offset;
    putf(json, "{\"instruction_addr\":\"0x%08lx\",\"package\":\"soal\",\"in_app\":true", (unsigned long)address);
    if (name_of(address, name, sizeof name, &offset)) {
        puts_(json, ",\"function\":");
        put_string(json, name, strlen(name));
        putf(json, ",\"vars\":{\"offset\":\"+0x%lx\"}", (unsigned long)offset);
    }
    if (what) putf(json, ",\"module\":\"%s\"", what);
    puts_(json, "}");
}

/* The event (JSON) for the FATAL line at FATAL in the tail; NULL when the line is not one this knows. */
static char *make_event(const char *tail, const char *fatal, const char *event_id, char *summary, size_t room)
{
    Text json = {0};
    const char *what = fatal + strlen("[port] FATAL: "), *end = line_end(fatal), *line;
    uint32_t frames[MAX_FRAMES], address = 0, pc = 0, lr = 0;
    unsigned frame = 0;
    int type = -1, count = 0, i;
    char name[96], release[48];
    uint32_t offset;

    if (sscanf(what, "exception %d at address %lx, pc %lx, lr %lx, frame %u", &type, (unsigned long *)&address,
               (unsigned long *)&pc, (unsigned long *)&lr, &frame) == 5) {
        /* the return addresses on the lines that follow, innermost first */
        frames[count++] = pc;
        for (line = *end ? end + 1 : end; *line && count < MAX_FRAMES; line = *line_end(line) ? line_end(line) + 1 : "") {
            unsigned long back;
            if (sscanf(line, "[port]   return %lx", &back) != 1) break;
            frames[count++] = (uint32_t)back;
        }
        if (name_of(pc, name, sizeof name, &offset))
            snprintf(summary, room, "%s in %s+0x%lx", exception_name(type), name, (unsigned long)offset);
        else
            snprintf(summary, room, "%s at pc %08lx", exception_name(type), (unsigned long)pc);
    } else {
        snprintf(summary, room, "%.*s", (int)(end - what), what);
    }

    release_name(release, sizeof release);
    putf(&json, "{\"event_id\":\"%s\",\"timestamp\":%lld,\"platform\":\"native\",\"level\":\"fatal\","
                "\"logger\":\"soal-3ds\",\"release\":\"%s\",\"environment\":\"console\",",
         event_id, (long long)time(NULL), release);
    putf(&json, "\"contexts\":{\"os\":{\"name\":\"Nintendo 3DS\"},\"device\":{\"model\":\"%s\"}},", model_name());
    putf(&json, "\"tags\":{\"model\":\"%s\"", model_name());
    if (type >= 0) putf(&json, ",\"frame\":\"%u\"", frame);
    puts_(&json, "},");
    if (type >= 0) {
        /* grouped by the kind of fault and the function it was in, whatever the addresses of a given build */
        puts_(&json, "\"fingerprint\":[\"soal-3ds\",");
        put_string(&json, exception_name(type), strlen(exception_name(type)));
        puts_(&json, ",");
        if (name_of(pc, name, sizeof name, &offset))
            put_string(&json, name, strlen(name));
        else
            putf(&json, "\"%08lx\"", (unsigned long)pc);
        puts_(&json, "],");
        puts_(&json, "\"exception\":{\"values\":[{\"type\":");
        put_string(&json, exception_name(type), strlen(exception_name(type)));
        puts_(&json, ",\"value\":");
        {
            char value[160];
            snprintf(value, sizeof value, "%s; fault address %08lx, pc %08lx, lr %08lx", summary,
                     (unsigned long)address, (unsigned long)pc, (unsigned long)lr);
            put_string(&json, value, strlen(value));
        }
        puts_(&json, ",\"mechanism\":{\"type\":\"signalhandler\",\"handled\":false},\"stacktrace\":{\"frames\":[");
        for (i = count - 1; i >= 0; i--) { /* Sentry lists the outermost first */
            frame_json(&json, frames[i], i == 0 ? "pc" : NULL);
            if (i) puts_(&json, ",");
        }
        puts_(&json, "]}}]},");
    } else {
        puts_(&json, "\"message\":{\"formatted\":");
        put_string(&json, what, (size_t)(end - what));
        puts_(&json, "},");
    }
    /* the log's last lines before the error */
    {
        const char *starts[CRUMBS], *at = fatal;
        int n = 0;
        while (n < CRUMBS && at > tail) {
            const char *start = at - 1;
            while (start > tail && start[-1] != '\n') start--;
            starts[n++] = start;
            at = start;
        }
        puts_(&json, "\"breadcrumbs\":{\"values\":[");
        for (i = n - 1; i >= 0; i--) {
            const char *stop = line_end(starts[i]);
            putf(&json, "{\"timestamp\":%lld,\"category\":\"log\",\"level\":\"info\",\"message\":", (long long)time(NULL));
            put_string(&json, starts[i], (size_t)(stop - starts[i]));
            puts_(&json, i ? "}," : "}");
        }
        puts_(&json, "]}}");
    }
    return json.bytes;
}

/* -- sending ------------------------------------------------------------------------------------------------- */

/* "http[s]://KEY@HOST[:PORT]/PROJECT" into the dsn_ fields: 1 if it is one. */
static int parse_dsn(const char *dsn)
{
    const char *at, *slash, *colon;
    dsn_tls = strncmp(dsn, "https://", 8) == 0;
    if (!dsn_tls && strncmp(dsn, "http://", 7) != 0) return 0;
    dsn += dsn_tls ? 8 : 7;
    at = strchr(dsn, '@');
    if (!at || (size_t)(at - dsn) >= sizeof dsn_key) return 0;
    memcpy(dsn_key, dsn, (size_t)(at - dsn));
    dsn_key[at - dsn] = '\0';
    slash = strchr(at + 1, '/');
    if (!slash || strlen(slash + 1) == 0 || strlen(slash + 1) >= sizeof dsn_project) return 0;
    strcpy(dsn_project, slash + 1);
    colon = memchr(at + 1, ':', (size_t)(slash - at - 1));
    dsn_port = colon ? atoi(colon + 1) : dsn_tls ? 443 : 80;
    if (!colon) colon = slash;
    if ((size_t)(colon - at - 1) >= sizeof dsn_host || colon == at + 1) return 0;
    memcpy(dsn_host, at + 1, (size_t)(colon - at - 1));
    dsn_host[colon - at - 1] = '\0';
    return dsn_port > 0;
}

/* One try: the HTTP status, or 0 when the server was not reached (the reason in WHY). */
static int post(const Text *body, char *why, size_t room)
{
    struct sockaddr_in address;
    struct pollfd wait;
    char head[512], answer[128];
    int link, status = 0, n;
    size_t sent;

    memset(&address, 0, sizeof address);
    address.sin_family = AF_INET;
    address.sin_port = htons((u16)dsn_port);
    if (!inet_aton(dsn_host, &address.sin_addr)) {
        struct hostent *found = gethostbyname(dsn_host);
        if (!found || !found->h_addr_list[0]) {
            snprintf(why, room, "%s not found", dsn_host);
            return 0;
        }
        memcpy(&address.sin_addr, found->h_addr_list[0], sizeof address.sin_addr);
    }
    link = socket(AF_INET, SOCK_STREAM, 0);
    if (link < 0) {
        snprintf(why, room, "no socket (%d)", errno);
        return 0;
    }
    fcntl(link, F_SETFL, fcntl(link, F_GETFL, 0) | O_NONBLOCK);
    if (connect(link, (struct sockaddr *)&address, sizeof address) != 0 && errno != EINPROGRESS) {
        snprintf(why, room, "connect: %d", errno);
        close(link);
        return 0;
    }
    wait.fd = link;
    wait.events = POLLOUT;
    if (poll(&wait, 1, 5000) <= 0 || !(wait.revents & POLLOUT) || (wait.revents & (POLLERR | POLLHUP))) {
        snprintf(why, room, "no answer from %s:%d", dsn_host, dsn_port);
        close(link);
        return 0;
    }
    fcntl(link, F_SETFL, fcntl(link, F_GETFL, 0) & ~O_NONBLOCK);
    n = snprintf(head, sizeof head,
                 "POST /api/%s/envelope/ HTTP/1.1\r\nHost: %s:%d\r\nContent-Type: application/x-sentry-envelope\r\n"
                 "X-Sentry-Auth: Sentry sentry_version=7, sentry_key=%s, sentry_client=soal-3ds/1\r\n"
                 "Content-Length: %u\r\nConnection: close\r\n\r\n",
                 dsn_project, dsn_host, dsn_port, dsn_key, (unsigned)body->used);
    if (send(link, head, (size_t)n, 0) != n) {
        snprintf(why, room, "send: %d", errno);
        close(link);
        return 0;
    }
    for (sent = 0; sent < body->used;) {
        ssize_t part = send(link, body->bytes + sent, body->used - sent, 0);
        if (part <= 0) {
            snprintf(why, room, "send: %d", errno);
            close(link);
            return 0;
        }
        sent += (size_t)part;
    }
    wait.events = POLLIN;
    n = poll(&wait, 1, 10000) > 0 ? (int)recv(link, answer, sizeof answer - 1, 0) : 0;
    close(link);
    if (n <= 0) {
        snprintf(why, room, "no reply");
        return 0;
    }
    answer[n] = '\0';
    sscanf(answer, "HTTP/%*s %d", &status);
    snprintf(why, room, "%.*s", (int)strcspn(answer, "\r\n"), answer);
    return status ? status : -1;
}

/* One try through the system's HTTP service, for HTTPS. */
static int post_tls(const Text *body, char *why, size_t room)
{
    httpcContext context;
    char url[256], auth[160];
    u32 status = 0;
    Result result;

    snprintf(url, sizeof url, "https://%s:%d/api/%s/envelope/", dsn_host, dsn_port, dsn_project);
    snprintf(auth, sizeof auth, "Sentry sentry_version=7, sentry_key=%s, sentry_client=soal-3ds/1", dsn_key);
    result = httpcOpenContext(&context, HTTPC_METHOD_POST, url, 0);
    if (R_FAILED(result)) {
        snprintf(why, room, "httpc: open %08lX", (unsigned long)result);
        return 0;
    }
    {
        const char *step = "SSL options";
        if (R_SUCCEEDED(result = httpcSetSSLOpt(&context, SSLCOPT_DisableVerify)) &&
            (step = "keep-alive", R_SUCCEEDED(result = httpcSetKeepAlive(&context, HTTPC_KEEPALIVE_DISABLED))) &&
            (step = "headers", R_SUCCEEDED(result = httpcAddRequestHeaderField(&context, "User-Agent", "soal-3ds/1"))) &&
            R_SUCCEEDED(result = httpcAddRequestHeaderField(&context, "Content-Type", "application/x-sentry-envelope")) &&
            R_SUCCEEDED(result = httpcAddRequestHeaderField(&context, "X-Sentry-Auth", auth)) &&
            (step = "body", R_SUCCEEDED(result = httpcAddPostDataRaw(&context, (u32 *)body->bytes, (u32)body->used))) &&
            (step = "request", R_SUCCEEDED(result = httpcBeginRequest(&context))) &&
            (step = "status", R_SUCCEEDED(result = httpcGetResponseStatusCodeTimeout(&context, &status, 15000000000ULL))))
            step = NULL;
        if (step) {
            snprintf(why, room, "httpc: %s %08lX", step, (unsigned long)result);
            httpcCloseContext(&context);
            return 0;
        }
    }
    httpcCloseContext(&context);
    snprintf(why, room, "HTTPS %lu", (unsigned long)status);
    return status ? (int)status : -1;
}

static void report_main(void *unused)
{
    const char *dsn = port_setting("SOAL_CRASH_DSN", "");
    size_t length;
    long whole;
    char *tail = read_tail(&length, &whole), *fatal = NULL, *at, *event;
    char event_id[33], summary[160], why[160];
    Text body = {0};
    int status = 0, i;
    (void)unused;

    for (at = tail; at && (at = strstr(at, "[port] FATAL: ")) != NULL; at++)
        if (at == tail || at[-1] == '\n') fatal = at;
    if (!fatal) {
        free(tail);
        return;
    }
    load_symbols();
    {
        u64 seed = svcGetSystemTick() ^ ((u64)osGetTime() << 20) ^ (u64)whole;
        for (i = 0; i < 32; i++) {
            seed = seed * 6364136223846793005ull + 1442695040888963407ull;
            event_id[i] = "0123456789abcdef"[(seed >> 59) & 15];
        }
        event_id[32] = '\0';
    }
    event = make_event(tail, fatal, event_id, summary, sizeof summary);
    {
        size_t from = length > ATTACHED_BYTES ? length - ATTACHED_BYTES : 0;
        putf(&body, "{\"event_id\":\"%s\",\"dsn\":", event_id);
        put_string(&body, dsn, strlen(dsn));
        putf(&body, "}\n{\"type\":\"event\",\"length\":%u}\n", (unsigned)strlen(event));
        put(&body, event, strlen(event));
        putf(&body, "\n{\"type\":\"attachment\",\"length\":%u,\"filename\":\"log-before.txt\","
                    "\"content_type\":\"text/plain\"}\n", (unsigned)(length - from));
        put(&body, tail + from, length - from);
        put(&body, "\n", 1);
    }
    free(event);
    port_log("crash report: the run before ended in \"%s\"; sending it to %s:%d", summary, dsn_host, dsn_port);
    if (dsn_tls) {
        /* The service keeps the body in memory shared with it: room for the whole envelope. */
        Result result = httpcInit((u32)((body.used + 0x4000 + 0xFFF) & ~0xFFFu));
        if (R_FAILED(result)) {
            port_log("crash report: no HTTP service (%08lX)", (unsigned long)result);
            free(body.bytes);
            free(tail);
            free(symbols);
            symbols = NULL;
            return;
        }
    }
    for (i = 0; i < 6; i++) {
        status = dsn_tls ? post_tls(&body, why, sizeof why) : post(&body, why, sizeof why);
        if (status) break;
        svcSleepThread(5000000000LL);
    }
    if (status >= 200 && status < 300)
        port_log("crash report: sent (%s), event %s", why, event_id);
    else
        port_log("crash report: not sent (%s)", why);
    if (dsn_tls) httpcExit();
    free(body.bytes);
    free(tail);
    free(symbols);
    symbols = NULL;
}

void port_3ds_crash_report(void)
{
    const char *dsn = port_setting("SOAL_CRASH_DSN", "");
    if (!*dsn) return;
    if (!parse_dsn(dsn)) {
        port_log("crash report: SOAL_CRASH_DSN is not http[s]://KEY@HOST[:PORT]/PROJECT");
        return;
    }
    if (!dsn_tls && !port_3ds_sockets()) return;
    if (!threadCreate(report_main, NULL, 0x8000, 0x3F, -2, true)) port_log("crash report: no thread");
}
