#include "game/graphics/draw_submission.h"

/* [V] Original calls retain these public entry points out of line. */
#pragma dont_inline on

extern DrawScene lbl_80311AC0;
extern DrawWorldFlags lbl_80310B3C;
extern DrawQueueNode *lbl_80308CB8[10];
extern DrawRegion lbl_80308CE0;
extern void *lbl_80308CF0[64];
extern const DrawErrorLine lbl_802F60E8[][3];
extern f32 lbl_80345850[];
extern u8 lbl_80346820;
extern f32 lbl_80346828, lbl_8034682C;
extern s32 lbl_80346A50, lbl_803475CC, lbl_803475D8;
extern u32 mainGeneralHeap, mainFontAndTextureHeap, mainSoundGroupHeap, mainNinjaAndFallbackHeap, mainFileHeap;
extern u8 *mainDrawFramebuffer;
extern const char lbl_8034BD54[4];
extern const f32 lbl_8034BD58, lbl_8034BD60, lbl_8034BD64, lbl_8034BD68;
extern const f32 lbl_8034BD6C, lbl_8034BD70, lbl_8034BD74;

/* [V] State extents checked against the original .sbss and strict objdiff.
 * Numeric literals and the normal drive-status switch reproduce the assigned
 * .sdata2/.data. Private BSS, message text, tables and later literals are external.
 */
s32 drawQueueAllocated;
s32 drawQueueEnabled;
s32 drawQueuePeakBytesUsed;
s32 drawQueueSortOverride;
u32 drawQueueBufferCapacity;
s32 drawQueueRecordingStarted;
u32 drawOverrideFlags;
u32 drawDefaultFlags;
u32 drawPendingOperation;
#ifdef PORT_GUEST
s32 port_sky_repeated_draw;
#endif
DrawObject *drawPendingModel;
DrawObject *drawPendingObject;
void *drawPendingMotion;
void *drawPendingShapeMotion;
void *drawPendingMotionLink;
void *drawPendingShapeMotionLink;
f32 drawPendingFrameOrBlendRate;
u32 drawPendingFlags;
s32 drawSceneClipOverride;
u32 drawQueueLayerCount;
s16 drawQueuePeakNodesUsed;
s16 drawQueueNodesUsed;
u32 drawQueueBytesUsed;
u8 *drawQueueWritePointer;
DrawQueueNode *drawQueueNodePool;
u8 *drawQueueBufferBase;
dvdMediaChangeLatch dvdMediaChangeState;
s32 lbl_80347270;
s32 drawCaptureListCount;

extern void *memset(void *, s32, u32);
extern void GXFlush(void), GXResetWriteGatherPipe(void), GXDrawDone(void);
extern s32 DVDGetDriveStatus(void);
extern void OSResetSystem(s32, u32, s32);
extern void OSDestroyHeap(u32), OSFreeToHeap(u32, void *);
extern void *OSAllocFromHeapClear(u32, u32);
extern void drawScreenQuadStrip(void *, s32, s32, f32);
extern void fogDisableForDraw(void), fogApplyCurrentSettings(void);
extern void akFioGetDvdStatus(void), fioUpdateDriveStatus(void), padUpdateButtonRepeat(void);
extern void drawStateApplyFog(void), drawStateApplyCurrent(void), fn_801CAE90(void);
extern void padRumbleStop(s32), padUpdateControllerState(void), padStopMotorAndRecalibrate(void), padUpdateInputState(void);
extern void njSetBackColor(u32, u32, u32), gfxClearDepthBuffer(void), mainPollResetRequest(s32), gfxEndFrame(void);
extern s32 mainIsFrameLoopRunning(void);
extern void textDrawQueuedEntries(void);
extern void *textQueueString(s16, s16, const char *);
extern void textSetPriority(f32), textSetColor(u32), textPopColor(s32), textPushColor(void);
extern f32 textGetPriority(void);
extern void sndStopAllSequencesAndStreams(void), sndQuit(void);
extern void modelDrawTwoPointLitTree(DrawObject *);
extern void fn_80286EE8(void), fn_8028B498(void);
extern void fn_80288C28(s32, f32, f32);
extern void fn_8028A418(DrawColorVertex *, s32, s32);
extern void fn_8028A8C0(DrawTextureVertex *, s32, s32);
extern void fn_80290ED4(DrawColorVertex *, s32, s32);
extern void fn_80291064(DrawTextureVertex *, s32, s32);
extern void fn_80290A60(s32, const char *, ...);
extern void njCalcPoint(void *, const DrawVec3 *, DrawVec3 *);
extern void njScale(void *, f32, f32, f32);
extern void njPopMatrixEx(void), njPushMatrixEx(void);
extern void fn_80296EEC(s32, s32, s32);
extern void fn_80298FE4(s32), fn_80299040(DrawTextureList *);
extern void njClipZ(f32, f32);
extern void fn_8029CEA4(s32, s32), fn_8029CFF8(s32), fn_802A8F40(s32);
extern void fn_8029CE6C(s32, s32, s32, s32, s32, s32);
extern void fn_802A8AE4(void *);
extern u32 fn_802A8BA4(void);
extern void fn_802A8D64(void *, u32, s32), fn_802A8E50(void *, u32, s32);
extern void fn_802AAE5C(DrawStreams *, s32, u32), fn_802AA2F0(DrawStreams *, s32, u32);
extern void fn_802AB460(f32, f32, f32), fn_802AB608(void);
extern void fn_802AC160(void *, void *, s32), fn_802AC2EC(s32), fn_802AC2F4(DrawObject *);
extern void fn_802890A4(DrawObject *);
extern void fn_802873BC(DrawObject *);
extern void fn_80287C14(DrawObject *);
extern void fn_8028AB48(DrawObject *);
extern void fn_80288FC8(DrawObject *);
extern void fn_802872D4(DrawObject *);
extern void fn_80287B38(DrawObject *);
extern void fn_8028AA60(DrawObject *);
extern void fn_80292C74(DrawObject *, void *, f32);
extern void fn_80292D88(DrawObject *, void *, f32);
extern void fn_80293310(DrawObject *, void *, f32);
extern void fn_80293424(DrawObject *, void *, f32);
extern void fn_80292EA8(DrawObject *, void *, f32);
extern void fn_80292FBC(DrawObject *, void *, f32);
extern void fn_802930DC(DrawObject *, void *, f32);
extern void fn_802931F0(DrawObject *, void *, f32);
extern void njDrawMotionShapeMode1(DrawObject *, void *, void *, f32);
extern void njDrawMotionShapeMode0(DrawObject *, void *, void *, f32);
extern void njDrawMotionShapeMode2(DrawObject *, void *, void *, f32);
extern void njDrawMotionShapeMode4(DrawObject *, void *, void *, f32);
extern void njDrawMotionShapeLinksMode1(DrawObject *, void *, void *, f32);
extern void njDrawMotionShapeLinksMode0(DrawObject *, void *, void *, f32);
extern void njDrawMotionShapeLinksMode2(DrawObject *, void *, void *, f32);
extern void njDrawMotionShapeLinksMode4(DrawObject *, void *, void *, f32);

/* NON_MATCHING: drawSubmitPolygonStreams - pass 1: Indexed position accumulation and signed texture selection allocate different registers; call and flag paths reviewed. */
void drawSubmitPolygonStreams(DrawStreams *streams, s32 vertexCount, u32 primitiveFlags, u32 submissionFlags, DrawTextureList *textureList, s16 textureIndex) {
    s32 vertexIndex;
    f32 depthSum;
    f32 sortDepth;
    s32 effectiveFlags;
    s16 selectedTextureIndex1;
    s16 selectedTextureIndex2;
    s16 selectedTextureIndex3;
    s16 selectedTextureIndex4;
    s16 selectedTextureIndex5;
    u32 remainingBytes1;
    u32 remainingBytes2;
    u32 remainingBytes3;
    u32 textureCount1;
    u32 textureCount2;
    u32 textureCount3;
    u32 textureCount4;
    u32 textureCount5;
    void *listBuffer1;
    void *listBuffer2;
    void *listBuffer3;

    effectiveFlags = submissionFlags;
    if (vertexCount > 0) {
        if (!(effectiveFlags & 0x800000)) {
            depthSum = 0.0f;
            for (vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex) {
                depthSum += streams->positions[vertexIndex].z;
            }
            sortDepth = depthSum / (f32) vertexCount;
        } else {
            sortDepth = streams->positions[0].z;
        }
        if ((lbl_80311AC0.number < 0x1F4) || (lbl_80311AC0.number > 0x257)) {
            effectiveFlags |= 0x1000;
        }
        if (((s32) drawQueueEnabled != 0) && (effectiveFlags & 0x1000)) {
            if (primitiveFlags & 0x40) {
                if (effectiveFlags & 0x8000) {
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        remainingBytes2 = drawQueueBufferCapacity - drawQueueBytesUsed;
                        listBuffer3 = drawQueueWritePointer;
                        if ((s32) lbl_803475D8 != 0) {
                            listBuffer3 = 0;
                        }
                        if (listBuffer3 != 0) {
                            GXFlush();
                            if ((s32) drawQueueRecordingStarted == 0) {
                                fn_802A8E50(listBuffer3, drawQueueBufferCapacity, 3);
                                drawQueueRecordingStarted = 1;
                            } else {
                                fn_802A8D64(listBuffer3, remainingBytes2, 3);
                            }
                            GXResetWriteGatherPipe();
                        } else {
                            fn_802A8E50(listBuffer3, remainingBytes2, 3);
                        }
                        drawStateApplyFog();
                    }
                    fn_8029CEA4(0, 1);
                    fn_8029CE6C(6, (s32) lbl_80346820, 0, 6, (s32) lbl_80346820, 1);
                    drawStateApplyCurrent();
                    if (primitiveFlags & 0x80000000) {
                        selectedTextureIndex1 = textureIndex;
                        if (textureList != 0) {
                            fn_80299040(textureList);
                            textureCount1 = textureList->count;
                            if (textureCount1 <= (u16) textureIndex) {
                                selectedTextureIndex1 = (s16) (textureCount1 - 1);
                            }
                        }
                        fn_80298FE4((s32) selectedTextureIndex1);
                    }
                    fn_802AAE5C(streams, vertexCount, primitiveFlags);
                    fn_8029CEA4(0, 1);
                    fn_8029CE6C(4, 0, 0, 7, 0, 1);
                    fn_802A8F40(1);
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        drawQueueInsertDisplayList(1, 10000.0f + sortDepth);
                    }
                    fn_802A8F40(0);
                    return;
                }
                if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    remainingBytes1 = drawQueueBufferCapacity - drawQueueBytesUsed;
                    listBuffer2 = drawQueueWritePointer;
                    if ((s32) lbl_803475D8 != 0) {
                        listBuffer2 = 0;
                    }
                    if (listBuffer2 != 0) {
                        GXFlush();
                        if ((s32) drawQueueRecordingStarted == 0) {
                            fn_802A8E50(listBuffer2, drawQueueBufferCapacity, 3);
                            drawQueueRecordingStarted = 1;
                        } else {
                            fn_802A8D64(listBuffer2, remainingBytes1, 3);
                        }
                        GXResetWriteGatherPipe();
                    } else {
                        fn_802A8E50(listBuffer2, remainingBytes1, 3);
                    }
                    drawStateApplyFog();
                }
                if (effectiveFlags & 0x4000) {
                    fn_80296EEC(1, 3, 0);
                }
                drawStateApplyCurrent();
                if (primitiveFlags & 0x80000000) {
                    selectedTextureIndex2 = textureIndex;
                    if (textureList != 0) {
                        fn_80299040(textureList);
                        textureCount2 = textureList->count;
                        if (textureCount2 <= (u16) textureIndex) {
                            selectedTextureIndex2 = (s16) (textureCount2 - 1);
                        }
                    }
                    fn_80298FE4((s32) selectedTextureIndex2);
                }
                fn_802AAE5C(streams, vertexCount, primitiveFlags);
                fn_80296EEC(1, 3, 1);
                fn_802A8F40(1);
                if ((lbl_80311AC0.number >= 0x1F4) && (lbl_80311AC0.number <= 0x257)) {
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        drawQueueInsertDisplayList(7, 10000.0f + sortDepth);
                    }
                } else if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    drawQueueInsertDisplayList(8, 10000.0f + sortDepth);
                }
                fn_802A8F40(0);
                return;
            }
            if (effectiveFlags & 0x100) {
                if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    remainingBytes3 = drawQueueBufferCapacity - drawQueueBytesUsed;
                    listBuffer1 = drawQueueWritePointer;
                    if ((s32) lbl_803475D8 != 0) {
                        listBuffer1 = 0;
                    }
                    if (listBuffer1 != 0) {
                        GXFlush();
                        if ((s32) drawQueueRecordingStarted == 0) {
                            fn_802A8E50(listBuffer1, drawQueueBufferCapacity, 2);
                            drawQueueRecordingStarted = 1;
                        } else {
                            fn_802A8D64(listBuffer1, remainingBytes3, 2);
                        }
                        GXResetWriteGatherPipe();
                    } else {
                        fn_802A8E50(listBuffer1, remainingBytes3, 2);
                    }
                    drawStateApplyFog();
                }
                drawStateApplyCurrent();
                if (primitiveFlags & 0x80000000) {
                    selectedTextureIndex3 = textureIndex;
                    if (textureList != 0) {
                        fn_80299040(textureList);
                        textureCount3 = textureList->count;
                        if (textureCount3 <= (u16) textureIndex) {
                            selectedTextureIndex3 = (s16) (textureCount3 - 1);
                        }
                    }
                    fn_80298FE4((s32) selectedTextureIndex3);
                }
                fn_802AAE5C(streams, vertexCount, primitiveFlags);
                fn_802A8F40(1);
                if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    drawQueueInsertDisplayList(0, 10000.0f + sortDepth);
                }
                fn_802A8F40(0);
                return;
            }
            drawStateApplyCurrent();
            if (primitiveFlags & 0x80000000) {
                selectedTextureIndex4 = textureIndex;
                if (textureList != 0) {
                    fn_80299040(textureList);
                    textureCount4 = textureList->count;
                    if (textureCount4 <= (u16) textureIndex) {
                        selectedTextureIndex4 = (s16) (textureCount4 - 1);
                    }
                }
                fn_80298FE4((s32) selectedTextureIndex4);
            }
            fn_802AAE5C(streams, vertexCount, primitiveFlags);
            return;
        }
        drawStateApplyCurrent();
        if (primitiveFlags & 0x80000000) {
            selectedTextureIndex5 = textureIndex;
            if (textureList != 0) {
                fn_80299040(textureList);
                textureCount5 = textureList->count;
                if (textureCount5 <= (u16) textureIndex) {
                    selectedTextureIndex5 = (s16) (textureCount5 - 1);
                }
            }
            fn_80298FE4((s32) selectedTextureIndex5);
        }
        fn_802AAE5C(streams, vertexCount, primitiveFlags);
    }
}

/* NON_MATCHING: drawSubmitQuadStrip - pass 2: Three-minute permuter and three local probes improve word-sized texture-index storage; display-list registers and byte comparison still differ. */
void drawSubmitQuadStrip(void *packet, s32 vertexCount, s32 textured, DrawTextureList *textureList, s16 requestedTextureIndex, u32 submissionFlags, f32 depth) {
    s32 specialStateEnabled;
    s32 useScenePass;
    /* Separate word slots retain the selected index and the final call argument. */
    s32 textureIndex[2];
    u32 remainingBytes1;
    u32 remainingBytes2;
    u32 textureCount1;
    u32 textureCount2;
    void *listBuffer1;
    void *listBuffer2;

    textureIndex[1] = requestedTextureIndex;
    if (vertexCount > 0) {
        specialStateEnabled = submissionFlags & 0x2000;
        if (specialStateEnabled != 0) {
            fn_8029CFF8(1);
        }
        if (((s32) drawQueueEnabled != 0) && (submissionFlags & 0x1000)) {
            if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                useScenePass = 0;
                if (((s32) lbl_803475CC == 6) && (lbl_80311AC0.number == 0x74) && (lbl_80311AC0.variant == 0x61)) {
                    useScenePass = 1;
                }
                if (useScenePass != 0) {
                    remainingBytes1 = drawQueueBufferCapacity - drawQueueBytesUsed;
                    listBuffer2 = drawQueueWritePointer;
                    if ((s32) lbl_803475D8 != 0) {
                        listBuffer2 = 0;
                    }
                    if (listBuffer2 != 0) {
                        GXFlush();
                        if ((s32) drawQueueRecordingStarted == 0) {
                            fn_802A8E50(listBuffer2, drawQueueBufferCapacity, 6);
                            drawQueueRecordingStarted = 1;
                        } else {
                            fn_802A8D64(listBuffer2, remainingBytes1, 6);
                        }
                        GXResetWriteGatherPipe();
                    } else {
                        fn_802A8E50(listBuffer2, remainingBytes1, 6);
                    }
                } else {
                    remainingBytes2 = drawQueueBufferCapacity - drawQueueBytesUsed;
                    listBuffer1 = drawQueueWritePointer;
                    if ((s32) lbl_803475D8 != 0) {
                        listBuffer1 = 0;
                    }
                    if (listBuffer1 != 0) {
                        GXFlush();
                        if ((s32) drawQueueRecordingStarted == 0) {
                            fn_802A8E50(listBuffer1, drawQueueBufferCapacity, 4);
                            drawQueueRecordingStarted = 1;
                        } else {
                            fn_802A8D64(listBuffer1, remainingBytes2, 4);
                        }
                        GXResetWriteGatherPipe();
                    } else {
                        fn_802A8E50(listBuffer1, remainingBytes2, 4);
                    }
                }
                drawStateApplyFog();
            }
            if (submissionFlags & 0x4000) {
                fn_80296EEC(1, 3, 0);
            }
            drawStateApplyCurrent();
            if (textured == 1) {
                if (textureList != 0) {
                    fn_80299040(textureList);
                    textureCount1 = textureList->count;
                    if (textureCount1 <= (u16) textureIndex[1]) {
                        textureIndex[1] = (s16) (textureCount1 - 1);
                    }
                }
                fn_80298FE4((s32) textureIndex[1]);
            }
            drawScreenQuadStrip(packet, vertexCount, textured, depth);
            fn_80296EEC(1, 3, 1);
            fn_802A8F40(1);
            if ((lbl_80311AC0.number >= 0x1F4) && (lbl_80311AC0.number <= 0x257)) {
                if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    drawQueueInsertDisplayList(8, 10000.0f + depth);
                }
            } else if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                drawQueueInsertDisplayList(7, 10000.0f + depth);
            }
            fn_802A8F40(0);
        } else {
            if (submissionFlags & 0x4000) {
                fn_80296EEC(1, 3, 0);
            }
            drawStateApplyCurrent();
            if (textured == 1) {
                if (textureList != 0) {
                    fn_80299040(textureList);
                    textureCount2 = textureList->count;
                    if (textureCount2 <= (u16) textureIndex[1]) {
                        textureIndex[1] = (s16) (textureCount2 - 1);
                    }
                }
                textureIndex[0] = (s32) textureIndex[1];
                fn_80298FE4(textureIndex[0]);
            }
            drawScreenQuadStrip(packet, vertexCount, textured, depth);
            fn_80296EEC(1, 3, 1);
        }
        if (specialStateEnabled != 0) {
            fn_8029CFF8(0);
        }
    }
}

/* NON_MATCHING: drawSubmitScreenTextureStrip - pass 2: Three-minute permuter and three local-lifetime probes improve register allocation; signed texture-index and display-list registers still differ. */
void drawSubmitScreenTextureStrip(DrawTextureList *textureList, s16 textureIndex, DrawTextureVertex *vertices, s32 vertexCount, s32 blendEnabled, u32 submissionFlags) {
    s32 vertexIndex;
    f32 sortDepth;
    s16 selectedTextureIndex1;
    u32 remainingBytes1;
    u32 remainingBytes2;
    u32 remainingBytes3;
    u32 textureCount1;
    u32 textureCount2;
    u32 textureCount3;
    u32 textureCount4;
    u32 textureCount5;
    void *listBuffer1;
    void *listBuffer2;

    if (vertexCount > 0) {
        if (!(submissionFlags & 0x800000)) {
            sortDepth = 0.0f;
            for (vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex) {
                sortDepth += vertices[vertexIndex].position.z;
            }
            sortDepth = sortDepth / (f32) vertexCount;
        } else {
            sortDepth = vertices[0].position.z;
        }
        selectedTextureIndex1 = textureIndex;
        if (((s32) drawQueueEnabled != 0) && (submissionFlags & 0x1000)) {
            if (blendEnabled == 0) {
                if (submissionFlags & 0x100) {
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        remainingBytes2 = drawQueueBufferCapacity - drawQueueBytesUsed;
                        listBuffer2 = drawQueueWritePointer;
                        if ((s32) lbl_803475D8 != 0) {
                            listBuffer2 = 0;
                        }
                        if (listBuffer2 != 0) {
                            GXFlush();
                            if ((s32) drawQueueRecordingStarted == 0) {
                                fn_802A8E50(listBuffer2, drawQueueBufferCapacity, 2);
                                drawQueueRecordingStarted = 1;
                            } else {
                                fn_802A8D64(listBuffer2, remainingBytes2, 2);
                            }
                            GXResetWriteGatherPipe();
                        } else {
                            fn_802A8E50(listBuffer2, remainingBytes2, 2);
                        }
                        drawStateApplyFog();
                    }
                    drawStateApplyCurrent();
                    if (textureList != 0) {
                        fn_80299040(textureList);
                        textureCount1 = textureList->count;
                        if (textureCount1 <= (u16) selectedTextureIndex1) {
                            selectedTextureIndex1 = (s16) (textureCount1 - 1);
                        }
                    }
                    fn_80298FE4((s32) selectedTextureIndex1);
                    fn_80291064(vertices, vertexCount, blendEnabled);
                    fn_802A8F40(1);
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        drawQueueInsertDisplayList(0, 10000.0f + sortDepth);
                    }
                    fn_802A8F40(0);
                    return;
                }
                drawStateApplyCurrent();
                if (textureList != 0) {
                    fn_80299040(textureList);
                    textureCount2 = textureList->count;
                    if (textureCount2 <= (u16) selectedTextureIndex1) {
                        selectedTextureIndex1 = (s16) (textureCount2 - 1);
                    }
                }
                fn_80298FE4((s32) selectedTextureIndex1);
                fn_80291064(vertices, vertexCount, blendEnabled);
                return;
            }
            if (submissionFlags & 0x8000) {
                if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    remainingBytes3 = drawQueueBufferCapacity - drawQueueBytesUsed;
                    listBuffer1 = drawQueueWritePointer;
                    if ((s32) lbl_803475D8 != 0) {
                        listBuffer1 = 0;
                    }
                    if (listBuffer1 != 0) {
                        GXFlush();
                        if ((s32) drawQueueRecordingStarted == 0) {
                            fn_802A8E50(listBuffer1, drawQueueBufferCapacity, 3);
                            drawQueueRecordingStarted = 1;
                        } else {
                            fn_802A8D64(listBuffer1, remainingBytes3, 3);
                        }
                        GXResetWriteGatherPipe();
                    } else {
                        fn_802A8E50(listBuffer1, remainingBytes3, 3);
                    }
                    drawStateApplyFog();
                }
                fn_8029CEA4(0, 1);
                fn_8029CE6C(6, (s32) lbl_80346820, 0, 6, (s32) lbl_80346820, 1);
                drawStateApplyCurrent();
                if (textureList != 0) {
                    fn_80299040(textureList);
                    textureCount3 = textureList->count;
                    if (textureCount3 <= (u16) selectedTextureIndex1) {
                        selectedTextureIndex1 = (s16) (textureCount3 - 1);
                    }
                }
                fn_80298FE4((s32) selectedTextureIndex1);
                fn_80291064(vertices, vertexCount, blendEnabled);
                fn_8029CEA4(0, 1);
                fn_8029CE6C(4, 0, 0, 7, 0, 1);
                fn_802A8F40(1);
                if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    drawQueueInsertDisplayList(1, 10000.0f + sortDepth);
                }
                fn_802A8F40(0);
                return;
            }
            if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                remainingBytes1 = drawQueueBufferCapacity - drawQueueBytesUsed;
                listBuffer2 = drawQueueWritePointer;
                if ((s32) lbl_803475D8 != 0) {
                    listBuffer2 = 0;
                }
                if (listBuffer2 != 0) {
                    GXFlush();
                    if ((s32) drawQueueRecordingStarted == 0) {
                        fn_802A8E50(listBuffer2, drawQueueBufferCapacity, 3);
                        drawQueueRecordingStarted = 1;
                    } else {
                        fn_802A8D64(listBuffer2, remainingBytes1, 3);
                    }
                    GXResetWriteGatherPipe();
                } else {
                    fn_802A8E50(listBuffer2, remainingBytes1, 3);
                }
                drawStateApplyFog();
            }
            if (submissionFlags & 0x4000) {
                fn_80296EEC(1, 3, 0);
            }
            drawStateApplyCurrent();
            if (textureList != 0) {
                fn_80299040(textureList);
                textureCount4 = textureList->count;
                if (textureCount4 <= (u16) selectedTextureIndex1) {
                    selectedTextureIndex1 = (s16) (textureCount4 - 1);
                }
            }
            fn_80298FE4((s32) selectedTextureIndex1);
            fn_80291064(vertices, vertexCount, blendEnabled);
            fn_80296EEC(1, 3, 1);
            fn_802A8F40(1);
            if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                drawQueueInsertDisplayList(8, 10000.0f + sortDepth);
            }
            fn_802A8F40(0);
            return;
        }
        drawStateApplyCurrent();
        if (textureList != 0) {
            fn_80299040(textureList);
            textureCount5 = textureList->count;
            if (textureCount5 <= (u16) selectedTextureIndex1) {
                selectedTextureIndex1 = (s16) (textureCount5 - 1);
            }
        }
        fn_80298FE4((s32) selectedTextureIndex1);
        fn_80291064(vertices, vertexCount, blendEnabled);
    }
}

/* NON_MATCHING: drawSubmitScreenColorStrip - pass 2: Three-minute permuter and three local-lifetime probes leave first-branch display-list registers different; original draw paths and sequential f32 arithmetic preserved. */
void drawSubmitScreenColorStrip(DrawColorVertex *vertices, s32 vertexCount, s32 blendEnabled, u32 submissionFlags) {
    s32 vertexIndex;
    f32 sortDepth;
    u32 remainingBytes1;
    u32 remainingBytes2;
    void *listBuffer1;
    void *listBuffer2;
    void *listBuffer3;

    if (vertexCount > 0) {
        u32 remainingBytes3;

        if (!(submissionFlags & 0x800000)) {
            sortDepth = 0.0f;
            for (vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex) {
                sortDepth += vertices[vertexIndex].position.z;
            }
            sortDepth = sortDepth / (f32) vertexCount;
        } else {
            sortDepth = vertices[0].position.z;
        }
        if (((s32) drawQueueEnabled != 0) && (submissionFlags & 0x1000)) {
            if (blendEnabled == 0) {
                if (submissionFlags & 0x100) {
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        remainingBytes1 = drawQueueBufferCapacity - drawQueueBytesUsed;
                        listBuffer3 = drawQueueWritePointer;
                        if ((s32) lbl_803475D8 != 0) {
                            listBuffer3 = 0;
                        }
                        if (listBuffer3 != 0) {
                            GXFlush();
                            if ((s32) drawQueueRecordingStarted == 0) {
                                fn_802A8E50(listBuffer3, drawQueueBufferCapacity, 2);
                                drawQueueRecordingStarted = 1;
                            } else {
                                fn_802A8D64(listBuffer3, remainingBytes1, 2);
                            }
                            GXResetWriteGatherPipe();
                        } else {
                            fn_802A8E50(listBuffer3, remainingBytes1, 2);
                        }
                        drawStateApplyFog();
                    }
                    drawStateApplyCurrent();
                    fn_80290ED4(vertices, vertexCount, blendEnabled);
                    fn_802A8F40(1);
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        drawQueueInsertDisplayList(0, 10000.0f + sortDepth);
                    }
                    fn_802A8F40(0);
                    return;
                }
                drawStateApplyCurrent();
                fn_80290ED4(vertices, vertexCount, blendEnabled);
                return;
            }
            if (submissionFlags & 0x8000) {
                if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    remainingBytes2 = drawQueueBufferCapacity - drawQueueBytesUsed;
                    listBuffer1 = drawQueueWritePointer;
                    if ((s32) lbl_803475D8 != 0) {
                        listBuffer1 = 0;
                    }
                    if (listBuffer1 != 0) {
                        GXFlush();
                        if ((s32) drawQueueRecordingStarted == 0) {
                            fn_802A8E50(listBuffer1, drawQueueBufferCapacity, 3);
                            drawQueueRecordingStarted = 1;
                        } else {
                            fn_802A8D64(listBuffer1, remainingBytes2, 3);
                        }
                        GXResetWriteGatherPipe();
                    } else {
                        fn_802A8E50(listBuffer1, remainingBytes2, 3);
                    }
                    drawStateApplyFog();
                }
                fn_8029CEA4(0, 1);
                fn_8029CE6C(6, (s32) lbl_80346820, 0, 6, (s32) lbl_80346820, 1);
                drawStateApplyCurrent();
                fn_80290ED4(vertices, vertexCount, blendEnabled);
                fn_8029CEA4(0, 1);
                fn_8029CE6C(4, 0, 0, 7, 0, 1);
                fn_802A8F40(1);
                if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    drawQueueInsertDisplayList(1, 10000.0f + sortDepth);
                }
                fn_802A8F40(0);
                return;
            }
            if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                remainingBytes3 = drawQueueBufferCapacity - drawQueueBytesUsed;
                listBuffer2 = drawQueueWritePointer;
                if ((s32) lbl_803475D8 != 0) {
                    listBuffer2 = 0;
                }
                if (listBuffer2 != 0) {
                    GXFlush();
                    if ((s32) drawQueueRecordingStarted == 0) {
                        fn_802A8E50(listBuffer2, drawQueueBufferCapacity, 3);
                        drawQueueRecordingStarted = 1;
                    } else {
                        fn_802A8D64(listBuffer2, remainingBytes3, 3);
                    }
                    GXResetWriteGatherPipe();
                } else {
                    fn_802A8E50(listBuffer2, remainingBytes3, 3);
                }
                drawStateApplyFog();
            }
            if (submissionFlags & 0x4000) {
                fn_80296EEC(1, 3, 0);
            }
            drawStateApplyCurrent();
            fn_80290ED4(vertices, vertexCount, blendEnabled);
            fn_80296EEC(1, 3, 1);
            fn_802A8F40(1);
            if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                drawQueueInsertDisplayList(8, 10000.0f + sortDepth);
            }
            fn_802A8F40(0);
            return;
        }
        drawStateApplyCurrent();
        fn_80290ED4(vertices, vertexCount, blendEnabled);
    }
}

void drawSubmitLineStreams(DrawStreams *streams, s32 vertexCount, u32 primitiveFlags, u32 submissionFlags) {
    s32 vertexIndex;
    f32 sortDepth;
    void *listBuffer1;
    u32 remainingBytes1;
    void *listBuffer2;
    u32 remainingBytes2;
    void *listBuffer3;

    if (vertexCount > 0) {
        u32 remainingBytes3;

        if (!(submissionFlags & 0x800000)) {
            sortDepth = 0.0f;
            for (vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex) {
                sortDepth += streams->positions[vertexIndex].z;
            }
            sortDepth = sortDepth / (f32) vertexCount;
        } else {
            sortDepth = streams->positions[0].z;
        }
        if (((s32) drawQueueEnabled != 0) && (submissionFlags & 0x1000)) {
            if (!(primitiveFlags & 0x40)) {
                if (submissionFlags & 0x100) {
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        remainingBytes1 = drawQueueBufferCapacity - drawQueueBytesUsed;
                        listBuffer1 = drawQueueWritePointer;
                        if ((s32) lbl_803475D8 != 0) {
                            listBuffer1 = 0;
                        }
                        if (listBuffer1 != 0) {
                            GXFlush();
                            if ((s32) drawQueueRecordingStarted == 0) {
                                fn_802A8E50(listBuffer1, drawQueueBufferCapacity, 2);
                                drawQueueRecordingStarted = 1;
                            } else {
                                fn_802A8D64(listBuffer1, remainingBytes1, 2);
                            }
                            GXResetWriteGatherPipe();
                        } else {
                            fn_802A8E50(listBuffer1, remainingBytes1, 2);
                        }
                        drawStateApplyFog();
                    }
                    drawStateApplyCurrent();
                    fn_802AA2F0(streams, vertexCount, primitiveFlags);
                    fn_802A8F40(1);
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        drawQueueInsertDisplayList(0, 10000.0f + sortDepth);
                    }
                    fn_802A8F40(0);
                    return;
                }
                drawStateApplyCurrent();
                fn_802AA2F0(streams, vertexCount, primitiveFlags);
                return;
            }
            if (submissionFlags & 0x8000) {
                if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    remainingBytes2 = drawQueueBufferCapacity - drawQueueBytesUsed;
                    listBuffer2 = drawQueueWritePointer;
                    if ((s32) lbl_803475D8 != 0) {
                        listBuffer2 = 0;
                    }
                    if (listBuffer2 != 0) {
                        GXFlush();
                        if ((s32) drawQueueRecordingStarted == 0) {
                            fn_802A8E50(listBuffer2, drawQueueBufferCapacity, 3);
                            drawQueueRecordingStarted = 1;
                        } else {
                            fn_802A8D64(listBuffer2, remainingBytes2, 3);
                        }
                        GXResetWriteGatherPipe();
                    } else {
                        fn_802A8E50(listBuffer2, remainingBytes2, 3);
                    }
                    drawStateApplyFog();
                }
                fn_8029CEA4(0, 1);
                fn_8029CE6C(6, (s32) lbl_80346820, 0, 6, (s32) lbl_80346820, 1);
                drawStateApplyCurrent();
                fn_802AA2F0(streams, vertexCount, primitiveFlags);
                fn_8029CEA4(0, 1);
                fn_8029CE6C(4, 0, 0, 7, 0, 1);
                fn_802A8F40(1);
                if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    drawQueueInsertDisplayList(1, 10000.0f + sortDepth);
                }
                fn_802A8F40(0);
                return;
            }
            if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                remainingBytes3 = drawQueueBufferCapacity - drawQueueBytesUsed;
                listBuffer3 = drawQueueWritePointer;
                if ((s32) lbl_803475D8 != 0) {
                    listBuffer3 = 0;
                }
                if (listBuffer3 != 0) {
                    GXFlush();
                    if ((s32) drawQueueRecordingStarted == 0) {
                        fn_802A8E50(listBuffer3, drawQueueBufferCapacity, 3);
                        drawQueueRecordingStarted = 1;
                    } else {
                        fn_802A8D64(listBuffer3, remainingBytes3, 3);
                    }
                    GXResetWriteGatherPipe();
                } else {
                    fn_802A8E50(listBuffer3, remainingBytes3, 3);
                }
                drawStateApplyFog();
            }
            if (submissionFlags & 0x4000) {
                fn_80296EEC(1, 3, 0);
            }
            drawStateApplyCurrent();
            fn_802AA2F0(streams, vertexCount, primitiveFlags);
            fn_80296EEC(1, 3, 1);
            fn_802A8F40(1);
            if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                drawQueueInsertDisplayList(8, 10000.0f + sortDepth);
            }
            fn_802A8F40(0);
            return;
        }
        drawStateApplyCurrent();
        fn_802AA2F0(streams, vertexCount, primitiveFlags);
    }
}

void drawSubmitColorStrip3D(DrawColorVertex *vertices, s32 vertexCount, s32 blendEnabled, u32 submissionFlags) {
    s32 vertexIndex;
    f32 sortDepth;
    void *listBuffer1;
    u32 remainingBytes1;
    void *listBuffer2;
    u32 remainingBytes2;
    void *listBuffer3;

    if (vertexCount > 0) {
        u32 remainingBytes3;

        if (!(submissionFlags & 0x800000)) {
            sortDepth = 0.0f;
            for (vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex) {
                sortDepth += vertices[vertexIndex].position.z;
            }
            sortDepth = sortDepth / (f32) vertexCount;
        } else {
            sortDepth = vertices[0].position.z;
        }
        if (((s32) drawQueueEnabled != 0) && (submissionFlags & 0x1000)) {
            if (blendEnabled == 0) {
                if (submissionFlags & 0x100) {
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        remainingBytes1 = drawQueueBufferCapacity - drawQueueBytesUsed;
                        listBuffer1 = drawQueueWritePointer;
                        if ((s32) lbl_803475D8 != 0) {
                            listBuffer1 = 0;
                        }
                        if (listBuffer1 != 0) {
                            GXFlush();
                            if ((s32) drawQueueRecordingStarted == 0) {
                                fn_802A8E50(listBuffer1, drawQueueBufferCapacity, 2);
                                drawQueueRecordingStarted = 1;
                            } else {
                                fn_802A8D64(listBuffer1, remainingBytes1, 2);
                            }
                            GXResetWriteGatherPipe();
                        } else {
                            fn_802A8E50(listBuffer1, remainingBytes1, 2);
                        }
                        drawStateApplyFog();
                    }
                    drawStateApplyCurrent();
                    fn_8028A418(vertices, vertexCount, blendEnabled);
                    fn_802A8F40(1);
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        drawQueueInsertDisplayList(0, 10000.0f + sortDepth);
                    }
                    fn_802A8F40(0);
                    return;
                }
                drawStateApplyCurrent();
                fn_8028A418(vertices, vertexCount, blendEnabled);
                return;
            }
            if (submissionFlags & 0x8000) {
                if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    remainingBytes2 = drawQueueBufferCapacity - drawQueueBytesUsed;
                    listBuffer2 = drawQueueWritePointer;
                    if ((s32) lbl_803475D8 != 0) {
                        listBuffer2 = 0;
                    }
                    if (listBuffer2 != 0) {
                        GXFlush();
                        if ((s32) drawQueueRecordingStarted == 0) {
                            fn_802A8E50(listBuffer2, drawQueueBufferCapacity, 3);
                            drawQueueRecordingStarted = 1;
                        } else {
                            fn_802A8D64(listBuffer2, remainingBytes2, 3);
                        }
                        GXResetWriteGatherPipe();
                    } else {
                        fn_802A8E50(listBuffer2, remainingBytes2, 3);
                    }
                    drawStateApplyFog();
                }
                fn_8029CEA4(0, 1);
                fn_8029CE6C(6, (s32) lbl_80346820, 0, 6, (s32) lbl_80346820, 1);
                drawStateApplyCurrent();
                fn_8028A418(vertices, vertexCount, blendEnabled);
                fn_8029CEA4(0, 1);
                fn_8029CE6C(4, 0, 0, 7, 0, 1);
                fn_802A8F40(1);
                if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    drawQueueInsertDisplayList(1, 10000.0f + sortDepth);
                }
                fn_802A8F40(0);
                return;
            }
            if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                remainingBytes3 = drawQueueBufferCapacity - drawQueueBytesUsed;
                listBuffer3 = drawQueueWritePointer;
                if ((s32) lbl_803475D8 != 0) {
                    listBuffer3 = 0;
                }
                if (listBuffer3 != 0) {
                    GXFlush();
                    if ((s32) drawQueueRecordingStarted == 0) {
                        fn_802A8E50(listBuffer3, drawQueueBufferCapacity, 3);
                        drawQueueRecordingStarted = 1;
                    } else {
                        fn_802A8D64(listBuffer3, remainingBytes3, 3);
                    }
                    GXResetWriteGatherPipe();
                } else {
                    fn_802A8E50(listBuffer3, remainingBytes3, 3);
                }
                drawStateApplyFog();
            }
            if (submissionFlags & 0x4000) {
                fn_80296EEC(1, 3, 0);
            }
            drawStateApplyCurrent();
            fn_8028A418(vertices, vertexCount, blendEnabled);
            fn_80296EEC(1, 3, 1);
            fn_802A8F40(1);
            if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                drawQueueInsertDisplayList(8, 10000.0f + sortDepth);
            }
            fn_802A8F40(0);
            return;
        }
        drawStateApplyCurrent();
        fn_8028A418(vertices, vertexCount, blendEnabled);
    }
}

/* NON_MATCHING: drawSubmitTextureStrip3D - pass 2: Three-minute permuter and three local-lifetime probes improve register allocation; signed texture-index and display-list registers still differ. */
void drawSubmitTextureStrip3D(DrawTextureList *textureList, s16 textureIndex, DrawTextureVertex *vertices, s32 vertexCount, s32 blendEnabled, u32 submissionFlags) {
    s32 vertexIndex;
    f32 sortDepth;
    s32 disableDepthWrite;
    s16 selectedTextureIndex1;
    u32 remainingBytes1;
    u32 remainingBytes2;
    u32 remainingBytes3;
    u32 textureCount1;
    u32 textureCount2;
    u32 textureCount3;
    u32 textureCount4;
    u32 textureCount5;
    void *listBuffer1;
    void *listBuffer2;

    if (vertexCount > 0) {
        if (!(submissionFlags & 0x800000)) {
            sortDepth = 0.0f;
            for (vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex) {
                sortDepth += vertices[vertexIndex].position.z;
            }
            sortDepth = sortDepth / (f32) vertexCount;
        } else {
            sortDepth = vertices[0].position.z;
        }
        selectedTextureIndex1 = textureIndex;
        if (((s32) drawQueueEnabled != 0) && (submissionFlags & 0x1000)) {
            if (blendEnabled == 0) {
                if (submissionFlags & 0x100) {
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        remainingBytes2 = drawQueueBufferCapacity - drawQueueBytesUsed;
                        listBuffer2 = drawQueueWritePointer;
                        if ((s32) lbl_803475D8 != 0) {
                            listBuffer2 = 0;
                        }
                        if (listBuffer2 != 0) {
                            GXFlush();
                            if ((s32) drawQueueRecordingStarted == 0) {
                                fn_802A8E50(listBuffer2, drawQueueBufferCapacity, 2);
                                drawQueueRecordingStarted = 1;
                            } else {
                                fn_802A8D64(listBuffer2, remainingBytes2, 2);
                            }
                            GXResetWriteGatherPipe();
                        } else {
                            fn_802A8E50(listBuffer2, remainingBytes2, 2);
                        }
                        drawStateApplyFog();
                    }
                    drawStateApplyCurrent();
                    if (textureList != 0) {
                        fn_80299040(textureList);
                        textureCount1 = textureList->count;
                        if (textureCount1 <= (u16) selectedTextureIndex1) {
                            selectedTextureIndex1 = (s16) (textureCount1 - 1);
                        }
                    }
                    fn_80298FE4((s32) selectedTextureIndex1);
                    fn_8028A8C0(vertices, vertexCount, blendEnabled);
                    fn_802A8F40(1);
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        drawQueueInsertDisplayList(0, 10000.0f + sortDepth);
                    }
                    fn_802A8F40(0);
                    return;
                }
                drawStateApplyCurrent();
                if (textureList != 0) {
                    fn_80299040(textureList);
                    textureCount2 = textureList->count;
                    if (textureCount2 <= (u16) selectedTextureIndex1) {
                        selectedTextureIndex1 = (s16) (textureCount2 - 1);
                    }
                }
                fn_80298FE4((s32) selectedTextureIndex1);
                fn_8028A8C0(vertices, vertexCount, blendEnabled);
                return;
            }
            if (submissionFlags & 0x8000) {
                if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    remainingBytes3 = drawQueueBufferCapacity - drawQueueBytesUsed;
                    listBuffer1 = drawQueueWritePointer;
                    if ((s32) lbl_803475D8 != 0) {
                        listBuffer1 = 0;
                    }
                    if (listBuffer1 != 0) {
                        GXFlush();
                        if ((s32) drawQueueRecordingStarted == 0) {
                            fn_802A8E50(listBuffer1, drawQueueBufferCapacity, 3);
                            drawQueueRecordingStarted = 1;
                        } else {
                            fn_802A8D64(listBuffer1, remainingBytes3, 3);
                        }
                        GXResetWriteGatherPipe();
                    } else {
                        fn_802A8E50(listBuffer1, remainingBytes3, 3);
                    }
                    drawStateApplyFog();
                }
                fn_8029CEA4(0, 1);
                fn_8029CE6C(6, (s32) lbl_80346820, 0, 6, (s32) lbl_80346820, 1);
                drawStateApplyCurrent();
                if (textureList != 0) {
                    fn_80299040(textureList);
                    textureCount3 = textureList->count;
                    if (textureCount3 <= (u16) selectedTextureIndex1) {
                        selectedTextureIndex1 = (s16) (textureCount3 - 1);
                    }
                }
                fn_80298FE4((s32) selectedTextureIndex1);
                fn_8028A8C0(vertices, vertexCount, blendEnabled);
                fn_8029CEA4(0, 1);
                fn_8029CE6C(4, 0, 0, 7, 0, 1);
                fn_802A8F40(1);
                if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    drawQueueInsertDisplayList(1, 10000.0f + sortDepth);
                }
                fn_802A8F40(0);
                return;
            }
            if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                remainingBytes1 = drawQueueBufferCapacity - drawQueueBytesUsed;
                listBuffer2 = drawQueueWritePointer;
                if ((s32) lbl_803475D8 != 0) {
                    listBuffer2 = 0;
                }
                if (listBuffer2 != 0) {
                    GXFlush();
                    if ((s32) drawQueueRecordingStarted == 0) {
                        fn_802A8E50(listBuffer2, drawQueueBufferCapacity, 3);
                        drawQueueRecordingStarted = 1;
                    } else {
                        fn_802A8D64(listBuffer2, remainingBytes1, 3);
                    }
                    GXResetWriteGatherPipe();
                } else {
                    fn_802A8E50(listBuffer2, remainingBytes1, 3);
                }
                drawStateApplyFog();
            }
            if (submissionFlags & 0x4000) {
                fn_80296EEC(1, 3, 0);
            }
            drawStateApplyCurrent();
            if (textureList != 0) {
                fn_80299040(textureList);
                textureCount4 = textureList->count;
                if (textureCount4 <= (u16) selectedTextureIndex1) {
                    selectedTextureIndex1 = (s16) (textureCount4 - 1);
                }
            }
            fn_80298FE4((s32) selectedTextureIndex1);
            fn_8028A8C0(vertices, vertexCount, blendEnabled);
            fn_80296EEC(1, 3, 1);
            fn_802A8F40(1);
            if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                drawQueueInsertDisplayList(8, 10000.0f + sortDepth);
            }
            fn_802A8F40(0);
            return;
        }
        disableDepthWrite = submissionFlags & 0x4000;
        if (disableDepthWrite != 0) {
            fn_80296EEC(1, 3, 0);
        }
        drawStateApplyCurrent();
        if (textureList != 0) {
            fn_80299040(textureList);
            textureCount5 = textureList->count;
            if (textureCount5 <= (u16) selectedTextureIndex1) {
                selectedTextureIndex1 = (s16) (textureCount5 - 1);
            }
        }
        fn_80298FE4((s32) selectedTextureIndex1);
        fn_8028A8C0(vertices, vertexCount, blendEnabled);
        if (disableDepthWrite != 0) {
            fn_80296EEC(1, 3, 1);
        }
    }
}

void fn_801CED24(DrawObject *object, void *motionLink, void *shapeMotionLink, s32 flags, f32 blendRate) {
    drawPendingObject = object;
    drawPendingOperation = 0x08000000;
    drawPendingMotionLink = motionLink;
    drawPendingShapeMotionLink = shapeMotionLink;
    drawPendingFrameOrBlendRate = blendRate;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CED60(DrawObject *object, void *motionLink, void *shapeMotionLink, s32 flags, f32 blendRate) {
    drawPendingObject = object;
    drawPendingOperation = 0x04000000;
    drawPendingMotionLink = motionLink;
    drawPendingShapeMotionLink = shapeMotionLink;
    drawPendingFrameOrBlendRate = blendRate;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void drawSubmitMotionShapeLinks(DrawObject *object, void *motionLink, void *shapeMotionLink, s32 flags, f32 blendRate) {
    drawPendingObject = object;
    drawPendingOperation = 0x02000000;
    drawPendingMotionLink = motionLink;
    drawPendingShapeMotionLink = shapeMotionLink;
    drawPendingFrameOrBlendRate = blendRate;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CEDD8(DrawObject *object, void *motionLink, void *shapeMotionLink, s32 flags, f32 blendRate) {
    drawPendingObject = object;
    drawPendingOperation = 0x01000000;
    drawPendingMotionLink = motionLink;
    drawPendingShapeMotionLink = shapeMotionLink;
    drawPendingFrameOrBlendRate = blendRate;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CEE14(DrawObject *object, void *motionLink, s32 flags, f32 blendRate) {
    drawPendingObject = object;
    drawPendingOperation = 0x800000;
    drawPendingMotionLink = motionLink;
    drawPendingFrameOrBlendRate = blendRate;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CEE4C(DrawObject *object, void *motionLink, s32 flags, f32 blendRate) {
    drawPendingObject = object;
    drawPendingOperation = 0x400000;
    drawPendingMotionLink = motionLink;
    drawPendingFrameOrBlendRate = blendRate;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void drawSubmitMotionLink(DrawObject *object, void *motionLink, s32 flags, f32 blendRate) {
    drawPendingObject = object;
    drawPendingOperation = 0x200000;
    drawPendingMotionLink = motionLink;
    drawPendingFrameOrBlendRate = blendRate;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CEEBC(DrawObject *object, void *motionLink, s32 flags, f32 blendRate) {
    drawPendingObject = object;
    drawPendingOperation = 0x100000;
    drawPendingMotionLink = motionLink;
    drawPendingFrameOrBlendRate = blendRate;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CEEF4(DrawObject *object, void *motion, void *shapeMotion, s32 flags, f32 frame) {
    drawPendingObject = object;
    drawPendingOperation = 0x80000;
    drawPendingMotion = motion;
    drawPendingShapeMotion = shapeMotion;
    drawPendingFrameOrBlendRate = frame;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CEF30(DrawObject *object, void *motion, void *shapeMotion, s32 flags, f32 frame) {
    drawPendingObject = object;
    drawPendingOperation = 0x40000;
    drawPendingMotion = motion;
    drawPendingShapeMotion = shapeMotion;
    drawPendingFrameOrBlendRate = frame;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void drawSubmitMotionShape(DrawObject *object, void *motion, void *shapeMotion, s32 flags, f32 frame) {
    drawPendingObject = object;
    drawPendingOperation = 0x20000;
    drawPendingMotion = motion;
    drawPendingShapeMotion = shapeMotion;
    drawPendingFrameOrBlendRate = frame;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CEFA8(DrawObject *object, void *motion, void *shapeMotion, s32 flags, f32 frame) {
    drawPendingObject = object;
    drawPendingOperation = 0x10000;
    drawPendingMotion = motion;
    drawPendingShapeMotion = shapeMotion;
    drawPendingFrameOrBlendRate = frame;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CEFE4(DrawObject *object, void *motion, s32 flags, f32 frame) {
    drawPendingObject = object;
    drawPendingOperation = 0x8000;
    drawPendingMotion = motion;
    drawPendingFrameOrBlendRate = frame;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CF020(DrawObject *object, void *motion, s32 flags, f32 frame) {
    drawPendingObject = object;
    drawPendingOperation = 0x4000;
    drawPendingMotion = motion;
    drawPendingFrameOrBlendRate = frame;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void drawSubmitMotion(DrawObject *object, void *motion, s32 flags, f32 frame) {
    drawPendingObject = object;
    drawPendingOperation = 0x2000;
    drawPendingMotion = motion;
    drawPendingFrameOrBlendRate = frame;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CF090(DrawObject *object, void *motion, s32 flags, f32 frame) {
    drawPendingObject = object;
    drawPendingOperation = 0x1000;
    drawPendingMotion = motion;
    drawPendingFrameOrBlendRate = frame;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CF0C8(DrawObject *object, s32 flags) {
    drawPendingObject = object;
    drawPendingOperation = 0x80;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CF0F8(DrawObject *object, s32 flags) {
    drawPendingObject = object;
    drawPendingOperation = 0x40;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void drawSubmitObject(DrawObject *object, s32 flags) {
    drawPendingObject = object;
    drawPendingOperation = 0x20;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CF158(DrawObject *object, s32 flags) {
    drawPendingObject = object;
    drawPendingOperation = 0x10;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CF188(DrawObject *model, s32 flags) {
    drawPendingModel = model;
    drawPendingOperation = 8;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CF1B8(DrawObject *model, s32 flags) {
    drawPendingModel = model;
    drawPendingOperation = 4;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void drawSubmitModel(DrawObject *model, s32 flags) {
    drawPendingModel = model;
    drawPendingOperation = 2;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

void fn_801CF218(DrawObject *model, s32 flags) {
    drawPendingModel = model;
    drawPendingOperation = 1;
    drawPendingFlags = flags;
    drawSubmitPendingRequest();
}

/* NON_MATCHING: drawSubmitPendingRequest - pass 1: Constant null-buffer branches fold away and typed temporaries schedule differently; signed mode tree and all draw branches reviewed. */
void drawSubmitPendingRequest(void) {
    DrawVec3 transformedPosition1;
    DrawVec3 transformedPosition2;
    DrawVec3 transformedPosition3;
    DrawVec3 transformedPosition4;
    DrawVec3 transformedPosition5;
    DrawVec3 transformedPosition6;
    DrawVec3 transformedPosition7;
    DrawVec3 transformedPosition8;
    DrawVec3 transformedPosition9;
    DrawVec3 transformedPosition10;
    DrawVec3 transformedPosition11;
    DrawVec3 transformedPosition12;
    f32 sortDepth1;
    f32 sortDepth2;
    f32 sortDepth3;
    f32 sortDepth4;
    f32 sortDepth5;
    f32 sortDepth6;
    f32 sortDepth7;
    f32 sortDepth8;
    f32 sortDepth9;
    f32 sortDepth10;
    f32 sortDepth11;
    f32 sortDepth12;
    f32 sortDepth13;
    s32 disableDepthWrite1;
    s32 disableDepthWrite2;
    s32 disableDepthWrite3;
    s32 disableDepthWrite4;
    s32 layerFlags;
    s32 resolvedFlags;
    s32 layer;
    s32 useScenePass1;
    s32 useScenePass2;
    s32 useScenePass3;
    u32 remainingBytes1;
    u32 remainingBytes2;
    u32 remainingBytes3;
    u32 remainingBytes4;
    u32 remainingBytes5;
    u32 remainingBytes6;
    u32 remainingBytes7;
    u32 remainingBytes8;
    void *listBuffer1;
    void *listBuffer2;
    void *listBuffer3;
    void *listBuffer4;
    void *listBuffer5;
    void *listBuffer6;
    void *listBuffer7;
    void *listBuffer8;

    resolvedFlags = drawResolveSubmissionFlags(drawPendingFlags);
    drawApplySceneOverrides();
    if (resolvedFlags & 0xFF000000) {
        if (!(resolvedFlags & 0x02000000)) {
            if (resolvedFlags & 0x08000000) {
                if (!(resolvedFlags & 0x200000)) {
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        useScenePass1 = 0;
                        if (((s32) lbl_803475CC == 6) && (lbl_80311AC0.number == 0x74) && (lbl_80311AC0.variant == 0x61)) {
                            useScenePass1 = 1;
                        }
                        if (useScenePass1 != 0) {
                            remainingBytes2 = drawQueueBufferCapacity - drawQueueBytesUsed;
                            listBuffer8 = drawQueueWritePointer;
                            if ((s32) lbl_803475D8 != 0) {
                                listBuffer8 = 0;
                            }
                            if (listBuffer8 != 0) {
                                GXFlush();
                                if ((s32) drawQueueRecordingStarted == 0) {
                                    fn_802A8E50(listBuffer8, drawQueueBufferCapacity, 6);
                                    drawQueueRecordingStarted = 1;
                                } else {
                                    fn_802A8D64(listBuffer8, remainingBytes2, 6);
                                }
                                GXResetWriteGatherPipe();
                            } else {
                                fn_802A8E50(listBuffer8, remainingBytes2, 6);
                            }
                        } else {
                            remainingBytes8 = drawQueueBufferCapacity - drawQueueBytesUsed;
                            listBuffer6 = drawQueueWritePointer;
                            if ((s32) lbl_803475D8 != 0) {
                                listBuffer6 = 0;
                            }
                            if (listBuffer6 != 0) {
                                GXFlush();
                                if ((s32) drawQueueRecordingStarted == 0) {
                                    fn_802A8E50(listBuffer6, drawQueueBufferCapacity, 4);
                                    drawQueueRecordingStarted = 1;
                                } else {
                                    fn_802A8D64(listBuffer6, remainingBytes8, 4);
                                }
                                GXResetWriteGatherPipe();
                            } else {
                                fn_802A8E50(listBuffer6, remainingBytes8, 4);
                            }
                        }
                        drawStateApplyFog();
                    }
                    disableDepthWrite1 = resolvedFlags & 0x4000;
                    if (disableDepthWrite1 != 0) {
                        fn_80296EEC(1, 3, 0);
                    }
                    drawDispatchPendingRequest();
                    if (disableDepthWrite1 != 0) {
                        fn_80296EEC(1, 3, 1);
                    }
                    if (drawPendingOperation & 0xF) {
                        if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                            if ((s32) drawQueueSortOverride == 1) {
                                sortDepth1 = 1.4100554e9f;
                            } else if ((s32) drawQueueSortOverride == 2) {
                                sortDepth1 = 100.0f;
                            } else {
                                njCalcPoint(0, &drawPendingModel->position, &transformedPosition1);
                                sortDepth1 = (transformedPosition1.z * transformedPosition1.z) + ((transformedPosition1.x * transformedPosition1.x) + (transformedPosition1.y * transformedPosition1.y));
                                if (sortDepth1 > 1.4100554e9f) {
                                    sortDepth1 = 1.4100554e9f;
                                }
                            }
                            drawQueueInsertDisplayList(5, 10000.0f + sortDepth1);
                        }
                    } else if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        if ((s32) drawQueueSortOverride == 1) {
                            sortDepth6 = 1.4100554e9f;
                        } else if ((s32) drawQueueSortOverride == 2) {
                            sortDepth6 = 100.0f;
                        } else {
                            njCalcPoint(0, &drawPendingObject->position, &transformedPosition2);
                            sortDepth6 = (transformedPosition2.z * transformedPosition2.z) + ((transformedPosition2.x * transformedPosition2.x) + (transformedPosition2.y * transformedPosition2.y));
                            if (sortDepth6 > 1.4100554e9f) {
                                sortDepth6 = 1.4100554e9f;
                            }
                        }
                        drawQueueInsertDisplayList(5, 10000.0f + sortDepth6);
                    }
                }
                fn_802A8E50(0, 0U, 2);
                if (drawPendingFlags & 0x100000) {
                    njPushMatrixEx();
                    fn_80286EE8();
                    fn_8028B498();
                    njScale(0, 1.01f, 1.01f, 1.01f);
                }
                drawDispatchPendingRequest();
                if (drawPendingFlags & 0x100000) {
                    njPopMatrixEx();
                }
                fn_802A8BA4();
                lbl_80346A50 = 1;
            } else if (resolvedFlags & 0x8000) {
                fn_8029CEA4(0, 1);
                fn_8029CE6C(6, (s32) lbl_80346820, 0, 6, (s32) lbl_80346820, 1);
                drawDispatchPendingRequest();
                fn_8029CEA4(0, 1);
                fn_8029CE6C(4, 0, 0, 7, 0, 1);
            } else {
                layerFlags = resolvedFlags & 0xFE000000;
                if (layerFlags != 0) {
                    if (!(resolvedFlags & 0x200000)) {
                        if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                            useScenePass2 = 0;
                            if (((s32) lbl_803475CC == 6) && (lbl_80311AC0.number == 0x74) && (lbl_80311AC0.variant == 0x61)) {
                                useScenePass2 = 1;
                            }
                            if (useScenePass2 != 0) {
                                remainingBytes1 = drawQueueBufferCapacity - drawQueueBytesUsed;
                                listBuffer7 = drawQueueWritePointer;
                                if ((s32) lbl_803475D8 != 0) {
                                    listBuffer7 = 0;
                                }
                                if (listBuffer7 != 0) {
                                    GXFlush();
                                    if ((s32) drawQueueRecordingStarted == 0) {
                                        fn_802A8E50(listBuffer7, drawQueueBufferCapacity, 6);
                                        drawQueueRecordingStarted = 1;
                                    } else {
                                        fn_802A8D64(listBuffer7, remainingBytes1, 6);
                                    }
                                    GXResetWriteGatherPipe();
                                } else {
                                    fn_802A8E50(listBuffer7, remainingBytes1, 6);
                                }
                            } else {
                                remainingBytes3 = drawQueueBufferCapacity - drawQueueBytesUsed;
                                listBuffer1 = drawQueueWritePointer;
                                if ((s32) lbl_803475D8 != 0) {
                                    listBuffer1 = 0;
                                }
                                if (listBuffer1 != 0) {
                                    GXFlush();
                                    if ((s32) drawQueueRecordingStarted == 0) {
                                        fn_802A8E50(listBuffer1, drawQueueBufferCapacity, 4);
                                        drawQueueRecordingStarted = 1;
                                    } else {
                                        fn_802A8D64(listBuffer1, remainingBytes3, 4);
                                    }
                                    GXResetWriteGatherPipe();
                                } else {
                                    fn_802A8E50(listBuffer1, remainingBytes3, 4);
                                }
                            }
                            drawStateApplyFog();
                        }
                        disableDepthWrite2 = resolvedFlags & 0x4000;
                        if (disableDepthWrite2 != 0) {
                            fn_80296EEC(1, 3, 0);
                        }
                        drawDispatchPendingRequest();
                        if (disableDepthWrite2 != 0) {
                            fn_80296EEC(1, 3, 1);
                        }
                        /* [V] Signed tree at 801CF844-801CF8B8: only the
                         * signed-minimum word selects 7; default selects 3.
                         */
                        switch (layerFlags) {
                        case 0x10000000: layer = 3; break;
                        case 0x20000000: layer = 4; break;
                        case 0x40000000: layer = 6; break;
                        case (-2147483647 - 1): layer = 7; break;
                        case 0x04000000: layer = 8; break;
                        default: layer = 3; break;
                        }
                        if (drawPendingOperation & 0xF) {
                            if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                                if ((s32) drawQueueSortOverride == 1) {
                                    sortDepth7 = 1.4100554e9f;
                                } else if ((s32) drawQueueSortOverride == 2) {
                                    sortDepth7 = 100.0f;
                                } else {
                                    njCalcPoint(0, &drawPendingModel->position, &transformedPosition3);
                                    sortDepth7 = (transformedPosition3.z * transformedPosition3.z) + ((transformedPosition3.x * transformedPosition3.x) + (transformedPosition3.y * transformedPosition3.y));
                                    if (sortDepth7 > 1.4100554e9f) {
                                        sortDepth7 = 1.4100554e9f;
                                    }
                                }
                                drawQueueInsertDisplayList(layer, 10000.0f + sortDepth7);
                            }
                        } else if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                            if ((s32) drawQueueSortOverride == 1) {
                                sortDepth8 = 1.4100554e9f;
                            } else if ((s32) drawQueueSortOverride == 2) {
                                sortDepth8 = 100.0f;
                            } else {
                                njCalcPoint(0, &drawPendingObject->position, &transformedPosition4);
                                sortDepth8 = (transformedPosition4.z * transformedPosition4.z) + ((transformedPosition4.x * transformedPosition4.x) + (transformedPosition4.y * transformedPosition4.y));
                                if (sortDepth8 > 1.4100554e9f) {
                                    sortDepth8 = 1.4100554e9f;
                                }
                            }
                            drawQueueInsertDisplayList(layer, 10000.0f + sortDepth8);
                        }
                    }
                    fn_802A8E50(0, 0U, 2);
                    if (drawPendingFlags & 0x100000) {
                        njPushMatrixEx();
                        fn_80286EE8();
                        fn_8028B498();
                        njScale(0, 1.01f, 1.01f, 1.01f);
                    }
                    drawDispatchPendingRequest();
                    if (drawPendingFlags & 0x100000) {
                        njPopMatrixEx();
                    }
                    fn_802A8BA4();
                    lbl_80346A50 = 1;
                } else if (resolvedFlags & 0x01000000) {
                    disableDepthWrite3 = resolvedFlags & 0x4000;
                    if (disableDepthWrite3 != 0) {
                        fn_80296EEC(1, 3, 0);
                    }
                    drawDispatchPendingRequest();
                    if (disableDepthWrite3 != 0) {
                        fn_80296EEC(1, 3, 1);
                    }
                } else {
                    drawDispatchPendingRequest();
                }
            }
        }
    } else if ((s32) drawQueueSortOverride != 0) {
        if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
            remainingBytes4 = drawQueueBufferCapacity - drawQueueBytesUsed;
            listBuffer2 = drawQueueWritePointer;
            if ((s32) lbl_803475D8 != 0) {
                listBuffer2 = 0;
            }
            if (listBuffer2 != 0) {
                GXFlush();
                if ((s32) drawQueueRecordingStarted == 0) {
                    fn_802A8E50(listBuffer2, drawQueueBufferCapacity, 1);
                    drawQueueRecordingStarted = 1;
                } else {
                    fn_802A8D64(listBuffer2, remainingBytes4, 1);
                }
                GXResetWriteGatherPipe();
            } else {
                fn_802A8E50(listBuffer2, remainingBytes4, 1);
            }
            drawStateApplyFog();
        }
        drawDispatchPendingRequest();
        if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
            sortDepth9 = 0.0f;
            switch ((s32) drawQueueSortOverride) {           /* switch 2; irregular */
            case 1:                                 /* switch 2 */
                sortDepth9 = 1.4100554e9f;
                break;
            case 2:                                 /* switch 2 */
                sortDepth9 = 10000.0f;
                break;
            }
            drawQueueInsertDisplayList(2, 10000.0f + sortDepth9);
        }
    } else if (resolvedFlags & 0x8000) {
        fn_8029CEA4(0, 1);
        fn_8029CE6C(6, (s32) lbl_80346820, 0, 6, (s32) lbl_80346820, 1);
        drawDispatchPendingRequest();
        fn_8029CEA4(0, 1);
        fn_8029CE6C(4, 0, 0, 7, 0, 1);
    } else if (((s32) drawQueueEnabled != 0) && (resolvedFlags & 0x1000)) {
#ifdef PORT_GUEST
        /* A queued pass followed by the same object's immediate pass. A fully clipped object
         * produces no list in the first and no geometry in the second. Keep the first recording
         * of the frame, which initializes the queue, and the ordinary path for other pass types. */
        extern s32 port_sky_empty_request(u32, u32, void *);
        extern s32 port_sky_repeatable(void *);
        /* Match drawDispatchPendingRequest. The resolved flags alone can include defaults. */
        s32 twoPoint = drawPendingOperation == 0x10 && (drawOverrideFlags & 0x400000);
        if (lbl_80311AC0.unknown4 == 99 && (drawPendingOperation != 0x10 || twoPoint) &&
            drawQueueRecordingStarted && drawQueueAllocated && drawQueueNodesUsed < 0x400 &&
            drawQueueBufferCapacity > drawQueueBytesUsed && drawQueueWritePointer && !lbl_803475D8 &&
            port_sky_empty_request(drawPendingOperation, resolvedFlags,
                                   drawPendingOperation == 2 ? drawPendingModel : drawPendingObject)) {
            fn_802A8E50(0, 0U, 2);
            fn_802A8BA4();
            lbl_80346A50 = 1;
            goto request_done;
        }
        /* The queued pass of this sky object is always followed by the immediate pass below.
         * Both draw the same tree twice, once for each cull direction. */
        port_sky_repeated_draw = lbl_80311AC0.unknown4 == 99 && twoPoint &&
                                 resolvedFlags == 0x485001 && port_sky_repeatable(drawPendingObject);
#endif
        if (!(resolvedFlags & 0x200000)) {
            if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                useScenePass3 = 0;
                if (((s32) lbl_803475CC == 6) && (lbl_80311AC0.number == 0x74) && (lbl_80311AC0.variant == 0x61)) {
                    useScenePass3 = 1;
                }
                if (useScenePass3 != 0) {
                    remainingBytes5 = drawQueueBufferCapacity - drawQueueBytesUsed;
                    listBuffer3 = drawQueueWritePointer;
                    if ((s32) lbl_803475D8 != 0) {
                        listBuffer3 = 0;
                    }
                    if (listBuffer3 != 0) {
                        GXFlush();
                        if ((s32) drawQueueRecordingStarted == 0) {
                            fn_802A8E50(listBuffer3, drawQueueBufferCapacity, 6);
                            drawQueueRecordingStarted = 1;
                        } else {
                            fn_802A8D64(listBuffer3, remainingBytes5, 6);
                        }
                        GXResetWriteGatherPipe();
                    } else {
                        fn_802A8E50(listBuffer3, remainingBytes5, 6);
                    }
                } else {
                    remainingBytes6 = drawQueueBufferCapacity - drawQueueBytesUsed;
                    listBuffer4 = drawQueueWritePointer;
                    if ((s32) lbl_803475D8 != 0) {
                        listBuffer4 = 0;
                    }
                    if (listBuffer4 != 0) {
                        GXFlush();
                        if ((s32) drawQueueRecordingStarted == 0) {
                            fn_802A8E50(listBuffer4, drawQueueBufferCapacity, 4);
                            drawQueueRecordingStarted = 1;
                        } else {
                            fn_802A8D64(listBuffer4, remainingBytes6, 4);
                        }
                        GXResetWriteGatherPipe();
                    } else {
                        fn_802A8E50(listBuffer4, remainingBytes6, 4);
                    }
                }
                drawStateApplyFog();
            }
            disableDepthWrite4 = resolvedFlags & 0x4000;
            if (disableDepthWrite4 != 0) {
                fn_80296EEC(1, 3, 0);
            }
            drawDispatchPendingRequest();
            if (disableDepthWrite4 != 0) {
                fn_80296EEC(1, 3, 1);
            }
            if (resolvedFlags & 0x800) {
                if (drawPendingOperation & 0xF) {
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        if ((s32) drawQueueSortOverride == 1) {
                            sortDepth10 = 1.4100554e9f;
                        } else if ((s32) drawQueueSortOverride == 2) {
                            sortDepth10 = 100.0f;
                        } else {
                            njCalcPoint(0, &drawPendingModel->position, &transformedPosition5);
                            sortDepth10 = (transformedPosition5.z * transformedPosition5.z) + ((transformedPosition5.x * transformedPosition5.x) + (transformedPosition5.y * transformedPosition5.y));
                            if (sortDepth10 > 1.4100554e9f) {
                                sortDepth10 = 1.4100554e9f;
                            }
                        }
                        drawQueueInsertDisplayList(9, 10000.0f + sortDepth10);
                    }
                } else if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    if ((s32) drawQueueSortOverride == 1) {
                        sortDepth11 = 1.4100554e9f;
                    } else if ((s32) drawQueueSortOverride == 2) {
                        sortDepth11 = 100.0f;
                    } else {
                        njCalcPoint(0, &drawPendingObject->position, &transformedPosition6);
                        sortDepth11 = (transformedPosition6.z * transformedPosition6.z) + ((transformedPosition6.x * transformedPosition6.x) + (transformedPosition6.y * transformedPosition6.y));
                        if (sortDepth11 > 1.4100554e9f) {
                            sortDepth11 = 1.4100554e9f;
                        }
                    }
                    drawQueueInsertDisplayList(9, 10000.0f + sortDepth11);
                }
            } else if (resolvedFlags & 0x80) {
                if (drawPendingOperation & 0xF) {
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        if ((s32) drawQueueSortOverride == 1) {
                            sortDepth12 = 1.4100554e9f;
                        } else if ((s32) drawQueueSortOverride == 2) {
                            sortDepth12 = 100.0f;
                        } else {
                            njCalcPoint(0, &drawPendingModel->position, &transformedPosition7);
                            sortDepth12 = (transformedPosition7.z * transformedPosition7.z) + ((transformedPosition7.x * transformedPosition7.x) + (transformedPosition7.y * transformedPosition7.y));
                            if (sortDepth12 > 1.4100554e9f) {
                                sortDepth12 = 1.4100554e9f;
                            }
                        }
                        drawQueueInsertDisplayList(3, 10000.0f + sortDepth12);
                    }
                } else if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    if ((s32) drawQueueSortOverride == 1) {
                        sortDepth13 = 1.4100554e9f;
                    } else if ((s32) drawQueueSortOverride == 2) {
                        sortDepth13 = 100.0f;
                    } else {
                        njCalcPoint(0, &drawPendingObject->position, &transformedPosition8);
                        sortDepth13 = (transformedPosition8.z * transformedPosition8.z) + ((transformedPosition8.x * transformedPosition8.x) + (transformedPosition8.y * transformedPosition8.y));
                        if (sortDepth13 > 1.4100554e9f) {
                            sortDepth13 = 1.4100554e9f;
                        }
                    }
                    drawQueueInsertDisplayList(3, 10000.0f + sortDepth13);
                }
            } else if (drawPendingOperation & 0xF) {
                if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    if ((s32) drawQueueSortOverride == 1) {
                        sortDepth2 = 1.4100554e9f;
                    } else if ((s32) drawQueueSortOverride == 2) {
                        sortDepth2 = 100.0f;
                    } else {
                        njCalcPoint(0, &drawPendingModel->position, &transformedPosition9);
                        sortDepth2 = (transformedPosition9.z * transformedPosition9.z) + ((transformedPosition9.x * transformedPosition9.x) + (transformedPosition9.y * transformedPosition9.y));
                        if (sortDepth2 > 1.4100554e9f) {
                            sortDepth2 = 1.4100554e9f;
                        }
                    }
                    drawQueueInsertDisplayList(2, 10000.0f + sortDepth2);
                }
            } else if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                if ((s32) drawQueueSortOverride == 1) {
                    sortDepth3 = 1.4100554e9f;
                } else if ((s32) drawQueueSortOverride == 2) {
                    sortDepth3 = 100.0f;
                } else {
                    njCalcPoint(0, &drawPendingObject->position, &transformedPosition10);
                    sortDepth3 = (transformedPosition10.z * transformedPosition10.z) + ((transformedPosition10.x * transformedPosition10.x) + (transformedPosition10.y * transformedPosition10.y));
                    if (sortDepth3 > 1.4100554e9f) {
                        sortDepth3 = 1.4100554e9f;
                    }
                }
                drawQueueInsertDisplayList(2, 10000.0f + sortDepth3);
            }
        }
        if (!(resolvedFlags & 0x200)) {
            if (resolvedFlags & 0x100) {
                if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    remainingBytes7 = drawQueueBufferCapacity - drawQueueBytesUsed;
                    listBuffer5 = drawQueueWritePointer;
                    if ((s32) lbl_803475D8 != 0) {
                        listBuffer5 = 0;
                    }
                    if (listBuffer5 != 0) {
                        GXFlush();
                        if ((s32) drawQueueRecordingStarted == 0) {
                            fn_802A8E50(listBuffer5, drawQueueBufferCapacity, 2);
                            drawQueueRecordingStarted = 1;
                        } else {
                            fn_802A8D64(listBuffer5, remainingBytes7, 2);
                        }
                        GXResetWriteGatherPipe();
                    } else {
                        fn_802A8E50(listBuffer5, remainingBytes7, 2);
                    }
                    drawStateApplyFog();
                }
                drawDispatchPendingRequest();
                if (drawPendingOperation & 0xF) {
                    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                        if ((s32) drawQueueSortOverride == 1) {
                            sortDepth4 = 1.4100554e9f;
                        } else if ((s32) drawQueueSortOverride == 2) {
                            sortDepth4 = 100.0f;
                        } else {
                            njCalcPoint(0, &drawPendingModel->position, &transformedPosition11);
                            sortDepth4 = (transformedPosition11.z * transformedPosition11.z) + ((transformedPosition11.x * transformedPosition11.x) + (transformedPosition11.y * transformedPosition11.y));
                            if (sortDepth4 > 1.4100554e9f) {
                                sortDepth4 = 1.4100554e9f;
                            }
                        }
                        drawQueueInsertDisplayList(0, 10000.0f + sortDepth4);
                    }
                } else if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
                    if ((s32) drawQueueSortOverride == 1) {
                        sortDepth5 = 1.4100554e9f;
                    } else if ((s32) drawQueueSortOverride == 2) {
                        sortDepth5 = 100.0f;
                    } else {
                        njCalcPoint(0, &drawPendingObject->position, &transformedPosition12);
                        sortDepth5 = (transformedPosition12.z * transformedPosition12.z) + ((transformedPosition12.x * transformedPosition12.x) + (transformedPosition12.y * transformedPosition12.y));
                        if (sortDepth5 > 1.4100554e9f) {
                            sortDepth5 = 1.4100554e9f;
                        }
                    }
                    drawQueueInsertDisplayList(0, 10000.0f + sortDepth5);
                }
            } else {
                fn_802A8E50(0, 0U, 2);
                drawDispatchPendingRequest();
                fn_802A8BA4();
                lbl_80346A50 = 1;
            }
        }
#ifdef PORT_GUEST
        port_sky_repeated_draw = 0;
#endif
    } else {
        if ((lbl_80311AC0.number == 0x217) && (resolvedFlags & 0x4000)) {
            fn_80296EEC(1, 3, 0);
        }
        drawDispatchPendingRequest();
        if ((lbl_80311AC0.number == 0x217) && (resolvedFlags & 0x4000)) {
            fn_80296EEC(1, 3, 1);
        }
    }
#ifdef PORT_GUEST
request_done:
#endif
    if (resolvedFlags & 0x2000) {
        fn_8029CFF8(0);
    }
    drawPendingOperation = 0;
    drawPendingModel = 0;
    drawPendingObject = 0;
    drawPendingMotion = 0;
    drawPendingShapeMotion = 0;
    drawPendingMotionLink = 0;
    drawPendingShapeMotionLink = 0;
    drawPendingFrameOrBlendRate = 0.0f;
    drawPendingFlags = 0;
    switch ((s32) drawSceneClipOverride) {                   /* switch 3; irregular */
    case 2:                                         /* switch 3 */
        lbl_80345850[0] = 60000.0f;
        break;
    case 3:                                         /* switch 3 */
        njClipZ(-1.0f, -60000.0f);
        break;
    case 1:                                         /* switch 3 */
        njClipZ(-1.0f, -60000.0f);
        break;
    }
    drawSceneClipOverride = 0;
    if ((lbl_80311AC0.number == 0x11) && (lbl_80311AC0.variant == 0x61)) {
        lbl_80346820 = 0x80;
    }
}

void drawApplySceneOverrides(void) {
    s32 sceneVariant;
    s32 variant;
    drawSceneClipOverride = 0;
    sceneVariant = 0x61;
    if (lbl_80311AC0.number == 0x74 && lbl_803475CC != 7) {
        variant = (s8) lbl_80311AC0.variant;
        if (variant == 0x66) {
            drawSceneClipOverride = 1;
            njClipZ(-1.0f, -1000000.0f);
        } else if (variant == sceneVariant) {
            drawSceneClipOverride = 2;
            lbl_80345850[0] = 1900.0f;
        } else if (variant == 0x63) {
            if (lbl_80310B3C.flags164 & 0x200) {
                drawSceneClipOverride = 3;
                njClipZ(-1.0f, -400.0f);
            }
        }
    }
    if (lbl_80311AC0.number == 0x11 && lbl_80311AC0.variant == sceneVariant) {
        lbl_80346820 = 0xC0;
    }
}

void drawDispatchPendingRequest(void) {
    if ((drawOverrideFlags & 0x400000) && ((s32) drawPendingOperation == 0x10)) {
        modelDrawTwoPointLitTree(drawPendingObject);
        return;
    }
    switch ((s32) drawPendingOperation) {                   /* irregular */
    case 0x1:
        fn_802890A4(drawPendingModel);
        return;
    case 0x2:
        fn_802873BC(drawPendingModel);
        return;
    case 0x4:
        fn_80287C14(drawPendingModel);
        return;
    case 0x8:
        fn_8028AB48(drawPendingModel);
        return;
    case 0x10:
        fn_80288FC8(drawPendingObject);
        return;
    case 0x20:
        fn_802872D4(drawPendingObject);
        return;
    case 0x40:
        fn_80287B38(drawPendingObject);
        return;
    case 0x80:
        fn_8028AA60(drawPendingObject);
        return;
    case 0x1000:
        fn_80292C74(drawPendingObject, drawPendingMotion, drawPendingFrameOrBlendRate);
        return;
    case 0x2000:
        fn_80292D88(drawPendingObject, drawPendingMotion, drawPendingFrameOrBlendRate);
        return;
    case 0x4000:
        fn_80293310(drawPendingObject, drawPendingMotion, drawPendingFrameOrBlendRate);
        return;
    case 0x8000:
        fn_80293424(drawPendingObject, drawPendingMotion, drawPendingFrameOrBlendRate);
        return;
    case 0x10000:
        njDrawMotionShapeMode1(drawPendingObject, drawPendingMotion, drawPendingShapeMotion, drawPendingFrameOrBlendRate);
        return;
    case 0x20000:
        njDrawMotionShapeMode0(drawPendingObject, drawPendingMotion, drawPendingShapeMotion, drawPendingFrameOrBlendRate);
        return;
    case 0x40000:
        njDrawMotionShapeMode2(drawPendingObject, drawPendingMotion, drawPendingShapeMotion, drawPendingFrameOrBlendRate);
        return;
    case 0x80000:
        njDrawMotionShapeMode4(drawPendingObject, drawPendingMotion, drawPendingShapeMotion, drawPendingFrameOrBlendRate);
        return;
    case 0x100000:
        fn_80292EA8(drawPendingObject, drawPendingMotionLink, drawPendingFrameOrBlendRate);
        return;
    case 0x200000:
        fn_80292FBC(drawPendingObject, drawPendingMotionLink, drawPendingFrameOrBlendRate);
        return;
    case 0x400000:
        fn_802930DC(drawPendingObject, drawPendingMotionLink, drawPendingFrameOrBlendRate);
        return;
    case 0x800000:
        fn_802931F0(drawPendingObject, drawPendingMotionLink, drawPendingFrameOrBlendRate);
        return;
    case 0x1000000:
        njDrawMotionShapeLinksMode1(drawPendingObject, drawPendingMotionLink, drawPendingShapeMotionLink, drawPendingFrameOrBlendRate);
        return;
    case 0x2000000:
        njDrawMotionShapeLinksMode0(drawPendingObject, drawPendingMotionLink, drawPendingShapeMotionLink, drawPendingFrameOrBlendRate);
        return;
    case 0x4000000:
        njDrawMotionShapeLinksMode2(drawPendingObject, drawPendingMotionLink, drawPendingShapeMotionLink, drawPendingFrameOrBlendRate);
        return;
    case 0x8000000:
        njDrawMotionShapeLinksMode4(drawPendingObject, drawPendingMotionLink, drawPendingShapeMotionLink, drawPendingFrameOrBlendRate);
        /* fallthrough */
        return;
    }
}

/* NON_MATCHING: drawResolveSubmissionFlags - pass 1: Flag temporaries hoist low-bit extraction and change register allocation; unsigned bit composition reviewed. */
u32 drawResolveSubmissionFlags(u32 flags) {
    u32 resolvedFlags;
    u32 baseFlags;

    baseFlags = drawOverrideFlags | (flags & 0x7F);
    if (drawOverrideFlags == 0x80000U) {
        baseFlags = flags;
    }
    resolvedFlags = baseFlags;
    if (((s32) drawDefaultFlags != 0) && !(flags & 0xFFFFFF00)) {
        resolvedFlags = baseFlags | (drawDefaultFlags | (flags & 0x7F));
    }
    if (resolvedFlags & 0x2000) {
        fn_8029CFF8(1);
    }
    return resolvedFlags;
}

void drawClearDefaultFlags(void) {
    drawDefaultFlags = 0;
}

void drawSetDefaultFlags(u32 flags) {
    drawDefaultFlags = flags;
}

u32 drawGetOverrideFlags(void) {
    return drawOverrideFlags;
}

void drawSetOverrideFlags(u32 flags) {
    drawOverrideFlags = flags;
}

void drawQueueAdvanceBuffer(u32 size) {
    u32 usedBytes;

    if ((s32) drawQueueAllocated != 0) {
        usedBytes = drawQueueBytesUsed + size;
        drawQueueBytesUsed = usedBytes;
        drawQueueWritePointer = drawQueueBufferBase + usedBytes;
        if ((s32) drawQueuePeakBytesUsed < (s32) usedBytes) {
            drawQueuePeakBytesUsed = (s32) usedBytes;
        }
    }
}

s32 drawQueueGetRemainingBytes(void) {
    s32 remaining = 0;
    if (drawQueueAllocated != 0) {
        remaining = (s32) (drawQueueBufferCapacity - drawQueueBytesUsed);
    }
    return remaining;
}

void *drawQueueGetWritePointer(void) {
    void *buffer = 0;
    if (drawQueueAllocated != 0) {
        buffer = drawQueueWritePointer;
    }
    return buffer;
}

/* NON_MATCHING: drawQueueInsertDisplayList - pass 1: Typed list search folds redundant branches and reorders high-water loads; target/C instructions agree in 14400 edge cases. */
void drawQueueInsertDisplayList(s32 layer, f32 depth) {
    DrawQueueNode *cursor, *lower, *upper, *node;
    u32 size, remainder, used;
    s32 invalid = 0;

    size = fn_802A8BA4();
    lbl_80346A50 = 1;
    if (size != 0) {
        remainder = size & 0x1F;
        if (size <= 0x20 || remainder != 0) {
            invalid = 1;
            /* [V] The original adds the low five bits, rather than padding
             * to the next 32-byte boundary, and suppresses this list.
             */
            size += remainder;
        }
        cursor = &drawQueueNodePool[layer * 3 + 1];
        /* [V] Bare bge includes unordered: NaN follows the next-link search.
         * The two interior comparisons require ordered strict greater-than.
         */
        if (cursor->depth < depth) {
            lower = cursor;
            for (;;) {
                upper = lower->previous;
                if (upper->previous == 0) break;
                if (upper->depth > depth && depth > lower->depth) break;
                lower = upper;
                if (upper == 0) { lower = 0; break; }
            }
        } else {
            for (;;) {
                lower = cursor->next;
                if (lower != 0) {
                    if (cursor->depth > depth && depth > lower->depth) break;
                    cursor = lower;
                    if (lower == 0) { lower = 0; break; }
                } else {
                    lower = cursor;
                    break;
                }
            }
        }
        if (lower != 0) {
            upper = lower->previous;
            node = &drawQueueNodePool[drawQueueNodesUsed];
            lower->previous = node;
            upper->next = node;
            node->previous = upper;
            node->next = lower;
            node->depth = depth;
            if (invalid != 0) node->displayList = 0;
            else node->displayList = drawQueueWritePointer;
        }
        used = drawQueueBytesUsed + size;
        drawQueueBytesUsed = used;
        drawQueueWritePointer = drawQueueBufferBase + used;
        drawQueueNodesUsed = (s16) (drawQueueNodesUsed + 1);
        if (drawQueuePeakBytesUsed < (s32) used) drawQueuePeakBytesUsed = (s32) used;
        if (drawQueuePeakNodesUsed < drawQueueNodesUsed) drawQueuePeakNodesUsed = drawQueueNodesUsed;
    }
}

/* [V] The caller at 80055F0C supplies queue 7 in r3; f1 carries depth.
 * The original forwards r3 unchanged to drawQueueInsertDisplayList.
 */
void drawQueueTryInsertDisplayList(s32 layer, f32 depth) {
    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
        drawQueueInsertDisplayList(layer, 10000.0f + depth);
    }
}

void drawQueueBeginPrimitiveList(void) {
    void *listBuffer;
    u32 remainingBytes;

    if (((s16) drawQueueNodesUsed < 0x400) && ((u32) drawQueueBufferCapacity > (u32) drawQueueBytesUsed) && ((s32) drawQueueAllocated != 0) && ((s32) drawQueueEnabled != 0)) {
        remainingBytes = drawQueueBufferCapacity - drawQueueBytesUsed;
        listBuffer = drawQueueWritePointer;
        if ((s32) lbl_803475D8 != 0) {
            listBuffer = 0;
        }
        if (listBuffer != 0) {
            GXFlush();
            if ((s32) drawQueueRecordingStarted == 0) {
                fn_802A8E50(listBuffer, drawQueueBufferCapacity, 3);
                drawQueueRecordingStarted = 1;
            } else {
                fn_802A8D64(listBuffer, remainingBytes, 3);
            }
            GXResetWriteGatherPipe();
        } else {
            fn_802A8E50(listBuffer, remainingBytes, 3);
        }
        drawStateApplyFog();
    }
}

void drawQueueClearSortOverride(void) {
    if ((s32) drawQueueEnabled != 0) {
        drawQueueSortOverride = 0;
    }
}

void drawQueueForceNearSortDepth(void) {
    if ((s32) drawQueueEnabled != 0) {
        drawQueueSortOverride = 2;
    }
}

void drawQueueBeginDisplayList(void *buffer, u32 remainingBytes, s32 passMode) {
    if ((s32) lbl_803475D8 != 0) {
        buffer = 0;
    }
    if (buffer != 0) {
        GXFlush();
        if ((s32) drawQueueRecordingStarted == 0) {
            fn_802A8E50(buffer, drawQueueBufferCapacity, passMode);
            drawQueueRecordingStarted = 1;
        } else {
            fn_802A8D64(buffer, remainingBytes, passMode);
        }
        GXResetWriteGatherPipe();
        return;
    }
    fn_802A8E50(buffer, remainingBytes, passMode);
}

void drawQueueRenderAll(void) {
    DrawQueueNode *layer1Node;
    DrawQueueNode *layer9Node;
    DrawQueueNode *layer0Node;
    DrawQueueNode *layer3Node;
    DrawQueueNode *layer4Node;
    DrawQueueNode *layer5Node;
    DrawQueueNode *layer2Node;
    DrawQueueNode *layer6Node;
    DrawQueueNode *layer7Node;
    DrawQueueNode *layer8Node;

    if (((s32) drawQueueAllocated != 0) && ((s32) lbl_803475D8 == 0)) {
        if ((s32) lbl_803475CC == 6) {
            fogApplyCurrentSettings();
        }
        fn_80286EE8();
        fn_8028B498();
        layer1Node = lbl_80308CB8[1];
        while (layer1Node != 0) {
            if (layer1Node->displayList != 0) {
                GXFlush();
                fn_802A8AE4(layer1Node->displayList);
                layer1Node->displayList = 0;
            }
            layer1Node = layer1Node->next;
        }
        if ((s32) lbl_803475CC == 6) {
            fogDisableForDraw();
        }
        drawRenderCaptureLists();
        if ((s32) lbl_803475CC == 6) {
            fogApplyCurrentSettings();
        }
        layer0Node = lbl_80308CB8[0];
        while (layer0Node != 0) {
            if (layer0Node->displayList != 0) {
                GXFlush();
                fn_802A8AE4(layer0Node->displayList);
                layer0Node->displayList = 0;
            }
            layer0Node = layer0Node->next;
        }
        layer3Node = lbl_80308CB8[3];
        while (layer3Node != 0) {
            if (layer3Node->displayList != 0) {
                GXFlush();
                fn_802A8AE4(layer3Node->displayList);
                layer3Node->displayList = 0;
            }
            layer3Node = layer3Node->next;
        }
        layer4Node = lbl_80308CB8[4];
        while (layer4Node != 0) {
            if (layer4Node->displayList != 0) {
                GXFlush();
                fn_802A8AE4(layer4Node->displayList);
                layer4Node->displayList = 0;
            }
            layer4Node = layer4Node->next;
        }
        layer5Node = lbl_80308CB8[5];
        while (layer5Node != 0) {
            if (layer5Node->displayList != 0) {
                GXFlush();
                fn_802A8AE4(layer5Node->displayList);
                layer5Node->displayList = 0;
            }
            layer5Node = layer5Node->next;
        }
        layer2Node = lbl_80308CB8[2];
        while (layer2Node != 0) {
            if (layer2Node->displayList != 0) {
                GXFlush();
                fn_802A8AE4(layer2Node->displayList);
                layer2Node->displayList = 0;
            }
            layer2Node = layer2Node->next;
        }
        layer6Node = lbl_80308CB8[6];
        while (layer6Node != 0) {
            if (layer6Node->displayList != 0) {
                GXFlush();
                fn_802A8AE4(layer6Node->displayList);
                layer6Node->displayList = 0;
            }
            layer6Node = layer6Node->next;
        }
        layer7Node = lbl_80308CB8[7];
        while (layer7Node != 0) {
            if (layer7Node->displayList != 0) {
                GXFlush();
                fn_802A8AE4(layer7Node->displayList);
                layer7Node->displayList = 0;
            }
            layer7Node = layer7Node->next;
        }
        layer8Node = lbl_80308CB8[8];
        while (layer8Node != 0) {
            if (layer8Node->displayList != 0) {
                GXFlush();
                fn_802A8AE4(layer8Node->displayList);
                layer8Node->displayList = 0;
            }
            layer8Node = layer8Node->next;
        }
        layer9Node = lbl_80308CB8[9];
        while (layer9Node != 0) {
            if (layer9Node->displayList != 0) {
                gfxClearDepthBuffer();
                GXFlush();
                fn_802A8AE4(layer9Node->displayList);
                layer9Node->displayList = 0;
            }
            layer9Node = layer9Node->next;
        }
        if ((s32) lbl_803475CC == 6) {
            fogDisableForDraw();
        }
    }
}

void drawQueueBeginFrame(void) {
    if ((s32) drawQueueAllocated != 0) {
        drawOverrideFlags = 0x80000;
        drawQueueResetLists();
    }
}

/* NON_MATCHING: drawQueueResetLists - pass 1: Typed queue-head address temporaries change register allocation; all three sentinels and external short literal preserved. */
void drawQueueResetLists(void) {
    DrawQueueNode **head;
    u32 layer;
    drawQueueBytesUsed = 0;
    drawQueueWritePointer = drawQueueBufferBase;
    memset(drawQueueNodePool, 0, 0x4000U);
    drawQueueNodesUsed = 0;
    head = lbl_80308CB8;
    for (layer = 0; layer < drawQueueLayerCount; ++layer, ++head) {
        *head = &drawQueueNodePool[drawQueueNodesUsed];
        (*head)[0].displayList = 0;
        (*head)[0].previous = 0;
        (*head)[0].next = *head + 1;
        (*head)[0].depth = 1.4100654e9f;
        (*head)[1].displayList = 0;
        (*head)[1].previous = *head;
        (*head)[1].next = *head + 2;
        (*head)[1].depth = 9e8f;
        (*head)[2].displayList = 0;
        (*head)[2].previous = *head + 1;
        (*head)[2].next = 0;
        (*head)[2].depth = 0.0f;
        drawQueueNodesUsed = (s16) (drawQueueNodesUsed + 3);
    }
    drawQueueSortOverride = 0;
    drawQueueRecordingStarted = 0;
    drawResetCaptureLists();
    fn_80290A60(0x2D, lbl_8034BD54);
}

/* NON_MATCHING: drawQueueEnable - pass 1: Boolean normalization uses r0 instead of r3; all nonzero input words still enable rendering. */
void drawQueueEnable(void) {
    drawQueueEnabled = drawQueueAllocated != 0;
}

void drawQueueFreeBuffers(void) {
    if ((s32) drawQueueAllocated != 0) {
        drawQueueAllocated = 0;
        OSFreeToHeap(mainFileHeap, drawQueueBufferBase);
        OSFreeToHeap(mainFileHeap, drawQueueNodePool);
    }
}

void drawResetAlphaReference(void) {
    lbl_80346820 = 0x80;
}

void drawSetAlphaReference(u8 reference) {
    lbl_80346820 = reference;
}

/* NON_MATCHING: drawQueueAllocateBuffers - pass 1: Array-head addressing emits addi/stw instead of stwu; allocation-failure state and initialization order reviewed. */
void drawQueueAllocateBuffers(void) {
    void *nodePool;
    void *displayListBuffer;

    drawQueueBufferCapacity = 0x16FE00;
    nodePool = OSAllocFromHeapClear(mainFileHeap, 0x4000U);
    drawQueueNodePool = nodePool;
    if (nodePool != 0) {
        displayListBuffer = OSAllocFromHeapClear(mainFileHeap, drawQueueBufferCapacity);
        drawQueueBufferBase = displayListBuffer;
        if (displayListBuffer != 0) {
            drawQueueAllocated = 1;
        } else {
            drawQueueAllocated = 0;
        }
    }
    lbl_80308CB8[0] = 0;
    lbl_80308CB8[1] = 0;
    lbl_80308CB8[2] = 0;
    lbl_80308CB8[3] = 0;
    lbl_80308CB8[4] = 0;
    lbl_80308CB8[5] = 0;
    lbl_80308CB8[6] = 0;
    lbl_80308CB8[7] = 0;
    lbl_80308CB8[8] = 0;
    drawQueueNodesUsed = 0;
    drawQueuePeakNodesUsed = 0;
    drawQueueLayerCount = 0xAU;
    lbl_80308CB8[9] = 0;
    drawQueuePeakBytesUsed = 0;
    drawOverrideFlags = 0;
    drawDefaultFlags = 0;
    lbl_80346820 = 0x80;
    drawQueueEnabled = 0;
}

void dvdClearMediaChangeLatch(void) {
    dvdMediaChangeState.mediaChanged = 0;
}

s32 dvdGetMediaChangeLatch(void) {
    return dvdMediaChangeState.mediaChanged;
}

s32 sysRunErrorScreen(void) {
    f32 savedTextPriority;
    s32 errorIndex;
    const DrawErrorLine *errorLine;
    s32 waitingForDrive;
    s32 lineIndex;

    waitingForDrive = 1;
    savedTextPriority = textGetPriority();
    textSetPriority(lbl_8034BD58);
    textPushColor();
    textSetColor(-1U);
    padRumbleStop(0);
    while (waitingForDrive != 0) {
        gfxEndFrame();
        njSetBackColor(0xFF000000U, 0xFF000000U, 0xFF000000U);
        padUpdateControllerState();
        padUpdateInputState();
        padUpdateButtonRepeat();
        mainPollResetRequest(1);
        fioUpdateDriveStatus();
        akFioGetDvdStatus();
        errorIndex = dvdGetDriveErrorIndex();
        if (errorIndex != -1) {
            lineIndex = 0;
            errorLine = lbl_802F60E8[errorIndex];
            do {
                textQueueString(errorLine->x, errorLine->y, errorLine->text);
                lineIndex += 1;
                errorLine += 1;
            } while (lineIndex < 3);
            textDrawQueuedEntries();
        }
        if (errorIndex == -1) {
            waitingForDrive = 0;
        }
        if (mainIsFrameLoopRunning() == 0) {
            GXDrawDone();
            GXDrawDone();
            GXDrawDone();
            fn_801CAE90();
            padStopMotorAndRecalibrate();
            sndStopAllSequencesAndStreams();
            sndQuit();
            OSDestroyHeap(mainGeneralHeap);
            OSDestroyHeap(mainFontAndTextureHeap);
            OSDestroyHeap(mainSoundGroupHeap);
            OSDestroyHeap(mainNinjaAndFallbackHeap);
            OSDestroyHeap(mainFileHeap);
            OSResetSystem(1, 0U, 0);
            for (;;) {}
        }
    }
    textPopColor(1);
    textSetPriority(savedTextPriority);
    return 0;
}

s32 dvdGetDriveErrorIndex(void) {
    s32 driveStatus;

    driveStatus = DVDGetDriveStatus();
    switch (driveStatus) {
    case -1:
        return 0;
    case 4:
        dvdMediaChangeState.mediaChanged = 1;
        return 1;
    case 5:
        dvdMediaChangeState.mediaChanged = 1;
        return 2;
    case 6:
        dvdMediaChangeState.mediaChanged = 1;
        return 3;
    case 11:
        return 4;
    default:
        return -1;
    }
}

/* NON_MATCHING: drawRenderCaptureLists - pass 1: Typed array iterator and unsigned byte equality change registers/comparisons; cleanup order and region branches reviewed. */
void drawRenderCaptureLists(void) {
    s32 listIndex;
    void **listSlot;

    if ((s32) drawCaptureListCount != 0) {
        fn_802AC160(mainDrawFramebuffer, mainDrawFramebuffer + 0x4B000, 1);
        fn_802AB608();
        listIndex = 0;
        listSlot = lbl_80308CF0;
        while (listIndex < (s32) drawCaptureListCount) {
            if ((void *) *listSlot != 0) {
                fn_802A8AE4(*listSlot);
                *listSlot = 0;
            }
            listSlot += 1;
            listIndex += 1;
        }
        if ((lbl_80311AC0.number == 0x7F) && (lbl_80311AC0.variant == 0x62)) {
            fn_802AC2EC(0);
            fn_802AB460(lbl_80346828, lbl_80346828, lbl_80346828);
        } else if ((lbl_80311AC0.number == 0x74) && (lbl_80311AC0.variant == 0x65) && (lbl_80310B3C.flags88 & 0x2000)) {
            fn_802AC2EC(0);
            fn_802AB460(lbl_8034682C, lbl_8034682C, lbl_8034682C);
        } else {
            fn_802AC2EC(1);
            fn_802AB460(lbl_8034BD60, lbl_8034BD60, lbl_8034BD60);
        }
        drawCaptureListCount = 0;
    }
}

/* NON_MATCHING: drawRecordCaptureObject - pass 1: Typed region loads and saved temporaries schedule differently; null/empty/full capture paths reviewed. */
void drawRecordCaptureObject(DrawObject *object, const DrawRegion *region) {
    s32 remainingBytes;
    s32 hasDisplayList;
    u32 displayListSize;
    void *listBuffer;

    hasDisplayList = 0;
    if ((lbl_80311AC0.number == 0xEF) && (lbl_80311AC0.variant == 0x61)) {
        drawCaptureListCount = 0;
        return;
    }
    if ((s32) drawCaptureListCount < 0x40) {
        if ((lbl_80311AC0.number >= 0x1F4) && (lbl_80311AC0.number <= 0x257)) {
            fn_80288C28(1, lbl_8034BD64, lbl_8034BD68);
        } else if ((lbl_80311AC0.number == 0xCC) && (lbl_80311AC0.variant == 0x61)) {
            fn_80288C28(1, lbl_8034BD64, lbl_8034BD68);
        } else if ((lbl_80311AC0.number == 0xD) && (lbl_80311AC0.variant == 0x62)) {
            fn_80288C28(1, lbl_8034BD64, lbl_8034BD6C);
        } else if ((lbl_80311AC0.number == 0xD) && (lbl_80311AC0.variant == 0x65)) {
            fn_80288C28(1, lbl_8034BD64, lbl_8034BD6C);
        } else {
            fn_80288C28(1, lbl_8034BD64, lbl_8034BD70);
        }
        listBuffer = drawQueueGetWritePointer();
        remainingBytes = drawQueueGetRemainingBytes();
        if ((listBuffer != 0) && (remainingBytes != 0)) {
            njPushMatrixEx();
            fn_80286EE8();
            fn_8028B498();
            drawQueueBeginDisplayList(listBuffer, (u32) remainingBytes, 1);
            fn_802AC2F4(object);
            displayListSize = fn_802A8BA4();
            njPopMatrixEx();
            lbl_80346A50 = 1;
            if ((s32) displayListSize != 0) {
                hasDisplayList = 1;
            }
            if (hasDisplayList != 0) {
                lbl_80308CF0[drawCaptureListCount] = listBuffer;
                drawQueueAdvanceBuffer(displayListSize);
                drawCaptureListCount += 1;
                lbl_80308CE0.x = (f32) region->x;
                lbl_80308CE0.y = (f32) region->y;
                lbl_80308CE0.width = (f32) region->width;
                lbl_80308CE0.height = (f32) region->height;
            }
        }
        fn_80288C28(0, lbl_8034BD64, lbl_8034BD70);
    }
}

/* NON_MATCHING: drawResetCaptureLists - pass 1: Named region fields emit fixed stores instead of pointer-update stores; all four f32 fields receive the external literal. */
void drawResetCaptureLists(void) {
    lbl_80347270 = 0;
    drawCaptureListCount = 0;
    memset(lbl_80308CF0, 0, 0x100U);
    lbl_80308CE0.x = lbl_8034BD74;
    lbl_80308CE0.y = lbl_8034BD74;
    lbl_80308CE0.width = lbl_8034BD74;
    lbl_80308CE0.height = lbl_8034BD74;
}

/* NON_MATCHING: drawInitializeCaptureLists - pass 1: Named region fields emit fixed stores instead of pointer-update stores; all four f32 fields receive the external literal. */
void drawInitializeCaptureLists(void) {
    lbl_80347270 = 0;
    drawCaptureListCount = 0;
    memset(lbl_80308CF0, 0, 0x100U);
    lbl_80308CE0.x = lbl_8034BD74;
    lbl_80308CE0.y = lbl_8034BD74;
    lbl_80308CE0.width = lbl_8034BD74;
    lbl_80308CE0.height = lbl_8034BD74;
}

