#include "game/battle/b_mode.h"
#include "game/system/pad_button_repeat.h"
#include "game/system/main.h"

#pragma readonly_strings on

extern s32 lbl_80346A80, lbl_80346A8C, lbl_80346A90, lbl_80346A94;
extern f32 lbl_80346A84, lbl_80346A88;
extern UnkTask *lbl_80346A98;
extern s32 lbl_80346AA4, lbl_8034731C, lbl_80347338, lbl_8034733C;
extern u32 lbl_80347364;
extern s16 lbl_80347368, lbl_8034736A;
extern s32 lbl_80347370, lbl_8034737C, lbl_80347380;
extern s32 lbl_803472E8, lbl_803474A8, lbl_80347508, lbl_80347518;
extern f32 lbl_80347510;
extern s32 lbl_8034757C, lbl_803475D4, lbl_803475D8, lbl_80347704;
extern UnkTask *lbl_803475A8;
extern u8 lbl_80310A1C[];
extern void bHudRequestSpiritGaugeAndActorMarkersStop(void), spriteReleaseSharedResources(void), bSelectionMarkerReleaseResources(void);
extern void bReleasePreloadedResources(void), fadeRequestTaskStop(void), memFreeAllField(void);
extern void texResetTexturesAndCache(void), bUpdateFrame(void), fadeInitTasks(void);
extern void fadeStartOut(f32), fadeQueueOverlay(f32, f32), fadeSetOpaque(void);
extern void sndLoadBank(const char *), sndQueueMusicSequence(s32, s32, s32);
extern void textSetColor(s32), textSetPriority(f32);
extern f32 textGetPriority(void);
extern void textPrintf(s32, s32, const char *, ...);
extern void mapPrepareWarpByName(const char *), mainSetMode(s32);
extern void sndStopEffectSequences(void), sndStopHandle(u32);
extern s8 mapGetBattleSoundSampleId(void);
extern s32 sprintf(char *, const char *, ...), partyHpMeetsThresholds(void);
extern void soundBuildStvSampPath(char *), sndQueueMusicSequences(s32, s32, ...);
extern void njColorBlendingMode(s32, s32), fn_80290ED4(mainScreenVertex *, s32, s32);
extern void bUpdateScriptedInput(void), bSoundLoadRandomActorStvBank(void);
extern void njSetBackColor(s32, s32, s32), srand(u32);
extern u32 OSGetTick(void);
extern void gfxResetDrawState(void), bInitTextureStorage(void), bInitRuntimeState(void);
extern void textResetDrawStateAndQueue(void), bEffectResetActorShadowCounts(void), bResetCaptureBlend(void);
extern void fioChangeDir(const char *), battleSetupEncounter(void), bInitSceneRendering(void);
extern void bInitSceneryAndLighting(void), bSetupEncounterActorTasks(void), spriteLoadSharedResources(void);
extern void bSelectionMarkerLoadResources(void), bCreateResourceLoaderTask(void), bUpdateRuntimeAndInputHistory(void);
extern s32 fn_8000ACE8(void), fn_80065490(void);
extern void bInitBattleCommandState(void), bUpdateCommandSelectionPhase(void), bPrepareRoundTurnOrder(void);
extern void bUpdateActionPreparationPhase(void), bWaitForCurrentActionCompletion(void), bUpdateTurnCompletionPhase(void);
extern void bUpdateRoundEnd(void), bApplyVictoryRewards(void), bBeginDefeatTransition(void), bFinalizePartyEscape(void);
const struct { f32 value; } bRetryOverlayOpacity = { 0.5f };
const struct { f32 value; } bRetryInitialOverlayPriority = { -1.0699999f };
const struct { f32 value; } bRetryHighlightDimStep = { -0.010000001f };
const struct { f32 value; } bRetryTextPriority = { -1.02f };
extern const char bRetryQuitAnswerText[8];
const struct { f32 value; } bModeZero = { 0.0f };
const struct { f32 value; } bRetryHighlightMinBrightness = { 0.7f };
const struct { f32 value; } bRetryHighlightBrightenStep = { 0.010000001f };
const struct { f32 value; } bRetryHighlightMaxBrightness = { 1.0f };
const struct { f32 value; } bRetryPromptOverlayPriority = { -1.023f };
const struct { f32 value; } bRetryHighlightPriority = { -1.021f };
const struct { f32 value; } bModeFadeOutDuration = { 7.5f };
const struct { f32 value; } bRetryHighlightAlphaScale = { 255.0f };
const struct { f32 value; } bRetryHighlightColorScale = { 64.0f };
const struct { f32 value; } bRetryHighlightLeft = { 160.0f };
const struct { f32 value; } bRetryHighlightFirstTop = { 360.0f };
const struct { f32 value; } bRetryAnswerRowHeight = { 24.0f };
const struct { f32 value; } bRetryHighlightWidth = { 204.0f };

/* [V] Offsets checked against the reference pool; game text remains external. */
extern const struct {
    char soundBankPath[0x14], questionText[0x20], retryAnswerText[0x14];
} bRetryPromptTextPool;
extern const struct {
    char quitWarpName[0xC], battleSoundBankFormat[0x14];
} bExitModeTextPool;
extern const char bResourceDirectory[8];

void (*bPhaseUpdateCallbacks[10])(void) = {
    bInitBattleCommandState, bUpdateCommandSelectionPhase, bPrepareRoundTurnOrder, bUpdateActionPreparationPhase, bWaitForCurrentActionCompletion,
    bUpdateTurnCompletionPhase, bUpdateRoundEnd, bApplyVictoryRewards, bBeginDefeatTransition, bFinalizePartyEscape
};

#define CLEANUP_TASKS() \
    bHudRequestSpiritGaugeAndActorMarkersStop(); \
    spriteReleaseSharedResources(); \
    bSelectionMarkerReleaseResources(); \
    bReleasePreloadedResources(); \
    fadeRequestTaskStop(); \
    if ((task = lbl_80346A98) != 0) { \
        do { \
            task->unk18 |= 0x40; \
            task = task->unk4; \
        } while (task != 0); \
    } \
    taskUpdateAll()

/* NON_MATCHING: bUpdateRetryPrompt - Bounded permuter and three manual probes retain different float registers, zero-offset addressing and external pool relocations; all states, fallthroughs and call order were checked against the reference. */
void bUpdateRetryPrompt(void)
{
    f32 savedTextPriority;
    f32 highlightBrightness;
    char soundBankPath[0x40];
    UnkTask *task;
    /* [V] Pool member offsets checked against this function's reference instructions. */
    const struct {
        char soundBankPath[0x14], questionText[0x20], retryAnswerText[0x14];
        char quitWarpName[0xC], battleSoundBankFormat[0x14];
    } *promptText = (const void *)&bRetryPromptTextPool;

    switch (lbl_80346A90) {
    case 0:
        lbl_80346A90 = 1;
        lbl_80347510 = bRetryOverlayOpacity.value;
        lbl_80346A8C = 60;
        bUpdateFrame();
        fadeQueueOverlay(lbl_80347510, bRetryInitialOverlayPriority.value);
        break;
    case 1:
        lbl_80347510 = bRetryOverlayOpacity.value;
        if (lbl_80346A8C-- > 0) {
            bUpdateFrame();
            fadeQueueOverlay(lbl_80347510, bRetryInitialOverlayPriority.value);
            break;
        }
        sndLoadBank(promptText->soundBankPath);
        sndQueueMusicSequence(0, 3, 0);
        lbl_80346A90 = 2;
        lbl_80346A84 = bRetryHighlightDimStep.value;
        lbl_80346A80 = 0;
        /* [V] Countdown completion executes state 2 in the same invocation. */
    case 2:
        lbl_80347510 = bRetryOverlayOpacity.value;
        textSetColor(-1);
        savedTextPriority = textGetPriority();
        textSetPriority(bRetryTextPriority.value);
        textPrintf(80, 320, promptText->questionText);
        textPrintf(160, 360, promptText->retryAnswerText);
        textPrintf(160, 384, bRetryQuitAnswerText);
        textSetPriority(savedTextPriority);
        if (padButtonRepeatStates[lbl_8034757C].repeatButtons & 4) {
            lbl_80346A80++;
        }
        if (padButtonRepeatStates[lbl_8034757C].repeatButtons & 8) {
            lbl_80346A80--;
        }
        lbl_80346A80 &= 1;
        if (padButtonRepeatStates[lbl_8034757C].pressedButtons & 0x100) {
            lbl_80346A90 = lbl_80346A80 + 3;
            break;
        }
        highlightBrightness = lbl_80346A88 + lbl_80346A84;
        lbl_80346A88 = highlightBrightness;
        if (bModeZero.value > lbl_80346A84) {
            if (bRetryHighlightMinBrightness.value > highlightBrightness) {
                lbl_80346A88 = bRetryHighlightMinBrightness.value;
                lbl_80346A84 = bRetryHighlightBrightenStep.value;
            }
        } else if (bRetryHighlightMaxBrightness.value < highlightBrightness) {
            lbl_80346A88 = bRetryHighlightMaxBrightness.value;
            lbl_80346A84 = bRetryHighlightDimStep.value;
        }
        bUpdateFrame();
        fadeQueueOverlay(lbl_80347510, bRetryPromptOverlayPriority.value);
        bDrawRetrySelectionHighlight(lbl_80346A88, bRetryHighlightPriority.value);
        break;
    case 4:
        if (lbl_80347508 != 1) {
            if (lbl_80347518 == 0) {
                fadeInitTasks();
                fadeStartOut(bModeFadeOutDuration.value);
                lbl_80347508 = 1;
            }
            lbl_80346A90 = 10;
        } else {
            bUpdateFrame();
        }
        break;
    case 10:
        if (lbl_80347508 != 1) {
            lbl_80346A90 = 11;
        }
        bUpdateFrame();
        break;
    case 11:
        lbl_803475D4 = 1;
        lbl_80310A1C[0x18] = 1;
        mapPrepareWarpByName(promptText->quitWarpName);
        mainSetMode(6);
        lbl_80347704 = 0;
        break;
    case 3:
        if (lbl_80347508 != 1) {
            if (lbl_80347518 == 0) {
                fadeInitTasks();
                fadeStartOut(bModeFadeOutDuration.value);
                lbl_80347508 = 1;
            }
            lbl_80346A90 = 20;
        } else {
            bUpdateFrame();
        }
        break;
    case 20:
        if (lbl_80347508 != 1) {
            if (lbl_80347518 == 0) {
                fadeSetOpaque();
            }
            lbl_80346A90 = 21;
            CLEANUP_TASKS();
            memFreeAllField();
            texResetTexturesAndCache();
        } else {
            bUpdateFrame();
        }
        break;
    case 21:
        lbl_8034737C = 0;
        sndStopEffectSequences();
        sndStopHandle(1);
        sprintf(soundBankPath, promptText->battleSoundBankFormat, mapGetBattleSoundSampleId());
        sndLoadBank(soundBankPath);
        soundBuildStvSampPath(soundBankPath);
        sndLoadBank(soundBankPath);
        if (lbl_803474A8 == 1) {
            if (partyHpMeetsThresholds() == 1) {
                if (lbl_803472E8 == 1) {
                    sndQueueMusicSequences(0, 9, 4, 12, 4, 0, 4, 1, 4, 2, 4, 3, 4, 4, 4, 5, 4, 6, 4, 7);
                } else {
                    sndQueueMusicSequences(0, 5, 4, 9, 4, 0, 4, 1, 4, 2, 4, 3);
                }
            } else {
                if (lbl_803472E8 == 1) {
                    sndQueueMusicSequences(0, 9, 4, 12, 4, 0, 4, 1, 4, 2, 4, 3, 4, 4, 4, 5, 4, 6, 4, 7);
                } else {
                    sndQueueMusicSequences(0, 3, 4, 8, 4, 4, 4, 5);
                }
            }
        } else {
            sndQueueMusicSequence(0, 4, 0);
        }
        lbl_80346A90 = 0;
        break;
    case 100:
        CLEANUP_TASKS();
        memFreeAllField();
        texResetTexturesAndCache();
        break;
    }
}

/* NON_MATCHING: bDrawRetrySelectionHighlight - Quantized-byte temporary and pool-address probes retain different load scheduling and FP registers; both color paths and all four vertices were reviewed. */
void bDrawRetrySelectionHighlight(f32 brightness, f32 priority)
{
    mainScreenVertex vertices[4];
    register f32 alphaValue, colorChannelValue;
    register u8 *quantized;
    u8 alphaBytes[4], colorChannelBytes[4];
    u32 color;
    f32 top, depth;
    f32 left, width, right, bottom;

    njColorBlendingMode(0, 8);
    njColorBlendingMode(1, 8);
    if (bModeZero.value == brightness) {
        color = 0;
    } else {
        alphaValue = bRetryHighlightAlphaScale.value * brightness;
        quantized = alphaBytes;
        asm { psq_st alphaValue, 0(quantized), 1, 2 }
        colorChannelValue = bRetryHighlightColorScale.value * brightness;
        quantized = colorChannelBytes;
        asm { psq_st colorChannelValue, 0(quantized), 1, 2 }
        color = ((u32)alphaBytes[0] << 24) | ((u32)colorChannelBytes[0] << 16) | ((u32)colorChannelBytes[0] << 8) | (u8)colorChannelBytes[0];
    }
    depth = priorityToDepth(priority);
    left = bRetryHighlightLeft.value;
    width = bRetryHighlightWidth.value;
    right = width + left;
    top = bRetryAnswerRowHeight.value * lbl_80346A80 + bRetryHighlightFirstTop.value;
    bottom = bRetryAnswerRowHeight.value + top;
    vertices[0].z = depth;
    vertices[0].color = color;
    vertices[1].z = depth;
    vertices[1].color = color;
    vertices[2].z = depth;
    vertices[2].color = color;
    vertices[3].z = depth;
    vertices[3].color = color;
    vertices[0].x = left;
    vertices[0].y = top;
    vertices[1].x = left;
    vertices[1].y = bottom;
    vertices[2].x = right;
    vertices[2].y = top;
    vertices[3].x = right;
    vertices[3].y = bottom;
    fn_80290ED4(vertices, 4, 1);
}

void bRootTaskUpdate(UnkTask *task)
{
    if (task->unk19[0] == 0xFF) {
        task->unk18 |= 0x40;
    }
}

void bFinishMode(void)
{
    UnkTask *task;
    CLEANUP_TASKS();
    lbl_8034737C = 0;
    if (lbl_80347370 != 0) {
        memFreeAllField();
        mainSetMode(7);
        texResetTexturesAndCache();
        if (lbl_80347364 != 0xFFFF) {
            sndStopHandle(lbl_80347364);
        }
    } else {
        switch (lbl_8034736A) {
        case 2:
            lbl_803475D4 = 1;
            lbl_80310A1C[0x18] = 1;
            mapPrepareWarpByName(bExitModeTextPool.quitWarpName);
            mainSetMode(6);
            lbl_80347704 = 0;
            break;
        case 0:
            memFreeAllField();
            mainSetMode(6);
            lbl_80347704 = 0;
            lbl_80310A1C[0x18] = 0;
            break;
        case 1:
            lbl_80346A90 = 0;
            break;
        case 3:
        case 4:
            memFreeAllField();
            mainSetMode(6);
            lbl_80310A1C[0x18] = 1;
            lbl_80347704 = 0;
            break;
        }
    }
}

void bUpdateMode(void)
{
    if (lbl_803475D8 == 1) {
        lbl_8034737C = 8;
        lbl_80346A94 = 0;
    }
    if (lbl_80347368 != 0) {
        bUpdateScriptedInput();
    }
    switch (lbl_8034737C) {
    case 0:
        lbl_80346A98 = 0;
        if (lbl_80346A94 == 0 && lbl_80347370 != 0) {
            lbl_80346A94 = 1;
            bSoundLoadRandomActorStvBank();
        }
        njSetBackColor(0, 0, 0);
        lbl_8034737C = 1;
        /* [V] Initialization continues directly into state 1. */
    case 1:
        lbl_80347704 = 1;
        lbl_8034731C = 0;
        lbl_80346AA4 = 0;
        srand(OSGetTick());
        srand(OSGetTick());
        taskInitCompactRootList();
        lbl_80346A98 = taskCreateAfterCurrent(lbl_803475A8, bRootTaskUpdate);
        fadeInitTasks();
        padResetButtonRepeat();
        gfxResetDrawState();
        bInitTextureStorage();
        bInitRuntimeState();
        padResetButtonRepeat();
        textResetDrawStateAndQueue();
        taskUpdateAll();
        lbl_80347380 = 0;
        if (lbl_80347370 != 0) {
            lbl_8034737C = 2;
        } else {
            lbl_8034737C = 3;
        }
        break;
    case 2:
        lbl_8034737C = 3;
        break;
    case 11:
        if (fn_8000ACE8() != 0) {
            lbl_8034737C = 12;
        }
        break;
    case 12:
        if (fn_80065490() != 0) {
            lbl_8034737C = 3;
        }
        break;
    case 3:
        bEffectResetActorShadowCounts();
        bResetCaptureBlend();
        fioChangeDir(bResourceDirectory);
        battleSetupEncounter();
        bInitSceneRendering();
        bInitSceneryAndLighting();
        bSetupEncounterActorTasks();
        spriteLoadSharedResources();
        bSelectionMarkerLoadResources();
        lbl_8034733C = 0;
        lbl_80347338 = 0;
        if (lbl_80347370 != 0) {
            bSoundLoadRandomActorStvBank();
        }
        bCreateResourceLoaderTask();
        lbl_8034737C = 4;
        break;
    case 4:
        bUpdateFrame();
        break;
    case 5:
        bPhaseUpdateCallbacks[lbl_8034733C]();
        bUpdateFrame();
        bUpdateRuntimeAndInputHistory();
        break;
    case 6:
        if (lbl_80347508 != 1) {
            if (lbl_80347518 == 0) {
                fadeInitTasks();
                fadeStartOut(bModeFadeOutDuration.value);
                lbl_80347508 = 1;
                lbl_80347510 = bModeZero.value;
            }
            lbl_8034737C = 7;
        }
        bUpdateFrame();
        break;
    case 7:
        if (lbl_80347508 != 1) {
            if (lbl_80347518 == 0) {
                fadeSetOpaque();
            }
            lbl_8034737C = 8;
        }
        bUpdateFrame();
        break;
    case 8:
        bFinishMode();
        break;
    case 9:
        bUpdateRetryPrompt();
        break;
    }
}

