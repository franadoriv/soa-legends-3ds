#include "game/model/model_two_point_lit_vertices.h"

/* UNIT_STATUS: Matching */

extern ModelLitVertexChunkState lbl_80316930;
extern u32 lbl_80347EF4, lbl_80347EF8;
extern void fn_802A5D20(u32, ModelLitVertex *, ModelLitVertex *);
#ifdef PORT_GUEST
extern s32 port_sky_repeated_draw, lbl_80347884;
extern s32 fn_802A8ADC(void);
#endif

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
#ifdef PORT_GUEST
            /* The two-point drawer submits sourceVertices and a fixed normal, never these scratch
             * vertices. Leave the counters and pointers intact on every pass. Only the final walk
             * needs to leave the transformed slots for other drawers. */
            if (!port_sky_repeated_draw || (lbl_80347884 && fn_802A8ADC() == 2))
#endif
                fn_802A5D20(vertexCount, transformedChunk, (ModelLitVertex *)vertexChunks);
        }
        vertexChunks += chunkLengthWords - 1U;
    }
    return chunkTypeAndFlags;
}
