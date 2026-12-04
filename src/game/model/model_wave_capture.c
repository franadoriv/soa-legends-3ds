#include "game/model/model_wave_capture.h"
#include "game/memory.h"

extern u8 lbl_802F9360[];

/* ORIGINAL_BUG: deformCaptureRestPositions - existing positions bypass parsing, leaving count (r19 low16), vertexChunkType (r31) and chunkCursor (SP+8) unassigned before the copy loop. */
/* NON_MATCHING: deformCaptureRestPositions - two source forms tried; the unrolled typed vertex loop has different register allocation and scheduling. */
s32 deformCaptureRestPositions(ModelChunkNode *node, ModelWaveDeformation *deformation)
{
    s16 *chunkCursor;
    s16 count;
    s16 vertexChunkType;
    f32 *vertexValues;
    u16 vertexIndex;
    s32 extraVertexWords;

    if (node->model == 0) return 0;
    if (deformation->restPositions == 0) {
        for (count = 0x20; (u16)count < 0x38; count++) {
            if (nodeFindModelChunk((u8)count, node, &chunkCursor) != 0) count = 0x39;
        }
        if ((u16)count == 0x38) return 0;
        chunkCursor++;
        vertexChunkType = *chunkCursor++;
        count = *chunkCursor++;
        chunkCursor++;
        deformation->restPositions = fn_801E1C7C(count * 12);
    }
    if (deformation->restPositions == 0) return 0;
    vertexValues = (f32 *)chunkCursor;
    for (vertexIndex = 0; vertexIndex < count; vertexIndex++) {
        extraVertexWords = lbl_802F9360[(u8)vertexChunkType - 0x20] - 3;
        deformation->restPositions[vertexIndex].x = *vertexValues++;
        deformation->restPositions[vertexIndex].y = *vertexValues++;
        deformation->restPositions[vertexIndex].z = *vertexValues++;
        vertexValues += extraVertexWords;
    }
    return 1;
}
