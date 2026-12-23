#include "game/system/main.h"
#include "game/controller.h"
#ifdef PORT_GUEST
#include "port_naval.h"
#endif

/* [V] EABI varargs layout used by the compiler and vsprintf. */
typedef struct mainEabiVaList {
    u8 generalRegisterIndex, floatRegisterIndex, reserved[2];
    void *stackArgArea, *registerSaveArea;
} mainEabiVaList[1];
extern s32 vsprintf(char *, const char *, mainEabiVaList);
extern s32 sprintf(char *, const char *, ...);
extern mainStackFrame *OSGetStackPointer(void);
extern void OSFatal(mainRgbaColor, mainRgbaColor, const char *);
extern u32 OSGetTick(void);
extern BOOL DVDCheckDisk(void);
extern BOOL OSGetResetButtonState(void);
extern void OSResetSystem(s32, u32, BOOL);
extern s32 OSGetSoundMode(void);
extern void OSInit(void);
extern void DVDInit(void);
extern void VIInit(void);
extern void CARDInit(void);
extern u8 *OSGetArenaLo(void);
extern u8 *OSGetArenaHi(void);
extern void OSSetArenaLo(void *);
extern u32 OSGetPhysicalMemSize(void);
extern u32 OSGetConsoleSimulatedMemSize(void);
extern u32 VIGetRetraceCount(void);
extern u32 VIGetNextField(void);
extern void VISetBlack(BOOL);
extern void (*VISetPostRetraceCallback(void (*)(u32)))(u32);
extern void GXSetColorUpdate(BOOL);
extern void GXSetAlphaUpdate(BOOL);
extern void GXSetZMode(BOOL, u32, BOOL);
extern void GXCopyDisp(void *, BOOL);
extern void GXSetPixelFmt(u32, u32);
extern void GXSetFieldMode(u8, BOOL);
extern void GXSetBlendMode(u32, u32, u32, u32);
extern void GXSetCopyClear(mainRgbaColor, u32);
extern void GXSetDispCopyGamma(u32);
extern void GXSetViewportJitter(f32, f32, f32, f32, f32, f32, u32);
extern void fn_80290ED4(mainScreenVertex *, s32, s32);
extern void memInitTracking(void);
extern void taskInitCompactRootList(void);
extern void soundSystemInit(void);
extern void texResetTextureStorage(s32);
extern void padInitInputDefaults(void);
extern void fn_801C78B4(void);
extern void cameraInitDefaults(void);
extern void lightInitDefaults(void);
extern void matrixStackReset(void);
extern void gfxResetDrawState(void);
extern void actorDrawInitDefaults(void);
extern void fn_801C8B18(void);
extern void scptClearSavedVariables(void);
extern void mainInitPartyAndSprites(void);
extern void fn_802938C0(void (*)(void));
extern void mainInitPlayTimeAlarm(void);
extern void textResetDrawStateAndQueue(void);
extern void sndStopAllSequencesAndStreams(void);
extern s32 dvdGetDriveErrorIndex(void);
extern void sndLoadBank(const char *);
extern void sndOutputMode(s32);
extern void padSelectConnectedChannel(void);
extern void titleUpdateMode(void);
extern void mapUpdateFieldMode(void);
extern void bUpdateMode(void);
extern void scptSetSystemVar15(s32);
extern void endingStaffRollUpdate(void);
extern void fioUpdate(void);
extern void sndUpdate(void);
extern void fn_801C62D8(void);
/* [V] This call site passes zero; the current callee does not consume r3. */
extern void akFioUpdateAsyncReads(s32);
extern void fn_80296F48(void);
extern void cameraResetTaskState(void);
extern void mainFreeSpriteCommands(void);
extern void fn_801CAE90(void);
extern void texFreeNameCache(void);
extern void drawQueueFreeBuffers(void);
extern void memResetTracking(void);
extern void fontFreeBuffers(void);
extern void fn_80299058(void);
extern void mainCancelPlayTimeAlarm(void);
extern void memdrvReleaseResources(void);
extern void padStopMotorAndRecalibrate(void);
extern void audioShutdown(void);
extern void OSFreeToHeap(s32, void *);
extern void OSDestroyHeap(s32);
extern void aramSaveCacheMetadata(void);
extern void aramRestoreCacheMetadata(void);
extern void padInitInputBuffers(void);
extern u8 *OSInitAlloc(void *, void *, s32);
extern s32 OSCreateHeap(void *, void *);
extern void OSSetCurrentHeap(s32);
extern void *OSAllocFromHeapClear(s32, u32);
extern void fn_802970A0(gxRenderMode *, s32, u32);
extern void njInitMatrix(void *, s32);
extern void fn_80288F90(void *, s32);
extern void fn_802A8FA0(void *);
extern void fn_80296EEC(s32, s32, s32);
extern void njSetAspect(f32, f32);
extern void fn_80299078(void *, s32, void *, s32);
extern void fn_80288F4C(f32);
extern void fn_802947CC(s32);
extern void texInitLodBiasCallback(void);
extern void fn_80296C00(s32, s32, s32);
extern void fn_8028BAC8(void);
extern s32 OSCheckHeap(s32);
extern void fontInitRomFont(void);
extern void fadeClearQueue(void);
extern void fn_801CAE94(void);
extern void drawQueueAllocateBuffers(void);
extern void drawInitializeCaptureLists(void);
extern void drawQueueEnable(void);
extern void effFadeWipeResetOverlay(void);
extern void titleResetModeState(void);
extern void fn_80296F6C(s32);
extern void drawQueueBeginFrame(s32);
extern void drawQueueRenderAll(s32);
extern void scptDrawFadeOverlay(void);
extern void msgWindowDrawPending(void);
extern void textDrawQueuedEntries(void);
extern void mapRunPendingCallbackOnce(void);
extern void effFadeWipeUpdateAndDraw(void);
extern void fadeDrawQueued(void);
extern void fioUpdateDriveStatus(void);
extern void sysRunErrorScreen(void);

extern char lbl_80312D50[0x800];
/* [V] These are clear-range boundary addresses, not owned state. */
extern u8 lbl_80302A00[], lbl_8031693C[];
extern u8 lbl_80346A80[], ArenaEnd[];
extern u8 lbl_8034D460[], lbl_8034D484[];
extern mainScreenVertex lbl_80308DF0[4];
extern struct { u8 unk0[0x28]; f32 unk28, unk2C; } lbl_80345878;
extern const f32 lbl_80347F28, lbl_80347F2C;
extern s32 lbl_803475CC, lbl_803475D0, lbl_803475D4, lbl_803475D8, lbl_803475DC;
extern s32 lbl_803475C0, lbl_803475BC, lbl_803475B8;
extern u32 lbl_803475C8, lbl_803475C4;
extern s32 lbl_80347470, lbl_80347578;
extern f32 lbl_80347488;
extern s32 lbl_803475B0, lbl_80347280, lbl_803473A4, lbl_803475B4;
extern struct { u8 unk0[0x88]; u32 unk88; } lbl_80310B3C;
extern s32 lbl_80311AD4[11];
extern s32 lbl_803474E0;
extern struct { s32 unk0, unk4; u8 unk8; } lbl_80311AC0;
extern s32 __OSCurrHeap;
extern void *lbl_803475E4, *lbl_803475E8, *lbl_803475EC, *lbl_803475F0, *lbl_803475F4;
extern s32 lbl_80347554, lbl_80347558;
extern u32 lbl_80312D40[4];
extern struct { u8 unk0[0xC64]; f32 unkC64; } lbl_8030CEA0;
extern u32 lbl_80347490;

/* [V] The owned pools contain diagnostics and resource paths, not game text.
 * Interior offsets are kept explicit because the reference groups literals. */
const char mainPanicFormats[0x54] =
    " in \"%s\" on line %d.\n\0\0\0"
    "\nAddress:    Back Chain LR Save\n\0\0\0\0"
    "0x%08X: 0x%08X 0x%08X\n";
const char mainPriorityDiagnosticAndPlayerPath[0x24] = "Mistake Priority. (%f)\0\0/player.qda";
const char mainStartupSoundPath[0x10] = "/sound/s1000000";
const char mainSoundBankAndHardwareResetMessages[0x4C] =
    "/sound/b7000000.mlt\0"
    "[Reset] Hardware Reset. %s\n\0"
    "(Not Identified Disc Check)";
const char mainResetMessages[0x3C] =
    "[System] OSResetSystem (%s:%d)\n\0"
    "[Reset] Application Reset.\n";
const char mainResetButtonMessage[0x1A] = "INFO: Push Reset Button.\n";
const char mainExitMessageFormat[0x24] = "[System] Exit Mode ... %s. (%s:%d)\n";
const char mainShutdownLabel[9] = "Shutdown";
const char mainHeapCheckFailureMessage[0x1F] = "mem allocate error OSCheckHeap";

mainScreenVertex mainBackgroundQuad[4] = {
    {0.0f, 0.0f, 0.001f, 0xFF000000},
    {0.0f, 480.0f, 0.001f, 0xFF000000},
    {640.0f, 0.0f, 0.001f, 0xFF000000},
    {640.0f, 480.0f, 0.001f, 0xFF000000}
};

/* [V] Tentative small-data definitions are emitted in reverse order by MWCC. */
s32 mainRunRestartLoop, mainRunFrameLoop;
u32 mainResetButtonFlags, mainResetChordStartTick;
s32 mainDeferredResetRequested;
u8 *mainInitialArenaLo, *mainInitialArenaHi;
gxRenderMode *mainRenderMode;
u8 *mainArenaHi, *mainArenaLo;
void *mainFramebufferA, *mainFramebufferB, *mainDrawFramebuffer, *mainGxFifoBuffer;
s32 mainFileHeap, mainNinjaAndFallbackHeap, mainSoundGroupHeap, mainFontAndTextureHeap, mainGeneralHeap;
u8 mainUnblankOnNextFrame;
u32 mainFrameStartRetrace;
s32 lbl_80347688, mainInitialHeapFreeBytes, lbl_80347680;
u8 *mainBssClearCursor;
u32 mainBssClearRemainingBytes;
s32 mainResetRequested, mainResetChordLatched;

#define MAIN_SDATA2 __declspec(section ".sdata2")
MAIN_SDATA2 extern const mainRgbaColor mainPanicBackgroundColor, mainPanicForegroundColor;
MAIN_SDATA2 extern const f32 mainFloatZero, mainMaximumPriority, mainMinimumPriority, mainFloatOne;
MAIN_SDATA2 extern const f32 mainFloatMax, mainHorizontalAspectScale, mainSkinWeightScale;
MAIN_SDATA2 extern const f32 mainOverlayDepthThreshold[2];
MAIN_SDATA2 extern const char mainEmptyString[4], mainSourceFilename[7], mainRestartLabel[8];
extern const mainRgbaColor mainInitialClearColors[2];

/* NON_MATCHING: OSPanic - The diagnostic pool base and variadic locals use different registers after direct-offset, cached-pointer and intrinsic varargs probes; formatting, stack limits and OSFatal arguments were reviewed. */
void OSPanic(const char *file, s32 line, const char *format, ...)
{
    mainRgbaColor background = mainPanicBackgroundColor;
    mainRgbaColor foreground = mainPanicForegroundColor;
    mainEabiVaList arguments;
    s32 messageLength;
    u32 stackFrameCount;
    mainStackFrame *stackFrame;
    register const char *diagnosticFormats = mainPanicFormats;

    __builtin_va_info(&arguments);
    messageLength = vsprintf(lbl_80312D50, format, arguments);
    messageLength += sprintf(lbl_80312D50 + messageLength, diagnosticFormats, file, line);
    messageLength += sprintf(lbl_80312D50 + messageLength, diagnosticFormats + 0x18);
    for (stackFrameCount = 0, stackFrame = OSGetStackPointer();
         stackFrame != 0 && (u32)stackFrame != 0xFFFFFFFF && stackFrameCount++ < 16;
         stackFrame = stackFrame->backChain) {
        messageLength += sprintf(lbl_80312D50 + messageLength, diagnosticFormats + 0x3C,
                          stackFrame, stackFrame->backChain, stackFrame->savedLinkRegister);
    }
    OSFatal(foreground, background, lbl_80312D50);
}

#pragma dont_inline on
void mainClearBssRanges(void)
{
    mainBssClearCursor = lbl_80302A00;
    mainBssClearRemainingBytes = lbl_8031693C - lbl_80302A00;
    while (mainBssClearRemainingBytes-- != 0) {
        *mainBssClearCursor++ = 0;
    }
    mainBssClearCursor = lbl_80346A80;
    mainBssClearRemainingBytes = ArenaEnd - lbl_80346A80;
    while (mainBssClearRemainingBytes-- != 0) {
        *mainBssClearCursor++ = 0;
    }
    mainBssClearCursor = lbl_8034D460;
    mainBssClearRemainingBytes = lbl_8034D484 - lbl_8034D460;
    while (mainBssClearRemainingBytes-- != 0) {
        *mainBssClearCursor++ = 0;
    }
}
#pragma dont_inline off

s32 mainIsFrameLoopRunning(void)
{
    return mainRunFrameLoop;
}

void gfxClearDepthBuffer(void)
{
    f32 width, height, zero;
    mainScreenVertex *vertices;
    GXSetColorUpdate(0);
    GXSetAlphaUpdate(0);
    GXSetZMode(1, 7, 1);
    lbl_80308DF0[0].y = zero = mainFloatZero;
    height = lbl_80345878.unk2C;
    vertices = lbl_80308DF0;
    width = lbl_80345878.unk28;
    vertices[0].x = zero;
    vertices[0].z = zero;
    vertices[0].color = 0xFFFFFFFF;
    vertices[1].x = zero;
    vertices[1].y = height;
    vertices[1].z = zero;
    vertices[1].color = 0xFFFFFFFF;
    vertices[2].x = width;
    vertices[2].y = zero;
    vertices[2].z = zero;
    vertices[2].color = 0xFFFFFFFF;
    vertices[3].x = width;
    vertices[3].y = height;
    vertices[3].z = zero;
    vertices[3].color = 0xFFFFFFFF;
    fn_80290ED4(lbl_80308DF0, 4, 0);
    GXSetZMode(1, 3, 1);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(1);
}

f32 priorityToDepth(f32 priority)
{
    if (priority > mainMaximumPriority) {
        priority = mainMaximumPriority;
    }
    if (priority < mainMinimumPriority) {
        debugPrintf(mainPriorityDiagnosticAndPlayerPath, priority);
    }
    return lbl_80347F28 - ((mainFloatOne + priority) / mainMinimumPriority) *
                         (lbl_80347F28 - lbl_80347F2C);
}

/* [V] The reference saves the variadic registers but has no logging body. */
#pragma dont_inline on
void debugPrintf(const char *format, ...)
{
}
#pragma dont_inline off

void mainSetMode(s32 mode)
{
    lbl_803475CC = mode;
    lbl_80311AD4[mode] = 0;
}

/* NON_MATCHING: mainInitGameSubsystems - Clock and state-base scratch registers differ after temporary, chained-store and scheduling probes; initialization order, masks and callback registration agree. */
void mainInitGameSubsystems(void)
{
    u32 tickSample;
    lbl_803475D8 = 0;
    lbl_80347470 = 0;
    mainResetButtonFlags = 0;
    mainResetChordStartTick = 0;
    mainDeferredResetRequested = 0;
    mainResetRequested = 0;
    memInitTracking();
    taskInitCompactRootList();
    soundSystemInit();
    texResetTextureStorage(0x400);
    padInitInputDefaults();
    fn_801C78B4();
    cameraInitDefaults();
    lightInitDefaults();
    matrixStackReset();
    gfxResetDrawState();
    actorDrawInitDefaults();
    fn_801C8B18();
    lbl_803475C0 = 0;
    lbl_803475BC = 0;
    lbl_803475B8 = 0;
    tickSample = OSGetTick();
    lbl_803475C8 = tickSample;
    tickSample /= (*(volatile u32 *)0x800000F8 / 4) / 1000;
    lbl_80347578 = 0;
    lbl_80310B3C.unk88 &= ~0x10;
    lbl_80347488 = mainFloatMax;
    lbl_803475B0 = 0;
    lbl_80347280 = 0;
    lbl_803473A4 = 0;
    lbl_803475B4 = 2;
    lbl_803475C8 = lbl_803475C4 = tickSample;
    lbl_80310B3C.unk88 |= 0x20;
    scptClearSavedVariables();
    mainInitPartyAndSprites();
    fn_802938C0(mainNoopObjectCallback);
    mainInitPlayTimeAlarm();
    textResetDrawStateAndQueue();
}

void mainNoopObjectCallback(void)
{
}

/* NON_MATCHING: mainPollResetRequest - Diagnostic-base addressing and register allocation differ after branch, pool, inline and scheduling probes; disc, deferred reset, held-button and terminal reset paths were reviewed. */
void mainPollResetRequest(s32 allowRestart)
{
    s32 resetAction = 0;
    BOOL discPresent = DVDCheckDisk();
    if (mainDeferredResetRequested != 0) {
        mainResetRequested = 1;
    } else {
        mainResetRequested = 0;
        if (mainResetChordLatched != 0 && lbl_80311A60[0]->unk0 != 0x1600) {
            mainResetChordLatched = 0;
        }
        if (lbl_80347470 != 0) {
            mainResetRequested = 1;
        } else if ((mainResetButtonFlags & 2) && lbl_803475D0 == 0) {
            mainResetRequested = 1;
        } else if (mainResetChordLatched == 0) {
            UnkControllerState *controller = lbl_80311A60[0];
            if (controller->unk0 == 0x1600 && *(s16 *)&controller->unk18[0] == 0 &&
                *(s16 *)&controller->unk18[2] == 0) {
                if (mainResetChordStartTick == 0) {
                    mainResetChordStartTick = OSGetTick();
                } else if ((OSGetTick() - mainResetChordStartTick) /
                           ((*(volatile u32 *)0x800000F8 / 4) / 1000) >= 500) {
                    mainResetRequested = 1;
                }
            } else {
                mainResetChordStartTick = 0;
            }
        }
    }
    if (mainResetRequested != 0) {
        if (allowRestart != 0) {
            if (lbl_803475D0 != 0) {
                mainDeferredResetRequested = 1;
            } else {
                sndStopAllSequencesAndStreams();
                if (discPresent == 0 || dvdGetDriveErrorIndex() != -1) {
                    resetAction = 1;
                } else {
                    resetAction = 2;
                }
            }
        } else if (discPresent == 0) {
            resetAction = 1;
        }
    }
    if (resetAction == 1) {
        mainRunFrameLoop = 0;
        mainRunRestartLoop = 0;
        mainShutdownSystem();
        if (lbl_803475AC != 0) {
            OSReport(mainSoundBankAndHardwareResetMessages + 0x14, discPresent ? mainEmptyString : mainSoundBankAndHardwareResetMessages + 0x30);
            OSReport(mainResetMessages, mainSourceFilename, 0x6F8);
        }
        OSResetSystem(1, 0, 0);
        for (;;) {}
    } else if (resetAction == 2) {
        lbl_803475DC = 0;
        lbl_803475D8 = 1;
        mainResetChordLatched = 1;
        mainDeferredResetRequested = 0;
        mainResetButtonFlags = 0;
        mainRunRestartLoop = 1;
        mainRunFrameLoop = 0;
        if (lbl_803475AC != 0) {
            OSReport(mainResetMessages + 0x20);
        }
    }
}

void resetButtonUpdate(void)
{
    BOOL pressed = OSGetResetButtonState();
    if (mainResetButtonFlags & 1) {
        if (pressed == 0) {
            mainResetButtonFlags &= ~1;
            mainResetButtonFlags |= 2;
        }
    } else if (pressed != 0) {
        mainResetButtonFlags |= 1;
        if (lbl_803475AC != 0) {
            OSReport(mainResetButtonMessage);
        }
    }
}

#pragma dont_inline on
void mainUpdateMode(void)
{
    switch (lbl_803475CC) {
    case 0:
        mainInitGameSubsystems();
        lbl_803475CC = 2;
        lbl_80311AD4[2] = 0;
        break;
    case 2:
        lbl_803474E0 = 1;
        sndLoadBank(mainStartupSoundPath);
        sndOutputMode(OSGetSoundMode() == 1);
        sndLoadBank(mainSoundBankAndHardwareResetMessages);
        if (lbl_803475D4 == 0) {
            lbl_80311AC0.unk0 = 2;
            lbl_80311AC0.unk4 = 2;
            lbl_80311AC0.unk8 = 0x61;
        }
        lbl_803475CC = 3;
        lbl_80311AD4[3] = 0;
        break;
    case 3:
        padSelectConnectedChannel();
        titleUpdateMode();
        break;
    case 6:
        mapUpdateFieldMode();
        break;
    case 7:
        bUpdateMode();
        scptSetSystemVar15(10000);
        lbl_803475B0 = 1;
        break;
    case 9:
        endingStaffRollUpdate();
        break;
    }
    fioUpdate();
    if (lbl_803474E0 == 1) {
        sndUpdate();
    }
    lbl_803475C0++;
}
#pragma dont_inline off

/* [V] The callback duplicates resetButtonUpdate and ignores the retrace argument. */
void mainPostRetraceResetButtonCallback(u32 retraceCount)
{
    BOOL pressed = OSGetResetButtonState();
    if (mainResetButtonFlags & 1) {
        if (pressed == 0) {
            mainResetButtonFlags &= ~1;
            mainResetButtonFlags |= 2;
        }
    } else if (pressed != 0) {
        mainResetButtonFlags |= 1;
        if (lbl_803475AC != 0) {
            OSReport(mainResetButtonMessage);
        }
    }
}

#pragma dont_inline on
void gfxEndFrame(void)
{
    lbl_803475C8 = OSGetTick();
    lbl_803475C8 /= *(volatile u32 *)0x800000F8 / 4;
    if (lbl_803475C8 - lbl_803475C4 >= 500000) {
        lbl_803475C4 = lbl_803475C8;
        lbl_803475B8 = (lbl_803475C0 - lbl_803475BC) * 2;
        lbl_803475BC = lbl_803475C0;
    }
    GXCopyDisp(mainDrawFramebuffer, 1);
    gpCheckWaitDrawSyncOrAbortFrame();
    fn_801C62D8();
    do {
        akFioUpdateAsyncReads(0);
    } while (VIGetRetraceCount() - mainFrameStartRetrace < 1);
    if (mainUnblankOnNextFrame != 0) {
        VISetBlack(0);
        mainUnblankOnNextFrame = 0;
    }
    VISetNextFrameBuffer(mainDrawFramebuffer);
    VIFlush();
    fn_80296F48();
    VIWaitForRetrace();
    mainDrawFramebuffer = mainDrawFramebuffer == mainFramebufferA ? mainFramebufferB : mainFramebufferA;
}
#pragma dont_inline off

#pragma dont_inline on
void mainShutdownSystem(void)
{
    gfxEndFrame();
    VISetBlack(1);
    VIFlush();
    VIWaitForRetrace();
    cameraResetTaskState();
    mainFreeSpriteCommands();
    fn_801CAE90();
    texFreeNameCache();
    drawQueueFreeBuffers();
    memResetTracking();
    fontFreeBuffers();
    fn_80299058();
    mainCancelPlayTimeAlarm();
    memdrvReleaseResources();
    padStopMotorAndRecalibrate();
    audioShutdown();
    if (lbl_803475E4 != 0) OSFreeToHeap(__OSCurrHeap, lbl_803475E4);
    if (lbl_803475EC != 0) OSFreeToHeap(__OSCurrHeap, lbl_803475EC);
    if (lbl_803475E8 != 0) OSFreeToHeap(__OSCurrHeap, lbl_803475E8);
    if (lbl_803475F0 != 0) OSFreeToHeap(__OSCurrHeap, lbl_803475F0);
    if (lbl_803475F4 != 0) OSFreeToHeap(__OSCurrHeap, lbl_803475F4);
    OSDestroyHeap(mainGeneralHeap);
    OSDestroyHeap(mainFontAndTextureHeap);
    OSDestroyHeap(mainSoundGroupHeap);
    OSDestroyHeap(mainNinjaAndFallbackHeap);
    OSDestroyHeap(mainFileHeap);
    if (lbl_803475AC != 0) {
        OSReport(mainExitMessageFormat, mainRunRestartLoop ? mainRestartLabel : mainShutdownLabel,
                 mainSourceFilename, 0x4BA);
    }
}
#pragma dont_inline off

#define MAIN_ALIGN32(p) ((u8 *)(((u32)(p) + 31) & ~31))
/* [V] GC/1.3.2 leaves a declared __mtspr call unresolved (build/main_spr.c).
 * These four hardware writes set the GQR halfwords; the startup logic is C. */
#define MAIN_SET_GQR(reg, type) \
    asm { li r3, type; oris r3, r3, type; mtspr reg, r3 }

#pragma dont_inline on
/* NON_MATCHING: mainInitSystem - The final eleven-word clear has different entry checks and store scheduling after chained initializers, for/while, split-local and inline probes; all allocation, failure, hardware setup and restart paths agree. */
s32 mainInitSystem(void)
{
    s32 firstBoot = lbl_803475DC;
    s32 resetChordLatched;
    s32 freeHeapBytes;
    s32 index;
    mainRgbaColor clearColor;

    if (firstBoot != 0) {
        OSInit();
        DVDInit();
        VIInit();
        CARDInit();
        MAIN_SET_GQR(914, 4);
        MAIN_SET_GQR(915, 5);
        MAIN_SET_GQR(916, 6);
        MAIN_SET_GQR(917, 7);
        mainInitialArenaLo = OSGetArenaLo();
        mainInitialArenaHi = OSGetArenaHi();
        if (OSGetPhysicalMemSize() > 0x1800000 &&
            OSGetConsoleSimulatedMemSize() > 0x1800000) {
            mainInitialArenaHi -= 0x1800000;
        }
    } else {
        resetChordLatched = mainResetChordLatched;
        aramSaveCacheMetadata();
        mainClearBssRanges();
        aramRestoreCacheMetadata();
        lbl_803475DC = firstBoot;
        mainResetChordLatched = resetChordLatched;
    }
    lbl_803475AC = OSGetPhysicalMemSize() != 0x1800000;
    padInitInputBuffers();
    videoConfigureForTvFormat();
    mainArenaLo = mainInitialArenaLo;
    mainArenaHi = mainInitialArenaHi;
    mainFramebufferA = MAIN_ALIGN32(mainArenaLo);
    mainFramebufferB = MAIN_ALIGN32((u8 *)mainFramebufferA + 0xA5000);
    mainDrawFramebuffer = mainFramebufferB;
    mainArenaLo = MAIN_ALIGN32((u8 *)mainFramebufferB + 0xA5000);
    OSSetArenaLo(mainArenaLo);
    mainGxFifoBuffer = MAIN_ALIGN32(mainArenaLo);
    mainArenaLo = MAIN_ALIGN32((u8 *)mainGxFifoBuffer + 0x40000);
    OSSetArenaLo(mainArenaLo);
    mainArenaLo = OSInitAlloc(mainArenaLo, mainArenaHi, 5);
    OSSetArenaLo(mainArenaLo);
    mainFileHeap = OSCreateHeap(mainArenaLo, mainArenaLo + 0x180000);
    mainArenaLo = MAIN_ALIGN32(mainArenaLo + 0x180000);
    OSSetArenaLo(mainArenaLo);
    mainNinjaAndFallbackHeap = OSCreateHeap(mainArenaLo, mainArenaLo + 0x600000);
    mainArenaLo = MAIN_ALIGN32(mainArenaLo + 0x600000);
    OSSetArenaLo(mainArenaLo);
    mainSoundGroupHeap = OSCreateHeap(mainArenaLo, mainArenaLo + 0x64000);
    mainArenaLo = MAIN_ALIGN32(mainArenaLo + 0x64000);
    OSSetArenaLo(mainArenaLo);
    mainFontAndTextureHeap = OSCreateHeap(mainArenaLo, mainArenaLo + 0x70000);
    mainArenaLo = MAIN_ALIGN32(mainArenaLo + 0x70000);
    OSSetArenaLo(mainArenaLo);
    mainGeneralHeap = OSCreateHeap(mainArenaLo, mainArenaHi);
    OSSetCurrentHeap(mainGeneralHeap);
    OSSetArenaLo(mainArenaHi);
    lbl_803475F4 = OSAllocFromHeapClear(__OSCurrHeap, 0x1000);
    lbl_803475F0 = OSAllocFromHeapClear(__OSCurrHeap, 0x80000);
    lbl_803475EC = OSAllocFromHeapClear(__OSCurrHeap, 0x6000);
    lbl_803475E8 = OSAllocFromHeapClear(__OSCurrHeap, 0x12000);
    lbl_803475E4 = OSAllocFromHeapClear(__OSCurrHeap, 0x70000);
    if (lbl_803475F4 == 0 || lbl_803475F0 == 0 || lbl_803475EC == 0 ||
        lbl_803475E8 == 0 || lbl_803475E4 == 0) {
        return 0;
    }
    GXInit(mainGxFifoBuffer, 0x40000);
    gxApplyRenderMode();
    index = 0;
    if (mainRenderMode->aa != 0) index = 2;
    GXSetPixelFmt(index, 0);
    GXSetFieldMode(mainRenderMode->field_rendering,
                   mainRenderMode->xfbHeight < mainRenderMode->viHeight ? 1 : 0);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetZMode(1, 3, 1);
    GXSetColorUpdate(1);
    clearColor = mainInitialClearColors[0];
    GXSetCopyClear(clearColor, 0xFFFFFF);
    GXCopyDisp(mainDrawFramebuffer, 1);
    GXSetDispCopyGamma(0);
    viSetNextFrameBufferAndWait();
    VISetPostRetraceCallback(mainPostRetraceResetButtonCallback);
    gpCheckInit();
    gpSetFifoLimits(0x3C000, 0x10000);
    fn_802970A0(mainRenderMode, mainNinjaAndFallbackHeap, 0x600000);
    njInitMatrix(lbl_803475F4, 0x40);
    fn_80288F90(lbl_803475F0, 0x8000);
    fn_802A8FA0(lbl_803475E4);
    fn_80296EEC(1, 3, 1);
    njSetAspect(mainHorizontalAspectScale, mainFloatOne);
    fn_80299078(lbl_803475EC, 0x400, lbl_803475E8, 0x400);
    fn_80288F4C(mainSkinWeightScale);
    fn_802947CC(1);
    texInitLodBiasCallback();
    fn_80296C00(0, 0, 0);
    fn_8028BAC8();
    freeHeapBytes = OSCheckHeap(mainGeneralHeap);
    if (freeHeapBytes == -1) {
        debugPrintf(mainHeapCheckFailureMessage);
    }
    mainInitialHeapFreeBytes = freeHeapBytes;
    lbl_80347554 = 0;
    lbl_80347558 = 0;
    lbl_80347688 = 0;
    lbl_80347680 = 0;
    fontInitRomFont();
    fadeClearQueue();
    fn_801CAE94();
    mainUnblankOnNextFrame = 1;
    drawQueueAllocateBuffers();
    drawInitializeCaptureLists();
    drawQueueEnable();
    effFadeWipeResetOverlay();
    lbl_803475CC = 0;
    for (index = 0; index < 11; index++) {
        lbl_80311AD4[index] = 0;
    }
    titleResetModeState();
    return 1;
}
#pragma dont_inline off

/* [V] The compiler emits the unsigned-to-float conversion bias while compiling
 * main, between this part of the pool and the trailing constants below. */
MAIN_SDATA2 const mainRgbaColor mainPanicBackgroundColor = {0, 0, 255, 0};
MAIN_SDATA2 const mainRgbaColor mainPanicForegroundColor = {255, 255, 255, 0};
MAIN_SDATA2 const f32 mainFloatZero = 0.0f;
MAIN_SDATA2 const f32 mainMaximumPriority = -1.0f;
MAIN_SDATA2 const f32 mainMinimumPriority = -65535.0f;
MAIN_SDATA2 const f32 mainFloatOne = 1.0f;
MAIN_SDATA2 const f32 mainFloatMax = 3.4028234663852886e38f;
MAIN_SDATA2 const char mainEmptyString[4] = "";
MAIN_SDATA2 const char mainSourceFilename[7] = "main.c";

/* NON_MATCHING: main - Two scratch floating-point register operands differ after native-cast, union, constant-qualifier and local-order probes; complete frame, restart, initialization-failure and terminal paths were reviewed. */
void main(void)
{
    s32 cornerIndex, hasTranslucentCorners;
    gxRenderMode *renderMode;
    lbl_803475DC = 1;
    lbl_803475D8 = 0;
    lbl_803475D0 = 0;
    mainRunRestartLoop = 1;
    while (mainRunRestartLoop != 0) {
        mainRunFrameLoop = mainInitSystem();
        while (mainRunFrameLoop != 0) {
            mainFrameStartRetrace = VIGetRetraceCount();
            gpCheckBeginFrame();
            fn_80296F6C(0);
            renderMode = mainRenderMode;
            if (renderMode->field_rendering != 0) {
                u32 nextField = VIGetNextField();
                /* [V] Explicit loads reuse the owned constants instead of
                 * emitting duplicate zero/one literals after their definitions. */
                f32 zero = *(const volatile f32 *)&mainFloatZero;
                f32 one = *(const volatile f32 *)&mainFloatOne;
                GXSetViewportJitter(zero, zero, renderMode->fbWidth, renderMode->efbHeight,
                                    zero, one, nextField);
            }
            hasTranslucentCorners = 0;
            fn_80296C00(0, 0, 0);
            for (cornerIndex = 0; cornerIndex < 4; cornerIndex++) {
                mainBackgroundQuad[cornerIndex].color = lbl_80312D40[cornerIndex];
                if ((lbl_80312D40[cornerIndex] & 0xFF000000) != 0xFF000000) {
                    hasTranslucentCorners = 1;
                }
            }
            fn_80290ED4(mainBackgroundQuad, 4, hasTranslucentCorners);
            padUpdateControllerState();
            padUpdateInputState();
            padUpdateButtonRepeat();
            mainPollResetRequest(1);
            if (lbl_803475D8 != 0) {
                continue;
            }
            drawQueueBeginFrame(1);
            mainUpdateMode();
            drawQueueRenderAll(1);
#ifdef PORT_GUEST
            if (lbl_803475CC == 6 && port_naval_scene()) navalDrawPlates();
#endif
            if (lbl_803475CC == 6 && lbl_8030CEA0.unkC64 < mainOverlayDepthThreshold[0]) {
                scptDrawFadeOverlay();
            }
            if (lbl_80347490 != 0) {
                msgWindowDrawPending();
                textDrawQueuedEntries();
                if (lbl_803475CC == 6) mapRunPendingCallbackOnce();
                effFadeWipeUpdateAndDraw();
            } else {
                if (lbl_803475CC == 6) mapRunPendingCallbackOnce();
                effFadeWipeUpdateAndDraw();
                msgWindowDrawPending();
                textDrawQueuedEntries();
            }
            if (lbl_803475CC == 6 && lbl_8030CEA0.unkC64 >= mainOverlayDepthThreshold[0]) {
                scptDrawFadeOverlay();
            }
            fadeDrawQueued();
            fioUpdateDriveStatus();
            if (dvdGetDriveErrorIndex() != -1) sysRunErrorScreen();
            gfxEndFrame();
        }
        mainShutdownSystem();
    }
    if (lbl_803475AC != 0) {
        OSReport(mainResetMessages, mainSourceFilename, 0x242);
    }
    OSResetSystem(1, 0, 0);
    for (;;) {}
}

/* [V] Trailing small constants, following main's compiler-generated bias. */
MAIN_SDATA2 const char mainRestartLabel[8] = "Restart";
MAIN_SDATA2 const f32 mainHorizontalAspectScale = 1.1f;
MAIN_SDATA2 const f32 mainSkinWeightScale = 0.003921569f;
MAIN_SDATA2 const f32 mainOverlayDepthThreshold[2] = {-1.023f, 0.0f};

#pragma section sconst_type ".sdata2" ".sbss2"
__declspec(section ".sdata2") const mainRgbaColor mainInitialClearColors[2];
