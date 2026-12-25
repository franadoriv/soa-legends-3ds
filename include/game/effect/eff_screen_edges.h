#ifndef GAME_EFFECT_EFF_SCREEN_EDGES_H
#define GAME_EFFECT_EFF_SCREEN_EDGES_H

/* The effects leave out what lies off the console's 640 pixels, and the port's picture can be wider. A place across the
 * screen as those comparisons are to see it: within the console's pixels while the picture shows it, else as far past
 * them as it lies past the picture (port_hud_shift(100): what the picture shows more on each side, 0 where it is the
 * console's own; the place itself then). */
#ifdef PORT_GUEST
extern s32 port_hud_shift(s32 percent);
static f32 effScreenPlace(f32 x)
{
    f32 beside;
    if (x > 0.0f && x < 640.0f) return x;
    beside = (f32)port_hud_shift(100);
    if (beside == 0.0f) return x;
    if (x <= 0.0f) return x + beside > 0.0f ? 1.0f : x + beside;
    return x - beside < 640.0f ? 639.0f : x - beside;
}

/* The screen sprite (eff_Sprite2D) puts what is to reach the console's edges 32 pixels past them. The four corners of a
 * sprite that is not a rectangle across the whole width (gfx_span.c widens those) go on from there to the wider
 * picture's edges: a glow in a corner, a beam of light, a panel that slides in. */
#define EFF_SCREEN_PAST 32.0f
static void effScreenReach(f32 *x0, f32 *x1, f32 *x2, f32 *x3, const f32 *y, s32 triangle)
{
    f32 *x[4];
    f32 more = (f32)port_hud_shift(100) - EFF_SCREEN_PAST, low, high, past;
    s32 i;
    if (more <= 0.0f) return;
    x[0] = x0, x[1] = x1, x[2] = x2, x[3] = x3;
    low = high = *x0;
    for (i = 1; i < 4; i++) {
        if (*x[i] < low) low = *x[i];
        if (*x[i] > high) high = *x[i];
    }
    if (triangle == 0 && low <= 0.0f && high >= 640.0f) {
        for (i = 0; i < 4; i++) {
            if ((*x[i] != low && *x[i] != high) || (y[i] != y[0] && y[i] != y[2])) break;
        }
        if (i == 4) return;
    }
    for (i = 0; i < 4; i++) {
        past = *x[i] < 0.0f ? -*x[i] : *x[i] - 640.0f;
        if (past <= 0.0f) continue;
        past = past >= EFF_SCREEN_PAST ? more : past * more / EFF_SCREEN_PAST;
        *x[i] += *x[i] < 0.0f ? -past : past;
    }
}
#else
#define effScreenPlace(x) (x)
#endif

#endif
