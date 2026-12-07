#include <string.h>

#include <dolphin/gx.h>
#include <dolphin/os.h>

#include "dolphin/gx/__gx.h"

static __GXFifoObj DisplayListFifo;
static volatile __GXFifoObj* OldCPUFifo;
static GXData __savedGXdata;
#ifdef PORT_GX_HOST
extern u32 port_gx_matrix_loads; /* GXTransform.c: what a list held is not known after these */
extern u32 port_gx_view_loads;   /* and what the next draw's position matrix is (port_gx_view_identity) */
#define LIST_MATRICES_FORGET() (port_gx_matrix_loads++, port_gx_view_loads++)
void port_gx_list_called(void); /* gfx_fifo.c: what the registers hold is not known after a list's call */
#define LIST_CALLED() port_gx_list_called()
/* Ninja's strip state the host walk kept (GXPriv.h, GX_NATIVE_SYNC): given to the library before a list is begun
 * (into what was being written), ended (into the list) or called. */
extern unsigned int port_gx_native_pending;
void port_gx_native_sync(void);
#define LIST_NATIVE_SYNC() (port_gx_native_pending ? port_gx_native_sync() : (void)0)
/* The sound's interrupts that are due, delivered as a list is called (port_host.h, port_sound_poll). */
extern volatile int port_sound_ready;
void port_sound_deliver(void);
#define LIST_SOUND_POLL() (port_sound_ready ? port_sound_deliver() : (void)0)
#else
#define LIST_SOUND_POLL() ((void)0)
#define LIST_NATIVE_SYNC() ((void)0)
#define LIST_MATRICES_FORGET() ((void)0)
#define LIST_CALLED() ((void)0)
#endif

void GXBeginDisplayList(void* list, u32 size) {
    __GXFifoObj* CPUFifo = (__GXFifoObj*)GXGetCPUFifo();

    CHECK_GXBEGIN(137, "GXBeginDisplayList");
    ASSERTMSGLINE(138, !gx->inDispList, "GXBeginDisplayList: display list already in progress");
    ASSERTMSGLINE(139, (size & 0x1F) == 0, "GXBeginDisplayList: size is not 32 byte aligned");
    ASSERTMSGLINE(140, ((u32)list & 0x1F) == 0, "GXBeginDisplayList: list is not 32 byte aligned");

    LIST_NATIVE_SYNC();
    if (gx->dirtyState != 0) {
        __GXSetDirtyState();
    }

    LIST_MATRICES_FORGET();
    if (gx->dlSaveContext != 0) {
        memcpy(&__savedGXdata, gx, sizeof(__savedGXdata));
    }

    DisplayListFifo.base = (u8*)list;
    DisplayListFifo.top = (u8*)list + size - 4;
    DisplayListFifo.size = size;
    DisplayListFifo.count = 0;
    DisplayListFifo.rdPtr = list;
    DisplayListFifo.wrPtr = list;
    gx->inDispList = 1;
    GXSaveCPUFifo((GXFifoObj*)CPUFifo);
    OldCPUFifo = CPUFifo;
    GXSetCPUFifo((GXFifoObj*)&DisplayListFifo);
}

u32 GXEndDisplayList(void) {
    u32 ov;
#ifdef DEBUG
    u32 reg;
#endif
    BOOL enabled;
    u32 cpenable;

    CHECK_GXBEGIN(195, "GXEndDisplayList");
    LIST_NATIVE_SYNC();
    LIST_MATRICES_FORGET();
    ASSERTMSGLINE(196, gx->inDispList == TRUE, "GXEndDisplayList: no display list in progress");
    if (gx->dirtyState != 0) {
        __GXSetDirtyState();
    }
#ifdef DEBUG
    reg = GX_GET_PI_REG(5);
    ov = (reg >> 26) & 1;
#else
    ov = (GX_GET_PI_REG(5) >> 26) & 1;
#endif
    __GXSaveCPUFifoAux(&DisplayListFifo);
    ASSERTMSGLINE(213, !ov, "GXEndDisplayList: display list commands overflowed buffer");
    GXSetCPUFifo((GXFifoObj*)OldCPUFifo);

    if (gx->dlSaveContext != 0) {
        enabled = OSDisableInterrupts();
        cpenable = gx->cpEnable;
        memcpy(gx, &__savedGXdata, sizeof(*gx));
        gx->cpEnable = cpenable;
        OSRestoreInterrupts(enabled);
    }

    gx->inDispList = 0;
    if (!ov) {
        return DisplayListFifo.count;
    }

    return 0;
}

#ifdef PORT_GUEST
/* Display lists called and their bytes, for a census (ninja_native.c, SOAL_NJ_CENSUS=2). */
unsigned int port_gx_list_calls, port_gx_list_call_bytes;
#endif

void GXCallDisplayList(void* list, u32 nbytes) {
    LIST_SOUND_POLL();
#ifdef PORT_GUEST
    port_gx_list_calls++;
    port_gx_list_call_bytes += nbytes;
#endif
    CHECK_GXBEGIN(254, "GXCallDisplayList");
    LIST_NATIVE_SYNC();
    LIST_MATRICES_FORGET();
    LIST_CALLED();
    ASSERTMSGLINE(255, !gx->inDispList, "GXCallDisplayList: display list already in progress");
    ASSERTMSGLINE(256, (nbytes & 0x1F) == 0, "GXCallDisplayList: nbytes is not 32 byte aligned");
    ASSERTMSGLINE(257, ((u32)list & 0x1F) == 0, "GXCallDisplayList: list is not 32 byte aligned");

    if (gx->dirtyState != 0) {
        __GXSetDirtyState();
    }

#if DEBUG
    __GXShadowDispList(list, nbytes);
#endif

    if (*(u32*)&gx->vNumNot == 0) {  // checks both vNum and bpSent
        __GXSendFlushPrim();
    }

    GX_WRITE_U8(GX_CMD_CALL_DL);
    GX_WRITE_U32(list);
    GX_WRITE_U32(nbytes);
}
