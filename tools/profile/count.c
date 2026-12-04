/* QEMU TCG plugin (qemu 9.2, linux-user): counts the guest instructions each function executes, and
 * prints at every retrace the counts since the last one, summed by category.
 *
 *   qemu-arm -plugin ./count.so,funcs=FILE,marker=HEX,out=FILE[,windows=A-B:C-D] PROGRAM
 *
 * funcs: lines "start end category name" (hexadecimal addresses, sorted, [start, end)).
 * marker: the address of a function called once per retrace (port_debug_frame).
 * out: per-retrace lines; for each window A-B also OUT.A-B with every function's counts over it.
 *
 * Counts per function:
 *   insns   instructions executed in it;
 *   ptrmem  loads and stores (ARM state only: the decoder reads A32 encodings) whose base register is
 *           neither sp nor pc, i.e. accesses through a pointer;
 *   owned   instructions executed in the C library, libgcc, the port's PowerPC intrinsics (host_ppc)
 *           or outside every function (the static program's ifunc stubs) on this function's behalf:
 *           such code is "transparent", and its
 *           instructions are charged to the last function outside it that ran before the library
 *           function was entered, i.e. its caller;
 *   rev     REV, REV16 and REVSH instructions (byte swaps);
 *   calls   times a TB starting at the function's first instruction ran (in the windows only). */
#include <glib.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <qemu-plugin.h>

QEMU_PLUGIN_EXPORT int qemu_plugin_version = QEMU_PLUGIN_VERSION;

typedef struct {
    uint64_t start, end;
    int cat;
    char *name;
} Func;

enum { MAXCATS = 64, COLUMNS = 4 };

static Func *funcs;
static size_t nfuncs, nslots; /* nslots = nfuncs + 1: the last one is "outside every function" */
static char *cats[MAXCATS];
static int ncats;
static int unknown_cat;
static unsigned char transparent_cat[MAXCATS];
/* Scoreboard element: insns[nslots], ptrmem[nslots], rev[nslots], calls[nslots], owner, acc. owner is
 * the slot of the last TB outside transparent code; acc counts transparent instructions not yet
 * charged. */
static struct qemu_plugin_scoreboard *score;
static size_t OWNER, ACC;
static uint64_t *owned; /* per slot */
static uint64_t last_owner;
static uint64_t marker;
static FILE *out;
static uint64_t retrace;
static uint64_t *prev; /* per column and category, at the last retrace */
static uint64_t *snap; /* per slot, at a window's start: insns, ptrmem, rev, calls, owned */
static uint64_t windows[16][2];
static int nwindows;
static char outname[512];

static int category(const char *name)
{
    int i;
    for (i = 0; i < ncats; i++)
        if (strcmp(cats[i], name) == 0) return i;
    if (ncats == MAXCATS) return ncats - 1;
    cats[ncats] = g_strdup(name);
    return ncats++;
}

static size_t find(uint64_t address)
{
    size_t lo = 0, hi = nfuncs;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (address < funcs[mid].start) hi = mid;
        else if (address >= funcs[mid].end) lo = mid + 1;
        else return mid;
    }
    return nfuncs;
}

static int cat_of(size_t slot)
{
    return slot < nfuncs ? funcs[slot].cat : unknown_cat;
}

/* A32 load or store through a pointer (base register not sp or pc). */
static int pointer_access(uint32_t w)
{
    uint32_t op = (w >> 25) & 7, rn = (w >> 16) & 15;
    int mem = 0;
    if ((w >> 28) == 15) return 0;
    if (op == 2) mem = 1;                                            /* LDR/STR(B), immediate */
    else if (op == 3 && !(w & 0x10)) mem = 1;                        /* LDR/STR(B), register */
    else if (op == 4) mem = 1;                                       /* LDM/STM */
    else if (op == 0 && (w & 0x90) == 0x90 && (w & 0x60)) mem = 1;   /* LDRH/STRH/LDRSB/LDRSH/LDRD/STRD */
    else if (op == 6 && ((w >> 21) & 15) != 2) mem = 1;              /* VLDR/VSTR/VLDM/VSTM */
    return mem && rn != 13 && rn != 15;
}

/* A32 REV, REV16, REVSH. */
static int byte_swap(uint32_t w)
{
    uint32_t m = w & 0x0FFF0FF0;
    if ((w >> 28) == 15) return 0;
    return m == 0x06BF0F30 || m == 0x06BF0FB0 || m == 0x06FF0FB0;
}

static uint64_t *element(void)
{
    return qemu_plugin_scoreboard_find(score, 0);
}

/* Charge what transparent code ran since the last entry to its owner. */
static void settle(uint64_t *e)
{
    owned[last_owner] += e[ACC];
    e[ACC] = 0;
}

static void on_entry(unsigned int vcpu, void *data)
{
    uint64_t *e = element();
    (void)vcpu;
    (void)data;
    settle(e);
    last_owner = e[OWNER];
}

static void write_window(uint64_t from, uint64_t to)
{
    char name[600];
    uint64_t *e = element();
    FILE *f;
    size_t i;
    snprintf(name, sizeof name, "%s.%" PRIu64 "-%" PRIu64, outname, from, to);
    f = fopen(name, "w");
    if (!f) return;
    fprintf(f, "insns\tptrmem\towned\trev\tcalls\tcategory\tfunction\n");
    for (i = 0; i < nslots; i++) {
        uint64_t n = e[i] - snap[i], m = e[nslots + i] - snap[nslots + i];
        uint64_t r = e[2 * nslots + i] - snap[2 * nslots + i], k = e[3 * nslots + i] - snap[3 * nslots + i];
        uint64_t o = owned[i] - snap[4 * nslots + i];
        if (n || o)
            fprintf(f, "%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%s\t%s\n", n, m, o, r, k,
                    cats[cat_of(i)], i < nfuncs ? funcs[i].name : "?");
    }
    fclose(f);
}

static void on_marker(unsigned int vcpu, void *data)
{
    uint64_t *e = element(), sums[COLUMNS * MAXCATS];
    size_t i;
    int c, k;
    (void)vcpu;
    (void)data;
    settle(e);
    retrace++;
    memset(sums, 0, sizeof sums);
    for (i = 0; i < nslots; i++) {
        c = cat_of(i);
        sums[c] += e[i];
        sums[MAXCATS + c] += e[nslots + i];
        sums[2 * MAXCATS + c] += owned[i];
        sums[3 * MAXCATS + c] += e[2 * nslots + i];
    }
    fprintf(out, "%" PRIu64, retrace);
    for (k = 0; k < COLUMNS; k++)
        for (c = 0; c < ncats; c++) fprintf(out, "\t%" PRIu64, sums[k * MAXCATS + c] - prev[k * MAXCATS + c]);
    fputc('\n', out);
    memcpy(prev, sums, sizeof sums);
    if (retrace % 256 == 0) fflush(out);
    for (c = 0; c < nwindows; c++) {
        if (retrace == windows[c][0]) {
            memcpy(snap, e, 4 * nslots * sizeof *e);
            memcpy(snap + 4 * nslots, owned, nslots * sizeof *owned);
        }
        if (retrace == windows[c][1]) write_window(windows[c][0], windows[c][1]);
    }
}

static void on_translate(qemu_plugin_id_t id, struct qemu_plugin_tb *tb)
{
    uint64_t start = qemu_plugin_tb_vaddr(tb);
    size_t n = qemu_plugin_tb_n_insns(tb), slot = find(start), i;
    uint64_t pointers = 0, swaps = 0;
    int transparent = transparent_cat[cat_of(slot)];
    (void)id;
    for (i = 0; i < n; i++) {
        struct qemu_plugin_insn *insn = qemu_plugin_tb_get_insn(tb, i);
        uint32_t word = 0;
        if (qemu_plugin_insn_size(insn) == 4 && qemu_plugin_insn_data(insn, &word, 4) == 4) {
            pointers += pointer_access(word);
            swaps += byte_swap(word);
        }
    }
    /* A library function's entry: whoever ran last outside the library called it. Registered before
     * the inline add so that this TB's instructions count for the new owner. */
    if (transparent && slot < nfuncs && start == funcs[slot].start)
        qemu_plugin_register_vcpu_tb_exec_cb(tb, on_entry, QEMU_PLUGIN_CB_NO_REGS, NULL);
    if (slot < nfuncs && start == funcs[slot].start)
        qemu_plugin_register_vcpu_tb_exec_inline_per_vcpu(
            tb, QEMU_PLUGIN_INLINE_ADD_U64, (qemu_plugin_u64){score, (3 * nslots + slot) * 8}, 1);
    qemu_plugin_register_vcpu_tb_exec_inline_per_vcpu(
        tb, QEMU_PLUGIN_INLINE_ADD_U64, (qemu_plugin_u64){score, slot * 8}, n);
    if (pointers)
        qemu_plugin_register_vcpu_tb_exec_inline_per_vcpu(
            tb, QEMU_PLUGIN_INLINE_ADD_U64, (qemu_plugin_u64){score, (nslots + slot) * 8}, pointers);
    if (swaps)
        qemu_plugin_register_vcpu_tb_exec_inline_per_vcpu(
            tb, QEMU_PLUGIN_INLINE_ADD_U64, (qemu_plugin_u64){score, (2 * nslots + slot) * 8}, swaps);
    if (transparent)
        qemu_plugin_register_vcpu_tb_exec_inline_per_vcpu(
            tb, QEMU_PLUGIN_INLINE_ADD_U64, (qemu_plugin_u64){score, ACC * 8}, n);
    else
        qemu_plugin_register_vcpu_tb_exec_inline_per_vcpu(
            tb, QEMU_PLUGIN_INLINE_STORE_U64, (qemu_plugin_u64){score, OWNER * 8}, slot);
    if (start == marker)
        qemu_plugin_register_vcpu_tb_exec_cb(tb, on_marker, QEMU_PLUGIN_CB_NO_REGS, NULL);
}

static void plugin_exit(qemu_plugin_id_t id, void *data)
{
    (void)id;
    (void)data;
    fclose(out);
}

/* The categories, in the order of the columns, for the reader. */
static void write_categories(void)
{
    char name[600];
    FILE *f;
    int c;
    snprintf(name, sizeof name, "%s.categories", outname);
    f = fopen(name, "w");
    if (!f) return;
    for (c = 0; c < ncats; c++) fprintf(f, "%s\n", cats[c]);
    fclose(f);
}

static int load_funcs(const char *path)
{
    FILE *f = fopen(path, "r");
    char line[1024], cat[256], name[768];
    unsigned long long start, end;
    size_t capacity = 0;
    if (!f) return 0;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "%llx %llx %255s %767s", &start, &end, cat, name) != 4) continue;
        if (nfuncs == capacity) {
            capacity = capacity ? capacity * 2 : 4096;
            funcs = realloc(funcs, capacity * sizeof *funcs);
        }
        funcs[nfuncs].start = start;
        funcs[nfuncs].end = end;
        funcs[nfuncs].cat = category(cat);
        funcs[nfuncs].name = g_strdup(name);
        nfuncs++;
    }
    fclose(f);
    return nfuncs > 0;
}

QEMU_PLUGIN_EXPORT int qemu_plugin_install(qemu_plugin_id_t id, const qemu_info_t *info, int argc, char **argv)
{
    const char *funcs_path = NULL;
    int i;
    (void)info;
    for (i = 0; i < argc; i++) {
        char *value = strchr(argv[i], '=');
        if (!value) continue;
        *value++ = '\0';
        if (strcmp(argv[i], "funcs") == 0) funcs_path = value;
        else if (strcmp(argv[i], "marker") == 0) marker = strtoull(value, NULL, 16);
        else if (strcmp(argv[i], "out") == 0) snprintf(outname, sizeof outname, "%s", value);
        else if (strcmp(argv[i], "windows") == 0) {
            char *p = value;
            while (*p && nwindows < 16) {
                windows[nwindows][0] = strtoull(p, &p, 10);
                if (*p != '-') break;
                windows[nwindows][1] = strtoull(p + 1, &p, 10);
                nwindows++;
                if (*p == ':') p++;
            }
        }
    }
    if (!funcs_path || !marker || !outname[0] || !load_funcs(funcs_path)) {
        fprintf(stderr, "count: needs funcs=, marker= and out=\n");
        return -1;
    }
    unknown_cat = category("other");
    for (i = 0; i < ncats; i++)
        transparent_cat[i] = strcmp(cats[i], "libc") == 0 || strcmp(cats[i], "libgcc") == 0 ||
                             strcmp(cats[i], "host_ppc") == 0 || i == unknown_cat;
    nslots = nfuncs + 1;
    OWNER = 4 * nslots;
    ACC = OWNER + 1;
    last_owner = nfuncs;
    score = qemu_plugin_scoreboard_new((4 * nslots + 2) * sizeof(uint64_t));
    owned = calloc(nslots, sizeof *owned);
    prev = calloc(COLUMNS * MAXCATS, sizeof *prev);
    snap = calloc(5 * nslots, sizeof *snap);
    out = fopen(outname, "w");
    if (!out) return -1;
    write_categories();
    qemu_plugin_register_vcpu_tb_trans_cb(id, on_translate);
    qemu_plugin_register_atexit_cb(id, plugin_exit, NULL);
    return 0;
}
