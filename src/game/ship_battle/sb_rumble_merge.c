#include "game/ship_battle/sb_rumble_merge.h"

typedef sbRumbleInputRow sbRumbleMergeInput;
typedef sbRumblePeriodPair sbRumbleMergePeriod;
typedef sbRumblePackedSegment sbRumbleMergeSegment;

extern sbRumbleState *lbl_80346FE0[2];

#define STATE (lbl_80346FE0[0])
#define SEGMENTS (STATE->timeline.words)
#define PERIODS (STATE->timeline.data.periods)

/* ORIGINAL_BUG: sbMergeRumbleSequence - equal zero durations advance both cursors past the sentinels, reading unwritten inputSegment/savedSegments records (including caller SP+58/+5C/+60). */
/* NON_MATCHING: sbMergeRumbleSequence - two source forms tried; typed cursor allocation and byte-merge branch layout still differ. */
void sbMergeRumbleSequence(sbRumbleMergeInput *inputSegment,sbRumbleMergePeriod *inputPeriod)
{
    sbRumbleMergeSegment savedSegments[32];
    sbRumbleMergeSegment *remainingSegment,*outputSegment,*nextSegment;
    sbRumbleMergePeriod *mergedPeriod,*nextMergedPeriod;
    s16 savedSegmentCount,segmentIndex,copyIndex;
    u16 activeSegmentIndex=STATE->segmentIndex;
    u16 elapsedFrames=(u16)STATE->segmentFrame;
    s8 strength,secondaryValue,mergedStrength;
    u16 remainingDurationFrames;
    s32 inputDurationFrames;
    remainingSegment=SEGMENTS; outputSegment=savedSegments;
    for (savedSegmentCount=0;savedSegmentCount<31;savedSegmentCount++) {
        if (remainingSegment->fields.durationFrames==0) { outputSegment->fields.strength=0; outputSegment->fields.unk1=0; outputSegment->fields.durationFrames=0; break; }
        outputSegment->word=remainingSegment->word; remainingSegment++; outputSegment++;
    }
    for (copyIndex=0;copyIndex<31-savedSegmentCount;copyIndex++,outputSegment++) {
        outputSegment->fields.strength=0; outputSegment->fields.unk1=0; outputSegment->fields.durationFrames=0;
    }
    remainingSegment=&savedSegments[activeSegmentIndex]; outputSegment=SEGMENTS; mergedPeriod=PERIODS;
    remainingSegment->fields.durationFrames=(u16)(remainingSegment->fields.durationFrames-elapsedFrames);
    if (remainingSegment->fields.durationFrames==0) remainingSegment=&savedSegments[activeSegmentIndex+1];
    for (segmentIndex=0;segmentIndex<31;segmentIndex++,outputSegment++,mergedPeriod++) {
        strength=(s8)inputSegment->strength;
        if (remainingSegment->fields.strength<=0) {
        } else {
            if (strength<=0) strength=remainingSegment->fields.strength;
            else {
                s32 meanStrength=(remainingSegment->fields.strength+strength)>>1;
                if (remainingSegment->fields.strength>strength) strength=remainingSegment->fields.strength;
                strength=(s8)(meanStrength+(strength>>1));
                if (strength>7) strength=7;
            }
        }
        outputSegment->fields.strength=strength;
        secondaryValue=(s8)inputSegment->unk4;
        mergedStrength=outputSegment->fields.strength;
        if (remainingSegment->fields.unk1<=0) {
        } else {
            if (secondaryValue<=0) secondaryValue=remainingSegment->fields.unk1;
            else {
                secondaryValue=(s8)(((remainingSegment->fields.unk1+secondaryValue)>>1)-mergedStrength*4);
                if (secondaryValue<15) secondaryValue=15;
            }
        }
        outputSegment->fields.unk1=secondaryValue;
        remainingDurationFrames=remainingSegment->fields.durationFrames;
        mergedPeriod->strengthFlipPeriod=inputPeriod->strengthFlipPeriod;
        mergedPeriod->motorUpdatePeriod=inputPeriod->motorUpdatePeriod;
        inputDurationFrames=inputSegment->durationFrames;
        if ((s32)remainingDurationFrames==inputDurationFrames) {
            outputSegment->fields.durationFrames=remainingDurationFrames; remainingSegment++; inputSegment++; inputPeriod++;
        } else if (remainingDurationFrames==0) { outputSegment->fields.durationFrames=(u16)inputDurationFrames; break; }
        else if (inputDurationFrames==0) { outputSegment->fields.durationFrames=remainingDurationFrames; break; }
        else if ((s32)remainingDurationFrames<=inputDurationFrames) {
            remainingSegment++; inputSegment->durationFrames=(s32)((u32)inputDurationFrames-remainingDurationFrames); outputSegment->fields.durationFrames=remainingDurationFrames;
        } else {
            outputSegment->fields.durationFrames=(u16)inputDurationFrames;
            inputSegment++; inputPeriod++;
            remainingSegment->fields.durationFrames=(u16)(remainingDurationFrames-(u32)inputDurationFrames);
        }
    }
    outputSegment++; remainingSegment++;
    for (copyIndex=0;copyIndex<31-segmentIndex;copyIndex++) {
        if (remainingSegment->fields.durationFrames==0) { outputSegment->fields.strength=0; outputSegment->fields.unk1=0; outputSegment->fields.durationFrames=0; break; }
        outputSegment->word=remainingSegment->word; remainingSegment++; outputSegment++;
    }
    outputSegment=SEGMENTS; nextSegment=outputSegment+1; mergedPeriod=PERIODS; nextMergedPeriod=mergedPeriod+1;
    for (segmentIndex=0;segmentIndex<31;segmentIndex++) {
        if (outputSegment->fields.durationFrames==0) break;
        if (outputSegment->fields.strength==nextSegment->fields.strength && outputSegment->fields.unk1==nextSegment->fields.unk1) {
            outputSegment->fields.durationFrames=(u16)(outputSegment->fields.durationFrames+nextSegment->fields.durationFrames); nextSegment++; nextMergedPeriod++;
        } else {
            outputSegment[1].fields.strength=nextSegment->fields.strength;
            outputSegment[1].fields.unk1=nextSegment->fields.unk1;
            outputSegment[1].fields.durationFrames=nextSegment->fields.durationFrames; nextSegment++; outputSegment++;
            mergedPeriod[1].strengthFlipPeriod=nextMergedPeriod->strengthFlipPeriod;
            mergedPeriod[1].motorUpdatePeriod=nextMergedPeriod->motorUpdatePeriod;
            nextMergedPeriod++; mergedPeriod++;
        }
    }
}
