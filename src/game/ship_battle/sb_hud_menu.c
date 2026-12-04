#include "game/ship_battle/sb_hud_menu.h"
#include "game/memory.h"

/* [V] The two switches generate the owned 0x60-byte .data contribution.
 * sbHudMenuIconTransitionImages is the 0x20-byte BSS pointer bank; literals own .sdata2.
 * [V] The reference converts X to s16 once, then increments a full s32;
 * Y is narrowed at each sprite write. Transition states 13-16 hide the
 * second group, and state 10 falls through to state 11. */
extern sbHudMenuTaskView *lbl_80346F40;
extern UnkTask *lbl_803475A8;
extern void *lbl_80346F04,*lbl_80346F08;
extern struct { u8 unk0[0x2D4]; u8 partyCount; u8 unk2D5[0x4B]; } lbl_8030B4D4;
extern sbHudMenuSpriteView *spriteImageArchiveGetImage(void *,s32);
extern void sbHudDrawCommandImage(sbHudMenuDrawParams *);

sbHudMenuSpriteView *sbHudMenuIconTransitionImages[2][4];

#define TASK lbl_80346F40
#define W (TASK->work)
#define MODELS (TASK->images->images)
#define COPY_ICONS() do { \
    W->displayedIcons[0]=W->pendingIcons[0]; W->displayedIcons[1]=W->pendingIcons[1]; \
    W->displayedIcons[2]=W->pendingIcons[2]; W->displayedIcons[3]=W->pendingIcons[3]; \
    W->displayedIcons[4]=W->pendingIcons[4]; W->displayedIcons[5]=W->pendingIcons[5]; \
    W->displayedIcons[6]=W->pendingIcons[6]; W->displayedIcons[7]=W->pendingIcons[7]; \
} while (0)

void sbHudMenuSetSelectedColumn(s8 column) { W->selectedColumn=column; }
s32 sbHudMenuIsAnimationActive(void) { return W->animationState!=0; }
void sbHudMenuSetAnimationState(s8 state) { if (TASK!=0) W->animationState=state; }
void sbHudMenuSetHidden(s8 hidden) { if (TASK!=0) W->hidden=hidden; }
void sbHudMenuRequestDestroy(void) { TASK->state[0]=2; }

void sbHudMenuCreateTask(void)
{
    TASK=(sbHudMenuTaskView *)taskCreateAfterCurrent(lbl_803475A8,sbHudMenuTask);
    W=fn_801E1C7C(sizeof(*W));
    sbHudMenuSetHidden(1);
}

void sbHudMenuTask(UnkTask *task)
{
    switch (task->unk19[0]) {
    case 0:
    case 0xFE:
        TASK->images=fn_801E1C7C(sizeof(*TASK->images));
        MODELS[0]=spriteImageArchiveGetImage(lbl_80346F04,0x64);
        MODELS[2]=spriteImageArchiveGetImage(lbl_80346F04,0x66);
        MODELS[5]=spriteImageArchiveGetImage(lbl_80346F04,0x67);
        MODELS[3]=spriteImageArchiveGetImage(lbl_80346F04,0x65);
        MODELS[4]=spriteImageArchiveGetImage(lbl_80346F04,0x68);
        MODELS[1]=spriteImageArchiveGetImage(lbl_80346F04,0x83);
        MODELS[6]=spriteImageArchiveGetImage(lbl_80346F04,0x84);
        sbHudMenuInit();
        sbHudMenuIconTransitionImages[0][0]=spriteImageArchiveGetImage(lbl_80346F04,0x84);
        sbHudMenuIconTransitionImages[0][1]=spriteImageArchiveGetImage(lbl_80346F04,0x85);
        sbHudMenuIconTransitionImages[0][2]=spriteImageArchiveGetImage(lbl_80346F04,0x86);
        sbHudMenuIconTransitionImages[0][3]=spriteImageArchiveGetImage(lbl_80346F04,0x87);
        sbHudMenuIconTransitionImages[1][0]=spriteImageArchiveGetImage(lbl_80346F08,0x84);
        sbHudMenuIconTransitionImages[1][1]=spriteImageArchiveGetImage(lbl_80346F08,0x85);
        sbHudMenuIconTransitionImages[1][2]=spriteImageArchiveGetImage(lbl_80346F08,0x86);
        sbHudMenuIconTransitionImages[1][3]=spriteImageArchiveGetImage(lbl_80346F08,0x87);
        task->unk19[0]=1;
        break;
    case 1:
        if (sbHudMenuUpdate()==0) task->unk19[0]=2;
        break;
    case 2: task->unk19[0]=0xFF; break;
    case 0xFF: task->unk18|=0x40; break;
    }
}

/* NON_MATCHING: sbHudMenuUpdate - A three-minute permuter run and three compiled probes leave six state-12 loop index/stride register differences; every state, fall-through, signed operation, mask update and pointer-bank access follows the reference. */
s32 sbHudMenuUpdate(void)
{
    s32 partyCount=W->partyCount;
    s32 partyImageBank=partyCount-3;
    sbHudMenuTaskView *task;
    s32 slotIndex;
    task=TASK;
    switch (W->animationState) {
    case 0: task->work->animationFrame=0; break;
    case 10:
        W->scrollStepX=(W->partyCount*25)/12.0f;
        W->alphaStep=0.16666667f;
        W->brightnessStep=0.0f;
        sbHudMenuSetAnimationState(11);
        /* [V] The first transition also executes state 11 in the same call. */
    case 11:
        W->animationFrame++;
        W->slotX-=W->scrollStepX;
        if (W->animationFrame%3==0) W->visibleSlotMask&=~(1<<(W->animationFrame/3-1));
        if (W->animationFrame>=12) {
            sbHudMenuSetAnimationState(12);
            W->visibleSlotMask=-1;
            W->slotX=250.0f;
            W->slotY=77.0f;
            for (slotIndex=0;slotIndex<W->partyCount;slotIndex++) {
                W->slotBrightness[slotIndex]=1.0f;
                W->slotAlpha[slotIndex]=1.0f;
            }
            for (slotIndex=W->partyCount;slotIndex<8;slotIndex++) {
                W->slotBrightness[slotIndex]=1.0f;
                W->slotAlpha[slotIndex]=0.0f;
            }
            sbHudMenuUpdateSlotColors();
            COPY_ICONS();
            W->animationFrame=0;
        }
        break;
    case 12:
        W->animationFrame++;
        for (slotIndex=0;slotIndex<W->partyCount;slotIndex++) W->slotBrightness[slotIndex]+=W->brightnessStep;
        for (slotIndex=W->partyCount;slotIndex<W->partyCount*2;slotIndex++) W->slotAlpha[slotIndex]+=W->alphaStep;
        if (W->animationFrame>=6) {
            sbHudMenuSetAnimationState(0);
            W->animationFrame=0;
        }
        break;
    case 13:
        MODELS[6]=sbHudMenuIconTransitionImages[partyImageBank][1];
        sbHudMenuSetAnimationState(14);
        break;
    case 14:
        MODELS[6]=sbHudMenuIconTransitionImages[partyImageBank][2];
        sbHudMenuSetAnimationState(15);
        break;
    case 15:
        MODELS[6]=sbHudMenuIconTransitionImages[partyImageBank][3];
        sbHudMenuSetAnimationState(16);
        break;
    case 16:
        MODELS[6]=sbHudMenuIconTransitionImages[partyImageBank][0];
        sbHudMenuSetAnimationState(0);
        sbHudMenuUpdateSlotColors();
        COPY_ICONS();
        break;
    }
    if (W->hidden==0) sbHudMenuDraw();
    return 1;
}

void sbHudMenuUpdateNextSlotColors(void)
{
    s32 partyCount=W->partyCount;
    s32 slotIndex;
    for (slotIndex=partyCount;slotIndex<8;slotIndex++) {
        switch (W->slotColorTypes[slotIndex-partyCount]) {
        case 0: W->slotColors[slotIndex]=0xFF40DC40; break;
        case 4: W->slotColors[slotIndex]=0xFF40DCDC; break;
        case 1: W->slotColors[slotIndex]=0xFFDCDC40; break;
        case 5: W->slotColors[slotIndex]=0xFFDC7040; break;
        case 2: W->slotColors[slotIndex]=0xFFDC4040; break;
        case 3: W->slotColors[slotIndex]=0; break;
        default: W->slotColors[slotIndex]=0xFF40DC40; break;
        }
    }
}

void sbHudMenuUpdateSlotColors(void)
{
    s32 slotIndex;
    for (slotIndex=0;slotIndex<8;slotIndex++) {
        switch (W->slotColorTypes[slotIndex]) {
        case 0: W->slotColors[slotIndex]=0xFF40DC40; break;
        case 4: W->slotColors[slotIndex]=0xFF40DCDC; break;
        case 1: W->slotColors[slotIndex]=0xFFDCDC40; break;
        case 5: W->slotColors[slotIndex]=0xFFDC7040; break;
        case 2: W->slotColors[slotIndex]=0xFFDC4040; break;
        case 3: W->slotColors[slotIndex]=0; break;
        default: W->slotColors[slotIndex]=0xFF40DC40; break;
        }
    }
}

#define INIT_DRAW(index) do { \
    draw.image=MODELS[index]; draw.depth=-1.2f+0.001f*(index); \
    draw.angle=1.0f; draw.drawFlags=0; draw.blendMode=0; draw.brightness=1.0f; draw.alpha=1.0f; \
} while (0)
static inline s32 transition_active(s8 state)
{
    s32 active;
    if (state==13 || (u8)(state-14)<=1 || state==16) active=1;
    else active=0;
    return active;
}
#define TRANSITION_ACTIVE() transition_active(W->animationState)

void sbHudMenuDraw(void)
{
    sbHudMenuDrawParams draw;
    s32 imageIndex;
    for (imageIndex=0;imageIndex<7;imageIndex++) {
        switch (imageIndex) {
        case 2: sbHudMenuDrawSlots(); break;
        case 5:
            if (W->selectedColumn!=-1) {
                draw.image=MODELS[imageIndex];
                draw.image->x=W->selectedColumn*25+251;
                draw.depth=-1.2f+0.001f*imageIndex;
                draw.angle=1.0f; draw.drawFlags=0; draw.blendMode=1; draw.brightness=1.0f; draw.alpha=1.0f;
                sbHudDrawCommandImage(&draw);
            }
            break;
        case 1:
            if (TRANSITION_ACTIVE()==0) {
                INIT_DRAW(imageIndex);
                sbHudDrawCommandImage(&draw);
            }
            break;
        case 3: break;
        case 6: INIT_DRAW(imageIndex); break;
        case 0:
        case 4:
        default: INIT_DRAW(imageIndex); break;
        }
        if ((u32)(imageIndex-1)>2 && imageIndex!=5) sbHudDrawCommandImage(&draw);
    }
}

/* NON_MATCHING: sbHudMenuDrawSlots - Five probes of coordinate conversion, declaration order, flag predicates and staged scale/color loads retain different loop/coordinate registers and one move; the initial 16-bit X conversion and subsequent 32-bit increments are preserved. */
void sbHudMenuDrawSlots(void)
{
    sbHudMenuDrawParams draw;
    f32 alpha,brightness;
    u32 color;
    s32 slotIndex;
    s32 y=W->slotY;
    s32 x=(s16)(s32)W->slotX;
    for (slotIndex=0;slotIndex<W->partyCount*2;slotIndex++,x+=25) {
        if (slotIndex>=W->partyCount && TRANSITION_ACTIVE()==1) continue;
        if (W->visibleSlotMask&(1<<slotIndex)) {
            draw.image=MODELS[2];
            draw.image->x=x;
            draw.image->y=(s16)y;
            brightness=W->slotBrightness[slotIndex]; alpha=W->slotAlpha[slotIndex]; color=W->slotColors[slotIndex];
            draw.image->quads->color=color;
            draw.depth=-1.1980001f; draw.angle=1.0f;
            draw.drawFlags=0; draw.blendMode=0; draw.brightness=brightness; draw.alpha=alpha;
            sbHudDrawCommandImage(&draw);
            if (W->displayedIcons[slotIndex]!=0) {
                switch (W->displayedIcons[slotIndex]) {
                case 1: draw.image=spriteImageArchiveGetImage(lbl_80346F04,0x7C); break;
                case 2: draw.image=spriteImageArchiveGetImage(lbl_80346F04,0x7D); break;
                case 3: draw.image=spriteImageArchiveGetImage(lbl_80346F04,0x7E); break;
                default: draw.image=spriteImageArchiveGetImage(lbl_80346F04,0x7C); break;
                }
                draw.image->x=x;
                draw.image->y=(s16)y;
                brightness=W->slotBrightness[slotIndex]; alpha=W->slotAlpha[slotIndex];
                draw.depth=-1.1960001f; draw.angle=1.0f;
                draw.drawFlags=0; draw.blendMode=0; draw.brightness=brightness; draw.alpha=alpha;
                sbHudDrawCommandImage(&draw);
            }
        }
    }
}

void sbHudMenuInit(void)
{
    s32 slotIndex;
    slotIndex=(W->partyCount=lbl_8030B4D4.partyCount);
    if (slotIndex==3) {
        MODELS[0]=spriteImageArchiveGetImage(lbl_80346F04,0x64);
        MODELS[4]=spriteImageArchiveGetImage(lbl_80346F04,0x68);
        MODELS[6]=spriteImageArchiveGetImage(lbl_80346F04,0x84);
        MODELS[1]=spriteImageArchiveGetImage(lbl_80346F04,0x83);
    } else {
        MODELS[0]=spriteImageArchiveGetImage(lbl_80346F08,0x64);
        MODELS[4]=spriteImageArchiveGetImage(lbl_80346F08,0x68);
        MODELS[6]=spriteImageArchiveGetImage(lbl_80346F08,0x84);
        MODELS[1]=spriteImageArchiveGetImage(lbl_80346F08,0x83);
    }
    for (slotIndex=0;slotIndex<8;slotIndex++) {
        W->slotColors[slotIndex]=0xFF40DC40;
        W->slotBrightness[slotIndex]=1.0f;
        W->slotAlpha[slotIndex]=1.0f;
    }
    W->visibleSlotMask=-1;
    W->slotX=250.0f;
    W->slotY=77.0f;
    W->selectedColumn=0;
    W->animationState=0;
    W->animationFrame=0;
    W->scrollStepX=0.0f;
    W->alphaStep=0.0f;
    W->brightnessStep=0.0f;
}
