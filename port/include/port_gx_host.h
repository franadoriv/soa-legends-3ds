/* Forced into the GX library's sources when they are compiled as host code (tools/build/build.py, groups
 * "gx" and "gxffcc"): compiled normally, little-endian, their state (__GXData, the FIFO objects, the
 * texture, light and region objects they fill in) in host byte order. Only the GX library itself reads
 * those. The game's and Ninja's code calls these functions as it called the guest ones; what crosses
 * between the two is handled where it crosses:
 *
 *  - the graphics pipe: GX_WRITE_U8/U16/U32/F32 (GXPriv.h, __gx.h) append to the pipe here exactly as
 *    becc_rt.c's __becc_vstoreN do for a guest store, so the pipe's bytes are the same;
 *  - the hardware registers (GX_GET/SET_CP/PE/PI/MEM_REG): big-endian at the console's addresses, as guest
 *    code and gfx_fifo.c see them; a write to the command processor's or the processor interface's closes
 *    the pipe's quick and typed ways, as becc_rt.c's other_store does;
 *  - guest memory that a GX function reads or writes through a pointer (matrices, render modes, results
 *    returned through pointers): through port_gx_guest32 and the others below, big-endian;
 *  - structures passed by value: GXColor is four bytes and needs nothing; read as one word it is the
 *    big-endian word (GX_COLOR_U32, GXPriv.h).
 *
 * The SDK's headers are written for the console: this header uses no other header. */
#ifndef PORT_GX_HOST_H
#define PORT_GX_HOST_H

#define PORT_GX_HOST 1

/* Variables the SDK's headers declare at fixed console addresses (AT_ADDRESS, which the port's types.h
 * leaves empty). For guest code those names are the loaded program's, through the port's symbol map; here
 * such a declaration would define a host variable of the same name, which the guest code would then use.
 * Renamed out of the way (the build compiles these units with -fcommon, so the copies merge). */
#define __GXWGFifo port_gx_unused_GXWGFifo
#define __OSBusClock port_gx_unused_OSBusClock
#define __OSCoreClock port_gx_unused_OSCoreClock
#define __OSPhysicalMemSize port_gx_unused_OSPhysicalMemSize
#define __OSTVMode port_gx_unused_OSTVMode
#define __OSActiveThreadQueue port_gx_unused_OSActiveThreadQueue
#define __OSCurrentThread port_gx_unused_OSCurrentThread
#define __OSSimulatedMemSize port_gx_unused_OSSimulatedMemSize
#define __OSDeviceCode port_gx_unused_OSDeviceCode
#define __OSWirelessPadFixMode port_gx_unused_OSWirelessPadFixMode
#define __gUnkThread1 port_gx_unused_gUnkThread1
#define __EXIProbeStartTime port_gx_unused_EXIProbeStartTime
#define __gUnknown800030E3 port_gx_unused_gUnknown800030E3
#define __OSExecParams port_gx_unused_OSExecParams
#define __OSAppLoaderOffset port_gx_unused_OSAppLoaderOffset
/* The render modes the library defines: the game reads the loaded program's (big-endian), the library its
 * own host copies under these names. */
#define GXNtsc480IntDf port_gx_GXNtsc480IntDf
#define GXNtsc480Prog port_gx_GXNtsc480Prog
#define GXMpal480IntDf port_gx_GXMpal480IntDf
#define GXPal528IntDf port_gx_GXPal528IntDf
#define GXEurgb60Hz480IntDf port_gx_GXEurgb60Hz480IntDf

/* A console address as a pointer of this program (port_host.h's GUEST_ADDR). */
#ifdef PORT_LOW_MEMORY
#define PORT_GX_ADDR(a) ((((unsigned int)(a)) & 0x07FFFFFFu) | 0x08000000u)
#else
#define PORT_GX_ADDR(a) ((unsigned int)(a))
#endif

/* -- the pipe (becc_rt.c's fast path; port_host.h has the structure) --------------------------------- */
typedef struct PortWgQuick {
    unsigned char *at;
    unsigned int room;
    unsigned char typed;
    unsigned int pipe_bytes, typed_commands, dropped;
} __attribute__((aligned(32))) PortWgQuick;
extern PortWgQuick port_wg_quick;
void port_wg_store(unsigned int value, int count); /* gfx_fifo.c */

static inline void port_gx_put8(unsigned int value)
{
    if (port_wg_quick.room >= 1) {
        *port_wg_quick.at++ = (unsigned char)value;
        port_wg_quick.room--;
    } else {
        port_wg_store(value & 0xFFu, 1);
    }
}

static inline void port_gx_put16(unsigned int value)
{
    if (port_wg_quick.room >= 2) {
        unsigned char *to = port_wg_quick.at;
        to[0] = (unsigned char)(value >> 8), to[1] = (unsigned char)value;
        port_wg_quick.at = to + 2;
        port_wg_quick.room -= 2;
    } else {
        port_wg_store(value & 0xFFFFu, 2);
    }
}

static inline void port_gx_put32(unsigned int value)
{
    if (port_wg_quick.room >= 4) {
        unsigned char *to = port_wg_quick.at;
        to[0] = (unsigned char)(value >> 24), to[1] = (unsigned char)(value >> 16);
        to[2] = (unsigned char)(value >> 8), to[3] = (unsigned char)value;
        port_wg_quick.at = to + 4;
        port_wg_quick.room -= 4;
    } else {
        port_wg_store(value, 4);
    }
}

static inline void port_gx_putf(float value)
{
    union { float f; unsigned int u; } bits;
    bits.f = value;
    port_gx_put32(bits.u);
}

/* -- guest memory: big-endian ----------------------------------------------------------------------- */
static inline unsigned int port_gx_guest32(const void *p)
{
    const unsigned char *b = (const unsigned char *)p;
    return (unsigned int)b[0] << 24 | (unsigned int)b[1] << 16 | (unsigned int)b[2] << 8 | b[3];
}

static inline unsigned short port_gx_guest16(const void *p)
{
    const unsigned char *b = (const unsigned char *)p;
    return (unsigned short)(b[0] << 8 | b[1]);
}

static inline float port_gx_guestf(const void *p)
{
    union { float f; unsigned int u; } bits;
    bits.u = port_gx_guest32(p);
    return bits.f;
}

static inline void port_gx_put_guest32(void *p, unsigned int v)
{
    unsigned char *b = (unsigned char *)p;
    b[0] = (unsigned char)(v >> 24), b[1] = (unsigned char)(v >> 16), b[2] = (unsigned char)(v >> 8);
    b[3] = (unsigned char)v;
}

static inline void port_gx_put_guest16(void *p, unsigned int v)
{
    unsigned char *b = (unsigned char *)p;
    b[0] = (unsigned char)(v >> 8), b[1] = (unsigned char)v;
}

static inline void port_gx_put_guestf(void *p, float v)
{
    union { float f; unsigned int u; } bits;
    bits.f = v;
    port_gx_put_guest32(p, bits.u);
}

/* `words` words of guest memory into the pipe as they are (a matrix: big-endian floats either way). */
static inline void port_gx_put_guest_words(const void *p, int words)
{
    const unsigned char *b = (const unsigned char *)p;
    int i;
    for (i = 0; i < words; i++) port_gx_put32(port_gx_guest32(b + 4 * i));
}

/* -- hardware registers ----------------------------------------------------------------------------- */
/* A write to the command processor's registers (0xCC000000, 0x80 bytes) or the processor interface's
 * (0xCC003000, 0x100 bytes) closes the pipe's quick and typed ways (becc_rt.c, other_store). */
static inline void port_gx_hw_written(unsigned int address)
{
    if (address - 0xCC000000u < 0x80u || address - 0xCC003000u < 0x100u) {
        port_wg_quick.room = 0;
        port_wg_quick.typed = 0;
    }
}

static inline unsigned short port_gx_hw_get16(unsigned int address)
{
    volatile unsigned char *b = (volatile unsigned char *)(unsigned long)PORT_GX_ADDR(address);
    return (unsigned short)(b[0] << 8 | b[1]);
}

/* gfx_fifo.c: the quick way into a display list runs ahead of the write pointer; a look at it moves it first. */
void port_gx_fifo_sync(void);

static inline unsigned int port_gx_hw_get32(unsigned int address)
{
    volatile unsigned char *b = (volatile unsigned char *)(unsigned long)PORT_GX_ADDR(address);
    if (address == 0xCC003014u) port_gx_fifo_sync();
    return (unsigned int)b[0] << 24 | (unsigned int)b[1] << 16 | (unsigned int)b[2] << 8 | b[3];
}

static inline void port_gx_hw_set16(unsigned int address, unsigned int value)
{
    volatile unsigned char *b = (volatile unsigned char *)(unsigned long)PORT_GX_ADDR(address);
    port_gx_hw_written(address);
    b[0] = (unsigned char)(value >> 8), b[1] = (unsigned char)value;
}

static inline void port_gx_hw_set32(unsigned int address, unsigned int value)
{
    volatile unsigned char *b = (volatile unsigned char *)(unsigned long)PORT_GX_ADDR(address);
    port_gx_hw_written(address);
    b[0] = (unsigned char)(value >> 24), b[1] = (unsigned char)(value >> 16), b[2] = (unsigned char)(value >> 8);
    b[3] = (unsigned char)value;
}

/* The bus clock, which the port keeps in the console's low memory (OS_BUS_CLOCK). */
#define PORT_GX_BUS_CLOCK port_gx_guest32((const void *)(unsigned long)PORT_GX_ADDR(0x800000F8u))

/* port/host/ppc.c's, inline. */
static inline unsigned int port_gx_rlwimi(unsigned int target, unsigned int value, int shift, int begin, int end)
{
    unsigned int rotated = shift ? value << shift | value >> (32 - shift) : value;
    unsigned int from = 0xFFFFFFFFu >> begin, to = 0xFFFFFFFFu << (31 - end);
    unsigned int mask = begin <= end ? from & to : from | to;
    return (target & ~mask) | (rotated & mask);
}
#define __rlwimi port_gx_rlwimi
static inline int port_gx_cntlzw(unsigned int value)
{
    return value ? __builtin_clz(value) : 32;
}
#define __cntlzw port_gx_cntlzw

#endif
