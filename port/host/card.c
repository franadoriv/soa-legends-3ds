/* The memory cards, as image files. Host code; port/guest/card_io.c is the other half.
 *
 * The SDK's CARD library runs as it is (extern/sdk/dolphin/card: the directory, the block map, the
 * checksums, every file operation). What it stands on is replaced: the card as a device, which the
 * library reaches through the expansion interface and the sound processor (the unlock sequence), is
 * here an array of bytes with four operations: identify, read, write, erase. An operation is done when
 * it is called and reports later, as an event (os.c), where the console's interrupt would.
 *
 * An image is the card's flash memory from its first byte, 4 to 128 megabits, in 8 KB blocks: the
 * layout the library writes (a header block, two directory blocks, two block maps, then data), which
 * is also what the Dolphin emulator calls a raw memory card, so its cards can be used here and these
 * there. A file that does not exist is created, formatted and empty.
 *
 * Settings: SOAL_CARD (slot A's image; default saves/card-a.raw, a folder git ignores and no build
 * step removes; "none" for an empty slot),
 * SOAL_CARD_B (slot B; default none), SOAL_CARD_SIZE (megabits of a card that is created: 4, 8, 16,
 * 32, 64 or 128, which is 59 to 2,043 free blocks; default 16). SOAL_TRACE=card logs the operations. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_host.h"

#define SLOTS 2
#define BLOCK 0x2000u
#define SYSTEM_BLOCKS 5
#define MEGABIT 0x20000u /* bytes */

typedef struct Slot {
    int looked;       /* the setting was read and the file opened or found missing */
    FILE *file;
    uint8_t *image;
    uint32_t size;    /* bytes */
    const char *path;
} Slot;

static Slot slots[SLOTS];

int64_t OSGetTime(void);
int OSDisableInterrupts(void);
int OSRestoreInterrupts(int level);

/* -- formatting a new card: what CARDFormat.c writes (__CARDFormatRegionAsync) ------------------------ */

static void checksums(const uint8_t *data, uint32_t length, uint8_t *sum_out, uint8_t *inverse_out)
{
    uint16_t sum = 0, inverse = 0;
    uint32_t i;

    for (i = 0; i < length; i += 2) {
        sum = (uint16_t)(sum + be16(data + i));
        inverse = (uint16_t)(inverse + (uint16_t)~be16(data + i));
    }
    put_be16(sum_out, sum == 0xFFFF ? 0 : sum);
    put_be16(inverse_out, inverse == 0xFFFF ? 0 : inverse);
}

static void format(uint8_t *image, uint32_t size)
{
    uint32_t megabits = size / MEGABIT, blocks = size / BLOCK;
    int64_t time = OSGetTime(), random = time;
    uint8_t *header = image;
    int i;

    memset(image, 0xFF, size);
    /* The header: a serial number made from the card's flash ID (all zero for a card made here) and
     * the time of formatting, the console's clock bias and language (zero), the size, the encoding. */
    for (i = 0; i < 12; i++) {
        random = (int64_t)((uint64_t)random * 1103515245u + 12345u) >> 16;
        header[i] = (uint8_t)random;
        random = ((int64_t)((uint64_t)random * 1103515245u + 12345u) >> 16) & 0x7FFF;
    }
    put_be32(header + 12, (uint32_t)((uint64_t)time >> 32));
    put_be32(header + 16, (uint32_t)time);
    memset(header + 20, 0, 12);
    put_be16(header + 32, 0);                  /* device ID */
    put_be16(header + 34, (uint16_t)megabits);
    put_be16(header + 36, 0);                  /* ANSI */
    checksums(header, 508, header + 508, header + 510);
    for (i = 0; i < 2; i++) { /* two empty directories; the one with the higher check code is current */
        uint8_t *directory = image + (1 + i) * BLOCK;
        put_be16(directory + BLOCK - 6, (uint16_t)i);
        checksums(directory, BLOCK - 4, directory + BLOCK - 4, directory + BLOCK - 2);
    }
    for (i = 0; i < 2; i++) { /* two block maps: nothing allocated */
        uint8_t *map = image + (3 + i) * BLOCK;
        memset(map, 0, BLOCK);
        put_be16(map + 4, (uint16_t)i);                        /* check code */
        put_be16(map + 6, (uint16_t)(blocks - SYSTEM_BLOCKS)); /* free blocks */
        put_be16(map + 8, SYSTEM_BLOCKS - 1);                  /* the last block allocated */
        checksums(map + 4, BLOCK - 4, map, map + 2);
    }
}

/* -- the image files ---------------------------------------------------------------------------------- */

static int valid_size(uint32_t size)
{
    uint32_t megabits = size / MEGABIT;
    return size % MEGABIT == 0 && megabits >= 4 && megabits <= 128 && (megabits & (megabits - 1)) == 0;
}

static Slot *slot_of(int32_t channel)
{
    static const char *const names[SLOTS] = {"SOAL_CARD", "SOAL_CARD_B"};
    static const char *const defaults[SLOTS] = {"saves/card-a.raw", "none"};
    Slot *slot;
    long length;

    if (channel < 0 || channel >= SLOTS) return NULL;
    slot = &slots[channel];
    if (slot->looked) return slot->image ? slot : NULL;
    slot->looked = 1;
    slot->path = port_setting(names[channel], defaults[channel]);
    if (strcmp(slot->path, "none") == 0) return NULL;
    slot->file = fopen(slot->path, "r+b");
    if (slot->file) {
        if (fseek(slot->file, 0, SEEK_END) != 0 || (length = ftell(slot->file)) < 0 || !valid_size((uint32_t)length)) {
            port_fatal("%s is not a memory card image: its size must be 4, 8, 16, 32, 64 or 128 megabits "
                       "(524,288 to 16,777,216 bytes)", slot->path);
        }
        slot->size = (uint32_t)length;
        slot->image = malloc(slot->size);
        rewind(slot->file);
        if (!slot->image || fread(slot->image, 1, slot->size, slot->file) != slot->size) {
            port_fatal("cannot read the memory card image %s", slot->path);
        }
        port_log("memory card %c: %s, %u megabits", 'A' + channel, slot->path, slot->size / MEGABIT);
    } else {
        slot->size = (uint32_t)port_setting_number("SOAL_CARD_SIZE", 16) * MEGABIT;
        if (!valid_size(slot->size)) port_fatal("SOAL_CARD_SIZE must be 4, 8, 16, 32, 64 or 128");
        port_sys_make_folder_for(slot->path);
        slot->file = fopen(slot->path, "w+b");
        slot->image = malloc(slot->size);
        if (!slot->file || !slot->image) port_fatal("cannot create the memory card image %s", slot->path);
        format(slot->image, slot->size);
        if (fwrite(slot->image, 1, slot->size, slot->file) != slot->size || fflush(slot->file) != 0) {
            port_fatal("cannot write the memory card image %s", slot->path);
        }
        port_log("memory card %c: created %s, %u megabits, formatted", 'A' + channel, slot->path, slot->size / MEGABIT);
    }
    return slot;
}

/* What the card answers when the library asks what it is: the size in megabits in the low byte; the
 * other fields zero are 8 KB sectors and the shortest read latency (CARDMount.c, IsCard and DoMount).
 * 0: nothing in the slot. */
uint32_t port_card_id(int32_t channel)
{
    Slot *slot = slot_of(channel);
    return slot ? slot->size / MEGABIT : 0;
}

static void store(Slot *slot, uint32_t address, uint32_t length)
{
    if (fseek(slot->file, (long)address, SEEK_SET) != 0 ||
        fwrite(slot->image + address, 1, length, slot->file) != length || fflush(slot->file) != 0) {
        port_fatal("cannot write the memory card image %s", slot->path);
    }
}

int port_card_read(int32_t channel, uint32_t address, void *target, uint32_t length)
{
    Slot *slot = slot_of(channel);

    if (!slot || address > slot->size || length > slot->size - address) return 0;
    if (port_trace("card")) port_log("CARD: frame %u: slot %c read %u bytes at %06X", port_frame, 'A' + channel, length, address);
    memcpy(target, slot->image + address, length);
    return 1;
}

int port_card_write(int32_t channel, uint32_t address, const void *source, uint32_t length)
{
    Slot *slot = slot_of(channel);

    if (!slot || address > slot->size || length > slot->size - address) return 0;
    if (port_trace("card")) port_log("CARD: frame %u: slot %c write %u bytes at %06X", port_frame, 'A' + channel, length, address);
    memcpy(slot->image + address, source, length);
    store(slot, address, length);
    return 1;
}

int port_card_erase(int32_t channel, uint32_t address, uint32_t length)
{
    Slot *slot = slot_of(channel);

    if (!slot || address > slot->size || length > slot->size - address) return 0;
    if (port_trace("card")) port_log("CARD: frame %u: slot %c erase %u bytes at %06X", port_frame, 'A' + channel, length, address);
    memset(slot->image + address, 0xFF, length);
    store(slot, address, length);
    return 1;
}

/* For the "card" trace: what the library made of a card (port/guest/card_io.c). */
void port_card_trace(const char *event, int32_t channel, int32_t result)
{
    if (port_trace("card")) port_log("CARD: frame %u: slot %c %s: result %d", port_frame, 'A' + channel, event, result);
}

/* -- completions -------------------------------------------------------------------------------------- */

/* The library starts one device operation at a time on a card and is told the outcome by a callback
 * from an interrupt. Here the callback waits in the events' queue. */
#define PENDING_LIMIT 8
typedef void (*Completion)(int32_t channel, int32_t result);
static struct { Completion callback; int32_t channel, result; } pending[PENDING_LIMIT];
static int pending_count;

static void complete(void)
{
    Completion callback;
    int32_t channel, result;
    int i;

    if (!pending_count) return; /* port_card_wait ran it already */
    callback = pending[0].callback, channel = pending[0].channel, result = pending[0].result;
    for (i = 1; i < pending_count; i++) pending[i - 1] = pending[i];
    pending_count--;
    callback(channel, result);
}

void port_card_post(Completion callback, int32_t channel, int32_t result)
{
    if (pending_count == PENDING_LIMIT) port_fatal("CARD: too many operations pending");
    pending[pending_count].callback = callback, pending[pending_count].channel = channel;
    pending[pending_count].result = result;
    pending_count++;
    port_post(complete);
}

/* The game polls a card's result in loops that do nothing else (w_memdrv.c: mount, then spin on
 * CARDGetResultCode). The console's interrupts arrive meanwhile; here the poll lets the events run. */
void port_card_poll(void)
{
    port_deliver();
}

/* A synchronous call of the library sleeps until the operation's interrupt wakes it (__CARDSync).
 * There is nothing to sleep on here: run the completion that is waiting, as an interrupt would. */
void port_card_wait(void)
{
    int level;

    if (!pending_count) port_fatal("CARD: a synchronous call waits for an operation that is not under way");
    level = OSDisableInterrupts();
    complete();
    OSRestoreInterrupts(level);
}
