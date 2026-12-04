#include "game/ship_battle/sb_spirit_gauge.h"

/* UNIT_STATUS: Matching */

#pragma dont_inline on

typedef struct sbSpiritGaugeDrawRequest {
    sbSpiritGaugeImageView *image;
    f32 depth,angle;
    s32 drawFlags,blendMode;
    f32 brightness,alpha;
} sbSpiritGaugeDrawRequest;
typedef struct sbSpiritGaugeVector { f32 x,y,z; } sbSpiritGaugeVector;
typedef struct sbSpiritGaugeMatrix { f32 v[4][4]; } sbSpiritGaugeMatrix;
extern UnkTask *lbl_803475A8;
extern void *lbl_80346F04;
extern void *fn_801E1C7C(u32);
extern sbSpiritGaugeImageView *spriteImageArchiveGetImage(void *,s32);
extern s32 sbCommandRingGetShipVariant(void);
extern void sbHudDrawCommandImage(sbSpiritGaugeDrawRequest *);
extern void njUnitMatrix(sbSpiritGaugeMatrix *);
extern void njRotate(sbSpiritGaugeMatrix *,sbSpiritGaugeVector *,s32);
extern void njCalcPoint(sbSpiritGaugeMatrix *,sbSpiritGaugeVector *,sbSpiritGaugeVector *);
extern f32 textGetPriority(void);
extern void textSetPriority(f32),textSetSpacingScale(f32,f32),textQueueString(s32,s32,const char *);
extern void textPrintf(s32,s32,const char *,...);
struct { sbSpiritGaugeTask *task; u32 unk4; } sbSpiritGaugeTaskState;

#define TASK sbSpiritGaugeTaskState.task
#define W (TASK->work)
#define MODELS (TASK->images)
#define SPRITE(id) spriteImageArchiveGetImage(lbl_80346F04,id)

s32 sbSpiritGaugeIsAnimating(void) { return W->valueAnimating; }
void sbSpiritGaugeStartValueAnimation(void) { W->valueAnimating=1; W->valueAnimationPhase=0; }
void sbSpiritGaugeSetTarget(s32 targetSpirit) { if (targetSpirit>99) targetSpirit=99; W->targetSpirit=targetSpirit; }
void sbSpiritGaugeSetCurrent(s32 currentSpirit) { if (currentSpirit>99) currentSpirit=99; W->currentSpirit=currentSpirit; }
void sbSpiritGaugeSetMaximum(s32 maximumSpirit) { if (maximumSpirit>99) maximumSpirit=99; W->maximumSpirit=maximumSpirit; }
void sbSpiritGaugeSetCommandKind(u32 commandKind) { W->commandKind=commandKind; }
void sbSpiritGaugeSetIconAnimationMode(s8 mode) { if (TASK!=0) W->iconAnimationMode=mode; }
void sbSpiritGaugeSetHidden(s8 hidden) { if (TASK!=0) W->hidden=hidden; }
void sbSpiritGaugeRequestDestroy(void) { TASK->stateBytes[0]=2; }
void sbSpiritGaugeCreateTask(void)
{
    TASK=(sbSpiritGaugeTask *)taskCreateAfterCurrent(lbl_803475A8,sbSpiritGaugeTaskUpdate);
    W=fn_801E1C7C(sizeof(*W)); sbSpiritGaugeReset(); if (TASK!=0) W->hidden=1;
}
void sbSpiritGaugeReset(void)
{
    W->hidden=0; W->iconAnimationMode=1; W->iconRotationDegrees=0; W->iconAngle=0; W->iconAnimationFrame=0; W->commandKind=3; W->valueAnimating=0; W->valueAnimationPhase=0;
    W->valueStep=0; W->valueAnimationFrame=0; W->maximumSpirit=0; W->currentSpirit=0; W->targetSpirit=0; W->fillColor=0; W->fillWidth=0;
    W->overlayColor=0; W->overlayWidth=0; W->numberAlpha=1; W->alphaDirection=-1;
}
void sbSpiritGaugeTaskUpdate(UnkTask *task)
{
    switch (task->unk19[0]) {
    case 0: case 254:
        MODELS=fn_801E1C7C(sizeof(*MODELS));
        MODELS->images[0]=SPRITE(8); MODELS->images[1]=SPRITE(0); MODELS->images[2]=SPRITE(1);
        MODELS->images[3]=SPRITE(2); MODELS->images[4]=SPRITE(3); MODELS->images[5]=SPRITE(4);
        MODELS->images[6]=SPRITE(5); MODELS->images[7]=SPRITE(6); MODELS->images[8]=SPRITE(7);
        task->unk19[0]=1; break;
    case 1: if (sbSpiritGaugeUpdate()==0) task->unk19[0]=2; break;
    case 2: task->unk19[0]=255; break;
    case 255: task->unk18|=0x40; break;
    }
}
s32 sbSpiritGaugeUpdate(void)
{
    switch (W->iconAnimationMode) {
    case 0: W->iconAnimationFrame=0; break;
    case 1: MODELS->images[0]->x=84; MODELS->images[0]->y=37; W->iconRotationDegrees=0; W->iconAngle=0; if (TASK!=0) W->iconAnimationMode=0; W->iconAnimationFrame=0; break;
    case 2: W->iconAnimationFrame++; sbSpiritGaugeRotateCommandIconStep(-1); if (W->iconAnimationFrame>=3) { if (TASK!=0) W->iconAnimationMode=0; W->iconAnimationFrame=0; } break;
    }
    sbSpiritGaugeUpdateFillWidths(); if (W->hidden==0) sbSpiritGaugeDraw(); return 1;
}
void sbSpiritGaugeRotateCommandIconStep(s8 direction)
{
    sbSpiritGaugeMatrix matrix;
    sbSpiritGaugeVector input,output,axis;
    f32 step;
    sbSpiritGaugeImageView *sprite;
    step=(-43.5f*direction)/3.0f; W->iconRotationDegrees+=step;
    axis.x=0; axis.y=0; axis.z=1;
    sprite=MODELS->images[0]; input.x=(19.0f+sprite->x)-51.0f; input.y=(19.0f+sprite->y)-57.0f; input.z=0;
    njUnitMatrix(&matrix); njRotate(&matrix,&axis,(s32)(182.04445f*step)); njCalcPoint(&matrix,&input,&output);
    sprite->x=51.0f+(output.x-19.0f); sprite->y=57.0f+(output.y-19.0f);
    W->iconAngle=(s32)(182.04445f*(-40.466667f+W->iconRotationDegrees));
}

extern const char sbSpiritGaugeValueSeparator[2],sbSpiritGaugeMaximumFormat[4];
void sbSpiritGaugeDraw(void)
{
    sbSpiritGaugeDrawRequest request;
    sbSpiritGaugeNumber number;
    s32 imageIndex;
    f32 savedX,savedY,spiritRatio,numberDepth,savedTextPriority,displayedSpirit;
    u8 alpha,red,green,blue;
    for (imageIndex=0;imageIndex<9;imageIndex++) {
        if (imageIndex==0) {
            switch (W->commandKind) {
            case 0: request.image=SPRITE(16); break; case 1: request.image=SPRITE(14); break;
            case 2: request.image=SPRITE(12); break; case 3: request.image=SPRITE(11); break;
            case 4: request.image=SPRITE(15); break; case 5: request.image=SPRITE(13); break;
            case 6: if (sbCommandRingGetShipVariant()==0) request.image=SPRITE(140); else request.image=SPRITE(141); break;
            case 7: request.image=SPRITE(17); break; default: request.image=SPRITE(141); break;
            }
            savedX=request.image->x; savedY=request.image->y;
            request.image->x=MODELS->images[imageIndex]->x; request.image->y=MODELS->images[imageIndex]->y;
            request.depth=-1.3f+0.0001f*imageIndex; request.angle=W->iconAngle; request.drawFlags=0; request.blendMode=0; request.brightness=1; request.alpha=1;
        } else if (imageIndex==4) {
            request.image=MODELS->images[imageIndex]; savedX=request.image->x; savedY=request.image->y;
            request.depth=-1.3f+0.0001f*imageIndex; request.angle=0; request.drawFlags=0; request.blendMode=1; request.brightness=1; request.alpha=1;
            request.image->quads->x1=request.image->quads->x0+W->fillWidth; request.image->quads->color=W->fillColor;
        } else if (imageIndex==5) {
            sbSpiritGaugeImageView *fillImage;
            request.image=MODELS->images[imageIndex]; fillImage=MODELS->images[4]; savedX=request.image->x; savedY=request.image->y;
            request.image->x=fillImage->x+fillImage->quads->x1;
            request.depth=-1.3f+0.0001f*imageIndex; request.angle=0; request.drawFlags=0; request.blendMode=1; request.brightness=1; request.alpha=1;
            request.image->quads->x1=request.image->quads->x0+W->overlayWidth; request.image->quads->color=W->overlayColor;
        } else {
            request.image=MODELS->images[imageIndex]; savedX=request.image->x; savedY=request.image->y;
            request.depth=-1.3f+0.0001f*imageIndex; request.angle=1; request.drawFlags=0; request.blendMode=0; request.brightness=1; request.alpha=1;
        }
        sbHudDrawCommandImage(&request); request.image->x=savedX; request.image->y=savedY;
    }
    if (W->valueAnimating==1) { displayedSpirit=W->currentSpirit; W->numberAlpha=1; }
    else {
        displayedSpirit=W->targetSpirit;
        if (W->currentSpirit!=displayedSpirit) { W->numberAlpha+=(f32)W->alphaDirection/15.0f; if (W->numberAlpha<=0.0f || 1.0f<W->numberAlpha) W->alphaDirection*=-1; }
        else { W->numberAlpha=1; W->alphaDirection=-1; }
    }
    spiritRatio=displayedSpirit/W->maximumSpirit;
    if (spiritRatio>0.5f) { alpha=250; red=32+(s32)(376.0f*(1.0f-spiritRatio)); green=250-(s32)(100.0f*(1.0f-spiritRatio)); blue=32; }
    else { alpha=250; red=220+(s32)(30.0f*(1.0f-2.0f*spiritRatio)); green=200-(s32)(168.0f*(1.0f-2.0f*spiritRatio)); blue=32; }
    number.x=35; number.y=40; number.value=(s32)displayedSpirit; numberDepth=-1.3f+0.0001f*imageIndex; number.depth=numberDepth; number.alpha=W->numberAlpha;
    number.color=((u32)alpha<<24)+((u32)red<<16)+((u32)green<<8)+blue; sbSpiritGaugeDrawNumber(&number);
    savedTextPriority=textGetPriority(); textSetPriority(numberDepth); textSetSpacingScale(1.0f,1.0f); textQueueString(69,40,sbSpiritGaugeValueSeparator);
    textPrintf(81,40,sbSpiritGaugeMaximumFormat,(s32)W->maximumSpirit); textSetPriority(savedTextPriority);
}
__declspec(section ".sdata2") const char sbSpiritGaugeValueSeparator[]="/";
__declspec(section ".sdata2") const char sbSpiritGaugeMaximumFormat[]="%2d";

#define DRAW_DIGIT(value,offset) do { \
    request.image=sbSpiritGaugeGetDigitImage(value); request.image->x=number->x+offset; request.image->y=number->y; \
    request.image->quads->color=number->color; request.depth=number->depth; request.angle=0; request.drawFlags=0; request.blendMode=0; request.brightness=1; request.alpha=number->alpha; \
    sbHudDrawCommandImage(&request); \
} while (0)
void sbSpiritGaugeDrawNumber(sbSpiritGaugeNumber *number)
{
    sbSpiritGaugeDrawRequest request;
    s8 tens=number->value/10;
    if (tens>0) { DRAW_DIGIT(tens,0); }
    DRAW_DIGIT((s8)(number->value%10),16);
}
sbSpiritGaugeImageView *sbSpiritGaugeGetDigitImage(s8 digit)
{
    switch (digit) {
    case 0: return SPRITE(33); case 1: return SPRITE(34); case 2: return SPRITE(35); case 3: return SPRITE(36);
    case 4: return SPRITE(37); case 5: return SPRITE(38); case 6: return SPRITE(39); case 7: return SPRITE(40);
    case 8: return SPRITE(41); case 9: return SPRITE(42); default: return SPRITE(33);
    }
}

#pragma dont_inline on
const f32 sbSpiritGaugeWidthConstants[2]={500.0f,0.0f};
void sbSpiritGaugeUpdateFillWidths(void)
{
    f32 maximum=W->maximumSpirit,target=W->targetSpirit,current=W->currentSpirit,step=W->valueStep,fill,overlay;
    s32 counter=W->valueAnimationFrame;
    if (current>maximum) current=maximum; if (current<0) current=0;
    if (target>maximum) target=maximum; if (target<0) target=0;
    fill=W->fillWidth; overlay=W->overlayWidth;
    if (W->valueAnimating==1) {
        switch (W->valueAnimationPhase) {
        case 0: step=(target-current)/30.0f; W->valueStep=step; fill=sbSpiritGaugeWidthConstants[0]*(current/maximum); overlay=0; W->valueAnimationPhase=1; break;
        case 1:
            counter++;
            if ((f32)counter>30.0f) { W->valueAnimationPhase=2; current=target; counter=0; step=0; }
            current+=step; fill=sbSpiritGaugeWidthConstants[0]*(current/maximum); overlay=0; break;
        case 2: W->valueAnimating=0; break;
        }
        if (step>=0) { if (target<current) current=target; }
        else if (target>current) current=target;
    } else { fill=sbSpiritGaugeWidthConstants[0]*(target/maximum); overlay=sbSpiritGaugeWidthConstants[0]*((current-target)/maximum); }
    W->maximumSpirit=maximum; W->targetSpirit=target; W->currentSpirit=current; W->valueAnimationFrame=counter;
    if (fill-(s16)fill>=0.5f) W->fillWidth=1.0f+(s16)fill; else W->fillWidth=(s16)fill;
    if (overlay-(s16)overlay>0.5f) W->overlayWidth=1.0f+(s16)overlay; else W->overlayWidth=(s16)overlay;
    W->fillColor=0xFF20E820; W->overlayColor=0xFFE82020;
}
