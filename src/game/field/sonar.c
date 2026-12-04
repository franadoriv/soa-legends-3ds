#include "game/field/sonar.h"

#pragma dont_inline on

typedef struct sonarTextureRect { s16 x,y,width,height; } sonarTextureRect;
typedef struct sonarTarget { u16 found,unk2; s32 cellX,cellY; } sonarTarget;
typedef struct sonarResourceRecord { u8 unk0[0x20]; void *textureList; } sonarResourceRecord;
typedef struct sonarResourceHandle { u32 recordCount; sonarResourceRecord *records; } sonarResourceHandle;
extern UnkTask *lbl_803475A8;
extern s32 lbl_803475D8;
extern sonarPlayerView *lbl_80347450;
extern struct { u8 unk0[0x2A]; s8 scanCharges; } lbl_80310A1C;
extern u32 lbl_80310B3C[];
extern struct { u32 unk0,unk4,buttons; } *lbl_80311A60[];
extern void *fn_801E1C7C(u32);
extern void memFree(void *);
extern void *memset(void *,s32,u32);
extern sonarResourceHandle *mldLoadFile(const char *);
extern void texLoadTexList(void *),texListRelease(void *,s32);
extern void animInitTween4(sonarTween *,s32,s32,f32,f32,f32,f32,f32,f32,f32,f32);
extern void animInitLinear(sonarTween *,s32,u16,f32,f32);
extern void animStepLinearTween(sonarTween *);
extern void panelSetPosition(sonarSprite *,f32,f32);
extern void panelSetTextureRect(sonarSprite *,f32,f32,f32,f32);
extern void panelInit(sonarSprite *,f32,f32,f32,f32,f32,f32,f32);
extern void drawPanelSprite(void *,sonarSprite *);
extern u32 sndPlaySequence(s32,s32,s32);
extern void scptStartEventByName(const char *);

const char sonarResourcePath[]="/field/sonar.mld";
__declspec(section ".rodata") const u32 gap_04_802B1CD4_rodata=0;
f32 sonarCellXThresholds[8]={-50,-150,-250,-350,-450,-550,-650,-750};
f32 sonarCellZThresholds[9]={1042,936,830,724,618,512,406,300,0};
sonarTextureRect sonarTextureRects[10]={
    {0,0,56,56},{0,56,56,56},{0,112,16,16},{0,128,17,17},{0,144,16,16},
    {16,112,16,16},{16,128,16,16},{16,144,16,16},{64,0,192,192},{64,192,120,14}
};
sonarTarget sonarTargets[3]={{0,0,4,7},{0,0,1,4},{0,0,7,3}};
u8 sonarCellAvailability[8][9]={
    {128,128,0,0,0,0,0,0,128},{128,0,0,0,0,0,0,0,128},
    {128,0,0,0,0,0,128,128,128},{0,0,0,0,0,0,128,128,128},
    {0,0,0,0,0,0,0,0,0},{0,0,128,0,0,0,0,0,0},
    {128,0,0,0,0,0,0,0,0},{128,0,0,0,0,0,0,0,0}
};
s16 sonarCellSaveFlagBits[8][9]={
    {-1,-1,0x68B,0x68A,0x689,0x688,0x687,0x686,-1},
    {-1,0x691,0x690,0x68F,-1,0x68E,0x68D,0x68C,-1},
    {-1,0x696,0x695,0x694,0x693,0x692,-1,-1,-1},
    {0x69C,0x69B,0x69A,0x699,0x698,0x697,-1,-1,-1},
    {0x6A4,0x6A3,0x6A2,0x6A1,0x6A0,0x69F,0x69E,-1,0x69D},
    {0x6AC,0x6AB,-1,0x6AA,0x6A9,0x6A8,0x6A7,0x6A6,0x6A5},
    {-1,0x6B4,0x6B3,0x6B2,0x6B1,0x6B0,0x6AF,0x6AE,0x6AD},
    {-1,0x6BB,0x6BA,-1,0x6B9,0x6B8,0x6B7,0x6B6,0x6B5}
};
u32 sonarScanGaugeColors[10]={0xFFFF0000,0xFFFF0000,0xFFFF8000,0xFFFF8000,0xFFFF8080,0xFFFF8080,0xFFFFFF80,0xFFFFFF80,0xFFFFFFFF,0xFFFFFFFF};
sonarState sonarStateData;
u32 sonarScanSoundHandle,sonarProximitySoundHandle;
s16 sonarTaskActive;
sonarResourceHandle *sonarResource;
sonarPanelSprites *sonarSprites;
sonarWork *sonarTaskWork;
UnkTask *sonarTask;
u32 gap_80346DFC;

#define W sonarTaskWork
#define D sonarSprites
#define S sonarStateData
#define TASK sonarTask
#define CREATE(mode) do { TASK=taskCreateAfterCurrent(lbl_803475A8,sonarUpdateTask); TASK->unk24=fn_801E1C7C(sizeof(*W)); memset(TASK->unk24,0,sizeof(*W)); TASK->unk19[0]=0; W=TASK->unk24; D=&W->sprites; W->initMode=mode; sonarTaskActive=1; } while (0)
#define CLOSE() do { if (W!=0 && S.active!=0) { S.savedCranePending=W->cranePending; TASK->unk19[0]=3; S.active=0; } } while (0)
#define RECT(sprite,index) panelSetTextureRect(sprite,sonarTextureRects[index].x,sonarTextureRects[index].y,sonarTextureRects[index].width,sonarTextureRects[index].height)
#define INIT_SPRITE(sprite,index,depth,px,py) panelInit(sprite,depth,sonarTextureRects[index].x,sonarTextureRects[index].y,sonarTextureRects[index].width,sonarTextureRects[index].height,px,py)
#define CELL_RECT(sprite,flags) do { if ((flags)&2) { RECT(sprite,5); } else if ((flags)&1) { RECT(sprite,6); } else if ((flags)&4) { RECT(sprite,3); } else { RECT(sprite,2); } if ((flags)&0x40) (sprite)->color=0xFFFF0000; } while (0)
#define DRAW(sprite,x,y) do { sonarSprite *drawn=sprite; panelSetPosition(drawn,x,y); drawPanelSprite(sonarResource->records->textureList,drawn); } while (0)

s32 sonarSetUiMode(s32 mode)
{
    switch (mode) {
    case 1: CREATE(0); break;
    case 2: CREATE(1); break;
    case 3: CLOSE(); break;
    case 4: animInitTween4(&W->panelPosition,10,0,W->panelPosition.value0,W->panelPosition.value1,0,0,0,-224,0,0); break;
    case 5: animInitTween4(&W->panelPosition,10,0,W->panelPosition.value0,W->panelPosition.value1,0,0,200,-224,0,0); break;
    }
    return 0;
}

/* NON_MATCHING: sonarUpdateTask - signed loop-counter registers remain exchanged after one permuter run and three local-storage trials */
void sonarUpdateTask(UnkTask *task)
{
    struct { s16 cellX,cellY; } index; s16 result;
    sonarTaskActive=0;
    switch (TASK->unk19[0]) {
    case 0: case 254: sonarInit(); sonarInitSprites(); TASK->unk19[0]=1; sonarTaskActive=1; break;
    case 1: case 2:
        sonarDispatchCraneResult();
        { result=sonarUpdate(); if (result!=2) { if (result==4) TASK->unk19[0]=3; } }
        sonarTaskActive=1; break;
    case 3:
        W->cranePending=0;
        for (index.cellX=0;index.cellX<8;index.cellX++) for (index.cellY=0;index.cellY<9;index.cellY++) if (W->cellTransitions[index.cellX][index.cellY].previousFlags!=0) {
            W->cellTransitions[index.cellX][index.cellY].previousFlags=0; W->cellTransitions[index.cellX][index.cellY].framesRemaining=0; animInitLinear(&W->cellAlpha[index.cellX][index.cellY],1,0,0.8f,0.8f);
        }
        if (sonarResource!=0) { texListRelease(sonarResource->records->textureList,1); memFree(sonarResource); sonarResource=0; }
        sonarTaskActive=1; TASK->unk19[0]=4; break;
    case 4: case 255: TASK->unk18|=0x40; break;
    }
}

extern const char sonarScanEventName[7],sonarCraneEventName[6];
/* NON_MATCHING: sonarUpdate - scan, animation and cooldown registers differ after permuter and three local-variable trials */
s16 sonarUpdate(void)
{
    u32 result; s16 gridY,gridX,animationBusy,targetIndex;
    if (lbl_803475D8==1) return 4; result=2;
    S.cursorIndex=sonarUpdateCursorFromPlayer(lbl_80347450);
    if (TASK->unk19[0]!=2) {
        u32 buttons=lbl_80311A60[0]->buttons;
        if (buttons&0x200) {
            if (S.scanCharges!=0) {
                s16 cellX,cellY;
                for (cellX=0;cellX<8;cellX++) for (cellY=0;cellY<9;cellY++) if (W->cellAlpha[cellX][cellY].flags&1) { animationBusy=1; goto busy_done; }
                if (W->scanCooldown>0) animationBusy=1; else animationBusy=0;
busy_done:
                if (animationBusy==0) {
                    sonarScanSoundHandle=sndPlaySequence(14,5,2);
                    S.scanHistory[S.scanCount]=S.cursorIndex; S.scanCount++; S.scanCharges--; lbl_80310A1C.scanCharges=S.scanCharges;
                    animInitLinear(&W->scanGaugeAlpha[S.scanCharges],15,0,1.0f,0.0f); sonarScanCursorArea(); scptStartEventByName(sonarScanEventName);
                }
            }
        } else if (buttons&0x100) {
            if (W->panelPosition.flags&1) animationBusy=1; else if (W->cranePending==1) animationBusy=1; else animationBusy=0;
            if (animationBusy==0) {
                targetIndex=sonarSearchCursorCell();
                if (targetIndex==-1) {
                    W->cranePending=1; TASK->unk19[0]=2; result=3; scptStartEventByName(sonarCraneEventName);
                    if (targetIndex==-1) W->craneResult=3; else W->craneResult=targetIndex;
                } else if (targetIndex!=-2) {
                    W->cranePending=1; TASK->unk19[0]=2; scptStartEventByName(sonarCraneEventName);
                    if (targetIndex==-1) W->craneResult=3; else W->craneResult=targetIndex;
                }
            }
        }
    }
    animStepLinearTween(&W->panelPosition); animStepLinearTween(&W->cursorPulse);
    for (gridX=0;gridX<10;gridX++) animStepLinearTween(&W->scanGaugeAlpha[gridX]);
    for (gridX=0;gridX<8;gridX++) for (gridY=0;gridY<9;gridY++) animStepLinearTween(&W->cellAlpha[gridX][gridY]);
    {
        s16 cellX,cellY;
        for (cellX=0;cellX<8;cellX++) for (cellY=0;cellY<9;cellY++) {
            if (W->cellTransitions[cellX][cellY].framesRemaining!=0) W->cellTransitions[cellX][cellY].framesRemaining--;
            else { W->cellTransitions[cellX][cellY].previousFlags=0; W->cellTransitions[cellX][cellY].framesRemaining=0; }
        }
    }
    /* [V] All three reference stores target the same float at +8. */
    S.unk8=lbl_80347450->x; S.unk8=lbl_80347450->y; S.unk8=lbl_80347450->z;
    sonarDrawPanel();
    if (W->scanCooldown>0) W->scanCooldown--;
    if (W->proximitySoundDelay>=0) {
        if (W->proximitySoundDelay==0) { W->proximitySoundDelay=-1; sonarProximitySoundHandle=sndPlaySequence(14,5,3); }
        else W->proximitySoundDelay--;
    }
    return result;
}

__declspec(section ".sdata2") const char sonarScanEventName[]="Effect";
__declspec(section ".sdata2") const char sonarCraneEventName[]="Crane";
#pragma dont_inline off
static inline s16 sonarInlineBit(s32 bit)
{
    return (lbl_80310B3C[(u32)bit/32]&(1U<<(bit&31)))!=0;
}
/* NON_MATCHING: sonarInit - persisted-flag load scheduling and boolean helper register allocation differ */
void sonarInit(void)
{
    s16 gridX,gridY; u32 flags;
    sonarResource=mldLoadFile(sonarResourcePath); texLoadTexList(sonarResource->records->textureList);
    if (W->initMode==0) {
        memset(&S,0,sizeof(S));
        for (gridX=0;gridX<8;gridX++) for (gridY=0;gridY<9;gridY++) {
            s16 bit=sonarCellSaveFlagBits[gridX][gridY];
            if (bit!=-1) { s16 searched=sonarInlineBit(bit); if (searched) S.cellFlags[gridX][gridY]|=1; }
        }
        flags=lbl_80310B3C[51]; S.scanCharges=lbl_80310A1C.scanCharges;
        if (((flags>>25)&1)==0) sonarTargets[0].found=0;
        else { sonarTargets[0].found=1; S.cellFlags[sonarTargets[0].cellX][sonarTargets[0].cellY]|=0x41; }
        if (!(flags&0x04000000)) sonarTargets[1].found=0;
        else { sonarTargets[1].found=1; S.cellFlags[sonarTargets[1].cellX][sonarTargets[1].cellY]|=0x41; }
        if (!(flags&0x08000000)) sonarTargets[2].found=0;
        else { sonarTargets[2].found=1; S.cellFlags[sonarTargets[2].cellX][sonarTargets[2].cellY]|=0x41; }
        animInitTween4(&W->panelPosition,15,0,200,-224,0,0,0,-224,0,0);
    } else if (W->initMode==1) animInitTween4(&W->panelPosition,15,0,200,-224,0,0,0,-224,0,0);
    W->initMode=2; W->unk8=0; W->cranePending=S.savedCranePending; W->craneResult=-1; W->proximitySoundDelay=-1;
    animInitLinear(&W->cursorPulse,15,0,1.0f,0.25f); W->cursorPulse.flags|=2; W->cursorPulse.flags|=4;
    memset(W->cellTransitions,0,sizeof(W->cellTransitions)); S.active=1;
}

static inline s16 sonarInlineCell(s16 cellX,s16 cellY)
{
    return sonarCellAvailability[cellX][cellY]!=0x80;
}
/* NON_MATCHING: sonarSearchCursorCell - availability boolean normalization and target-loop register allocation differ */
s16 sonarSearchCursorCell(void)
{
    s16 targetIndex,result=-1,bit;
    s16 cellX=S.cursorX,cellY=S.cursorY;
    for (targetIndex=0;targetIndex<3;targetIndex++) {
        sonarTarget *target=&sonarTargets[targetIndex];
        if (cellX==target->cellX && cellY==target->cellY && target->found==0) {
            target->found=1; result=targetIndex;
            switch (targetIndex) { case 0: lbl_80310B3C[51]|=0x02000000; break; case 1: lbl_80310B3C[51]|=0x04000000; break; case 2: lbl_80310B3C[51]|=0x08000000; break; }
        }
    }
    cellX=S.cursorX; cellY=S.cursorY;
    if (sonarInlineCell(cellX,cellY)==0) result=-2;
    else if (S.cellFlags[cellX][cellY]==0) sonarAnimateCellFlags(cellX,cellY,1,1);
    else if (!(S.cellFlags[cellX][cellY]&1)) sonarAnimateCellFlags(cellX,cellY,2,1);
    bit=sonarCellSaveFlagBits[S.cursorX][S.cursorY];
    if (bit!=-1 && bit>=0x686 && bit<=0x6BB) lbl_80310B3C[(u32)bit/32]|=1U<<(bit&31);
    return result;
}

#pragma dont_inline on
/* NON_MATCHING: sonarScanCursorArea - neighborhood coordinate arithmetic and loop-register scheduling differ */
void sonarScanCursorArea(void)
{
    s16 offsetX,offsetY,targetIndex,cellX,cellY,targetNearby=0; s32 coordinate;
    for (offsetX=0;offsetX<3;offsetX++) {
        coordinate=S.cursorX+offsetX; cellX=coordinate-1;
        if (cellX>=0 && cellX<8) for (offsetY=0;offsetY<3;offsetY++) {
            coordinate=S.cursorY+offsetY; cellY=coordinate-1;
            for (targetIndex=0;targetIndex<3;targetIndex++) if (cellX==sonarTargets[targetIndex].cellX && cellY==sonarTargets[targetIndex].cellY && sonarTargets[targetIndex].found==0) { W->proximitySoundDelay=91; targetNearby=1; }
        }
    }
    for (offsetX=0;offsetX<3;offsetX++) {
        coordinate=S.cursorX+offsetX; cellX=coordinate-1;
        if (cellX>=0 && cellX<8) for (offsetY=0;offsetY<3;offsetY++) {
            coordinate=S.cursorY+offsetY; cellY=coordinate-1;
            if (cellY>=0 && cellY<9) {
                if (S.cellFlags[cellX][cellY]&3) sonarAnimateCellFlags(cellX,cellY,2,91);
                else if (S.cellFlags[cellX][cellY]&4) sonarAnimateCellFlags(cellX,cellY,4,91);
                else if (targetNearby==1) sonarAnimateCellFlags(cellX,cellY,8,91);
                else sonarAnimateCellFlags(cellX,cellY,4,91);
            }
        }
    }
    W->scanCooldown=91;
}

s16 sonarUpdateCursorFromPlayer(sonarPlayerView *player)
{
    s16 cellX,cellY,thresholdIndex; cellY=0; cellX=0;
    for (thresholdIndex=0;thresholdIndex<7;thresholdIndex++) { if (player->x>sonarCellXThresholds[thresholdIndex]) break; cellX++; }
    for (thresholdIndex=0;thresholdIndex<8;thresholdIndex++) { if (player->z>sonarCellZThresholds[thresholdIndex]) break; cellY++; }
    S.cursorX=cellX; S.cursorY=cellY;
    return cellX+cellY*8;
}

#pragma dont_inline off
static inline s16 sonarInlineSpriteCell(sonarSprite *sprite,s8 flags)
{
    if (flags!=0) { CELL_RECT(sprite,flags); return 1; }
    return 0;
}
/* NON_MATCHING: sonarDrawPanel - drawing-coordinate and loop registers differ after permuter and three local-coordinate trials */
void sonarDrawPanel(void)
{
    s32 x,y;
    sonarSprite *sprite;
    s16 gridX,gridY;
    sonarResourceRecord *resource;
    DRAW(&D->background,448.0f+W->panelPosition.value0,256.0f+W->panelPosition.value1);
    if (S.scanCharges==0) D->scanGaugeBackground.color=0xFFFF0000;
    DRAW(&D->scanGaugeBackground,485.0f+W->panelPosition.value0,434.0f+W->panelPosition.value1);
    for (gridX=0;gridX<10;gridX++) {
        D->scanGaugeSegments[gridX].alpha=W->scanGaugeAlpha[gridX].value0;
        DRAW(&D->scanGaugeSegments[gridX],(f32)(523+gridX*8)+W->panelPosition.value0,437.0f+W->panelPosition.value1);
    }
    for (gridX=0;gridX<10;gridX++) {
        if (gridX<S.scanCount) { D->scanMarkers[gridX].active=1; D->scanMarkers[gridX].x=(s32)S.scanHistory[gridX]%8*18+456; D->scanMarkers[gridX].y=(s32)((u32)S.scanHistory[gridX]>>3)*18+250; }
        sprite=&D->scanMarkers[gridX]; sprite->x+=W->panelPosition.value0; sprite->y+=W->panelPosition.value1;
        drawPanelSprite(sonarResource->records->textureList,sprite);
    }
    for (gridX=0;gridX<8;gridX++) for (gridY=0;gridY<9;gridY++) if (sonarCellAvailability[gridX][gridY]!=0x80) {
        s8 flags=S.cellFlags[gridX][gridY]; s32 visible;
        sprite=&D->cells[gridX][gridY];
        if (flags!=0) { CELL_RECT(sprite,flags); visible=1; } else visible=0;
        if (visible==1) {
            D->cells[gridX][gridY].alpha=W->cellAlpha[gridX][gridY].value0;
            {
                sonarSprite *drawn=&D->cells[gridX][gridY];
                x=476+gridX*18;
                panelSetPosition(drawn,(f32)x+W->panelPosition.value0,(f32)(270+gridY*18)+W->panelPosition.value1);
                drawPanelSprite(sonarResource->records->textureList,drawn);
            }
        }
        if (W->cellTransitions[gridX][gridY].previousFlags!=0) { DRAW(&W->previousCellSprites[gridX][gridY],(f32)(476+gridX*18)+W->panelPosition.value0,(f32)(270+gridY*18)+W->panelPosition.value1); }
    }
    D->headingCursor.rotation=65535-(lbl_80347450->heading%65535);
    {
        sonarSprite *drawn=&D->headingCursor;
        y=S.cursorY*18+270;
        panelSetPosition(drawn,(f32)(S.cursorX*18+476)+W->panelPosition.value0,(f32)y+W->panelPosition.value1);
        drawPanelSprite(sonarResource->records->textureList,drawn);
    }
    D->scanCursor.alpha=W->cursorPulse.value0;
    {
        sonarSprite *drawn=&D->scanCursor;
        panelSetPosition(drawn,(f32)(S.cursorX*18+456)+W->panelPosition.value0,(f32)(S.cursorY*18+250)+W->panelPosition.value1);
        resource=sonarResource->records;
        drawPanelSprite(resource->textureList,drawn);
    }
}

#pragma dont_inline on
/* NON_MATCHING: sonarInitSprites - rectangle-field and reverse-token registers differ after permuter and update-order trials */
void sonarInitSprites(void)
{
    f32 depth=-8.0f;
    s16 markerIndex,gridX,gridY; s32 x;
    INIT_SPRITE(&D->background,8,depth,448,256); D->background.alpha=0.8f;
    for (gridX=0;gridX<8;gridX++) for (gridY=0;gridY<9;gridY++) { depth+=0.02f; INIT_SPRITE(&W->previousCellSprites[gridX][gridY],3,depth,476,270); W->previousCellSprites[gridX][gridY].alpha=0.0f; }
    for (gridX=0;gridX<8;gridX++) for (gridY=0;gridY<9;gridY++) { depth+=0.02f; INIT_SPRITE(&D->cells[gridX][gridY],3,depth,476,270); animInitLinear(&W->cellAlpha[gridX][gridY],1,0,0.8f,0.8f); }
    for (gridX=0;gridX<10;gridX++) { depth+=0.02f; INIT_SPRITE(&D->scanMarkers[gridX],1,depth,474,268); D->scanMarkers[gridX].active=0; D->scanMarkers[gridX].alpha=0.8f; }
    depth+=0.02f; INIT_SPRITE(&D->scanCursor,0,depth,474,268); D->scanCursor.alpha=0.8f;
    depth+=0.02f; INIT_SPRITE(&D->scanGaugeBackground,9,depth,485,434);
    for (gridX=0,markerIndex=9,x=595;markerIndex>=0;x-=8,markerIndex--,gridX++) {
        depth+=0.02f; INIT_SPRITE(&D->scanGaugeSegments[gridX],7,depth,(f32)x,437);
        D->scanMarkers[markerIndex].active=0; D->scanMarkers[markerIndex].alpha=0.8f; D->scanGaugeSegments[gridX].color=sonarScanGaugeColors[gridX];
        if (gridX<S.scanCharges) animInitLinear(&W->scanGaugeAlpha[gridX],1,0,1.0f,1.0f); else animInitLinear(&W->scanGaugeAlpha[gridX],1,0,0.0f,0.0f);
    }
    INIT_SPRITE(&D->headingCursor,4,-3.0f,476,270); D->headingCursor.alpha=0.8f;
}

__declspec(section ".sdata2") const char sonarShipResultEventName[]="Fship";
__declspec(section ".sdata2") const char sonarItem1ResultEventName[]="Item1";
__declspec(section ".sdata2") const char sonarItem2ResultEventName[]="Item2";
__declspec(section ".sdata2") const char sonarMissResultEventName[]="Hazure";
__declspec(section ".sdata2") const u32 gap_09_803498A4_sdata2=0;
void sonarDispatchCraneResult(void)
{
    if (W->cranePending!=0 && !(lbl_80310B3C[51]&0x80000000)) {
        switch (W->craneResult) {
        case 0: scptStartEventByName(sonarShipResultEventName); CLOSE(); W->craneResult=-1; S.cellFlags[S.cursorX][S.cursorY]|=0x40; break;
        case 1: scptStartEventByName(sonarItem1ResultEventName); W->craneResult=-1; S.cellFlags[S.cursorX][S.cursorY]|=0x40; break;
        case 2: scptStartEventByName(sonarItem2ResultEventName); W->craneResult=-1; S.cellFlags[S.cursorX][S.cursorY]|=0x40; break;
        case 3: scptStartEventByName(sonarMissResultEventName); CLOSE(); W->craneResult=-1; break;
        default: W->cranePending=0; TASK->unk19[0]=1; break;
        }
    }
}

/* NON_MATCHING: sonarAnimateCellFlags - column index, saved flags and sprite pointer registers differ after permuter and local-index trials */
void sonarAnimateCellFlags(s16 cellX,s16 cellY,u8 flags,s32 duration)
{
    s32 gridX,gridY; s8 previous; sonarSprite *sprite;
    if ((flags&4) && (S.cellFlags[cellX][cellY]&4)) return;
    if ((flags&8) && (S.cellFlags[cellX][cellY]&8)) return;
    if ((flags&2) && (S.cellFlags[cellX][cellY]&2)) return;
    gridX=cellX; gridY=cellY;
    W->cellTransitions[gridX][gridY].previousFlags=S.cellFlags[gridX][gridY]; W->cellTransitions[gridX][gridY].framesRemaining=duration+16;
    sprite=&W->previousCellSprites[gridX][gridY]; previous=W->cellTransitions[gridX][gridY].previousFlags;
    if (previous!=0) { CELL_RECT(sprite,previous); }
    W->previousCellSprites[gridX][gridY].alpha=0.8f; S.cellFlags[gridX][gridY]|=flags;
    animInitLinear(&W->cellAlpha[gridX][gridY],16,(u16)duration,0.0f,0.8f);
}
