#include "game/field/world_map.h"

#pragma dont_inline on

/* [V] Complete bodies checked against 800ED8C4-800F0A18.
 * [I] Typed layouts and helper boundaries reconstruct observed accesses. */

extern struct { u8 unk0[6]; s8 mapVariant; u8 unk7[0x29]; s8 mapMode; } lbl_80310A1C;
extern u32 lbl_80310B3C[];
extern struct { u8 unk0[0x38]; f32 x, y, z; u8 unk44[4]; s32 angle; } *lbl_80347450;
typedef struct worldMapInputView { u32 unk0, unk4, pressedButtons; u8 unkC[8]; s16 horizontalAxis, verticalAxis; } worldMapInputView;
extern worldMapInputView *lbl_80311A60[];
extern UnkTask *lbl_803475A0;
extern s32 lbl_80347508, lbl_803475D8;
extern worldMapModelResourceView *fldFlightHudKind0Resource, *fldFlightHudKind1Resource, *fldFlightHudKind2Resource, *fldFlightHudKind3Resource;
extern worldMapSpriteImageView fldFlightHudKind0CompassHeadingImage, fldFlightHudKind0CompassFrameImage, fldFlightHudKind0CompassSteeringShadowImage, fldFlightHudKind0CompassSteeringImage, fldFlightHudKind0CompassCenterImage;
extern UnkTask *taskCreateAfterParent(UnkTask *, void (*)(void));
extern void *fn_801E1C7C(u32);
extern void memFree(void *);
extern void *memcpy(void *, const void *, u32);
extern void *memset(void *, s32, u32);
extern void *akFioLoadFile(const char *);
extern worldMapModelResourceView *mldLoadFile(const char *);
extern void *mllLoadFile(const char *);
extern void *mllGetEntryData(void *, s32);
extern void spriteImageArchiveInitFromBuffer(worldMapImageArchiveView *, void *);
extern worldMapSpriteImageView *spriteImageArchiveGetImage(worldMapImageArchiveView *, s32);
extern void mldLoadFieldSprite00(void), mldReleaseFieldSprite00(void);
extern void fadeSetOpaque(void), fadeStartIn(f32), fadeStartOut(f32);
extern void texLoadTexList(worldMapTextureListView *);
extern void texListRelease(worldMapTextureListView *, s32);
extern void animStepLinearTween(worldMapTweenView *);
extern void animInitLinear(worldMapTweenView *, s32, s32, f32, f32);
extern void animInitTween4(worldMapTweenView *, s32, s32, f32, f32, f32, f32, f32, f32, f32, f32);
extern void polygonSetRect(worldMapPolygonView *, u32, f32, f32, f32, f32, f32);
extern void polygonSetTriangle(worldMapPolygonView *, u32, f32, f32, f32, f32, f32, f32, f32);
extern void drawFlatColorPolygon(worldMapPolygonView *);
extern f32 textGetPriority(void);
extern void textPushColor(void), textSetPriority(f32), textSetColor(u32), textPopColor(s32);
extern void textQueueString(s32, s32, const char *);
extern void spriteDrawRotated(worldMapSpriteImageView *, s32, s32, s32, s32, worldMapTextureListView *, f32, f32, f32, f32);
typedef struct worldMapDrawStateView { u32 unk0[10]; } worldMapDrawStateView;
extern void drawStateInitDefault(worldMapDrawStateView *), drawStatePush(worldMapDrawStateView *);
extern void drawStatePop(void *), gfxApplyDrawState(void), fn_801D8080(void);
extern s32 texSelectTexlistIfLoaded(worldMapTextureListView *, s32);
extern void spriteDrawWithBrightnessAlpha(worldMapSpriteImageView *, f32, f32, f32);
extern void spriteDrawImageQuadsWithStateDefaultTexture(worldMapSpriteImageView *, s32, s32, s32, f32, f32, f32, f32);
extern void spriteDrawFieldImageTilesWithState(worldMapSpriteImageView *, s32, s32, s32, f32, f32, f32, f32);
extern void spriteDrawImageDefaultTransform(worldMapSpriteImageView *, s32, s32, s32, worldMapTextureListView *, f32, f32, f32, f32);
extern void spriteDrawImageTilesWithAngleUnits(worldMapSpriteImageView *, s32, s32, worldMapTextureListView *, f32, f32, f32, f32, f32, f32);

/* [V] The display strings remain external to avoid committing a bulk list
 * of game text. These symbolic references retain the original label table. */
extern const char lbl_802B1F04[], lbl_802B1F10[], lbl_802B1F20[], lbl_802B1F30[], lbl_802B1F40[];
extern const char lbl_802B1F50[], lbl_802B1F60[], lbl_802B1F74[], lbl_802B1F80[], lbl_802B1F90[];
extern const char lbl_802B1FA0[], lbl_802B1FAC[], lbl_802B1FB8[], lbl_802B1FCC[], lbl_802B1FDC[];
extern const char lbl_802B1FEC[], lbl_802B1FFC[], lbl_802B200C[], lbl_802B201C[], lbl_802B202C[];
extern const char lbl_802B203C[], lbl_802B2050[], lbl_802B2060[], lbl_802B206C[];
extern const char lbl_803498A8[], lbl_803498B0[], lbl_803498B8[], lbl_803498C0[];
const char worldMapModelPath00[] = "/field/sekai200.mld";
const char worldMapModelPath01[] = "/field/sekai201.mld";
const char worldMapModelPath02[] = "/field/sekai202.mld";
const char worldMapModelPath03[] = "/field/sekai203.mld";
const char worldMapModelPath04[] = "/field/sekai204.mld";
const char worldMapModelPath05[] = "/field/sekai205.mld";
const char worldMapModelPath06[] = "/field/sekai206.mld";
const char worldMapModelPath07[] = "/field/sekai207.mld";
const char worldMapModelPath08[] = "/field/sekai208.mld";
const char worldMapModelPath09[] = "/field/sekai209.mld";
const char worldMapModelPath10[] = "/field/sekai210.mld";
const char worldMapModelPath11[] = "/field/sekai211.mld";
const char worldMapModelPath12[] = "/field/sekai212.mld";
const char worldMapModelPath13[] = "/field/sekai213.mld";
const char worldMapModelPath14[] = "/field/sekai214.mld";
const char worldMapModelPath15[] = "/field/sekai215.mld";
const char worldMapModelPath16[] = "/field/sekai216.mld";
typedef struct worldMapRevealImageTable { s16 values[21]; } worldMapRevealImageTable;
typedef struct worldMapAreaImageTable { s16 values[17]; } worldMapAreaImageTable;
typedef struct worldMapMarkerImageTable { s16 values[40]; } worldMapMarkerImageTable;
typedef struct worldMapAltitudeImageTable { s16 values[10]; } worldMapAltitudeImageTable;
typedef struct worldMapMarkerLabelTable { worldMapMarkerLabel values[29]; } worldMapMarkerLabelTable;
const worldMapRevealImageTable worldMapRevealQuadrantImages = {{3, 3, 8, 108, 112, 12, 4, 9, 109, 113, 13, 5, 10, 110, 114, 14, 6, 11, 111, 115, 15}};
const worldMapAreaImageTable worldMapAreaOverlayImages = {{18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 33, 31, 30, 32, 33}};
const worldMapAreaImageTable worldMapAreaDetailImages = {{53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 107, 66, 106, 106}};
const worldMapMarkerImageTable worldMapMarkerLabelImages = {{68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,103,104,105,106,107}};
const worldMapAltitudeImageTable worldMapAltitudeImages = {{42,43,44,45,46,47,48,49,50,51}};
const worldMapMarkerLabelTable worldMapMarkerLabels = {{
    {6,0,lbl_802B1F04},{7,0,lbl_802B1F10},{8,0,lbl_802B1F20},{7,0,lbl_802B1F30},{7,0,lbl_802B1F40},
    {6,0,lbl_802B1F50},{6,0,lbl_802B1F50},{4,0,lbl_803498A8},{8,0,lbl_802B1F60},{3,0,lbl_803498B0},
    {5,0,lbl_802B1F74},{4,0,lbl_803498B8},{3,0,lbl_803498C0},{8,0,lbl_802B1F80},{7,0,lbl_802B1F90},
    {4,0,lbl_802B1FA0},{6,0,lbl_802B1FAC},{8,0,lbl_802B1FB8},{7,0,lbl_802B1FCC},{8,0,lbl_802B1FDC},
    {7,0,lbl_802B1FEC},{6,0,lbl_802B1FFC},{7,0,lbl_802B200C},{7,0,lbl_802B201C},{7,0,lbl_802B202C},
    {8,0,lbl_802B203C},{6,0,lbl_802B2050},{5,0,lbl_802B2060},{8,0,lbl_802B206C}
}};
const char worldMapSpriteArchivePath[] = "/field/hrs_wmap.mll";
const char worldMapAreaDataPath[] = "/field/wmaparea.bin";
worldMapModelEntry worldMapModels[17] = {
    {1,0,worldMapModelPath00},{2,0,worldMapModelPath01},{2,0,worldMapModelPath02},{2,0,worldMapModelPath03},{1,0,worldMapModelPath04},
    {1,0,worldMapModelPath05},{3,0,worldMapModelPath06},{2,0,worldMapModelPath07},{3,0,worldMapModelPath08},{3,0,worldMapModelPath09},
    {3,0,worldMapModelPath10},{3,0,worldMapModelPath11},{2,0,worldMapModelPath12},{3,0,worldMapModelPath13},{3,0,worldMapModelPath14},
    {3,0,worldMapModelPath15},{3,0,worldMapModelPath16}
};
#define ABSENT {-1.0f,-1.0f}
worldMapPoint worldMapMarkerOffsets[3][29] = {
    {{106,362},{77,267},{158,183},{140,75},{160,54},ABSENT,ABSENT,{289,216},{394,177},{363,122},ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT},
    {{208,284},{196,219},{241,165},{239,95},{252,71},{324,42},ABSENT,{340,188},{402,164},{384,124},ABSENT,{82,231},{20,158},{54,315},{72,179},ABSENT,ABSENT,ABSENT,ABSENT,{424,12},{408,62},ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT},
    {{178,277},{163,228},{208,185},{191,137},{207,119},{262,93},{267,117},{269,204},{320,186},{305,158},{275,268},{80,239},{33,184},{62,302},{76,200},{414,144},{398,116},{417,343},{411,28},{339,74},{328,111},{143,9},{114,146},{309,332},{179,203},{228,37},{207,124},ABSENT,{335,335}}
};
worldMapPoint worldMapMarkerLabelPositions[3][29] = {
    {{155,384},{89,289},{168,206},{129,96},{187,74},ABSENT,ABSENT,{344,265},{415,199},{384,139},ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT},
    {{220,308},{208,243},{254,189},{251,150},{264,94},{319,67},ABSENT,{371,243},{416,193},{397,150},ABSENT,{110,258},{47,183},{70,340},{106,204},ABSENT,ABSENT,ABSENT,ABSENT,{394,51},{419,91},ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT,ABSENT},
    {{189,306},{211,277},{227,217},{194,188},{220,148},{275,120},{292,169},{291,259},{340,240},{335,185},{292,324},{109,293},{51,208},{80,359},{104,229},{420,202},{426,141},{418,399},{416,83},{343,100},{347,142},{148,66},{116,174},{323,354},{185,235},{254,64},{220,148},ABSENT,{359,388}}
};
__declspec(section ".data") u8 worldMapRevealedCells[12][14] = {{0}};
f32 worldMapSpriteAngle;
s32 worldMapActive;
void *worldMapAreaLoadBuffer;
worldMapModelResourceView *worldMapCompassResource, *worldMapModelResource;
worldMapState *worldMapWork;
UnkTask *worldMapTasks[2];
#define W worldMapWork
#define T worldMapTasks[0]
#define TRANS(i) (&W->tweens[i])
#define SPRITE(desc, index) spriteImageArchiveGetImage(W->desc, index)
#define NORMALIZE_MODE(value) ((value) > 0 ? (value) - 1 : 0)
#define FLAG(bit) ((lbl_80310B3C[(u32)(bit) >> 5] & (1U << ((bit) & 31))) != 0)
#define CLAMP(value, low, high) do { if ((value) < (low)) (value) = (low); else if ((value) > (high)) (value) = (high); } while (0)
#define WORLD_PARAMETERS(mode, scale, x, y) do { \
    switch (mode) { case 1: scale=18.0f; x=228.0f; y=372.0f; break; \
    case 2: scale=28.0f; x=292.0f; y=308.0f; break; case 3: scale=37.0f; x=260.0f; y=308.0f; break; } \
} while (0)
#define WORLD_COORDINATES(wrap, scale, originX, originY, outX, outY) do { \
    f32 worldX=lbl_80347450->x, worldZ=lbl_80347450->z, wrappedZ=worldZ; \
    if ((wrap) && worldZ < -4800.0f && worldZ > -7200.0f) wrappedZ=7200.0f+(7200.0f+worldZ); \
    outX=(s32)((originX-(worldX/(scale)-16.0f))-8.0f); \
    outY=(s32)((originY-(wrappedZ/(scale)-16.0f))-16.0f); \
} while (0)

/* NON_MATCHING: worldMapGetSaveLocationId - world-coordinate temporaries, local label copy and clamp scheduling differ. */
s32 worldMapGetSaveLocationId(u8 *map)
{
    s8 labels[15] = {60,61,62,63,64,65,66,67,68,69,70,71,74,73,72};
    s32 mode=lbl_80310A1C.mapMode, x, y, result;
    f32 scale, originX, originY;
    switch (mode) {
    case 0: scale=18.0f; originX=228.0f; originY=372.0f; break;
    case 1: scale=28.0f; originX=292.0f; originY=308.0f; break;
    case 2: scale=37.0f; originX=260.0f; originY=308.0f; break;
    default: return -1;
    }
    WORLD_COORDINATES(mode==2,scale,originX,originY,x,y);
    if (mode==2) { CLAMP(x,36,484); CLAMP(y,52,436); }
    result=worldMapGetAreaAtPosition(map,mode,x,y);
    if (result<0 || result>=16) return -1;
    if (result==15) return labels[12];
    return labels[result];
}

/* NON_MATCHING: worldMapGetAreaAtPosition - staged float conversion, grid-index addition and volatile register selection differ. */
s32 worldMapGetAreaAtPosition(u8 *map, s32 index, f32 x, f32 y)
{
    s32 col,row;
    s32 result;
    if (x>0.0f) { x-=36.0f; col=x*0.0625f; } else col=0;
    if (y>0.0f) { f32 offset=y-53.0f; row=offset*0.0625f; } else row=0;
    if (col>=28) col=27; if (row>=24) row=23;
    result=map[col+(row*28+index*0x2A0)];
    if (lbl_80310A1C.mapVariant<14) { if (result==7) result=0; }
    else if (result==11) result=7;
    return result;
}

void worldMapTaskMain(void)
{
    /* [V] Original .sdata2 bytes give 0, 1, 0.5, -2, 0.75, 2 and 20
     * respectively. Keep the reference pool's symbol associations. */
    extern const f32 lbl_80349910, lbl_80349918, lbl_8034991C;
    extern const f32 lbl_80349920, lbl_80349924, lbl_80349928, lbl_8034992C;
    s16 draw=0;
    switch (T->unk19[0]) {
    case 0: case 254:
        worldMapInit();
        animInitLinear(TRANS(0),45,0,lbl_80349918,lbl_8034991C);
        { f32 offset=lbl_80349920;
          TRANS(0)->flags|=2; TRANS(0)->flags|=4;
          animInitTween4(TRANS(1),30,0,lbl_80349918,offset,offset,offset,
              lbl_80349924,lbl_80349928,lbl_80349928,lbl_80349928); }
        TRANS(1)->flags|=2; TRANS(1)->flags|=4;
        animInitLinear(TRANS(2),1,0,lbl_80349910,lbl_80349910);
        animInitLinear(TRANS(3),1,0,lbl_80349910,lbl_80349910);
        animInitLinear(TRANS(4),1,0,lbl_80349910,lbl_80349910);
        worldMapModelResource=mldLoadFile(W->mapModel.path); texLoadTexList(worldMapModelResource->record->textureList);
        W->spriteArchive=mllLoadFile(worldMapSpriteArchivePath);
        { void *data;
          W->backgroundImages=fn_801E1C7C(0x14); data=mllGetEntryData(W->spriteArchive,0); spriteImageArchiveInitFromBuffer(W->backgroundImages,data);
          W->mapImages=fn_801E1C7C(0x14); data=mllGetEntryData(W->spriteArchive,1); spriteImageArchiveInitFromBuffer(W->mapImages,data);
          W->overlayImages=fn_801E1C7C(0x14); data=mllGetEntryData(W->spriteArchive,2); spriteImageArchiveInitFromBuffer(W->overlayImages,data); }
        mldLoadFieldSprite00(); fadeSetOpaque(); fadeStartIn(lbl_8034992C); worldMapActive=1; T->unk19[0]=1; break;
    case 1: draw=1; if (lbl_80347508!=1) T->unk19[0]=2; break;
    case 2: draw=1; if (worldMapUpdateInput()!=-1) T->unk19[0]=3; break;
    case 3: draw=1; fadeStartOut(lbl_8034992C); T->unk19[0]=4; break;
    case 4: draw=1; if (lbl_80347508!=1) T->unk19[0]=5; break;
    case 5: case 255:
        if (W->backgroundImages!=0) { memFree(W->backgroundImages); W->backgroundImages=0; }
        if (W->mapImages!=0) { memFree(W->mapImages); W->mapImages=0; }
        if (W->overlayImages!=0) { memFree(W->overlayImages); W->overlayImages=0; }
        if (W->spriteArchive!=0) { memFree(W->spriteArchive); W->spriteArchive=0; }
        if (worldMapModelResource!=0) { texListRelease(worldMapModelResource->record->textureList,1); memFree(worldMapModelResource); worldMapModelResource=0; }
        if (worldMapCompassResource!=0) worldMapCompassResource=0;
        worldMapSaveOrRestoreCompassPositions(1); mldReleaseFieldSprite00(); worldMapActive=0; T->unk18|=0x40; T=0; break;
    }
    if (lbl_803475D8!=1 && draw==1) worldMapDraw();
}

void worldMapCreateTask(void)
{
    T=taskCreateAfterParent(lbl_803475A0,worldMapTaskMain);
    T->unk24=fn_801E1C7C(sizeof(worldMapState));
    memset(T->unk24,0,sizeof(worldMapState)); T->unk19[0]=0;
    W=T->unk24; worldMapModelResource=0;
}

/* NON_MATCHING: worldMapDraw - draw-loop coordinate counters and saved float/register allocation differ. */
void worldMapDraw(void)
{
    s16 row,col,i;
    f32 depth;
    s32 marker;
    W->cursorArea=worldMapGetRevealedAreaAtPosition(W->mapMode,W->cursorX,W->cursorY);
    for (i=0;i<5;i++) animStepLinearTween(TRANS(i));
    depth=-10000.0f;
    { s32 x=0,y=0;
      for (row=0;row<8;row++,y+=64) {
        x=0;
        for (col=0;col<10;col++,x+=64) depth=worldMapDrawSprite(0xA000,SPRITE(backgroundImages,0),0,-1,x,y,depth,1.0f,1.0f);
      } }
    worldMapDrawSprite(0x2003,SPRITE(overlayImages,0),0,-1,0.0f,0.0f,-8000.0f,1.0f,1.0f);
    if (worldMapDrawRevealMask()) {
        f32 x,y,next,alpha;
        depth=worldMapDrawSprite(1,SPRITE(mapImages,0),0,-1,0.0f,0.0f,-4000.0f,1.0f,1.0f);
        worldMapDrawSprite(2,SPRITE(overlayImages,1),0,-1,0.0f,0.0f,depth,1.0f,1.0f);
        worldMapDrawAreaOverlays();
        depth=worldMapDrawSprite(3,SPRITE(overlayImages,34),2,-1,0.0f,0.0f,-2000.0f,1.0f,1.0f);
        worldMapDrawSprite(1,SPRITE(mapImages,1),0,-1,0.0f,0.0f,depth,1.0f,1.0f);
        worldMapDrawMarkersAndCompass();
        marker=worldMapFindHoveredMarker(W->cursorX,W->cursorY);
        if (marker!=-1) { worldMapDrawMarkerTooltip(marker); W->lastHoveredMarker=marker; }
        else if (TRANS(2)->frameCount>0) worldMapDrawMarkerTooltip(W->lastHoveredMarker);
        x=W->cursorX-35; y=W->cursorY-29;
        depth=worldMapDrawSprite(0x8002,SPRITE(overlayImages,38),0,-1,x,y,-100.0f,1.0f,1.0f);
        x+=15.0f; y+=9.0f; alpha=TRANS(0)->value0;
        worldMapDrawSprite(0x8002,SPRITE(overlayImages,37),0,-1,x,y,depth,1.0f,alpha);
        next=TRANS(2)->value0; alpha=TRANS(3)->value0;
        switch (W->hoverTransition) {
        case 1:
            animInitLinear(TRANS(2),6,0,next,0.7f); animInitLinear(TRANS(3),6,0,alpha,1.0f); W->hoverTransition=0; break;
        case 2:
            animInitLinear(TRANS(2),6,0,next,0.0f); animInitLinear(TRANS(3),6,0,alpha,0.0f); W->hoverTransition=0; break;
        }
    }
}

s32 worldMapUpdateInput(void)
{
    worldMapInputView *input=lbl_80311A60[0];
    if ((input->pressedButtons&0x1000) || (input->pressedButtons&0x200) || (input->pressedButtons&0x800)) return 0;
    W->cursorX+=input->horizontalAxis/16; W->cursorY+=lbl_80311A60[0]->verticalAxis/16;
    CLAMP(W->cursorY,52,436); CLAMP(W->cursorX,36,484); return -1;
}

/* NON_MATCHING: worldMapInit - marker-array unrolling, coordinate snapshots and literal associations differ. */
void worldMapInit(void)
{
    u8 group[17]={0,0,0,0,0,0,1,0,1,1,1,1,0,1,1,1,1};
    s16 row,col,i,count;
    s32 mode;
    f32 scale,originX,originY;
    W->mapVariant=lbl_80310A1C.mapVariant; W->mapModel=worldMapModels[W->mapVariant]; W->compassOffsetMode=group[W->mapVariant]; W->unk18=0;
    switch (lbl_80310A1C.mapMode) { case 1: W->mapMode=2; break; case 2: W->mapMode=3; break; default: W->mapMode=1; break; }
    worldMapAreaLoadBuffer=akFioLoadFile(worldMapAreaDataPath); memcpy(W->areas,worldMapAreaLoadBuffer,sizeof(W->areas)); memFree(worldMapAreaLoadBuffer);
    count=0;
    for (row=11;row>=0;row--) for (col=13;col>=0;col--) { worldMapRevealedCells[row][col]=FLAG((s16)(count+0x520)); count++; }
    worldMapBuildRevealQuadrants(W->mapMode);
    worldMapCompassResource=0;
    if (W->compassOffsetMode==0) {
        if (fldFlightHudKind0Resource!=0) worldMapCompassResource=fldFlightHudKind0Resource; else if (fldFlightHudKind1Resource!=0) worldMapCompassResource=fldFlightHudKind1Resource;
        if (worldMapCompassResource==0) { if (fldFlightHudKind2Resource!=0) worldMapCompassResource=fldFlightHudKind2Resource; else if (fldFlightHudKind3Resource!=0) worldMapCompassResource=fldFlightHudKind3Resource; }
    } else {
        if (fldFlightHudKind2Resource!=0) worldMapCompassResource=fldFlightHudKind2Resource; else if (fldFlightHudKind3Resource!=0) worldMapCompassResource=fldFlightHudKind3Resource;
        if (worldMapCompassResource==0) { if (fldFlightHudKind0Resource!=0) worldMapCompassResource=fldFlightHudKind0Resource; else if (fldFlightHudKind1Resource!=0) worldMapCompassResource=fldFlightHudKind1Resource; }
    }
    mode=W->mapMode;
    WORLD_PARAMETERS(mode,scale,originX,originY);
    mode=(s16)NORMALIZE_MODE(mode);
    for (i=0;i<29;i++) { W->markerPositions[i].x=36.0f+worldMapMarkerOffsets[mode][i].x; W->markerPositions[i].y=52.0f+worldMapMarkerOffsets[mode][i].y; }
    worldMapUpdateMarkerVisibility();
    WORLD_COORDINATES(W->mapMode==3,scale,originX,originY,W->playerX,W->playerY);
    if (W->mapMode==3) { CLAMP(W->playerX,36,484); CLAMP(W->playerY,52,436); }
    W->outsideMapEdges=0; W->edgeArrowX=W->playerX; W->edgeArrowY=W->playerY;
    if (W->playerX<36) { W->edgeArrowX=28; W->outsideMapEdges|=1; }
    else if (W->playerX>484) { W->edgeArrowX=476; W->outsideMapEdges|=2; }
    if (W->playerY<52) { W->edgeArrowY=44; W->outsideMapEdges|=4; }
    else if (W->playerY>436) { W->edgeArrowY=428; W->outsideMapEdges|=8; }
    W->altitudeIconCount=(s32)(1.0f+((150.0f+lbl_80347450->y)-0.1f)/30.0f);
    if (W->altitudeIconCount>=10) W->altitudeIconCount=10;
    if (W->outsideMapEdges==0) { W->cursorX=W->playerX; W->cursorY=W->playerY; } else { W->cursorX=272; W->cursorY=228; }
    worldMapSaveOrRestoreCompassPositions(0); W->hoverTransition=0; W->markerHovered=0;
    W->cursorArea=worldMapGetRevealedAreaAtPosition(W->mapMode,W->cursorX,W->cursorY); W->displayedArea=W->cursorArea; worldMapSpriteAngle=0.0f;
}

#define SAVE_SPRITE(index, sprite) do { W->savedCompassX[index]=(sprite).positionX; W->savedCompassY[index]=(sprite).positionY; } while (0)
#define RESTORE_SPRITE(index, sprite) do { (sprite).positionX=W->savedCompassX[index]; (sprite).positionY=W->savedCompassY[index]; } while (0)
void worldMapSaveOrRestoreCompassPositions(s16 restore)
{
    if (restore==0) {
        SAVE_SPRITE(0,fldFlightHudKind0CompassHeadingImage); SAVE_SPRITE(1,fldFlightHudKind0CompassFrameImage); SAVE_SPRITE(2,fldFlightHudKind0CompassSteeringShadowImage); SAVE_SPRITE(3,fldFlightHudKind0CompassSteeringImage); SAVE_SPRITE(4,fldFlightHudKind0CompassCenterImage);
    } else {
        worldMapState *work=W;
        fldFlightHudKind0CompassHeadingImage.positionX=work->savedCompassX[0]; fldFlightHudKind0CompassHeadingImage.positionY=work->savedCompassY[0];
        fldFlightHudKind0CompassFrameImage.positionX=work->savedCompassX[1]; fldFlightHudKind0CompassFrameImage.positionY=work->savedCompassY[1];
        fldFlightHudKind0CompassSteeringShadowImage.positionX=work->savedCompassX[2]; fldFlightHudKind0CompassSteeringShadowImage.positionY=work->savedCompassY[2];
        fldFlightHudKind0CompassSteeringImage.positionX=work->savedCompassX[3]; fldFlightHudKind0CompassSteeringImage.positionY=work->savedCompassY[3];
        fldFlightHudKind0CompassCenterImage.positionX=work->savedCompassX[4]; fldFlightHudKind0CompassCenterImage.positionY=work->savedCompassY[4];
    }
}

/* NON_MATCHING: worldMapGetRevealedAreaAtPosition - signed mode/grid conversion temporaries and literal associations differ. */
s32 worldMapGetRevealedAreaAtPosition(s32 mode,f32 x,f32 y)
{
    s32 map=NORMALIZE_MODE(mode);
    s32 col,row;
    s32 result;
    if (x>0.0f) { x-=36.0f; col=x*0.0625f; } else col=0;
    if (y>0.0f) { f32 offset=y-53.0f; row=offset*0.0625f; } else row=0;
    if (col>=28) col=27; if (row>=24) row=23;
    if (worldMapRevealedCells[row/2][col/2]!=0) {
        result=W->areas[map][row][col];
        if (W->mapVariant<14) { if (result==7) result=0; }
        else if (result==11) result=7;
    } else result=12;
    return result;
}

/* NON_MATCHING: worldMapFindHoveredMarker - point/visibility iterators and floating bounds use different registers. */
s32 worldMapFindHoveredMarker(f32 x,f32 y)
{
    f32 left=x-16.0f, top=y-16.0f, right=32.0f+left, bottom=32.0f+top;
    s32 i;
    worldMapState *work=W;
    worldMapPoint *point=work->markerPositions;
    u8 *active=(u8 *)work->markerVisible;
    for (i=0;i<29;i++,point++,active++) {
        f32 px=point->x, py=point->y-8.0f;
        if (px>left && px<right && py>top && py<bottom && *active==1) {
            if (work->markerHovered==0) { work->markerHovered=1; W->hoverTransition=1; }
            return i;
        }
    }
    if (work->markerHovered==1) { work->markerHovered=0; W->hoverTransition=2; }
    return -1;
}

/* NON_MATCHING: worldMapUpdateMarkerVisibility - bit normalization and marker-table iterator register allocation differ. */
void worldMapUpdateMarkerVisibility(void)
{
    s16 mode=(s16)NORMALIZE_MODE(W->mapMode);
    s32 i;
    for (i=0;i<29;i++) {
        W->markerVisible[i]=0;
        if (FLAG(i+0x500) && worldMapMarkerOffsets[mode][i].x>=0.0f && worldMapMarkerOffsets[mode][i].y>=0.0f) {
            W->markerVisible[i]=1;
            if (W->mapVariant>=15) { if (i==4) W->markerVisible[i]=0; if (i==3) W->markerVisible[i]=0; }
            else if (i==26) W->markerVisible[i]=0;
            if (i==5 && (lbl_80310B3C[0xC]&0x08000000)) W->markerVisible[i]=0;
        }
    }
}

/* NON_MATCHING: worldMapBuildRevealQuadrants - cell iterators and explicit classification branches schedule differently. */
void worldMapBuildRevealQuadrants(u16 unused)
{
    s32 row,col;
    for (row=0;row<12;row++) for (col=0;col<14;col++) {
        if (worldMapRevealedCells[row][col]!=0) {
            W->revealQuadrants[row][col].topLeft=255; W->revealQuadrants[row][col].topRight=255;
            W->revealQuadrants[row][col].bottomLeft=255; W->revealQuadrants[row][col].bottomRight=255;
            if (col>0) {
                W->revealQuadrants[row][col-1].topRight|=0x20; W->revealQuadrants[row][col-1].bottomRight|=0x20;
                if (worldMapRevealedCells[row][col-1]==0) {
                    if (row>0) {
                        if (worldMapRevealedCells[row-1][col]!=0) W->revealQuadrants[row-1][col-1].bottomRight|=0x20;
                        else W->revealQuadrants[row-1][col-1].bottomRight|=0x22;
                    }
                    if (row<11) {
                        if (worldMapRevealedCells[row+1][col]!=0) W->revealQuadrants[row+1][col-1].topRight|=0x20;
                        else W->revealQuadrants[row+1][col-1].topRight|=0x21;
                    }
                }
            }
            if (col<13) {
                W->revealQuadrants[row][col+1].topLeft|=0x10; W->revealQuadrants[row][col+1].bottomLeft|=0x10;
                if (worldMapRevealedCells[row][col+1]==0) {
                    if (row>0) {
                        if (worldMapRevealedCells[row-1][col]!=0) W->revealQuadrants[row-1][col+1].bottomLeft|=0x10;
                        else W->revealQuadrants[row-1][col+1].bottomLeft|=0x12;
                    }
                    if (row<11) {
                        if (worldMapRevealedCells[row+1][col]!=0) W->revealQuadrants[row+1][col+1].topLeft|=0x10;
                        else W->revealQuadrants[row+1][col+1].topLeft|=0x11;
                    }
                }
            }
            if (row>0) { W->revealQuadrants[row-1][col].bottomLeft|=2; W->revealQuadrants[row-1][col].bottomRight|=2; }
            if (row<11) { W->revealQuadrants[row+1][col].topLeft|=1; W->revealQuadrants[row+1][col].topRight|=1; }
        }
    }
    for (row=0;row<12;row++) for (col=0;col<14;col++) {
        worldMapRevealCell *cell=&W->revealQuadrants[row][col];
        u8 topLeftFlags=cell->topLeft,topRightFlags=cell->topRight,bottomLeftFlags=cell->bottomLeft,bottomRightFlags=cell->bottomRight;
        u8 topLeftImage,topRightImage,bottomLeftImage,bottomRightImage;
        switch (topLeftFlags) {
        case 1: topLeftImage=3; break; case 16: topLeftImage=4; break;
        case 17:
            if (topRightFlags==1 && bottomLeftFlags==16) topLeftImage=2;
            else if (topRightFlags==1) { if (bottomLeftFlags==18) topLeftImage=2; else topLeftImage=3; }
            else if (bottomLeftFlags==16) { if (topRightFlags==33) topLeftImage=2; else topLeftImage=4; }
            else topLeftImage=5;
            break;
        case 255: topLeftImage=0; break; default: topLeftImage=1; break;
        }
        switch (topRightFlags) {
        case 1: topRightImage=8; break; case 32: topRightImage=9; break;
        case 33:
            if (topLeftFlags==1 && bottomRightFlags==32) topRightImage=7;
            else if (topLeftFlags==1) { if (bottomRightFlags==34) topRightImage=7; else topRightImage=8; }
            else if (bottomRightFlags==32) { if (topLeftFlags==17) topRightImage=7; else topRightImage=9; }
            else topRightImage=10;
            break;
        case 255: topRightImage=0; break; default: topRightImage=6; break;
        }
        switch (bottomLeftFlags) {
        case 2: bottomLeftImage=13; break; case 16: bottomLeftImage=14; break;
        case 18:
            if (topLeftFlags==16 && bottomRightFlags==2) bottomLeftImage=12;
            else if (bottomRightFlags==2) { if (topLeftFlags==17) bottomLeftImage=12; else bottomLeftImage=13; }
            else if (topLeftFlags==16) { if (bottomRightFlags==34) bottomLeftImage=12; else bottomLeftImage=14; }
            else bottomLeftImage=15;
            break;
        case 255: bottomLeftImage=0; break; default: bottomLeftImage=11; break;
        }
        switch (bottomRightFlags) {
        case 2: bottomRightImage=18; break; case 32: bottomRightImage=19; break;
        case 34:
            if (bottomLeftFlags==2 && topRightFlags==32) bottomRightImage=17;
            else if (bottomLeftFlags==2) { if (topRightFlags==33) bottomRightImage=17; else bottomRightImage=18; }
            else if (topRightFlags==32) { if (bottomLeftFlags==18) bottomRightImage=17; else bottomRightImage=19; }
            else bottomRightImage=20;
            break;
        case 255: bottomRightImage=0; break; default: bottomRightImage=16; break;
        }
        if (topLeftFlags==17 && topRightFlags==33 && bottomLeftFlags==18 && bottomRightFlags==34) { topLeftImage=2; topRightImage=7; bottomLeftImage=12; bottomRightImage=17; }
        cell->topLeft=topLeftImage; W->revealQuadrants[row][col].topRight=topRightImage; W->revealQuadrants[row][col].bottomLeft=bottomLeftImage; W->revealQuadrants[row][col].bottomRight=bottomRightImage;
    }
}

/* NON_MATCHING: worldMapDrawMarkerTooltip - label-box geometry, signed coordinate conversions and stack temporaries differ. */
void worldMapDrawMarkerTooltip(s32 index)
{
    worldMapMarkerLabelTable labels=worldMapMarkerLabels;
    if (index<29) {
        worldMapState *work=W;
        f32 depth=-500.0f, saved;
        u32 color=((u32)(255.0f*work->tweens[2].value0)<<24)|0xFFFFFF;
        f32 px=work->markerPositions[index].x, py=work->markerPositions[index].y;
        u16 left=0;
        s16 x,y,width,textX,textY;
        s32 initialX,initialY;
        if (px>256.0f) { left=1; initialX=(s32)((px-128.0f)-48.0f); }
        else initialX=(s32)(48.0f+px);
        if (py>128.0f) initialY=(s32)((py-28.0f)-32.0f);
        else initialY=(s32)(32.0f+py);
        if (labels.values[index].characterCount>5) {
            if (left==1) x=initialX-(labels.values[index].characterCount-5)*24; else x=initialX;
            textX=x+2; width=128+(labels.values[index].characterCount-5)*24;
        } else { x=initialX; width=128; textX=initialX+(5-labels.values[index].characterCount)*12+2; }
        y=initialY; textY=y+2;
        polygonSetRect(&work->tooltipBackground,color,-500.0f,x,y,width,28.0f);
        depth+=0.5f;
        if (left) polygonSetTriangle(&W->tooltipPointer,color,depth,4.0f+W->markerPositions[index].x,W->markerPositions[index].y,x+width,y,x+width,y+28);
        else polygonSetTriangle(&W->tooltipPointer,color,depth,4.0f+W->markerPositions[index].x,W->markerPositions[index].y,x,y,x,y+28);
        depth+=10.0f; drawFlatColorPolygon(&W->tooltipBackground); drawFlatColorPolygon(&W->tooltipPointer);
        color=((u32)(255.0f*W->tweens[3].value0)<<24)|0x100800;
        saved=textGetPriority(); textPushColor(); textSetPriority(depth); textSetColor(color);
        textQueueString(textX,textY,labels.values[index].text); textPopColor(1); textSetPriority(saved);
    }
}

#define DRAW_ICON(flags, index, x, y, depth, alpha) worldMapDrawSprite(flags,SPRITE(overlayImages,index),0,-1,x,y,depth,1.0f,alpha)
#define DRAW_GLOBAL(flags, sprite, x, y, depth) do { \
    f32 px=x, py=y; if (W->compassOffsetMode!=0) { px+=8.0f; py+=8.0f; } \
    depth=worldMapDrawSprite(flags,&sprite,0,-1,px,py,depth,1.0f,1.0f); \
} while (0)
/* NON_MATCHING: worldMapDrawMarkersAndCompass - marker/altitude loops and sprite argument temporaries allocate differently. */
void worldMapDrawMarkersAndCompass(void)
{
    worldMapMarkerImageTable icons=worldMapMarkerLabelImages;
    worldMapAltitudeImageTable heights=worldMapAltitudeImages;
    f32 labelDepth=-1000.0f, markerDepth=-900.0f, depth, x, y;
    f32 lastX,lastY;
    s32 i;
    for (i=0;i<29;i++) {
        if (W->markerVisible[i]==1) {
            s32 mode=W->mapMode;
            f32 iconX=worldMapMarkerLabelPositions[mode-1][i].x, iconY=worldMapMarkerLabelPositions[mode-1][i].y;
            labelDepth=DRAW_ICON(0x8002,icons.values[i],iconX,iconY,labelDepth,1.0f);
            lastX=W->markerPositions[i].x; lastY=W->markerPositions[i].y-16.0f;
            markerDepth=DRAW_ICON(0x8002,39,lastX,lastY,markerDepth,1.0f);
        }
    }
    depth=markerDepth;
    /* [V] No active marker leaves these coordinates unset in the reference. */
    for (i=0;i<W->altitudeIconCount;i++) depth=DRAW_ICON(2,heights.values[i],lastX,lastY,depth,1.0f);
    x=W->playerX-16; y=(W->playerY-16)+TRANS(1)->value2;
    if (W->outsideMapEdges==0) {
        worldMapSpriteImageView *sprite=SPRITE(overlayImages,52);
        worldMapSpriteAngle=(f32)(65535U-((u32)lbl_80347450->angle%65535U));
        sprite->positionX=x-12.0f; sprite->positionY=y-32.0f;
        spriteDrawRotated(sprite,(s32)(sprite->unkC*0.5f),(s32)sprite->unk10,0,0,worldMapModelResource->record->textureList,
            depth,worldMapSpriteAngle,1.0f,TRANS(1)->value0);
        depth=0.05f*(f32)sprite->quadCount+depth;
        labelDepth=DRAW_ICON(0x8002,67,x,y,depth,1.0f);
    } else {
        depth=DRAW_ICON(0x8002,67,513.0f,287.0f,depth,1.0f);
        labelDepth=DRAW_ICON(2,40,x,y,depth,1.0f);
    }
    {
        worldMapState *work=W;
        s32 draw=1;
        switch (work->outsideMapEdges) {
        case 1: worldMapSpriteAngle=16384.0f; break;
        case 2: worldMapSpriteAngle=49152.0f; break;
        case 4: worldMapSpriteAngle=32768.0f; break;
        case 8: worldMapSpriteAngle=0.0f; break;
        case 5: worldMapSpriteAngle=24576.0f; break;
        case 9: worldMapSpriteAngle=8192.0f; break;
        case 6: worldMapSpriteAngle=40960.0f; break;
        case 10: worldMapSpriteAngle=57344.0f; break;
        default: draw=0; break;
        }
        if (draw==1) labelDepth=worldMapDrawSprite(0xC002,spriteImageArchiveGetImage(work->overlayImages,35),0,-1,work->edgeArrowX,work->edgeArrowY,labelDepth,1.0f,1.0f);
    }
    depth=labelDepth;
    DRAW_GLOBAL(0x8004,fldFlightHudKind0CompassHeadingImage,500.0f,332.0f,depth);
    DRAW_GLOBAL(0x8004,fldFlightHudKind0CompassFrameImage,492.0f,324.0f,depth);
    worldMapSpriteAngle=(f32)(65535-(lbl_80347450->angle%65535));
    DRAW_GLOBAL(0xC004,fldFlightHudKind0CompassSteeringShadowImage,548.0f,346.0f,depth);
    DRAW_GLOBAL(0xC004,fldFlightHudKind0CompassSteeringImage,543.0f,340.0f,depth);
    DRAW_GLOBAL(0x8004,fldFlightHudKind0CompassCenterImage,547.0f,379.0f,depth);
}

/* NON_MATCHING: worldMapDrawAreaOverlays - local sprite-index table addressing and fade temporaries differ. */
s32 worldMapDrawAreaOverlays(void)
{
    worldMapAreaImageTable areas=worldMapAreaOverlayImages, extra=worldMapAreaDetailImages;
    f32 depth=DRAW_ICON(2,2,0.0f,0.0f,-3000.0f,1.0f);
    depth=DRAW_ICON(2,16,0.0f,0.0f,depth,1.0f);
    depth=DRAW_ICON(2,17,0.0f,0.0f,depth,1.0f);
    if (W->cursorArea<16) {
        depth=DRAW_ICON(2,areas.values[W->cursorArea],0.0f,0.0f,depth,1.0f);
        if (W->cursorArea!=W->displayedArea) {
            W->fadingArea=W->displayedArea; W->displayedArea=W->cursorArea;
            animInitLinear(TRANS(4),10,0,1.0f,0.0f);
        }
        if (TRANS(4)->frameCount>0) depth=DRAW_ICON(2,areas.values[W->fadingArea],0.0f,0.0f,depth,TRANS(4)->value0);
    }
    if (W->cursorArea<16 && W->cursorArea!=15) DRAW_ICON(2,extra.values[W->cursorArea],0.0f,0.0f,depth,1.0f);
    return -1;
}

#define DRAW_CELL(part, xPos, yPos) do { \
    u8 code=W->revealQuadrants[row][col].part; \
    if (code!=0) { \
        worldMapSpriteImageView *sprite=SPRITE(overlayImages,indices.values[code]); \
        sprite->positionX=(xPos); sprite->positionY=(yPos); \
        spriteDrawWithBrightnessAlpha(sprite,depth,1.0f,1.0f); depth=0.05f*(f32)sprite->quadCount+depth; \
    } \
} while (0)
/* NON_MATCHING: worldMapDrawRevealMask - literal-pool relocation associations differ; cell drawing instructions otherwise match. */
s32 worldMapDrawRevealMask(void)
{
    extern const f32 lbl_803499EC;
    worldMapDrawStateView state;
    worldMapRevealImageTable indices=worldMapRevealQuadrantImages;
    f32 depth=lbl_803499EC;
    s32 result,row,col;
    drawStateInitDefault(&state); drawStatePush(&state);
    result=texSelectTexlistIfLoaded(worldMapModelResource->record->textureList,1);
    if (result!=0) {
        for (row=0;row<12;row++) for (col=0;col<14;col++) {
            DRAW_CELL(topLeft,36+col*32,53+row*32);
            DRAW_CELL(topRight,52+col*32,53+row*32);
            DRAW_CELL(bottomLeft,36+col*32,69+row*32);
            DRAW_CELL(bottomRight,52+col*32,69+row*32);
        }
        fn_801D8080();
    }
    drawStatePop(0); gfxApplyDrawState(); return result;
}

/* NON_MATCHING: worldMapDrawSprite - unsigned-to-float conversion uses a compiler-generated literal association. */
f32 worldMapDrawSprite(u32 flags,worldMapSpriteImageView *sprite,s32 blendMode,u32 colorOverride,f32 x,f32 y,f32 depth,f32 brightness,f32 alpha)
{
    extern const f32 lbl_80349910, lbl_80349918, lbl_8034998C;
    u16 mode=flags;
    f32 angle;
    u32 savedColor=sprite->quads->argbColor;
    s32 flip;
    if (flags&0x8000) { sprite->positionX=x; sprite->positionY=y; }
    if (colorOverride!=-1) sprite->quads->argbColor=colorOverride;
    angle=(mode&0x4000) ? worldMapSpriteAngle : lbl_80349910;
    flip=((mode>>13)&1)^1;
    switch (mode&255) {
    case 0: spriteDrawImageQuadsWithStateDefaultTexture(sprite,0,blendMode,flip,depth,angle,brightness,alpha); break;
    case 1: spriteDrawFieldImageTilesWithState(sprite,0,blendMode,flip,depth,angle,brightness,alpha); break;
    case 3: spriteDrawImageDefaultTransform(sprite,0,blendMode,flip,worldMapModelResource->record->textureList,depth,angle,brightness,alpha); break;
    case 4:
        if (worldMapCompassResource!=0) spriteDrawImageTilesWithAngleUnits(sprite,0,blendMode,worldMapCompassResource->record->textureList,lbl_80349918,lbl_80349918,depth,angle,brightness,alpha);
        break;
    default: spriteDrawImageTilesWithAngleUnits(sprite,0,blendMode,worldMapModelResource->record->textureList,lbl_80349918,lbl_80349918,depth,angle,brightness,alpha); break;
    }
    sprite->quads->argbColor=savedColor;
    return lbl_8034998C*(f32)sprite->quadCount+depth;
}
