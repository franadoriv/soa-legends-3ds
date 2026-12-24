#include "game/battle/b_actor_effects.h"
#include "game/battle/b_combat_status.h"
#ifdef PORT_GUEST
#include "port_cheats.h"
#define PARTY_UNHARMED(slot) ((slot) < 4 && port_cheat(PORT_CHEAT_HEALTH)) /* one of the port's cheats */
#endif

typedef bEffectActorStatsView Actor;
typedef bActorEffectCommand Command;
typedef bEffectResultWorkView ResultWork;
typedef bEffectEnemyDefinitionView EnemyDefinition;

extern s32 rand(void);
extern Actor *lbl_80309DE4[];
extern UnkTask *lbl_80309700[];
extern bActorHitResultView lbl_80309730[];
extern bEffectActionPlanView lbl_80309174[];
extern bEffectSkillDefinitionView lbl_802AD440[];
extern bEffectEncounterStateView *lbl_80347390;
extern s8 lbl_80347334;
extern s32 lbl_8034733C;

typedef void (*bActorEffectHandler)(Command *, s16);
typedef s32 (*bEnemyDropConditionCheck)(void);
extern bActorEffectHandler bActorEffectHandlers[79];
extern bEnemyDropConditionCheck bEnemyDropConditionChecks[5];

static inline Actor *actorAt(s16 actorSlot) { return lbl_80309DE4[actorSlot]; }
static inline ResultWork *resultWorkAt(s16 actorSlot) { return lbl_80309700[actorSlot]->unk24; }

static inline void cancelEffectAmounts(Command *command)
{
    command->amount = 0;
    command->secondaryAmount = 0;
}

static inline void clearInterruptibleStatus(Actor *actor)
{
    actor->statusFlags &= ~0x400;
    if (actor->statusFlags & 0x01000000) {
        actor->statusFlags &= ~0x01000000;
        actor->statEffectFlags &= ~0x200;
        actor->statusFlags &= ~0x40000;
        actor->unk2 = 0;
        actor->unk0 = 0;
    }
}

static inline void addActorHp(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    s32 value = actor->currentHp;
    value += command->amount;
    if (actor->maximumHp < value) value = actor->maximumHp;
    actor->currentHp = value;
}

static inline void addPartySpirit(Command *command)
{
    s16 value = lbl_80347390->fields.currentSpirit;
    value += command->amount;
    if (lbl_80347390->fields.maximumSpirit < value) value = lbl_80347390->fields.maximumSpirit;
    lbl_80347390->fields.currentSpirit = value;
    lbl_80347390->fields.availableSpirit = value;
}

static inline void addActorMp(Actor *actor, s32 amount)
{
    s16 value = actor->currentMp + amount;
    if (actor->maximumMp < value) value = actor->maximumMp;
    actor->currentMp = value;
}

static inline void reduceAllCombatStatModifiers(Actor *actor)
{
    actor->combatStatChanges[0] -= actor->baseCombatStats[0] / 4;
    actor->combatStatChanges[1] -= actor->baseCombatStats[1] / 4;
    actor->combatStatChanges[2] -= actor->baseCombatStats[2] / 4;
    actor->combatStatChanges[3] -= actor->baseCombatStats[3] / 4;
    actor->combatStatChanges[4] -= actor->baseCombatStats[4] / 4;
    actor->combatStatChanges[5] -= actor->baseCombatStats[5] / 4;
}

static inline void clearActorStatus(Actor *actor)
{
    if (actor->statusFlags & 0x800) actor->statusFlags |= 0x02000000;
    actor->statEffectFlags = 0;
    actor->statusFlags &= 8;
    actor->statusFlags |= 0x4000;
    actor->unk4 = 3;
    actor->unk2 = 0;
    actor->unk0 = 0;
}

#pragma dont_inline on
void bSelectDefeatedEnemyDrop(s16 actorSlot)
{
    EnemyDefinition *enemyDefinition = lbl_80309DE4[actorSlot]->definition;
    s32 dropSlot;
    u8 dropMode;
    for (dropSlot = 0; dropSlot < 4; dropSlot++) {
        dropMode = (u8)enemyDefinition->dropRules[dropSlot].conditionMode;
        if (dropMode == 255) continue;
        if (dropMode <= 100) {
            if (rand() % 100 < (s32)dropMode) {
                lbl_80347390->halves[actorSlot * 2 - 1] = enemyDefinition->dropRules[dropSlot].quantity;
                lbl_80347390->halves[actorSlot * 2] = enemyDefinition->dropRules[dropSlot].itemId;
                break;
            }
        } else {
            if (bEnemyDropConditionChecks[(u8)dropMode - 101]()) {
                lbl_80347390->halves[actorSlot * 2 - 1] = enemyDefinition->dropRules[dropSlot].quantity;
                lbl_80347390->halves[actorSlot * 2] = enemyDefinition->dropRules[dropSlot].itemId;
                break;
            }
        }
    }
}
#pragma dont_inline reset

s32 bDropCheckNever(void) { return 0; }
s32 bDropCheckOneInFive(void) { return rand() % 5 == 0; }
s32 bDropCheckOneInTen(void) { return rand() % 10 == 0; }
s32 bDropCheckAlways(void) { return 1; }

#pragma dont_inline on
void actorHandleHpDepleted(s16 actorSlot)
{
    Actor *actor = lbl_80309DE4[actorSlot];
    if (actor->currentHp <= 0) {
        actor->statusFlags &= 8;
        actor->statusFlags |= 0x100;
        actor->statEffectFlags = 0;
        actorResetStatModifiers(actor);
        actor->unk0 = 0;
        actor->unk2 = 0;
        actor->unk4 = 0;
        actor->unk5 = 0;
        actor->unk6 = 0;
        actor->unkC = 1;
        if (actorSlot >= 4) {
            EnemyDefinition *enemyDefinition = actor->definition;
            if (lbl_80347390->fields.defeatedEnemyCount < 0x7FFF) lbl_80347390->fields.defeatedEnemyCount++;
            lbl_80347390->fields.experienceReward += enemyDefinition->experienceReward;
            lbl_80347390->fields.goldReward += enemyDefinition->goldReward;
            bSelectDefeatedEnemyDrop(actorSlot);
            if (lbl_80347334 <= 3) {
                Actor *current = lbl_80309DE4[lbl_80347334];
                if (current->killCount < 0x7FFF) current->killCount++;
            }
        } else {
            if (actor->defeatCount != 255) actor->defeatCount++;
        }
    }
}
#pragma dont_inline reset

void bDispatchActorEffect(Command *command)
{
    s16 effectKind = command->effectKind;
    s16 actorSlot = command->targetSlot;
    bEffectSkillDefinitionView *definition;
    switch (effectKind) {
    case 100: {
        s16 value = lbl_80347390->fields.currentSpirit;
        value -= command->amount;
        if (value < 0) value = 0;
        lbl_80347390->fields.currentSpirit = value;
        lbl_80347390->fields.availableSpirit = value;
        break;
    }
    case 101:
        addPartySpirit(command);
        break;
    default: {
        if (lbl_8034733C == 4) {
            if (actorAt(actorSlot)->statusFlags & 0x40) {
                switch (effectKind) {
                case 4: case 6: case 8: case 10: case 13: case 62:
                case 68: case 69: case 70: case 71: case 72: case 73:
                    command->effectKind = 0;
                    break;
                case 3: case 5: case 7: case 9: case 11: case 12: case 14: case 26:
                    cancelEffectAmounts(command);
                    return;
                }
            }
            if (actorAt(actorSlot)->statusFlags & 0x10) {
                cancelEffectAmounts(command);
                return;
            }
            switch (lbl_80309174[lbl_80347334].actionKind) {
            case 12:
                if (actorAt(actorSlot)->statusFlags & 8) {
                    bEffectSkillDefinitionView *definitions = lbl_802AD440;
                    s32 flag;
                    s32 skillIndex = lbl_80309174[lbl_80347334].actionId;
                    skillIndex += 36;
                    flag = (definition = definitions)[skillIndex].unk15;
                    if (flag == 1) {
                        cancelEffectAmounts(command);
                        return;
                    }
                }
                break;
            case 1:
                if (actorAt(actorSlot)->statusFlags & 8) {
                    cancelEffectAmounts(command);
                    return;
                }
                break;
            case 3:
                switch (lbl_80309730[actorSlot].hitResult) {
                case 4:
                    if (command->effectKind == 0) {
                        cancelEffectAmounts(command);
                        return;
                    }
                    break;
                }
                break;
            }
        }
        effectKind = command->effectKind;
        if (effectKind >= 0 && effectKind <= 78) bActorEffectHandlers[effectKind](command, actorSlot);
        break;
    }
    }
}

void fn_8002C010(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statEffectFlags |= 0x200;
    actor->statusFlags |= 0x40000;
    actor->unk2 = resultWorkAt(actorSlot)->amount;
    actor->unk0 = actor->unk2;
    actor = actorAt(actorSlot);
    actor->statEffectFlags |= 8;
    actor->statusFlags |= 0x100000;
    actor->combatStatChanges[0] = actor->baseCombatStats[0] / 4;
    actor->combatStats[0] += actor->combatStatChanges[0];
    actor->combatStatChanges[1] = actor->baseCombatStats[1] / 4;
    actor->combatStats[1] += actor->combatStatChanges[1];
    actor = actorAt(actorSlot);
    actor->statEffectFlags |= 4;
    actor->statusFlags |= 0x200000;
    actor->primaryStatChanges[4] = actor->basePrimaryStats[4] / 2;
    actor->primaryStats[4] += actor->primaryStatChanges[4];
}

void fn_8002C0FC(Command *command, s16 actorSlot)
{
    UnkTask *task = lbl_80309700[actorSlot];
    Actor *actor = actorAt(actorSlot);
    ResultWork *work = task->unk24;
    if (work->secondaryEffectKind != -1) {
        actor->statusFlags |= 0x80;
        actor->statEffectFlags &= ~0x200;
        actor->statusFlags &= ~0x40000;
        actor->unk2 = 0;
        actor->unk0 = 0;
        actor->statusFlags &= ~0x400;
    }
    cmdApplyDamage(command, actorSlot);
}
void fn_8002C188(Command *command, s16 actorSlot) { cmdApplyDamage(command, actorSlot); }

void fn_8002C1A8(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statusFlags |= 0x01000000;
    actor->statusFlags |= 0x400;
    actor->statusFlags |= 0x40000;
    actor->statEffectFlags |= 0x200;
    actor->unk2 = resultWorkAt(actorSlot)->amount;
    actor->unk0 = actor->unk2;
}

void fn_8002C210(Command *command, s16 actorSlot)
{
    addActorMp(actorAt(actorSlot), command->amount);
    actorAt(actorSlot)->statusFlags |= 0x10;
    actorAt(actorSlot)->statusFlags |= 4;
    resultWorkAt(actorSlot)->effectKind = 0x30;
}
void fn_8002C28C(Command *command, s16 actorSlot) { actorAt(actorSlot)->statusFlags |= 0x400000; }

void fn_8002C2B0(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    cmdApplyDamage(command, actorSlot);
    if (resultWorkAt(actorSlot)->secondaryEffectKind != -1) {
        clearInterruptibleStatus(actor);
        actor->statusFlags |= 0x1000;
    }
}
void fn_8002C360(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    cmdApplyDamage(command, actorSlot);
    if (resultWorkAt(actorSlot)->secondaryEffectKind != -1) {
        clearInterruptibleStatus(actor);
        actor->statusFlags |= 0x800;
        actor->statusFlags &= ~1;
    }
}
void fn_8002C41C(Command *command, s16 actorSlot)
{
    s32 actorIndex = actorSlot;
    Actor *actor = lbl_80309DE4[actorIndex];
    cmdApplyDamage(command, actorSlot);
    if (((ResultWork *)lbl_80309700[actorIndex]->unk24)->secondaryEffectKind != -1) {
        actor->statusFlags |= 0x400;
        actor->statusFlags &= ~1;
        actor->statusFlags &= ~0x1000;
    }
}
void bEffectDamageAndTryInstantDefeat(Command *command, s16 actorSlot)
{
    s32 actorIndex = actorSlot;
    Actor *actor = lbl_80309DE4[actorIndex];
    cmdApplyDamage(command, actorSlot);
#ifdef PORT_GUEST
    if (PARTY_UNHARMED(actorSlot)) return;
#endif
    if (((ResultWork *)lbl_80309700[actorIndex]->unk24)->secondaryEffectKind != -1) {
        actor->currentHp = 0;
        actorHandleHpDepleted(actorSlot);
    }
}
void bEffectRestoreHpAndMp(Command *command, s16 actorSlot)
{
    Actor *actor;
    s32 maximum, value;
    addActorMp(actorAt(actorSlot), command->secondaryAmount);
    actor = lbl_80309DE4[actorSlot];
    maximum = actor->maximumHp;
    value = actor->currentHp;
    value += command->amount;
    if (maximum < value) value = maximum;
    actor->currentHp = value;
    bUpdateLowHpFlag(actorSlot);
}
void bEffectRestoreMp(Command *command, s16 actorSlot) { addActorMp(actorAt(actorSlot), command->amount); }
void fn_8002C5E8(Command *command, s16 actorSlot)
{
    actorAt(actorSlot)->statusFlags |= 0x10;
    actorAt(actorSlot)->statusFlags |= 4;
}
void bEffectHealPartyOrDamageEnemy(Command *command, s16 actorSlot)
{
    if (actorSlot < 4) {
        addActorHp(command, actorSlot);
        bUpdateLowHpFlag(actorSlot);
        command->resultKind = 30;
    } else cmdApplyDamage(command, actorSlot);
}
void fn_8002C698(Command *command, s16 actorSlot) { cmdApplyDamage(command, actorSlot); }

void bEffectReviveAndHeal(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    if (actor->statusFlags & 0x800) actor->statusFlags |= 0x02000000;
    actorAt(actorSlot)->statusFlags &= ~0x100;
    actorAt(actorSlot)->statusFlags &= 0xFFF7A17F;
    actor->statEffectFlags &= ~0x100;
    actorResetStatModifiers(actor);
    if (actor->statEffectFlags & 4) {
        actor->primaryStatChanges[4] += actor->basePrimaryStats[4] / 2;
        actor->primaryStats[4] += actor->primaryStatChanges[4];
    }
    if (actor->statEffectFlags & 8) {
        actor->combatStatChanges[0] += actor->baseCombatStats[0] / 4;
        actor->combatStats[0] += actor->combatStatChanges[0];
        actor->combatStatChanges[1] += actor->baseCombatStats[1] / 4;
        actor->combatStats[1] += actor->combatStatChanges[1];
    }
    addActorHp(command, actorSlot);
    bUpdateLowHpFlag(actorSlot);
    command->resultKind = 30;
}
void fn_8002C810(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statusFlags |= 4;
    actor->counterattackGainModifier = 100 - actor->counterattackGain;
    actor->counterattackGain = 100;
    if (actorSlot < 4) actorAt(actorSlot)->statusFlags |= 0x800000;
    else actorAt(actorSlot)->statusFlags |= 2;
}
void fn_8002C874(Command *command, s16 actorSlot) { cmdApplyDamage(command, actorSlot); }

void bEffectGrantStatusImmunity(Command *command, s16 actorSlot)
{
    s32 statIndex;
    s32 actorIndex = actorSlot;
    Actor *actor = lbl_80309DE4[actorIndex];
    actor->statusFlags |= 0x40;
    for (statIndex = 0; statIndex < 16; statIndex++) actor->effectMultipliers[statIndex] = 0;
}
void bEffectGuardAndRestoreSpirit(Command *command, s16 actorSlot)
{
    actorAt(actorSlot)->statusFlags |= 1;
    addPartySpirit(command);
}
void bEffectGrantInvulnerability(Command *command, s16 actorSlot) { actorAt(actorSlot)->statusFlags |= 0x10; }
void fn_8002C974(Command *command, s16 actorSlot) { actorAt(actorSlot)->statusFlags |= 8; }
void fn_8002C998(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statusFlags |= 2;
    actor->statusFlags |= 1;
    actor->counterattackGainModifier = 100 - actor->counterattackGain;
    actor->counterattackGain = 100;
}
void fn_8002C9DC(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statEffectFlags |= 0x800;
    actor->counterattackGainModifier = 100 - actor->counterattackGain;
    actor->counterattackGain = 100;
}
void fn_8002CA14(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statEffectFlags |= 0x400;
    actor->counterattackGainModifier += 10;
    actor->counterattackGain += actor->counterattackGainModifier;
}
void bEffectRestoreSpirit(Command *command, s16 actorSlot) { addPartySpirit(command); }
void fn_8002CA88(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statEffectFlags |= 0x200;
    actor->statusFlags |= 0x40000;
    actor->unk2 = resultWorkAt(actorSlot)->amount;
    actor->unk0 = actor->unk2;
}

void bEffectCureAilmentsPreserveBuffs(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    s16 flags;
    if (actor->statusFlags & 0x800) actor->statusFlags |= 0x02000000;
    actor->statusFlags &= 0xFFF7A17F;
    flags = actor->statEffectFlags;
    actor->statEffectFlags = flags & ~0x100;
    actorResetStatModifiers(actor);
    if ((flags >> 2) & 1) {
        actor->statEffectFlags |= 4;
        actor->primaryStatChanges[4] += actor->basePrimaryStats[4] / 2;
        actor->primaryStats[4] += actor->primaryStatChanges[4];
    }
    if (flags & 8) {
        actor->statEffectFlags |= 8;
        actor->combatStatChanges[0] += actor->baseCombatStats[0] / 4;
        actor->combatStats[0] += actor->combatStatChanges[0];
        actor->combatStatChanges[1] += actor->baseCombatStats[1] / 4;
        actor->combatStats[1] += actor->combatStatChanges[1];
    }
}
void bEffectClearStatusAndHeal(Command *command, s16 actorSlot)
{
    actorAt(actorSlot)->statusFlags &= 8;
    addActorHp(command, actorSlot);
    bUpdateLowHpFlag(actorSlot);
    command->resultKind = 30;
}
void bEffectWeakenCombatStats(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actorResetStatModifiers(actor);
    actor->statEffectFlags &= ~8;
    actor->statEffectFlags &= ~4;
    actor->statusFlags &= ~0x100000;
    actor->statusFlags &= ~0x200000;
    clearInterruptibleStatus(actor);
    actor->statEffectFlags |= 0x100;
    actor->statEffectFlags &= ~4;
    actor->statEffectFlags &= ~8;
    actor->statusFlags |= 0x80000;
    reduceAllCombatStatModifiers(actor);
    actorApplyStatModifiers(actor);
}
void fn_8002CDF0(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statEffectFlags |= 0x80;
    actor->primaryStatChanges[4] -= actor->basePrimaryStats[4] / 2;
    actor->primaryStats[4] += actor->primaryStatChanges[4];
}
void bEffectLowerPhysicalDefense(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statEffectFlags |= 0x40;
    actor->combatStatChanges[1] -= actor->baseCombatStats[1] / 4;
    actor->combatStats[1] += actor->combatStatChanges[1];
}
void bEffectLowerPhysicalAttack(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statEffectFlags |= 0x20;
    actor->combatStatChanges[0] -= actor->baseCombatStats[0] / 4;
    actor->combatStats[0] += actor->combatStatChanges[0];
}
void bEffectRaiseCombatStats(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statEffectFlags |= 0x10;
    actor->combatStatChanges[0] += actor->baseCombatStats[0] / 4;
    actor->combatStatChanges[1] += actor->baseCombatStats[1] / 4;
    actor->combatStatChanges[2] += actor->baseCombatStats[2] / 4;
    actor->combatStatChanges[3] += actor->baseCombatStats[3] / 4;
    actor->combatStatChanges[4] += actor->baseCombatStats[4] / 4;
    actor->combatStatChanges[5] += actor->baseCombatStats[5] / 4;
    actorApplyStatModifiers(actor);
}
void bEffectBoostPhysicalAttackAndDefense(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statEffectFlags |= 8;
    actor->statusFlags |= 0x100000;
    actor->combatStatChanges[0] = actor->baseCombatStats[0] / 4;
    actor->combatStats[0] += actor->combatStatChanges[0];
    actor->combatStatChanges[1] = actor->baseCombatStats[1] / 4;
    actor->combatStats[1] += actor->combatStatChanges[1];
}
void fn_8002D018(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statEffectFlags |= 4;
    actor->statusFlags |= 0x200000;
    actor->primaryStatChanges[4] = actor->basePrimaryStats[4] / 2;
    actor->primaryStats[4] += actor->primaryStatChanges[4];
}
void bEffectRaisePhysicalDefense(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statEffectFlags |= 2;
    actor->combatStatChanges[1] += actor->baseCombatStats[1] / 4;
    actor->combatStats[1] += actor->combatStatChanges[1];
}
void bEffectRaisePhysicalAttack(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statEffectFlags |= 8;
    actor->combatStatChanges[0] += actor->baseCombatStats[0] / 4;
    actor->combatStats[0] += actor->combatStatChanges[0];
}

void bEffectDispelAndDamage(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    if ((actor->statusFlags & 0x100000) || (actor->statusFlags & 0x200000)) actorResetStatModifiers(actor);
    if (actor->statusFlags & 0x80000) {
        actorResetStatModifiers(actor);
        reduceAllCombatStatModifiers(actor);
        actorApplyStatModifiers(actor);
    }
    actor->statEffectFlags &= ~8;
    actor->statEffectFlags &= ~4;
    actor->statEffectFlags &= ~0x200;
    actor->statusFlags &= ~0x100000;
    actor->statusFlags &= ~0x200000;
    actor->statusFlags &= ~0x40000;
    actor->unk2 = 0;
    actor->unk0 = 0;
    cmdApplyDamage(command, actorSlot);
}
void bEffectDispel(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    if ((actor->statusFlags & 0x100000) || (actor->statusFlags & 0x200000)) actorResetStatModifiers(actor);
    if (actor->statusFlags & 0x80000) {
        actorResetStatModifiers(actor);
        reduceAllCombatStatModifiers(actor);
        actorApplyStatModifiers(actor);
    }
    actor->statEffectFlags &= ~8;
    actor->statEffectFlags &= ~4;
    actor->statEffectFlags &= ~0x200;
    actor->statusFlags &= ~0x100000;
    actor->statusFlags &= ~0x200000;
    actor->statusFlags &= ~0x40000;
    actor->unk2 = 0;
    actor->unk0 = 0;
}
/* [V] This complete callback is the original single return instruction. */
void bEffectNoOp15(Command *command, s16 actorSlot) {}
void fn_8002D3D4(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    clearInterruptibleStatus(actor);
    actor->statusFlags |= 0x1000;
}
void fn_8002D43C(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    clearInterruptibleStatus(actor);
    actor->statusFlags |= 0x200;
}
void fn_8002D4A4(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statusFlags &= ~0x400;
    if (actor->statusFlags & 0x01000000) {
        actor->statusFlags &= ~0x01000000;
        actor->statusFlags &= ~0x40000;
        actor->statEffectFlags &= ~0x200;
        actor->unk2 = 0;
        actor->unk0 = 0;
    }
    actor->statusFlags |= 0x800;
    actor->statusFlags &= ~1;
}
void fn_8002D518(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statusFlags |= 0x400;
    actor->statusFlags &= ~1;
    actor->statusFlags &= ~0x1000;
}
void bEffectTryResetStatusAndDamage(Command *command, s16 actorSlot)
{
    if (resultWorkAt(actorSlot)->secondaryEffectKind != -1) {
        Actor *actor = actorAt(actorSlot);
        clearActorStatus(actor);
        actorResetStatModifiers(actor);
    }
    cmdApplyDamage(command, actorSlot);
}
void bEffectResetStatus(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    clearActorStatus(actor);
    actorResetStatModifiers(actor);
}

#pragma dont_inline on
void actorResetStatModifiers(Actor *actor)
{
    s32 statIndex;
    for (statIndex = 0; statIndex < 6; statIndex++) actor->elementMultiplierChanges[statIndex] = 0;
    for (statIndex = 0; statIndex < 16; statIndex++) actor->effectMultiplierChanges[statIndex] = 0;
    for (statIndex = 0; statIndex < 5; statIndex++) actor->primaryStatChanges[statIndex] = 0;
    for (statIndex = 0; statIndex < 6; statIndex++) actor->combatStatChanges[statIndex] = 0;
    actorApplyStatModifiers(actor);
}
#pragma dont_inline reset

#pragma dont_inline on
void actorApplyStatModifiers(Actor *actor)
{
    s16 value, base;
    s8 byteValue, byteBase;
    s32 statIndex;
    value = actor->unk2 + actor->unkB8;
    if (value < 0) value = 0;
    actor->unk0 = value;
    byteBase = actor->unkB9;
    byteValue = actor->unk6 + byteBase;
    if (byteValue < 1) byteValue = 1;
    else if (byteValue > byteBase * 2) byteValue = byteBase * 2;
    actor->unk5 = byteValue;
    base = actor->baseCounterattackGain;
    value = actor->counterattackGainModifier + base;
    if (value < 1) value = 1;
    else if (value > base * 2) value = base * 2;
    actor->counterattackGain = value;
    for (statIndex = 0; statIndex < 6; statIndex++) {
        value = actor->elementMultiplierChanges[statIndex] + actor->baseElementMultipliers[statIndex];
        if (value < 0) value = 0;
        else if (value > 255) value = 255;
        actor->elementMultipliers[statIndex] = value;
    }
    for (statIndex = 0; statIndex < 16; statIndex++) {
        value = actor->effectMultiplierChanges[statIndex] + actor->baseEffectMultipliers[statIndex];
        if (value < 0) value = 0;
        else if (value > 255) value = 255;
        actor->effectMultipliers[statIndex] = value;
    }
    for (statIndex = 0; statIndex < 5; statIndex++) {
        base = actor->basePrimaryStats[statIndex];
        value = actor->primaryStatChanges[statIndex] + base;
        if (value < 1) value = 1;
        else if (value > base * 2) value = base * 2;
        actor->primaryStats[statIndex] = value;
    }
    for (statIndex = 0; statIndex < 6; statIndex++) {
        base = actor->baseCombatStats[statIndex];
        value = actor->combatStatChanges[statIndex] + base;
        if (value < 1) value = 1;
        else if (value > base * 2) value = base * 2;
        actor->combatStats[statIndex] = value;
    }
}
#pragma dont_inline reset

void bEffectTryInstantDefeatOrDamage(Command *command, s16 actorSlot)
{
#ifdef PORT_GUEST
    if (PARTY_UNHARMED(actorSlot)) {
        cmdApplyDamage(command, actorSlot);
        return;
    }
#endif
    if (resultWorkAt(actorSlot)->secondaryEffectKind != -1) {
        actorAt(actorSlot)->currentHp = 0;
        actorHandleHpDepleted(actorSlot);
    } else cmdApplyDamage(command, actorSlot);
}
void bEffectInstantDefeat(Command *command, s16 actorSlot)
{
#ifdef PORT_GUEST
    if (PARTY_UNHARMED(actorSlot)) return;
#endif
    actorAt(actorSlot)->currentHp = 0;
    actorHandleHpDepleted(actorSlot);
}
void fn_8002DAC8(Command *command, s16 actorSlot)
{
    UnkTask *task = lbl_80309700[actorSlot];
    Actor *actor = actorAt(actorSlot);
    ResultWork *work = task->unk24;
    if (work->secondaryEffectKind != -1) {
        actor->statusFlags |= 0x80;
        actor->statEffectFlags &= ~0x200;
        actor->statusFlags &= ~0x40000;
        actor->unk2 = 0;
        actor->unk0 = 0;
        actor->statusFlags &= ~0x400;
    }
    cmdApplyDamage(command, actorSlot);
}
void fn_8002DB54(Command *command, s16 actorSlot)
{
    Actor *actor = actorAt(actorSlot);
    actor->statusFlags |= 0x80;
    actor->statEffectFlags &= ~0x200;
    actor->statusFlags &= ~0x40000;
    actor->unk2 = 0;
    actor->unk0 = 0;
    actor->statusFlags &= ~0x400;
}
void bEffectRestoreHp(Command *command, s16 actorSlot)
{
    Actor *actor;
    s32 maximum, value;
    actor = lbl_80309DE4[actorSlot];
    maximum = actor->maximumHp;
    value = actor->currentHp;
    value += command->amount;
    if (maximum < value) value = maximum;
    actor->currentHp = value;
    bUpdateLowHpFlag(actorSlot);
    command->resultKind = 30;
}

#pragma dont_inline on
void cmdApplyDamage(Command *command, s16 actorSlot)
{
    s32 remainingHp, damage;
    Actor *actor;
    bAccumulateCounterattackChance(actorSlot);
    actor = lbl_80309DE4[actorSlot];
    remainingHp = actor->currentHp;
    if (lbl_80309174[actorSlot].hitResult != 0) {
        if (actor->statusFlags & 0x800) actor->statusFlags |= 0x02000000;
        actor->statusFlags &= ~0xC00;
        if (actor->statusFlags & 0x01000000) {
            actor->statusFlags &= ~0x01000000;
            actor->statusFlags &= ~0x40000;
            actor->statEffectFlags &= ~0x200;
            actor->unk2 = 0;
            actor->unk0 = 0;
        }
    }
    damage = command->amount;
#ifdef PORT_GUEST
    if (PARTY_UNHARMED(actorSlot)) damage = 0;
#endif
    if (actor->statusFlags & 0x800) {
        lbl_80309174[actorSlot].actionKind = 3;
        lbl_80309174[actorSlot].targetSlot = -1;
        lbl_80309174[actorSlot].actionId = 0;
    }
    remainingHp -= damage;
    if (remainingHp < 0) remainingHp = 0;
    actor->currentHp = remainingHp;
    actorHandleHpDepleted(actorSlot);
    bUpdateLowHpFlag(actorSlot);
    command->resultKind = 0;
    lbl_80309DE4[actorSlot]->hitFlags |= 1;
    if (lbl_80309174[lbl_80347334].actionKind == 1) lbl_80309DE4[actorSlot]->hitFlags |= 2;
}
#pragma dont_inline reset

/* [V] This complete callback is the original single return instruction. */
void bEffectNoOp(Command *command, s16 actorSlot) {}

bActorEffectHandler bActorEffectHandlers[79] = {
    cmdApplyDamage,
    bEffectNoOp,
    bEffectNoOp,
    fn_8002DB54,
    fn_8002DAC8,
    bEffectInstantDefeat,
    bEffectTryInstantDefeatOrDamage,
    bEffectResetStatus,
    bEffectTryResetStatusAndDamage,
    fn_8002D518,
    fn_8002D518,
    fn_8002D4A4,
    fn_8002D43C,
    fn_8002D43C,
    fn_8002D3D4,
    bEffectNoOp15,
    bEffectDispel,
    bEffectDispelAndDamage,
    bEffectRaisePhysicalAttack,
    bEffectRaisePhysicalDefense,
    fn_8002D018,
    bEffectBoostPhysicalAttackAndDefense,
    bEffectRaiseCombatStats,
    bEffectLowerPhysicalAttack,
    bEffectLowerPhysicalDefense,
    fn_8002CDF0,
    bEffectWeakenCombatStats,
    bEffectClearStatusAndHeal,
    bEffectClearStatusAndHeal,
    bEffectCureAilmentsPreserveBuffs,
    bEffectCureAilmentsPreserveBuffs,
    bEffectRestoreHp,
    bEffectRestoreHp,
    fn_8002CA88,
    bEffectRestoreSpirit,
    bEffectRestoreSpirit,
    fn_8002CA14,
    fn_8002C9DC,
    fn_8002C998,
    fn_8002C974,
    bEffectGrantInvulnerability,
    bEffectGuardAndRestoreSpirit,
    bEffectGrantStatusImmunity,
    bEffectNoOp,
    fn_8002C874,
    bEffectNoOp,
    fn_8002C810,
    bEffectReviveAndHeal,
    bEffectRestoreMp,
    bEffectRestoreMp,
    bEffectRestoreHpAndMp,
    bEffectRestoreHpAndMp,
    bEffectNoOp,
    bEffectNoOp,
    bEffectNoOp,
    bEffectNoOp,
    bEffectNoOp,
    bEffectNoOp,
    bEffectNoOp,
    bEffectNoOp,
    bEffectNoOp,
    fn_8002C188,
    fn_8002C0FC,
    fn_8002C1A8,
    bEffectNoOp,
    fn_8002C698,
    bEffectHealPartyOrDamageEnemy,
    fn_8002C5E8,
    bEffectDamageAndTryInstantDefeat,
    fn_8002C41C,
    fn_8002C360,
    bEffectNoOp,
    fn_8002C2B0,
    bEffectNoOp,
    fn_8002C28C,
    bEffectNoOp,
    bEffectNoOp,
    fn_8002C210,
    fn_8002C010
};

bEnemyDropConditionCheck bEnemyDropConditionChecks[5] = {
    bDropCheckAlways,
    bDropCheckOneInTen,
    bDropCheckOneInFive,
    bDropCheckNever,
    0
};
