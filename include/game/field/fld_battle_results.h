#ifndef GAME_FIELD_FLD_BATTLE_RESULTS_H
#define GAME_FIELD_FLD_BATTLE_RESULTS_H

#include "types.h"
#include "game/field/world_map.h"

/* [V] Field widths, array strides and the 0x1610 allocation were checked in
 * 800E3594-800EAAAC. [I] Original declarations and unnamed meanings are unknown. */
typedef struct fldResultsItem { s16 itemId; s8 quantity; u8 unk3; } fldResultsItem;
typedef struct fldResultsMember { s8 characterId; u8 level; u8 unk2[2]; s32 experience, experienceRemaining; } fldResultsMember;
typedef struct fldResultsSkillProgress {
    s32 experienceRemaining[6];
    s16 contributionsPerTick[6];
    u8 skillLevels[6];
    s16 experienceTallied[6];
    u8 unk36[2];
} fldResultsSkillProgress;
typedef struct fldResultsMemberRewards {
    u8 active, unk1, pendingStatPages, unk3;
    u16 statGains[9];
    u8 unk16, pendingAbilityCount, nextAbilityIndex, abilityPageSlot;
    s8 abilityPages[2][2];
    s8 learnedAbilities[36];
} fldResultsMemberRewards;
typedef struct fldResultsPanelSlots {
    s16 currentSlot;
    s8 visible[2];
    s16 panelKinds[2], trackIndices[2];
    f32 depths[2];
} fldResultsPanelSlots;
typedef struct fldResultsColorTween {
    s16 flags;
    u16 unk2;
    u32 startColor, currentColor, endColor;
    s16 duration, elapsedFrames, interpolationFrame, delayFrames;
} fldResultsColorTween;
typedef struct fldResultsMotionTrack {
    u32 unk0;
    f32 offsetX, offsetY;
    u8 unkC[0x38];
    s16 delayFrames;
    u8 unk46[0x26];
} fldResultsMotionTrack;
typedef struct fldResultsPopupQueue {
    s16 active[2], frames[2];
    s8 skillIncrease, events[99], displayValues[2];
} fldResultsPopupQueue;
typedef struct fldResultsSoundRequest { u32 handle; s16 sequenceId, delayFrames, flags, repeatInterval; } fldResultsSoundRequest;
typedef struct fldResultsRecentSound { s16 sequenceId, ageFrames; } fldResultsRecentSound;
typedef struct fldResultsWorkState {
    s32 skipSkillExperience;
    u32 screenState, skillTallyStarted;
    s32 memberCount, experienceRemaining, skillExperienceRemaining, moneyAward, experienceAward, skillExperienceAward, moneyTallied;
    fldResultsItem items[3];
    s8 pendingPopupCounts[4], popupHideRequests[4];
    u8 unk3C[4];
    s32 stateFrames, introShortened, backgroundVariant;
    f32 fadeAlpha;
    fldResultsMember members[4];
    fldResultsSkillProgress skillProgress[4];
    u8 unk160[0x60];
    fldResultsMemberRewards memberRewards[4];
    fldResultsPanelSlots memberPanels[4];
    f32 layerDepths[22];
    fldResultsColorTween colorTweens[22];
    fldResultsMotionTrack motionTracks[22];
    fldResultsPopupQueue popupQueues[4];
    fldResultsPanelSlots popupPanels[4];
    fldResultsColorTween popupColorTweens[8];
    fldResultsMotionTrack popupMotionTracks[8];
    s16 nextSoundSlot, tallyToneActive, recentSoundWriteIndex;
    fldResultsRecentSound recentSounds[16];
    u8 unk1536[2];
    fldResultsSoundRequest soundRequests[16];
    worldMapImageArchiveView spriteArchive;
    s32 archiveLoaded;
} fldResultsWorkState;
typedef struct fldResultsProgressionTables { s32 levelExperienceThresholds[6][99]; s16 skillExperienceThresholds[6][6][6]; } fldResultsProgressionTables;
typedef struct fldResultsMemberSnapshot {
    s8 characterId; u8 active; s8 weaponElement; u8 level;
    s32 experience, experienceRemaining;
    u8 skillLevels[6], unk12[2];
    s32 skillExperienceRemaining[6];
    s16 statGains[9];
    s8 learnedAbilityBits[6];
} fldResultsMemberSnapshot;
typedef struct fldResultsSummaryView {
    s32 experiencePerMember, skillExperienceAward, moneyAward;
    fldResultsItem items[3];
    s16 flags; u8 unk1A[2];
    fldResultsProgressionTables *progressionTables;
    fldResultsMemberSnapshot members[4];
} fldResultsSummaryView;

#ifdef __MWERKS__
typedef char fldResultsWorkStateSize[sizeof(fldResultsWorkState) == 0x1610 ? 1 : -1];
typedef char fldResultsSkillProgressSize[sizeof(fldResultsSkillProgress) == 0x38 ? 1 : -1];
typedef char fldResultsMemberRewardsSize[sizeof(fldResultsMemberRewards) == 0x42 ? 1 : -1];
typedef char fldResultsPanelSlotsSize[sizeof(fldResultsPanelSlots) == 0x14 ? 1 : -1];
typedef char fldResultsColorTweenSize[sizeof(fldResultsColorTween) == 0x18 ? 1 : -1];
typedef char fldResultsMotionTrackSize[sizeof(fldResultsMotionTrack) == 0x6C ? 1 : -1];
typedef char fldResultsPopupQueueSize[sizeof(fldResultsPopupQueue) == 0x6E ? 1 : -1];
typedef char fldResultsMemberSnapshotSize[sizeof(fldResultsMemberSnapshot) == 0x44 ? 1 : -1];
#endif

void fldBattleResultsUpdate(void);
void fldBattleResultsAllocWork(void);
void fldBattleResultsInitScreen(void);
void fldBattleResultsUpdateScreen(void);
void fldBattleResultsDrawMemberPanels(void);
s16 fldBattleResultsAdvanceSkillExperience(s32);
void fldBattleResultsFinishExperienceTally(void);
s16 fldBattleResultsAdvanceExperience(s32);
s32 fldBattleResultsSwitchMemberPanels(s32,s32,s32);
void fldBattleResultsUpdateGrowthPopups(void);
void fldBattleResultsUpdateMemberPopups(s16);
void fldBattleResultsDrawGrowthPopup(s16,fldResultsPanelSlots *,s16);
void fldBattleResultsDrawLearnedAbilities(s16,s32,s32,s32,f32);
void fldBattleResultsDrawSkillExperience(s16,fldResultsSkillProgress *,s16,f32);
void fldBattleResultsDrawStatGains(s16,s16,s32,s32,s32,s32,s16,f32);
void fldBattleResultsDrawMemberExperience(s16,s32,s32,s16,f32);
void fldBattleResultsDrawItems(void);
void fldBattleResultsDrawMembers(void);
void fldBattleResultsDrawRewardTotals(s32,s32,s32);
void fldBattleResultsDrawBackground(s16);
void fldBattleResultsUpdateColorTween(fldResultsColorTween *);
void fldBattleResultsUpdateSounds(void);

#endif
