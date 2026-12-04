#include "game/battle/battle_action_helpers.h"
#include "game/system/game_state.h"

typedef battleActorStats Actor;
typedef CharacterRecord Record;
typedef battleCharacterProperties Property;
typedef battleActionSelection battleActionPlan;

extern Actor *lbl_80309DE4[12];
extern battlePartyProperties lbl_8030B4D4;
extern s16 lbl_803097F0[];
extern battleActionPlan lbl_80309174[12];
extern s32 lbl_80347330;
extern UnkTask *lbl_8034736C, *lbl_803475A8;
extern battleActionDefinition36 lbl_802AD440[], lbl_802C7C34[];
extern battleAbilityDefinition lbl_802C4BF0[];
extern battleWeaponDefinition lbl_802C5790[];
extern battleEquipmentDefinition lbl_802C6190[], lbl_802C6E10[];
extern battleWeaponEffectDefinition lbl_802C7A90[];
extern s32 itemGetCategory(u32), inventoryGetItemCount(u32);
extern s32 bGetActorSelectedActionEffect(s16);
extern void battleDynamicMusicTask(UnkTask *), battleStaticMusicTask(UnkTask *);

#define FIVE(v) v, v, v, v, v
#define FIFTEEN(v) FIVE(v), FIVE(v), FIVE(v)
#define TWENTY(v) FIVE(v), FIVE(v), FIVE(v), FIVE(v)
/* [V] Signed selection IDs, including the readable zero at index247.
 * The lookup has only a-1 guard, so this last word is not replaced by an
 * assumed invalid-index rule. [I] Historical array declaration unknown. */
const s32 battleEventSoundGroups[248] = {
    -1, -1, 0, 1, 2, 3, 4, -1, -1, 5, 6, -1, -1, 8, 9, 27,
    -1, 10, 12, 13, 14, 17, 16, 19, 20, 22, 24, 21, 26, 23, 25, 29,
    FIFTEEN(-1), -1,
    23, 25, 29, 23, 25, 29,
    FIFTEEN(-1), -1, -1, -1,
    TWENTY(70), FIFTEEN(105), FIFTEEN(50), FIFTEEN(85), FIFTEEN(65),
    FIFTEEN(-1), FIFTEEN(110), TWENTY(30), FIFTEEN(35), FIFTEEN(40),
    FIVE(45), 45, 45, 45, 40, 40, FIVE(45), 0
};
#undef FIVE
#undef FIFTEEN
#undef TWENTY

s32 battleGetEventSoundGroup(void)
{
    s32 eventId = lbl_803097F0[0];
    if (eventId == -1) return -1;
    return battleEventSoundGroups[eventId];
}

s32 equipCanSlotEquipItem(s32 slot, u32 itemId)
{
    s32 characterMaskShift;
    s32 characterId = gameState.party[slot];
    s32 category;
    s32 availableCount;
    s32 otherSlot;

    /* [V] Both emitted shifts retain the original SLW operation/count for
     * every byte selector. [I] Oversized/negative-count C portability is open. */
    characterMaskShift = 5 - characterId;
    category = itemGetCategory(itemId);
    availableCount = inventoryGetItemCount(itemId);

    switch (category) {
    case 0:
        if (characterId == lbl_802C5790[(s16)itemId].characterId) return 1;
        break;
    case 1:
        if (lbl_802C6190[(s16)(itemId - 80U)].characterMask & (1U << characterMaskShift)) {
            for (otherSlot = 0; otherSlot < 4; otherSlot++) {
                if (lbl_80309DE4[otherSlot] != 0 && lbl_80309DE4[otherSlot]->armorId == (s16)itemId && slot != otherSlot) {
                    if ((s8)--availableCount <= 0) return 0;
                }
            }
            return 1;
        }
        break;
    case 2:
        if (lbl_802C6E10[(s16)(itemId - 160U)].characterMask & (1U << characterMaskShift)) {
            for (otherSlot = 0; otherSlot < 4; otherSlot++) {
                if (lbl_80309DE4[otherSlot] != 0 && lbl_80309DE4[otherSlot]->accessoryId == (s16)itemId && slot != otherSlot) {
                    if ((s8)--availableCount <= 0) return 0;
                }
            }
            return 1;
        }
        break;
    }
    return 0;
}

#define COPY2(dst, src, i) (dst)[i] = (src)[i]; (dst)[(i)+1] = (src)[(i)+1]
#define COPY4(dst, src, i) COPY2(dst, src, i); COPY2(dst, src, (i)+2)
#define COPY6(dst, src) COPY4(dst, src, 0); COPY2(dst, src, 4)
#define COPY16(dst, src) COPY4(dst, src, 0); COPY4(dst, src, 4); COPY4(dst, src, 8); COPY4(dst, src, 12)

/* The record's magic points are signed bytes (game/system/character_record.h). This function reads and
 * writes them as unsigned ones: only so does it compile to the original's code. */
#define MP_BYTE(field) (*(u8 *)&(field))

void battleStorePartySlotStats(s32 slot)
{
    s32 characterId = gameState.party[slot];
    Actor *actor;
    Record *record;
    Property *property;

    if (characterId < 0) return;
    actor = lbl_80309DE4[slot];
    record = &gameState.characters[characterId];
    property = &lbl_8030B4D4.characters[characterId];
    record->weaponId = actor->weaponId; record->armorId = actor->armorId;
    record->accessoryId = actor->accessoryId; MP_BYTE(record->currentMp) = actor->currentMp;
    if ((s32)actor->currentHp == 0) actor->currentHp = 1;
    record->currentHp = actor->currentHp; record->stat20 = actor->unkB4;
    record->unkC = actor->unk106; record->stat22 = actor->unk108;
    record->weaponElement = actor->weaponElement; MP_BYTE(record->currentMp) = actor->currentMp; MP_BYTE(record->maximumMp) = actor->maximumMp;
    if ((s8)MP_BYTE(record->currentMp) > (s8)MP_BYTE(record->maximumMp)) MP_BYTE(record->currentMp) = MP_BYTE(record->maximumMp);
    property->unk0 = (s8)actor->unkB8; property->unk2 = actor->unkB9;
    property->unkE = actor->unkBA;
    COPY6(property->elementMultipliers, actor->baseElementMultipliers);
    COPY16(property->effectMultipliers, actor->baseEffectMultipliers);
    COPY4(property->primaryStats, actor->basePrimaryStats, 0); property->primaryStats[4] = actor->basePrimaryStats[4];
    COPY6(property->combatStats, actor->baseCombatStats);
}
#undef COPY2
#undef COPY4
#undef COPY6
#undef COPY16

u32 battleGetSelectedActionKind(void)
{
    return lbl_80309174[lbl_80347330].actionKind;
}

s32 battleGetEnemySkillEffect(u32 skillId)
{
    return lbl_802AD440[skillId + 36U].skillEffect;
}

s32 battleGetItemEffect(u32 itemId)
{
    return lbl_802C7C34[(s32)itemId - 240].itemEffect;
}

s32 battleGetAbilityEffect(u32 abilityId)
{
    return lbl_802C4BF0[abilityId].effect;
}

/* NON_MATCHING: battleGetActorActionEffect - shared zero exit changes only branch layout. */
s32 battleGetActorActionEffect(s32 slot)
{
    s32 attackEffect;

    switch ((s32)lbl_80309174[slot].actionKind) {
    case 3:
        if (slot <= 3) {
            attackEffect = lbl_802C5790[lbl_80309DE4[slot]->weaponId].attackEffectIndex;
            if (attackEffect != -1) return lbl_802C7A90[attackEffect].effect;
            break;
        }
        attackEffect = ((battleEnemyAttackDefinition *)lbl_80309DE4[slot]->definition)->attackEffect;
        if (attackEffect != -1) return attackEffect;
        break;
    default:
        return (s8)bGetActorSelectedActionEffect(slot);
    }
    return 0;
}

s32 battleGetActionTargetMode(s32 slot)
{
    s32 targetMode;
    s16 actionId;

    switch (lbl_80309174[slot].actionKind) {
    case 3:
        targetMode = 3;
        if (lbl_80309174[slot].targetSlot < 4) targetMode = 1;
        return targetMode;
    case 12:
        actionId = lbl_80309174[slot].actionId + 36;
        return lbl_802AD440[actionId].skillTargetMode;
    case 8:
        actionId = lbl_80309174[slot].actionId - 60;
        return lbl_802C4BF0[(s16)(actionId + 60)].targetMode;
    case 1:
    case 2:
        actionId = lbl_80309174[slot].actionId;
        if (slot >= 4) return lbl_802AD440[actionId].skillTargetMode;
        targetMode = lbl_802C4BF0[actionId].targetMode;
        if (lbl_80309DE4[slot]->statusFlags & 0x400000) {
            switch (targetMode) {
            case 3: targetMode = 1; break;
            case 4: targetMode = 2; break;
            default: if (targetMode >= 32 && targetMode < 96) targetMode = 96; break;
            }
        }
        return (u8)targetMode;
    case 5:
        return lbl_802C7C34[(s32)lbl_80309174[slot].actionId - 240].itemTargetMode;
    }
    return 0;
}

s32 battleIsActorActive(Actor *actor)
{
    if (actor != 0) {
        if (!(actor->statusFlags & 0x2100)) return 1;
    }
    return 0;
}

s32 battleIsSlotActive(s8 slot)
{
    if (slot >= 0 && slot <= 11) {
        Actor *actor = lbl_80309DE4[slot];
        if (actor != 0 && !(actor->statusFlags & 0x2100)) return 1;
    }
    return 0;
}

void battleCreateMusicTask(s32 dynamicMusic)
{
    if (dynamicMusic == 1) lbl_8034736C = taskCreateAfterCurrent(lbl_803475A8, battleDynamicMusicTask);
    else if (dynamicMusic == 0) lbl_8034736C = taskCreateAfterCurrent(lbl_803475A8, battleStaticMusicTask);
}

s32 battleCompareMenuSortKeys(battleMenuSortEntry *left, battleMenuSortEntry *right)
{
    return left->sortKey - right->sortKey;
}
