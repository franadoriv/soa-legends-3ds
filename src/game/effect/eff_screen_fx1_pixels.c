#include "game/effect/eff_screen_fx1_pixels.h"

__declspec(section ".sdata2") extern const f32 lbl_80349F98, lbl_80349F9C;
__declspec(section ".sdata2") extern const f64 lbl_80349FB8;
/* [V] The callee consumes the low coordinate halfwords; callers pass the complete
 * signed fctiwz words without a halfword conversion. */
extern void GXPeekZ(s32, s32, u32 *);

/* ORIGINAL_BUG: effScreenFx1UpdatePixels - the grayscale RGB5 path reads sample without assigning it. */
/* NON_MATCHING: effScreenFx1UpdatePixels - two source forms differ in loop register allocation, float-to-integer scheduling and conversion literal relocation. */
void effScreenFx1UpdatePixels(effScreenFx1State *filter)
{
    u32 sample;
    u32 pixel;
    s16 height = filter->height;
    s16 width = filter->width;
    f32 stepY = lbl_80349F9C / (f32)height;
    u16 *destination = filter->pixels;
    f32 stepX = lbl_80349F98 / (f32)width;
    f32 sampleY = (f32)(lbl_80349FB8 * (f64)stepY);
    f32 sampleX;
    f64 originX;
    s32 x, y, grayX, grayY;
    u16 gray;
    s32 red, green;
    u32 blue, alpha;
    s16 color;

    if (filter->flags & 8) {
        gray = (s32)(((sample >> 10) & 31) + (((sample >> 5) & 31) + (sample & 31))) / 3;
        originX = lbl_80349FB8 * (f64)stepX;
        for (grayY = 0; grayY < height; grayY++) {
            sampleX = (f32)originX;
            for (grayX = 0; grayX < width; grayX++) {
                sampleX += stepX;
                *destination++ = gray | ((gray << 10) | 0x8000 | (gray << 5));
            }
            sampleY += stepY;
        }
    } else {
        originX = lbl_80349FB8 * (f64)stepX;
        for (y = 0; y < height; y++) {
            sampleX = (f32)originX;
            for (x = 0; x < width; x++) {
                GXPeekZ((s32)sampleX, (s32)sampleY, &pixel);
                red = (u8)(pixel >> 16) >> 1;
                green = (u8)(pixel >> 8) >> 1;
                alpha = pixel >> 25;
                blue = (pixel >> 1) & 0x7F;
                color = (green & 0xF0) | (((u16)red << 4) & 0x700) |
                    ((pixel >> 5) & 7) | ((pixel >> 18) & 0x3000);
                if (alpha >= 0xE0) {
                    color = (((u16)green * 4) & 0x3E0) | (((u16)red << 7) & 0x7C00) |
                        ((blue >> 3) & 0x1F) | 0x8000;
                }
                sampleX += stepX;
                *destination++ = color;
            }
            sampleY += stepY;
        }
    }
}
