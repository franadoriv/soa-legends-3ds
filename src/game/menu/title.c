#include "game/menu/title.h"

#pragma dont_inline on

typedef struct titleModeStateView { u32 unk0,unk4,unk8; s32 mode; } titleModeStateView;
typedef struct titlePadStateView { u32 unk0,unk4,pressedButtons; } titlePadStateView;
typedef struct titleScriptFlagsView { u8 unk0[0x88]; u32 unk88; } titleScriptFlagsView;
typedef struct titleCameraView {
    f32 positionX,positionY,positionZ,targetOrDirectionX,targetOrDirectionY,targetOrDirectionZ; u16 roll,fov; s32 viewMode;
} titleCameraView;
typedef struct titleColorVertex { f32 x,y,z; u32 color; } titleColorVertex;
typedef struct titleBackdropDurations { u32 frames[5]; } titleBackdropDurations;
typedef struct titleBackdropConstantSet { titleBackdropDurations holdDurations; titleMaterial materials[3]; } titleBackdropConstantSet;
typedef struct titleResourcePathSet { char stream[16],models[20],sprites[20],soundBank[20]; } titleResourcePathSet;

extern titleModeStateView lbl_80311AD4;
extern titlePadStateView *lbl_80311A60[];
extern titleScriptFlagsView lbl_80310B3C;
extern titleCameraView lbl_803119E0;
extern u8 lbl_8030A794[];
__declspec(section ".sdata2") extern const f32 titleClipFarAndZero[2];
extern s32 lbl_803475D4,lbl_80347508,lbl_80346E48;
extern f32 lbl_80346788,lbl_8034678C;
extern void cardPollForSaveFile(void),drawClearDefaultFlags(void),titleCreateLoadMenuTask(void),taskUpdateAll(void);
extern s32 titleGetLoadMenuResult(void),cardCheckDialogUpdate(void);
extern void mainSetMode(s32),mainResetPlayTime(void),mapPrepareWarpByName(const char *);
extern void fadeInitTasks(void),fadeSetTransparent(void),fadeSetOpaque(void),fadeRequestTaskStop(void);
extern void fadeStartOut(f32),fadeStartIn(f32);
extern void scptClearSavedVariables(void),partyInitNewGameState(void),scptSetSystemVar15(s32),cardCheckDialogInit(void);
extern void *memZeroFill(void *,u32),*fn_801E1C7C(u32);
#ifdef PORT_GUEST
/* the port's bottom screen is lit only while a game is played (port/host/bottom_map.c) */
extern void port_game_begun(s32 begun);
#define PORT_GAME_BEGUN(begun) port_game_begun(begun)
#include "port_naval.h"
/* past the console's own modes: "Naval Battles" (port/guest/naval/naval_screen.c), opened and shown */
enum { NAVAL_MODE_OPEN = 19, NAVAL_MODE_SHOWN = 20 };
#else
#define PORT_GAME_BEGUN(begun) ((void)0)
#endif
extern void memFree(void *),padSetStartZMirroring(s32);
extern void *memset(void *,s32,u32);
extern void animStepLinearTween(titleTween *);
extern void animInitTween4(titleTween *,s32,s32,f32,f32,f32,f32,f32,f32,f32,f32);
extern void animInitLinear(titleTween *,s32,u16,f32,f32);
extern void spriteDrawImageTilesWithAngleUnits(titleImage *,s32,s32,void *,f32,f32,f32,f32,f32,f32);
extern void sndStopHandle(u32),sndFadeOutHandle(u32,s32),sndStartPreparedStream(u32);
extern s32 sndIsHandleActive(u32);
extern u32 sndPrepareDspStreamPairEx(s32,u32,s32,s32,s32,s32,const char *,u32);
extern u32 OSGetTick(void),sndPlaySequence(s32,s32,s32);
extern void titleCloseMenu(void),titleCreateMenuTask(void);
extern s8 titleGetMenuResult(void);
extern void njControl3D(u32),cameraApplyView(titleCameraView *);
extern void njPushMatrixEx(void),fn_80286EE8(void),fn_8028B498(void),fn_8028BAC8(void),njPopMatrixEx(void);
extern void njTranslate(void *,f32,f32,f32),njRotateXYZ(void *,s32,s32,s32),njScale(void *,f32,f32,f32);
extern void fn_80299040(void *),fn_80287B38(void *),njSetConstantAttr(u32,u32);
extern void njColorBlendingMode(s32,s32),njSetConstantMaterial(titleMaterial *);
extern s32 dvdGetMediaChangeLatch(void);
extern void dvdClearMediaChangeLatch(void),fn_802A75C8(f32,f32,f32),fn_802A75B0(f32,f32),fn_802A7598(f32,f32,f32);
extern void fn_80296EEC(s32,s32,s32),texListRelease(void *,s32);
extern titleModelBundle *mldLoadFileRetainTextureData(const char *);
extern titleTextureResource *mldLoadFile(const char *);
extern void texLoadTexList(void *),screenSetupProjectionFov(void),sndLoadBank(const char *),memdrvResetSavePresencePoll(void);
extern void memFreeAllField(void),drawSetDefaultFlags(s32),memdrvUnmountBothCards(void);
extern void fn_80290ED4(titleColorVertex *,s32,s32);
extern void drawStatePush(titleDrawState *),drawStatePop(titleDrawState *);
extern void fn_80296ED4(s32),drawStateInit(s32,titleDrawState *);
extern s32 aramPreloadFilesStep(s32 *),fontUpdateAfntLoad(void),fontIsAfntReady(void);
extern void njSetBackColor(u32,u32,u32),taskInitCompactRootList(void),texResetTextureStorage(s32),cameraInitDefaults(void),lightInitDefaults(void);
extern void fn_8028BB90(titleCameraView *),njClipZ(f32,f32),textResetDrawStateAndQueue(void);

/* [V] Owned tables are expressed as typed C values and resource paths. */
__declspec(section ".rodata") const titleBackdropConstantSet titleBackdropConstants={{{0,780,240,780,270}},{{0,0,0,0},{0,0,0,0},{0,0,0,0}}};
const char titleNewGameScriptPath[]="ME201A.sct";
const titleResourcePathSet titleResourcePaths={"/sound/m02s.p16","/title/title0.mld","/title/ts900000.mld","/sound/m5000000.mlt"};
const char titleMe297aScriptPath[]="ME297A.SCT",titleOpeningScriptPath[]="ME299A.SCT";
const char titleSplashAtlasPath[]="/title/ts900026.mld",titleWarningTexturePath[]="/title/warning.mld";
titleUvRect titleSpriteUvRects[13]={{0x00000000,0.00499999989f,0.0149999997f,0.60799998f,0.527999997f},{0x00000000,0.208000004f,0.54400003f,0.451999992f,0.611999989f},{0x00000000,0.177000001f,0.680999994f,0.462000012f,0.763000011f},{0x00000000,0.321999997f,0.813000023f,0.609000027f,0.866999984f},{0x00000000,0.023f,0.535000026f,0.153999999f,0.606999993f},{0x00000000,0.521000028f,0.694999993f,0.566999972f,0.765999973f},{0x00000000,0.521000028f,0.694999993f,0.566999972f,0.765999973f},{0x00000000,0.521000028f,0.694999993f,0.566999972f,0.765999973f},{0x00000000,0.167999998f,0.800999999f,0.305000007f,0.875f},{0x00000000,0.023f,0.611000001f,0.156000003f,0.680000007f},{0x00000000,0.167999998f,0.800999999f,0.305000007f,0.875f},{0x00000000,0.0140000004f,0.684000015f,0.165999994f,0.762000024f},{0x00000000,0.361000001f,0.888999999f,0.566999972f,0.943000019f}};
titleSingleImage titleLogoImage={{0x00000000,0x00000000,0x00000000,618.0f,263.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U},{titleSpriteUvRects,&titleLogoImage.quad,0x00000001,618.0f,263.0f,8.0f,30.0f}};
titleSingleImage lbl_802F8BCC={{0x00000001,0x00000000,0x00000000,250.0f,35.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U},{titleSpriteUvRects,&lbl_802F8BCC.quad,0x00000001,250.0f,35.0f,216.0f,261.0f}};
titleImageQuad titlePressStartQuad={0x00000002,0x00000000,0x00000000,292.0f,42.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U};
titleImage titlePressStartImage={titleSpriteUvRects,&titlePressStartQuad,0x00000001,292.0f,42.0f,180.0f,323.0f};
titleSingleImage titleCopyrightImage={{0x00000003,0x00000000,0x00000000,294.0f,28.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U},{titleSpriteUvRects,&titleCopyrightImage.quad,0x00000001,294.0f,28.0f,334.0f,416.0f}};
titleImageQuad titleNewGameQuad={0x00000004,0x00000000,0x00000000,134.0f,37.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U};
titleImage titleNewGameImage={titleSpriteUvRects,&titleNewGameQuad,0x00000001,134.0f,37.0f,258.0f,297.0f};
titleImageQuad titleNewGameCursorQuad={0x00000005,0x00000000,0x00000000,48.0f,36.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U};
titleImage titleNewGameCursorImage={titleSpriteUvRects,&titleNewGameCursorQuad,0x00000001,48.0f,36.0f,202.0f,295.0f};
titleImageQuad titleContinueCursorQuad={0x00000006,0x00000000,0x00000000,48.0f,36.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U};
titleImage titleContinueCursorImage={titleSpriteUvRects,&titleContinueCursorQuad,0x00000001,48.0f,36.0f,202.0f,335.0f};
titleSingleImage lbl_802F8DAC={{0x00000007,0x00000000,0x00000000,48.0f,36.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U},{titleSpriteUvRects,&lbl_802F8DAC.quad,0x00000001,48.0f,36.0f,202.0f,373.0f}};
titleSingleImage lbl_802F8DFC={{0x00000008,0x00000000,0x00000000,140.0f,38.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U},{titleSpriteUvRects,&lbl_802F8DFC.quad,0x00000001,140.0f,38.0f,258.0f,335.0f}};
titleImageQuad titleContinueQuad={0x00000009,0x00000000,0x00000000,136.0f,35.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U};
titleImage titleContinueImage={titleSpriteUvRects,&titleContinueQuad,0x00000001,136.0f,35.0f,255.0f,337.0f};
titleSingleImage lbl_802F8E9C={{0x0000000A,0x00000000,0x00000000,140.0f,76.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U},{titleSpriteUvRects,&lbl_802F8E9C.quad,0x00000001,140.0f,76.0f,161.0f,554.0f}};
titleSingleImage lbl_802F8EEC={{0x0000000B,0x00000000,0x00000000,156.0f,40.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U},{titleSpriteUvRects,&lbl_802F8EEC.quad,0x00000001,156.0f,40.0f,257.0f,371.0f}};
titleSingleImage titleLicenseImage={{0x0000000C,0x00000000,0x00000000,211.0f,28.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U},{titleSpriteUvRects,&titleLicenseImage.quad,0x00000001,211.0f,28.0f,419.0f,396.0f}};
titleUvRect titleSplashUvRects[2]={{0x00000000,0.0219999999f,0.0379999988f,0.361000001f,0.363999993f},{0x00000000,0.414000005f,0.0f,0.962000012f,1.0f}};
titleImageQuad titleFirstSplashQuad={0x00000000,0x00000000,0x00000000,348.0f,167.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U};
titleImage titleFirstSplashImage={titleSplashUvRects,&titleFirstSplashQuad,0x00000001,348.0f,167.0f,148.0f,142.0f};
titleImageQuad titleSecondSplashQuad={0x00000001,0x00000000,0x00000000,561.0f,512.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U};
titleImage titleSecondSplashImage={titleSplashUvRects,&titleSecondSplashQuad,0x00000001,561.0f,512.0f,45.0f,-32.0f};
titleUvRect lbl_802F9054={0x00000000,0.0f,0.0f,0.625f,0.469000012f};
titleSingleImage lbl_802F9068={{0x00000000,0x00000000,0x00000000,640.0f,480.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U},{&lbl_802F9054,&lbl_802F9068.quad,0x00000001,640.0f,480.0f,0.0f,0.0f}};
titleUvRect lbl_802F90B8={0x00000000,0.0f,0.0f,0.625f,0.469000012f};
titleSingleImage lbl_802F90CC={{0x00000000,0x00000000,0x00000000,640.0f,480.0f,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U,0xFFFFFFFFU,0x00000000U},{&lbl_802F90B8,&lbl_802F90CC.quad,0x00000001,640.0f,480.0f,0.0f,0.0f}};
titleColorVertex titleSplashBackdropVertices[4]={{0.0f,0.0f,90.0f,0x00FFFFFFU},{0.0f,480.0f,90.0f,0x00FFFFFFU},{640.0f,0.0f,90.0f,0x00FFFFFFU},{640.0f,480.0f,90.0f,0x00FFFFFFU}};
titleLightPreset titleBackdropLightPresets[4]={{1.0f,1.0f,1.0f,1.0f,1.0f},{1.0f,0.9f,0.5f,0.3f,1.0f},{0.6f,0.7f,0.6f,1.0f,0.572f},{0.8f,1.0f,0.8f,0.7f,0.8f}};
void (*titleModeHandlers[19])(void)={titleInitRenderState,titleSelectEntryMode,titleInitSplashScreens,titleUpdateFirstSplash,titleUpdateSecondSplash,titleFinishSplashScreens,titleReleaseSplashScreens,titleStartOpeningScript,titleStartMe297aScript,titleModeInit,titleUpdateIntro,titleUpdatePressStart,titleUpdateMenu,titleUpdateFadeOut,titleInitNewGame,titleUpdateNewGameCardCheck,titleInitLoadGame,titleUpdateLoadGame,titleModeIdle};
titleDrawState titleSplashDrawState;
s32 lbl_80347818,titleOpeningScriptCounter,titleFadeState;
u32 titleFadeTimer;
s32 titleAramPreloadState,titleReturnFromOpening,titleRestartSplashRequested;
u32 titleStreamHandle,titleStartSoundHandle;
s32 lbl_8034783C;
u32 titleStreamElapsedMilliseconds,titleStreamStartTick;
s32 titleLoadGameResult;
titleSceneWork *titleWork;
titleTextureResource *titleWarningTextures,*titleScreenTextures;
struct { s32 previousMode; u32 unk4; } titleModeHistory;

#define W titleWork
#define MODE lbl_80311AD4.mode
#define RENDER(resource) ((resource)->textureData->textures)
#define READY() (titleStreamElapsedMilliseconds>0x1686BU ? sndIsHandleActive(titleStreamHandle) : 1)
#define START_AUDIO_PATH(path) do { titleStreamHandle=sndPrepareDspStreamPairEx(1,0xAC44,2,0,0,0,path,0x3C000); if (titleStreamHandle!=0) sndStartPreparedStream(titleStreamHandle); else lbl_8034783C=-1; } while (0)
#define START_AUDIO() START_AUDIO_PATH(titleResourcePaths.stream)
#define UPDATE_AUDIO() do { titleStreamElapsedMilliseconds=(OSGetTick()-titleStreamStartTick)/((*(volatile u32 *)0x800000F8>>2)/1000); if (titleStreamElapsedMilliseconds<0x1686BU && titleStreamElapsedMilliseconds>1000 && !sndIsHandleActive(titleStreamHandle)) { titleStreamStartTick=OSGetTick(); titleStreamElapsedMilliseconds=0; START_AUDIO(); } } while (0)
#define OPEN_TRANSITION() do { MODE=13; fadeSetTransparent(); fadeStartOut(15.0f); titleFadeState=3; titleFadeTimer=0; taskUpdateAll(); if (READY()) sndFadeOutHandle(titleStreamHandle,26); } while (0)
#define DRAW_TITLE(work) do { spriteDrawImageTilesWithAngleUnits(&titleLogoImage.image,0,0,RENDER(W->spriteTextures),1.0f,1.0f,99.99f,0.0f,1.0f,(work)->opacityTweens[0].value0); spriteDrawImageTilesWithAngleUnits(&titleCopyrightImage.image,0,0,RENDER(W->spriteTextures),1.0f,1.0f,100.04f,0.0f,1.0f,(work)->opacityTweens[4].value0); spriteDrawImageTilesWithAngleUnits(&titleLicenseImage.image,0,0,RENDER(W->spriteTextures),1.0f,1.0f,100.090004f,0.0f,1.0f,(work)->opacityTweens[4].value0); } while (0)

void titleUpdateMode(void)
{
    if (MODE>=9 && MODE<=13) cardPollForSaveFile();
    if (MODE<=13) PORT_GAME_BEGUN(0); /* the splash screens, the title and its menu: no game played */
    if (titleModeHistory.previousMode!=MODE) lbl_80347818=0;
    titleModeHistory.previousMode=MODE;
#ifdef PORT_GUEST
    if (MODE==NAVAL_MODE_OPEN) {
        sndLoadBank(titleResourcePaths.soundBank);
        navalMenuOpen(titleResourcePaths.stream); MODE=NAVAL_MODE_SHOWN;
    }
    if (MODE==NAVAL_MODE_SHOWN) {
        switch (navalMenuUpdate()) {
        case 1: MODE=9; break;
        case 2: MODE=18; PORT_GAME_BEGUN(1); break;
        }
        return;
    }
#endif
    titleModeHandlers[MODE]();
}

void titleResetModeState(void)
{
    titleModeHistory.previousMode=-1; lbl_80347818=0; titleOpeningScriptCounter=0; titleReturnFromOpening=0;
    drawClearDefaultFlags();
}

/* [V] The reference function consists solely of blr. */
void titleModeIdle(void) {}

void titleUpdateLoadGame(void)
{
    titleLoadGameResult=titleGetLoadMenuResult();
    if (titleLoadGameResult!=-1) {
        if (titleLoadGameResult==1) MODE=9;
        else { MODE=18; mainSetMode(6); PORT_GAME_BEGUN(1); }
        taskUpdateAll(); taskUpdateAll();
    }
    taskUpdateAll();
}

void titleInitLoadGame(void)
{
    titleCreateLoadMenuTask(); taskUpdateAll(); MODE=17;
}

/* NON_MATCHING: titleUpdateNewGameCardCheck - the compiler removes one unreachable branch from the two-case switch */
void titleUpdateNewGameCardCheck(void)
{
    switch (cardCheckDialogUpdate()) {
    case 0: mainResetPlayTime(); mapPrepareWarpByName(titleNewGameScriptPath); mainSetMode(6); PORT_GAME_BEGUN(1); break;
    default: break;
    case 1: fadeInitTasks(); MODE=2; break;
    }
    taskUpdateAll();
}

void titleInitNewGame(void)
{
    scptClearSavedVariables(); partyInitNewGameState(); memZeroFill(lbl_8030A794,0xCC0);
    scptSetSystemVar15(0); lbl_803475D4=1; lbl_80310B3C.unk88|=0x20;
    cardCheckDialogInit(); MODE=15;
}

/* NON_MATCHING: titleUpdateFadeOut - draw-table base allocation, member-address formation and exit-branch layout differ */
void titleUpdateFadeOut(void)
{
    s32 animationIndex; titleSceneWork *work;
    titleDrawBackdrop(); animationIndex=0; work=W;
    do { animStepLinearTween(&W->opacityTweens[animationIndex]); ++animationIndex; } while (animationIndex<5);
    DRAW_TITLE(work);
    if (titleStepTimedFade(&titleFadeState,&titleFadeTimer,0)) {
        sndStopHandle(titleStreamHandle); titleReleaseResources();
        switch (W->menuResult) {
        case 0x77: MODE=2; break;
        case 1: padSetStartZMirroring(1); MODE=16; break;
#ifdef PORT_GUEST
        case 2: MODE=NAVAL_MODE_OPEN; break;
#endif
        default: padSetStartZMirroring(1); MODE=14; break;
        }
    }
}

/* NON_MATCHING: titleUpdateMenu - repeated draw-table member addresses and saved-work/loop register allocation differ */
void titleUpdateMenu(void)
{
    s32 animationIndex; titleSceneWork *work; s8 result;
    titleDrawBackdrop(); animationIndex=0; work=W;
    do { animStepLinearTween(&W->opacityTweens[animationIndex]); ++animationIndex; } while (animationIndex<5);
    DRAW_TITLE(work); taskUpdateAll();
    if (!READY()) {
        OPEN_TRANSITION(); titleCloseMenu();
        taskUpdateAll(); taskUpdateAll(); taskUpdateAll(); W->menuResult=0x77;
    } else {
        UPDATE_AUDIO();
        result=titleGetMenuResult(); W->menuResult=result;
        if (result>=0) { OPEN_TRANSITION(); }
        else if (W->menuResult==-2) W->unk10C=0;
    }
}

/* NON_MATCHING: titleUpdatePressStart - repeated draw-table member addresses and saved-work/loop register allocation differ */
void titleUpdatePressStart(void)
{
    s32 animationIndex; titleSceneWork *work;
    titleDrawBackdrop(); animationIndex=0; work=W;
    do { animStepLinearTween(&W->opacityTweens[animationIndex]); ++animationIndex; } while (animationIndex<5);
    DRAW_TITLE(work); titleUpdatePressStartAnimation();
    if (!READY()) { OPEN_TRANSITION(); W->menuResult=0x77; }
    else {
        if (lbl_80311A60[0]->pressedButtons&0x1000) {
            MODE=12; titleCreateMenuTask(); titleStartSoundHandle=sndPlaySequence(14,5,1);
        }
    }
    UPDATE_AUDIO();
    taskUpdateAll();
}

/* NON_MATCHING: titleUpdateIntro - repeated draw-table member addresses and saved-work/loop register allocation differ */
void titleUpdateIntro(void)
{
    s32 animationIndex; titleSceneWork *work;
    titleDrawBackdrop(); animationIndex=0; work=W;
    do { animStepLinearTween(&W->opacityTweens[animationIndex]); ++animationIndex; } while (animationIndex<5);
    DRAW_TITLE(work);
    if (titleUpdatePressStartAnimation()) MODE=11;
    UPDATE_AUDIO(); taskUpdateAll();
}

#define SKIP_ANIMATION(index) do { if (W->opacityTweens[index].flags&1) W->opacityTweens[index].flags|=0x80; } while (0)
/* NON_MATCHING: titleUpdatePressStartAnimation - busy-counter registers and animation-argument address scheduling differ */
s32 titleUpdatePressStartAnimation(void)
{
    s32 finished=0,activeAnimations;
    titlePressStartImage.x=172.0f;
    spriteDrawImageTilesWithAngleUnits(&titlePressStartImage,0,0,RENDER(W->spriteTextures),1.0f,1.0f,99.99f,0.0f,1.0f,W->opacityTweens[2].value0);
    if (lbl_80311A60[0]->pressedButtons&0x1000) {
        SKIP_ANIMATION(0); SKIP_ANIMATION(1); SKIP_ANIMATION(2); SKIP_ANIMATION(3); SKIP_ANIMATION(4);
    }
    activeAnimations=0;
    if (W->opacityTweens[0].flags&1) activeAnimations++;
    if (W->opacityTweens[1].flags&1) activeAnimations++;
    if (W->opacityTweens[2].flags&1) activeAnimations++;
    if (W->opacityTweens[3].flags&1) activeAnimations++;
    if (W->opacityTweens[4].flags&1) activeAnimations++;
    if (activeAnimations==0) {
        animInitLinear(&W->opacityTweens[2],30,20,1.0f,0.0f);
        W->opacityTweens[2].flags|=6; finished=1;
    }
    return finished;
}

f32 titleDrawSpriteAndAdvanceDepth(titleImage *image,s32 flags,s32 blendMode,f32 depth,f32 angle,f32 brightness,f32 alpha)
{
    spriteDrawImageTilesWithAngleUnits(image,flags,blendMode,RENDER(W->spriteTextures),1.0f,1.0f,depth,angle,brightness,alpha);
    return 0.05f+depth;
}

/* NON_MATCHING: titleDrawBackdrop - floating-add operand order still differs after the timed permuter and three source-shape probes */
void titleDrawBackdrop(void)
{
    titleMaterial cloudMaterial=titleBackdropConstants.materials[0];
    titleMaterial skyMaterial=titleBackdropConstants.materials[1];
    titleMaterial crossfadeMaterial=titleBackdropConstants.materials[2];
    titleTween *animation;
    titleModelRecord *model;
    titleModelData *modelData;
    void *textures,*object; s32 layerIndex;
    titleUpdateBackdropCrossfade(W); njControl3D(0xB28);
    lbl_803119E0.positionX=0.0f; lbl_803119E0.positionY=-15.63f; lbl_803119E0.positionZ=584.51f;
    lbl_803119E0.targetOrDirectionX=0.0f; lbl_803119E0.targetOrDirectionY=-6.0f; lbl_803119E0.targetOrDirectionZ=1.0f;
    cameraApplyView(&lbl_803119E0);
    for (layerIndex=1;layerIndex>=0;layerIndex--) {
        njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
        model=&W->modelBundle->models[W->skyModelIndices[layerIndex]];
        textures=model->modelList->data->textures; object=model->modelList->data->objectChunk->object;
        fn_8028BAC8();
        njTranslate(0,model->position.x,model->position.y,model->position.z+1.0f);
        fn_80299040(textures);
        if (layerIndex==W->crossfadeLayer) {
            njSetConstantAttr(-1,0x900); njColorBlendingMode(0,10); njColorBlendingMode(1,10);
            crossfadeMaterial.alpha=W->crossfadeAlpha; njSetConstantMaterial(&crossfadeMaterial);
        } else {
            njSetConstantAttr(-0x801,0x100); njColorBlendingMode(0,8); njColorBlendingMode(1,6); njSetConstantMaterial(&skyMaterial);
        }
        fn_80287B38(object); njPopMatrixEx();
    }
    njSetConstantAttr(-0x101,0x800); njSetConstantMaterial(&cloudMaterial); njColorBlendingMode(0,8); njColorBlendingMode(1,6);
    W->cloudTransforms[0].position.z+=1.0f; W->cloudTransforms[1].position.z+=1.0f; W->cloudTransforms[2].position.z+=1.0f;
    if (dvdGetMediaChangeLatch()!=0) {
        W->cloudTransforms[0].position.z=-700.0f; W->cloudTransforms[1].position.z=-3100.0f; W->cloudTransforms[2].position.z=-5500.0f; dvdClearMediaChangeLatch();
    }
    animation=W->lightTweens; animStepLinearTween(animation);
    W->ambientIntensity=animation->value0; W->lightRed=animation->value1; W->lightGreen=animation->value2; W->lightBlue=animation->value3;
    animStepLinearTween(animation+1); W->diffuseIntensity=animation[1].value0;
    fn_802A75C8(W->lightDirectionX,W->lightDirectionY,W->lightDirectionZ);
    fn_802A75B0(W->diffuseIntensity,W->ambientIntensity); fn_802A7598(W->lightRed,W->lightGreen,W->lightBlue);
    lbl_803119E0.positionX=0.0f; lbl_803119E0.positionY=-113.63f; lbl_803119E0.positionZ=376.51f;
    lbl_803119E0.targetOrDirectionX=0.0f; lbl_803119E0.targetOrDirectionY=29.03f; lbl_803119E0.targetOrDirectionZ=-574.0f;
    lbl_803119E0.fov=0x2AAA; lbl_803119E0.viewMode=2; cameraApplyView(&lbl_803119E0);
    fn_80296EEC(1,7,0); njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
    model=W->modelBundle->models;
    /* [V] The model pointer is unchanged across all three transforms. */
    for (layerIndex=0;layerIndex<3;layerIndex++) {
        fn_8028BAC8();
        njTranslate(0,W->cloudTransforms[layerIndex].position.x,W->cloudTransforms[layerIndex].position.y,W->cloudTransforms[layerIndex].position.z);
        njRotateXYZ(0,(s32)W->cloudTransforms[layerIndex].angles.x,(s32)W->cloudTransforms[layerIndex].angles.y,(s32)W->cloudTransforms[layerIndex].angles.z);
        njScale(0,1.0f,1.0f,1.0f);
        modelData=model->modelList->data; object=modelData->objectChunk->object;
        fn_80299040(modelData->textures); fn_80287B38(object);
    }
    njPopMatrixEx(); fn_80296EEC(1,3,1);
}

/* NON_MATCHING: titleUpdateBackdropCrossfade - duration-copy loads are interleaved with the prologue stores */
void titleUpdateBackdropCrossfade(titleSceneWork *work)
{
    titleBackdropDurations durations;
    titleTween *animation; u8 presetIndex;
    durations=titleBackdropConstants.holdDurations;
    switch ((s32)work->crossfadeState) {
    case 0:
        if ((u32)(s32)work->skyHoldFrames<durations.frames[work->skyModelIndices[1]]) work->skyHoldFrames++;
        else {
            work->crossfadeAlpha=0.0f; work->skyModelIndices[0]=work->skyModelIndices[1];
            if (work->skyModelIndices[1]<4) work->skyModelIndices[1]++; else work->skyModelIndices[1]=1;
            work->skyHoldFrames=0; work->crossfadeState=1;
            presetIndex=(u8)(work->skyModelIndices[1]-1); animation=work->lightTweens;
            animInitTween4(animation,200,10,animation->value0,animation->value1,animation->value2,animation->value3,
                titleBackdropLightPresets[presetIndex].ambientIntensity,titleBackdropLightPresets[presetIndex].red,titleBackdropLightPresets[presetIndex].green,titleBackdropLightPresets[presetIndex].blue);
            animInitLinear(animation+1,260,30,animation[1].value0,titleBackdropLightPresets[presetIndex].diffuseIntensity);
        }
        break;
    case 1: if (work->crossfadeAlpha>-1.0f) work->crossfadeAlpha-=0.005f; else work->crossfadeState=0; break;
    default: work->crossfadeState=0; break;
    }
}

void titleReleaseResources(void)
{
    u16 modelIndex;
    taskUpdateAll(); taskUpdateAll(); taskUpdateAll();
    if (W->spriteTextures!=0) { texListRelease(RENDER(W->spriteTextures),1); memFree(W->spriteTextures); W->spriteTextures=0; }
    for (modelIndex=0;modelIndex<5;modelIndex++) texListRelease(W->modelBundle->models[modelIndex].modelList->data->textures,1);
    memFree(W->modelBundle); W->modelBundle=0; fadeRequestTaskStop();
    taskUpdateAll(); taskUpdateAll(); taskUpdateAll(); taskUpdateAll(); taskUpdateAll(); taskUpdateAll();
}

void titleModeInit(void)
{
    /* [V] Path offsets from the original .rodata base agree in both objects. */
    const char *resourcePool=(const char *)&titleBackdropConstants;
    titleTween *animation; s32 modelIndex;
    padSetStartZMirroring(0); titleStreamElapsedMilliseconds=0; titleStreamStartTick=OSGetTick();
    fadeInitTasks(); fadeSetTransparent(); fadeSetOpaque(); fadeStartIn(15.0f); taskUpdateAll();
    W=fn_801E1C7C(sizeof(*W)); W->unk2=0; memset(&W->crossfadeState,0,0x34);
    W->modelBundle=mldLoadFileRetainTextureData(resourcePool+0x60);
    modelIndex=0; do { texLoadTexList(W->modelBundle->models[modelIndex].modelList->data->textures); ++modelIndex; } while (modelIndex<5);
    memset(W->cloudTransforms,0,0x8C); memset(&W->crossfadeState,0,0x34); memset(W->opacityTweens,0,0x230);
    W->cloudTransforms[0].position.z=-700.0f; W->cloudTransforms[1].position.z=-3100.0f; W->cloudTransforms[2].position.z=-5500.0f;
    W->unk38=1; if (W->unk38<0 || W->unk38>4) W->unk38=1;
    W->crossfadeLayer=0; W->skyModelIndices[0]=4; W->skyModelIndices[1]=1; W->crossfadeAlpha=-1.0f; W->unk108=0; W->unk10C=0;
    animation=W->lightTweens;
    animInitTween4(animation,1,0,1.0f,0.0f,0.0f,0.0f,titleBackdropLightPresets[0].ambientIntensity,titleBackdropLightPresets[0].red,titleBackdropLightPresets[0].green,titleBackdropLightPresets[0].blue);
    animStepLinearTween(animation); W->ambientIntensity=animation->value0; W->lightRed=animation->value1; W->lightGreen=animation->value2; W->lightBlue=animation->value3;
    W->unkF0=W->unkEC=W->unkE8=1.0f;
    animInitLinear(animation+1,1,0,1.0f,titleBackdropLightPresets[0].diffuseIntensity);
    animStepLinearTween(animation+1); W->diffuseIntensity=animation[1].value0;
    W->lightDirectionX=0.0f; W->lightDirectionY=0.0f; W->lightDirectionZ=1.0f;
    W->unk8=1.0f; W->unkC=1; W->unk10=1.0f; W->unk14=0; W->unk34=0.0f; W->menuResult=-1;
    W->unk110=0xFF; W->unk110&=~2; W->skyHoldFrames=0; W->crossfadeState=0;
    animInitLinear(&W->opacityTweens[0],60,180,0.0f,1.0f);
    animInitLinear(&W->opacityTweens[1],60,300,0.0f,1.0f);
    animInitLinear(&W->opacityTweens[2],60,360,0.0f,1.0f);
    animInitLinear(&W->opacityTweens[3],60,300,0.0f,1.0f);
    animInitLinear(&W->opacityTweens[4],60,300,0.0f,1.0f);
    screenSetupProjectionFov(); W->spriteTextures=mldLoadFile(resourcePool+0x74); texLoadTexList(RENDER(W->spriteTextures));
    sndLoadBank(resourcePool+0x88); START_AUDIO_PATH(resourcePool+0x50); memdrvResetSavePresencePoll(); MODE=10;
}

void titleStartMe297aScript(void)
{
    titleReturnFromOpening=1; mapPrepareWarpByName(titleMe297aScriptPath); mainSetMode(6); memFreeAllField(); dvdClearMediaChangeLatch();
}

void titleStartOpeningScript(void)
{
    titleReturnFromOpening=1; mapPrepareWarpByName(titleOpeningScriptPath); mainSetMode(6); drawSetDefaultFlags(0x5000); memFreeAllField(); dvdClearMediaChangeLatch();
}

void titleReleaseSplashScreens(void)
{
    s32 mode;
    texListRelease(RENDER(titleScreenTextures),1); memFree(titleScreenTextures); titleScreenTextures=0;
    texListRelease(RENDER(titleWarningTextures),1); memFree(titleWarningTextures); titleWarningTextures=0;
    memdrvUnmountBothCards(); mode=(titleOpeningScriptCounter++&1)+7; MODE=mode;
}

void titleFinishSplashScreens(void)
{
    MODE=6; titleFadeState=0; titleFadeTimer=0;
}

void titleUpdateSecondSplash(void)
{
    s32 preloadDone;
    fn_80290ED4(titleSplashBackdropVertices,4,0); drawStatePush(&titleSplashDrawState); fn_80296ED4(0x2000);
    titleSecondSplashImage.x=37.0f;
    spriteDrawImageTilesWithAngleUnits(&titleSecondSplashImage,0,0,RENDER(titleScreenTextures),1.1f,1.0f,-1000.0f,0.0f,1.0f,1.0f);
    drawStatePop(&titleSplashDrawState); preloadDone=aramPreloadFilesStep(&titleAramPreloadState);
    if (titleStepTimedFade(&titleFadeState,&titleFadeTimer,150) && preloadDone) { MODE=5; titleFadeState=0; titleFadeTimer=0; }
}

void titleUpdateFirstSplash(void)
{
    s32 fontLoaded;
    fn_80290ED4(titleSplashBackdropVertices,4,0); drawStatePush(&titleSplashDrawState); fn_80296ED4(0x2000);
    titleFirstSplashImage.x=140.0f;
    spriteDrawImageTilesWithAngleUnits(&titleFirstSplashImage,0,0,RENDER(titleScreenTextures),1.1f,1.0f,-1000.0f,0.0f,1.0f,1.0f);
    drawStatePop(&titleSplashDrawState); fontLoaded=fontUpdateAfntLoad();
    if (titleStepTimedFade(&titleFadeState,&titleFadeTimer,150) && fontLoaded) { MODE=4; titleFadeState=0; titleFadeTimer=0; }
}

void titleInitSplashScreens(void)
{
    titleScreenTextures=mldLoadFile(titleSplashAtlasPath); texLoadTexList(RENDER(titleScreenTextures));
    titleWarningTextures=mldLoadFile(titleWarningTexturePath); texLoadTexList(RENDER(titleWarningTextures));
    njSetBackColor(0xFF000000,0xFF000000,0xFF000000); fadeInitTasks(); fadeSetTransparent();
    MODE=3; titleFadeState=0; titleFadeTimer=0;
}

void titleSelectEntryMode(void)
{
    s32 mode;
    drawClearDefaultFlags();
    if (titleRestartSplashRequested) { titleRestartSplashRequested=0; MODE=2; titleOpeningScriptCounter=0; }
    else if (!fontIsAfntReady()) MODE=2;
#ifdef PORT_GUEST
    else if (port_naval_returns()) { titleReturnFromOpening=0; memdrvUnmountBothCards(); MODE=NAVAL_MODE_OPEN; }
#endif
    else if (titleReturnFromOpening) { titleReturnFromOpening=0; MODE=9; drawClearDefaultFlags(); }
    else { memdrvUnmountBothCards(); mode=(titleOpeningScriptCounter++&1)+7; MODE=mode; }
}

void titleInitRenderState(void)
{
    memFreeAllField(); taskInitCompactRootList(); texResetTextureStorage(0x400); cameraInitDefaults(); lightInitDefaults();
    njSetBackColor(0xFF000000,0xFF000000,0xFF000000); fn_8028BB90(&lbl_803119E0);
    lbl_80346788=-1.0f; lbl_8034678C=titleClipFarAndZero[0]; njClipZ(-1.0f,titleClipFarAndZero[0]);
    drawStateInit(1,&titleSplashDrawState); textResetDrawStateAndQueue(); if (lbl_80346E48==1) lbl_80346E48=0;
    MODE=1;
}

s32 titleStepTimedFade(s32 *state,u32 *timer,u32 delay)
{
    s32 transitionDone=0;
    switch (*state) {
    case 0: ++*state; fadeSetOpaque(); fadeStartIn(15.0f); break;
    case 1: if (lbl_80347508!=1) ++*state; break;
    case 2: ++*timer; if (*timer>delay) { ++*state; fadeStartOut(15.0f); } break;
    case 3: if (lbl_80347508!=1) transitionDone=1; break;
    }
    taskUpdateAll(); return transitionDone;
}

__declspec(section ".sdata2") const f32 titleClipFarAndZero[2]={-65535.0f,0.0f};
