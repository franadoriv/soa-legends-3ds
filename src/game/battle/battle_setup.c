#include "game/battle/battle_setup.h"
#include "game/system/game_state.h"
#ifdef PORT_GUEST
#include "port_cheats.h"
#include "port_battle_test.h"
#define BATTLE_TEST || port_battle_enemy() >= 0 /* its enemy is in no formation */
#else
#define BATTLE_TEST
#endif

typedef battleActorStats Actor;
typedef battleCharacterBase Base;
typedef battleEnemyTemplate Template;
typedef CharacterRecord Record;
typedef battleCharacterProperties Property;
typedef battleEncounterFile File;
typedef battleEncounterState State;
typedef battleInventoryEntry Item;

/* [V] These central globals remain externally owned. Assigning their BSS
 * span to this early text group fails the verified original link order. */
extern Actor *lbl_80309DE4[12];
extern s16 lbl_80309DCC[12], lbl_803097F0[];
extern battlePartyProperties lbl_8030B4D4;
extern Base lbl_802C4860[];
extern battleWeaponStats lbl_802C5790[];
extern State *lbl_80347390;
extern battleEncounterDefinition *lbl_80347358;
extern battleEventFile *lbl_8034735C;
extern File *lbl_80347360;
extern s32 lbl_80347370, lbl_803474A8;
extern void *lbl_803474B8;
extern battleEncounterRoster *lbl_80347384;
extern s16 lbl_80347388[4];

extern s32 itemGetEffectValueByKind(s16, s32);
extern s32 itemGetEffectValue(s32, s32);
extern s32 effectGetValueForKind(battleEffectBonus *, s32);
extern void *fn_801E1C7C(u32);
extern void *fn_801E1A74(s32, u32);
extern void memCopy(void *, void *, u32);
extern void fn_802AC710(void *, void *, s32);
extern void fn_802AC730(void *, s32, s32);
extern void *akFioLoadFile(char *);
extern s32 dvdFileExists(char *);
extern s32 battleIsSlotActive(s8);
extern void battleCreateMusicTask(s32);
extern s32 sprintf(char *, const char *, ...);

#pragma readonly_strings on
/* [V] Retain the reference's single-iteration copy loops. */
#pragma ppc_unroll_factor_limit 1
#pragma opt_unroll_loops off

static inline s32 equipment_bonus(s32 slot, s32 effectKind)
{
    s32 total = 0;
    s32 itemId = (u8)lbl_80309DE4[slot]->armorId;

    if (itemId != -1) total = itemGetEffectValue(itemId, effectKind);
    itemId = (u8)lbl_80309DE4[slot]->accessoryId;
    if (itemId != -1) total = (s16)(total + itemGetEffectValue(itemId, effectKind));
    return total;
}

#pragma opt_unroll_loops on
/* NON_MATCHING: equipRecalcCharacterStats - register/frame allocation and pure-load scheduling. */
void equipRecalcCharacterStats(s32 slot)
{
    s32 characterId = gameState.party[slot];
    Actor *actor = lbl_80309DE4[slot];
    Record *record = &gameState.characters[characterId];
    Base *base = &lbl_802C4860[characterId];
    s32 statIndex, total;
    s8 value;
    s16 *spiritGain;

    lbl_80347390->unk3 = -1;
    for (statIndex = 0; statIndex <= 3; statIndex++) {
        if (lbl_80309DE4[statIndex] != 0) {
            value = (s8)itemGetEffectValueByKind(lbl_80309DE4[statIndex]->accessoryId, 0x53);
            if ((s8)value != -1) lbl_80347390->unk3 = value;
        }
    }
    lbl_80347390->unk2 = -1;
    for (statIndex = 0; statIndex <= 3; statIndex++) {
        if (lbl_80309DE4[statIndex] != 0) {
            value = (s8)itemGetEffectValueByKind(lbl_80309DE4[statIndex]->accessoryId, 0x51);
            if ((s8)value != -1) lbl_80347390->unk2 = value;
        }
    }
    actor->equipmentStatusFlags &= 0xFFF8FFB3;
    total = equipment_bonus(slot, 0x40);
    if ((s16)total != 0) actor->equipmentStatusFlags |= 8;
    spiritGain = &lbl_8030B4D4.characters[characterId].spiritGain;
    *spiritGain = record->spiritGain;
    total = equipment_bonus(slot, 0x44);
    if ((s16)total != 0) { actor->equipmentStatusFlags |= 0x10000; *spiritGain = 0; }
    total = equipment_bonus(slot, 0x41);
    if ((s16)total != 0) actor->equipmentStatusFlags |= 4;
    total = equipment_bonus(slot, 0x42);
    if ((s16)total != 0) actor->equipmentStatusFlags |= 0x40;
    actor->unk10A = 0;
    total = equipment_bonus((s8)slot, 0x4E);
    if ((s16)total != 0) { actor->equipmentStatusFlags |= 0x40000; actor->unk10A = total; }
    actor->unk10C = 0;
    total = equipment_bonus(slot, 0x4D);
    if ((s16)total != 0) { actor->equipmentStatusFlags |= 0x20000; actor->unk10C = total; }
    total = equipment_bonus(slot, 0x4E);
    actor->unkB8 = total;
    actor->unk0 = (s8)actor->unkB8 + actor->unk2;
    actor->unkBA = base->unk24;
    total = equipment_bonus(slot, 0x49);
    actor->unkBA += total;
    actor->unk8 = actor->unkBA + actor->unkA;
    for (statIndex = 0; statIndex < 6; statIndex++) {
        total = base->elementMultipliers[statIndex] + equipment_bonus(slot, 0x20 + statIndex);
        total += effectGetValueForKind(&lbl_802C5790[(u8)lbl_80309DE4[slot]->weaponId].effect, 0x20 + statIndex);
        actor->baseElementMultipliers[statIndex] = total; actor->elementMultipliers[statIndex] = total + actor->elementMultiplierChanges[statIndex];
    }
    for (statIndex = 0; statIndex < 16; statIndex++) {
        total = base->effectMultipliers[statIndex] + equipment_bonus(slot, 0x30 + statIndex);
        total += effectGetValueForKind(&lbl_802C5790[(u8)lbl_80309DE4[slot]->weaponId].effect, 0x30 + statIndex);
        actor->baseEffectMultipliers[statIndex] = total; actor->effectMultipliers[statIndex] = total + actor->effectMultiplierChanges[statIndex];
    }
    for (statIndex = 0; statIndex < 5; statIndex++) {
        total = record->stats[statIndex] + equipment_bonus(slot, statIndex);
        total += effectGetValueForKind(&lbl_802C5790[(u8)lbl_80309DE4[slot]->weaponId].effect, statIndex);
        actor->basePrimaryStats[statIndex] = total; actor->primaryStats[statIndex] = total + actor->primaryStatChanges[statIndex];
        if (actor->primaryStats[statIndex] > 999) actor->primaryStats[statIndex] = 999;
    }
#define DERIVED(index, source, key) \
    total = actor->basePrimaryStats[source] + equipment_bonus(slot, key); \
    total += effectGetValueForKind(&lbl_802C5790[(u8)lbl_80309DE4[slot]->weaponId].effect, key); \
    actor->baseCombatStats[index] = total; actor->combatStats[index] = total + actor->combatStatChanges[index]; \
    if (actor->combatStats[index] > 999) actor->combatStats[index] = 999
    total = actor->basePrimaryStats[0] + equipment_bonus(slot, 0x10);
    total += effectGetValueForKind(&lbl_802C5790[(u8)lbl_80309DE4[slot]->weaponId].effect, 0x10);
    total += lbl_802C5790[(u8)lbl_80309DE4[slot]->weaponId].attackPower;
    actor->baseCombatStats[0] = total; actor->combatStats[0] = total + actor->combatStatChanges[0];
    if (actor->combatStats[0] > 999) actor->combatStats[0] = 999;
    DERIVED(1, 2, 0x11);
    DERIVED(2, 2, 0x12);
    total = lbl_802C5790[(u8)lbl_80309DE4[slot]->weaponId].accuracy;
    total += equipment_bonus(slot, 0x13);
    total += effectGetValueForKind(&lbl_802C5790[(u8)lbl_80309DE4[slot]->weaponId].effect, 0x13);
    actor->baseCombatStats[3] = total; actor->combatStats[3] = total + actor->combatStatChanges[3];
    if (actor->combatStats[3] > 999) actor->combatStats[3] = 999;
    DERIVED(4, 3, 0x14);
#undef DERIVED
    if (actor->equipmentStatusFlags & 8) lbl_80309DE4[slot]->statusFlags |= 8;
    if (actor->equipmentStatusFlags & 4) lbl_80309DE4[slot]->statusFlags |= 4;
    if (actor->equipmentStatusFlags & 0x10) lbl_80309DE4[slot]->statusFlags |= 0x10;
    if (actor->equipmentStatusFlags & 0x40) {
        lbl_80309DE4[slot]->statusFlags |= 0x40;
        actor->effectMultipliers[0] = 0; actor->effectMultipliers[1] = 0; actor->effectMultipliers[2] = 0; actor->effectMultipliers[3] = 0;
        actor->effectMultipliers[4] = 0; actor->effectMultipliers[5] = 0; actor->effectMultipliers[6] = 0; actor->effectMultipliers[7] = 0;
        actor->effectMultipliers[8] = 0; actor->effectMultipliers[9] = 0; actor->effectMultipliers[10] = 0; actor->effectMultipliers[11] = 0;
        actor->effectMultipliers[12] = 0; actor->effectMultipliers[13] = 0; actor->effectMultipliers[14] = 0; actor->effectMultipliers[15] = 0;
    }
    if (actor->equipmentStatusFlags & 0x40000) lbl_80309DE4[slot]->statusFlags |= 0x40000;
    if (actor->equipmentStatusFlags & 0x20000) lbl_80309DE4[slot]->statusFlags |= 0x20000;
    total = (s8)equipment_bonus(slot, 0x4F);
    total += effectGetValueForKind(&lbl_802C5790[(u8)lbl_80309DE4[slot]->weaponId].effect, 0x4F);
    statIndex = 0; do { actor->baseEffectMultipliers[statIndex] += total; actor->effectMultipliers[statIndex] += total; } while (++statIndex < 16);
}

#pragma opt_unroll_loops off

#define COPY_STAT(out, in, original, current, delta, count) \
    statIndex = 0; do { \
        (out)->original[statIndex] = (in)[statIndex]; (out)->current[statIndex] = (in)[statIndex]; (out)->delta[statIndex] = 0; \
    } while (++statIndex < count)

void battleInitEnemyActor(Actor *actor, Template *enemyTemplate)
{
    s32 statIndex;
    actor->unk0 = 0; actor->unkB8 = 0; actor->unk2 = 0; actor->unk4 = 0;
    actor->unk5 = 1; actor->unkB9 = 1; actor->unk6 = 0;
    actor->currentHp = enemyTemplate->maximumHp; actor->maximumHp = enemyTemplate->maximumHp;
    actor->unkBA = enemyTemplate->unk1C; actor->unk8 = enemyTemplate->unk1C;
    actor->unkA = 0; actor->unkC = 0; actor->unkE = 0;
    COPY_STAT(actor, enemyTemplate->elementMultipliers, baseElementMultipliers, elementMultipliers, elementMultiplierChanges, 6);
    COPY_STAT(actor, enemyTemplate->effectMultipliers, baseEffectMultipliers, effectMultipliers, effectMultiplierChanges, 16);
    COPY_STAT(actor, enemyTemplate->primaryStats, basePrimaryStats, primaryStats, primaryStatChanges, 5);
    COPY_STAT(actor, enemyTemplate->combatStats, baseCombatStats, combatStats, combatStatChanges, 6);
    actor->gridWidth = enemyTemplate->gridWidth; actor->gridHeight = enemyTemplate->gridHeight; actor->traitFlags = enemyTemplate->traitFlags;
    actor->unkB4 = 0; actor->weaponId = 0; actor->unk10 = 0; actor->statusFlags = 0;
    actor->unkB0 = enemyTemplate->unk28; actor->unk10A = 0; actor->unk10C = 0; actor->definition = enemyTemplate;
}

void battleInitPartyActor(s8 characterId, Actor *actor)
{
    Property *properties = &lbl_8030B4D4.characters[characterId];
    Record *record = &gameState.characters[characterId];
    Base *base = &lbl_802C4860[characterId];
    s32 statIndex;
    char gridWidth;
    u8 gridHeight;
    s16 traitFlags;
    f32 scale;
    actor->unkB8 = properties->unk0; actor->unk0 = (s8)properties->unk0;
    actor->unk2 = 0; actor->unk4 = 0; actor->unkB9 = properties->unk2; actor->unk5 = properties->unk2;
    actor->unk6 = 0; actor->currentHp = record->currentHp; actor->maximumHp = record->maximumHp;
    actor->unkBA = properties->unkE; actor->unk8 = properties->unkE; actor->unkA = 0; actor->unkC = 0; actor->unkE = 0;
    COPY_STAT(actor, properties->elementMultipliers, baseElementMultipliers, elementMultipliers, elementMultiplierChanges, 6);
    COPY_STAT(actor, properties->effectMultipliers, baseEffectMultipliers, effectMultipliers, effectMultiplierChanges, 16);
    COPY_STAT(actor, properties->primaryStats, basePrimaryStats, primaryStats, primaryStatChanges, 5);
    COPY_STAT(actor, properties->combatStats, baseCombatStats, combatStats, combatStatChanges, 6);
    gridHeight = base->gridHeight; gridWidth = base->gridWidth; actor->gridWidth = gridWidth;
    traitFlags = base->traitFlags; actor->gridHeight = gridHeight; scale = base->unk30; actor->traitFlags = traitFlags;
    actor->unkB4 = record->stat20; actor->weaponId = record->weaponId;
    actor->statusFlags = properties->equipmentStatusFlags; actor->equipmentStatusFlags = properties->equipmentStatusFlags;
    actor->unk10A = properties->unkA; actor->unk10C = properties->unkC; actor->unkB0 = scale;
    actor->currentMp = record->currentMp; actor->maximumMp = record->maximumMp; actor->weaponElement = record->weaponElement;
#ifdef PORT_GUEST
    if (port_cheat(PORT_CHEAT_MAGIC)) actor->currentMp = actor->maximumMp;
#endif
    actor->armorId = record->armorId; actor->accessoryId = record->accessoryId;
    actor->unk106 = record->unkC; actor->unk108 = record->stat22; actor->definition = base;
}
#undef COPY_STAT

static inline s32 qualifying_party(void)
{
    s32 slot;
    for (slot = 0; slot <= 3; slot++) {
        if (battleIsSlotActive((s8)slot) && (lbl_80309DE4[slot]->statusFlags & 0x10000)) return 1;
    }
    return 0;
}

/* NON_MATCHING: battleSetupEncounter - register allocation and branch merging; cache-failure frame preserved. */
void battleSetupEncounter(void)
{
    /* [V] Both reference and emitted C place the four cached pointers at
     * SP+8 and this filename at SP+0x18 in a0x60-byte frame. Cache index4
     * is deliberately not replaced by a new fallback or guard. */
    char filename[32];
    Template *templates[4];
    s32 slotOrEncounterId, cacheIndex, actorId, templateId, templateChunkIndex;
    battleEncounterDefinition *setup;

    slotOrEncounterId = 0; do { lbl_80309DCC[slotOrEncounterId] = -1; } while (++slotOrEncounterId < 12);
    lbl_80347390 = fn_801E1C7C(0x178);
    lbl_80347390->maximumSpirit = lbl_8030B4D4.maximumSpirit;
    slotOrEncounterId = 0; do { lbl_80347390->unkE[slotOrEncounterId][0] = -1; lbl_80347390->unkE[slotOrEncounterId][1] = -1; } while (++slotOrEncounterId < 8);
    lbl_80347390->unk30 = 0; lbl_80347390->unk34 = 0;
    lbl_80347390->unkC = gameState.defeatedEnemyCount;
    memCopy(lbl_80347390->consumableItems, gameState.inventory.groups.items, 0x140);
    lbl_80347384 = fn_801E1C7C(0x26); fn_802AC730(lbl_80347384, 0xFF, 0x26);
    for (slotOrEncounterId = 0; slotOrEncounterId <= 3; slotOrEncounterId++) {
        actorId = gameState.party[slotOrEncounterId];
        if (actorId != -1) {
            lbl_80309DE4[slotOrEncounterId] = fn_801E1A74(1, 0x114);
            battleInitPartyActor(actorId, lbl_80309DE4[slotOrEncounterId]); lbl_80347384->slots[slotOrEncounterId].actorId = actorId;
        } else lbl_80309DE4[slotOrEncounterId] = 0;
        lbl_80309DCC[slotOrEncounterId] = actorId;
    }
    if (qualifying_party()) { lbl_80347390->currentSpirit = 0; lbl_80347390->availableSpirit = 0; }
    else { lbl_80347390->currentSpirit = lbl_8030B4D4.initialSpirit; lbl_80347390->availableSpirit = lbl_8030B4D4.initialSpirit; }
#ifdef PORT_GUEST
    if (port_cheat(PORT_CHEAT_SPIRIT) && !qualifying_party()) lbl_80347390->currentSpirit = lbl_80347390->availableSpirit = lbl_80347390->maximumSpirit;
#endif
    lbl_80347390->unk5 = 0; lbl_80347390->unk4 = 0;
    slotOrEncounterId = lbl_803097F0[0];
    if (slotOrEncounterId != -1) {
        switch (slotOrEncounterId) {
        case 45: actorId = gameState.party[3]; if (actorId == 4) slotOrEncounterId = 46; else if (actorId == 5) slotOrEncounterId = 47; break;
        case 29: actorId = gameState.party[3]; if (actorId == 4) slotOrEncounterId = 48; else if (actorId == 5) slotOrEncounterId = 51; break;
        case 30: actorId = gameState.party[3]; if (actorId == 4) slotOrEncounterId = 49; else if (actorId == 5) { slotOrEncounterId = 52; lbl_803097F0[0] = 51; } break;
        case 31: actorId = gameState.party[3]; if (actorId == 4) slotOrEncounterId = 50; else if (actorId == 5) slotOrEncounterId = 53; break;
        case 69: actorId = gameState.party[3]; if (actorId == 4) slotOrEncounterId = 70; else if (actorId == 5) slotOrEncounterId = 71; break;
        }
        lbl_803097F0[0] = slotOrEncounterId;
        if (lbl_80347370 == 0) { if (lbl_803474A8 == 1) battleCreateMusicTask(1); else battleCreateMusicTask(0); }
        if (lbl_80347370 != 0) lbl_8034735C = lbl_803474B8;
        else lbl_8034735C = akFioLoadFile("/battle/epevent.evp");
#define EVENT (lbl_8034735C->encounters[slotOrEncounterId])
        lbl_80347390->unk5 = EVENT.unk24; lbl_80347390->unk4 = EVENT.unk23;
        lbl_80347390->unk0 = EVENT.unk22;
        EVENT.unk24 = -1; EVENT.unk23 = -1; EVENT.unk22 = 0xFF;
        /* [V] The original copies37 bytes at destination+2 after allocating38. */
        fn_802AC710(lbl_80347384->slots, &EVENT.unk1, 0x25);
        lbl_80347384->unk0 = -1; lbl_80347384->unk1 = EVENT.unk0;
        lbl_80347390->unk1 = lbl_80347384->unk1;
        lbl_80347390->unk2 = lbl_8030B4D4.unk2D7; lbl_80347390->unk3 = lbl_8030B4D4.unk2D8;
#undef EVENT
    } else {
        lbl_80347360 = lbl_803474B8; battleCreateMusicTask(0);
        actorId = lbl_803097F0[1];
        if (actorId == -1) setup = lbl_80347358;
        else setup = &lbl_80347360->setup.encounters[actorId];
        actorId = lbl_8030B4D4.unk2D6;
        lbl_80347384->unk0 = actorId;
        if (actorId == -1) lbl_80347384->unk0 = setup->unk0;
        lbl_80347390->unk0 = lbl_80347384->unk0;
        lbl_80347390->unk2 = lbl_8030B4D4.unk2D7; lbl_80347390->unk3 = lbl_8030B4D4.unk2D8;
        lbl_80347384->unk1 = setup->unk1; lbl_80347390->unk1 = setup->unk1;
        slotOrEncounterId = 0; do { lbl_80347384->slots[slotOrEncounterId + 4].actorId = setup->enemyIds[slotOrEncounterId]; } while (++slotOrEncounterId < 8);
    }
    lbl_80347388[0] = -1; lbl_80347388[1] = -1;
    lbl_80347388[2] = -1; lbl_80347388[3] = -1;
#ifdef PORT_GUEST
    if (port_battle_enemy() >= 0) { /* a test's battle (port_battle_test.h) */
        for (slotOrEncounterId = 4; slotOrEncounterId <= 11; slotOrEncounterId++) lbl_80347384->slots[slotOrEncounterId].actorId = -1;
        lbl_80347384->slots[4].actorId = port_battle_enemy();
    }
#endif
    for (slotOrEncounterId = 4; slotOrEncounterId <= 11; slotOrEncounterId++) {
        actorId = lbl_80347384->slots[slotOrEncounterId].actorId;
        if (actorId == -1) { lbl_80309DCC[slotOrEncounterId] = actorId; lbl_80309DE4[slotOrEncounterId] = 0; }
        else {
            templateId = (u8)actorId; lbl_80309DCC[slotOrEncounterId] = templateId;
            cacheIndex = 0;
            do {
                if (templateId == lbl_80347388[cacheIndex]) break;
                if (lbl_80347388[cacheIndex] == -1) {
                    lbl_80347388[cacheIndex] = templateId;
                    if (lbl_803097F0[1] == -1 BATTLE_TEST) {
                        if (templateId >= 128) {
                            templateId -= 128; sprintf(filename, "../battle/ebinit%03d.dat", templateId);
                            if (dvdFileExists(filename) == 0) sprintf(filename, "../battle/ecinit000.dat", templateId);
                        } else {
                            sprintf(filename, "../battle/ecinit%03d.dat", templateId);
                            if (dvdFileExists(filename) == 0) sprintf(filename, "../battle/ecinit000.dat", templateId);
                        }
                        templates[cacheIndex] = akFioLoadFile(filename);
                    } else {
                        templates[cacheIndex] = battleGetEnemyTemplate(templateId);
                        if (templates[cacheIndex] == 0) {
                            templateChunkIndex = lbl_80347360->templates[0].templateOffset;
                            templates[cacheIndex] = &((battleEnemyTemplateChunk *)lbl_80347360)[templateChunkIndex].enemyTemplate;
                        }
                    }
                    break;
                }
            } while (++cacheIndex < 4);
            lbl_80309DE4[slotOrEncounterId] = fn_801E1A74(1, 0x114);
            battleInitEnemyActor(lbl_80309DE4[slotOrEncounterId], templates[cacheIndex]);
        }
    }
}

/* NON_MATCHING: battleGetEnemyTemplate - merged filename paths and cursor/address setup. */
Template *battleGetEnemyTemplate(u8 enemyId)
{
    char filename[32];
    battleTemplateFileEntry *entry;
    File *base;
    s32 templateId = enemyId;
    s32 entryIndex, entryCount;

    if (lbl_803097F0[0] != -1) { entry = (battleTemplateFileEntry *)lbl_8034735C; base = (File *)entry; }
    else if (lbl_803097F0[1] == -1) {
        if (templateId >= 128) {
            templateId -= 128; sprintf(filename, "../battle/ebinit%03d.dat", templateId);
            if (dvdFileExists(filename) == 0) sprintf(filename, "../battle/ecinit000.dat", templateId);
        } else {
            sprintf(filename, "../battle/ecinit%03d.dat", templateId);
            if (dvdFileExists(filename) == 0) sprintf(filename, "../battle/ecinit000.dat", templateId);
        }
        return akFioLoadFile(filename);
    } else { entry = (battleTemplateFileEntry *)lbl_80347360; base = (File *)entry; }
    entryCount = 84; if (lbl_803097F0[0] != -1) entryCount = 200;
    for (entryIndex = 0; entryIndex < entryCount; entryIndex++, entry++) {
        if (entry->templateId == templateId) return (Template *)(entry->templateOffset + (u8 *)base);
    }
    return 0;
}

s32 battlePartySuppressesSpirit(void)
{
    s32 slot;
    for (slot = 0; slot <= 3; slot++) {
        if (battleIsSlotActive((s8)slot) && (lbl_80309DE4[slot]->statusFlags & 0x10000)) return 1;
    }
    return 0;
}

void battleConsumeItem(s16 itemId)
{
    Item *items = lbl_80347390->consumableItems;
    s32 itemIndex;
    itemIndex = 0;
    do {
        if (itemId == items[itemIndex].itemId) {
            items[itemIndex].count--;
            if (items[itemIndex].count <= 0) items[itemIndex].itemId = -1;
            return;
        }
    } while (++itemIndex < 80);
}

void battleAddItem(s16 itemId)
{
    Item *items = lbl_80347390->consumableItems;
    s32 itemIndex;
    itemIndex = 0;
    do {
        if (itemId == items[itemIndex].itemId) { if (items[itemIndex].count < 99) items[itemIndex].count++; return; }
    } while (++itemIndex < 80);
    itemIndex = 0;
    do {
        if (items[itemIndex].itemId == -1) { items[itemIndex].itemId = itemId; items[itemIndex].count = 1; return; }
    } while (++itemIndex < 80);
}

#pragma readonly_strings reset
