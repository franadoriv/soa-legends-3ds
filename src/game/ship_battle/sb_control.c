#include "game/ship_battle/sb_control.h"
#include "game/memory.h"
#ifdef PORT_GUEST
#include "port_cheats.h"
#include "port_naval.h"
#endif

typedef sbCommandResult Result;
typedef sbCommandPhase Row;
typedef sbCommandResultGroup Group;
typedef sbShipStats Stats;
typedef sbPlayerInventory Inventory;
typedef sbCombatState Root;
typedef sbScenePhase Event;
typedef sbSceneSchedule Sequence;
typedef sbEntryNode Node;
typedef sbShipRegistryEntry Registry;
typedef sbMenuOption Pair;
typedef struct sbMagicEffectDefinition {
    u8 unk0[0x29]; s8 effectTurns; s16 effectAmount; u8 unk2C[4];
} sbMagicEffectDefinition;
typedef struct sbItemOrCrewEffectDefinition {
    u8 unk0[0x13]; s8 itemEffectTurns; u8 unk14[4]; s8 crewEffectTurns;
    u8 unk19[3]; s16 effectAmount; u8 unk1E[6];
} sbItemOrCrewEffectDefinition;
typedef struct sbScriptVariables {
    u8 unk0[0x15D8]; s32 shipCurrentHp, shipCombatMaxHp, weaponPower0, weaponPower1;
    s32 weaponPower2, weaponPower3, weaponAccuracy0, weaponAccuracy1, weaponAccuracy2, weaponAccuracy3;
    s32 physicalDefense, magicDefense, speed, spirit, actionInfoCode, battleFrame;
} sbScriptVariables;
typedef struct sbHudState { u8 unk0[0x100]; u8 unk100, unk101, unk102; } sbHudState;
typedef struct sbFieldScriptState { u32 unk0; s32 number; s8 part; } sbFieldScriptState;
typedef struct sbOuterModeState { u8 unk0[0x18]; s32 mode; } sbOuterModeState;

extern Root *lbl_8034727C;
extern sbMagicEffectDefinition lbl_802C4BF0[];
extern sbItemOrCrewEffectDefinition lbl_802C7C34[], lbl_802D8A2C[], lbl_802D8E64[];
extern char lbl_802B3578[], lbl_802B3588[], lbl_802B3640[], lbl_802B3664[];
extern char lbl_802B37F8[], lbl_802B3838[], lbl_802E5E68[];
extern void (*sbCommandEffectHandlers[])(Result *, s32);
extern s32 lbl_802E5EA8[];
extern Registry lbl_80308EF8[];
extern Sequence lbl_80308F98[];
extern sbScriptVariables lbl_8030CEA0;
extern sbHudState lbl_80310A1C;
extern sbFieldScriptState lbl_80311AC0;
extern sbOuterModeState lbl_80311AD4;
extern u32 lbl_80346F74;
extern s32 lbl_8034728C, lbl_80347290, lbl_80347294;
extern u32 lbl_80347298;
extern s32 lbl_8034729C;
extern UnkTask *lbl_803472A0;
extern Event *lbl_803472A4;
extern Sequence *lbl_803472A8;
extern s32 lbl_803472B4, lbl_803472BC, lbl_803472C0, lbl_803472C4, lbl_803472C8;
extern Pair *lbl_803472CC;
extern s32 lbl_803472D0, lbl_803472D4, lbl_803472E4;
extern f32 lbl_803472E0;

/* [V] Each owned sbss symbol occupies eight bytes, including its spare word. */
s32 sbPendingSceneIndex[2];
Node **sbEntryNodeRoots[2];

extern s32 rand(void), strcmp(const char *, const char *);
extern s32 sprintf(char *, const char *, ...);
extern void *memset(void *, s32, u32), *fn_801E1584(void *, u32);
extern Inventory *sbMenuGetSnapshot(void);
extern Stats *sbMenuGetEnemyShipStats(void);
extern Registry *shipFindById(u32);
extern UnkTask *mldFindTaskById(u32);
extern void *mldLookupEntryById(u32);
extern void debugPrintf(const char *, ...);
extern void cameraBeginModeRequest(s32), mapSavePlayerPose(void);
extern void mapRequestWarpByName(char *), mapRequestWarpSavingPlayerPose(char *), scptSetSystemVar15(s32);
extern void sbMenuSetOptionRowIndices(s32, s32), sbMenuBeginCommandSelection(s32 *);
extern s32 sbGetPhaseBoundaryKind(void);
extern void sbStartSceneClock(void), sbPauseSceneClock(void), sbResetSceneClock(void), sbSelectPhaseForSceneFrame(void);
extern void sbCopySceneRecordAndAimMasks(s32, s32), sbApplySceneRoute(s32), sbApplyPendingShipPaths(void);
extern void sbQueueShipPathWork(s32, void *);
extern s32 sbGetPhaseCommandMode(s32, s32), sbGetPhaseCommandKind(s32, s32);

#define CONTROL(t) ((sbCameraControl *)(t)->unk24)
#define ACTOR(t) ((sbActorWork *)(t)->unk24)

/* [V] Only the remainder is observed after divw/mullw/subf. For divisor zero
 * its product is zero regardless of divw's undefined quotient. Callers prove
 * no INT_MIN/-1 pair: rand returns 0..32767; the other divisor is the 0..6
 * count initialized by the six flag tests in sbInitBattleScene. */
static s32 wordRemainder(s32 dividend, s32 divisor)
{
    if (divisor == 0) return dividend;
    return dividend % divisor;
}

#pragma fp_contract off
#pragma dont_inline on

/* NON_MATCHING: sbCalcDamage - Typed row selection and floating-point temporaries change register/stack layout. */
s32 sbCalcDamage(s32 power, s32 defense, s32 attribute, s32 index, Result *result)
{
    f32 base, value, randomScale, randomPart, fixedPart;
    s16 multiplier;
    s32 damage, halve = 0;
    Stats *target;
    Row *row;
    s32 attack = (s32)((u32)power * 2U - (u32)defense);
    if (attack < 0) attack = 0;
    row = &lbl_8034727C->phaseRows[index];
    if (result->side == 0) {
        target = lbl_8034727C->enemyStats;
        multiplier = row->playerDamageScale;
        if ((u8)row->enemyCommand.kind == 3) halve = 1;
    } else {
        target = lbl_8034727C->playerStats;
        multiplier = row->enemyDamageScale;
        if ((u8)row->playerCommand.kind == 3) halve = 1;
    }
    base = ((f32)attack * (f32)multiplier) / 10.0f;
    randomScale = 0.000030517578125f * (f32)rand();
    randomPart = base * randomScale;
    fixedPart = (f32)((f64)base * 0.975);
    damage = (s32)((f32)(s32)(0.05 * (f64)randomPart) + fixedPart);
    if (!(rand() & 7)) damage = (s32)((u32)damage + 1U);
    if (attribute < 0) attribute = 0;
    value = (f32)damage;
    if (attribute < 6) value = (value * (f32)target->resistance[attribute]) / 10.0f;
    if (halve != 0) value *= 0.5f;
#ifdef PORT_GUEST
    if (result->side != 0 && port_cheat(PORT_CHEAT_HEALTH)) return 0;
    if (result->side == 0 && port_cheat(PORT_CHEAT_DAMAGE)) return 999; /* ten times as much on the hull */
#endif
    return (s32)value;
}

/* NON_MATCHING: sbEffectRestoreAllSpirit - pass 1: coverage marker retained; strict comparison now matches the direct typed group-field form. */
void sbEffectRestoreAllSpirit(Result *unused, s32 index)
{
    Inventory *inventory = sbMenuGetSnapshot();
    lbl_8034727C->playerResults[index].spiritDelta = (s16)(lbl_8034727C->playerResults[index].spiritDelta + (inventory->maxSpirit - inventory->currentSpirit));
}

/* [V] The sole dispatcher 80146290-801462B0 leaves the callback-array
 * address in r5. Unhandled kinds add its low halfword, not an invented zero. */
/* NON_MATCHING: sbEffectRestoreSpirit - pass 1: explicit dispatcher live-in fallback and typed external table indexing. */
void sbEffectRestoreSpirit(Result *result, s32 index)
{
    s32 value = (s32)(u32)sbCommandEffectHandlers;
    Group *group;
    switch (result->kind) {
    case 5: value = lbl_802C4BF0[result->parameterId].effectAmount; break;
    case 1: value = lbl_802D8A2C[result->parameterId - 0x1E0].effectAmount; break;
    case 2: value = lbl_802C7C34[result->parameterId - 0xF0].effectAmount; break;
    case 7: value = lbl_802D8E64[result->parameterId].effectAmount; break;
    }
    group = &lbl_8034727C->playerResults[index];
    group->spiritDelta = (s16)((u32)(s32)group->spiritDelta + (u32)value);
}

/* NON_MATCHING: sbEffectRepairHp - pass 1: coverage marker retained; strict comparison now matches the typed tables and observed pointer-word fallback. */
void sbEffectRepairHp(Result *result, s32 index)
{
    u32 value = (u32)result;
    Group *group;
    if (result->side == 0) group = &lbl_8034727C->playerResults[index];
    else group = &lbl_8034727C->enemyResults[index];
    switch (result->kind) {
    case 5: value = lbl_802C4BF0[result->parameterId].effectAmount; break;
    case 1: value = lbl_802D8A2C[result->parameterId - 0x1E0].effectAmount; break;
    case 2: value = lbl_802C7C34[result->parameterId - 0xF0].effectAmount; break;
    case 7: value = lbl_802D8E64[result->parameterId].effectAmount; break;
    }
    group->hpRecovery = (s32)(value * 10U);
}

/* NON_MATCHING: sbEffectRepairAllHp - pass 1: coverage marker retained; strict comparison now matches the typed side selection and observed pointer-word fallback. */
void sbEffectRepairAllHp(Result *result, s32 index)
{
    Stats *stats;
    Group *group;
    u32 value = (u32)result;
    if (result->side == 0) {
        stats = lbl_8034727C->playerStats;
        group = &lbl_8034727C->playerResults[index];
    } else {
        stats = lbl_8034727C->enemyStats;
        group = &lbl_8034727C->enemyResults[index];
    }
    switch (result->kind) {
    case 1: case 2: case 5: case 7:
        value = (u32)stats->maxHp - (u32)stats->currentHp;
        break;
    }
    group->hpRecovery = (s32)value;
}

/* NON_MATCHING: sbEffectBlockMagic - pass 1: expanded typed draft retains all status paths; remaining scheduling/register differences after two forms. */
void sbEffectBlockMagic(Result *result, s32 unused) {
    u8 commandKind;
    u8 hitStatus;
    sbMagicEffectDefinition *magicDefinitions;
    sbItemOrCrewEffectDefinition *itemDefinition;
    Stats *targetStats;
    s16 *targetFlags;

    if ((s8) result->side == 0) {
        targetStats = lbl_8034727C->enemyStats;
        targetFlags = &lbl_8034727C->flags[1];
    } else {
        targetFlags = &lbl_8034727C->flags[0];
        targetStats = lbl_8034727C->playerStats;
    }
    commandKind = result->kind;
    switch ((s8) commandKind) {                         /* irregular */
    case 5:
        hitStatus = result->hitStatus;
        if (((s8) hitStatus != 0) && ((s8) hitStatus != 4)) {
            magicDefinitions = lbl_802C4BF0;
            if ((s16) targetStats->magicBlockTurns > (s8) magicDefinitions[result->parameterId].effectTurns) {
                result->hitStatus = 0U;
                return;
            }
            result->hitStatus = 1U;
            targetStats->magicBlockTurns = (s16) (s8) magicDefinitions[result->parameterId].effectTurns;
            *targetFlags = (s16) (*targetFlags | 8);
            return;
        }
    case 7:
    case 2:
        return;
    case 1:
        itemDefinition = &lbl_802D8A2C[result->parameterId - 0x1E0];
        if ((s16) targetStats->magicBlockTurns > (s8) itemDefinition->itemEffectTurns) {
            result->hitStatus = 0U;
            return;
        }
        result->hitStatus = 1U;
        targetStats->magicBlockTurns = (s16) (s8) itemDefinition->itemEffectTurns;
        *targetFlags = (s16) (*targetFlags | 8);
        return;
    }
}

/* [V] Halfword division by two is bounded by [-16384,16383]. The additions
 * fit signed int, then narrow exactly as the original sth instructions. */
/* NON_MATCHING: sbEffectBoostAttackDefense - pass 1: expanded typed draft retains all status paths; remaining scheduling/register differences after two forms. */
void sbEffectBoostAttackDefense(Result *result, s32 unused) {
    s16 magicBoostTurns;
    s16 itemWeaponPower0;
    s16 itemWeaponPower1;
    s16 itemWeaponPower2;
    s16 itemWeaponPower3;
    s16 itemWeaponPower4;
    s16 crewBoostTurns;
    s16 crewBaseDefense;
    s16 crewWeaponPower0;
    s16 crewWeaponPower1;
    s16 crewWeaponPower2;
    s16 crewWeaponPower3;
    s16 crewWeaponPower4;
    s16 magicBaseDefense;
    s16 magicWeaponPower0;
    s16 magicWeaponPower1;
    s16 magicWeaponPower2;
    s16 magicWeaponPower3;
    s16 magicWeaponPower4;
    s16 itemBoostTurns;
    s16 itemBaseDefense;
    u8 commandKind;
    sbMagicEffectDefinition *magicDefinitions;
    sbItemOrCrewEffectDefinition *itemDefinition;
    sbItemOrCrewEffectDefinition *crewDefinitions;
    Stats *actingStats;
    s16 *actingFlags;

    if ((s8) result->side == 0) {
        actingStats = lbl_8034727C->playerStats;
        actingFlags = &lbl_8034727C->flags[0];
    } else {
        actingStats = lbl_8034727C->enemyStats;
        actingFlags = &lbl_8034727C->flags[1];
    }
    if (*actingFlags & 4) {
        result->hitStatus = 0;
        return;
    }
    commandKind = result->kind;
    switch ((s8) commandKind) {                         /* irregular */
    case 5:
        if ((s16) actingStats->weakenTurns > 0) {
            result->hitStatus = 0;
            return;
        }
        magicBoostTurns = actingStats->attackDefenseBoostTurns;
        magicDefinitions = lbl_802C4BF0;
        if (magicBoostTurns > (s8) magicDefinitions[result->parameterId].effectTurns) {
            result->hitStatus = 0;
            return;
        }
        if (magicBoostTurns == 0) {
            magicBaseDefense = actingStats->physicalDefense;
            actingStats->physicalDefenseDelta = (s16) ((s32) (((u32) magicBaseDefense >> 0x1FU) + magicBaseDefense) >> 1);
            actingStats->physicalDefense = (s16) (actingStats->physicalDefense + actingStats->physicalDefenseDelta);
            magicWeaponPower0 = actingStats->weapons[0].power;
            actingStats->weapons[0].powerDelta = (s16) ((s32) (((u32) magicWeaponPower0 >> 0x1FU) + magicWeaponPower0) >> 1);
            actingStats->weapons[0].power = (s16) (actingStats->weapons[0].power + actingStats->weapons[0].powerDelta);
            magicWeaponPower1 = actingStats->weapons[1].power;
            actingStats->weapons[1].powerDelta = (s16) ((s32) (((u32) magicWeaponPower1 >> 0x1FU) + magicWeaponPower1) >> 1);
            actingStats->weapons[1].power = (s16) (actingStats->weapons[1].power + actingStats->weapons[1].powerDelta);
            magicWeaponPower2 = actingStats->weapons[2].power;
            actingStats->weapons[2].powerDelta = (s16) ((s32) (((u32) magicWeaponPower2 >> 0x1FU) + magicWeaponPower2) >> 1);
            actingStats->weapons[2].power = (s16) (actingStats->weapons[2].power + actingStats->weapons[2].powerDelta);
            magicWeaponPower3 = actingStats->weapons[3].power;
            actingStats->weapons[3].powerDelta = (s16) ((s32) (((u32) magicWeaponPower3 >> 0x1FU) + magicWeaponPower3) >> 1);
            actingStats->weapons[3].power = (s16) (actingStats->weapons[3].power + actingStats->weapons[3].powerDelta);
            magicWeaponPower4 = actingStats->weapons[4].power;
            actingStats->weapons[4].powerDelta = (s16) ((s32) (((u32) magicWeaponPower4 >> 0x1FU) + magicWeaponPower4) >> 1);
            actingStats->weapons[4].power = (s16) (actingStats->weapons[4].power + actingStats->weapons[4].powerDelta);
        }
        actingStats->attackDefenseBoostTurns = (s16) (s8) magicDefinitions[result->parameterId].effectTurns;
        *actingFlags = (s16) (*actingFlags | 1);
        result->hitStatus = 1;
        return;
    case 1:
        if ((s16) actingStats->weakenTurns > 0) {
            result->hitStatus = 0;
            return;
        }
        itemBoostTurns = actingStats->attackDefenseBoostTurns;
        itemDefinition = &lbl_802D8A2C[result->parameterId - 0x1E0];
        if (itemBoostTurns > (s8) itemDefinition->itemEffectTurns) {
            result->hitStatus = 0;
            return;
        }
        if (itemBoostTurns == 0) {
            itemBaseDefense = actingStats->physicalDefense;
            actingStats->physicalDefenseDelta = (s16) ((s32) (((u32) itemBaseDefense >> 0x1FU) + itemBaseDefense) >> 1);
            actingStats->physicalDefense = (s16) (actingStats->physicalDefense + actingStats->physicalDefenseDelta);
            itemWeaponPower0 = actingStats->weapons[0].power;
            actingStats->weapons[0].powerDelta = (s16) ((s32) (((u32) itemWeaponPower0 >> 0x1FU) + itemWeaponPower0) >> 1);
            actingStats->weapons[0].power = (s16) (actingStats->weapons[0].power + actingStats->weapons[0].powerDelta);
            itemWeaponPower1 = actingStats->weapons[1].power;
            actingStats->weapons[1].powerDelta = (s16) ((s32) (((u32) itemWeaponPower1 >> 0x1FU) + itemWeaponPower1) >> 1);
            actingStats->weapons[1].power = (s16) (actingStats->weapons[1].power + actingStats->weapons[1].powerDelta);
            itemWeaponPower2 = actingStats->weapons[2].power;
            actingStats->weapons[2].powerDelta = (s16) ((s32) (((u32) itemWeaponPower2 >> 0x1FU) + itemWeaponPower2) >> 1);
            actingStats->weapons[2].power = (s16) (actingStats->weapons[2].power + actingStats->weapons[2].powerDelta);
            itemWeaponPower3 = actingStats->weapons[3].power;
            actingStats->weapons[3].powerDelta = (s16) ((s32) (((u32) itemWeaponPower3 >> 0x1FU) + itemWeaponPower3) >> 1);
            actingStats->weapons[3].power = (s16) (actingStats->weapons[3].power + actingStats->weapons[3].powerDelta);
            itemWeaponPower4 = actingStats->weapons[4].power;
            actingStats->weapons[4].powerDelta = (s16) ((s32) (((u32) itemWeaponPower4 >> 0x1FU) + itemWeaponPower4) >> 1);
            actingStats->weapons[4].power = (s16) (actingStats->weapons[4].power + actingStats->weapons[4].powerDelta);
        }
        actingStats->attackDefenseBoostTurns = (s16) (s8) itemDefinition->itemEffectTurns;
        *actingFlags = (s16) (*actingFlags | 1);
        result->hitStatus = 1;
        return;
    case 7:
        if ((s16) actingStats->weakenTurns > 0) {
            result->hitStatus = 0;
            return;
        }
        crewBoostTurns = actingStats->attackDefenseBoostTurns;
        crewDefinitions = lbl_802D8E64;
        if (crewBoostTurns > (s8) crewDefinitions[result->parameterId].crewEffectTurns) {
            result->hitStatus = 0;
            return;
        }
        if (crewBoostTurns == 0) {
            crewBaseDefense = actingStats->physicalDefense;
            actingStats->physicalDefenseDelta = (s16) ((s32) (((u32) crewBaseDefense >> 0x1FU) + crewBaseDefense) >> 1);
            actingStats->physicalDefense = (s16) (actingStats->physicalDefense + actingStats->physicalDefenseDelta);
            crewWeaponPower0 = actingStats->weapons[0].power;
            actingStats->weapons[0].powerDelta = (s16) ((s32) (((u32) crewWeaponPower0 >> 0x1FU) + crewWeaponPower0) >> 1);
            actingStats->weapons[0].power = (s16) (actingStats->weapons[0].power + actingStats->weapons[0].powerDelta);
            crewWeaponPower1 = actingStats->weapons[1].power;
            actingStats->weapons[1].powerDelta = (s16) ((s32) (((u32) crewWeaponPower1 >> 0x1FU) + crewWeaponPower1) >> 1);
            actingStats->weapons[1].power = (s16) (actingStats->weapons[1].power + actingStats->weapons[1].powerDelta);
            crewWeaponPower2 = actingStats->weapons[2].power;
            actingStats->weapons[2].powerDelta = (s16) ((s32) (((u32) crewWeaponPower2 >> 0x1FU) + crewWeaponPower2) >> 1);
            actingStats->weapons[2].power = (s16) (actingStats->weapons[2].power + actingStats->weapons[2].powerDelta);
            crewWeaponPower3 = actingStats->weapons[3].power;
            actingStats->weapons[3].powerDelta = (s16) ((s32) (((u32) crewWeaponPower3 >> 0x1FU) + crewWeaponPower3) >> 1);
            actingStats->weapons[3].power = (s16) (actingStats->weapons[3].power + actingStats->weapons[3].powerDelta);
            crewWeaponPower4 = actingStats->weapons[4].power;
            actingStats->weapons[4].powerDelta = (s16) ((s32) (((u32) crewWeaponPower4 >> 0x1FU) + crewWeaponPower4) >> 1);
            actingStats->weapons[4].power = (s16) (actingStats->weapons[4].power + actingStats->weapons[4].powerDelta);
        }
        actingStats->attackDefenseBoostTurns = (s16) (s8) crewDefinitions[result->parameterId].crewEffectTurns;
        *actingFlags = (s16) (*actingFlags | 1);
        result->hitStatus = 1;
        return;
    case 2:
        return;
    }
}

/* NON_MATCHING: sbEffectBoostSpeed - pass 1: expanded typed draft retains all status paths; remaining scheduling/register differences after two forms. */
void sbEffectBoostSpeed(Result *result, s32 unused) {
    u8 commandKind;
    sbMagicEffectDefinition *magicDefinitions;
    sbItemOrCrewEffectDefinition *itemDefinition;
    Stats *actingStats;
    s16 *actingFlags;

    if ((s8) result->side == 0) {
        actingFlags = &lbl_8034727C->flags[0];
        actingStats = lbl_8034727C->playerStats;
    } else {
        actingStats = lbl_8034727C->enemyStats;
        actingFlags = &lbl_8034727C->flags[1];
    }
    if (*actingFlags & 4) {
        result->hitStatus = 0;
        return;
    }
    commandKind = result->kind;
    switch ((s8) commandKind) {                         /* irregular */
    case 5:
        if ((s16) actingStats->weakenTurns > 0) {
            result->hitStatus = 0;
            return;
        }
        magicDefinitions = lbl_802C4BF0;
        if ((s16) actingStats->speedBoostTurns > (s8) magicDefinitions[result->parameterId].effectTurns) {
            result->hitStatus = 0;
            return;
        }
        if ((s16) actingStats->speedDelta <= 0) {
            actingStats->speedDelta = (s16) actingStats->speed;
            actingStats->speed = (s16) (actingStats->speed + actingStats->speedDelta);
        }
        result->hitStatus = 1;
        actingStats->speedBoostTurns = (s16) (s8) magicDefinitions[result->parameterId].effectTurns;
        *actingFlags = (s16) (*actingFlags | 2);
        return;
    case 1:
        if ((s16) actingStats->weakenTurns > 0) {
            result->hitStatus = 0;
            return;
        }
        itemDefinition = &lbl_802D8A2C[result->parameterId - 0x1E0];
        if ((s16) actingStats->speedBoostTurns > (s8) itemDefinition->itemEffectTurns) {
            result->hitStatus = 0;
            return;
        }
        if ((s16) actingStats->speedDelta <= 0) {
            actingStats->speedDelta = (s16) actingStats->speed;
            actingStats->speed = (s16) (actingStats->speed + actingStats->speedDelta);
        }
        actingStats->speedBoostTurns = (s16) (s8) itemDefinition->itemEffectTurns;
        *actingFlags = (s16) (*actingFlags | 2);
        result->hitStatus = 1;
        return;
    case 7:
    case 2:
        return;
    }
}

/* [V] neg consumes sign-extended lha, without a halfword narrowing before
 * division. In particular -(-32768)/4 is +8192. All /4 operands fit s32. */
/* NON_MATCHING: sbEffectWeakenStats - pass 1: expanded typed draft retains all status paths; remaining scheduling/register differences after two forms. */
void sbEffectWeakenStats(Result *result, s32 unused) {
    s16 magicWeakenTurns;
    s16 itemWeakenTurns;
    u8 commandKind;
    u8 hitStatus;
    sbMagicEffectDefinition *magicDefinitions;
    sbItemOrCrewEffectDefinition *itemDefinition;
    Stats *targetStats;
    s16 *targetFlags;

    if ((s8) result->side == 0) {
        targetStats = lbl_8034727C->enemyStats;
        targetFlags = &lbl_8034727C->flags[1];
    } else {
        targetStats = lbl_8034727C->playerStats;
        targetFlags = &lbl_8034727C->flags[0];
    }
    commandKind = result->kind;
    switch ((s8) commandKind) {                         /* irregular */
    case 5:
        hitStatus = result->hitStatus;
        if (((s8) hitStatus != 0) && ((s8) hitStatus != 4)) {
            magicWeakenTurns = targetStats->weakenTurns;
            magicDefinitions = lbl_802C4BF0;
            if (magicWeakenTurns > (s8) magicDefinitions[result->parameterId].effectTurns) {
                result->hitStatus = 0U;
                return;
            }
            if (magicWeakenTurns == 0) {
                targetStats->physicalDefenseDelta = (s16) (-(s32) targetStats->physicalDefense / 4);
                targetStats->physicalDefense = (s16) (targetStats->physicalDefense + targetStats->physicalDefenseDelta);
                targetStats->magicDefenseDelta = (s16) (-(s32) targetStats->magicDefense / 4);
                targetStats->magicDefense = (s16) (targetStats->magicDefense + targetStats->magicDefenseDelta);
                targetStats->evasionDelta = (s16) (-(s32) targetStats->evasion / 4);
                targetStats->evasion = (s16) (targetStats->evasion + targetStats->evasionDelta);
                targetStats->weapons[0].powerDelta = (s16) (-(s32) targetStats->weapons[0].power / 4);
                targetStats->weapons[0].power = (s16) (targetStats->weapons[0].power + targetStats->weapons[0].powerDelta);
                targetStats->weapons[0].accuracyDelta = (s16) (-(s32) targetStats->weapons[0].accuracy / 4);
                targetStats->weapons[0].accuracy = (s16) (targetStats->weapons[0].accuracy + targetStats->weapons[0].accuracyDelta);
                targetStats->weapons[1].powerDelta = (s16) (-(s32) targetStats->weapons[1].power / 4);
                targetStats->weapons[1].power = (s16) (targetStats->weapons[1].power + targetStats->weapons[1].powerDelta);
                targetStats->weapons[1].accuracyDelta = (s16) (-(s32) targetStats->weapons[1].accuracy / 4);
                targetStats->weapons[1].accuracy = (s16) (targetStats->weapons[1].accuracy + targetStats->weapons[1].accuracyDelta);
                targetStats->weapons[2].powerDelta = (s16) (-(s32) targetStats->weapons[2].power / 4);
                targetStats->weapons[2].power = (s16) (targetStats->weapons[2].power + targetStats->weapons[2].powerDelta);
                targetStats->weapons[2].accuracyDelta = (s16) (-(s32) targetStats->weapons[2].accuracy / 4);
                targetStats->weapons[2].accuracy = (s16) (targetStats->weapons[2].accuracy + targetStats->weapons[2].accuracyDelta);
                targetStats->weapons[3].powerDelta = (s16) (-(s32) targetStats->weapons[3].power / 4);
                targetStats->weapons[3].power = (s16) (targetStats->weapons[3].power + targetStats->weapons[3].powerDelta);
                targetStats->weapons[3].accuracyDelta = (s16) (-(s32) targetStats->weapons[3].accuracy / 4);
                targetStats->weapons[3].accuracy = (s16) (targetStats->weapons[3].accuracy + targetStats->weapons[3].accuracyDelta);
                targetStats->weapons[4].powerDelta = (s16) (-(s32) targetStats->weapons[4].power / 4);
                targetStats->weapons[4].power = (s16) (targetStats->weapons[4].power + targetStats->weapons[4].powerDelta);
                targetStats->weapons[4].accuracyDelta = (s16) (-(s32) targetStats->weapons[4].accuracy / 4);
                targetStats->weapons[4].accuracy = (s16) (targetStats->weapons[4].accuracy + targetStats->weapons[4].accuracyDelta);
            }
            result->hitStatus = 1U;
            targetStats->weakenTurns = (s16) (s8) magicDefinitions[result->parameterId].effectTurns;
            *targetFlags = (s16) (*targetFlags & 0xFFFFFFFC);
            targetStats->speedBoostTurns = 0;
            targetStats->attackDefenseBoostTurns = 0;
            *targetFlags = (s16) (*targetFlags | 4);
            return;
        }
    case 7:
    case 2:
        return;
    case 1:
        itemWeakenTurns = targetStats->weakenTurns;
        itemDefinition = &lbl_802D8A2C[result->parameterId - 0x1E0];
        if (itemWeakenTurns > (s8) itemDefinition->itemEffectTurns) {
            result->hitStatus = 0U;
            return;
        }
        if (itemWeakenTurns == 0) {
            targetStats->physicalDefenseDelta = (s16) (-(s32) targetStats->physicalDefense / 4);
            targetStats->physicalDefense = (s16) (targetStats->physicalDefense + targetStats->physicalDefenseDelta);
            targetStats->magicDefenseDelta = (s16) (-(s32) targetStats->magicDefense / 4);
            targetStats->magicDefense = (s16) (targetStats->magicDefense + targetStats->magicDefenseDelta);
            targetStats->evasionDelta = (s16) (-(s32) targetStats->evasion / 4);
            targetStats->evasion = (s16) (targetStats->evasion + targetStats->evasionDelta);
            targetStats->weapons[0].powerDelta = (s16) (-(s32) targetStats->weapons[0].power / 4);
            targetStats->weapons[0].power = (s16) (targetStats->weapons[0].power + targetStats->weapons[0].powerDelta);
            targetStats->weapons[0].accuracyDelta = (s16) (-(s32) targetStats->weapons[0].accuracy / 4);
            targetStats->weapons[0].accuracy = (s16) (targetStats->weapons[0].accuracy + targetStats->weapons[0].accuracyDelta);
            targetStats->weapons[1].powerDelta = (s16) (-(s32) targetStats->weapons[1].power / 4);
            targetStats->weapons[1].power = (s16) (targetStats->weapons[1].power + targetStats->weapons[1].powerDelta);
            targetStats->weapons[1].accuracyDelta = (s16) (-(s32) targetStats->weapons[1].accuracy / 4);
            targetStats->weapons[1].accuracy = (s16) (targetStats->weapons[1].accuracy + targetStats->weapons[1].accuracyDelta);
            targetStats->weapons[2].powerDelta = (s16) (-(s32) targetStats->weapons[2].power / 4);
            targetStats->weapons[2].power = (s16) (targetStats->weapons[2].power + targetStats->weapons[2].powerDelta);
            targetStats->weapons[2].accuracyDelta = (s16) (-(s32) targetStats->weapons[2].accuracy / 4);
            targetStats->weapons[2].accuracy = (s16) (targetStats->weapons[2].accuracy + targetStats->weapons[2].accuracyDelta);
            targetStats->weapons[3].powerDelta = (s16) (-(s32) targetStats->weapons[3].power / 4);
            targetStats->weapons[3].power = (s16) (targetStats->weapons[3].power + targetStats->weapons[3].powerDelta);
            targetStats->weapons[3].accuracyDelta = (s16) (-(s32) targetStats->weapons[3].accuracy / 4);
            targetStats->weapons[3].accuracy = (s16) (targetStats->weapons[3].accuracy + targetStats->weapons[3].accuracyDelta);
            targetStats->weapons[4].powerDelta = (s16) (-(s32) targetStats->weapons[4].power / 4);
            targetStats->weapons[4].power = (s16) (targetStats->weapons[4].power + targetStats->weapons[4].powerDelta);
            targetStats->weapons[4].accuracyDelta = (s16) (-(s32) targetStats->weapons[4].accuracy / 4);
            targetStats->weapons[4].accuracy = (s16) (targetStats->weapons[4].accuracy + targetStats->weapons[4].accuracyDelta);
        }
        result->hitStatus = 1U;
        targetStats->weakenTurns = (s16) (s8) itemDefinition->itemEffectTurns;
        *targetFlags = (s16) (*targetFlags & 0xFFFFFFFC);
        targetStats->speedBoostTurns = 0;
        targetStats->attackDefenseBoostTurns = 0;
        *targetFlags = (s16) (*targetFlags | 4);
        return;
    }
}

/* [V] Original 80147CC4 is a single blr; callback return is unused. */
void fn_80147CC4(Result *result, s32 index) {}

/* NON_MATCHING: sbChooseInitiative - pass 1: defined zero-divisor remainder path changes the initiative code layout. */
s32 sbChooseInitiative(Row *row)
{
    s16 playerSpeed, enemySpeed, randomRange;
    s16 firstSide;
    s32 enemyRoll;
    switch (row->initiativeRule) {
    case 1: firstSide = 1; break;
    case 2: firstSide = 2; break;
    default:
        if (lbl_8034727C->unk29 & 8) {
            firstSide = 1;
        } else {
            playerSpeed = lbl_8034727C->playerStats->speed;
            enemySpeed = lbl_8034727C->enemyStats->speed;
            /* Sum is [-65536,65534]; /4+1 is [-16383,16384], so narrowing is exact. */
            randomRange = (s16)((playerSpeed + enemySpeed) / 4 + 1);
            enemyRoll = enemySpeed + wordRemainder(rand(), randomRange);
            firstSide = playerSpeed + wordRemainder(rand(), randomRange) >= enemyRoll ? 1 : 2;
        }
        break;
    }
    return firstSide;
}

void sbSetMenuRows(s32 firstRowIndex, s32 secondRowIndex) { sbMenuSetOptionRowIndices(firstRowIndex, secondRowIndex); }
/* [V] Single-blr script hooks; callers overwrite r3 before using a result. */
void fn_80147DC8(s32 first, s32 second) {}
void sbExitToScript(char *name) { mapRequestWarpByName(name); scptSetSystemVar15(0x9C40); }
void sbReturnToFieldScript(void) { mapRequestWarpByName(lbl_802E5E68); scptSetSystemVar15(0x9C40); }
void sbEnterBattleScript(char *name)
{
    mapSavePlayerPose();
    sprintf(lbl_802E5E68, lbl_802B3578, lbl_80311AC0.number, lbl_80311AC0.part);
    mapRequestWarpSavingPlayerPose(name);
    lbl_803472E4 = 1;
    lbl_80311AD4.mode = 12;
}
void fn_80147EA4(s32 unused) {}
void fn_80147EA8(s32 unused) {}

/* NON_MATCHING: sbGetInfo - pass 1: typed registry/stat selection and external diagnostic references change scheduling. */
void sbGetInfo(u32 id)
{
    Stats *stats;
    Registry *entry;
    Inventory *inventory;
    s32 i, index;
    /* [V] addis ...,0 / cmplwi ffff compares 0000FFFF, not FFFFFFFF. */
    if (id == 0 || id == 0xFFFF) {
        inventory = sbMenuGetSnapshot();
        stats = &inventory->shipStats;
        lbl_8030CEA0.spirit = inventory->currentSpirit;
        lbl_8030CEA0.actionInfoCode = sbGetActionInfoCode(0, id);
    } else {
        entry = lbl_80308EF8;
        index = -1;
        for (i = 0; i < lbl_8034729C; ++i, ++entry) {
            if (id == ACTOR(entry->task)->objectId) index = entry->statsIndex;
        }
        if (index == -1) debugPrintf(lbl_802B3588, id);
        stats = &sbMenuGetEnemyShipStats()[index];
        lbl_8030CEA0.spirit = 0;
        lbl_8030CEA0.actionInfoCode = sbGetActionInfoCode(1, id);
    }
    lbl_8030CEA0.shipCurrentHp = shipFindById(id)->currentHp;
    lbl_8030CEA0.shipCombatMaxHp = stats->maxHp;
    lbl_8030CEA0.weaponPower0 = stats->weapons[0].power;
    lbl_8030CEA0.weaponPower1 = stats->weapons[1].power;
    lbl_8030CEA0.weaponPower2 = stats->weapons[2].power;
    lbl_8030CEA0.weaponPower3 = stats->weapons[3].power;
    lbl_8030CEA0.weaponAccuracy0 = stats->weapons[0].accuracy;
    lbl_8030CEA0.weaponAccuracy1 = stats->weapons[1].accuracy;
    lbl_8030CEA0.weaponAccuracy2 = stats->weapons[2].accuracy;
    lbl_8030CEA0.weaponAccuracy3 = stats->weapons[3].accuracy;
    lbl_8030CEA0.physicalDefense = stats->physicalDefense;
    lbl_8030CEA0.magicDefense = stats->magicDefense;
    lbl_8030CEA0.speed = stats->speed;
}

/* NON_MATCHING: sbGetActionInfoCode - pass 1: coverage marker retained; strict comparison now matches the ordinary private switch. */
s32 sbGetActionInfoCode(s32 side, u32 id)
{
    s32 value;
    u32 kind;
    if (lbl_80347290 == 1) return 0;
    if (side != 0) {
        if (lbl_803472A4 == 0) return 0;
        if (lbl_803472A4->enemyShipId != (s32)id) return 0;
    }
    kind = (u32)sbGetPhaseCommandKind(side, lbl_803472B4);
    value = 0;
    switch (kind) {
    case 4: value = lbl_802E5EA8[sbGetPhaseCommandMode(side, lbl_803472B4)]; break;
    case 5: value = 3; break;
    case 1: case 2: value = 4; break;
    case 3: case 6: value = 2; break;
    case 0: value = 5; break;
    case 7: value = 10; break;
    }
    return value;
}

void sbDisableCameraMotion(void)
{
    if (lbl_803472A0 != 0) CONTROL(lbl_803472A0)->motionEnabled = 0;
}
void sbEnableCameraMotion(void)
{
    if (lbl_803472A0 != 0) CONTROL(lbl_803472A0)->motionEnabled = 1;
    cameraBeginModeRequest(0);
}
void sbExportFrameToScript(void) { lbl_8030CEA0.battleFrame = (s32)lbl_803472E0; }
void fn_80148188(s32 unused) {}
void fn_8014818C(u16 first, s32 second) {}
void sbStopClock(void) { sbPauseSceneClock(); }
void sbRunClock(void) { sbStartSceneClock(); }
void sbBeginCommandMenu(void)
{
    if (lbl_80346F74 == 0 && lbl_80347290 == 0) {
#ifdef PORT_GUEST
        if (port_naval_scene()) { navalBeginOrders(); lbl_80310A1C.unk102 = 0; return; }
#endif
        sbMenuBeginCommandSelection(&lbl_80347294);
        lbl_80310A1C.unk102 = 0;
        lbl_80347290 = 1;
        lbl_8034728C = 1;
    }
}

/* NON_MATCHING: sbSetCameraRootTasks - pass 1: typed actor links and pooled diagnostic subreferences change base-register allocation. */
void sbSetCameraRootTasks(u32 parentId, u32 rootId)
{
    UnkTask *task;
    if (rootId != 0x7FFFFFFF) {
        task = mldFindTaskById(rootId);
        CONTROL(lbl_803472A0)->rootTask = task;
        if (task == 0) debugPrintf(lbl_802B3578 + 0x34, rootId);
        if (strcmp(ACTOR(CONTROL(lbl_803472A0)->rootTask)->definition->name, lbl_802B3578 + 0x50) != 0)
            debugPrintf(lbl_802B3578 + 0x5C, rootId, ACTOR(CONTROL(lbl_803472A0)->rootTask)->definition->name);
        if (ACTOR(CONTROL(lbl_803472A0)->rootTask)->motion == 0)
            debugPrintf(lbl_802B3578 + 0x74, rootId);
    } else {
        CONTROL(lbl_803472A0)->rootTask = 0;
    }
    if (parentId != 0x7FFFFFFF) {
        task = mldFindTaskById(parentId);
        CONTROL(lbl_803472A0)->parentTask = task;
        /* [V] The reference clears a non-null result, despite the unusual test. */
        if (task != 0) CONTROL(lbl_803472A0)->parentTask = 0;
    }
}

/* NON_MATCHING: sbSetShipOrCameraPath - pass 1: typed actor links and pooled diagnostic subreferences change base-register allocation. */
void sbSetShipOrCameraPath(u16 shipId, u32 pathId)
{
    UnkTask *pathTask = mldFindTaskById(pathId);
    UnkTask *shipTask;
    if (pathTask == 0) debugPrintf(lbl_802B3578 + 0x98, shipId);
    if (shipId != 0xFFFE) {
        shipTask = mldFindTaskById(shipId);
        if (shipTask == 0) debugPrintf(lbl_802B3578 + 0xB0, shipId);
        ACTOR(shipTask)->pathState->pathTask = pathTask;
        sbQueueShipPathWork(shipId, pathTask->unk24);
    } else {
        CONTROL(lbl_803472A0)->rootTask = pathTask;
        CONTROL(lbl_803472A0)->parentTask = 0;
        if (ACTOR(CONTROL(lbl_803472A0)->rootTask)->motion == 0)
            debugPrintf(lbl_802B3578 + 0x74, pathId);
    }
}

/* NON_MATCHING: sbSetMenuOptions - pass 1: typed halfword-pair stores change indexed-address and load scheduling. */
void sbSetMenuOptions(scptSbMenuOptionOperands *values)
{
    if (values->startIndex > 0xEF8) debugPrintf(lbl_802B3640);
#define WRITE_PAIR(n) \
    ((Pair *)((u32)lbl_803472CC + (((u32)values->startIndex + n) * sizeof(Pair))))->type = values->optionTypes[n]; \
    ((Pair *)((u32)lbl_803472CC + (((u32)values->startIndex + n) * sizeof(Pair))))->value = values->optionValues[n]
    WRITE_PAIR(0); WRITE_PAIR(1); WRITE_PAIR(2); WRITE_PAIR(3);
    WRITE_PAIR(4); WRITE_PAIR(5); WRITE_PAIR(6); WRITE_PAIR(7);
#undef WRITE_PAIR
}

void sbApplyPendingScene(void)
{
    s32 time;
    if (sbPendingSceneIndex[0] != -1 && sbGetPhaseBoundaryKind() != 0) {
        lbl_803472BC = sbPendingSceneIndex[0];
        lbl_803472A8 = &lbl_80308F98[sbPendingSceneIndex[0]];
        sbResetSceneClock();
        time = (s32)((u32)lbl_803472D4 + (u32)lbl_803472C0);
        lbl_803472C0 = 0;
        lbl_803472D4 = time;
        lbl_80310A1C.unk101 = 0;
        lbl_80310A1C.unk100 = 0;
        sbSelectPhaseForSceneFrame();
        sbPendingSceneIndex[0] = -1;
        sbApplyPendingShipPaths();
    }
}
/* NON_MATCHING: sbSetCurrentScene - pass 1: typed sequence address cached after the binding callback changes address scheduling. */
void sbSetCurrentScene(s32 index)
{
    Sequence *sequence;
    s32 time;
    sbApplySceneRoute(index);
    sequence = &lbl_80308F98[index];
    if (sequence->phases == 0) debugPrintf(lbl_802B3664, index);
    sbPendingSceneIndex[0] = index;
    if (lbl_803472A8 == 0) {
        lbl_803472BC = index;
        lbl_803472A8 = sequence;
        sbResetSceneClock();
        time = (s32)((u32)lbl_803472D4 + (u32)lbl_803472C0);
        lbl_803472C0 = 0;
        lbl_803472D4 = time;
        lbl_80310A1C.unk101 = 0;
        lbl_80310A1C.unk100 = 0;
        sbSelectPhaseForSceneFrame();
        sbPendingSceneIndex[0] = -1;
        sbApplyPendingShipPaths();
    }
}

/* NON_MATCHING: SbCommandEnemy - pass 1: defined word remainder and wrapped clamp arithmetic alter the control-flow layout. */
void SbCommandEnemy(s32 slot, s32 kind, s32 mode, s32 parameter, s32 end)
{
    s32 remainder;
    if (lbl_803472C4 == -1) debugPrintf(lbl_802B3578 + 0x124);
    remainder = wordRemainder(slot, lbl_803472D0);
    if ((u32)slot >= lbl_80347298) debugPrintf(lbl_802B3578 + 0x168);
    if (lbl_80308F98[lbl_803472C4].phases[slot].enemyCommandKind != -1)
        debugPrintf(lbl_802B3578 + 0x190, lbl_803472C4, slot);
    if (kind == 0) {
        if (mode < 0) debugPrintf(lbl_802B3578 + 0x1C4, lbl_803472C4, slot);
        if (mode == 1) {
            if (end < 0) end = 1;
            else if ((s32)((u32)end + (u32)remainder) > lbl_803472D0)
                end = (s32)((u32)lbl_803472D0 - (u32)remainder);
        } else if (mode == 2) {
            if (end < remainder) end = remainder;
            else if (end >= lbl_803472D0) end = (s32)((u32)lbl_803472D0 - 1U);
        }
    }
    if (kind == 0) kind = 4;
    else if (kind == 1) kind = 5;
    else if (kind == 2) kind = 6;
    else if (kind == 3) kind = 3;
    lbl_80308F98[lbl_803472C4].phases[slot].enemyCommandKind = kind;
    lbl_80308F98[lbl_803472C4].phases[slot].enemyCommandMode = mode;
    lbl_80308F98[lbl_803472C4].phases[slot].enemyCommandParameter = parameter;
    lbl_80308F98[lbl_803472C4].phases[slot].enemyCommandEnd = end;
}

/* NON_MATCHING: SbScene - pass 1: typed event stores and the verified two-argument callee ABI change GPR allocation. */
void SbScene(scptSbSceneOperands *values)
{
    u16 slot = (u16)values->unk0[0];
    s32 duration = values->unk0[1], offset = values->unk0[2];
    s32 fieldC = values->unk0[3], field10 = values->unk0[4];
    s32 field14 = values->unk0[5], field18 = values->unk0[6], initiativeRule = values->unk0[7];
    u16 enemyShipId = (u16)values->unk0[8];
    u16 enemyHitChance = values->combatModifiers[0], enemyDamageScale = values->combatModifiers[1];
    u16 playerHitChance = values->combatModifiers[2], playerDamageScale = values->combatModifiers[3];
    Sequence *sequence;
    if (lbl_803472C4 == -1) debugPrintf(lbl_802B3578 + 0x1F4);
    if (slot >= 4) debugPrintf(lbl_802B3578 + 0x234);
    if (lbl_80308F98[lbl_803472C4].phases[slot].phaseIndex != -1)
        debugPrintf(lbl_802B3578 + 0x254, lbl_803472C4, slot);
    lbl_80308F98[lbl_803472C4].phases[slot].phaseIndex = slot;
    lbl_80308F98[lbl_803472C4].phases[slot].durationFrames = duration;
    lbl_80308F98[lbl_803472C4].phases[slot].startFrame = offset;
    lbl_80308F98[lbl_803472C4].phases[slot].unkC = fieldC;
    lbl_80308F98[lbl_803472C4].phases[slot].unk10 = field10;
    lbl_80308F98[lbl_803472C4].phases[slot].unk14 = field14;
    lbl_80308F98[lbl_803472C4].phases[slot].unk18 = field18;
    lbl_80308F98[lbl_803472C4].phases[slot].initiativeRule = initiativeRule;
    lbl_80308F98[lbl_803472C4].phases[slot].enemyShipId = enemyShipId;
    lbl_80308F98[lbl_803472C4].phases[slot].enemyHitChance = enemyHitChance;
    lbl_80308F98[lbl_803472C4].phases[slot].enemyDamageScale = enemyDamageScale;
    lbl_80308F98[lbl_803472C4].phases[slot].playerHitChance = playerHitChance;
    lbl_80308F98[lbl_803472C4].phases[slot].playerDamageScale = playerDamageScale;
    lbl_80308F98[lbl_803472C4].phases[slot].unk34 = values->unk2C[0];
    lbl_80308F98[lbl_803472C4].phases[slot].unk38 = values->unk2C[1];
    lbl_80308F98[lbl_803472C4].phases[slot].unk3C = values->unk2C[2];
    lbl_80308F98[lbl_803472C4].phases[slot].unk40 = values->unk2C[3];
    lbl_80308F98[lbl_803472C4].phases[slot].unk44 = values->unk3C[0];
    lbl_80308F98[lbl_803472C4].phases[slot].menuOptionsIndex = values->unk3C[1];
    sequence = &lbl_80308F98[lbl_803472C4];
    sequence->phaseCount = (s32)((u32)sequence->phaseCount + 1U);
    sequence->totalFrames = (s32)((u32)sequence->totalFrames + (u32)duration);
    sbCopySceneRecordAndAimMasks(lbl_803472C4, slot);
}

/* NON_MATCHING: sbSceneTableEnd - pass 1: typed event loop changes diagnostic and index register allocation. */
void sbSceneTableEnd(s32 index)
{
    Sequence *sequence;
    s32 i;
    if (lbl_803472C4 != index) debugPrintf(lbl_802B37F8, index);
    sequence = &lbl_80308F98[index];
    sequence->phases = fn_801E1584(sequence->phases, (u32)sequence->phaseCount * 0x58U);
    for (i = 0; i < sequence->phaseCount; ++i) {
        if (sequence->phases[i].phaseIndex == -1) debugPrintf(lbl_802B3838, index);
    }
    lbl_803472C4 = -1;
}

/* NON_MATCHING: sbSceneTableStart - pass 1: typed sequence/event initialization changes indexed-address scheduling. */
void sbSceneTableStart(s32 index)
{
    Sequence *sequence;
    if (lbl_803472C4 != -1) debugPrintf(lbl_802B3578 + 0x2F4, index);
    if (index < 0 || index >= 32) debugPrintf(lbl_802B3578 + 0x334, index);
    sequence = &lbl_80308F98[index];
    if (sequence->phases != 0) debugPrintf(lbl_802B3578 + 0x368, index);
    lbl_803472C4 = index;
    sequence->phases = fn_801E1A74(1, 0x160);
    lbl_80308F98[index].totalFrames = 0;
    lbl_80347298 = 4;
    sequence->phases[0].phaseIndex = -1; sequence->phases[0].enemyCommandKind = -1;
    sequence->phases[1].phaseIndex = -1; sequence->phases[1].enemyCommandKind = -1;
    sequence->phases[2].phaseIndex = -1; sequence->phases[2].enemyCommandKind = -1;
    sequence->phases[3].phaseIndex = -1; sequence->phases[3].enemyCommandKind = -1;
    lbl_803472C8 = (s32)((u32)lbl_803472C8 + 1U);
}

void sbFreeMenuOptions(void) { if (lbl_803472CC != 0) memFree(lbl_803472CC); }
void sbInitSceneControl(void)
{
    sbPendingSceneIndex[0] = -1;
    lbl_80347290 = 0;
    lbl_803472CC = fn_801E1A74(0xF00, 4);
    lbl_803472A8 = 0;
}
void sbEntryNodeReset(Node *node) { sbEntryNodeDetachFromParent(node); node->unk0 = 0; }
/* NON_MATCHING: sbEntryNodeDetachFromParent - pass 1: coverage marker retained; strict comparison now matches the typed link locals in the second declaration order. */
void sbEntryNodeDetachFromParent(Node *node)
{
    Node *next;
    Node *parent;
    Node *previous;
    previous = node->previousSibling;
    next = node->nextSibling;
    parent = node->parent;
    if (previous != 0) previous->nextSibling = next;
    else if (parent != 0) parent->firstChild = next;
    if (next != 0) next->previousSibling = previous;
    if (parent != 0 && next == 0) parent->lastChild = previous;
    node->parent = 0;
    node->nextSibling = 0;
    node->previousSibling = 0;
}

#pragma dont_inline off
/* NON_MATCHING: sbEntryNodeDestroyRecursive - pass 1: coverage marker retained; strict comparison now matches the typed recursive deletion with automatic inline expansion. */
void sbEntryNodeDestroyRecursive(Node *node)
{
    if (node != 0) {
        if (node->firstChild != 0) {
            sbEntryNodeDestroyRecursive(node->firstChild);
            node->firstChild = 0;
        }
        sbEntryNodeReset(node);
        memFree(node);
    }
}
#pragma dont_inline on

/* NON_MATCHING: sbFreeEntryNodeRoots - pass 1: typed root-array loop changes GPR allocation; every post-free root reload is retained. */
void sbFreeEntryNodeRoots(void)
{
    s32 i;
    for (i = 0; i < 500; ++i) {
        if (sbEntryNodeRoots[0] != 0) {
            if (sbEntryNodeRoots[0][i] != 0) sbEntryNodeDestroyRecursive(sbEntryNodeRoots[0][i]);
            sbEntryNodeRoots[0][i] = 0;
        }
    }
    memFree(sbEntryNodeRoots[0]);
    sbEntryNodeRoots[0] = 0;
}
void sbInitEntryNodeRoots(void)
{
    Node **roots = fn_801E1A74(500, 4);
    sbEntryNodeRoots[0] = roots;
    memset(roots, 0, 2000);
}
/* NON_MATCHING: sbPruneOrphanedEntryNodes - pass 1: typed root-array loop merges duplicate offset counters; owner lookup and post-call null checks retained. */
void sbPruneOrphanedEntryNodes(void)
{
    u32 slotIndex, entryId;
    if (sbEntryNodeRoots[0] != 0) {
        for (slotIndex = 0, entryId = 0; slotIndex < 500; ++slotIndex, entryId += 100) {
            if (sbEntryNodeRoots[0][slotIndex] != 0 && mldLookupEntryById(entryId) == 0 && sbEntryNodeRoots[0] != 0) {
                if (sbEntryNodeRoots[0][slotIndex] != 0) sbEntryNodeDestroyRecursive(sbEntryNodeRoots[0][slotIndex]);
                sbEntryNodeRoots[0][slotIndex] = 0;
            }
        }
    }
}
