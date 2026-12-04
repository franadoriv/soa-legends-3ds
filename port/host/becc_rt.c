/* Runtime support for code compiled with tools/build/becc.py. Host code: compiled normally.
 *
 * becc turns every volatile store into a call here. The original program writes hardware through
 * volatile pointers; the one device the game writes directly is the graphics FIFO (the write-gather
 * pipe at 0xCC008000), whose bytes are handed to gfx_fifo.c in the order the console would see them.
 * Any other volatile store is an ordinary big-endian store. */
#include <stdint.h>

#include "port_host.h"

#define WG_PIPE GUEST_ADDR(0xCC008000u)
#define CP_REGISTERS GUEST_ADDR(0xCC000000u) /* the command processor's, 0x80 bytes */
#define PI_REGISTERS GUEST_ADDR(0xCC003000u) /* the processor interface's, 0x100 bytes: the pipe's FIFO */

/* gfx_fifo.c; the compiler tests link (the decomp's port tests) wg_stub.c in its place. */
void port_wg_write(const uint8_t *bytes, int count);
void port_wg_store(uint32_t value, int count);
extern uint8_t *port_wg_quick_at; /* where the pipe's next byte goes, and how many fit there (gfx_fifo.c) */
extern uint32_t port_wg_quick_room;

/* Where a volatile store goes: the console's address itself, or with PORT_LOW_MEMORY its low copy (game
 * code writes the pipe, and some other places, through literal console addresses). */
static inline void *target(void *address)
{
#ifdef PORT_LOW_MEMORY
    if ((uintptr_t)address >= 0x80000000u) return GUEST_PTR((uintptr_t)address);
#endif
    return address;
}

/* An eight-byte store to the pipe (the SDK's paired-single matrix writes) reaches here as two four-byte
 * stores, at the pipe's address and four bytes after it (tools/build/mwfilter.py). */
static inline int is_pipe(const void *address)
{
    return (uintptr_t)address - WG_PIPE < 8;
}

/* Another hardware register: the pipe's quick way closes when the command processor's or the processor
 * interface's change, since they say whether the pipe feeds the graphics processor or a display list,
 * and where in RAM the list goes. */
static inline void other_store(const void *address)
{
    if ((uintptr_t)address - CP_REGISTERS < 0x80 || (uintptr_t)address - PI_REGISTERS < 0x100) port_wg_quick_room = 0;
}

void __becc_vstore8(void *address, uint8_t value)
{
    address = target(address);
    if (is_pipe(address)) {
        if (port_wg_quick_room >= 1) {
            *port_wg_quick_at++ = value;
            port_wg_quick_room--;
        } else {
            port_wg_store(value, 1);
        }
        return;
    }
    other_store(address);
    *(volatile uint8_t *)address = value;
}

void __becc_vstore16(void *address, uint16_t value)
{
    volatile uint8_t *out;

    address = target(address);
    if (is_pipe(address)) {
        if (port_wg_quick_room >= 2) {
            uint8_t *to = port_wg_quick_at;
            to[0] = (uint8_t)(value >> 8), to[1] = (uint8_t)value;
            port_wg_quick_at = to + 2;
            port_wg_quick_room -= 2;
        } else {
            port_wg_store(value, 2);
        }
        return;
    }
    other_store(address);
    out = address;
    out[0] = (uint8_t)(value >> 8), out[1] = (uint8_t)value;
}

void __becc_vstore32(void *address, uint32_t value)
{
    volatile uint8_t *out;

    address = target(address);
    if (is_pipe(address)) {
        if (port_wg_quick_room >= 4) {
            uint8_t *to = port_wg_quick_at;
            to[0] = (uint8_t)(value >> 24), to[1] = (uint8_t)(value >> 16), to[2] = (uint8_t)(value >> 8), to[3] = (uint8_t)value;
            port_wg_quick_at = to + 4;
            port_wg_quick_room -= 4;
        } else {
            port_wg_store(value, 4);
        }
        return;
    }
    other_store(address);
    out = address;
    out[0] = (uint8_t)(value >> 24), out[1] = (uint8_t)(value >> 16), out[2] = (uint8_t)(value >> 8), out[3] = (uint8_t)value;
}

void __becc_vstore64(void *address, uint64_t value)
{
    uint8_t bytes[8];
    volatile uint8_t *out;
    int i;

    for (i = 0; i < 8; i++) bytes[i] = (uint8_t)(value >> (56 - 8 * i));
    address = target(address);
    if (is_pipe(address)) {
        port_wg_write(bytes, 8);
        return;
    }
    other_store(address);
    out = address;
    for (i = 0; i < 8; i++) out[i] = bytes[i];
}
