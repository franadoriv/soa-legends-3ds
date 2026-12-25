#include "game/battle/b_battle_calculations.h"
#include "game/system/game_state.h"
#ifdef PORT_GUEST
#include "port_cheats.h"
#include "port_battle_test.h"
#endif

extern s32 rand(void);
extern s8 playerCalcRank(void);
extern u8 *lbl_80309DE4[];
extern u8 lbl_80309174[];
extern u8 lbl_8030B4D4[];
extern s16 lbl_803097F0[];
extern u8 *lbl_80347390;
extern s32 lbl_80347344;
extern const u8 lbl_802C5790[];
extern const u8 lbl_802C7A90[];
extern const u8 lbl_802C8E54[];
__declspec(section ".sdata2") extern const f32 bEffectResistanceConstants[2];

typedef struct {
    u8 unused0[0xB];
    s8 level;
    u8 unusedC[0x50];
} bEncounterCharacterView;

#define S8(p, o) (*(s8 *)((u8 *)(p) + (o)))
#define S16(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define U32(p, o) (*(u32 *)((u8 *)(p) + (o)))
#define PTR(p, o) (*(u8 **)((u8 *)(p) + (o)))

#define CALCULATE_10F9C(attack, defense, parameter, threshold, result) \
    { \
        s16 roll = rand() % 100; \
        s16 value; \
        if (roll >= 90) roll = 100; \
        if (roll < 10) roll = 0; \
        if ((defense) == 0) (defense) = 1; \
        value = (s16)(((parameter) / 10.0f) * ((attack) * roll) / (defense)); \
        (result) = value > (threshold); \
    }

/* NON_MATCHING: bRollAttackSecondaryEffect - Expanded probability calculation and switch agree; local lifetime and Boolean materialization differ after helper, macro and signed-width probes. */
s8 bRollAttackSecondaryEffect(s16 attackerSlot, s16 targetSlot)
{
    s32 targetIndex = targetSlot;
    s32 effectCode = -1;
    u8 *attackerStats = lbl_80309DE4[attackerSlot];
    u8 *targetStats = lbl_80309DE4[targetIndex];
    if (targetIndex >= 4 && attackerSlot < 4) {
        s32 weaponEffectIndex = S8(lbl_802C5790, S16(attackerStats, 0xB6) * 0x20 + 0x15);
        if (weaponEffectIndex != -1) {
            const u8 *effectDefinition = lbl_802C7A90 + weaponEffectIndex * 0x14;
            s16 attack = S16(attackerStats, 0x94);
            s16 defense = S16(targetStats, 0x96);
            s16 effectMultiplier = S16(targetStats, 0x40 + S8(effectDefinition, 0x12) * 2);
            s8 effectThreshold = S8(effectDefinition, 0x13);
            s32 passed;
            effectCode = S8(effectDefinition, 0x11);
            CALCULATE_10F9C(attack, defense, effectMultiplier, effectThreshold, passed);
            if (passed == 1) {
                S8(lbl_80309174, targetIndex * 0x20 + 9) = effectCode;
            } else {
                effectCode = -1;
            }
        }
    } else if (targetSlot < 4 && attackerSlot >= 4) {
        u8 *effectDefinition = PTR(attackerStats, 0x110);
        effectCode = S8(effectDefinition, 0x58);
        if (effectCode != -1) {
            s16 attack = S16(attackerStats, 0x94);
            s16 defense = S16(targetStats, 0x96);
            s16 effectMultiplier = S16(targetStats, 0x40 + S8(effectDefinition, 0x59) * 2);
            s8 effectThreshold = S8(effectDefinition, 0x5A);
            s32 passed;
            CALCULATE_10F9C(attack, defense, effectMultiplier, effectThreshold, passed);
            if (passed == 1) {
                S8(lbl_80309174, targetIndex * 0x20 + 9) = effectCode;
            } else {
                effectCode = -1;
            }
        }
    }
    if (U32(lbl_80309DE4[targetIndex], 0x1C) & 0x40) {
        switch (effectCode) {
        case 3: case 4: case 5: case 6: case 7: case 8:
        case 9: case 10: case 11: case 12: case 13: case 14:
        case 26: case 62:
        case 68: case 69: case 70: case 71: case 72: case 73:
            effectCode = -1;
        }
    }
    S8(lbl_80309174, targetIndex * 0x20 + 9) = effectCode;
    return effectCode;
}

#ifdef PORT_GUEST
/* The port's cheats (port_cheats.h): the party takes nothing, or strikes with the most a blow can do. */
static s32 cheatedDamage(s32 damage, void *attacker, void *target)
{
    s32 slot, fromParty = 0, toParty = 0;

    if (!port_cheat(PORT_CHEAT_HEALTH) && !port_cheat(PORT_CHEAT_DAMAGE)) return damage;
    for (slot = 0; slot < 4; slot++) {
        fromParty |= lbl_80309DE4[slot] == attacker;
        toParty |= lbl_80309DE4[slot] == target;
    }
    if (toParty) return port_cheat(PORT_CHEAT_HEALTH) ? 0 : damage;
    if (port_battle_orders_on() && damage > 1) return 1;
    return fromParty && port_cheat(PORT_CHEAT_DAMAGE) ? 9999 : damage;
}
#endif

#pragma dont_inline on
/* NON_MATCHING: bScaleAndRandomizeDamage - Record-address add operands remain reversed after permuter and field-address probes; FP arithmetic and signed conversions agree with the reference. */
s16 bScaleAndRandomizeDamage(s32 baseDamage, s32 element, void *attackerStats, void *targetStats)
{
    f32 damage = baseDamage;
    f32 guardMultiplier;
    f32 damageSpread;
    s32 finalDamage;
    if (damage < 0.0f) {
        damage = 0.0f;
    }
    damageSpread = damage;
    damage *= 0.975f;
    damageSpread *= 0.05f;
    damage += damageSpread * (0.000030517578125f * rand());
    if ((rand() & 7) == 0) {
        damage += 1.0f;
    }
    if (element <= 5) {
        damage *= S16(targetStats, 0x28 + element * 2);
        damage /= 10.0f;
    }
    finalDamage = (s16)damage;
    if (U32(targetStats, 0x1C) & 1) {
        guardMultiplier = 0.5f;
        finalDamage = (s16)(damage * guardMultiplier);
    }
    if (finalDamage >= 10000) {
        finalDamage = 9999;
    }
#ifdef PORT_GUEST
    finalDamage = cheatedDamage(finalDamage, attackerStats, targetStats);
#endif
    return finalDamage;
}
#pragma dont_inline reset

/* NON_MATCHING: bCalcPhysicalAttackDamage - Register assignment and short return conversion differ after disabling callee inlining and trying explicit intermediate widths. */
s16 bCalcPhysicalAttackDamage(s16 attackerSlot, s16 targetSlot, s32 hitResult, s32 baseHitResult)
{
    u8 *attackerStats;
    u8 *targetStats;
    s32 attack;
    s32 defense;
    s32 element;
    s16 damage;
    if (hitResult == 0) return 0;
    if (hitResult == 4) return 0;
    attackerStats = lbl_80309DE4[attackerSlot];
    targetStats = lbl_80309DE4[targetSlot];
    attack = S16(attackerStats, 0x94);
    if (attackerSlot <= 3 && S8(((u8 *)&gameState), 0x328 + attackerSlot) == 0) {
        attack += S16(lbl_802C8E54, playerCalcRank() * 0x22 + 0x1A);
    }
    defense = S16(targetStats, 0x96);
    if (baseHitResult == 2) defense = 0;
    damage = attack * 2 - defense;
    if (attackerSlot < 4) {
        element = S8(lbl_80309DE4[attackerSlot], 0x100);
    } else {
        element = S8(PTR(attackerStats, 0x110), 0x17);
    }
    damage = bScaleAndRandomizeDamage(damage, (s16)element, attackerStats, targetStats);
    if (baseHitResult == 2 && damage == 0) damage = 1;
    return damage;
}

s32 bGetCounterattackHitResult(void)
{
    return 1;
}

/* NON_MATCHING: bRollAttackHitResult - Index lifetimes and address-add operand order differ after signed-index and intermediate-type probes; all random-call and flag paths reviewed. */
s32 bRollAttackHitResult(s16 attackerSlot, s16 targetSlot)
{
    s32 attackerIndex = attackerSlot;
    s32 targetIndex = targetSlot;
    s32 accuracy = S16(lbl_80309DE4[attackerIndex], 0x9A);
    s16 evasion = S16(lbl_80309DE4[targetIndex], 0x9C);
    s32 hitResult;
    if (targetIndex <= 3 && S8(((u8 *)&gameState), 0x328 + targetIndex) == 0) {
        evasion += S16(lbl_802C8E54, playerCalcRank() * 0x22 + 0x1E);
    }
    if (rand() % 101 >= (s16)((100 - accuracy + evasion) / 2)) {
        hitResult = 1;
        if (S16(lbl_80309174, attackerIndex * 0x20 + 6) == 0) {
            if (rand() % 101 <= S16(lbl_80309DE4[attackerIndex], 0x86)) hitResult = 2;
        }
    } else {
        hitResult = 0;
        if (!(S16(lbl_80309DE4[targetIndex], 0xAE) & 0x800) ||
            (U32(lbl_80309DE4[targetIndex], 0x1C) & 0x4C00)) hitResult = 1;
    }
    return hitResult;
}

s16 bGetPartyMemberSpiritGain(s16 partySlot)
{
    typedef struct { u8 unused0[0x1C]; s16 spiritGain; u8 unused1E[0x3E]; } bSpiritCharacterView;
    typedef struct { u8 unused0[0x328]; s8 partyMembers[4]; } bSpiritPartyView;
    bSpiritPartyView *partyState = (bSpiritPartyView *)((u8 *)&gameState);
    return ((bSpiritCharacterView *)((u8 *)&gameState))[partyState->partyMembers[partySlot]].spiritGain;
}

s32 compareBySecondS32(const s32 *leftRecord, const s32 *rightRecord)
{
    return leftRecord[1] - rightRecord[1];
}

void bRollEncounterInitiative(void)
{
    s32 initiativeChance;
    s32 roll;
    if (lbl_803097F0[0] != -1) {
        lbl_80347344 = 1;
        return;
    }
    initiativeChance = S8(lbl_8030B4D4, 0x2D5);
    roll = rand() % 101;
    if (initiativeChance == -1) {
        initiativeChance = 30 + ((bEncounterCharacterView *)((u8 *)&gameState))[S8(((u8 *)&gameState), 0x328)].level * 4 - lbl_80347390[0];
        if (initiativeChance < 0) initiativeChance = 0;
        if (initiativeChance > 30) initiativeChance = 30;
    }
    if (initiativeChance > roll) {
        lbl_80347344 = 2;
        return;
    }
    initiativeChance = S8(lbl_8030B4D4, 0x2D6);
    roll = rand() % 101;
    if (initiativeChance == -1) {
        initiativeChance = lbl_80347390[0] - ((bEncounterCharacterView *)((u8 *)&gameState))[S8(((u8 *)&gameState), 0x328)].level * 4;
        if (initiativeChance < 0) initiativeChance = 0;
        if (initiativeChance > 70) initiativeChance = 70;
    }
    if (initiativeChance > roll) {
        lbl_80347344 = 0;
        return;
    } else {
        lbl_80347344 = 1;
    }
}

/* NON_MATCHING: bRollResistedEffectSuccess - Register allocation and common short conversion remain different after branch-shape and intermediate-width probes. */
s32 bRollResistedEffectSuccess(s16 attack, s16 defense, s8 resistance, s8 threshold)
{
    s16 roll = rand() % 100;
    s32 scaledRoll;
    if (roll >= 90) {
        scaledRoll = 100;
    } else if (roll < 10) {
        scaledRoll = 0;
    } else {
        if (defense == 0) defense = 1;
        scaledRoll = (s16)((1.0f - resistance / bEffectResistanceConstants[0]) * (attack * roll) / defense);
    }
    return (s16)scaledRoll >= threshold;
}

s32 bRollScaledEffectSuccess(s16 attack, s16 defense, s16 effectMultiplier, s16 threshold)
{
    s16 roll = rand() % 100;
    s16 scaledRoll;
    if (roll >= 90) roll = 100;
    if (roll < 10) roll = 0;
    if (defense == 0) defense = 1;
    scaledRoll = (s16)((effectMultiplier / 10.0f) * (attack * roll) / defense);
    if (scaledRoll > threshold) {
        return 1;
    } else {
        return 0;
    }
}

/* [V] The preceding numeric literals and signed conversion bias are emitted by
 * MWCC in .sdata2; this last entry includes the unit's trailing zero word. */
__declspec(section ".sdata2") const f32 bEffectResistanceConstants[2] = {255.0f, 0.0f};
