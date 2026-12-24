#include "game/battle/b_victory_rewards.h"
#include "game/memory.h"
#include "game/battle/b_presentation_wait.h"
#include "game/battle/battle_action_helpers.h"
#include "game/system/mem_string.h"
#include "game/model/actor_draw.h"
#ifdef PORT_GUEST
#include "port_cheats.h"
#endif

/* [I] Local declarations avoid the incompatible shared storage views in
 * battle/b_actor_action.h and rdt_scriptact.h; the progression header omits its setters. */
extern s32 bPollActorActionReady(s32, u32);
extern s32 playerCalcRank(void);
extern s32 characterSetExperienceAndLevelUp(s32, u32);
extern void characterSetSkillExperience(s32, s32, s32);

s16 bVictoryReadyCountdown;

/* [I] A shared state pointer is viewed through the fields this unit reads.
 * The existing shorter view remains unchanged. */
static inline bResultsEncounterStateView *current_state(void)
{
    return (bResultsEncounterStateView *)lbl_80347390;
}

static inline s32 qualifying_roster(bResultEnemyRosterView *roster)
{
    bResultEnemyPairView *row = roster->enemyPairs;
    s32 index;
    for (index = 4; index < 8; index++, row++) {
        switch (row->firstEnemyId) {
        case 0x1D: case 0x1E: case 0x29: case 0x3A:
        case 0x59: case 0x6D: case 0x79: case 0xFF:
            break;
        default:
            return 0;
        }
        switch (row->secondEnemyId) {
        case 0x1D: case 0x1E: case 0x29: case 0x3A:
        case 0x59: case 0x6D: case 0x79: case 0xFF:
            break;
        default:
            return 0;
        }
    }
    return 1;
}

static inline void copy_values(bResultCharacter *resultEntry,
                        bResultCharacterRecordView *characterRecord,
                        bResultCharacterPropertiesView *derivedStats,
                        bResultActorView *actor)
{
    s32 subIndex;
    resultEntry->weaponElement = actor->weaponElement;
    resultEntry->level = characterRecord->level;
    resultEntry->experience = characterRecord->experience;
    resultEntry->experienceRemaining = derivedStats->experienceRemaining;
    for (subIndex = 0; subIndex < 6; subIndex++) {
        resultEntry->skillLevels[subIndex] = characterRecord->skillLevels[subIndex];
        resultEntry->skillExperienceRemaining[subIndex] = derivedStats->skillExperienceRemaining[subIndex];
    }
}

static inline bResultCharacterRecordView *record_at(s32 index)
{
    return &((bResultCharacterRecordView *)&gameState)[index];
}

/* ORIGINAL_BUG: bApplyVictoryRewards - state 2 divides by count even when none of the four actors is available and count is zero. */
/* NON_MATCHING: bApplyVictoryRewards - Snapshot/record cursor allocation and unrolled copy scheduling differ; all three states and the unguarded signed division were reviewed. */
void bApplyVictoryRewards(void)
{
    bResultSummary *results;
    bResultsEncounterStateView *encounterState;
    bResultCharacter *previousPartyStats;
    s32 experiencePerMember;
    s32 activeMemberCount;
    s32 index, subIndex, characterId;
    bResultCharacter *resultEntry, *previousStats;
    bResultCharacterRecordView *characterRecord;

    switch (lbl_80347338) {
    case 0:
        bVictoryReadyCountdown = 450;
        for (index = 0; index <= 3; index++) {
            if (battleIsSlotActive((s8)index)) {
                lbl_80309730[index].ready = 0;
            }
        }
        lbl_80347338 = 1;
        break;
    case 1:
        if (bIsPresentationWorkIdle() == 0) {
            break;
        }
        if (bVictoryReadyCountdown-- < 0) {
            lbl_80347338 = 2;
        }
        for (index = 0; index <= 3; index++) {
            if (battleIsSlotActive((s8)index) && !bPollActorActionReady(index, 0x16)) {
                return;
            }
        }
        lbl_80347338 = 2;
        break;
    case 2:
        results = &lbl_803082F8;
        activeMemberCount = 0;
        for (index = 0; index <= 3; index++) {
            results->characters[index].characterId = -1;
            if (battleIsSlotActive((s8)index)) {
                activeMemberCount++;
            }
        }
        encounterState = current_state();
#ifdef PORT_GUEST
        if (port_cheat_rewards() > 1) {
            s32 skills = encounterState->skillExperienceReward * port_cheat_rewards();
            encounterState->experienceReward *= port_cheat_rewards();
            encounterState->goldReward *= port_cheat_rewards();
            encounterState->skillExperienceReward = skills > 99 ? 99 : skills;
        }
#endif
        {
            s32 roundedExperienceTotal = (s32)((u32)encounterState->experienceReward + (u32)activeMemberCount - 1U);
            experiencePerMember = roundedExperienceTotal / activeMemberCount;
        }
        lbl_803082F8.experiencePerMember = experiencePerMember;
        lbl_803082F8.skillExperienceAward = encounterState->skillExperienceReward;
        lbl_803082F8.moneyAward = encounterState->goldReward;
        gameState.money = (s32)((u32)gameState.money + (u32)encounterState->goldReward);
        if (gameState.money > 99999999) {
            gameState.money = 99999999;
        }
        for (index = 0; index < 3; index++) {
            results->items[index].itemId = -1;
            results->items[index].quantity = 0;
        }
        for (index = 0; index < 8; index++) {
            s32 itemId = encounterState->enemyDrops[index].itemId;
            if (itemId == -1) {
                continue;
            }
            for (subIndex = 0; subIndex < 3; subIndex++) {
                if (results->items[subIndex].itemId == itemId) {
                    results->items[subIndex].quantity = (u8)results->items[subIndex].quantity + encounterState->enemyDrops[index].quantity;
                    subIndex = 10;
                    break;
                }
            }
            if (subIndex != 10) {
                for (subIndex = 0; subIndex < 3; subIndex++) {
                    if (results->items[subIndex].itemId == -1) {
                        results->items[subIndex].itemId = itemId;
                        results->items[subIndex].quantity = encounterState->enemyDrops[index].quantity;
                        break;
                    }
                }
            }
        }
        results->flags = 0;
        if (qualifying_roster(lbl_80347384)) {
            results->flags |= 1;
        }
        results->progressionTablesAddress = lbl_803474D8;
        previousPartyStats = fn_801E1C7C(0x110);

        for (index = 0; index <= 3; index++) {
            bResultCharacterPropertiesView *derivedStats;
            if (lbl_80347370 == 0 && !(lbl_80310B3C.unkC8 & 0x200)) {
                battleStorePartySlotStats(index);
            }
            characterId = gameState.party[index];
            if (characterId == -1) {
                break;
            }
            resultEntry = &results->characters[index];
            previousStats = &previousPartyStats[index];
            resultEntry->characterId = characterId;
            resultEntry->active = 0;
            characterRecord = record_at(characterId);
            derivedStats = &lbl_8030B4D4[characterId];
            if (battleIsSlotActive((s8)index)) {
                resultEntry->active = 1;
            }
            copy_values(resultEntry, characterRecord, derivedStats, lbl_80309DE4[index]);
            for (subIndex = 0; subIndex < 5; subIndex++) {
                previousStats->learnedAbilityBits[subIndex] = characterRecord->learnedAbilityBits[subIndex];
            }
            previousStats->primaryStat0Gain = characterRecord->primaryStat0;
            previousStats->primaryStat1Gain = characterRecord->primaryStat1;
            previousStats->primaryStat2Gain = characterRecord->primaryStat2;
            previousStats->primaryStat3Gain = characterRecord->primaryStat3;
            previousStats->primaryStat4Gain = characterRecord->primaryStat4;
            previousStats->maximumHpGain = characterRecord->maximumHp;
            previousStats->maximumMpGain = characterRecord->maximumMp;
            previousStats->maximumSpiritGain = characterRecord->maximumSpirit;
            previousStats->initialSpiritGain = characterRecord->initialSpirit;
            if (battleIsSlotActive((s8)index)) {
                characterSetExperienceAndLevelUp(characterId, (s32)((u32)characterRecord->experience + (u32)experiencePerMember));
            }
            resultEntry->primaryStat0Gain = characterRecord->primaryStat0 - previousStats->primaryStat0Gain;
            resultEntry->primaryStat1Gain = characterRecord->primaryStat1 - previousStats->primaryStat1Gain;
            resultEntry->primaryStat2Gain = characterRecord->primaryStat2 - previousStats->primaryStat2Gain;
            resultEntry->primaryStat3Gain = characterRecord->primaryStat3 - previousStats->primaryStat3Gain;
            resultEntry->primaryStat4Gain = characterRecord->primaryStat4 - previousStats->primaryStat4Gain;
            resultEntry->maximumHpGain = characterRecord->maximumHp - previousStats->maximumHpGain;
            resultEntry->maximumMpGain = characterRecord->maximumMp - previousStats->maximumMpGain;
            resultEntry->maximumSpiritGain = characterRecord->maximumSpirit - previousStats->maximumSpiritGain;
            resultEntry->initialSpiritGain = characterRecord->initialSpirit - previousStats->initialSpiritGain;
        }
        for (index = 0; index <= 3; index++) {
            s32 weaponElement;
            characterId = gameState.party[index];
            if (characterId == -1) {
                break;
            }
            if (battleIsSlotActive((s8)index)) {
                weaponElement = (s8)lbl_80309DE4[index]->weaponElement;
                for (subIndex = 0; subIndex <= 3; subIndex++) {
                    if (battleIsSlotActive((s8)subIndex)) {
                        s32 targetCharacterId = gameState.party[subIndex];
                        s32 skillExperience;
                        s32 skillExperienceAward;
                        if (targetCharacterId == -1) {
                            break;
                        }
                        skillExperienceAward = current_state()->skillExperienceReward;
                        skillExperience = (s32)((u32)record_at(targetCharacterId)->skillExperience[weaponElement] + (u32)skillExperienceAward);
                        if (targetCharacterId == characterId) {
                            skillExperience = (s32)((u32)skillExperience + (u32)skillExperienceAward);
                        }
                        characterSetSkillExperience(targetCharacterId, weaponElement, skillExperience);
                    }
                }
            }
        }
        for (index = 0; index <= 3; index++) {
            if (battleIsSlotActive((s8)index)) {
                characterId = gameState.party[index];
                if (characterId == -1) {
                    break;
                }
                characterRecord = record_at(characterId);
                for (subIndex = 0; subIndex < 5; subIndex++) {
                    results->characters[index].learnedAbilityBits[subIndex] = characterRecord->learnedAbilityBits[subIndex] & ~previousPartyStats[index].learnedAbilityBits[subIndex];
                }
            }
        }
        memFree(previousPartyStats);
        partyRecalcDerivedStats();
        memCopy(gameState.inventory.groups.items, current_state()->consumableItems, 0x140);
        gameState.defeatedEnemyCount = current_state()->defeatedEnemyCount;
        for (index = 0; index < 3; index++) {
            s32 itemId = results->items[index].itemId;
            if (itemId != -1) {
                for (subIndex = 0; subIndex < results->items[index].quantity; subIndex++) {
                    inventoryAddItem(itemId);
                }
            }
        }
        switch (lbl_803097F0.eventId) {
        case 0x1F: case 0x32: case 0x35:
            lbl_8034736A = 4;
            break;
        default:
            lbl_8034736A = 0;
            break;
        }
        lbl_8034737C = 6;
        gameState.victoryCount++;
        if (gameState.victoryCount > 30000) {
            gameState.victoryCount = 30000;
        }
        if (gameState.victoryCount % 10 == 0) {
            gameState.rankScore++;
            if (gameState.rankScore > 255) {
                gameState.rankScore = 255;
            }
            playerCalcRank();
        }
        break;
    }
}
