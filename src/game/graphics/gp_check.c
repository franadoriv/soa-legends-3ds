#include "game/graphics/gp_check.h"

/* [V] Partial unit: the checker retains the assembly fallback. The generated
 * constant pool has different symbol grouping and double alignment; the
 * watchdog's local warning copy also has a different instruction schedule. */
#pragma readonly_strings on
#pragma pool_data on
#pragma common off
#pragma explicit_zero_data off

/* [V] Short format names are in the preceding, externally owned pool. */
extern const char lbl_8034BD78[];
extern const char lbl_8034BD80[];
extern const char lbl_8034BD84[];
extern const char lbl_8034BD8C[];
extern const char lbl_8034BD94[];

typedef struct gpCheckWarningText {
    char text[23];
} gpCheckWarningText;
typedef struct gpCheckWarningStorage {
    gpCheckWarningText message;
    u8 unk17;
} gpCheckWarningStorage;
const gpCheckWarningStorage gpCheckHighWatermarkWarning = {{"Hang AT High Watermark"}, 0};
__declspec(section ".rodata") extern const char gpCheckEnabledMessage[34];

gpCheckRenderModeStorage gpCheckPalRenderMode = {{
    4, 640, 480, 522, 40, 26, 640, 522, 1, 0, 0,
    {{6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6},
     {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}},
    {8, 8, 10, 12, 10, 8, 8}
}, 0};
gpCheckRenderModeStorage gpCheckAdjustedRenderMode;
u32 gpCheckHighWatermarkStallRetraces = 0;
u32 gpCheckPreviousOverflowCount = 0;
gpCheckDrawSyncState gpCheckDrawSyncWatchdog;

void viSetNextFrameBufferAndWait(void)
{
    VISetNextFrameBuffer(mainDrawFramebuffer);
    VIFlush();
    VIWaitForRetrace();
    if (mainRenderMode->viTVmode & 1) {
        VIWaitForRetrace();
    }
}

/* NON_MATCHING: gxApplyRenderMode - Instructions match except the unsigned-to-float bias relocation; the assigned .sdata2 split puts that double four bytes later than MWCC. */
void gxApplyRenderMode(void)
{
    if (mainRenderMode->field_rendering == 0) {
        GXSetViewport(0.0f, 0.0f, mainRenderMode->fbWidth,
                      mainRenderMode->efbHeight, 0.0f, 1.0f);
    }
    GXSetScissor(0, 0, mainRenderMode->fbWidth, mainRenderMode->efbHeight);
    GXSetDispCopySrc(0, 0, mainRenderMode->fbWidth, mainRenderMode->efbHeight);
    GXSetDispCopyDst(mainRenderMode->fbWidth, mainRenderMode->xfbHeight);
    GXSetDispCopyYScale(GXGetYScaleFactor(mainRenderMode->efbHeight,
                                       mainRenderMode->xfbHeight));
    GXSetCopyFilter(mainRenderMode->aa, mainRenderMode->sample_pattern, 1,
                    mainRenderMode->vfilter);
}

#pragma dont_inline on
/* NON_MATCHING: videoConfigureForTvFormat - Local-array and named-struct probes retain different literal-pool symbol grouping under strict relocation comparison; the final instruction sequence matches. */
void videoConfigureForTvFormat(void)
{
    const char *tvFormatNames[] = {lbl_8034BD78, lbl_8034BD80, lbl_8034BD84,
                            lbl_8034BD8C, "DEBUG_PAL", lbl_8034BD94};
    s32 tvFormat = VIGetTvFormat();

    if (lbl_803475AC != 0) {
        /* [V] The original indexes before validating the tvFormat. */
        OSReport("TV Format: %s\n", tvFormatNames[tvFormat]);
    }
    switch (tvFormat) {
    case 0:
        mainRenderMode = &GXNtsc480IntDf;
        break;
    case 2:
        mainRenderMode = &GXMpal480IntDf;
        break;
    case 1:
        mainRenderMode = &gpCheckPalRenderMode.mode;
        break;
    default:
        mainRenderMode = 0;
        OSPanic("gp_check.c", 0x28B, "Invalid TV Format.");
        break;
    }
    GXAdjustForOverscan(mainRenderMode, &gpCheckAdjustedRenderMode.mode, 0, 0);
    mainRenderMode = &gpCheckAdjustedRenderMode.mode;
    VIConfigure(mainRenderMode);
}
#pragma dont_inline off

void gpSetFifoLimits(u32 highWatermark, u32 lowWatermark)
{
    gxFifoStorage temporaryFifo;
    gxFifoStorage *originalFifo;
    void *nextFramebuffer = VIGetNextFrameBuffer();

    GXDrawDone();
    originalFifo = GXGetCPUFifo();
    GXInitFifoBase(&temporaryFifo, nextFramebuffer, 0x10000);
    GXSetCPUFifo(&temporaryFifo);
    GXSetGPFifo(&temporaryFifo);
    GXInitFifoLimits(originalFifo, highWatermark, lowWatermark);
    GXSetCPUFifo(originalFifo);
    GXSetGPFifo(originalFifo);
    if (lbl_803475AC != 0) {
        OSReport("INFOMATION: FIFO Limits Changed. ( High=0x%08X, Low=0x%08X )\n", highWatermark, lowWatermark);
    }
}

/* NON_MATCHING: gpCheckHangPreRetraceCallback - Named warning storage avoids a duplicate literal, but struct initialization schedules its loads differently; local-array, memcpy, qualifier and assignment-order probes did not match both code and data. */
void gpCheckHangPreRetraceCallback(u32 retraceCount)
{
    gpCheckWarningText highWatermarkWarning = gpCheckHighWatermarkWarning.message;
    u8 highWatermarkExceeded, unusedStatus;
    u32 overflowCount;

    gpCheckDrawSyncWatchdog.retracesSinceWait++;
    GXGetGPStatus(&highWatermarkExceeded, &unusedStatus, &unusedStatus, &unusedStatus, &unusedStatus);
    overflowCount = GXGetOverflowCount();
    if (highWatermarkExceeded != 0 && overflowCount == gpCheckPreviousOverflowCount) {
        if (++gpCheckHighWatermarkStallRetraces >= 2) {
            if (lbl_803475AC != 0) {
                OSReport("---------WARNING : %s ----------\n", highWatermarkWarning.text);
            }
            gpCheckDiagnoseHang();
            for (;;) {
            }
        }
    } else {
        gpCheckPreviousOverflowCount = overflowCount;
        gpCheckHighWatermarkStallRetraces = 0;
    }
}

#pragma dont_inline on
/* NON_MATCHING: gpCheckReinitGraphicsProcessor - Explicit expansion preserves the original helper inlining; remaining differences are the conversion-bias relocation and grouped diagnostic-pool relocation. */
void gpCheckReinitGraphicsProcessor(void)
{
    gxFifoStorage temporaryFifo;
    gxFifoStorage *originalFifo;
    void *fifoBase;
    u32 fifoSize;
    void *nextFramebuffer = VIGetNextFrameBuffer();

    mainDrawFramebuffer = nextFramebuffer == mainFramebufferA ? mainFramebufferA : mainFramebufferB;
    originalFifo = GXGetCPUFifo();
    fifoBase = GXGetFifoBase(originalFifo);
    fifoSize = GXGetFifoSize(originalFifo);
    VIWaitForRetrace();
    GXAbortFrame();
    GXInitFifoBase(&temporaryFifo, nextFramebuffer, 0x10000);
    GXSetCPUFifo(&temporaryFifo);
    GXSetGPFifo(&temporaryFifo);
    videoConfigureForTvFormat();
    GXInit(fifoBase, fifoSize);
    if (mainRenderMode->field_rendering == 0) {
        GXSetViewport(0.0f, 0.0f, mainRenderMode->fbWidth,
                      mainRenderMode->efbHeight, 0.0f, 1.0f);
    }
    GXSetScissor(0, 0, mainRenderMode->fbWidth, mainRenderMode->efbHeight);
    GXSetDispCopySrc(0, 0, mainRenderMode->fbWidth, mainRenderMode->efbHeight);
    GXSetDispCopyDst(mainRenderMode->fbWidth, mainRenderMode->xfbHeight);
    GXSetDispCopyYScale(GXGetYScaleFactor(mainRenderMode->efbHeight,
                                       mainRenderMode->xfbHeight));
    GXSetCopyFilter(mainRenderMode->aa, mainRenderMode->sample_pattern, 1,
                    mainRenderMode->vfilter);
    VISetNextFrameBuffer(mainDrawFramebuffer);
    VIFlush();
    VIWaitForRetrace();
    if (mainRenderMode->viTVmode & 1) {
        VIWaitForRetrace();
    }
    GXSetGPMetric(0x23, 0x16);
    *(volatile u8 *)0xCC008000 = 0x61;
    *(volatile u32 *)0xCC008000 = 0x2402C004;
    *(volatile u8 *)0xCC008000 = 0x61;
    *(volatile u32 *)0xCC008000 = 0x23000020;
    *(volatile u8 *)0xCC008000 = 0x10;
    *(volatile u16 *)0xCC008000 = 0;
    *(volatile u16 *)0xCC008000 = 0x1006;
    *(volatile u32 *)0xCC008000 = 0x84400;
    if (lbl_803475AC != 0) {
        OSReport("INFOMATION: Graphics Processor ReInit Complete.\n");
    }
}
#pragma dont_inline off

/* NON_MATCHING: gpCheckDiagnoseHang - Reordered scalar temporaries reproduce every instruction; named-struct and pooled-string probes still leave different diagnostic-pool symbols in strict relocation comparison. */
void gpCheckDiagnoseHang(void)
{
    osCalendarTime hangTime;
    u32 xfWaitOutBefore, xfWaitInBefore, clocksBefore, rasBusyBefore;
    u32 xfWaitOutAfter, xfWaitInAfter, clocksAfter, rasBusyAfter;
    u32 xfWaitOutStill, xfWaitInStill, clocksChanged, rasBusyChanged;
    u8 readIdle, commandIdle, unusedStatus;

    GXReadXfRasMetric(&xfWaitInBefore, &xfWaitOutBefore, &rasBusyBefore, &clocksBefore);
    GXReadXfRasMetric(&xfWaitInAfter, &xfWaitOutAfter, &rasBusyAfter, &clocksAfter);
    xfWaitOutStill = (xfWaitOutAfter - xfWaitOutBefore) == 0;
    xfWaitInStill = (xfWaitInAfter - xfWaitInBefore) == 0;
    clocksChanged = (clocksAfter - clocksBefore) != 0;
    rasBusyChanged = (rasBusyAfter - rasBusyBefore) != 0;
    GXGetGPStatus(&unusedStatus, &unusedStatus, &readIdle, &commandIdle, &unusedStatus);
    if (lbl_803475AC != 0) {
        OSTicksToCalendarTime(OSGetTime(), &hangTime);
        OSReport("Occurred Time ... %04.4d/%02.2d/%02.2d %02.2d:%02.2d:%02.2d\n",
                 hangTime.year, hangTime.mon + 1, hangTime.mday, hangTime.hour, hangTime.min, hangTime.sec);
        OSReport("GP status %d%d%d%d%d%d --> ", readIdle, commandIdle,
                 xfWaitOutStill, xfWaitInStill, clocksChanged, rasBusyChanged);
        if (xfWaitInStill == 0 && clocksChanged != 0) {
            OSReport("GP hang due to XF stall bug.\n");
        } else if (xfWaitOutStill == 0 && xfWaitInStill != 0 && clocksChanged != 0) {
            OSReport("GP hang due to unterminated primitive.\n");
        } else if (commandIdle == 0 && xfWaitOutStill != 0 && xfWaitInStill != 0 && clocksChanged != 0) {
            OSReport("GP hang due to illegal instruction.\n");
        } else if (readIdle != 0 && commandIdle != 0 && xfWaitOutStill != 0 &&
                   xfWaitInStill != 0 && clocksChanged != 0 && rasBusyChanged != 0) {
            OSReport("GP appears to be not hung (waiting for input).\n");
        } else {
            OSReport("GP is in unknown state.\n");
        }
    }
}

void gpCheckWaitDrawSyncOrAbortFrame(void)
{
    gxFifoStorage temporaryFifo;
    gxFifoStorage *originalFifo;
    void *nextFramebuffer;
    BOOL aborted = 0;

    gpCheckDrawSyncWatchdog.retracesSinceWait = 0;
    GXSetDrawSync(0xB00B);
    while (GXReadDrawSync() != 0xB00B && aborted == 0) {
        if (gpCheckDrawSyncWatchdog.retracesSinceWait >= 2) {
            if (lbl_803475AC != 0) {
                OSReport("---------WARNING : ABORTING FRAME----------\n");
            }
            aborted = 1;
            gpCheckDiagnoseHang();
            gpCheckReinitGraphicsProcessor();
            nextFramebuffer = VIGetNextFrameBuffer();
            GXDrawDone();
            originalFifo = GXGetCPUFifo();
            GXInitFifoBase(&temporaryFifo, nextFramebuffer, 0x10000);
            GXSetCPUFifo(&temporaryFifo);
            GXSetGPFifo(&temporaryFifo);
            GXInitFifoLimits(originalFifo, 0x3C000, 0x10000);
            GXSetCPUFifo(originalFifo);
            GXSetGPFifo(originalFifo);
            if (lbl_803475AC != 0) {
                OSReport("INFOMATION: FIFO Limits Changed. ( High=0x%08X, Low=0x%08X )\n", 0x3C000, 0x10000);
            }
        }
    }
}

void gpCheckBeginFrame(void)
{
    GXSetDrawSync(0xFEEB);
    GXClearGPMetric();
    GXInvalidateVtxCache();
    GXInvalidateTexAll();
}

void gpCheckInit(void)
{
    VISetPreRetraceCallback(gpCheckHangPreRetraceCallback);
    GXSetGPMetric(0x23, 0x16);
    *(volatile u8 *)0xCC008000 = 0x61;
    *(volatile u32 *)0xCC008000 = 0x2402C004;
    *(volatile u8 *)0xCC008000 = 0x61;
    *(volatile u32 *)0xCC008000 = 0x23000020;
    *(volatile u8 *)0xCC008000 = 0x10;
    *(volatile u16 *)0xCC008000 = 0;
    *(volatile u16 *)0xCC008000 = 0x1006;
    *(volatile u32 *)0xCC008000 = 0x84400;
    if (lbl_803475AC != 0) {
        OSReport("===================================\n");
        OSReport(gpCheckEnabledMessage);
        OSReport("===================================\n");
    }
}

__declspec(section ".rodata") const char gpCheckEnabledMessage[34] =
    " Graphics Processor Check Enable\n";
