#include "game/ship_battle/sb_rumble_requests.h"
#include "game/memory.h"
#include "game/sound/sound.h"

typedef sbRumbleInputRow Input;
typedef sbRumblePeriodPair Period;
typedef sbRumblePackedSegment Segment;
typedef sbRumbleSequenceWork Work;
typedef sbScenePlaybackActor Actor;
typedef sbScenePlaybackRecord Record;
typedef sbTrajectories Root;

extern void *memset(void *,s32,u32),*memcpy(void *,const void *,u32);
extern char *strcpy(char *,const char *);
extern s32 printf(const char *,...);
extern s32 scptGetRumbleChannel(void),padHasRumbleMotor(s32),padRumbleStop(s32);
extern s32 padRumbleUpdate(s32,sbRumbleMotorRequest *);
extern f32 scptAnarize(u32 **);
extern void sbSetShipOrCameraPath(u16,u32),sbSetCameraRootTasks(u32,u32);
extern void sbFreeEntryNodeRoots(void),sbInitEntryNodeRoots(void),sbFreeCameraSystem(void),sbAllocateCameraSystem(void);
extern void sbClearActorLayoutFrameFlags(sbShipActorLayout *),sbFindGunAimSegments(sbActorWeaponCounters *);
extern void sbResetCameraScenePhase(void),fn_801539C8(void),fn_801539CC(void),sbFreeHitPointSelection(void),sbInitHitPointSelection(void);
extern s32 sbUpdateEnemyHitPointSelection(void);
extern void sbUpdateShipHitCenter(s32),sbClearHitPointTargets(void),mldFreeEntryIdIndex(void),mldBuildEntryIdIndex(void);
extern UnkTask *lbl_80347588;
extern s16 *lbl_80346FAC;
extern sbCameraGroupContext *lbl_80346FB0;
extern sbCameraDefinition *lbl_80346FB4;
extern u32 lbl_80346FBC;
extern s32 lbl_80346FC0,lbl_80346FC4;
extern Actor *lbl_80346FC8[2];
extern sbSceneAimMask *lbl_80346FD0;
extern Root *lbl_80346FD4;
extern char *lbl_80347008;
extern s32 lbl_8034700C,lbl_80347010,lbl_80347024;
extern sbActorWork *lbl_80347014[2],*lbl_8034701C[2];
extern s32 lbl_803472C0,lbl_803472D0;
extern f32 lbl_803472E0;
extern sbScenePlaybackBank lbl_80306B14[32],lbl_80308F98[32],*lbl_803472A8;
extern struct { u8 unk0[0x82C]; s32 rumbleMode; } lbl_8030CEA0;
extern struct { u8 unk0[0x88]; u32 optionFlags; } lbl_80310B3C;
extern const struct {
    Input rows[44]; s8 rowIndices[72][3],periodRows[24][3],periodIndices[72][2];
} lbl_802E6B30;
typedef void (*ScriptCallback)(s32,f32 *,void *);
extern ScriptCallback lbl_802E6EF0[4];
typedef struct ScriptTemplate { f32 values[128]; } ScriptTemplate;
typedef union Path20 { u32 words[5]; char bytes[20]; } Path20;
typedef union Path21 { struct { u32 words[5]; u8 last; } fields; char bytes[21]; } Path21;
extern const ScriptTemplate lbl_802B3C58;
extern const Path20 lbl_802B3E58;
extern const Path21 lbl_802B3E6C;
extern const char lbl_802B3E84[],lbl_802B3EA4[],lbl_802B3EBC[],lbl_802B3EDC[];

/* [V] Shared state and private FD8 stay external after blocker isolation. */
extern Root *lbl_80346FD8[2];
extern sbRumbleState *lbl_80346FE0[2];
extern sbSceneRoute *sbSceneRouteTables[2];
extern s32 sbStreamCacheReadIndex,sbStreamCacheWriteIndex;
extern sbStreamCacheEntry sbStreamCacheEntries[1];
extern sbSequenceBankState *sbSequenceBankStates[2];

#define STATE (lbl_80346FE0[0])
#define ROUTES (sbSceneRouteTables[0])
#define STREAM (sbSequenceBankStates[0])
#define SEGMENTS (STATE->timeline.words)
#define PERIODS (STATE->timeline.data.periods)

#pragma dont_inline on


void sbFreeRumbleState(void)
{
    if (STATE!=0) { memFree(STATE); lbl_80346FE0[0]=0; }
}

void sbInitRumbleState(void)
{
    sbRumbleState *state=fn_801E1C7C(0x1D8);
    lbl_80346FE0[0]=state;
    memset(state,0,0x1D8);
}

/* NON_MATCHING: sbUpdateRumbleRequests - pass 1: request loop scheduling and persistent script-state base register differ. */
void sbUpdateRumbleRequests(void)
{
    sbRumbleRequest *request;
    s32 requestIndex;
    if (STATE!=0) {
        STATE->requestsQueuedThisFrame=0;
        request=STATE->requests;
        for (requestIndex=0;requestIndex<10;requestIndex++,request++) {
            if (request->active!=0) {
                request->delayFrames=(s16)(request->delayFrames-1);
                if (request->delayFrames<0) {
                    if (padHasRumbleMotor(scptGetRumbleChannel())!=0) {
                        sbPlayRumblePattern(request->patternIndex);
                        if (lbl_8030CEA0.rumbleMode!=0) lbl_8030CEA0.rumbleMode=4;
                    }
                    request->active=0; request->patternIndex=0; request->delayFrames=0;
                }
            }
        }
    }
}

void sbQueueRumblePattern(s32 patternIndex,s32 delayFrames)
{
    sbRumbleRequest *request;
    s32 requestIndex;
    if (STATE!=0) {
        request=STATE->requests;
        for (requestIndex=0;requestIndex<10;requestIndex++,request++) {
            if (request->active==0) {
                if (patternIndex>=72) patternIndex=1;
                if (patternIndex<=0) { request->active=0; return; }
                request->active=1; request->patternIndex=(s16)patternIndex;
                if (STATE->requestsQueuedThisFrame!=0) request->delayFrames=(s16)(STATE->requestsQueuedThisFrame+(u32)delayFrames);
                else request->delayFrames=(s16)delayFrames;
                STATE->requestsQueuedThisFrame++;
                return;
            }
        }
    }
}

/* NON_MATCHING: sbPlayRumblePattern - pass 1: typed external table views and interleaved record copies retain different allocation and scheduling. */
void sbPlayRumblePattern(s32 patternIndex)
{
    Input rumbleInputs[4];
    Period inputPeriods[4];
    const s8 (*periodRows)[3]=lbl_802E6B30.periodRows;
    const s8 (*periodIndices)[2]=lbl_802E6B30.periodIndices;
    const s8 *inputRowIndices=lbl_802E6B30.rowIndices[patternIndex];
    const s8 *strengthPeriods=periodRows[periodIndices[patternIndex][0]];
    const s8 *motorUpdatePeriods=periodRows[periodIndices[patternIndex][1]];
    rumbleInputs[3].strength=0; rumbleInputs[3].unk4=0;
    rumbleInputs[0]=lbl_802E6B30.rows[inputRowIndices[0]];
    inputPeriods[0].strengthFlipPeriod=strengthPeriods[0]; inputPeriods[0].motorUpdatePeriod=motorUpdatePeriods[0];
    rumbleInputs[1]=lbl_802E6B30.rows[inputRowIndices[1]];
    inputPeriods[1].strengthFlipPeriod=strengthPeriods[1]; inputPeriods[1].motorUpdatePeriod=motorUpdatePeriods[1];
    rumbleInputs[2]=lbl_802E6B30.rows[inputRowIndices[2]];
    inputPeriods[2].strengthFlipPeriod=strengthPeriods[2]; inputPeriods[2].motorUpdatePeriod=motorUpdatePeriods[2];
    rumbleInputs[3].durationFrames=0;
    inputPeriods[3].strengthFlipPeriod=0; inputPeriods[3].motorUpdatePeriod=0;
    if (STATE->sequenceActive==0) { STATE->sequenceActive=1; sbStartRumbleSequence(rumbleInputs,inputPeriods); }
    else {
        if (STATE->pendingMergeCount==0) sbMergeRumbleSequence(rumbleInputs,inputPeriods);
        STATE->pendingMergeCount=(s16)(STATE->pendingMergeCount+1);
    }
}
