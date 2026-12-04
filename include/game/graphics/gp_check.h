#ifndef GAME_GRAPHICS_GP_CHECK_H
#define GAME_GRAPHICS_GP_CHECK_H

#include "types.h"

/* [V] Layout from the accesses in gp_check and GXAdjustForOverscan. */
typedef struct gxRenderMode {
    u32 viTVmode;
    u16 fbWidth;
    u16 efbHeight;
    u16 xfbHeight;
    u16 viXOrigin;
    u16 viYOrigin;
    u16 viWidth;
    u16 viHeight;
    u32 xfbMode;
    u8 field_rendering;
    u8 aa;
    u8 sample_pattern[12][2];
    u8 vfilter[7];
} gxRenderMode;

/* [V] The assigned game-owned mode objects include four trailing zero bytes. */
typedef struct gpCheckRenderModeStorage {
    gxRenderMode mode;
    u32 unk3C;
} gpCheckRenderModeStorage;

typedef struct gpCheckDrawSyncState {
    u32 retracesSinceWait;
    u32 unk4;
} gpCheckDrawSyncState;

typedef struct gxFifoStorage {
    u8 opaqueBytes[0x80];
} gxFifoStorage;

typedef struct osCalendarTime {
    s32 sec, min, hour, mday, mon, year;
    s32 wday, yday, msec, usec;
} osCalendarTime;

/* [V] Main-owned framebuffer/mode pointers and report-enable word. */
extern void *mainDrawFramebuffer;
extern void *mainFramebufferB;
extern void *mainFramebufferA;
extern gxRenderMode *mainRenderMode;
extern s32 lbl_803475AC;
extern gxRenderMode GXNtsc480IntDf;
extern gxRenderMode GXMpal480IntDf;

extern gpCheckRenderModeStorage gpCheckPalRenderMode;
extern gpCheckRenderModeStorage gpCheckAdjustedRenderMode;
extern u32 gpCheckHighWatermarkStallRetraces;
extern u32 gpCheckPreviousOverflowCount;
extern gpCheckDrawSyncState gpCheckDrawSyncWatchdog;

void viSetNextFrameBufferAndWait(void);
void gxApplyRenderMode(void);
void videoConfigureForTvFormat(void);
void gpSetFifoLimits(u32 highWatermark, u32 lowWatermark);
void gpCheckHangPreRetraceCallback(u32 retraceCount);
void gpCheckReinitGraphicsProcessor(void);
void gpCheckDiagnoseHang(void);
void gpCheckWaitDrawSyncOrAbortFrame(void);
void gpCheckBeginFrame(void);
void gpCheckInit(void);

void VISetNextFrameBuffer(void *);
void VIFlush(void);
void VIWaitForRetrace(void);
u32 VIGetTvFormat(void);
void VIConfigure(gxRenderMode *);
void *VIGetNextFrameBuffer(void);
void (*VISetPreRetraceCallback(void (*)(u32)))(u32);
void GXSetViewport(f32, f32, f32, f32, f32, f32);
void GXSetScissor(u32, u32, u32, u32);
void GXSetDispCopySrc(u16, u16, u16, u16);
void GXSetDispCopyDst(u16, u16);
f32 GXGetYScaleFactor(u16, u16);
u32 GXSetDispCopyYScale(f32);
void GXSetCopyFilter(u8, const u8 [12][2], u8, const u8 [7]);
void GXAdjustForOverscan(const gxRenderMode *, gxRenderMode *, u16, u16);
void GXDrawDone(void);
gxFifoStorage *GXGetCPUFifo(void);
void GXInitFifoBase(gxFifoStorage *, void *, u32);
void GXSetCPUFifo(gxFifoStorage *);
void GXSetGPFifo(gxFifoStorage *);
void GXInitFifoLimits(gxFifoStorage *, u32, u32);
void GXGetGPStatus(u8 *, u8 *, u8 *, u8 *, u8 *);
/* [V] Despite its current name, 0x8024CC34 reads __GXOverflowCount. */
u32 GXGetOverflowCount(void);
void *GXGetFifoBase(gxFifoStorage *);
u32 GXGetFifoSize(gxFifoStorage *);
void GXAbortFrame(void);
gxFifoStorage *GXInit(void *, u32);
void GXSetGPMetric(u32, u32);
void GXReadXfRasMetric(u32 *, u32 *, u32 *, u32 *);
void GXSetDrawSync(u16);
u16 GXReadDrawSync(void);
void GXClearGPMetric(void);
void GXInvalidateVtxCache(void);
void GXInvalidateTexAll(void);
long long OSGetTime(void);
void OSTicksToCalendarTime(long long, osCalendarTime *);
void OSReport(const char *, ...);
void OSPanic(const char *, s32, const char *, ...);

#endif
