#ifndef GAME_SYSTEM_MAIN_H
#define GAME_SYSTEM_MAIN_H

#include "types.h"
#include "game/graphics/gp_check.h"

/* [V] Four 0x10-byte records passed to fn_80290ED4; main replaces +0xC.
 * [I] Field names and types describe the observed accesses only. */
typedef struct mainScreenVertex {
    f32 x, y, z;
    u32 color;
} mainScreenVertex;

typedef struct mainRgbaColor {
    u8 red, green, blue, alpha;
} mainRgbaColor;

/* [V] OS stack back-chain and saved return address read by OSPanic. */
typedef struct mainStackFrame {
    struct mainStackFrame *backChain;
    u32 savedLinkRegister;
} mainStackFrame;

void OSPanic(const char *, s32, const char *, ...);
void mainClearBssRanges(void);
s32 mainIsFrameLoopRunning(void);
void gfxClearDepthBuffer(void);
f32 priorityToDepth(f32);
void debugPrintf(const char *, ...);
void mainSetMode(s32);
void mainInitGameSubsystems(void);
void mainNoopObjectCallback(void);
void mainPollResetRequest(s32);
void resetButtonUpdate(void);
void mainUpdateMode(void);
void mainPostRetraceResetButtonCallback(u32);
void gfxEndFrame(void);
void mainShutdownSystem(void);
s32 mainInitSystem(void);
void main(void);

extern s32 mainResetChordLatched, mainResetRequested;
extern u32 mainBssClearRemainingBytes;
extern u8 *mainBssClearCursor;
extern s32 lbl_80347680, mainInitialHeapFreeBytes, lbl_80347688;
extern u32 mainFrameStartRetrace;
extern u8 mainUnblankOnNextFrame;
extern s32 mainGeneralHeap, mainFontAndTextureHeap, mainSoundGroupHeap;
extern s32 mainNinjaAndFallbackHeap, mainFileHeap;
extern void *mainGxFifoBuffer;
extern u8 *mainArenaLo, *mainArenaHi;
extern u8 *mainInitialArenaHi, *mainInitialArenaLo;
extern s32 mainDeferredResetRequested;
extern u32 mainResetChordStartTick, mainResetButtonFlags;
extern s32 mainRunFrameLoop, mainRunRestartLoop;
extern mainScreenVertex mainBackgroundQuad[4];

#endif
