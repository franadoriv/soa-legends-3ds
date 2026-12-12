#include "game/field/fld_flight_hud.h"

/* [V] Complete bodies and assigned data reviewed in 8016AA0C-8016D12C.
 * Atlas coordinates, sprite rectangles, corner colors and draw records follow
 * their typed reads in 801D5DD8. [I] Original declarations are unknown. */

typedef fldFlightHudAtlas Atlas;
typedef fldFlightHudSprite Sprite;
typedef fldFlightHudImage Draw;
typedef fldFlightHudDrawArgs Args;
typedef fldFlightHudTransition Transition;
typedef fldFlightHudAltitudeWork fldHudAltitudeWork;
typedef fldFlightHudCompassWork fldHudCompassWork;
typedef fldFlightHudExtraPanelWork fldHudExtraPanelWork;
typedef fldFlightHudTask Task;
typedef struct fldHudResourceData { u8 unk0[0x20]; void *textureList; } fldHudResourceData;
typedef struct fldHudResource { u32 unk0; fldHudResourceData *inner; } fldHudResource;
typedef struct fldHudTaskSlot { Task *task; u32 unk4; } fldHudTaskSlot;
typedef struct fldHudFieldStatus { u8 unk0[6]; s8 fieldMode; u8 unk7[0xB]; } fldHudFieldStatus;
/* [V] Complete 0x28 output writes checked in 801CAD3C. */
typedef struct fldHudDrawState {
    u32 flags; s32 unk4; u32 unk8; f32 unkC,unk10,unk14,unk18; s32 unk1C,unk20; u32 unk24;
} fldHudDrawState;
extern fldHudFieldStatus lbl_80310A1C;
extern Task *lbl_803475A8;
extern s32 lbl_803467A0;
extern Task *taskCreateAfterCurrent(Task *,void (*)(Task *));
extern void *fn_801E1C7C(u32);
extern void spriteDrawImageTilesWithAngleUnits(Draw *,f32,f32,f32,f32,s32,s32,f32,f32,void *);
extern fldHudResource *mldLoadFile(char *);

#ifdef PORT_GUEST
/* The port: a widget's draws anchored to an edge of a picture wider than the console's (port/host/gfx_fifo.c), -100
 * left to 100 right, 0 at the end: the altitude meter to the left edge, the compass to the right one. */
extern s32 port_bottom_on_sky(void);
extern s32 port_altitude_margin(void);
extern void port_hud_anchor(s32 percent);
#define HUD_ANCHOR(percent) port_hud_anchor(percent)
#else
#define HUD_ANCHOR(percent)
#endif
extern void texLoadTexList(void *),texListRelease(void *,s32),memFree(fldHudResource *);
extern s32 sprintf(char *,const char *,...);
extern f64 __fabs(f64);
extern f32 njSin(s32),njCos(s32);
extern void drawStateInitDefault(fldHudDrawState *),drawStatePush(fldHudDrawState *),drawStatePop(s32);
extern void gfxDrawTexturedRect(s32,s32,f32,f32,f32,f32,f32,f32,f32,f32,f32);

const char fldFlightHudResourcePathFormat[]="/field/sora0%d.mld";

Atlas fldFlightHudKind0Atlas[10]={
    {2, 0.0780000016f, 0.0780000016f, 0.921999991f, 0.921999991f},
    {1, 0.0160000008f, 0.0160000008f, 0.984000027f, 0.984000027f},
    {3, 0.25f, 0.25f, 0.319999993f, 0.538999975f},
    {3, 0.0160000008f, 0.0160000008f, 0.187999994f, 0.734000027f},
    {3, 0.25f, 0.0160000008f, 0.358999997f, 0.125f},
    {-1, 0.0f, 0.0f, 0.0f, 0.0f},
    {0, 0.0f, 0.0160000008f, 0.328000009f, 0.953000009f},
    {0, 0.344000012f, 0.0549999997f, 0.671999991f, 0.991999984f},
    {4, 0.25f, 0.25f, 0.625f, 0.5f},
    {4, 0.25f, 0.5f, 0.625f, 0.563000023f},
};

Sprite fldFlightHudKind0CompassHeadingSprites[1]={
    {0, 0.0f, 0.0f, 108.0f, 108.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudKind0CompassHeadingImage;

Sprite fldFlightHudKind0CompassFrameSprites[1]={
    {1, 0.0f, 0.0f, 124.0f, 124.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudKind0CompassFrameImage;

Sprite fldFlightHudKind0CompassSteeringShadowSprites[1]={
    {2, 0.0f, 0.0f, 22.0f, 92.0f, {{0xB4000000, 0}, {0xB4000000, 0}, {0xB4000000, 0}, {0xB4000000, 0}}},
};

extern Draw fldFlightHudKind0CompassSteeringShadowImage;

Sprite fldFlightHudKind0CompassSteeringSprites[1]={
    {3, 0.0f, 0.0f, 22.0f, 92.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudKind0CompassSteeringImage;

Sprite fldFlightHudKind0CompassCenterSprites[1]={
    {4, 0.0f, 0.0f, 14.0f, 14.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudKind0CompassCenterImage;

Sprite fldFlightHudKind0AltitudeScaleSprites[2]={
        {6, 0.0f, 0.0f, 42.0f, 120.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
        {7, 0.0f, 120.0f, 42.0f, 240.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};
Draw lbl_802E7420={fldFlightHudKind0Atlas, fldFlightHudKind0AltitudeScaleSprites, 2, 42.0f, 240.0f, 0.0f, 240.0f};

Sprite fldFlightHudKind0AltitudeMarkerSprites[1]={
        {8, 0.0f, 0.0f, 12.0f, 8.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};
Draw lbl_802E7470={fldFlightHudKind0Atlas, fldFlightHudKind0AltitudeMarkerSprites, 1, 12.0f, 8.0f, 14.0f, 427.0f};

Sprite fldFlightHudKind0AltitudeFillSprites[1]={
        {9, 0.0f, 0.0f, 12.0f, 2.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};
Draw lbl_802E74C0={fldFlightHudKind0Atlas, fldFlightHudKind0AltitudeFillSprites, 1, 12.0f, 2.0f, 14.0f, 435.0f};

Atlas fldFlightHudKind1Atlas[56]={
    {2, 0.0780000016f, 0.0780000016f, 0.921999991f, 0.921999991f},
    {1, 0.0160000008f, 0.0160000008f, 0.984000027f, 0.984000027f},
    {3, 0.25f, 0.25f, 0.319999993f, 0.538999975f},
    {3, 0.0160000008f, 0.0160000008f, 0.187999994f, 0.734000027f},
    {3, 0.25f, 0.0160000008f, 0.358999997f, 0.125f},
    {-1, 0.0f, 0.0f, 0.0f, 0.0f},
    {0, 0.0f, 0.0160000008f, 0.328000009f, 0.953000009f},
    {0, 0.344000012f, 0.0549999997f, 0.671999991f, 0.991999984f},
    {4, 0.25f, 0.25f, 0.625f, 0.5f},
    {4, 0.25f, 0.5f, 0.625f, 0.563000023f},
    {-1, 0.0f, 0.0f, 0.0f, 0.0f},
    {5, 0.0f, 0.75f, 0.312999994f, 1.0f},
    {5, 0.312999994f, 0.75f, 0.546999991f, 1.0f},
    {5, 0.546999991f, 0.75f, 0.75f, 1.0f},
    {5, 0.312999994f, 0.75f, 0.546999991f, 1.0f},
    {5, 0.312999994f, 0.75f, 0.546999991f, 1.0f},
    {5, 0.312999994f, 0.75f, 0.546999991f, 1.0f},
    {5, 0.312999994f, 0.75f, 0.546999991f, 1.0f},
    {-1, 0.0f, 0.0f, 0.0f, 0.0f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {5, 0.351999998f, 0.601999998f, 0.398000002f, 0.648000002f},
    {-1, 0.0f, 0.0f, 0.0f, 0.0f},
    {5, 0.226999998f, 0.563000023f, 0.289000005f, 0.648000002f},
    {5, 0.063000001f, 0.563000023f, 0.156000003f, 0.703000009f},
    {-1, 0.0f, 0.0f, 0.0f, 0.0f},
    {5, 0.0f, 0.0f, 0.843999982f, 0.25f},
    {5, 0.0309999995f, 0.25f, 0.875f, 0.5f},
};

Sprite fldFlightHudKind1CompassHeadingSprites[1]={
    {0, 0.0f, 0.0f, 108.0f, 108.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudKind1CompassHeadingImage;

Sprite fldFlightHudKind1CompassFrameSprites[1]={
    {1, 0.0f, 0.0f, 124.0f, 124.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudKind1CompassFrameImage;

Sprite fldFlightHudKind1CompassSteeringShadowSprites[1]={
    {2, 0.0f, 0.0f, 22.0f, 92.0f, {{0xB4000000, 0}, {0xB4000000, 0}, {0xB4000000, 0}, {0xB4000000, 0}}},
};

extern Draw fldFlightHudKind1CompassSteeringShadowImage;

Sprite fldFlightHudKind1CompassSteeringSprites[1]={
    {3, 0.0f, 0.0f, 22.0f, 92.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudKind1CompassSteeringImage;

Sprite fldFlightHudKind1CompassCenterSprites[1]={
    {4, 0.0f, 0.0f, 14.0f, 14.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudKind1CompassCenterImage;

Sprite fldFlightHudKind1AltitudeScaleSprites[2]={
        {6, 0.0f, 0.0f, 42.0f, 120.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
        {7, 0.0f, 120.0f, 42.0f, 240.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};
Draw lbl_802E7B34={fldFlightHudKind1Atlas, fldFlightHudKind1AltitudeScaleSprites, 2, 42.0f, 240.0f, 0.0f, 240.0f};

Sprite fldFlightHudKind1AltitudeMarkerSprites[1]={
        {8, 0.0f, 0.0f, 12.0f, 8.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};
Draw lbl_802E7B84={fldFlightHudKind1Atlas, fldFlightHudKind1AltitudeMarkerSprites, 1, 12.0f, 8.0f, 14.0f, 427.0f};

Sprite fldFlightHudKind1AltitudeFillSprites[1]={
        {9, 0.0f, 0.0f, 12.0f, 2.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};
Draw lbl_802E7BD4={fldFlightHudKind1Atlas, fldFlightHudKind1AltitudeFillSprites, 1, 12.0f, 2.0f, 14.0f, 435.0f};

Sprite fldFlightHudExtraBackgroundSprites[7]={
    {11, 0.0f, 0.0f, 40.0f, 32.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
    {12, 40.0f, 0.0f, 70.0f, 32.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
    {13, 190.0f, 0.0f, 216.0f, 32.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
    {14, 70.0f, 0.0f, 100.0f, 32.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
    {15, 100.0f, 0.0f, 130.0f, 32.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
    {16, 130.0f, 0.0f, 160.0f, 32.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
    {17, 160.0f, 0.0f, 190.0f, 32.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudExtraBackgroundImage;

Sprite fldFlightHudExtraSegmentsSprites[30]={
    {19, 0.0f, 0.0f, 5.0f, 12.0f, {{0x78000040, 0}, {0x78000040, 0}, {0x78000040, 0}, {0x78000040, 0}}},
    {20, 6.0f, 0.0f, 11.0f, 12.0f, {{0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}}},
    {21, 12.0f, 0.0f, 17.0f, 12.0f, {{0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}}},
    {22, 18.0f, 0.0f, 23.0f, 12.0f, {{0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}}},
    {23, 24.0f, 0.0f, 29.0f, 12.0f, {{0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}}},
    {24, 30.0f, 0.0f, 35.0f, 12.0f, {{0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}}},
    {25, 36.0f, 0.0f, 41.0f, 12.0f, {{0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}}},
    {26, 42.0f, 0.0f, 47.0f, 12.0f, {{0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}}},
    {27, 48.0f, 0.0f, 53.0f, 12.0f, {{0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}}},
    {28, 54.0f, 0.0f, 59.0f, 12.0f, {{0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}}},
    {29, 60.0f, 0.0f, 65.0f, 12.0f, {{0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}}},
    {30, 66.0f, 0.0f, 71.0f, 12.0f, {{0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}}},
    {31, 72.0f, 0.0f, 77.0f, 12.0f, {{0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}}},
    {32, 78.0f, 0.0f, 83.0f, 12.0f, {{0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}}},
    {33, 84.0f, 0.0f, 89.0f, 12.0f, {{0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}, {0x780050FF, 0}}},
    {34, 114.0f, 0.0f, 119.0f, 12.0f, {{0x7800C850, 0}, {0x7800C850, 0}, {0x7800C850, 0}, {0x7800C850, 0}}},
    {35, 144.0f, 0.0f, 149.0f, 12.0f, {{0x78B4B400, 0}, {0x78B4B400, 0}, {0x78B4B400, 0}, {0x78B4B400, 0}}},
    {36, 174.0f, 0.0f, 179.0f, 12.0f, {{0x78C85000, 0}, {0x78C85000, 0}, {0x78C85000, 0}, {0x78C85000, 0}}},
    {37, 90.0f, 0.0f, 95.0f, 12.0f, {{0x780078DC, 0}, {0x780078DC, 0}, {0x780078DC, 0}, {0x780078DC, 0}}},
    {38, 96.0f, 0.0f, 101.0f, 12.0f, {{0x78008CA0, 0}, {0x78008CA0, 0}, {0x78008CA0, 0}, {0x78008CA0, 0}}},
    {39, 102.0f, 0.0f, 107.0f, 12.0f, {{0x7800A08C, 0}, {0x7800A08C, 0}, {0x7800A08C, 0}, {0x7800A08C, 0}}},
    {40, 108.0f, 0.0f, 113.0f, 12.0f, {{0x7800B478, 0}, {0x7800B478, 0}, {0x7800B478, 0}, {0x7800B478, 0}}},
    {41, 120.0f, 0.0f, 125.0f, 12.0f, {{0x7828C828, 0}, {0x7828C828, 0}, {0x7828C828, 0}, {0x7828C828, 0}}},
    {42, 126.0f, 0.0f, 131.0f, 12.0f, {{0x7850C800, 0}, {0x7850C800, 0}, {0x7850C800, 0}, {0x7850C800, 0}}},
    {43, 138.0f, 0.0f, 143.0f, 12.0f, {{0x788CBE00, 0}, {0x788CBE00, 0}, {0x788CBE00, 0}, {0x788CBE00, 0}}},
    {44, 132.0f, 0.0f, 137.0f, 12.0f, {{0x7864C800, 0}, {0x7864C800, 0}, {0x7864C800, 0}, {0x7864C800, 0}}},
    {45, 150.0f, 0.0f, 155.0f, 12.0f, {{0x78B9A000, 0}, {0x78B9A000, 0}, {0x78B9A000, 0}, {0x78B9A000, 0}}},
    {46, 156.0f, 0.0f, 161.0f, 12.0f, {{0x78BE8C00, 0}, {0x78BE8C00, 0}, {0x78BE8C00, 0}, {0x78BE8C00, 0}}},
    {47, 168.0f, 0.0f, 173.0f, 12.0f, {{0x78C86400, 0}, {0x78C86400, 0}, {0x78C86400, 0}, {0x78C86400, 0}}},
    {48, 162.0f, 0.0f, 167.0f, 12.0f, {{0x78C37800, 0}, {0x78C37800, 0}, {0x78C37800, 0}, {0x78C37800, 0}}},
};

extern Draw fldFlightHudExtraSegmentsImage;

Sprite fldFlightHudExtraPulseSprites[1]={
    {49, 0.0f, 0.0f, 15.0f, 18.0f, {{0x3CFF0000, 0}, {0x3CFF0000, 0}, {0x3CFF0000, 0}, {0x3CFF0000, 0}}},
};

extern Draw fldFlightHudExtraPulseImage;

Sprite fldFlightHudExtraIndicatorSprites[2]={
    {51, 0.0f, 0.0f, 16.0f, 22.0f, {{0xC8000000, 0}, {0xC8000000, 0}, {0xC8000000, 0}, {0xC8000000, 0}}},
    {52, 0.0f, 0.0f, 12.0f, 18.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudExtraIndicatorImage;

Sprite fldFlightHudExtraOverlaySprites[2]={
    {54, 0.0f, 0.0f, 108.0f, 32.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
    {55, 108.0f, 0.0f, 216.0f, 32.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudExtraOverlayImage;

Atlas fldFlightHudKind2Atlas[13]={
    {2, 0.0780000016f, 0.0780000016f, 0.921999991f, 0.921999991f},
    {1, 0.0160000008f, 0.0160000008f, 0.984000027f, 0.984000027f},
    {3, 0.25f, 0.25f, 0.319999993f, 0.538999975f},
    {3, 0.0160000008f, 0.0160000008f, 0.187999994f, 0.734000027f},
    {3, 0.25f, 0.0160000008f, 0.358999997f, 0.125f},
    {-1, 0.0f, 0.0f, 0.0f, 0.0f},
    {0, 0.00800000038f, 0.0f, 0.296999991f, 0.172000006f},
    {0, 0.358999997f, 0.328000009f, 0.648000002f, 0.718999982f},
    {0, 0.358999997f, 0.328000009f, 0.648000002f, 0.718999982f},
    {0, 0.358999997f, 0.328000009f, 0.648000002f, 0.718999982f},
    {0, 0.711000025f, 0.563000023f, 1.0f, 0.961000025f},
    {4, 0.25f, 0.25f, 0.625f, 0.5f},
    {4, 0.25f, 0.5f, 0.625f, 0.563000023f},
};

Sprite fldFlightHudKind2CompassHeadingSprites[1]={
    {0, 0.0f, 0.0f, 108.0f, 108.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudKind2CompassHeadingImage;

Sprite fldFlightHudKind2CompassFrameSprites[1]={
    {1, 0.0f, 0.0f, 124.0f, 124.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudKind2CompassFrameImage;

Sprite fldFlightHudKind2CompassSteeringShadowSprites[1]={
    {2, 0.0f, 0.0f, 22.0f, 92.0f, {{0xB4000000, 0}, {0xB4000000, 0}, {0xB4000000, 0}, {0xB4000000, 0}}},
};

extern Draw fldFlightHudKind2CompassSteeringShadowImage;

Sprite fldFlightHudKind2CompassSteeringSprites[1]={
    {3, 0.0f, 0.0f, 22.0f, 92.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudKind2CompassSteeringImage;

Sprite fldFlightHudKind2CompassCenterSprites[1]={
    {4, 0.0f, 0.0f, 14.0f, 14.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudKind2CompassCenterImage;

Sprite fldFlightHudKind2AltitudeScaleSprites[5]={
        {6, 0.0f, 0.0f, 37.0f, 22.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
        {7, 0.0f, 22.0f, 37.0f, 72.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
        {8, 0.0f, 72.0f, 37.0f, 122.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
        {9, 0.0f, 122.0f, 37.0f, 172.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
        {10, 0.0f, 172.0f, 37.0f, 223.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};
Draw lbl_802E889C={fldFlightHudKind2Atlas, fldFlightHudKind2AltitudeScaleSprites, 5, 37.0f, 223.0f, 0.0f, 257.0f};

Sprite fldFlightHudKind2AltitudeMarkerSprites[1]={
        {11, 0.0f, 0.0f, 12.0f, 8.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};
Draw lbl_802E88EC={fldFlightHudKind2Atlas, fldFlightHudKind2AltitudeMarkerSprites, 1, 12.0f, 8.0f, 14.0f, 427.0f};

Sprite fldFlightHudKind2AltitudeFillSprites[1]={
        {12, 0.0f, 0.0f, 12.0f, 2.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};
Draw lbl_802E893C={fldFlightHudKind2Atlas, fldFlightHudKind2AltitudeFillSprites, 1, 12.0f, 2.0f, 14.0f, 435.0f};

Atlas fldFlightHudKind3Atlas[16]={
    {2, 0.0780000016f, 0.0780000016f, 0.921999991f, 0.921999991f},
    {1, 0.0160000008f, 0.0160000008f, 0.984000027f, 0.984000027f},
    {3, 0.25f, 0.25f, 0.319999993f, 0.538999975f},
    {3, 0.0160000008f, 0.0160000008f, 0.187999994f, 0.734000027f},
    {3, 0.25f, 0.0160000008f, 0.358999997f, 0.125f},
    {-1, 0.0f, 0.0f, 0.0f, 0.0f},
    {0, 0.00800000038f, 0.0f, 0.296999991f, 0.172000006f},
    {0, 0.00800000038f, 0.172000006f, 0.296999991f, 0.938000023f},
    {0, 0.358999997f, 0.156000003f, 0.648000002f, 0.328000009f},
    {0, 0.358999997f, 0.328000009f, 0.648000002f, 0.718999982f},
    {0, 0.358999997f, 0.328000009f, 0.648000002f, 0.718999982f},
    {0, 0.358999997f, 0.328000009f, 0.648000002f, 0.718999982f},
    {0, 0.711000025f, 0.172000006f, 1.0f, 0.563000023f},
    {0, 0.711000025f, 0.563000023f, 1.0f, 0.961000025f},
    {4, 0.25f, 0.25f, 0.625f, 0.5f},
    {4, 0.25f, 0.5f, 0.625f, 0.563000023f},
};

Sprite fldFlightHudKind3CompassHeadingSprites[1]={
    {0, 0.0f, 0.0f, 108.0f, 108.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudKind3CompassHeadingImage;

Sprite fldFlightHudKind3CompassFrameSprites[1]={
    {1, 0.0f, 0.0f, 124.0f, 124.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudKind3CompassFrameImage;

Sprite fldFlightHudKind3CompassSteeringShadowSprites[1]={
    {2, 0.0f, 0.0f, 22.0f, 92.0f, {{0xB4000000, 0}, {0xB4000000, 0}, {0xB4000000, 0}, {0xB4000000, 0}}},
};

extern Draw fldFlightHudKind3CompassSteeringShadowImage;

Sprite fldFlightHudKind3CompassSteeringSprites[1]={
    {3, 0.0f, 0.0f, 22.0f, 92.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudKind3CompassSteeringImage;

Sprite fldFlightHudKind3CompassCenterSprites[1]={
    {4, 0.0f, 0.0f, 14.0f, 14.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};

extern Draw fldFlightHudKind3CompassCenterImage;

Sprite fldFlightHudKind3AltitudeScaleSprites[8]={
        {6, 0.0f, 0.0f, 37.0f, 22.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
        {7, 0.0f, 22.0f, 37.0f, 120.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
        {8, 0.0f, 120.0f, 37.0f, 142.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
        {9, 0.0f, 142.0f, 37.0f, 192.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
        {10, 0.0f, 192.0f, 37.0f, 242.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
        {11, 0.0f, 242.0f, 37.0f, 292.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
        {12, 0.0f, 292.0f, 37.0f, 342.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
        {13, 0.0f, 342.0f, 37.0f, 393.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};
Draw lbl_802E8DC8={fldFlightHudKind3Atlas, fldFlightHudKind3AltitudeScaleSprites, 8, 37.0f, 393.0f, 0.0f, 87.0f};

Sprite fldFlightHudKind3AltitudeMarkerSprites[1]={
        {14, 0.0f, 0.0f, 12.0f, 8.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};
Draw lbl_802E8E18={fldFlightHudKind3Atlas, fldFlightHudKind3AltitudeMarkerSprites, 1, 12.0f, 8.0f, 14.0f, 427.0f};

Sprite fldFlightHudKind3AltitudeFillSprites[1]={
        {15, 0.0f, 0.0f, 12.0f, 2.0f, {{0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}, {0xFFFFFFFF, 0}}},
};
Draw lbl_802E8E68={fldFlightHudKind3Atlas, fldFlightHudKind3AltitudeFillSprites, 1, 12.0f, 2.0f, 14.0f, 435.0f};

__declspec(section ".sdata") s32 fldFlightHudCompassSpinStep=3227;
__declspec(section ".sdata") fldHudResource *fldFlightHudKind0Resource;
__declspec(section ".sdata") fldHudResource *fldFlightHudKind1Resource;
__declspec(section ".sdata") fldHudResource *fldFlightHudKind2Resource;
__declspec(section ".sdata") fldHudResource *fldFlightHudKind3Resource;
__declspec(section ".sdata") fldHudTaskSlot fldFlightHudAltitudeTaskSlot;
__declspec(section ".sdata") s32 fldFlightHudCompassSpinAngle;
__declspec(section ".sdata") s32 fldFlightHudEventMarkerAngle;
__declspec(section ".sdata") fldHudTaskSlot fldFlightHudCompassTaskSlot;
__declspec(section ".sdata") fldHudTaskSlot fldFlightHudExtraPanelTaskSlot;


#define A ((fldHudAltitudeWork *)fldFlightHudAltitudeTaskSlot.task->work)
#define B ((fldHudCompassWork *)fldFlightHudCompassTaskSlot.task->work)
#define C ((fldHudExtraPanelWork *)fldFlightHudExtraPanelTaskSlot.task->work)

extern const f32 fldFlightHudTransitionFrames;
extern const f32 fldFlightHudImageUnitScale;
extern const f32 fldFlightHudAltitudeHiddenX;
extern const f32 fldFlightHudAltitudeZero;
extern const f32 fldFlightHudAltitudeNegativeOne;
extern const f64 fldFlightHudAltitudeIntToFloatBias;
extern const f32 fldFlightHudAltitudeRangeMultiplier;
extern const f32 fldFlightHudAltitudeDrawOne;
extern const f32 fldFlightHudAltitudeFillFactor;
extern const f32 fldFlightHudAltitudeDepth;
extern const f32 fldFlightHudAltitudeDepthStep;
extern const f32 fldFlightHudAltitudeOffset;
extern const f32 fldFlightHudAltitudeAcceleration;
extern const f32 fldFlightHudAltitudeMaxSpeed;
extern const f32 fldFlightHudAltitudeNormalRange;
extern const f32 fldFlightHudAltitudeNormalMinimum;
extern const f32 fldFlightHudAltitudeKind3MarkerTravel;
extern const f32 fldFlightHudAltitudeKind3Range;
extern const f32 fldFlightHudAltitudeKind3StoredRange;
extern const f32 fldFlightHudAltitudeKind3Minimum;
extern const f32 fldFlightHudCompassHiddenX;
extern const f32 fldFlightHudCompassZero;
extern const f32 fldFlightHudCompassAngleWrapThreshold;
extern const f64 fldFlightHudCompassIntToFloatBias;
extern const f32 fldFlightHudCompassDepth;
extern const f32 fldFlightHudCompassDepthStep;
extern const f32 fldFlightHudCompassDrawOne;
extern const f32 fldFlightHudEventMarkerCenterX;
extern const f32 fldFlightHudEventMarkerRadius;
extern const f32 fldFlightHudEventMarkerCenterY;
extern const f32 fldFlightHudEventMarkerDepth;
extern const f32 fldFlightHudEventMarkerSize;
extern const f32 fldFlightHudExtraZero;
extern const f32 fldFlightHudExtraHiddenY;
extern const f32 fldFlightHudExtraDepth;
extern const f32 fldFlightHudExtraDepthStep;
extern const f32 fldFlightHudExtraOne;
extern const f32 fldFlightHudExtraAlphaByteScale;
extern const f64 fldFlightHudExtraIntToFloatBias;
extern const f32 fldFlightHudExtraDimBrightness;
extern const f32 fldFlightHudExtraRetreatStep;
extern const f32 fldFlightHudExtraRetreatLimit;
extern const f32 fldFlightHudExtraPulsePositionThreshold;
extern const f32 fldFlightHudExtraPositionMaximum;
extern const f32 fldFlightHudExtraPulseInitialOpacity;
extern const f32 fldFlightHudExtraMinimumOpacity;
extern const f32 fldFlightHudExtraPulseStepNumerator;
extern const f32 fldFlightHudExtraPulseStepDivisor;
extern const f32 fldFlightHudExtraMaximumOpacity;
extern const f32 fldFlightHudExtraPulseDirectionMultiplier[2];

#pragma dont_inline on

s32 fldFlightHudStepTransition(Transition *value)
{
    if(value->remaining<=0) {
        value->x=value->targetX; value->y=value->targetY; return 1;
    }
    value->x+=value->stepX; value->y+=value->stepY; --value->remaining;
    return 0;
}

/* NON_MATCHING: fldFlightHudStartTransition - the second step division uses a different destination register */
void fldFlightHudStartTransition(Transition *value,f32 x,f32 y)
{
    f32 oldY,oldX;
    value->targetX=x; value->targetY=y;
    oldX=value->x; oldY=value->y;
    x=x-oldX; y=y-oldY;
    value->stepX=x/fldFlightHudTransitionFrames; value->stepY=y/fldFlightHudTransitionFrames; value->remaining=6;
}

void fldFlightHudDrawKind3Image(Args *args)
{
    spriteDrawImageTilesWithAngleUnits(args->draw,fldFlightHudImageUnitScale,fldFlightHudImageUnitScale,args->depth,args->angle,args->flags,args->selector,args->colorBrightness,args->colorOpacity,fldFlightHudKind3Resource->inner->textureList);
}
void fldFlightHudDrawKind2Image(Args *args)
{
    spriteDrawImageTilesWithAngleUnits(args->draw,fldFlightHudImageUnitScale,fldFlightHudImageUnitScale,args->depth,args->angle,args->flags,args->selector,args->colorBrightness,args->colorOpacity,fldFlightHudKind2Resource->inner->textureList);
}
void fldFlightHudDrawKind1Image(Args *args)
{
    spriteDrawImageTilesWithAngleUnits(args->draw,fldFlightHudImageUnitScale,fldFlightHudImageUnitScale,args->depth,args->angle,args->flags,args->selector,args->colorBrightness,args->colorOpacity,fldFlightHudKind1Resource->inner->textureList);
}
void fldFlightHudDrawKind0Image(Args *args)
{
    spriteDrawImageTilesWithAngleUnits(args->draw,fldFlightHudImageUnitScale,fldFlightHudImageUnitScale,args->depth,args->angle,args->flags,args->selector,args->colorBrightness,args->colorOpacity,fldFlightHudKind0Resource->inner->textureList);
}
void fldFlightHudRelease(void)
{
    fldFlightHudDeleteExtraPanel(); fldFlightHudDeleteCompass(); fldFlightHudDeleteAltitude(); fldFlightHudReleaseResources();
}

/* [V] The reference does not initialize the result outside selector values 0-16. */
#define SELECT_KIND(result) \
    switch(lbl_80310A1C.fieldMode) { \
    case 0: case 1: case 2: case 3: case 4: case 5: case 7: case 12: (result)=0; break; \
    case 6: case 8: case 9: (result)=2; break; \
    case 10: case 11: case 13: case 14: case 15: case 16: (result)=3; break; \
    }

/* NON_MATCHING: fldFlightHudCreateForFieldMode - compiler-generated selector jump-table relocations differ */
void fldFlightHudCreateForFieldMode(void)
{
    s32 kind;
    SELECT_KIND(kind);
    fldFlightHudCreateAltitude((s8)kind); fldFlightHudCreateCompass((s8)kind);
    if(kind==1) fldFlightHudCreateExtraPanel((s8)kind);
}
/* NON_MATCHING: fldFlightHudLoadForFieldMode - compiler-generated selector jump-table relocations differ */
void fldFlightHudLoadForFieldMode(void)
{
    s32 kind;
    SELECT_KIND(kind);
    fldFlightHudLoadKindResource((s8)kind);
}
void fldFlightHudReleaseResources(void)
{
    if(fldFlightHudKind0Resource!=0) { texListRelease(fldFlightHudKind0Resource->inner->textureList,1); memFree(fldFlightHudKind0Resource); fldFlightHudKind0Resource=0; }
    if(fldFlightHudKind1Resource!=0) { texListRelease(fldFlightHudKind1Resource->inner->textureList,1); memFree(fldFlightHudKind1Resource); fldFlightHudKind1Resource=0; }
    if(fldFlightHudKind2Resource!=0) { texListRelease(fldFlightHudKind2Resource->inner->textureList,1); memFree(fldFlightHudKind2Resource); fldFlightHudKind2Resource=0; }
    if(fldFlightHudKind3Resource!=0) { texListRelease(fldFlightHudKind3Resource->inner->textureList,1); memFree(fldFlightHudKind3Resource); fldFlightHudKind3Resource=0; }
}
void fldFlightHudLoadKindResource(s8 kind)
{
    char path[32];
    sprintf(path,fldFlightHudResourcePathFormat,kind==3?2:(s8)kind);
    switch((s8)kind) {
    case 0: fldFlightHudKind0Resource=mldLoadFile(path); texLoadTexList(fldFlightHudKind0Resource->inner->textureList); break;
    case 1: fldFlightHudKind1Resource=mldLoadFile(path); texLoadTexList(fldFlightHudKind1Resource->inner->textureList); break;
    case 2: fldFlightHudKind2Resource=mldLoadFile(path); texLoadTexList(fldFlightHudKind2Resource->inner->textureList); break;
    case 3: fldFlightHudKind3Resource=mldLoadFile(path); texLoadTexList(fldFlightHudKind3Resource->inner->textureList); break;
    }
}

#define A_SET(field,value) do { if(fldFlightHudAltitudeTaskSlot.task!=0) A->field=(value); } while(0)
#define A_POSITION(xValue,yValue) do { \
    if(fldFlightHudAltitudeTaskSlot.task!=0) { A->transition.x=(xValue); A->transition.y=(yValue); } \
} while(0)
#define DRAW_KIND(kind,args) do { \
    switch((s8)(kind)) { \
    case 0: fldFlightHudDrawKind0Image(&(args)); break; case 1: fldFlightHudDrawKind1Image(&(args)); break; \
    case 2: fldFlightHudDrawKind2Image(&(args)); break; case 3: fldFlightHudDrawKind3Image(&(args)); break; \
    } \
} while(0)

/* NON_MATCHING: fldFlightHudUpdateAltitude - generated state table and signed-to-float conversion pool differ */
s32 fldFlightHudUpdateAltitude(Task *task)
{
    fldHudAltitudeWork *work=A;
    f32 predicted;
    s8 direction;
    s32 finished;
    switch(work->mode) {
    case 0:
        A_SET(hidden,0); A_POSITION(fldFlightHudAltitudeHiddenX,fldFlightHudAltitudeZero);
        if(fldFlightHudAltitudeTaskSlot.task!=0) fldFlightHudStartTransition(&A->transition,fldFlightHudAltitudeZero,fldFlightHudAltitudeZero);
        A_SET(mode,6); break;
    case 1:
        A_SET(hidden,0); A_POSITION(fldFlightHudAltitudeZero,fldFlightHudAltitudeZero);
        if(fldFlightHudAltitudeTaskSlot.task!=0) fldFlightHudStartTransition(&A->transition,fldFlightHudAltitudeHiddenX,fldFlightHudAltitudeZero);
        A_SET(mode,6); break;
    case 6:
        if(fldFlightHudAltitudeTaskSlot.task!=0) finished=fldFlightHudStepTransition(&A->transition);
        if(finished==1) { A_SET(mode,10); } break;
    case 7: A_SET(hidden,0); A_POSITION(fldFlightHudAltitudeZero,fldFlightHudAltitudeZero); A_SET(mode,10); break;
    case 8: A_SET(hidden,1); A_POSITION(fldFlightHudAltitudeZero,fldFlightHudAltitudeZero); A_SET(mode,10); break;
    case 2: case 3: case 4: case 5: case 9: case 10: break;
    }
    work=A;
    if((f32)__fabs(work->altitude-work->targetAltitude)<=work->acceleration && (f32)__fabs(work->speed)<=work->acceleration) {
        work->altitude=work->targetAltitude;
    } else {
        predicted=work->accelerationValue+(work->altitude+work->speed);
        direction=predicted>work->targetAltitude?-1:1;
        work->accelerationValue=work->acceleration*(f32)direction;
        work->speed+=work->accelerationValue;
        if((f32)__fabs(work->speed)>work->maxSpeed) work->speed=work->speed>fldFlightHudAltitudeZero?work->maxSpeed:fldFlightHudAltitudeNegativeOne*work->maxSpeed;
        work->altitude+=work->speed;
        if(work->altitude<work->minimumAltitude) work->altitude=work->minimumAltitude;
    }
    if(A->hidden==0) fldFlightHudDrawAltitude();
    return 1;
}

/* NON_MATCHING: fldFlightHudDrawAltitude - descriptor-height registers and conversion pool remain different after bounded permuter and expression probes */
void fldFlightHudDrawAltitude(void)
{
    Args args;
    f32 oldX,oldY;
    s32 imageIndex;
#ifdef PORT_GUEST
    s32 margin=port_altitude_margin();
#endif
    HUD_ANCHOR(-100);
    for(imageIndex=0;imageIndex<3;++imageIndex) {
        args.draw=fldFlightHudAltitudeTaskSlot.task->draws[imageIndex];
        oldX=args.draw->x; oldY=args.draw->y;
        args.draw->x=A->transition.x+oldX;
        if(imageIndex==1) {
            args.draw->y=(A->transition.y+fldFlightHudAltitudeTaskSlot.task->draws[imageIndex]->y)-A->markerTravel*(A->altitude/A->altitudeRange)-A->markerTravel;
        } else if(imageIndex==2) {
            Sprite *sprite=args.draw->sprites;
            f32 fullRange=fldFlightHudAltitudeRangeMultiplier*A->altitudeRange;
            f32 fillExtent=(A->altitude+A->altitudeRange)/fullRange;
            fillExtent=fullRange*fillExtent;
            fillExtent=fillExtent*fldFlightHudAltitudeFillFactor;
            /* [V] This descriptor change persists after the draw. */
            sprite->y1=sprite->y0-(fldFlightHudAltitudeDrawOne+fillExtent);
        } else {
            args.draw->y=A->transition.y+fldFlightHudAltitudeTaskSlot.task->draws[imageIndex]->y;
        }
        args.depth=fldFlightHudAltitudeDepthStep*(f32)imageIndex+(fldFlightHudAltitudeDepth); args.angle=fldFlightHudAltitudeDrawOne;
        args.flags=0; args.selector=0; args.colorBrightness=fldFlightHudAltitudeDrawOne; args.colorOpacity=fldFlightHudAltitudeDrawOne;
#ifdef PORT_GUEST
        /* Move the scale, marker and variable fill together, only for the draw. */
        args.draw->x+=margin;
        args.draw->y-=margin;
#endif
        DRAW_KIND(A->kind,args);
        args.draw->x=oldX; args.draw->y=oldY;
    }
    HUD_ANCHOR(0);
}

void fldFlightHudAltitudeTask(Task *task)
{
    switch(task->state) {
    default: break;
    case 0: case 254: fldFlightHudInitAltitudeImages(); task->state=1; task->depth=fldFlightHudAltitudeDepth; break;
    case 1: if(fldFlightHudUpdateAltitude(task)==0) task->state=2; break;
    case 2: task->state=255; break;
    case 255: task->flags|=0x40; if(fldFlightHudAltitudeTaskSlot.task!=0) fldFlightHudAltitudeTaskSlot.task=0; break;
    }
}
/* NON_MATCHING: fldFlightHudInitAltitudeImages - compiler data-anchor addressing differs for the typed sprite and draw records */
void fldFlightHudInitAltitudeImages(void)
{
    fldFlightHudAltitudeTaskSlot.task->draws=fn_801E1C7C(3*sizeof(Draw *));
    switch(A->kind) {
    case 0:
        fldFlightHudAltitudeTaskSlot.task->draws[0]=&lbl_802E7420;
        fldFlightHudAltitudeTaskSlot.task->draws[1]=&lbl_802E7470;
        fldFlightHudAltitudeTaskSlot.task->draws[2]=&lbl_802E74C0; break;
    case 1:
        fldFlightHudAltitudeTaskSlot.task->draws[0]=&lbl_802E7B34;
        fldFlightHudAltitudeTaskSlot.task->draws[1]=&lbl_802E7B84;
        fldFlightHudAltitudeTaskSlot.task->draws[2]=&lbl_802E7BD4; break;
    case 2:
        fldFlightHudAltitudeTaskSlot.task->draws[0]=&lbl_802E889C;
        fldFlightHudAltitudeTaskSlot.task->draws[1]=&lbl_802E88EC;
        fldFlightHudAltitudeTaskSlot.task->draws[2]=&lbl_802E893C; break;
    case 3:
        fldFlightHudAltitudeTaskSlot.task->draws[0]=&lbl_802E8DC8;
        fldFlightHudAltitudeTaskSlot.task->draws[1]=&lbl_802E8E18;
        fldFlightHudAltitudeTaskSlot.task->draws[2]=&lbl_802E8E68; break;
    }
}
void fldFlightHudDeleteAltitude(void) { if(fldFlightHudAltitudeTaskSlot.task!=0) fldFlightHudAltitudeTaskSlot.task->state=2; }

void fldFlightHudCreateAltitude(s8 kind)
{
    fldFlightHudAltitudeTaskSlot.task=taskCreateAfterCurrent(lbl_803475A8,fldFlightHudAltitudeTask);
    fldFlightHudAltitudeTaskSlot.task->work=fn_801E1C7C(sizeof(fldHudAltitudeWork));
    A_POSITION(fldFlightHudAltitudeZero,fldFlightHudAltitudeZero);
    A_SET(markerTravel,fldFlightHudAltitudeZero); A_SET(altitudeRange,fldFlightHudAltitudeZero); A_SET(unk2C,fldFlightHudAltitudeZero); A_SET(altitude,fldFlightHudAltitudeZero);
    A_SET(minimumAltitude,fldFlightHudAltitudeZero); A_SET(acceleration,fldFlightHudAltitudeZero); A_SET(accelerationValue,fldFlightHudAltitudeZero); A_SET(maxSpeed,fldFlightHudAltitudeZero); A_SET(speed,fldFlightHudAltitudeZero);
    {
        f32 targetAltitude=fldFlightHudAltitudeZero;
        if(fldFlightHudAltitudeTaskSlot.task!=0) {
            fldHudAltitudeWork *work=A;
            /* [V] The old kind is read before the new argument is stored below. */
            if(work->kind==3) targetAltitude-=fldFlightHudAltitudeOffset;
            work->targetAltitude=targetAltitude;
        }
    }
    A_SET(hidden,1); A_SET(kind,kind);
    switch((s8)kind) {
    case 0: case 1: case 2:
        if(fldFlightHudAltitudeTaskSlot.task!=0) { fldHudAltitudeWork *work=A; work->altitude=fldFlightHudAltitudeZero; work->targetAltitude=fldFlightHudAltitudeZero; }
        A_SET(acceleration,fldFlightHudAltitudeAcceleration); A_SET(maxSpeed,fldFlightHudAltitudeMaxSpeed); A_SET(markerTravel,fldFlightHudAltitudeOffset);
        A_SET(altitudeRange,fldFlightHudAltitudeNormalRange); A_SET(unk2C,fldFlightHudAltitudeNormalRange); A_SET(minimumAltitude,fldFlightHudAltitudeNormalMinimum); break;
    case 3:
        if(fldFlightHudAltitudeTaskSlot.task!=0) { fldHudAltitudeWork *work=A; work->altitude=fldFlightHudAltitudeZero; work->targetAltitude=fldFlightHudAltitudeZero; }
        A_SET(acceleration,fldFlightHudAltitudeAcceleration); A_SET(maxSpeed,fldFlightHudAltitudeMaxSpeed); A_SET(markerTravel,fldFlightHudAltitudeKind3MarkerTravel);
        A_SET(altitudeRange,fldFlightHudAltitudeKind3Range); A_SET(unk2C,fldFlightHudAltitudeKind3StoredRange); A_SET(minimumAltitude,fldFlightHudAltitudeKind3Minimum); break;
    }
}
void fldFlightHudSetAltitude(f32 altitude,f32 targetAltitude)
{
    if(fldFlightHudAltitudeTaskSlot.task!=0) { fldHudAltitudeWork *work=A; work->altitude=altitude; work->targetAltitude=targetAltitude; }
}
void fldFlightHudSetAltitudeTarget(f32 targetAltitude)
{
    if(fldFlightHudAltitudeTaskSlot.task!=0) { fldHudAltitudeWork *work=A; if(work->kind==3) targetAltitude-=fldFlightHudAltitudeOffset; work->targetAltitude=targetAltitude; }
}
void fldFlightHudSetAltitudeMode(s8 mode) { A_SET(mode,mode); }
void fldFlightHudSetAltitudeHidden(s8 hidden) { A_SET(hidden,hidden); }

#define B_SET(field,value) do { if(fldFlightHudCompassTaskSlot.task!=0) B->field=(value); } while(0)
#define B_POSITION(xValue,yValue) do { \
    if(fldFlightHudCompassTaskSlot.task!=0) { B->transition.x=(xValue); B->transition.y=(yValue); } \
} while(0)

/* NON_MATCHING: fldFlightHudUpdateCompass - conversion-pool and switch-table relocations remain after bounded permuter and three expression/load-order probes */
s32 fldFlightHudUpdateCompass(Task *task)
{
    s32 angle;
    fldHudCompassWork *work=B;
    s8 direction;
    switch(work->mode) {
    case 2:
        B_SET(hidden,0); B_POSITION(fldFlightHudCompassHiddenX,fldFlightHudCompassZero);
        if(fldFlightHudCompassTaskSlot.task!=0) fldFlightHudStartTransition(&B->transition,fldFlightHudCompassZero,fldFlightHudCompassZero);
        B_SET(mode,6); break;
    case 3:
        B_SET(hidden,0); B_POSITION(fldFlightHudCompassZero,fldFlightHudCompassZero);
        if(fldFlightHudCompassTaskSlot.task!=0) fldFlightHudStartTransition(&B->transition,fldFlightHudCompassHiddenX,fldFlightHudCompassZero);
        B_SET(mode,6); break;
    case 6:
        if(fldFlightHudStepTransition(&B->transition)==1) { B_SET(mode,10); } break;
    case 7: B_SET(hidden,0); B_POSITION(fldFlightHudCompassZero,fldFlightHudCompassZero); B_SET(mode,10); break;
    case 8: B_SET(hidden,1); B_POSITION(fldFlightHudCompassZero,fldFlightHudCompassZero); B_SET(mode,10); break;
    case 9:
        fldFlightHudCompassSpinAngle+=fldFlightHudCompassSpinStep;
        if(fldFlightHudCompassSpinAngle>65535) fldFlightHudCompassSpinAngle=fldFlightHudCompassSpinAngle-65536+1;
        angle=fldFlightHudCompassSpinAngle;
        B_SET(steeringAngle,angle);
        angle=fldFlightHudCompassSpinAngle;
        B_SET(targetSteeringAngle,angle); break;
    case 10:
        if(work->pendingMode!=10) { work->mode=work->pendingMode; B->pendingMode=10; } break;
    case 0: case 1: case 4: case 5: break;
    }
    work=B;
    if((f32)__fabs((f32)(work->steeringAngle-work->targetSteeringAngle))<=(f32)work->steeringAcceleration && (f32)__fabs((f32)work->steeringSpeed)<=(f32)work->steeringAcceleration) {
        work->steeringAngle=work->targetSteeringAngle;
    } else {
        direction=work->appliedSteeringAcceleration+(work->steeringAngle+work->steeringSpeed)>work->targetSteeringAngle?-1:1;
        work->appliedSteeringAcceleration=work->steeringAcceleration*direction;
        work->steeringSpeed+=work->appliedSteeringAcceleration;
        if((f32)__fabs((f32)work->steeringSpeed)>(f32)work->maxSteeringSpeed) work->steeringSpeed=work->steeringSpeed>0?work->maxSteeringSpeed:-work->maxSteeringSpeed;
        work->steeringAngle+=work->steeringSpeed;
    }
    work=B;
    if((f32)__fabs((f32)(work->headingAngle-work->targetHeadingAngle))<=(f32)work->headingAcceleration && (f32)__fabs((f32)work->headingSpeed)<=(f32)work->headingAcceleration) {
        work->headingAngle=work->targetHeadingAngle;
    } else {
        direction=work->appliedHeadingAcceleration+(work->headingAngle+work->headingSpeed)>work->targetHeadingAngle?-1:1;
        work->appliedHeadingAcceleration=work->headingAcceleration*direction;
        work->headingSpeed+=work->appliedHeadingAcceleration;
        if((f32)__fabs((f32)work->headingSpeed)>(f32)work->maxHeadingSpeed) work->headingSpeed=work->headingSpeed>0?work->maxHeadingSpeed:-work->maxHeadingSpeed;
        work->headingAngle+=work->headingSpeed;
        if((f32)__fabs((f32)(work->targetHeadingAngle-work->headingAngle))>fldFlightHudCompassAngleWrapThreshold) work->headingAngle+=direction*65535;
    }
    if(B->hidden==0) fldFlightHudDrawCompass();
    return 1;
}

/* NON_MATCHING: fldFlightHudDrawCompass - conversion-pool relocation and optional draw-coordinate temporaries differ */
void fldFlightHudDrawCompass(void)
{
    Args args;
    fldHudDrawState state;
    f32 oldX,oldY,y,x;
    s32 imageIndex;
#ifdef PORT_GUEST
    if(port_bottom_on_sky()) {
        /* Consume the one-frame event marker even when its compass is hidden. */
        if(lbl_803467A0>=0) lbl_803467A0=-1;
        return;
    }
#endif
    HUD_ANCHOR(100);
    for(imageIndex=0;imageIndex<5;++imageIndex) {
        args.draw=fldFlightHudCompassTaskSlot.task->draws[imageIndex];
        oldX=args.draw->x; oldY=args.draw->y;
        args.draw->x=B->transition.x+oldX;
        args.draw->y=B->transition.y+fldFlightHudCompassTaskSlot.task->draws[imageIndex]->y;
        args.depth=fldFlightHudCompassDepthStep*(f32)imageIndex+(fldFlightHudCompassDepth); args.angle=fldFlightHudCompassDrawOne;
        args.flags=0; args.selector=0; args.colorBrightness=fldFlightHudCompassDrawOne; args.colorOpacity=fldFlightHudCompassDrawOne;
        switch(imageIndex) {
        case 0: args.angle=(f32)B->headingAngle; break;
        case 2: case 3: args.angle=(f32)-B->steeringAngle; break;
        case 1: break;
        default: break;
        }
        DRAW_KIND(B->kind,args);
        args.draw->x=oldX; args.draw->y=oldY;
    }
    if(lbl_803467A0>=0) {
        drawStateInitDefault(&state); drawStatePush(&state);
        y=fldFlightHudEventMarkerRadius*njSin(fldFlightHudEventMarkerAngle)+fldFlightHudEventMarkerCenterY;
        x=fldFlightHudEventMarkerRadius*njCos(fldFlightHudEventMarkerAngle)+fldFlightHudEventMarkerCenterX;
        gfxDrawTexturedRect(lbl_803467A0,-1,x,y,fldFlightHudEventMarkerDepth,fldFlightHudEventMarkerSize,fldFlightHudEventMarkerSize,fldFlightHudCompassZero,fldFlightHudCompassZero,fldFlightHudCompassDrawOne,fldFlightHudCompassDrawOne);
        drawStatePop(0); lbl_803467A0=-1;
    }
    HUD_ANCHOR(0);
}
void fldFlightHudCompassTask(Task *task)
{
    switch(task->state) {
    default: break;
    case 0: case 254: fldFlightHudInitCompassImages(); task->state=1; task->depth=fldFlightHudCompassDepth; break;
    case 1: if(fldFlightHudUpdateCompass(task)==0) task->state=2; break;
    case 2: task->state=255; break;
    case 255: task->flags|=0x40; if(fldFlightHudCompassTaskSlot.task!=0) fldFlightHudCompassTaskSlot.task=0; break;
    }
}
void fldFlightHudInitCompassImages(void)
{
    fldFlightHudCompassTaskSlot.task->draws=fn_801E1C7C(5*sizeof(Draw *));
    switch(B->kind) {
    case 0:
        fldFlightHudCompassTaskSlot.task->draws[0]=&fldFlightHudKind0CompassHeadingImage;
        fldFlightHudCompassTaskSlot.task->draws[1]=&fldFlightHudKind0CompassFrameImage;
        fldFlightHudCompassTaskSlot.task->draws[2]=&fldFlightHudKind0CompassSteeringShadowImage;
        fldFlightHudCompassTaskSlot.task->draws[3]=&fldFlightHudKind0CompassSteeringImage;
        fldFlightHudCompassTaskSlot.task->draws[4]=&fldFlightHudKind0CompassCenterImage; break;
    case 1:
        fldFlightHudCompassTaskSlot.task->draws[0]=&fldFlightHudKind1CompassHeadingImage;
        fldFlightHudCompassTaskSlot.task->draws[1]=&fldFlightHudKind1CompassFrameImage;
        fldFlightHudCompassTaskSlot.task->draws[2]=&fldFlightHudKind1CompassSteeringShadowImage;
        fldFlightHudCompassTaskSlot.task->draws[3]=&fldFlightHudKind1CompassSteeringImage;
        fldFlightHudCompassTaskSlot.task->draws[4]=&fldFlightHudKind1CompassCenterImage; break;
    case 2:
        fldFlightHudCompassTaskSlot.task->draws[0]=&fldFlightHudKind2CompassHeadingImage;
        fldFlightHudCompassTaskSlot.task->draws[1]=&fldFlightHudKind2CompassFrameImage;
        fldFlightHudCompassTaskSlot.task->draws[2]=&fldFlightHudKind2CompassSteeringShadowImage;
        fldFlightHudCompassTaskSlot.task->draws[3]=&fldFlightHudKind2CompassSteeringImage;
        fldFlightHudCompassTaskSlot.task->draws[4]=&fldFlightHudKind2CompassCenterImage; break;
    case 3:
        fldFlightHudCompassTaskSlot.task->draws[0]=&fldFlightHudKind3CompassHeadingImage;
        fldFlightHudCompassTaskSlot.task->draws[1]=&fldFlightHudKind3CompassFrameImage;
        fldFlightHudCompassTaskSlot.task->draws[2]=&fldFlightHudKind3CompassSteeringShadowImage;
        fldFlightHudCompassTaskSlot.task->draws[3]=&fldFlightHudKind3CompassSteeringImage;
        fldFlightHudCompassTaskSlot.task->draws[4]=&fldFlightHudKind3CompassCenterImage; break;
    }
}
void fldFlightHudDeleteCompass(void) { if(fldFlightHudCompassTaskSlot.task!=0) fldFlightHudCompassTaskSlot.task->state=2; }
void fldFlightHudCreateCompass(s8 kind)
{
    fldFlightHudCompassTaskSlot.task=taskCreateAfterCurrent(lbl_803475A8,fldFlightHudCompassTask);
    fldFlightHudCompassTaskSlot.task->work=fn_801E1C7C(sizeof(fldHudCompassWork));
    fldFlightHudResetCompassMotion(); B_SET(hidden,1); B_SET(kind,kind);
    switch((s8)kind) {
    case 0: case 1: case 2: case 3:
        B_SET(steeringAngle,0); B_SET(targetSteeringAngle,0); B_SET(maxSteeringSpeed,360); B_SET(steeringAcceleration,50);
        B_SET(headingAngle,0); B_SET(targetHeadingAngle,0); B_SET(maxHeadingSpeed,700); B_SET(headingAcceleration,75); break;
    }
}
void fldFlightHudResetCompassMotion(void)
{
    B_POSITION(fldFlightHudCompassZero,fldFlightHudCompassZero);
    B_SET(steeringAngle,0); B_SET(steeringAcceleration,0); B_SET(appliedSteeringAcceleration,0); B_SET(maxSteeringSpeed,0); B_SET(steeringSpeed,0); B_SET(targetSteeringAngle,0);
    B_SET(headingAngle,0); B_SET(headingAcceleration,0); B_SET(appliedHeadingAcceleration,0); B_SET(maxHeadingSpeed,0); B_SET(headingSpeed,0); B_SET(targetHeadingAngle,0);
    B->pendingMode=10; B->mode=10;
}
void fldFlightHudSetCompassHeading(s32 steeringAngle,s32 targetSteeringAngle) { B_SET(headingAngle,steeringAngle); B_SET(targetHeadingAngle,targetSteeringAngle); }
void fldFlightHudSetCompassSteering(s32 steeringAngle,s32 targetSteeringAngle) { B_SET(steeringAngle,steeringAngle); B_SET(targetSteeringAngle,targetSteeringAngle); }
void fldFlightHudSetCompassHeadingTarget(s32 targetSteeringAngle) { B_SET(targetHeadingAngle,targetSteeringAngle); }
void fldFlightHudSetCompassSteeringTarget(s32 targetSteeringAngle) { B_SET(targetSteeringAngle,targetSteeringAngle); }
void fldFlightHudSetCompassMode(s8 mode)
{
    if(fldFlightHudCompassTaskSlot.task==0) return;
    if((s8)mode==9) { B->pendingMode=mode; return; }
    if((s8)mode==10) {
        switch((s8)mode) { case 2: case 3: case 6: return; }
        B->mode=mode; return;
    }
    B->mode=mode;
}
void fldFlightHudSetCompassHidden(s8 hidden) { B_SET(hidden,hidden); }

#define C_SET(field,value) do { if(fldFlightHudExtraPanelTaskSlot.task!=0) C->field=(value); } while(0)
#define C_POSITION(xValue,yValue) do { \
    if(fldFlightHudExtraPanelTaskSlot.task!=0) { C->transition.x=(xValue); C->transition.y=(yValue); } \
} while(0)

/* NON_MATCHING: fldFlightHudUpdateExtraPanel - state dispatch uses branches instead of the reference jump table */
s32 fldFlightHudUpdateExtraPanel(Task *task)
{
    fldHudExtraPanelWork *work=C;
    switch(work->mode) {
    case 4:
        C_SET(hidden,0); C_POSITION(fldFlightHudExtraZero,fldFlightHudExtraHiddenY);
        if(fldFlightHudExtraPanelTaskSlot.task!=0) fldFlightHudStartTransition(&C->transition,fldFlightHudExtraZero,fldFlightHudExtraZero);
        C_SET(mode,6); break;
    case 5:
        C_SET(hidden,0); C_POSITION(fldFlightHudExtraZero,fldFlightHudExtraZero);
        if(fldFlightHudExtraPanelTaskSlot.task!=0) fldFlightHudStartTransition(&C->transition,fldFlightHudExtraZero,fldFlightHudExtraHiddenY);
        C_SET(mode,6); break;
    case 6: if(fldFlightHudStepTransition(&C->transition)==1) { C_SET(mode,10); } break;
    case 7: C_SET(hidden,0); C_POSITION(fldFlightHudExtraZero,fldFlightHudExtraZero); C_SET(mode,10); break;
    case 8: C_SET(hidden,1); C_POSITION(fldFlightHudExtraZero,fldFlightHudExtraZero); C_SET(mode,10); break;
    case 9: goto update;
    case 10: goto update;
    default: goto update;
    }
update:
    fldFlightHudAnimateExtraPanel((s8)C->animationPhase);
    if(C->hidden==0) fldFlightHudDrawExtraPanel();
    return 1;
}
/* NON_MATCHING: fldFlightHudDrawExtraPanel - signed-index conversion-pool relocation differs */
void fldFlightHudDrawExtraPanel(void)
{
    Args args;
    f32 oldX,oldY;
    s32 imageIndex;
    for(imageIndex=0;imageIndex<5;++imageIndex) {
        args.draw=fldFlightHudExtraPanelTaskSlot.task->draws[imageIndex];
        oldX=args.draw->x; oldY=args.draw->y;
        if(imageIndex==3) args.draw->x=C->indicatorX+(C->transition.x+oldX);
        else args.draw->x=C->transition.x+oldX;
        args.draw->y=C->transition.y+fldFlightHudExtraPanelTaskSlot.task->draws[imageIndex]->y;
        args.depth=fldFlightHudExtraDepthStep*(f32)imageIndex+(fldFlightHudExtraDepth); args.angle=fldFlightHudExtraOne; args.flags=0; args.selector=0;
        if(imageIndex==1) { args.colorBrightness=C->segmentBrightness; args.colorOpacity=fldFlightHudExtraOne; }
        else if(imageIndex==2) {
            Sprite *sprite;
            args.colorBrightness=fldFlightHudExtraOne; args.colorOpacity=C->pulseOpacity;
            sprite=args.draw->sprites;
            /* [V] Only the first corner pulseOpacity changes; it is not restored. */
            sprite->corners[0].color&=0x00FFFFFF;
            sprite->corners[0].color|=(u32)(s32)(fldFlightHudExtraAlphaByteScale*C->pulseOpacity)<<24;
        } else { args.colorBrightness=fldFlightHudExtraOne; args.colorOpacity=fldFlightHudExtraOne; }
        switch(C->kind) { case 0: case 2: case 3: break; case 1: fldFlightHudDrawKind1Image(&args); break; }
        args.draw->x=oldX; args.draw->y=oldY;
    }
}
/* NON_MATCHING: fldFlightHudAnimateExtraPanel - work and floating temporaries use different registers across the reviewed animationPhase paths */
void fldFlightHudAnimateExtraPanel(s32 animationPhase)
{
    fldHudExtraPanelWork *work=C;
    f32 candidate;
    switch(animationPhase) {
    case 1:
        work->pulseOpacity=fldFlightHudExtraOne; work->segmentBrightness=fldFlightHudExtraDimBrightness; work->indicatorX-=fldFlightHudExtraRetreatStep;
        if(work->indicatorX<fldFlightHudExtraRetreatLimit) C->animationPhase=2;
        break;
    case 2: work->pulseOpacity=fldFlightHudExtraOne; work->segmentBrightness=fldFlightHudExtraDimBrightness; break;
    case 3:
        work->pulseOpacity=fldFlightHudExtraOne; work->segmentBrightness=fldFlightHudExtraDimBrightness; work->indicatorX+=fldFlightHudExtraOne;
        if(work->indicatorX>=fldFlightHudExtraZero) C->animationPhase=0;
        break;
    case 0:
        if(fldFlightHudExtraPulsePositionThreshold<work->indicatorX && work->indicatorX<fldFlightHudExtraPositionMaximum) { work->pulseOpacity=fldFlightHudExtraPulseInitialOpacity; C->animationPhase=4; }
        else work->pulseOpacity=fldFlightHudExtraMinimumOpacity;
        work->segmentBrightness=fldFlightHudExtraOne;
        work=C;
        work->indicatorX=work->targetIndicatorX;
        if(work->indicatorX>fldFlightHudExtraPositionMaximum) work->indicatorX=fldFlightHudExtraPositionMaximum;
        break;
    case 4:
        if(fldFlightHudExtraPulsePositionThreshold>=work->indicatorX) { work->pulseOpacity=fldFlightHudExtraMinimumOpacity; C->animationPhase=0; }
        else {
            candidate=work->pulseOpacity+(fldFlightHudExtraPulseStepNumerator*work->pulseDirection)/fldFlightHudExtraPulseStepDivisor;
            if(candidate<fldFlightHudExtraMinimumOpacity || fldFlightHudExtraMaximumOpacity<candidate) {
                work->pulseDirection*=fldFlightHudExtraPulseDirectionMultiplier[0];
                candidate+=(fldFlightHudExtraPulseStepNumerator*work->pulseDirection)/fldFlightHudExtraPulseStepDivisor;
            }
            work->pulseOpacity=candidate;
        }
        work->segmentBrightness=fldFlightHudExtraOne;
        work=C;
        work->indicatorX=work->targetIndicatorX;
        if(work->indicatorX>fldFlightHudExtraPositionMaximum) work->indicatorX=fldFlightHudExtraPositionMaximum;
        break;
    }
}
void fldFlightHudExtraPanelTask(Task *task)
{
    switch(task->state) {
    default: break;
    case 0: case 254:
        fldFlightHudExtraPanelTaskSlot.task->draws=fn_801E1C7C(5*sizeof(Draw *));
        switch(C->kind) {
        case 0: case 2: case 3: break;
        case 1:
            fldFlightHudExtraPanelTaskSlot.task->draws[0]=&fldFlightHudExtraBackgroundImage;
            fldFlightHudExtraPanelTaskSlot.task->draws[1]=&fldFlightHudExtraSegmentsImage;
            fldFlightHudExtraPanelTaskSlot.task->draws[2]=&fldFlightHudExtraPulseImage;
            fldFlightHudExtraPanelTaskSlot.task->draws[3]=&fldFlightHudExtraIndicatorImage;
            fldFlightHudExtraPanelTaskSlot.task->draws[4]=&fldFlightHudExtraOverlayImage; break;
        }
        task->state=1; break;
    case 1: if(fldFlightHudUpdateExtraPanel(task)==0) task->state=2; break;
    case 2: task->state=255; break;
    case 255: task->flags|=0x40; if(fldFlightHudExtraPanelTaskSlot.task!=0) fldFlightHudExtraPanelTaskSlot.task=0; break;
    }
}
void fldFlightHudDeleteExtraPanel(void) { if(fldFlightHudExtraPanelTaskSlot.task!=0) fldFlightHudExtraPanelTaskSlot.task->state=2; }
void fldFlightHudCreateExtraPanel(s8 kind)
{
    fldFlightHudExtraPanelTaskSlot.task=taskCreateAfterCurrent(lbl_803475A8,fldFlightHudExtraPanelTask);
    fldFlightHudExtraPanelTaskSlot.task->work=fn_801E1C7C(sizeof(fldHudExtraPanelWork));
    C_POSITION(fldFlightHudExtraZero,fldFlightHudExtraZero); C_SET(hidden,1); C_SET(kind,kind);
    switch((s8)kind) { case 0: case 2: case 3: break; case 1: C->pulseDirection=fldFlightHudExtraOne; C->segmentBrightness=fldFlightHudExtraOne; C->pulseOpacity=fldFlightHudExtraMinimumOpacity; break; }
}
void fldFlightHudSetExtraPanelMode(s8 mode) { C_SET(mode,mode); }


__declspec(section ".sdata2") const f32 fldFlightHudTransitionFrames=6.0f;
__declspec(section ".sdata2") const f32 fldFlightHudImageUnitScale=1.0f;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeHiddenX=-60.0f;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeZero=0.0f;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeNegativeOne=-1.0f;
__declspec(section ".sdata2") const f64 fldFlightHudAltitudeIntToFloatBias=4503601774854144.0;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeRangeMultiplier=2.0f;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeDrawOne=1.0f;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeFillFactor=0.5f;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeDepth=-1.3f;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeDepthStep=0.001f;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeOffset=75.0f;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeAcceleration=0.3f;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeMaxSpeed=3.0f;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeNormalRange=150.0f;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeNormalMinimum=-150.0f;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeKind3MarkerTravel=162.5f;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeKind3Range=325.0f;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeKind3StoredRange=400.0f;
__declspec(section ".sdata2") const f32 fldFlightHudAltitudeKind3Minimum=-325.0f;
__declspec(section ".sdata2") const f32 fldFlightHudCompassHiddenX=250.0f;
__declspec(section ".sdata2") const f32 fldFlightHudCompassZero=0.0f;
__declspec(section ".sdata2") const f32 fldFlightHudCompassAngleWrapThreshold=65535.0f;
__declspec(section ".sdata2") const f64 fldFlightHudCompassIntToFloatBias=4503601774854144.0;
__declspec(section ".sdata2") const f32 fldFlightHudCompassDepth=-1.3f;
__declspec(section ".sdata2") const f32 fldFlightHudCompassDepthStep=0.001f;
__declspec(section ".sdata2") const f32 fldFlightHudCompassDrawOne=1.0f;
__declspec(section ".sdata2") const f32 fldFlightHudEventMarkerCenterX=557.0f;
__declspec(section ".sdata2") const f32 fldFlightHudEventMarkerRadius=56.0f;
__declspec(section ".sdata2") const f32 fldFlightHudEventMarkerCenterY=373.0f;
__declspec(section ".sdata2") const f32 fldFlightHudEventMarkerDepth=-1.02f;
__declspec(section ".sdata2") const f32 fldFlightHudEventMarkerSize=24.0f;
__declspec(section ".sdata2") const f32 fldFlightHudExtraZero=0.0f;
__declspec(section ".sdata2") const f32 fldFlightHudExtraHiddenY=80.0f;
__declspec(section ".sdata2") const f32 fldFlightHudExtraDepth=-1.3f;
__declspec(section ".sdata2") const f32 fldFlightHudExtraDepthStep=0.01f;
__declspec(section ".sdata2") const f32 fldFlightHudExtraOne=1.0f;
__declspec(section ".sdata2") const f32 fldFlightHudExtraAlphaByteScale=255.0f;
__declspec(section ".sdata2") const f64 fldFlightHudExtraIntToFloatBias=4503601774854144.0;
__declspec(section ".sdata2") const f32 fldFlightHudExtraDimBrightness=0.5f;
__declspec(section ".sdata2") const f32 fldFlightHudExtraRetreatStep=3.0f;
__declspec(section ".sdata2") const f32 fldFlightHudExtraRetreatLimit=-5.0f;
__declspec(section ".sdata2") const f32 fldFlightHudExtraPulsePositionThreshold=165.0f;
__declspec(section ".sdata2") const f32 fldFlightHudExtraPositionMaximum=194.0f;
__declspec(section ".sdata2") const f32 fldFlightHudExtraPulseInitialOpacity=0.69f;
__declspec(section ".sdata2") const f32 fldFlightHudExtraMinimumOpacity=0.24f;
__declspec(section ".sdata2") const f32 fldFlightHudExtraPulseStepNumerator=0.46f;
__declspec(section ".sdata2") const f32 fldFlightHudExtraPulseStepDivisor=10.0f;
__declspec(section ".sdata2") const f32 fldFlightHudExtraMaximumOpacity=0.7f;
__declspec(section ".sdata2") const f32 fldFlightHudExtraPulseDirectionMultiplier[2]={-1.0f, 0.0f};

Draw fldFlightHudKind0CompassHeadingImage={fldFlightHudKind0Atlas, fldFlightHudKind0CompassHeadingSprites, 1, 108.0f, 108.0f, 516.0f, 332.0f};
Draw fldFlightHudKind0CompassFrameImage={fldFlightHudKind0Atlas, fldFlightHudKind0CompassFrameSprites, 1, 124.0f, 124.0f, 508.0f, 324.0f};
Draw fldFlightHudKind0CompassSteeringShadowImage={fldFlightHudKind0Atlas, fldFlightHudKind0CompassSteeringShadowSprites, 1, 22.0f, 92.0f, 564.0f, 346.0f};
Draw fldFlightHudKind0CompassSteeringImage={fldFlightHudKind0Atlas, fldFlightHudKind0CompassSteeringSprites, 1, 22.0f, 92.0f, 559.0f, 340.0f};
Draw fldFlightHudKind0CompassCenterImage={fldFlightHudKind0Atlas, fldFlightHudKind0CompassCenterSprites, 1, 14.0f, 14.0f, 563.0f, 379.0f};
Draw fldFlightHudKind1CompassHeadingImage={fldFlightHudKind1Atlas, fldFlightHudKind1CompassHeadingSprites, 1, 108.0f, 108.0f, 516.0f, 332.0f};
Draw fldFlightHudKind1CompassFrameImage={fldFlightHudKind1Atlas, fldFlightHudKind1CompassFrameSprites, 1, 124.0f, 124.0f, 508.0f, 324.0f};
Draw fldFlightHudKind1CompassSteeringShadowImage={fldFlightHudKind1Atlas, fldFlightHudKind1CompassSteeringShadowSprites, 1, 22.0f, 92.0f, 564.0f, 346.0f};
Draw fldFlightHudKind1CompassSteeringImage={fldFlightHudKind1Atlas, fldFlightHudKind1CompassSteeringSprites, 1, 22.0f, 92.0f, 559.0f, 340.0f};
Draw fldFlightHudKind1CompassCenterImage={fldFlightHudKind1Atlas, fldFlightHudKind1CompassCenterSprites, 1, 14.0f, 14.0f, 563.0f, 379.0f};
Draw fldFlightHudExtraBackgroundImage={fldFlightHudKind1Atlas, fldFlightHudExtraBackgroundSprites, 7, 216.0f, 32.0f, 212.0f, 416.0f};
Draw fldFlightHudExtraSegmentsImage={fldFlightHudKind1Atlas, fldFlightHudExtraSegmentsSprites, 30, 179.0f, 12.0f, 222.0f, 429.0f};
Draw fldFlightHudExtraPulseImage={fldFlightHudKind1Atlas, fldFlightHudExtraPulseSprites, 1, 15.0f, 18.0f, 403.0f, 423.0f};
Draw fldFlightHudExtraIndicatorImage={fldFlightHudKind1Atlas, fldFlightHudExtraIndicatorSprites, 2, 16.0f, 22.0f, 220.0f, 421.0f};
Draw fldFlightHudExtraOverlayImage={fldFlightHudKind1Atlas, fldFlightHudExtraOverlaySprites, 2, 216.0f, 32.0f, 212.0f, 416.0f};
Draw fldFlightHudKind2CompassHeadingImage={fldFlightHudKind2Atlas, fldFlightHudKind2CompassHeadingSprites, 1, 108.0f, 108.0f, 516.0f, 332.0f};
Draw fldFlightHudKind2CompassFrameImage={fldFlightHudKind2Atlas, fldFlightHudKind2CompassFrameSprites, 1, 124.0f, 124.0f, 508.0f, 324.0f};
Draw fldFlightHudKind2CompassSteeringShadowImage={fldFlightHudKind2Atlas, fldFlightHudKind2CompassSteeringShadowSprites, 1, 22.0f, 92.0f, 564.0f, 346.0f};
Draw fldFlightHudKind2CompassSteeringImage={fldFlightHudKind2Atlas, fldFlightHudKind2CompassSteeringSprites, 1, 22.0f, 92.0f, 559.0f, 340.0f};
Draw fldFlightHudKind2CompassCenterImage={fldFlightHudKind2Atlas, fldFlightHudKind2CompassCenterSprites, 1, 14.0f, 14.0f, 563.0f, 379.0f};
Draw fldFlightHudKind3CompassHeadingImage={fldFlightHudKind3Atlas, fldFlightHudKind3CompassHeadingSprites, 1, 108.0f, 108.0f, 516.0f, 332.0f};
Draw fldFlightHudKind3CompassFrameImage={fldFlightHudKind3Atlas, fldFlightHudKind3CompassFrameSprites, 1, 124.0f, 124.0f, 508.0f, 324.0f};
Draw fldFlightHudKind3CompassSteeringShadowImage={fldFlightHudKind3Atlas, fldFlightHudKind3CompassSteeringShadowSprites, 1, 22.0f, 92.0f, 564.0f, 346.0f};
Draw fldFlightHudKind3CompassSteeringImage={fldFlightHudKind3Atlas, fldFlightHudKind3CompassSteeringSprites, 1, 22.0f, 92.0f, 559.0f, 340.0f};
Draw fldFlightHudKind3CompassCenterImage={fldFlightHudKind3Atlas, fldFlightHudKind3CompassCenterSprites, 1, 14.0f, 14.0f, 563.0f, 379.0f};
