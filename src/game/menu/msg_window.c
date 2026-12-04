#include "game/menu/msg_window.h"

#pragma dont_inline on


typedef msgWindowWork Work;
typedef msgWindowNode Node;
typedef msgWindowRequestPayload Payload;
typedef msgWindowEvent Command;
typedef msgWindowVertex Vertex;
typedef msgWindowTextEntryView Text;
typedef union msgWindowColor { u32 word; u8 bytes[4]; } msgWindowColor;
typedef struct msgWindowDrawStateView { u32 flags; u8 unk4[0x20]; u32 fogEnabled; } msgWindowDrawStateView;
typedef struct msgWindowGameFlagsView { u8 unk0[0x84]; u32 flags; } msgWindowGameFlagsView;
typedef struct msgWindowButtonStateView { u8 unk0[8]; u32 pressed; } msgWindowButtonStateView;
typedef struct msgWindowButtonHoldCounters { u8 unk0[2]; s8 downHeldFrames,upHeldFrames; u8 unk4[8]; } msgWindowButtonHoldCounters;

extern msgWindowButtonStateView *lbl_80311A60[];
extern msgWindowButtonHoldCounters lbl_80311A14[];
extern msgWindowGameFlagsView lbl_80310B3C;
extern s32 lbl_8034757C;
extern UnkTask *lbl_80347590;
extern Command *scptEventFindLowestOrderRecord(s32,s32);
extern void drawStateCopyCurrent(msgWindowDrawStateView *);
extern void drawStatePush(msgWindowDrawStateView *);
extern void drawStatePop(s32);
extern f32 priorityToDepth(f32);
extern void debugPrintf(char *,...);
extern void memFree(void *);
extern void *fn_801E1C7C(s32);
/* [V] 801E325C returns a zero-extended decoded value in r3 on every path. */
extern u32 textReadSjisChar(char **);
extern char *textCopySjisStringLimited(char *,char *,s32);
extern s16 textGetStringByteLength(char *);
extern Text *textQueueStringLimited(s16,s16,char *,s16);
extern Text *textQueueStringContinuationLimited(char *,s16);
extern Text *textQueueString(s16,s16,char *);
extern void textSetSpacingScale(f32,f32);
extern void sndPlaySequence(s32,s32,s32);
extern void taskInvokeCallback(UnkTask *);
extern UnkTask *taskCreateAfterParent(UnkTask *,UnkTaskCallback);
extern f32 njSin(s32);
extern void fn_80290ED4(Vertex *,s32,s32);
extern void njColorBlendingMode(s32,s32);
extern void *memcpy(void *,void *,u32);
extern __declspec(section ".sdata2") const f32 msgWindowPageFadeConstants[2];

const char msgWindowEndNodeError[]="Can not Set EndPos:%s";
const char msgWindowStartNodeError[]="Can not Set NowPos:%s";
/* [V] Short engine diagnostic in the reference's Shift-JIS encoding. */
const char msgWindowMissingEndDiagnostic[56]=
    "\x83\x81\x83\x62\x83\x5A\x81\x5B\x83\x57\x83\x45\x83\x43\x83\x93"
    "\x83\x68\x82\xAA\x8F\x49\x82\xED\x82\xEA\x82\xDC\x82\xB9\x82\xF1"
    "!!\n\x8F\x49\x97\xB9\x83\x52\x81\x5B\x83\x68\x93\xFC\x82\xEA\x82\xC4";
char msgWindowEscapeLetters[]="abcdehprsux";
Work *msgWindowPendingDraw;
s16 msgWindowTaskState;
u16 lbl_80346E66;

#define DEFAULT_COLOR 0xFFC0C0C0U
#define MARK_NODE(w,n,mask) do { if (n) { (n)->flags|=(mask); ++(w)->totalPositions; } } while (0)
#define BEGIN_TEXT(w) do { \
    (w)->flags|=2; \
    if ((w)->revealedPositions==0) { while (msgWindowAdvanceRevealPosition(w,(s16)((w)->revealedPositions+1))) ++(w)->revealedPositions; } \
    switch ((w)->revealMode) { case 0: (w)->revealMode=1; break; case 1: (w)->revealMode=1; break; } \
} while (0)
#define FREE_NODES(w) do { \
    if ((w)->nodeCount!=0) { Node *walk=(w)->firstNode; \
        while (walk) { Node *old=walk; walk=walk->next; \
            if (old->request && old->request->status==1) old->request->status=2; memFree(old); } \
        (w)->nodeCount=0; (w)->lastNode=0; (w)->firstNode=0; } \
} while (0)
#define RESET_STYLE(w) do { (w)->parseColor=DEFAULT_COLOR; (w)->revealInterval=1; (w)->parseSpaceScale=1.0f; (w)->parseLineScale=1.0f; } while (0)
#define RESET_FIELDS_EXTRA(w,extra) do { \
    RESET_STYLE(w); (w)->flags=0; (w)->x=32; (w)->y=376; (w)->revealMode=0; \
    (w)->fadeInFrames=10; (w)->fadeOutFrames=10; (w)->textOffsetX=0; (w)->textOffsetY=-24; (w)->windowFade=0.0f; extra; \
    (w)->totalPositions=0; (w)->revealedPositions=0; (w)->title[0]=0; (w)->titleByteLength=0; (w)->revealCountdown=0; \
} while (0)

#define RESET_FIELDS(w) RESET_FIELDS_EXTRA(w,(void)0)

s8 msgWindowHandleRequest(Work *work,Command *command)
{
    Payload *selection;
    s8 state=8;
    switch (command->eventKey>>16) {
    case 0: {
        Payload *payload=command->payload;
        if (payload) {
            Node *node=msgWindowAppendNode(work,0);
            MARK_NODE(work,node,0x2000);
            if (node) {
                node->request=payload; textParseMarkupToNodes(work,payload->textOrChoice.text);
                node=msgWindowAppendNode(work,0); MARK_NODE(work,node,0x4000);
                if (node) { node->request=payload; BEGIN_TEXT(work); state=3; }
                else debugPrintf((char *)msgWindowEndNodeError,payload->textOrChoice.text);
            } else debugPrintf((char *)msgWindowStartNodeError,payload->textOrChoice.text);
        }
        break;
    }
    case 1: {
        selection=command->payload;
        if (selection) {
            Node *node=msgWindowAppendNode(work,0);
            MARK_NODE(work,node,0x2000);
            if (node) {
                node->request=selection; textParseMarkupToNodes(work,selection->choiceText);
                node=msgWindowAppendNode(work,0); MARK_NODE(work,node,0x4000);
                if (node) {
                    msgWindowHighlightChoice(work->firstNode,0,work->totalPositions-1);
                    work->choiceCount=selection->textOrChoice.word; work->selectedChoice=0; work->previousChoice=-1;
                    work->choiceRequest=selection; work->choiceInputDelay=15; selection->textOrChoice.word=0; node->request=selection;
                    do { ++work->revealedPositions; msgWindowAdvanceRevealPosition(work,work->revealedPositions); } while (work->totalPositions-1>work->revealedPositions);
                    work->flags|=0x10; work->flags&=0xFFF7; state=6;
                } else debugPrintf((char *)msgWindowEndNodeError,selection->textOrChoice.text);
            } else debugPrintf((char *)msgWindowStartNodeError,selection->textOrChoice.text);
        }
        break;
    }
    case 2:
        work->fadeInFrames=command->payload->requestArgument;
        if (!(work->flags&1) && work->windowFade==0.0f) state=2; else state=-1;
        break;
    case 3:
        work->fadeOutFrames=command->payload->requestArgument;
        if ((work->flags&1) && work->windowFade==1.0f) state=7; else state=-1;
        break;
    }
    return state;
}

u32 msgWindowReadToken(char **reader)
{
    u32 value=(u16)textReadSjisChar(reader);
    if (value=='\\') {
        char *saved=*reader;
        u16 code;
        s32 index;
        value=textReadSjisChar(reader); code=value;
        if (code=='n') return 10;
        for (index=0;index<11;++index) if ((s8)msgWindowEscapeLetters[index]==code) return 0x80000000U|index;
        if ((u16)value=='w') {
            u16 next=textReadSjisChar(reader);
            if (next=='c') return 0x8000000BU;
            if (next=='o') return 0x8000000CU;
        }
        *reader=saved; return '\\';
    }
    return value;
}

s16 msgWindowDiscardLeadingNodes(Work *work,s32 count)
{
    Node *walk;
    s32 remaining;
    s32 requested=count;
    remaining=requested;
    if (work->nodeCount!=0) {
        walk=work->firstNode;
        while (walk && (s16)remaining>0) {
            Node *node=walk; walk=walk->next;
            if (node->flags) {
                if (node->request && node->request->status==1) node->request->status=2;
                --remaining; --work->nodeCount; memFree(node);
            } else if ((s16)remaining>=node->characterCount) {
                remaining-=node->characterCount; --work->nodeCount; memFree(node);
            } else { walk=node; break; }
        }
        work->firstNode=walk;
    }
    { s16 consumed=requested-remaining; work->totalPositions-=consumed; return consumed; }
}

void msgWindowClear(Work *work)
{
    FREE_NODES(work); RESET_FIELDS(work);
}

Node *msgWindowAppendNode(Work *work,s32 length)
{
    Node *node;
    if (--length<0) length=0;
    node=fn_801E1C7C(((length+31)/4)*4);
    if (node) {
        node->colorArgb=work->parseColor; node->spaceScale=work->parseSpaceScale; node->lineScale=work->parseLineScale;
        node->ticks=work->revealInterval; node->flags=0; node->characterCount=0; node->next=0; node->request=0;
        if (work->nodeCount!=0) { work->lastNode->next=node; work->lastNode=node; }
        else { work->lastNode=node; work->firstNode=node; }
        ++work->nodeCount;
    }
    return node;
}

/* NON_MATCHING: textParseColorArgs - scanner byte accumulation and pointer-restore branch joins differ. */
u32 textParseColorArgs(char **reader)
{
    char *saved=*reader;
    if ((u16)textReadSjisChar(reader)=='(') {
        u32 color=0;
        u8 component=0;
        u32 value;
        u16 code;
        do {
            value=textReadSjisChar(reader); code=value;
            if (code==')') {
                if (saved+2==*reader) color=DEFAULT_COLOR;
                else color=(color<<8)|(0xFF000000U|(u8)component);
                return color;
            }
            if (code==',') { color=(color<<8)|(u8)component; component=0; }
            else if (code>='0' && code<='9') component=(u8)(10*component+(u8)(value-'0'));
            else break;
        } while ((u16)value!=0);
    }
    *reader=saved; return 0;
}

s32 msgWindowParseNumber(char **reader)
{
    char *saved=*reader;
    if ((u16)textReadSjisChar(reader)=='(') {
        u32 number=0;
        u16 value;
        do {
            value=textReadSjisChar(reader);
            if (value==')') { if (saved+2==*reader) number=-1; return number; }
            if (value<'0' || value>'9') break;
            number*=10; number=value+number; number-='0';
        } while (value!=0);
    }
    *reader=saved; return -2;
}

void msgWindowParseTitle(Work *work,char **reader)
{
    char *saved=*reader;
    if ((u16)textReadSjisChar(reader)=='(') {
        s32 bytes,characters;
        u32 value;
        u16 code;
        characters=0; bytes=0;
        do {
            value=textReadSjisChar(reader); code=value;
            if (code==')') {
                Node *node=msgWindowAppendNode(work,bytes);
                if (node) {
                    if (bytes!=0) { memcpy(node->text,saved+1,bytes); node->text[bytes]=0; }
                    node->characterCount=characters; node->spaceScale=1.0f; node->lineScale=1.0f; node->flags=0x400; ++work->totalPositions;
                }
                return;
            }
            if (code>=0x100) { bytes+=2; ++characters; }
            else if (code>=0x20) { ++bytes; ++characters; }
            else ++bytes;
        } while ((u16)value!=0);
    }
    *reader=saved;
}

#define SELECT_NODE(w,out) do { \
    if ((w)->nodeCount!=0) { (out)=(w)->lastNode; \
        if (!((out)->flags&0xF6FF) || ((out)->flags&0x400) || (out)->request) (out)=msgWindowAppendNode(w,0); \
    } else (out)=msgWindowAppendNode(w,0); \
} while (0)

/* NON_MATCHING: textParseMarkupToNodes - run flushing, escape switch and inline node-selection lifetimes differ. */
void textParseMarkupToNodes(Work *work,char *reader)
{
    u32 value;
    do {
        char *runStart=reader,*tokenStart;
        s32 bytes=0,characters=0;
        Node *node;
        do {
            tokenStart=reader; value=msgWindowReadToken(&reader);
            if (!(value&0x80000000U) && value!=0) {
                if (value>=0x100) { bytes+=2; ++characters; }
                else if (value>=0x20) { ++bytes; ++characters; }
                else {
                    node=msgWindowAppendNode(work,bytes+1);
                    if (node) {
                        node->characterCount=characters; memcpy(node->text,runStart,tokenStart-runStart);
                        node->text[bytes]=value; node->text[bytes+1]=0; work->totalPositions+=characters;
                    }
                    break;
                }
            } else {
                if (bytes!=0) {
                    node=msgWindowAppendNode(work,bytes);
                    if (node) {
                        node->characterCount=characters; memcpy(node->text,runStart,bytes);
                        node->text[bytes]=0; work->totalPositions+=characters;
                    }
                }
                if (value==0) break;
                switch (value) {
                case 0x80000000U: {
                    s32 pauseFrames;
                    SELECT_NODE(work,node); MARK_NODE(work,node,0x40);
                    pauseFrames=msgWindowParseNumber(&reader);
                    if (node) node->ticks=pauseFrames<0 ? 20:pauseFrames;
                    work->parseSpaceScale=1.0f; work->parseLineScale=1.0f; break;
                }
                case 0x80000001U: work->parseSpaceScale=2.0f; work->parseLineScale=2.0f; break;
                case 0x80000002U:
                    SELECT_NODE(work,node); MARK_NODE(work,node,0x80); RESET_STYLE(work); break;
                case 0x80000003U:
                    node=msgWindowAppendNode(work,0); MARK_NODE(work,node,0x100); break;
                case 0x80000004U:
                    SELECT_NODE(work,node); MARK_NODE(work,node,0x200);
                    work->parseSpaceScale=1.0f; work->parseLineScale=1.0f; break;
                case 0x80000005U: msgWindowParseTitle(work,&reader); break;
                case 0x80000006U: {
                    u32 color=textParseColorArgs(&reader);
                    if (color) work->parseColor=color; else reader=runStart+1;
                    break;
                }
                case 0x80000007U: RESET_STYLE(work); break;
                case 0x80000008U: {
                    s32 interval=msgWindowParseNumber(&reader);
                    if (interval>=0) work->revealInterval=interval;
                    else if (interval==-1) work->revealInterval=1;
                    else reader=runStart+bytes+1;
                    break;
                }
                case 0x80000009U:
                    node=msgWindowAppendNode(work,0); MARK_NODE(work,node,0x800); break;
                case 0x8000000AU:
                    SELECT_NODE(work,node); MARK_NODE(work,node,0x1000); break;
                case 0x8000000BU: {
                    s32 ticks=msgWindowParseNumber(&reader);
                    if (ticks>=0) work->fadeOutFrames=ticks;
                    else if (ticks==-1) work->fadeOutFrames=10;
                    else reader=runStart+bytes+1;
                    break;
                }
                case 0x8000000CU: {
                    s32 ticks=msgWindowParseNumber(&reader);
                    if (ticks>=0) work->fadeInFrames=ticks;
                    else if (ticks==-1) work->fadeInFrames=10;
                    else reader=runStart+bytes+1;
                    break;
                }
                }
                break;
            }
        } while (value!=0);
    } while (value!=0);
}

void msgWindowApplyControlNode(Work *work,Node *node)
{
    u16 flags=node->flags;
    if (flags&0x6000) {
        if (node->request) {
            if (flags&0x2000) node->request->status=1; else node->request->status=2;
            node->request=0;
        }
    } else {
        if (flags&0x2C0) {
            if (flags&0x80) { work->flags|=0x88; work->flags&=0xFDBF; }
            else if (flags&0x200) { work->flags|=0x208; work->flags&=0xFFBF; }
            else { work->flags|=0x40; work->waitFrames=node->ticks; }
        }
        if (flags&0x900) {
            if (flags&0x100) { work->flags|=0x100; work->flags&=0x77FF; work->x=32; work->y=376; }
            else { work->flags|=0x8800; work->flags&=0xFEFF; work->x=20; work->y=36; }
        }
        if (flags&0x400) {
            if (node->characterCount!=0) {
                char *end;
                work->flags|=4; end=textCopySjisStringLimited(work->title,node->text,0x30); *end=0;
                work->titleByteLength=textGetStringByteLength(work->title); work->textOffsetY=0;
            } else { work->flags&=0xFFFB; work->title[0]=0; work->titleByteLength=0; work->textOffsetY=-24; }
        }
        if (flags&0x1000) { work->flags|=0x1000; work->flags&=0xFFDF; }
    }
}

u16 msgWindowAdvanceRevealPosition(Work *work,s16 index)
{
    Node *node;
    s32 speed;
    if (work->totalPositions<index) return 0;
    node=work->firstNode; speed=1;
    while (node && index>0) {
        speed=node->ticks;
        if (index==1) {
            if (node->flags) { msgWindowApplyControlNode(work,node); work->revealCountdown=speed; return node->flags; }
            break;
        }
        if (!node->flags) index-=node->characterCount; else --index;
        node=node->next;
    }
    if (work->revealCountdown<=0) work->revealCountdown=speed;
    return 0;
}

void msgWindowHighlightChoice(Node *node,s32 selected,s16 count)
{
    s32 remaining=count;
    while (node) { if (!node->flags) break; node=node->next; --remaining; }
    while (node && remaining>0) {
        if (!node->flags) {
            if (selected==0) node->colorArgb=0xFFC0C021U; else node->colorArgb=DEFAULT_COLOR;
            --selected; remaining-=node->characterCount;
        } else --remaining;
        node=node->next;
    }
}

/* NON_MATCHING: msgWindowDrawChoiceHighlight - packed color clamps and vertex scalar scheduling differ. */
void msgWindowDrawChoiceHighlight(Work *work,f32 fade)
{
    Vertex vertices[4];
    u32 color;
    f32 depth;
    njColorBlendingMode(0,8); njColorBlendingMode(1,8);
    if (fade==0.0f) color=0;
    else {
        u32 alpha=(u32)(255.0f*fade),gray=(u32)(64.0f*fade);
        color=((alpha>255 ? 255:alpha)<<24)|((gray>255 ? 255:gray)<<16)|((gray>255 ? 255:gray)<<8)|(gray>255 ? 255:gray);
    }
    depth=priorityToDepth(-1.021f);
    vertices[0].x=work->x; vertices[0].y=work->y+work->textOffsetY+24*work->selectedChoice;
    vertices[0].z=depth; vertices[0].color=color;
    vertices[1].x=work->x; vertices[1].y=vertices[0].y+24.0f; vertices[1].z=depth; vertices[1].color=color;
    vertices[2].x=work->x+576; vertices[2].y=vertices[0].y; vertices[2].z=depth; vertices[2].color=color;
    vertices[3].x=work->x+576; vertices[3].y=vertices[1].y; vertices[3].z=depth; vertices[3].color=color;
    fn_80290ED4(vertices,4,1);
}

/* [V] The drawing caller keeps sourceColor live across the conversion call. */
#define TEXT_STYLE(n,textValue,fadeValue) do { \
    (textValue)->spaceScale=(n)->spaceScale; (textValue)->lineScale=(n)->lineScale; \
    if ((fadeValue)==1.0f) (textValue)->colorArgb.word=(n)->colorArgb; \
    else { sourceColor=(n)->colorArgb; \
        sourceColor=(sourceColor&0x00FFFFFFU)|((u32)((f32)sourceColor*(fadeValue))&0xFF000000U); \
        (textValue)->colorArgb.word=sourceColor; } \
    (textValue)->priority=-1.02f; \
} while (0)

/* NON_MATCHING: msgWindowQueueRevealedText - first packed-color merge retains an extra register copy; unsigned-conversion and depth literal pool offsets differ. */
void msgWindowQueueRevealedText(s16 x,s16 y,Node *node,s16 count,f32 fade)
{
    s32 remaining;
    Text *text;
    Node *walk;
    u32 sourceColor=0;
    if (fade==0.0f) return;
    walk=node; remaining=count;
    while (walk) { if (!walk->flags) break; walk=walk->next; --remaining; }
    if (!walk) return;
    if (walk->spaceScale!=2.0f) text=textQueueStringLimited(x,y,walk->text,remaining);
    else text=textQueueStringLimited(x+12,y+12,walk->text,remaining);
    if (text) { TEXT_STYLE(walk,text,fade); }
    remaining-=walk->characterCount; walk=walk->next;
    while (walk && remaining>0) {
        if (!walk->flags) {
            text=textQueueStringContinuationLimited(walk->text,remaining);
            if (text) { TEXT_STYLE(walk,text,fade); }
            remaining-=walk->characterCount;
        } else --remaining;
        walk=walk->next;
    }
}

#define SET_VERTEX(v,px,py,pz,packed) do { (v).x=(px); (v).y=(py); (v).z=(pz); (v).color=(packed); } while (0)

void drawRectVerticalAlphaGradient(u32 color,f32 x,f32 y,f32 width,f32 height,f32 z)
{
    Vertex vertices[4];
    f32 depth=priorityToDepth(z);
    SET_VERTEX(vertices[0],x,y,depth,color&0x00FFFFFFU);
    SET_VERTEX(vertices[1],x,y+height,depth,color);
    SET_VERTEX(vertices[2],x+width,y,depth,color&0x00FFFFFFU);
    SET_VERTEX(vertices[3],x+width,y+height,depth,color);
    fn_80290ED4(vertices,4,1);
}

void msgWindowDrawFilledRect(u32 color,f32 x,f32 y,f32 width,f32 height,f32 z)
{
    Vertex vertices[4];
    s32 blend=1;
    u32 alpha=color&0xFF000000U;
    if (alpha) {
        f32 depth;
        if (alpha==0xFF000000U) blend=0;
        depth=priorityToDepth(z);
        SET_VERTEX(vertices[0],x,y,depth,color); SET_VERTEX(vertices[1],x,y+height,depth,color);
        SET_VERTEX(vertices[2],x+width,y,depth,color); SET_VERTEX(vertices[3],x+width,y+height,depth,color);
        fn_80290ED4(vertices,4,blend);
    }
}

/* NON_MATCHING: msgWindowDrawAdvanceIndicator - RGB packing, floating conversion spill slots and triangle scalar scheduling differ. */
void msgWindowDrawAdvanceIndicator(Work *work,f32 fade)
{
    Vertex vertices[3];
    s32 blend=1;
    f32 depth,wave,x,y;
    s32 gray,alpha,lower;
    u32 upperColor,lowerColor;
    if (0.0f>=fade || !(work->flags&8)) return;
    if (fade==1.0f) blend=0;
    depth=priorityToDepth(-1.022f); work->indicatorPhase+=0x1000; wave=njSin(work->indicatorPhase);
    gray=(s32)(200.0f+50.0f*wave); alpha=(s32)(255.0f*fade);
    x=576.0f+work->x; y=60.0f+work->y;
    upperColor=(((u32)gray&255)<<16)|((u32)alpha<<24)|(((u32)gray&255)<<8)|((u32)gray&255);
    SET_VERTEX(vertices[0],x,y,depth,upperColor);
    SET_VERTEX(vertices[1],x+12.0f,y,depth,upperColor);
    vertices[2].x=x+6.0f; vertices[2].y=y+12.0f; vertices[2].z=depth;
    lower=(s32)(157.0f+93.0f*wave);
    lowerColor=((u32)alpha<<24)|(((u32)lower&255)<<16)|(((u32)lower&255)<<8)|((u32)lower&255);
    vertices[2].color=lowerColor;
    njColorBlendingMode(0,8); njColorBlendingMode(1,6); fn_80290ED4(vertices,3,blend);
}


/* NON_MATCHING: msgWindowDrawBackdrop - packed alpha-byte fade and background geometry temporaries differ. */
void msgWindowDrawBackdrop(Work *work,f32 fade)
{
    msgWindowColor color;
    f32 y;
    color.word=work->backdropColor;
    if (1.0f>fade) {
        if (0.0f<fade) color.bytes[0]=(s32)(color.bytes[0]*fade);
        else return;
    }
    njColorBlendingMode(0,8); njColorBlendingMode(1,6);
    if (work->flags&0x800) msgWindowDrawFilledRect(color.word,0.0f,0.0f,640.0f,480.0f,-1.023f);
    else {
        y=(f32)work->y-24.0f;
        msgWindowDrawFilledRect(color.word,0.0f,y,640.0f,128.0f,-1.023f);
        y-=8.0f; drawRectVerticalAlphaGradient(color.word,0.0f,y,640.0f,8.0f,-1.023f);
    }
}

/* NON_MATCHING: msgWindowDrawPending - render-state snapshot, title fade and selection pulse lifetimes differ. */
s32 msgWindowDrawPending(void)
{
    Work *work=msgWindowPendingDraw;
    s32 drawn=0;
    if (work) {
        msgWindowDrawStateView saved;
        u32 flags;
        drawStateCopyCurrent(&saved); saved.flags&=~0x1400U; saved.fogEnabled=0; drawStatePush(&saved);
        msgWindowPendingDraw=0; flags=lbl_80310B3C.flags;
        if (flags&0x20000000U) {
            if ((work->flags&1) && !(flags&0x40000000U)) { msgWindowDrawAdvanceIndicator(work,work->windowFade); drawn=1; }
        } else {
            if (work->flags&1) { msgWindowDrawBackdrop(work,work->windowFade); msgWindowDrawAdvanceIndicator(work,work->windowFade); drawn=1; }
            if (work->flags&2) {
                f32 fade=work->windowFade*work->textFade;
                if (work->revealedPositions!=0) msgWindowQueueRevealedText(work->x+work->textOffsetX,work->y+work->textOffsetY,work->firstNode,work->revealedPositions,fade);
                drawn=1;
            }
            if (work->flags&4) {
                f32 fade=work->windowFade;
                if (0.0f<fade && work->titleByteLength!=0) {
                    Text *text=textQueueString(work->x-24,work->y-24,work->title);
                    if (text) {
                        text->priority=-1.02f; text->colorArgb.word=DEFAULT_COLOR; text->colorArgb.bytes[0]=(s32)(255.0f*fade);
                    }
                }
                drawn=1;
            }
        }
        if (work->flags&0x10) {
            if (work->previousChoice!=work->selectedChoice) { work->previousChoice=work->selectedChoice; work->highlightFade=0.7f; work->highlightStep=0.010000001f; }
            else {
                work->highlightFade+=work->highlightStep;
                if (work->highlightStep<0.0f) {
                    if (work->highlightFade<0.7f) { work->highlightFade=0.7f; work->highlightStep=0.010000001f; }
                } else if (work->highlightFade>1.0f) { work->highlightFade=1.0f; work->highlightStep=-0.010000001f; }
            }
            msgWindowDrawChoiceHighlight(work,work->highlightFade); drawn=1;
        }
        drawStatePop(0);
    }
    return drawn;
}

s32 msgWindowIsActive(void)
{
    if (msgWindowTaskState>=2 && msgWindowTaskState<8) return 1;
    return 0;
}

UnkTask *msgWindowCreateTask(void)
{
    UnkTask *task;
    Work *work;
    msgWindowPendingDraw=0; work=fn_801E1C7C(0xB8);
    if (work) {
        task=taskCreateAfterParent(lbl_80347590,msgWindowTaskUpdate);
        if (task) { task->unk24=work; msgWindowTaskState=0; }
        else memFree(work);
    }
    /* [V] The reference leaves the task register unset if work allocation fails. */
    taskInvokeCallback(task); return task;
}

#define BUTTONS (lbl_80311A60[lbl_8034757C]->pressed)
#define ADVANCE_STATE(flags,out) do { if ((flags)&0x80) (out)=7; else if ((flags)&0x200) (out)=5; else (out)=8; } while (0)

s8 msgWindowUpdateChoice(Work *work)
{
    s8 state=6;
    if ((BUTTONS&0xC) && work->choiceInputDelay!=0) work->choiceInputDelay=1;
    if (work->choiceInputDelay<=0) {
        u32 buttons=BUTTONS;
        if ((buttons&0xC) || lbl_80311A14[lbl_8034757C].upHeldFrames>15 || lbl_80311A14[lbl_8034757C].downHeldFrames>15) {
            if ((buttons&8) || lbl_80311A14[lbl_8034757C].upHeldFrames>15) {
                --work->selectedChoice; if (work->selectedChoice<0) work->selectedChoice=work->choiceCount-1;
            } else { ++work->selectedChoice; if (work->choiceCount>work->selectedChoice) { } else work->selectedChoice=0; }
            msgWindowHighlightChoice(work->firstNode,work->selectedChoice,work->revealedPositions);
            work->choiceRequest->textOrChoice.word=work->selectedChoice; sndPlaySequence(1,1,0);
        }
        if (BUTTONS&0x100) { work->waitFrames=2; state=4; sndPlaySequence(1,1,2); }
    } else --work->choiceInputDelay;
    msgWindowPendingDraw=work; return state;
}

s8 msgWindowUpdateWait(Work *work)
{
    s8 state=4;
    u16 flags=work->flags;
    if (flags&0x10) {
        --work->waitFrames;
        if (work->waitFrames<=0) {
            ++work->revealedPositions; msgWindowAdvanceRevealPosition(work,work->revealedPositions); work->flags&=0xFFEF;
            ADVANCE_STATE(work->flags,state);
        }
    } else if (!(flags&0x40)) {
        if ((BUTTONS&0x100) || (lbl_80310B3C.flags&0x40000000U)) {
            ADVANCE_STATE(flags,state); work->flags&=0xEFF7; sndPlaySequence(1,1,1);
        }
    } else {
        --work->waitFrames;
        if (work->waitFrames<=0) { work->flags&=0xFFBF; state=5; }
    }
    msgWindowPendingDraw=work; return state;
}

/* NON_MATCHING: msgWindowUpdateReveal - message polling, skip loop and signed countdown scheduling differ. */
s8 msgWindowUpdateReveal(Work *work)
{
    s8 state=3;
    switch (work->revealMode) {
    case 0: {
        Command *command=scptEventFindLowestOrderRecord(5,0);
        if (command) { state=msgWindowHandleRequest(work,command); if (state<0) state=3; }
        else state=3;
        break;
    }
    case 1:
        if (!(work->flags&0x1000) && (BUTTONS&0x300)) work->flags|=0x20;
        if (work->revealedPositions<work->totalPositions) {
            if (work->flags&0x20) {
                do {
                    ++work->revealedPositions;
                    if (msgWindowAdvanceRevealPosition(work,work->revealedPositions)&0x12C0) break;
                } while (work->totalPositions>work->revealedPositions);
            } else {
                --work->revealCountdown;
                if (work->revealCountdown<=0) {
                    u16 flags;
                    ++work->revealedPositions;
                    do {
                        flags=msgWindowAdvanceRevealPosition(work,work->revealedPositions)&0xFD3F;
                        if (flags) ++work->revealedPositions;
                    } while (flags);
                    if (work->revealedPositions>work->totalPositions) work->revealedPositions=work->totalPositions;
                }
            }
        } else { switch (work->revealMode) { case 0: work->revealMode=0; break; case 1: work->revealMode=0; break; } }
        break;
    }
    if (state==3 && (work->flags&0x48)) state=4;
    msgWindowPendingDraw=work; return state;
}

s8 msgWindowInitWork(Work *work)
{
    work->nodeCount=0; work->totalPositions=0; work->revealedPositions=0; work->lastNode=0; work->firstNode=0;
    RESET_FIELDS_EXTRA(work,work->textFade=1.0f); work->backdropColor=0xA00A0A0AU; return 1;
}

/* NON_MATCHING: msgWindowTaskUpdate - controller state joins, fades and teardown local lifetimes differ. */
void msgWindowTaskUpdate(UnkTask *task)
{
    Work *work=task->unk24;
    switch (task->unk19[0]) {
    case 0: case 254:
        task->unk19[0]=msgWindowInitWork(work); task->unk20=-1.023f; break;
    case 1: {
        s8 state=1;
        Command *command;
        msgWindowPendingDraw=work; command=scptEventFindLowestOrderRecord(5,0);
        if (command) {
            state=msgWindowHandleRequest(work,command);
            if (state<0) state=1;
            else { work->flags|=3; state=2; }
        }
        task->unk19[0]=state; break;
    }
    case 2: {
        s8 state;
        if (work->fadeInFrames!=0) {
            work->windowFade+=1.0f/work->fadeInFrames;
            if (1.0f<=work->windowFade) { work->windowFade=1.0f; state=(work->flags&0x10) ? 6:3; }
            else state=2;
        } else { work->windowFade=1.0f; state=3; }
        msgWindowPendingDraw=work; task->unk19[0]=state; break;
    }
    case 3: task->unk19[0]=msgWindowUpdateReveal(work); break;
    case 4: task->unk19[0]=msgWindowUpdateWait(work); break;
    case 5: {
        s8 state=5;
        work->textFade-=msgWindowPageFadeConstants[0];
        if (work->textFade<0.0f) {
            s16 consumed=msgWindowDiscardLeadingNodes(work,work->revealedPositions);
            work->revealedPositions-=consumed; work->flags&=0xFFDF;
            BEGIN_TEXT(work); work->textFade=1.0f; state=3;
        }
        msgWindowPendingDraw=work; task->unk19[0]=state; break;
    }
    case 6: task->unk19[0]=msgWindowUpdateChoice(work); break;
    case 7: {
        s8 state;
        if (work->fadeOutFrames!=0) {
            work->windowFade-=1.0f/work->fadeOutFrames;
            if (0.0f>=work->windowFade) { msgWindowClear(work); state=1; } else state=7;
        } else { msgWindowClear(work); state=1; }
        msgWindowPendingDraw=work; task->unk19[0]=state; break;
    }
    case 8:
        textSetSpacingScale(1.0f,2.0f); textQueueString(work->x,work->y,(char *)msgWindowMissingEndDiagnostic);
        textSetSpacingScale(1.0f,1.0f); task->unk19[0]=8; break;
    default:
        FREE_NODES(work); memFree(work); task->unk24=0; task->unk18|=0x40; break;
    }
    msgWindowTaskState=task->unk19[0];
}

__declspec(section ".sdata2") const f32 msgWindowPageFadeConstants[2]={0.25f,0.0f};
