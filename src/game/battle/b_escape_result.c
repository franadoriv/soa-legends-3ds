#include "game/battle/b_escape_result.h"

extern void battleStorePartySlotStats(s32);
extern void *memCopy(void *, void *, u32);
extern s32 playerCalcRank(void);
extern void partyRecalcDerivedStats(void);

/* [I] These small query/copy helpers describe repeated operations.
 * Historical helper boundaries and names are unknown. */
static s32 active_actor(bResultActorView *actor)
{
    if (actor != 0 && !(actor->statusFlags & 0x100)) {
        return 1;
    }
    return 0;
}

static s32 qualifying_roster(bResultEnemyRosterView *roster)
{
    bResultEnemyPairView *enemyPair = roster->enemyPairs;
    s32 pairIndex;
    for (pairIndex = 4; pairIndex < 8; pairIndex++, enemyPair++) {
        switch (enemyPair->firstEnemyId) {
        case 0x1D: case 0x1E: case 0x29: case 0x3A:
        case 0x59: case 0x6D: case 0x79: case 0xFF:
            break;
        default:
            return 0;
        }
        switch (enemyPair->secondEnemyId) {
        case 0x1D: case 0x1E: case 0x29: case 0x3A:
        case 0x59: case 0x6D: case 0x79: case 0xFF:
            break;
        default:
            return 0;
        }
    }
    return 1;
}

static void copy_entry(bResultCharacterRecordView *record,
                       bResultCharacterPropertiesView *property,
                       bResultCharacter *out)
{
    s32 skillIndex;
    out->level = record->level;
    for (skillIndex = 0; skillIndex < 6; skillIndex++) {
        out->skillLevels[skillIndex] = record->skillLevels[skillIndex];
        out->skillExperienceRemaining[skillIndex] = property->skillExperienceRemaining[skillIndex];
    }
}

/* NON_MATCHING: bFinalizePartyEscape - Discarded masks, inlined loop scheduling and temporary registers differ after five source forms; complete access and callee register review retained. */
void bFinalizePartyEscape(void)
{
    s32 partySlot;
    bResultActorView **actors = lbl_80309DE4;
    bResultSummary *results = &lbl_803082F8;
    bResultCharacterRecordView *records;
    bResultCharacterPropertiesView *properties;
    bResultGameFlagsView *gameFlags;

    for (partySlot = 0; partySlot < 4; partySlot++) {
        results->characters[partySlot].characterId = -1;
        active_actor(actors[partySlot]);
    }
    lbl_803082F8.experiencePerMember = 0;
    lbl_803082F8.skillExperienceAward = 0;
    lbl_803082F8.moneyAward = 0;
    for (partySlot = 0; partySlot < 3; partySlot++) {
        lbl_803082F8.items[partySlot].itemId = -1;
        lbl_803082F8.items[partySlot].quantity = 0;
    }
    lbl_803082F8.flags = 0;
    if (qualifying_roster(lbl_80347384)) {
        lbl_803082F8.flags |= 2;
    }
    lbl_803082F8.progressionTablesAddress = lbl_803474D8;

    records = (bResultCharacterRecordView *)&gameState;
    gameFlags = &lbl_80310B3C;
    properties = lbl_8030B4D4;
    for (partySlot = 0; partySlot <= 3; partySlot++) {
        s32 characterId;
        bResultCharacterRecordView *record;
        bResultCharacterPropertiesView *property;
        bResultCharacter *out;
        if (lbl_80347370 == 0 && !(gameFlags->unkC8 & 0x200)) {
            battleStorePartySlotStats(partySlot);
        }
        characterId = gameState.party[partySlot];
        if (characterId == -1) {
            break;
        }
        out = &results->characters[partySlot];
        out->characterId = characterId;
        out->active = 0;
        record = &records[characterId];
        property = &properties[characterId];
        if (actors[partySlot] != 0 && !(actors[partySlot]->statusFlags & 0x100)) {
            out->active = 1;
        }
        out->weaponElement = actors[partySlot]->weaponElement;
        out->level = record->level;
        out->experience = record->experience;
        out->experienceRemaining = property->experienceRemaining;
        copy_entry(record, property, out);
        out->primaryStat0Gain = 0;
        out->primaryStat1Gain = 0;
        out->primaryStat2Gain = 0;
        out->primaryStat3Gain = 0;
        out->primaryStat4Gain = 0;
        out->maximumHpGain = 0;
        out->maximumMpGain = 0;
        out->maximumSpiritGain = 0;
        out->initialSpiritGain = 0;
        out->learnedAbilityBits[0] = 0;
        out->learnedAbilityBits[1] = 0;
        out->learnedAbilityBits[2] = 0;
        out->learnedAbilityBits[3] = 0;
        out->learnedAbilityBits[4] = 0;
    }

    memCopy(gameState.inventory.groups.items, lbl_80347390->consumableItems, 0x140);
    gameState.defeatedEnemyCount = lbl_80347390->defeatedEnemyCount;
    gameState.escapeCount++;
    if (gameState.escapeCount > 30000) {
        gameState.escapeCount = 30000;
    }
    if (gameState.escapeCount % 3 == 0) {
        gameState.rankScore--;
        if (gameState.rankScore < 0) {
            gameState.rankScore = 0;
        }
        playerCalcRank();
    }
    partyRecalcDerivedStats();
    lbl_8034736A = 0;
    lbl_8034737C = 6;
}
