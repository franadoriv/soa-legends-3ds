#include "game/battle/b_party_random_special.h"

extern s32 rand(void);
extern s32 characterHasLearnedSkill(CharacterRecord *, s8);
extern s32 bFindNearestActor(s32, s32);

/* ORIGINAL_BUG: bPartyActorSelectRandomLearnedSpecial - more than three learned abilities overflow the three-element learnedSpecials array; the original's eighth accepted choice overwrites saved r25. */
/* NON_MATCHING: bPartyActorSelectRandomLearnedSpecial - two forms retain different scan induction, registers and stack placement; the three-element array and the loop without a capacity check are preserved. */
void bPartyActorSelectRandomLearnedSpecial(s16 actorSlot)
{
    s32 learnedSpecials[3];
    s32 specialId;
    s32 learnedSpecialCount;
    u32 learnedSpecialBytes;
    s32 choiceIndex;
    s32 targetSlot;
    CharacterRecord *learnedSkills;
    bPartyAbilityTaskWorkView *actorWork;

    learnedSpecials[0] = -1;
    learnedSpecials[1] = -1;
    learnedSpecials[2] = -1;
    learnedSpecialCount = 0;
    learnedSpecialBytes = 0;
    actorWork = lbl_80309700[actorSlot]->unk24;
    learnedSkills = &gameState.characters[actorWork->characterId];
    for (specialId = 0x24; specialId <= 0x31; specialId++) {
        if (characterHasLearnedSkill(learnedSkills, (s8)specialId) != 0) {
            learnedSpecials[learnedSpecialBytes / sizeof(learnedSpecials[0])] = specialId;
            learnedSpecialCount++;
            learnedSpecialBytes += sizeof(learnedSpecials[0]);
        }
    }
    switch (learnedSpecialCount) {
    case 1:
        specialId = learnedSpecials[0];
        lbl_80309174[actorSlot].actionId = specialId;
        break;
    case 2:
        specialId = learnedSpecials[rand() & 1];
        lbl_80309174[actorSlot].actionId = specialId;
        break;
    case 3:
        if (rand() & 1) {
            choiceIndex = 2;
        } else if (rand() & 1) {
            choiceIndex = 1;
        } else {
            choiceIndex = 0;
        }
        specialId = learnedSpecials[choiceIndex];
        lbl_80309174[actorSlot].actionId = specialId;
        break;
    }
    if (lbl_802C4BF0[specialId].targetMode == 4) {
        targetSlot = -1;
    } else {
        targetSlot = bFindNearestActor(actorSlot, 1);
    }
    lbl_80309174[actorSlot].targetSlot = targetSlot;
}
