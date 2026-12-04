/* Audio RAM: the 16 MB the sound system keeps its samples in, and the queue that copies to and from
 * it. Host code. No sound is produced yet (MusyX and the audio interface are stubs, docs/port.md);
 * the game only needs its uploads to finish. */
#include <stdlib.h>
#include <string.h>

#include "port_host.h"

#define ARAM_SIZE 0x01000000u
#define ARAM_BASE 0x00004000u /* the first address the SDK gives to an application */
#define ARQ_MRAM_TO_ARAM 0

typedef void (*ARQCallback)(uint32_t request);

static uint8_t *aram;
static uint32_t chunk_size = 4096;

static void need_aram(void)
{
    if (!aram) aram = calloc(1, ARAM_SIZE);
    if (!aram) port_fatal("out of memory for the audio RAM");
}

uint32_t ARInit(void *stack, uint32_t entries)
{
    (void)stack;
    (void)entries;
    need_aram();
    return ARAM_BASE;
}

uint8_t *port_aram(uint32_t *size)
{
    need_aram();
    *size = ARAM_SIZE;
    return aram;
}

uint32_t ARGetBaseAddress(void) { return ARAM_BASE; }
uint32_t ARGetSize(void) { return ARAM_SIZE; }
uint32_t ARGetDMAStatus(void) { return 0; } /* idle */
void ARQInit(void) {}
uint32_t ARQGetChunkSize(void) { return chunk_size; }
void ARQSetChunkSize(uint32_t size) { chunk_size = size; }

void ARQPostRequest(void *request, uint32_t owner, uint32_t type, uint32_t priority, uint32_t source,
                    uint32_t destination, uint32_t length, ARQCallback callback)
{
    (void)owner;
    (void)priority;
    need_aram();
    if (port_trace("aram")) {
        port_log("audio RAM: frame %u: %s %u bytes, memory %08X, audio RAM %08X", port_frame,
                 type == ARQ_MRAM_TO_ARAM ? "write" : "read", length, type == ARQ_MRAM_TO_ARAM ? source : destination,
                 type == ARQ_MRAM_TO_ARAM ? destination : source);
    }
    if (type == ARQ_MRAM_TO_ARAM) {
        if (destination > ARAM_SIZE || length > ARAM_SIZE - destination) port_fatal("ARQ write outside audio RAM");
        memcpy(aram + destination, (const void *)source, length);
    } else {
        if (source > ARAM_SIZE || length > ARAM_SIZE - source) port_fatal("ARQ read outside audio RAM");
        memcpy((void *)destination, aram + source, length);
    }
    /* The game posts a request and then spins on a flag its callback sets (system/aram_card_camera.c): on the
     * console the transfer's interrupt ends that loop, so here the callback runs before returning. */
    if (callback) callback((uint32_t)request);
}
