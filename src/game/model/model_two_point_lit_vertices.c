#include "game/model/model_two_point_lit_vertices.h"

/* UNIT_STATUS: Matching */

extern ModelLitVertexChunkState lbl_80316930;
extern u32 lbl_80347EF4, lbl_80347EF8;
extern void fn_802A5D20(u32, ModelLitVertex *, ModelLitVertex *);

/* ORIGINAL_BUG: modelTransformTwoPointLitVertexChunks - an initial low-byte 0xFF sentinel returns chunkTypeAndFlags (r27) without assigning it. */
s32 modelTransformTwoPointLitVertexChunks(u32 *vertexChunks, ModelLitVertex *transformedVertices)
{
    u32 chunkLengthWords;
    s32 chunkTypeAndFlags;
    u32 chunkHeader;
    u32 vertexDescriptor;
    u32 vertexCount;
    u16 destinationIndex;

    while ((u8)(chunkHeader = *vertexChunks) != 0xFF) {
        vertexDescriptor = vertexChunks[1];
        vertexChunks += 2;
        vertexCount = vertexDescriptor >> 16;
        chunkLengthWords = chunkHeader >> 16;
        destinationIndex = vertexDescriptor;
        lbl_80347EF4 += vertexCount;
        lbl_80316930.vertexCount = vertexCount;
        chunkTypeAndFlags = chunkHeader & 0x7FFF;
        lbl_80316930.sourceVertices = (ModelLitVertex *)vertexChunks;
        lbl_80347EF8 += vertexCount;
        if ((s32)(u8)chunkHeader == 0x2A) {
            ModelLitVertex *transformedChunk = &transformedVertices[destinationIndex];
            lbl_80316930.transformedVertices = transformedChunk;
            fn_802A5D20(vertexCount, transformedChunk, (ModelLitVertex *)vertexChunks);
        }
        vertexChunks += chunkLengthWords - 1U;
    }
    return chunkTypeAndFlags;
}
