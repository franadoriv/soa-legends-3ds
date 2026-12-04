#ifndef GAME_MENU_MSG_WINDOW_H
#define GAME_MENU_MSG_WINDOW_H

#include "game/task.h"

/* [V] Accesses, allocation extents and node payload offset checked against
 * 8010B258-8010D8C0. [I] Names and unused fields remain unknown. */
typedef struct msgWindowRequestPayload {
    u32 status;
    s32 requestArgument;
    union { char *text; u32 word; } textOrChoice;
    char *choiceText;
} msgWindowRequestPayload;
typedef struct msgWindowEvent {
    u8 unk0[8]; u32 eventKey; msgWindowRequestPayload *payload;
} msgWindowEvent;
typedef struct msgWindowNode {
    struct msgWindowNode *next;
    msgWindowRequestPayload *request;
    u32 colorArgb;
    f32 spaceScale,lineScale;
    u16 flags;
    s16 ticks,characterCount;
    char text[2]; /* [V] Variable allocation tail; minimum allocation is 0x1C. */
} msgWindowNode;
typedef struct msgWindowWork {
    u16 flags;
    s16 revealMode;
    f32 windowFade,textFade;
    u32 backdropColor;
    s16 x,y,fadeInFrames,fadeOutFrames;
    u16 indicatorPhase;
    s16 waitFrames,selectedChoice,previousChoice,choiceCount,choiceInputDelay;
    msgWindowRequestPayload *choiceRequest;
    f32 highlightFade,highlightStep;
    s16 textOffsetX,textOffsetY,unk34,totalPositions,revealedPositions,revealCountdown,revealInterval,nodeCount;
    msgWindowNode *firstNode,*lastNode;
    u32 parseColor;
    f32 parseSpaceScale,parseLineScale;
    s16 titleByteLength;
    char title[0x62];
} msgWindowWork;
typedef struct msgWindowVertex { f32 x,y,z; u32 color; } msgWindowVertex;
typedef struct msgWindowTextEntryView {
    union { u32 word; u8 bytes[4]; } colorArgb;
    u8 unk4[8];
    f32 priority,spaceScale,lineScale;
} msgWindowTextEntryView;

#ifdef __MWERKS__
typedef char msgWindowWorkSize[sizeof(msgWindowWork)==0xB8 ? 1 : -1];
typedef char msgWindowNodeSize[sizeof(msgWindowNode)==0x1C ? 1 : -1];
typedef char msgWindowVertexSize[sizeof(msgWindowVertex)==0x10 ? 1 : -1];
#endif

s8 msgWindowHandleRequest(msgWindowWork *,msgWindowEvent *);
u32 msgWindowReadToken(char **);
s16 msgWindowDiscardLeadingNodes(msgWindowWork *,s32);
void msgWindowClear(msgWindowWork *);
msgWindowNode *msgWindowAppendNode(msgWindowWork *,s32);
u32 textParseColorArgs(char **);
s32 msgWindowParseNumber(char **);
void msgWindowParseTitle(msgWindowWork *,char **);
void textParseMarkupToNodes(msgWindowWork *,char *);
void msgWindowApplyControlNode(msgWindowWork *,msgWindowNode *);
u16 msgWindowAdvanceRevealPosition(msgWindowWork *,s16);
void msgWindowHighlightChoice(msgWindowNode *,s32,s16);
void msgWindowDrawChoiceHighlight(msgWindowWork *,f32);
void msgWindowQueueRevealedText(s16,s16,msgWindowNode *,s16,f32);
void drawRectVerticalAlphaGradient(u32,f32,f32,f32,f32,f32);
void msgWindowDrawFilledRect(u32,f32,f32,f32,f32,f32);
void msgWindowDrawAdvanceIndicator(msgWindowWork *,f32);
void msgWindowDrawBackdrop(msgWindowWork *,f32);
s32 msgWindowDrawPending(void);
s32 msgWindowIsActive(void);
UnkTask *msgWindowCreateTask(void);
s8 msgWindowUpdateChoice(msgWindowWork *);
s8 msgWindowUpdateWait(msgWindowWork *);
s8 msgWindowUpdateReveal(msgWindowWork *);
s8 msgWindowInitWork(msgWindowWork *);
void msgWindowTaskUpdate(UnkTask *);

#endif
