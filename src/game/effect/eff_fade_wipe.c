#include "game/effect/eff_fade_wipe.h"
#include "game/memory.h"
#include "game/math/vector_spline.h"

#pragma dont_inline on

typedef effFadeWipeState Fade;
typedef effFadeWipeWork Work;
typedef effFadeWipeRenderState RenderState;

/* The original compiler's va_list record, for every compiler: the PC build fills it through
 * port_shim.h and its vsprintf takes the arguments out of it (port/host/varargs.c), so a real
 * va_list handed to vsprintf here is read as that record and faults. */
typedef struct debugFormatVaList {
    u8 gpr,fpr,reserved[2]; void *input_arg_area,*reg_save_area;
} debugFormatVaList[1];
#define VA_START(args,last) __builtin_va_info(&args)
#define VA_END(args) ((void)0)

extern s32 vsprintf(char *,const char *,debugFormatVaList);
extern char *strtok(char *,const char *),*strchr(const char *,s32);
extern void *memset(void *,s32,u32);
extern UnkTask *lbl_80347588;
extern s32 lbl_80346EB4;
extern f32 lbl_80347F28;
extern struct { u8 unk0[0x28]; f32 screenWidth,screenHeight; } lbl_80345878;
extern void scptTskSetActorCallback(Work *,s32,s32 (*)(UnkTask *,Work *));
extern void scptTskInit(UnkTask *),scptTskReleaseActor(Work *);
extern s32 scptTskUpdateActor(Work *);
extern void njColorBlendingMode(s32,s32),gfxCaptureFrameToTexture(void),fn_80297DC8(u32);
extern void fn_80291064(effFadeWipeVertex *,s32,s32);
extern void drawStateInitDefault(RenderState *),drawStatePush(RenderState *),drawStatePop(s32);

/* [V] Own .sbss pointer and newline/alignment data; numeric literals generate
 * the remaining scalar pool. The overlay-active word remains external.
 * Delay is decremented even at zero; completion tests the pre-increment
 * counter after drawing, preserving the original inclusive final frame. */
UnkTask *effFadeWipeOverlayTaskHandle;
__declspec(section ".sdata2") const char debugLineDelimiters[2]="\n";
__declspec(section ".sdata2") const u32 gap_09_80349F34_sdata2=0;

s32 debugFormatAndDiscardLines(u32 unused,const char *format,...)
{
    char buffer[256]; debugFormatVaList args; char *line,*carriageReturn; s32 formattedLength;
    if (format!=0 && *format!=0) {
        VA_START(args,format); formattedLength=vsprintf(buffer,format,args); VA_END(args);
        line=strtok(buffer,debugLineDelimiters);
        /* [V] The first token is passed unchecked, including delimiter-only input. */
        carriageReturn=strchr(line,13); if (carriageReturn!=0) *carriageReturn=0;
        while ((line=strtok(0,debugLineDelimiters))!=0) {
            carriageReturn=strchr(line,13); if (carriageReturn!=0) *carriageReturn=0;
        }
        return formattedLength;
    }
    return 0;
}

/* [V] The reference contains only the variadic register-save prologue/return. */
void debugDiagnosticNoOp(u32 unused,const char *format,...) {}
s32 effFadeWipeCleanupNoOp(UnkTask *task,Work *work) { return 1; }
s32 effFadeWipeDrawNoOp(UnkTask *task,Work *work) { return 1; }

/* NON_MATCHING: effFadeWipeInitFromParams - A three-worker permuter run and curveParams-pointer probes retain different parameter/mode registers and fold curveParams accesses into the parameter base; flags, signed switches, unsigned conversions and field writes follow the reference. */
s32 effFadeWipeInitFromParams(Work *work,Fade *fade)
{
    effFadeWipeCurveParams *curveParams; u32 *blendOverrideFlag; u32 mode; effFadeWipeParams *parameters;
    fade->elapsedFrames=0; fade->left=0.0f; fade->top=0.0f; fade->right=640.0f; fade->bottom=480.0f;
    parameters=work->resource->parameters;
    fade->flags=0x80000000;
    if (parameters->alphaFadeEnabled!=0) fade->flags|=1;
    mode=parameters->horizontalSlideMode; if (mode!=0) fade->flags|=0x10000;
    switch ((s32)mode) { case 1: fade->flags|=0x1000000; break; case 2: fade->flags|=0x2000000; break; }
    mode=parameters->verticalSlideMode; if (mode!=0) fade->flags|=0x10000;
    switch ((s32)mode) { case 1: fade->flags|=0x4000000; break; case 2: fade->flags|=0x8000000; break; }
    fade->delayFrames=parameters->delayFrames; fade->durationFrames=parameters->durationFrames; curveParams=&parameters->curve; blendOverrideFlag=&curveParams->blendOverrideEnabled; fade->depth=curveParams->depthOffset;
    if (curveParams->curveEnabled!=0) fade->flags|=0x200;
    fade->curvePoints[0]=0.0f; fade->curvePoints[1]=curveParams->firstControlPercent; fade->curvePoints[2]=curveParams->secondControlPercent; fade->curvePoints[3]=100.0f;
    if (*blendOverrideFlag!=0) fade->flags|=0x100;
    fade->sourceBlend=curveParams->sourceBlend; fade->destinationBlend=curveParams->destinationBlend;
    effFadeWipeBuildScreenQuad(fade);
    return 1;
}

/* NON_MATCHING: Eff_FadeWipe - Byte/local-word switches and an if-chain retain omitted range branches for the known byte state; every callback, allocation, update and teardown path follows the complete reference. */
void Eff_FadeWipe(UnkTask *task)
{
    Work *work=task->unk24; Fade *fade=work->fade; UnkTask *overlay; s32 state,request;
    if (task->unk18&0x20) task->unk19[0]=0xFF;
    state=task->unk19[0];
    switch (state) {
    case 0:
        task->unk1B=250; work->unk26C=1;
        fade=memCallocField(1,0x98); memset(fade,0,0x98); work->fade=fade;
        work->initializeRequested=0; scptTskInit(task);
        scptTskSetActorCallback(work,0,effFadeWipeDrawNoOp); scptTskSetActorCallback(work,13,effFadeWipeCleanupNoOp);
        work->scriptContext->unk1A0=0; task->unk19[0]=1;
        break;
    case 1:
        scptTskUpdateActor(work);
        request=work->resetRequested;
        if (request==1) { memset(fade,0,0x98); work->resetRequested=0; }
        break;
    case 2:
        request=work->initializeRequested;
        if (request==1) {
            if (effFadeWipeInitFromParams(work,fade)==0) break;
            overlay=taskCreateAfterParentWithWork(lbl_80347588,effFadeWipeOverlayTask,0x28);
            if (overlay!=0) { lbl_80346EB4=1; overlay->unk24=fade; }
            work->initializeRequested=0;
        }
        scptTskUpdateActor(work);
        break;
    case 3: case 4: break;
    case 0xFF:
        if (work->fade!=0) { memFreeField(work->fade); work->fade=0; }
        scptTskReleaseActor(work); task->unk18|=0x40; effFadeWipeOverlayTaskHandle=0; lbl_80346EB4=0;
        break;
    }
}

void effFadeWipeBuildScreenQuad(Fade *fade)
{
    f32 depth; f32 u,v;
    depth=lbl_80347F28+fade->depth;
    u=0.0009765625f; u=lbl_80345878.screenWidth*u;
    v=0.001953125f; v=lbl_80345878.screenHeight*v;
    fade->depth=depth;
    fade->vertices[0].x=0.0f; fade->vertices[0].y=0.0f; fade->vertices[0].z=fade->depth;
    fade->vertices[0].u=0.0f; fade->vertices[0].v=0.0f; fade->vertices[0].color=0xFFFFFFFF;
    fade->vertices[1].x=0.0f; fade->vertices[1].y=lbl_80345878.screenHeight; fade->vertices[1].z=fade->depth;
    fade->vertices[1].u=0.0f; fade->vertices[1].v=v; fade->vertices[1].color=0xFFFFFFFF;
    fade->vertices[2].x=lbl_80345878.screenWidth; fade->vertices[2].y=0.0f; fade->vertices[2].z=fade->depth;
    fade->vertices[2].u=u; fade->vertices[2].v=0.0f; fade->vertices[2].color=0xFFFFFFFF;
    fade->vertices[3].x=lbl_80345878.screenWidth; fade->vertices[3].y=lbl_80345878.screenHeight; fade->vertices[3].z=fade->depth;
    fade->vertices[3].u=u; fade->vertices[3].v=v; fade->vertices[3].color=0xFFFFFFFF;
}

void effFadeWipeUpdateSlideRect(Fade *fade)
{
    f32 curve,fraction=(f32)fade->elapsedFrames/(f32)fade->durationFrames,x,y;
    if (fade->flags&0x200) { bsplineEvalScalar(fade->curvePoints,4,3,&curve,fraction); fraction=0.01f*curve; }
    x=640.0f*fraction; y=480.0f*fraction;
    if (fade->flags&0x1000000) { fade->left=-x; fade->right=640.0f-x; }
    else if (fade->flags&0x2000000) { fade->left=x; fade->right=640.0f+x; }
    if (fade->flags&0x4000000) { fade->top=-y; fade->bottom=480.0f-y; }
    else if (fade->flags&0x8000000) { fade->top=y; fade->bottom=480.0f+y; }
    fade->vertices[0].x=fade->vertices[1].x=fade->left;
    fade->vertices[0].y=fade->vertices[2].y=fade->top;
    fade->vertices[2].x=fade->vertices[3].x=fade->right;
    fade->vertices[1].y=fade->vertices[3].y=fade->bottom;
}

#define APPLY_RENDER(state) do { \
    drawStateInitDefault(&(state)); (state).sourceBlend=fade->sourceBlend; (state).destinationBlend=fade->destinationBlend; drawStatePush(&(state)); \
} while (0)

void effFadeWipeUpdateAndDraw(void)
{
    RenderState delayed,active; f32 curve,fraction; UnkTask *task; Fade *fade; u32 color,alpha; s32 previousFrames;
    if (lbl_80346EB4!=0) {
        if (effFadeWipeOverlayTaskHandle==0) return;
        njColorBlendingMode(0,8); njColorBlendingMode(1,6);
        task=effFadeWipeOverlayTaskHandle; fade=task->unk24;
        if (fade->flags&0x80000000) { gfxCaptureFrameToTexture(); fade->flags&=~0x80000000; }
        previousFrames=fade->delayFrames; fade->delayFrames=previousFrames-1;
        if (previousFrames>0) {
            if (fade->flags&0x100) { APPLY_RENDER(delayed); }
            fn_80297DC8(0x1869E); fn_80291064(fade->vertices,4,1);
            if (fade->flags&0x100) drawStatePop(0);
            return;
        }
        if (fade->flags&1) {
            fraction=(f32)fade->elapsedFrames/(f32)fade->durationFrames; color=fade->vertices[0].color&0xFFFFFF;
            if (fade->flags&0x200) {
                bsplineEvalScalar(fade->curvePoints,4,3,&curve,fraction);
                alpha=(u32)(255.0f*(0.01f*(100.0f-curve)))<<24;
            } else alpha=(u32)(255.0f*(1.0f-fraction))<<24;
            color|=alpha;
            fade->vertices[0].color=fade->vertices[1].color=fade->vertices[2].color=fade->vertices[3].color=color;
        }
        if (fade->flags&0x10000) effFadeWipeUpdateSlideRect(fade);
        if (fade->flags&0x100) { APPLY_RENDER(active); }
        fn_80297DC8(0x1869E); fn_80291064(fade->vertices,4,1);
        if (fade->flags&0x100) drawStatePop(0);
        previousFrames=fade->elapsedFrames; fade->elapsedFrames=previousFrames+1;
        if (previousFrames>=fade->durationFrames) {
            lbl_80346EB4=0; effFadeWipeOverlayTaskHandle=0; task->unk18|=0x40;
        }
    } else if (effFadeWipeOverlayTaskHandle!=0) {
        task=effFadeWipeOverlayTaskHandle; lbl_80346EB4=0; effFadeWipeOverlayTaskHandle=0; task->unk18|=0x40;
    }
}

void effFadeWipeOverlayTask(UnkTask *task)
{
    effFadeWipeOverlayTaskHandle=task;
    if (task->unk18&0x20) { lbl_80346EB4=0; effFadeWipeOverlayTaskHandle=0; task->unk18|=0x40; }
}
void effFadeWipeResetOverlay(void) { effFadeWipeOverlayTaskHandle=0; lbl_80346EB4=0; }
s32 effLightLocusCleanupNoOp(void) { return 1; }
