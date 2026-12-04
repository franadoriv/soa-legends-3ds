/* UNIT_STATUS: Matching */
#include "game/field/moonfish_capture_line.h"

extern void fn_802AA2F0(drawLineVertexArrays *, s32, u32);

/* ORIGINAL_BUG: moonfishDrawCaptureBeamLine - only colors[0] is written, but fn_802AA2F0 with two points and flags 0x40 reads both colour words; colors[1] is stack residue. */
void moonfishDrawCaptureBeamLine(f32 *from, f32 *to)
{
    f32 positions[2][3];
    drawLineVertexArrays line;
    u8 colors[2][4];
    u32 unusedTexCoords[2];

    line.positions = positions;
    line.colors = colors;
    line.texCoords = unusedTexCoords;
    line.count = 1;
    positions[0][0] = from[0];
    positions[0][1] = from[1];
    positions[0][2] = from[2];
    positions[1][0] = to[0];
    positions[1][1] = to[1];
    positions[1][2] = to[2];
    colors[0][0] = 0xFF;
    colors[0][1] = 0x80;
    colors[0][2] = 0xFF;
    colors[0][3] = 0xFF;
    fn_802AA2F0(&line, 2, 0x40);
}
