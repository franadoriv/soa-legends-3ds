#ifndef GAME_FIELD_MOONFISH_CAPTURE_LINE_H
#define GAME_FIELD_MOONFISH_CAPTURE_LINE_H

#include "types.h"

/* [V] Four words at +0/+4/+8/+C, built in 801EA974 and passed to 802AA2F0.
 * [I] The shape is Ninja's point/colour list; field names are descriptive. */
typedef struct drawLineVertexArrays {
    f32 (*positions)[3]; u8 (*colors)[4]; u32 *texCoords; u32 count;
} drawLineVertexArrays;

void moonfishDrawCaptureBeamLine(f32 *from, f32 *to);

#endif
