#include "game/system/gameplay_utilities.h"
#include "game/system/game_state.h"
extern shipDefinition lbl_802D6740[];
extern shipEquipmentDefinition lbl_802D7E4C[];
extern shipAccessoryDefinition lbl_802D83EC[];
extern shipCrewDefinition lbl_802D8E64[];
extern shipStatsStateView lbl_8030B4D4;
extern s32 shipCrewIsActive(s8);
extern void *memCopy(void *, const void *, u32);
extern void inventoryAddItem(s16);
extern void inventoryRemoveItem(s16);

/* [V] Original word arithmetic wraps before the signed comparison. */
static inline s32 addGrowth(s32 base, s32 bonus, s8 level, s32 growth)
{
    return (s32)((u32)base + (u32)bonus + (u32)level * (u32)growth);
}
s32 shipCrewIsValidId(s32 value)
{
    s32 valid = 0;
    if (value >= 0 && value < 22) valid = 1;
    return valid;
}
s32 shipIsValidEquipmentId(s32 value)
{
    s32 valid = 0;
    if (value >= 400 && value <= 439) valid = 1;
    return valid;
}
s32 shipIsValidId(s32 value)
{
    s32 valid = 0;
    if (value >= 0 && value < 5) valid = 1;
    return valid;
}

/* NON_MATCHING: shipCrewGetModifierValue - pass 1: typed modifier lookup folds repeated range and fixed-address tests. */
s32 shipCrewGetModifierValue(s32 entry, s32 kind)
{
    s32 value = 0;
    if (shipCrewIsValidId(entry) && kind >= 0 && kind < 98) {
        shipStatModifier *modifier = &lbl_802D8E64[entry].modifier;
        if (modifier->kind == kind) value = modifier->value;
    }
    return value;
}

/* NON_MATCHING: shipCrewBuildActiveRoster - pass 1: counted fill replaces eight-byte unrolling. */
s32 shipCrewBuildActiveRoster(s8 *roster)
{
    s32 count = 0, i;
    if (roster != 0) {
        for (i = 0; i < 22 && count < 22; i++) {
            if (shipCrewIsActive((s8)i)) roster[count++] = (s8)i;
        }
        for (i = count; i < 22; i++) roster[i] = -1;
    }
    return count;
}

/* NON_MATCHING: shipSumModifierValueByKind - pass 1: typed loops consolidate repeated validation and paired accessory unrolling. */
s32 shipSumModifierValueByKind(ShipRecord *ship, s8 *roster, s32 kind)
{
    s32 total = 0, i, j, id;
    if (ship == 0 || roster == 0 || kind < 0 || kind >= 98) return 0;
    for (i = 0; i < 5; i++) {
        id = ship->cannons[i];
        if (shipIsValidEquipmentId(id)) {
            shipStatModifier *modifier = &lbl_802D7E4C[id - 400].modifier;
            if (modifier->kind == kind) total += modifier->value;
        }
    }
    for (i = 0; i < 3; i++) {
        id = ship->accessories[i];
        if (id >= 440 && id <= 479) {
            for (j = 0; j < 4; j++) {
                shipStatModifier *modifier = &lbl_802D83EC[id - 440].modifiers[j];
                if (modifier->kind == kind) total += modifier->value;
            }
        }
    }
    for (i = 0; i < 22; i++) total += shipCrewGetModifierValue(roster[i], kind);
    /* At most 39 signed-halfword contributions cannot overflow s32. */
    return total;
}
s32 shipGetEquipmentAttribute(ShipRecord *ship, s8 *roster, shipEquipmentDefinition *item)
{
    s32 value = 0;
    if (item != 0) value = item->attribute;
    return value;
}
s32 shipGetEquipmentCategory(ShipRecord *ship, s8 *roster, shipEquipmentDefinition *item)
{
    s32 value = 0;
    if (item != 0) value = item->category;
    return value;
}

/* NON_MATCHING: shipCalcEquipmentCost - pass 1: typed item and explicit argument forwarding alter temporary allocation. */
s32 shipCalcEquipmentCost(ShipRecord *ship, s8 *roster, shipEquipmentDefinition *item)
{
    s32 result = 0, kind;
    if (item != 0) result = item->cost;
    if (item != 0 && ship != 0 && roster != 0 && item->kind >= 0 && item->kind < 4) {
        switch (item->kind) {
        case 0: kind = 49; break;
        case 1: kind = 65; break;
        case 2: kind = 81; break;
        case 3: kind = 97; break;
        default: kind = 0x62; break;
        }
        result += shipSumModifierValueByKind(ship, roster, kind);
    }
    return result;
}

/* NON_MATCHING: shipCalcEquipmentPower - pass 1: typed item and explicit argument forwarding alter temporary allocation. */
s32 shipCalcEquipmentPower(ShipRecord *ship, s8 *roster, shipEquipmentDefinition *item)
{
    s32 result = 0, kind;
    if (item != 0) result = item->power;
    if (item != 0 && ship != 0 && roster != 0 && item->kind >= 0 && item->kind < 4) {
        switch (item->kind) {
        case 0: kind = 48; break;
        case 1: kind = 64; break;
        case 2: kind = 80; break;
        case 3: kind = 96; break;
        default: kind = 0x62; break;
        }
        result += shipSumModifierValueByKind(ship, roster, kind);
    }
    return result;
}

/* NON_MATCHING: shipCalcValue - pass 1: typed definition lookup folds fixed-address checks. */
s32 shipCalcValue(ShipRecord *ship, s8 *roster)
{
    s32 result = 0;
    if (ship != 0 && roster != 0 && shipIsValidId(ship->id)) {
        result = (s32)((u32)lbl_802D6740[ship->id].value + (u32)shipSumModifierValueByKind(ship, roster, 7));
    }
    return result;
}

/* NON_MATCHING: fn_8021A83C - pass 1: validation-only branches can fold; every original path returns zero. */
s32 fn_8021A83C(ShipRecord *ship, s8 *roster)
{
    s32 result = 0;
    if (ship != 0 && roster != 0 && shipIsValidId(ship->id)) result = 0;
    return result;
}

/* NON_MATCHING: fn_8021A880 - pass 1: typed definition lookup and explicit unsigned word wrap alter expression scheduling. */
s32 fn_8021A880(ShipRecord *ship, s8 *roster)
{
    s32 result = 0;
    if (ship != 0 && roster != 0 && shipIsValidId(ship->id)) {
        shipDefinition *definition = &lbl_802D6740[ship->id];
        s32 value = addGrowth(definition->stat22, shipSumModifierValueByKind(ship, roster, 6), ship->level, definition->growth56);
        result = 999;
        if (value < 999) result = value;
    }
    return result;
}

/* NON_MATCHING: fn_8021A940 - pass 1: typed definition lookup and explicit unsigned word wrap alter expression scheduling. */
s32 fn_8021A940(ShipRecord *ship, s8 *roster)
{
    s32 result = 0;
    if (ship != 0 && roster != 0 && shipIsValidId(ship->id)) {
        shipDefinition *definition = &lbl_802D6740[ship->id];
        s32 value = addGrowth(definition->stat1A, 0, ship->level, definition->growth4E);
        result = 99;
        if (value < 99) result = value;
    }
    return result;
}

/* NON_MATCHING: fn_8021A9C4 - pass 1: typed definition lookup and explicit unsigned word wrap alter expression scheduling. */
s32 fn_8021A9C4(ShipRecord *ship, s8 *roster)
{
    s32 result = 0;
    if (ship != 0 && roster != 0 && shipIsValidId(ship->id)) {
        shipDefinition *definition = &lbl_802D6740[ship->id];
        s32 value = addGrowth(definition->stat18, 0, ship->level, definition->growth4C);
        result = 99;
        if (value < 99) result = value;
    }
    return result;
}

/* NON_MATCHING: fn_8021AB60 - pass 1: typed definition lookup and explicit unsigned word wrap alter expression scheduling. */
s32 fn_8021AB60(ShipRecord *ship, s8 *roster)
{
    s32 result = 0;
    if (ship != 0 && roster != 0 && shipIsValidId(ship->id)) {
        shipDefinition *definition = &lbl_802D6740[ship->id];
        s32 value = addGrowth(definition->stat20, shipSumModifierValueByKind(ship, roster, 4), ship->level, definition->growth54);
        result = 999;
        if (value < 999) result = value;
    }
    return result;
}

/* NON_MATCHING: fn_8021AC20 - pass 1: typed definition lookup and explicit unsigned word wrap alter expression scheduling. */
s32 fn_8021AC20(ShipRecord *ship, s8 *roster)
{
    s32 result = 0;
    if (ship != 0 && roster != 0 && shipIsValidId(ship->id)) {
        shipDefinition *definition = &lbl_802D6740[ship->id];
        s32 value = addGrowth(definition->stat1E, shipSumModifierValueByKind(ship, roster, 3), ship->level, definition->growth52);
        result = 999;
        if (value < 999) result = value;
    }
    return result;
}

/* NON_MATCHING: fn_8021ACE0 - pass 1: typed definition lookup and explicit unsigned word wrap alter expression scheduling. */
s32 fn_8021ACE0(ShipRecord *ship, s8 *roster)
{
    s32 result = 0;
    if (ship != 0 && roster != 0 && shipIsValidId(ship->id)) {
        shipDefinition *definition = &lbl_802D6740[ship->id];
        s32 value = addGrowth(definition->stat1C, shipSumModifierValueByKind(ship, roster, 2), ship->level, definition->growth50);
        result = 999;
        if (value < 999) result = value;
    }
    return result;
}

/* NON_MATCHING: shipCalcMaxHp - pass 1: typed definition lookup and explicit unsigned word wrap alter expression scheduling. */
s32 shipCalcMaxHp(ShipRecord *ship, s8 *roster)
{
    s32 result = 0;
    if (ship != 0 && roster != 0 && shipIsValidId(ship->id)) {
        shipDefinition *definition = &lbl_802D6740[ship->id];
        s32 value = addGrowth(definition->baseMaxHp, shipSumModifierValueByKind(ship, roster, 0), ship->level, definition->hpGrowthPerLevel);
        result = 999999;
        if (value < 999999) result = value;
    }
    return result;
}

/* NON_MATCHING: shipCalcElementStat - pass 1: typed element array and explicit forwarding alter indexed lookup allocation. */
s32 shipCalcElementStat(ShipRecord *ship, s8 *roster, s32 element)
{
    s32 result = 0, kind;
    if (ship != 0 && roster != 0 && shipIsValidId(ship->id) && element >= 0 && element < 6) {
        s16 base = lbl_802D6740[ship->id].elements[element];
        switch (element) {
        case 0: kind = 0x20; break;
        case 1: kind = 0x21; break;
        case 2: kind = 0x22; break;
        case 3: kind = 0x23; break;
        case 4: kind = 0x24; break;
        case 5: kind = 0x25; break;
        default: kind = 0x20; break;
        }
        result = base + shipSumModifierValueByKind(ship, roster, kind);
    }
    return result;
}

/* NON_MATCHING: shipFillEquipmentSlotStats - pass 1: typed output and range helpers change branch layout. */
void shipFillEquipmentSlotStats(shipEquipmentStats *output, ShipRecord *ship, s8 *roster, s32 slot)
{
    if (output != 0) {
        if (ship != 0 && slot >= 0 && slot < 5 && shipIsValidEquipmentId(ship->cannons[slot])) {
            shipEquipmentDefinition *item = &lbl_802D7E4C[ship->cannons[slot] - 400];
            output->power = (s16)shipCalcEquipmentPower(ship, roster, item);
            output->cost = (s16)shipCalcEquipmentCost(ship, roster, item);
            output->category = item->category;
            output->attribute = item->attribute;
        } else {
            output->power = 0;
            output->cost = 0;
            output->category = 0;
            output->attribute = 0;
        }
    }
}

/* NON_MATCHING: shipFillStats - pass 1: typed arrays replace inlined lookups and pointer induction. */
void shipFillStats(shipDerivedStats *output, ShipRecord *ship, s8 *roster)
{
    s32 i;
    output->maxHp = shipCalcMaxHp(ship, roster);
    output->stat4 = (s16)fn_8021ACE0(ship, roster);
    output->stat6 = (s16)fn_8021AC20(ship, roster);
    output->stat8 = (s16)fn_8021AB60(ship, roster);
    for (i = 0; i < 6; i++) output->elements[i] = (s16)shipCalcElementStat(ship, roster, i);
    output->stat16 = (s16)fn_8021A9C4(ship, roster);
    output->stat18 = (s16)fn_8021A940(ship, roster);
    output->stat1A = (s16)fn_8021A880(ship, roster);
    output->stat1C = (s16)fn_8021A83C(ship, roster);
    output->value = shipCalcValue(ship, roster);
    if (ship != 0) for (i = 0; i < 5; i++) shipFillEquipmentSlotStats(&output->equipment[i], ship, roster, i);
}

/* NON_MATCHING: shipFillStatsWithActiveCrew - pass 1: shared roster fill replaces the inlined fill. */
void shipFillStatsWithActiveCrew(shipDerivedStats *output, ShipRecord *ship)
{
    s8 roster[22];
    shipCrewBuildActiveRoster(roster);
    shipFillStats(output, ship, roster);
}

/* NON_MATCHING: shipRecalcStats - pass 1: shared roster fill replaces the inlined fill. */
void shipRecalcStats(void)
{
    s8 roster[22];
    shipCrewBuildActiveRoster(roster);
    shipFillStats(&lbl_8030B4D4.ship, &gameState.ship, roster);
}

/* NON_MATCHING: shipRestoreHpToMaximum - pass 1: shared roster fill replaces the inlined fill. */
void shipRestoreHpToMaximum(void)
{
    s8 roster[22];
    shipCrewBuildActiveRoster(roster);
    gameState.ship.currentHp = shipCalcMaxHp(&gameState.ship, roster);
}

/* [V] Both setters store accessories at 1580, not 158A: retain the overlap. */
static inline void equipDefinition(shipDefinition *definition)
{
    s32 i; s16 item;
    for (i = 0; i < 5; i++) {
        item = definition->equipment[i];
        if (shipIsValidEquipmentId(item)) {
            gameState.ship.cannons[i] = item;
            inventoryAddItem(item);
        }
    }
    for (i = 0; i < 3; i++) {
        item = definition->accessories[i];
        if (item >= 440 && item <= 479) {
            gameState.ship.cannons[i] = item;
            inventoryAddItem(item);
        }
    }
}

/* NON_MATCHING: shipSetDefinition - pass 1: typed loops and shared refresh helpers replace inlined validations and roster construction. */
void shipSetDefinition(s32 id)
{
    if (shipIsValidId(id)) {
        shipDefinition *definition = &lbl_802D6740[id];
        gameState.ship.id = (s8)id;
        memCopy(gameState.ship.name, definition, 17);
        gameState.ship.name[16] = 0;
        shipRestoreHpToMaximum();
        shipRecalcStats();
    }
}

/* NON_MATCHING: shipReplaceEquipmentFromDefinition - pass 1: typed loops and shared refresh helpers replace inlined validations and roster construction. */
void shipReplaceEquipmentFromDefinition(s32 id)
{
    if (shipIsValidId(id)) {
        shipDefinition *definition = &lbl_802D6740[id];
        s32 i;
        gameState.ship.id = (s8)id;
        memCopy(gameState.ship.name, definition, 17);
        gameState.ship.name[16] = 0;
        for (i = 0; i < 5; i++) gameState.ship.cannons[i] = -1;
        for (i = 0; i < 3; i++) gameState.ship.accessories[i] = -1;
        inventoryRemoveItem(430);
        equipDefinition(definition);
        shipRestoreHpToMaximum();
        shipRecalcStats();
    }
}

/* NON_MATCHING: shipLoadDefinitionAndSpecialEquipment - pass 1: typed loops and shared refresh helpers replace inlined validations and roster construction. */
void shipLoadDefinitionAndSpecialEquipment(s32 id)
{
    if (shipIsValidId(id)) {
        shipDefinition *definition = &lbl_802D6740[id];
        s16 item;
        gameState.ship.id = (s8)id;
        memCopy(gameState.ship.name, definition, 17);
        gameState.ship.name[16] = 0;
        item = definition->equipment[4];
        if (shipIsValidEquipmentId(item)) {
            gameState.ship.cannons[4] = item;
            inventoryAddItem(item);
        }
        shipRestoreHpToMaximum();
        shipRecalcStats();
    }
}

/* NON_MATCHING: shipInitLevelAndEquipmentFromDefinition - pass 1: typed loops and shared refresh helpers replace inlined validations and roster construction. */
void shipInitLevelAndEquipmentFromDefinition(s32 id)
{
    if (shipIsValidId(id)) {
        shipDefinition *definition = &lbl_802D6740[id];
        gameState.ship.level = 0;
        gameState.ship.id = (s8)id;
        memCopy(gameState.ship.name, definition, 17);
        gameState.ship.name[16] = 0;
        equipDefinition(definition);
        shipRestoreHpToMaximum();
        shipRecalcStats();
    }
}

/* NON_MATCHING: shipSetupById - pass 1: shared refresh replaces inlined fill; IDs >=5 still do nothing. */
void shipSetupById(s32 id)
{
    if (id < 0) {
        shipResetData();
        shipRecalcStats();
    } else {
        switch (id) {
        case 0: shipLoadDefinitionAndSpecialEquipment(id); break;
        case 1: shipInitLevelAndEquipmentFromDefinition(id); break;
        case 2: shipReplaceEquipmentFromDefinition(id); break;
        case 3: case 4: shipSetDefinition(id); break;
        }
    }
}

/* NON_MATCHING: shipResetData - pass 1: typed loops replace partially unrolled clears. */
void shipResetData(void)
{
    s32 i;
    gameState.ship.id = -1;
    gameState.ship.level = 0;
    gameState.ship.currentHp = 0;
    for (i = 0; i < 17; i++) gameState.ship.name[i] = 0;
    for (i = 0; i < 5; i++) gameState.ship.cannons[i] = -1;
    for (i = 0; i < 3; i++) gameState.ship.accessories[i] = -1;
}

extern collisionObjectSlot lbl_803154B0[8];
extern collisionObjectSlot *lbl_8034752C;
extern s16 lbl_80347528, lbl_8034752A;
extern s32 lbl_803474C0, lbl_803474C4;
extern void *fn_801E1C7C(u32);
extern void memFree(void *);
static inline s16 findObject(collisionObjectSlot *slot, u16 id)
{
    s32 i;
    for (i = 0; i < slot->objectCount; i++) {
        if (slot->objects[i].id == id) return (s16)i;
    }
    return -1;
}

collisionObjectRequest * collisionContactCreate(u16 slotId, u16 objectId, s16 keyIndex);

void collisionContactInit(u16 slotId, u16 objectId, collisionObjectRequest *request);

collisionObject * collisionResolveContactObject(collisionObjectRequest *request);

collisionObject * collisionFindObjectById(u16 slotId, u16 objectId);

collisionObject * collisionSetObjectKey(u16 slotId, u16 objectId, s16 keyOffset);

s16 collisionFindObjectSlotIndex(collisionObjectSlot *slots, s16 count, u16 id);

void collisionReleaseAllObjectSlots(void);

s16 collisionReleaseObjectSlot(u16 id);

void collisionInitObjectSlots(void);

extern collisionCollider *lbl_80347520, *lbl_80347524;
extern s16 lbl_8034751C;
extern collisionOverlapInfo lbl_8030E7F0;
extern u16 lbl_802F8A20[];
extern void *fn_801E1A74(s32,u32);
extern void *memset(void *,s32,u32);
extern void njUnitMatrix(collisionMatrix4 *);
extern void njTranslate(collisionMatrix4 *,f32,f32,f32);
extern void njScale(collisionMatrix4 *,f32,f32,f32);
extern void njRotateZXY(collisionMatrix4 *,s32,s32,s32);
extern void njCalcPoint(collisionMatrix4 *,collisionVector3 *,collisionVector3 *);
extern s32 fn_8028DAE4(collisionBox *,collisionBox *);
extern s32 fn_8028DD5C(collisionBox *,collisionCapsule *);
extern s32 fn_8028ED64(collisionBox *,collisionSphere *);
extern s32 fn_8028F408(collisionCapsule *,collisionCapsule *);
extern s32 fn_8028F884(collisionSphere *,collisionCapsule *);
extern s32 fn_8028F95C(collisionSphere *,collisionSphere *);
static inline collisionShape *firstShape(collisionCollider *collider)
{
    return (collisionShape *)(collider+1);
}
static inline collisionShape *nextShape(collisionShape *shape)
{
    switch (shape->kind) {
    case 0: return (collisionShape *)(&shape->box+1);
    case 1: return (collisionShape *)(&shape->sphere+1);
    case 2: return (collisionShape *)(&shape->capsule+1);
    }
    return shape;
}

/* NON_MATCHING: colliderCreateCapsule - pass 1: typed allocation retains the reference partial initialization and changes copy scheduling. */
collisionCollider * colliderCreateCapsule(collisionCapsule *definition)
{
    collisionCapsuleCollider *allocation = fn_801E1A74(1,sizeof(*allocation));
    if (allocation != 0) {
        collisionCollider *collider = &allocation->collider;
        collider->position = &allocation->position;
        collider->scale = &allocation->scale;
        collider->angles = &allocation->angles;
        collider->offset = 0; collider->offsetAngles = 0;
        collider->position->z = collider->position->y = collider->position->x = 0.0f;
        collider->angles->z = collider->angles->y = collider->angles->x = 0;
        collider->scale->z = collider->scale->y = collider->scale->x = 1.0f;
        collider->count = 1; collider->order = 0xFFFF;
        collider->callback = 0; collider->next = collider->previous = 0;
        allocation->shape.original = *definition;
        allocation->shape.kind = 2;
    }
    return allocation == 0 ? 0 : &allocation->collider;
}

/* NON_MATCHING: colliderCreateSphere - pass 1: typed allocation retains the reference partial initialization and changes copy scheduling. */
collisionCollider * colliderCreateSphere(collisionSphere *definition)
{
    collisionSphereCollider *allocation = fn_801E1A74(1,sizeof(*allocation));
    if (allocation != 0) {
        collisionCollider *collider = &allocation->collider;
        collider->position = &allocation->position;
        collider->scale = &allocation->scale;
        collider->angles = &allocation->angles;
        collider->offset = 0; collider->offsetAngles = 0;
        collider->position->z = collider->position->y = collider->position->x = 0.0f;
        collider->angles->z = collider->angles->y = collider->angles->x = 0;
        collider->scale->z = collider->scale->y = collider->scale->x = 1.0f;
        collider->count = 1; collider->order = 0xFFFF;
        collider->callback = 0; collider->next = collider->previous = 0;
        allocation->shape.original = *definition;
        allocation->shape.kind = 1;
    }
    return allocation == 0 ? 0 : &allocation->collider;
}

/* NON_MATCHING: colliderCreateBox - pass 1: typed allocation retains the reference partial initialization and changes copy scheduling. */
collisionCollider * colliderCreateBox(collisionBox *definition)
{
    collisionBoxCollider *allocation = fn_801E1A74(1,sizeof(*allocation));
    if (allocation != 0) {
        collisionCollider *collider = &allocation->collider;
        memset(allocation,0,sizeof(*allocation));
        collider->position = &allocation->position;
        collider->scale = &allocation->scale;
        collider->angles = &allocation->angles;
        collider->offset = 0; collider->offsetAngles = 0;
        collider->position->z = collider->position->y = collider->position->x = 0.0f;
        collider->angles->z = collider->angles->y = collider->angles->x = 0;
        collider->scale->z = collider->scale->y = collider->scale->x = 1.0f;
        collider->count = 1; collider->order = 0xFFFF;
        collider->callback = 0; collider->next = collider->previous = 0;
        allocation->shape.original = *definition;
        boxSortVertices(&allocation->shape.original);
        allocation->shape.kind = 0;
    }
    return allocation == 0 ? 0 : &allocation->collider;
}

/* NON_MATCHING: collTestCapsuleAgainstShape - pass 1: typed geometry calls retain zero-on-contact and default input-pointer return. */
collisionShape * collTestCapsuleAgainstShape(collisionCapsule *input, collisionShape *shape)
{
    switch (shape->kind) {
    case 0:
        lbl_8030E7F0.secondKind = 0;
        if (fn_8028DD5C(&shape->box.transformed, input)) return 0;
        return nextShape(shape);
    case 1:
        lbl_8030E7F0.secondKind = 1;
        if (fn_8028F884(&shape->sphere.transformed, input)) return 0;
        return nextShape(shape);
    case 2:
        lbl_8030E7F0.secondKind = 2;
        if (fn_8028F408(input, &shape->capsule.transformed)) return 0;
        return nextShape(shape);
    }
    return shape;
}

/* NON_MATCHING: collisionTestSphereVsShape - pass 1: typed geometry calls retain zero-on-contact and default input-pointer return. */
collisionShape * collisionTestSphereVsShape(collisionSphere *input, collisionShape *shape)
{
    switch (shape->kind) {
    case 0:
        lbl_8030E7F0.secondKind = 0;
        if (fn_8028ED64(&shape->box.transformed, input)) return 0;
        return nextShape(shape);
    case 1:
        lbl_8030E7F0.secondKind = 1;
        if (fn_8028F95C(input, &shape->sphere.transformed)) return 0;
        return nextShape(shape);
    case 2:
        lbl_8030E7F0.secondKind = 2;
        if (fn_8028F884(input, &shape->capsule.transformed)) return 0;
        return nextShape(shape);
    }
    return shape;
}

/* NON_MATCHING: collisionTestBoxAgainstShape - pass 1: typed geometry calls retain zero-on-contact and default input-pointer return. */
collisionShape * collisionTestBoxAgainstShape(collisionBox *input, collisionShape *shape)
{
    switch (shape->kind) {
    case 0:
        lbl_8030E7F0.secondKind = 0;
        if (fn_8028DAE4(input, &shape->box.transformed)) return 0;
        return nextShape(shape);
    case 1:
        lbl_8030E7F0.secondKind = 1;
        if (fn_8028ED64(input, &shape->sphere.transformed)) return 0;
        return nextShape(shape);
    case 2:
        lbl_8030E7F0.secondKind = 2;
        if (fn_8028DD5C(input, &shape->capsule.transformed)) return 0;
        return nextShape(shape);
    }
    return shape;
}

/* NON_MATCHING: colliderTransformShape - pass 1: typed transforms retain ordered less-than scale selection, including unordered bare-bge behavior. */
collisionShape * colliderTransformShape(collisionMatrix4 *matrix, collisionVector3 *scale, collisionShape *shape)
{
    s32 i;
    f32 maximum;
    switch (shape->kind) {
    case 0:
        if (scale != 0) njScale(matrix,scale->x,scale->y,scale->z);
        for (i=0;i<8;i++) njCalcPoint(matrix,&shape->box.original.vertices[i],&shape->box.transformed.vertices[i]);
        break;
    case 1:
        njCalcPoint(matrix,&shape->sphere.original.center,&shape->sphere.transformed.center);
        if (scale != 0) {
            maximum=scale->x;
            if (maximum < scale->y) maximum=scale->y;
            if (maximum < scale->z) maximum=scale->z;
        } else maximum=1.0f;
        shape->sphere.transformed.radius=shape->sphere.original.radius*maximum;
        break;
    case 2:
        njCalcPoint(matrix,&shape->capsule.original.start,&shape->capsule.transformed.start);
        njCalcPoint(matrix,&shape->capsule.original.end,&shape->capsule.transformed.end);
        shape->capsule.transformed.radius=shape->capsule.original.radius;
        break;
    }
    return nextShape(shape);
}

/* NON_MATCHING: colliderUpdateWorldShapes - pass 1: typed shape fields and structured loops change register allocation. */
void colliderUpdateWorldShapes(collisionCollider *collider)
{
    collisionMatrix4 matrix;
    collisionShape *shape;
    s32 i;
    njUnitMatrix(&matrix);
    if (collider->position != 0) njTranslate(&matrix,collider->position->x,collider->position->y,collider->position->z);
    if (collider->angles != 0) njRotateZXY(&matrix,collider->angles->x,collider->angles->y,collider->angles->z);
    if (collider->offset != 0) njTranslate(&matrix,collider->offset->x,collider->offset->y,collider->offset->z);
    if (collider->offsetAngles != 0) njRotateZXY(&matrix,collider->offsetAngles->x,collider->offsetAngles->y,collider->offsetAngles->z);
    shape=firstShape(collider);
    for (i=0;i<collider->count;i++) shape=colliderTransformShape(&matrix,collider->scale,shape);
}

/* NON_MATCHING: colliderInitList - pass 1: external-state reset remains in the assembly fallback unit. */
void colliderInitList(void)
{
    lbl_80347520=0;
    lbl_80347524=0;
    lbl_8034751C=0;
}

/* NON_MATCHING: colliderDestroy - pass 1: typed shape fields and structured loops change register allocation. */
void colliderDestroy(collisionCollider *collider)
{
    colliderListRemove(collider);
    memFree(collider);
}

void colliderListRemove(collisionCollider *collider)
{
    collisionCollider *current,*previous,*next;
    if (collider==0) return;
    for (current=lbl_80347524;current!=0;current=current->next) if (collider==current) break;
    if (current==0) return;
    lbl_8034751C=(s16)(lbl_8034751C-1);
    next=collider->next; previous=collider->previous;
    if (next==0) {
        if (previous==0) { lbl_80347520=0; lbl_80347524=0; }
        else { lbl_80347520=previous; previous->next=0; }
    } else if (previous!=0) { previous->next=next; next->previous=previous; }
    else { lbl_80347524=next; next->previous=0; }
}

/* NON_MATCHING: colliderListInsert - pass 1: typed sorted insertion retains the original unreachable sentinel comparison, rather than changing it to FFFF. */
void colliderListInsert(collisionCollider *collider)
{
    collisionCollider *current,*before=0,*tail;
    if (collider==0) return;
    if (lbl_8034751C==0) {
        lbl_80347520=collider; lbl_8034751C=1; lbl_80347524=collider;
        collider->next=collider->previous=0;
        return;
    }
    /* [V] lhz then addis: even order FFFF cannot equal FFFF after +10000. */
    if ((u32)collider->order+0x10000U != 0xFFFFU) {
        for (current=lbl_80347524;current!=0;current=current->next) {
            if (collider==current) return;
            if (before==0 && collider->order<current->order) before=current;
        }
        lbl_8034751C=(s16)(lbl_8034751C+1);
        if (before==0) {
            tail=lbl_80347520; collider->next=0; collider->previous=tail;
            tail->next=collider; lbl_80347520=collider;
        } else if (before->previous==0) {
            collider->previous=0; collider->next=before; before->previous=collider; lbl_80347524=collider;
        } else {
            current=before->previous; current->next=collider; before->previous=collider;
            collider->previous=current; collider->next=before;
        }
    } else {
        tail=lbl_80347520;
        for (current=tail;current!=0;current=current->previous) if (collider==current) return;
        lbl_8034751C=(s16)(lbl_8034751C+1);
        collider->next=0; collider->previous=tail; tail->next=collider; lbl_80347520=collider;
    }
}

/* NON_MATCHING: colliderTestOverlap - pass 1: typed variable-size shape traversal changes scheduling; only explicit collision updates scratch kinds. */
s32 colliderTestOverlap(collisionCollider *first, collisionCollider *second)
{
    collisionShape *a=firstShape(first),*b,*result;
    s32 i,j;
    lbl_8030E7F0.firstContext=((u32)first->mask<<16)|first->id;
    lbl_8030E7F0.secondContext=((u32)second->mask<<16)|second->id;
    for (i=0;i<first->count;i++) {
        lbl_8030E7F0.first=a; b=firstShape(second);
        for (j=0;j<second->count;j++) {
            lbl_8030E7F0.second=b; result=b;
            switch (a->kind) {
            case 0: result=collisionTestBoxAgainstShape(&a->box.transformed,b); lbl_8030E7F0.firstKind=0; break;
            case 1: result=collisionTestSphereVsShape(&a->sphere.transformed,b); lbl_8030E7F0.firstKind=1; break;
            case 2: result=collTestCapsuleAgainstShape(&a->capsule.transformed,b); lbl_8030E7F0.firstKind=2; break;
            }
            if (result==0) return 1;
            b=result;
        }
        a=nextShape(a);
    }
    return 0;
}

static inline void notifyCollision(collisionCollider *first,collisionCollider *second)
{
    if (first->callback==0 || first->callback(first,second)!=0) first->flags=(s16)(first->flags|0x4000);
    if (second->callback==0 || second->callback(second,first)!=0) second->flags=(s16)(second->flags|0x4000);
}

/* NON_MATCHING: colliderFindHitByMaskAndNotify - pass 1: typed traversal changes allocation; callbacks retain order and reread the second callback after the first call. */
collisionCollider * colliderFindHitByMaskAndNotify(u16 mask, collisionCollider *input)
{
    collisionCollider *candidate;
    for (candidate=lbl_80347524;candidate!=0;candidate=candidate->next) {
        if (candidate!=input && candidate->flags>=0 && (candidate->mask & mask)==mask && colliderTestOverlap(input,candidate)==1) {
            notifyCollision(input,candidate);
            return candidate;
        }
    }
    return 0;
}

/* NON_MATCHING: colliderFindNextHit - pass 1: typed traversal changes allocation; callbacks retain order and reread the second callback after the first call. */
collisionCollider * colliderFindNextHit(collisionCollider *input, collisionCollider *after)
{
    collisionCollider *candidate;
    for (candidate=after->next;candidate!=0;candidate=candidate->next) {
        if (candidate!=input && candidate->flags>=0 && colliderTestOverlap(input,candidate)==1) {
            notifyCollision(input,candidate);
            return candidate;
        }
    }
    return 0;
}

/* NON_MATCHING: collisionFindFirstHit - pass 1: typed traversal changes allocation; callbacks retain order and reread the second callback after the first call. */
collisionCollider * collisionFindFirstHit(collisionCollider *input)
{
    collisionCollider *candidate;
    for (candidate=lbl_80347524;candidate!=0;candidate=candidate->next) {
        if (candidate!=input && candidate->flags>=0 && colliderTestOverlap(input,candidate)==1) {
            notifyCollision(input,candidate);
            return candidate;
        }
    }
    return 0;
}

collisionCollider * colliderFindOverlapById(u16 id, collisionCollider *input)
{
    collisionCollider *candidate;
    for (candidate=lbl_80347524;candidate!=0;candidate=candidate->next) {
        if (candidate!=input && candidate->flags>=0 && id==candidate->id && colliderTestOverlap(input,candidate)==1) {
            return candidate;
        }
    }
    return 0;
}

/* NON_MATCHING: colliderFindOverlapByMask - pass 1: typed filtered traversal changes register allocation. */
collisionCollider * colliderFindOverlapByMask(u16 mask, collisionCollider *input)
{
    collisionCollider *candidate;
    for (candidate=lbl_80347524;candidate!=0;candidate=candidate->next) {
        if (candidate!=input && candidate->flags>=0 && (candidate->mask & mask)==mask && colliderTestOverlap(input,candidate)==1) {
            return candidate;
        }
    }
    return 0;
}

/* NON_MATCHING: collisionDecodeSurfaceFlags - pass 1: unsigned decimal division replaces signed reciprocal multiplies; u16 input proves all quotients bounded and divisors nonzero. */
#pragma push
#pragma dont_inline on
u32 collisionDecodeSurfaceFlags(u16 value)
{
    u32 result=lbl_802F8A20[value%10];
    u32 quotient=value/10;
    if (quotient==0) return result;
    result |= lbl_802F8A20[10+quotient%10];
    quotient=value/100;
    if (quotient==0) return result;
    result |= lbl_802F8A20[22+quotient%10];
    quotient=value/1000;
    if (quotient==0) return result;
    return result+lbl_802F8A20[30+quotient%10];
}
#pragma pop

extern void njPushMatrixEx(void),fn_80286EE8(void),fn_8028B498(void),njPopMatrixEx(void);
extern void njInvertMatrix(collisionMatrix4 *);
extern void collisionNodeTreeSaveModelMatrices(void *);
extern s32 collisionNodeTreeRemapPointFromSavedTransform(collisionVector3 *,collisionVector3 *,void *,collisionObjectRequest *);
extern s32 motionSampleTranslationRotationAtFrame(void *,collisionVector3 *,collisionAngles3 *,f32);
extern void debugPrintf(const char *,...);
extern const char lbl_802D95C0[],lbl_802D95D4[];

static inline void objectMatrix(collisionMatrix4 *matrix,collisionObject *object)
{
    njUnitMatrix(matrix);
    njTranslate(matrix,object->position->x,object->position->y,object->position->z);
    njRotateZXY(matrix,object->angles->x,object->angles->y,object->angles->z);
    njScale(matrix,object->scale->x,object->scale->y,object->scale->z);
    njTranslate(matrix,object->offset->x,object->offset->y,object->offset->z);
    njRotateZXY(matrix,object->offsetAngles->x,object->offsetAngles->y,object->offsetAngles->z);
}
static inline void pushObjectMatrix(collisionObject *object)
{
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); objectMatrix(0,object);
}
static inline void swapVertex(collisionVector3 *a,collisionVector3 *b)
{
    collisionVector3 temporary=*b;
    *b=*a; *a=temporary;
}

#pragma push
#pragma dont_inline on
void boxSortVertices(collisionBox *box)
{
    s32 i,j;
    collisionVector3 yTemporary,z67Temporary,z45Temporary,z23Temporary,z01Temporary;
    collisionVector3 lowerXTemporary,upperXTemporary;
    collisionVector3 *v=box->vertices;
    for (i=0;i<7;i++) for (j=i+1;j<8;j++) if (v[i].y<v[j].y) {
        yTemporary=v[j]; v[j]=v[i]; v[i]=yTemporary;
    }
    for (i=0;i<3;i++) for (j=i+1;j<4;j++) if (v[i].x>v[j].x) {
        upperXTemporary=v[j]; v[j]=v[i]; v[i]=upperXTemporary;
    }
    for (i=4;i<7;i++) for (j=i+1;j<8;j++) if (v[i].x>v[j].x) {
        lowerXTemporary=v[j]; v[j]=v[i]; v[i]=lowerXTemporary;
    }
    if (v[0].z<v[1].z) {
        z01Temporary=v[1]; v[1]=v[0]; v[0]=z01Temporary;
    }
    if (v[2].z>v[3].z) {
        z23Temporary=v[3]; v[3]=v[2]; v[2]=z23Temporary;
    }
    if (v[4].z<v[5].z) {
        z45Temporary=v[5]; v[5]=v[4]; v[4]=z45Temporary;
    }
    if (v[6].z>v[7].z) {
        z67Temporary=v[7]; v[7]=v[6]; v[6]=z67Temporary;
    }
}
#pragma pop

/* NON_MATCHING: collisionObjectSampleAnimationOffset - pass 1: typed transform comparisons change load scheduling. */
void collisionObjectSampleAnimationOffset(collisionObject *object)
{
    if (object->animation!=0) {
        motionSampleTranslationRotationAtFrame(object->animation,object->offset,object->offsetAngles,object->time);
        if (object->offset->x!=object->previousOffset[0] || object->offset->y!=object->previousOffset[1] || object->offset->z!=object->previousOffset[2]) object->flags|=2;
        else if (object->offsetAngles->x!=object->previousOffsetAngles[0] || object->offsetAngles->y!=object->previousOffsetAngles[1] || object->offsetAngles->z!=object->previousOffsetAngles[2]) object->flags|=2;
    }
}

/* NON_MATCHING: collisionObjectSaveBaseTransform - pass 1: typed snapshots change copy scheduling. */
#pragma push
#pragma dont_inline on
void collisionObjectSaveBaseTransform(collisionObject *object)
{
    object->previousPosition[0]=object->position->x;
    object->previousPosition[1]=object->position->y;
    object->previousPosition[2]=object->position->z;
    object->previousScale[0]=object->scale->x;
    object->previousScale[1]=object->scale->y;
    object->previousScale[2]=object->scale->z;
    object->previousRotation[0]=object->angles->x;
    object->previousRotation[1]=object->angles->y;
    object->previousRotation[2]=object->angles->z;
}
#pragma pop

/* NON_MATCHING: collisionObjectSaveTransformValues - pass 1: typed snapshots change copy scheduling. */
#pragma push
#pragma dont_inline on
void collisionObjectSaveTransformValues(collisionObject *object)
{
    object->previousPosition[0]=object->position->x;
    object->previousPosition[1]=object->position->y;
    object->previousPosition[2]=object->position->z;
    object->previousScale[0]=object->scale->x;
    object->previousScale[1]=object->scale->y;
    object->previousScale[2]=object->scale->z;
    object->previousOffset[0]=object->offset->x;
    object->previousOffset[1]=object->offset->y;
    object->previousOffset[2]=object->offset->z;
    object->previousRotation[0]=object->angles->x;
    object->previousRotation[1]=object->angles->y;
    object->previousRotation[2]=object->angles->z;
    object->previousOffsetAngles[0]=object->offsetAngles->x;
    object->previousOffsetAngles[1]=object->offsetAngles->y;
    object->previousOffsetAngles[2]=object->offsetAngles->z;
}
#pragma pop

void collisionObjectSaveTransform(collisionObject *object)
{
    collisionGeometryKey *key=object->key;
    if (key!=0 && key->kind==2) {
        pushObjectMatrix(object); collisionNodeTreeSaveModelMatrices(key->geometry); njPopMatrixEx();
    }
    collisionObjectSaveTransformValues(object);
}

/* NON_MATCHING: collisionObjectCommitTransformChanges - pass 1: shared matrix setup and typed snapshots change scheduling; flags are reread after calls. */
void collisionObjectCommitTransformChanges(collisionObject *object)
{
    if (object->flags!=0) {
        collisionGeometryKey *key=object->key;
        if (key!=0 && (object->flags&4)!=0 && key->kind==2) {
            pushObjectMatrix(object); collisionNodeTreeSaveModelMatrices(key->geometry); njPopMatrixEx();
        }
        if (object->flags&1) collisionObjectSaveBaseTransform(object);
        if (object->flags&2) {
            object->previousOffset[0]=object->offset->x;
            object->previousOffset[1]=object->offset->y;
            object->previousOffset[2]=object->offset->z;
            object->previousOffsetAngles[0]=object->offsetAngles->x;
            object->previousOffsetAngles[1]=object->offsetAngles->y;
            object->previousOffsetAngles[2]=object->offsetAngles->z;
        }
        object->flags=0;
    }
}

/* NON_MATCHING: collisionObjectRemapPointFromSavedTransform - pass 1: typed saved/current transform setup changes stack allocation. */
void collisionObjectRemapPointFromSavedTransform(collisionVector3 *output,collisionVector3 *input,collisionObject *object)
{
    collisionMatrix4 matrix;
    collisionVector3 temporary;
    njUnitMatrix(&matrix);
    njTranslate(&matrix,object->previousPosition[0],object->previousPosition[1],object->previousPosition[2]);
    njRotateZXY(&matrix,object->previousRotation[0],object->previousRotation[1],object->previousRotation[2]);
    njScale(&matrix,object->previousScale[0],object->previousScale[1],object->previousScale[2]);
    njTranslate(&matrix,object->previousOffset[0],object->previousOffset[1],object->previousOffset[2]);
    njRotateZXY(&matrix,object->previousOffsetAngles[0],object->previousOffsetAngles[1],object->previousOffsetAngles[2]);
    njInvertMatrix(&matrix);
    njCalcPoint(&matrix,input,&temporary);
    objectMatrix(&matrix,object);
    njCalcPoint(&matrix,&temporary,output);
}

/* NON_MATCHING: collisionObjectCarryContactPoint - pass 1: typed transform helpers replace inlined setup; selector-only callee input is preserved. */
s32 collisionObjectCarryContactPoint(collisionVector3 *output,collisionVector3 *input,collisionObject *object,collisionObjectRequest *request)
{
    collisionGeometryKey *key;
    if (output!=input) { output->x=input->x; output->y=input->y; output->z=input->z; }
    if (object->flags==0 || object->key==0) return 0;
    key=object->key;
    if ((object->flags&4)!=0 && key->kind==2) {
        collisionObjectRequest selector;
        /* [V] 801D24D0 and its recursion read only selector.keyIndex at +32. */
        selector.polygon=request->polygon;
        pushObjectMatrix(object);
        collisionNodeTreeRemapPointFromSavedTransform(output,input,key->geometry,&selector);
        njPopMatrixEx();
        return 1;
    }
    if (object->flags&3) { collisionObjectRemapPointFromSavedTransform(output,input,object); return 1; }
    return 0;
}

/* NON_MATCHING: collisionCarryContactPoint - pass 1: typed object lookup changes return scheduling. */
s32 collisionCarryContactPoint(collisionVector3 *output,collisionVector3 *input,collisionObjectRequest *request)
{
    collisionObject *object=collisionResolveContactObject(request);
    if (object!=0) return collisionObjectCarryContactPoint(output,input,object,request);
    return 0;
}

/* NON_MATCHING: collisionSetObjectNeighbors - pass 1: typed neighbor lookup replaces repeated searches; diagnostic text stays external. */
collisionObject * collisionSetObjectNeighbors(u16 slotId,collisionNeighborList *list)
{
    s16 index=collisionFindObjectSlotIndex(lbl_8034752C,lbl_8034752A,slotId);
    collisionObjectSlot *slot;
    collisionObject *object;
    s16 objectIndex,neighbor;
    s32 i;
    if (index<0) return 0;
    slot=&lbl_8034752C[index]; objectIndex=findObject(slot,list->id);
    if (objectIndex<0) { debugPrintf(lbl_802D95C0); return 0; }
    object=&slot->objects[objectIndex];
    for (i=0;i<list->count;i++) {
        neighbor=findObject(slot,list->neighbors[i]);
        object->neighbors[i]=neighbor;
        if (neighbor<0) debugPrintf(lbl_802D95D4,list->id,list->neighbors[i]);
    }
    object->neighborCount=list->count;
    return object;
}

extern f32 njUnitVector(collisionVector3 *);
extern f32 fn_8028FEA4(collisionVector3 *,collisionLine *,collisionVector3 *);
extern void fn_8028F9B0(collisionLine *,collisionLine *,collisionVector3 *,collisionVector3 *);
extern void fn_80290668(collisionVector3 *,collisionVector3 *,collisionVector3 *,collisionVector3 *);
extern f32 fn_802900C0(collisionVector3 *,collisionPlane *,collisionVector3 *);
extern s32 collisionQuadContainsPointYZ(s16 *,collisionBox *,f32,f32);
extern s32 collisionQuadContainsPointXY(s16 *,collisionBox *,f32,f32);
extern s16 lbl_802F89E0[16],lbl_802F8A00[16];
static inline collisionLine reverseLine(collisionCapsule *capsule)
{
    collisionLine line;
    line.origin=capsule->end;
    line.direction.x=capsule->start.x-capsule->end.x;
    line.direction.y=capsule->start.y-capsule->end.y;
    line.direction.z=capsule->start.z-capsule->end.z;
    return line;
}
static inline s32 onSegment(collisionVector3 *point,collisionCapsule *capsule)
{
    f32 x=(capsule->start.x-point->x)*(capsule->end.x-point->x);
    f32 y=(capsule->start.y-point->y)*(capsule->end.y-point->y);
    f32 z=(capsule->start.z-point->z)*(capsule->end.z-point->z);
    return 0.0f>=x && 0.0f>=y && 0.0f>=z;
}
/* Keep the multiplies rounded before the following adds/subtracts. */
#pragma push
#pragma fp_contract off
static inline void separation(collisionVector3 *out,collisionVector3 *anchor,collisionVector3 *moving,collisionVector3 *normal,f32 radius)
{
    if (normal->x==0.0f && normal->y==0.0f && normal->z==0.0f) { out->z=out->y=out->x=0.0f; return; }
    njUnitVector(normal);
    normal->x=normal->x*radius; normal->y=normal->y*radius; normal->z=normal->z*radius;
    out->x=(anchor->x+normal->x)-moving->x;
    out->y=(anchor->y+normal->y)-moving->y;
    out->z=(anchor->z+normal->z)-moving->z;
}
#pragma pop

/* NON_MATCHING: sphereSphereGetSeparation - pass 1: typed vector helper retains separate multiply/add rounding; stack layout and literals differ. */
void sphereSphereGetSeparation(collisionVector3 *output,collisionSphere *first,collisionSphere *second)
{
    collisionVector3 normal;
    f32 radius;
    normal.x=first->center.x-second->center.x;
    normal.y=first->center.y-second->center.y;
    normal.z=first->center.z-second->center.z;
    radius=0.1f+(first->radius+second->radius);
    separation(output,&second->center,&first->center,&normal,radius);
}

/* NON_MATCHING: collisionSphereCapsuleSeparation - pass 1: typed vectors and ordered segment tests replace expanded branches; squared-distance FMA nesting is retained. */
void collisionSphereCapsuleSeparation(collisionVector3 *output,collisionSphere *sphere,collisionCapsule *capsule)
{
    collisionLine line=reverseLine(capsule);
    collisionVector3 closest,normal,first,second;
    f32 left,right,radius;
    fn_8028FEA4(&sphere->center,&line,&closest);
    first.x=capsule->start.x-closest.x; first.y=capsule->start.y-closest.y; first.z=capsule->start.z-closest.z;
    second.x=capsule->end.x-closest.x; second.y=capsule->end.y-closest.y; second.z=capsule->end.z-closest.z;
    if (!(0.0f>=first.y*second.y && 0.0f>=first.x*second.x && 0.0f>=first.z*second.z)) {
        volatile f32 firstX=first.x*first.x;
        volatile f32 firstZ=first.z*first.z;
        volatile f32 secondY=second.y*second.y;
        f32 firstXY=first.y*first.y+firstX;
        f32 secondXY=second.x*second.x+secondY;
        left=firstZ+firstXY;
        right=second.z*second.z+secondXY;
        closest=left>right ? capsule->end : capsule->start;
    }
    normal.x=sphere->center.x-closest.x; normal.y=sphere->center.y-closest.y; normal.z=sphere->center.z-closest.z;
    radius=0.01f+(sphere->radius+capsule->radius);
    separation(output,&closest,&sphere->center,&normal,radius);
}

/* NON_MATCHING: collisionCapsuleVsCapsuleSeparation - pass 1: typed endpoint cases replace expanded vectors; all cror comparisons remain ordered and fallback keeps original call order. */
void collisionCapsuleVsCapsuleSeparation(collisionVector3 *output,collisionCapsule *first,collisionCapsule *second)
{
    collisionLine a=reverseLine(first),b=reverseLine(second);
    collisionVector3 closest[4],moving,anchor,normal,temporary;
    f32 d0,d1,total=first->radius+second->radius;
    s32 valid0,valid1,index;
    d0=fn_8028FEA4(&first->start,&b,&closest[0]);
    d1=fn_8028FEA4(&first->end,&b,&closest[1]);
    valid0=d0<=total && onSegment(&closest[0],second);
    valid1=d1<=total && onSegment(&closest[1],second);
    if (valid0 || valid1) {
        index=valid0 ? ((valid1 && d0>d1)?1:0) : 1;
        moving=index==0?first->start:first->end; anchor=closest[index];
        normal.x=moving.x-anchor.x; normal.y=moving.y-anchor.y; normal.z=moving.z-anchor.z;
        separation(output,&anchor,&moving,&normal,total+0.01f);
        return;
    }
    d0=fn_8028FEA4(&second->start,&a,&closest[2]);
    d1=fn_8028FEA4(&second->end,&a,&closest[3]);
    valid0=d0<=total && onSegment(&closest[2],first);
    valid1=d1<=total && onSegment(&closest[3],first);
    if (valid0 || valid1) {
        index=valid0 ? ((valid1 && d0>d1)?3:2) : 3;
        anchor=index==2?second->start:second->end; moving=closest[index];
        normal.x=moving.x-anchor.x; normal.y=moving.y-anchor.y; normal.z=moving.z-anchor.z;
        separation(output,&anchor,&moving,&normal,total+0.01f);
        return;
    }
    fn_8028F9B0(&a,&b,&closest[0],&closest[1]);
    fn_8028FEA4(&closest[0],&b,&temporary);
    normal.x=closest[0].x-temporary.x; normal.y=closest[0].y-temporary.y; normal.z=closest[0].z-temporary.z;
    separation(output,&temporary,&closest[0],&normal,total+0.01f);
}

static void boxSeparation(collisionVector3 *output,collisionVector3 *center,f32 radius,collisionBox *input,s16 *bounds)
{
    collisionBox box=*input;
    collisionPlane planes[4];
    collisionVector3 closest[4],normal,saved;
    collisionLine line;
    f32 distances[4];
    s32 i,best=0;
    boxSortVertices(&box);
    fn_80290668(&box.vertices[0],&box.vertices[1],&box.vertices[5],&planes[0].normal);
    planes[0].point=planes[1].point=box.vertices[1];
    distances[0]=fn_802900C0(center,&planes[0],&closest[0]);
    if (collisionQuadContainsPointYZ(bounds,&box,closest[0].y,closest[0].z)==0) distances[0]=65536.0f;
    fn_80290668(&box.vertices[1],&box.vertices[2],&box.vertices[6],&planes[1].normal);
    distances[1]=fn_802900C0(center,&planes[1],&closest[1]);
    if (collisionQuadContainsPointXY(bounds+4,&box,closest[1].x,closest[1].y)==0) distances[1]=65536.0f;
    if (distances[0]>distances[1]) best=1;
    fn_80290668(&box.vertices[2],&box.vertices[3],&box.vertices[7],&planes[2].normal);
    planes[2].point=planes[3].point=box.vertices[3];
    distances[2]=fn_802900C0(center,&planes[2],&closest[2]);
    if (collisionQuadContainsPointYZ(bounds+8,&box,closest[2].y,closest[2].z)==0) distances[2]=65536.0f;
    if (distances[best]>distances[2]) best=2;
    fn_80290668(&box.vertices[7],&box.vertices[3],&box.vertices[0],&planes[3].normal);
    distances[3]=fn_802900C0(center,&planes[3],&closest[3]);
    if (collisionQuadContainsPointXY(bounds+12,&box,closest[3].x,closest[3].y)==0) distances[3]=65536.0f;
    if (distances[best]>distances[3]) best=3;
    if (distances[best]!=65536.0f) {
        if (distances[best]<radius) {
            njUnitVector(&planes[best].normal);
            saved.x=center->x-closest[best].x; saved.y=center->y-closest[best].y; saved.z=center->z-closest[best].z;
            output->x=radius*planes[best].normal.x-saved.x;
            output->y=radius*planes[best].normal.y-saved.y;
            output->z=radius*planes[best].normal.z-saved.z;
        } else output->z=output->y=output->x=0.0f;
        return;
    }
    best=0;
    for (i=0;i<4;i++) {
        line.origin=box.vertices[i+4];
        line.direction.x=box.vertices[i].x-line.origin.x;
        line.direction.y=box.vertices[i].y-line.origin.y;
        line.direction.z=box.vertices[i].z-line.origin.z;
        distances[i]=fn_8028FEA4(center,&line,&closest[i]);
        if (distances[i]<distances[best]) best=i;
    }
    saved.x=center->x-closest[best].x; saved.y=center->y-closest[best].y; saved.z=center->z-closest[best].z;
    normal=saved;
    if (normal.x==0.0f && normal.y==0.0f && normal.z==0.0f) { output->z=output->y=output->x=0.0f; return; }
    if (distances[best]<radius) {
        njUnitVector(&normal);
        output->x=normal.x*radius-saved.x;
        output->y=normal.y*radius-saved.y;
        output->z=normal.z*radius-saved.z;
    } else output->z=output->y=output->x=0.0f;
}

/* NON_MATCHING: capsuleBoxSeparation - pass 1: common typed box solver replaces expanded planes and edge fallback; capsule uses its second endpoint exactly as original. */
void capsuleBoxSeparation(collisionVector3 *output,collisionCapsule *capsule,collisionBox *box)
{
    boxSeparation(output,&capsule->end,capsule->radius,box,lbl_802F8A00);
}

/* NON_MATCHING: sphereBoxSeparation - pass 1: common typed box solver replaces expanded planes and edge fallback; initialized bound tables remain external. */
void sphereBoxSeparation(collisionVector3 *output,collisionSphere *sphere,collisionBox *box)
{
    boxSeparation(output,&sphere->center,sphere->radius,box,lbl_802F89E0);
}

/* NON_MATCHING: boxShapeSeparation - pass 1: typed shape dispatch retains unknown-kind no-write behavior; literal relocation and allocation differ. */
void boxShapeSeparation(collisionVector3 *output,collisionBox *box,collisionShape *shape)
{
    switch (shape->kind) {
    case 1: sphereBoxSeparation(output,&shape->sphere.transformed,box); break;
    case 2: capsuleBoxSeparation(output,&shape->capsule.transformed,box); break;
    default: return;
    }
    output->x*= -1.0f; output->y*= -1.0f; output->z*= -1.0f;
}

/* NON_MATCHING: shapeComputeSeparation - pass 1: typed shape dispatch changes allocation; unknown kinds retain output and reversed pairs retain sign scaling. */
void shapeComputeSeparation(collisionVector3 *output,collisionShape *first,collisionShape *second)
{
    switch (first->kind) {
    case 0: boxShapeSeparation(output,&first->box.transformed,second); break;
    case 1:
        switch (second->kind) {
        case 0: sphereBoxSeparation(output,&first->sphere.transformed,&second->box.transformed); break;
        case 1: sphereSphereGetSeparation(output,&first->sphere.transformed,&second->sphere.transformed); break;
        case 2: collisionSphereCapsuleSeparation(output,&first->sphere.transformed,&second->capsule.transformed); break;
        }
        break;
    case 2:
        switch (second->kind) {
        case 0: capsuleBoxSeparation(output,&first->capsule.transformed,&second->box.transformed); break;
        case 1:
            collisionSphereCapsuleSeparation(output,&second->sphere.transformed,&first->capsule.transformed);
            output->x*= -1.0f; output->y*= -1.0f; output->z*= -1.0f;
            break;
        case 2: collisionCapsuleVsCapsuleSeparation(output,&first->capsule.transformed,&second->capsule.transformed); break;
        }
        break;
    }
}

extern s32 segmentIntersectNodeTree(collisionVector3 *,collisionSegment *,void *,collisionContact *);
extern s32 collisionNodeTreeFindFrontSideTriangleAtPointXZ(collisionVector3 *,void *,collisionContact *);
extern s32 collisionNodeTreeFindTriangleAtPointXZ(collisionVector3 *,void *,collisionContact *);
extern s32 collisionGroundFindNearestHeightTriangle(collisionVector3 *,void *,collisionContact *);
extern s32 collisionGroundFindFrontSideTriangleAtPointXZ(collisionVector3 *,void *,collisionContact *);
extern s32 collisionGroundFindTriangleAtPointXZ(collisionVector3 *,void *,collisionContact *);
extern s32 triangleSolvePlaneHeightAtXZ(collisionContact *,f32 *,f32,f32);

/* NON_MATCHING: collisionSlotQueryFloorCeiling - pass 1: typed sample loop replaces pointer induction; distance locals are read only after valid flags establish initialization. */
void collisionSlotQueryFloorCeiling(collisionObjectSlot *slot,collisionFloorCeilingSample *samples,s32 count)
{
    collisionContact contact;
    f32 height,ceilingDistance,floorDistance,distance;
    s32 i; s16 ceilingValid,floorValid;
    u16 slotId=slot->id;
    contact.options=0;
    do {
        ceilingValid=samples->ceilingValid;
        if (ceilingValid!=0) ceilingDistance=samples->ceiling-samples->position.y;
        floorValid=samples->floorValid;
        if (floorValid!=0) floorDistance=samples->position.y-samples->floor;
        for (i=0;i<slot->objectCount;i++) {
            collisionObject *object=&slot->objects[i];
            if (objectFindContactAtPoint(object,&samples->position,&contact)!=0 && triangleSolvePlaneHeightAtXZ(&contact,&height,samples->position.x,samples->position.z)!=0) {
                distance=samples->position.y-height;
                if (-0.0f<=distance) {
                    if (floorValid==0 || floorDistance>distance) {
                        samples->floor=height; floorDistance=distance;
                        if (floorValid==0) { floorValid=1; samples->floorValid=1; }
                        samples->floorFlags=contact.flags; samples->floorObject=object->id; samples->floorSlot=slotId;
                    }
                } else {
                    distance= -distance;
                    if (ceilingValid==0 || ceilingDistance>distance) {
                        samples->ceiling=height; ceilingDistance=distance;
                        if (ceilingValid==0) { ceilingValid=1; samples->ceilingValid=1; }
                        samples->ceilingFlags=contact.flags; samples->ceilingObject=object->id; samples->ceilingSlot=slotId;
                    }
                }
            }
        }
        samples++; count=(s32)((u32)count-1U);
    } while (count>0);
}

/* NON_MATCHING: collisionSlotProbeFloorHeights - pass 1: typed probe loop retains ordered height tests; best-distance local is never read before valid initialization. */
#pragma push
#pragma dont_inline on
void collisionSlotProbeFloorHeights(collisionObjectSlot *slot,collisionFloorProbe *samples,s32 count)
{
    collisionContact contact;
    f32 height,distance,best;
    s32 i; s16 valid;
    u16 slotId=slot->id;
    contact.options=1;
    do {
        valid=samples->valid;
        if (valid!=0) best=samples->position.y-samples->height;
        for (i=0;i<slot->objectCount;i++) {
            collisionObject *object=&slot->objects[i];
            if (objectFindContactAtPoint(object,&samples->position,&contact)!=0 && triangleSolvePlaneHeightAtXZ(&contact,&height,samples->position.x,samples->position.z)!=0 && samples->position.y>height) {
                distance=samples->position.y-height;
                if (valid==0 || best>distance) {
                    samples->height=height; best=distance;
                    if (valid==0) { valid=1; samples->valid=1; }
                    samples->flags=contact.flags; samples->objectId=object->id; samples->slotId=slotId;
                }
            }
        }
        samples++; count=(s32)((u32)count-1U);
    } while (count>0);
}
#pragma pop

/* NON_MATCHING: collisionQueryFloorCeilingSamples - pass 1: typed registry traversal retains the original do-while scan and unchanged named-slot remaining count; no invented bounds/default. */
s32 collisionQueryFloorCeilingSamples(u16 id,collisionFloorCeilingSample *samples,s32 count)
{
    collisionObjectSlot *slot=lbl_8034752C;
    s32 i,result=0;
    s32 remaining;
    if (count<=0) return 0;
    for (i=0;i<count;i++) { samples[i].floorValid=0; samples[i].ceilingValid=0; }
    remaining=lbl_80347528;
    if (id==0xFFFF) {
        do {
            if (slot->objects!=0) { collisionSlotQueryFloorCeiling(slot,samples,count); result=1; remaining--; }
            slot++;
        } while (remaining>0);
    } else {
        do {
            if (slot->objects!=0 && slot->id==id) { collisionSlotQueryFloorCeiling(slot,samples,count); return 1; }
            slot++;
        } while (remaining>0);
    }
    return result;
}

/* NON_MATCHING: collisionProbeSurfaceHeights - pass 1: typed registry traversal retains the original do-while scan and unchanged named-slot remaining count; no invented bounds/default. */
s32 collisionProbeSurfaceHeights(u16 id,collisionFloorProbe *samples,s32 count)
{
    collisionObjectSlot *slot=lbl_8034752C;
    s32 i,result=0;
    s32 remaining;
    if (count<=0) return 0;
    for (i=0;i<count;i++) { samples[i].valid=0; }
    remaining=lbl_80347528;
    if (id==0xFFFF) {
        do {
            if (slot->objects!=0) { collisionSlotProbeFloorHeights(slot,samples,count); result=1; remaining--; }
            slot++;
        } while (remaining>0);
    } else {
        do {
            if (slot->objects!=0 && slot->id==id) { collisionSlotProbeFloorHeights(slot,samples,count); return 1; }
            slot++;
        } while (remaining>0);
    }
    return result;
}

/* NON_MATCHING: collisionSlotFindNearestSegmentHit - pass 1: typed nearest-hit loop retains last-result return and original nested FMA distance; best is guarded by hits. */
#pragma push
#pragma dont_inline on
s32 collisionSlotFindNearestSegmentHit(collisionVector3 *output,collisionContact *contact,collisionSegment *segment,collisionObjectSlot *slot)
{
    collisionVector3 candidate;
    s32 i,result=0,hits=0;
    f32 best,distance,x,y,z;
    for (i=0;i<slot->objectCount;i++) {
        collisionObject *object=&slot->objects[i];
        result=collisionTestSegmentAgainstObject(&candidate,contact,segment,object);
        if (result==1) {
            y=segment->start.y-candidate.y; x=segment->start.x-candidate.x; z=segment->start.z-candidate.z;
            distance=z*z+(x*x+y*y);
            if (hits==0 || best>distance) {
                contact->objectIndex=(s16)i; best=distance; contact->objectId=object->id;
                output->x=candidate.x; output->y=candidate.y; output->z=candidate.z;
            }
            hits++;
        }
    }
    /* [V] Returns the last object's hit, even if an earlier object won. */
    return result;
}

#pragma pop

/* NON_MATCHING: collisionSlotCastSegmentFromContact - pass 1: typed cached-object traversal removes false saved-register live-in; object pointer dominates all neighbor accesses. */
s32 collisionSlotCastSegmentFromContact(collisionVector3 *output,collisionContact *contact,collisionSegment *segment,collisionObjectSlot *slot)
{
    collisionObject *object;
    s32 result,i; s16 neighbor;
    if (contact->objectId==0xFFFF) return collisionSlotFindNearestSegmentHit(output,contact,segment,slot);
    if (contact->objectIndex<0) contact->objectIndex=findObject(slot,contact->objectId);
    if (contact->objectIndex<0) return 0;
    object=&slot->objects[contact->objectIndex];
    result=collisionTestSegmentAgainstObject(output,contact,segment,object);
    if (result==0 && contact->objectIndex>=0 && !(contact->options&2)) {
        for (i=0;i<object->neighborCount;i++) {
            neighbor=object->neighbors[i];
            result=collisionTestSegmentAgainstObject(output,contact,segment,&slot->objects[neighbor]);
            if (result!=0) {
                contact->objectId=slot->objects[neighbor].id; contact->objectIndex=neighbor; break;
            }
        }
    }
    return result;
}

/* NON_MATCHING: collisionTestSegmentAgainstObject - pass 1: typed geometry ABI uses the actual integer hit result; matrix setup is shared. */
s32 collisionTestSegmentAgainstObject(collisionVector3 *output,collisionContact *contact,collisionSegment *segment,collisionObject *object)
{
    collisionGeometryKey *key=object->key;
    s32 result;
    if (key==0 || key->kind!=2) return 0;
    pushObjectMatrix(object);
    result=segmentIntersectNodeTree(output,segment,key->geometry,contact);
    njPopMatrixEx();
    if (result!=0) contact->flags=(u16)collisionDecodeSurfaceFlags(contact->flags);
    return result;
}

s32 collisionSlotSnapPointToSurface(collisionObjectSlot *slot,collisionVector3 *point,collisionContact *contact);

s32 collisionSnapPointToSurface(collisionVector3 *point,collisionContact *contact);

extern u32 strlen(const char *);
extern s32 fn_80298FE4(s32);
extern UnkTaskCallback const lbl_802F89A8[];

/* NON_MATCHING: textureSelectClampedIndex - pass 1: typed texture view preserves low-halfword index and zero-count minus-one behavior; forwards actual callee return. */
s32 textureSelectClampedIndex(hudTextureList *texture,u16 index)
{
    s32 selected=(s16)index;
    if (texture->count<=index) selected=(s16)(texture->count-1U);
    return fn_80298FE4(selected);
}

/* NON_MATCHING: texFindIndexByNamePrefix - pass 1: typed descriptor stride replaces byte induction; signed-halfword length and prefix-only matching are retained. */
#pragma push
#pragma dont_inline on
s32 texFindIndexByNamePrefix(hudTextureList *texture,const char *name)
{
    s16 length;
    u32 i;
    s32 j;
    if (texture==0 || texture->entries==0 || texture->count==0) return -1;
    length=(s16)strlen(name);
    for (i=0;i<texture->count;i++) {
        const char *candidate=texture->entries[i].name;
        for (j=0;j<length;j++) if ((s8)candidate[j]!=(s8)name[j]) break;
        if (j==length) return (s32)i;
    }
    return -1;
}
#pragma pop

#pragma push
#pragma dont_inline on
hudDrawContext * hudSetDrawContextTint(hudDrawContext *state,s16 tint,f32 alpha)
{
    state->alpha=alpha;
    switch (tint) {
    case 1: state->red=hudRedTintRed; state->green=hudTintLowChannel; state->blue=hudTintLowChannel; break;
    case 2: state->red=hudTintLowChannel; state->green=hudTintHighChannel; state->blue=hudTintLowChannel; break;
    case 3: state->red=hudBlueTintRed; state->green=hudBlueTintGreen; state->blue=hudTintHighChannel; break;
    default: state->red=hudTintFullChannel; state->green=hudTintFullChannel; state->blue=hudTintFullChannel; break;
    }
    return state;
}
#pragma pop

/* NON_MATCHING: spriteSetRegionAndPivot - pass 1: normal C switch replaces the external jump table; all signed-halfword divisions are by two and cannot overflow. */
hudSpriteState * spriteSetRegionAndPivot(hudSpriteState *state,hudSpriteDimensions *size,hudTextureRectangle *rectangle,s16 mode)
{
    state->parameters.width=size->width;
    state->parameters.height=size->height;
    switch (mode) {
    case 1: state->parameters.pivotX=0; state->parameters.pivotY=0; break;
    case 2: state->parameters.pivotX=size->width; state->parameters.pivotY=0; break;
    case 3: state->parameters.pivotX=0; state->parameters.pivotY=size->height; break;
    case 4: state->parameters.pivotX=size->width; state->parameters.pivotY=size->height; break;
    case 5: state->parameters.pivotX=size->width/2; state->parameters.pivotY=0; break;
    case 6: state->parameters.pivotX=size->width/2; state->parameters.pivotY=size->height; break;
    case 7: state->parameters.pivotX=0; state->parameters.pivotY=size->height/2; break;
    case 8: state->parameters.pivotX=size->width; state->parameters.pivotY=size->height/2; break;
    default: state->parameters.pivotX=size->width/2; state->parameters.pivotY=size->height/2; break;
    }
    state->parameters.rectangle[0]=rectangle->bounds[0];
    state->parameters.rectangle[1]=rectangle->bounds[1];
    state->parameters.rectangle[2]=rectangle->bounds[2];
    state->parameters.rectangle[3]=rectangle->bounds[3];
    state->parameters.index=(s16)state->index;
    state->parameters.zero=0;
    state->boundTexture=state->texture;
    state->boundParameters=&state->parameters;
    return state;
}

/* NON_MATCHING: hudGetSpriteTaskCallback - pass 1: typed callback table remains external; signed index has no added bounds check. */
#pragma push
#pragma dont_inline on
UnkTaskCallback hudGetSpriteTaskCallback(s16 index)
{
    return lbl_802F89A8[index];
}
#pragma pop

extern u32 collisionLookupObjectCode(const char *);
extern collisionCollider *colliderBuildFromModelTree(collisionModelNodeView *);
extern collisionModelView *mldGetModelChunk(void *);

/* NON_MATCHING: colliderCreateForObject - pass 1: typed scene/model layouts change scheduling; shared initialization, mask word and root-previous traversal are retained. */
collisionCollider * colliderCreateForObject(collisionSceneObjectView *scene,collisionActorView *actor)
{
    collisionModelView *model;
    collisionCollider *collider=0;
    collisionModelNodeView *node;
    u32 code;
    if (actor!=0) actor->collider=0;
    code=collisionLookupObjectCode(scene->name);
    if (code+0x10000U==0xFFFFU || (code>>16)==0) return 0;
    if (actor!=0) {
        model=actor->model;
        if (model!=0) {
            collider=colliderBuildFromModelTree(&model->root); actor->collider=collider;
            if (actor->collider!=0) {
                collider->position=&actor->position; collider->scale=&actor->scale; collider->angles=&actor->angles;
            }
        }
    } else if (scene->resource->tag!=0) {
        model=mldGetModelChunk(scene->resource->data);
        if (model!=0) {
            collider=colliderBuildFromModelTree(&model->root);
            if (collider!=0) { collider->position=&scene->position; collider->scale=&scene->scale; }
        }
    }
    if (collider!=0) {
        collider->owner=actor; collider->context=scene->context;
        collider->mask=(u16)(code>>16); collider->id=(u16)code;
        colliderUpdateWorldShapes(collider); colliderListInsert(collider);
        node=model->root.previous;
        while (node!=0) { node->flags=node->flags; node->flags|=8; node=node->next; }
    }
    return collider;
}

extern f32 priorityToDepth(f32);
extern void drawScreenQuadStrip(fscranimQuadBuffer *,s32,s32,f32);

/* NON_MATCHING: drawRectCornerColors - pass 1: typed complete quad descriptor and point/color arrays replace separately inferred stack locals; s16-to-f32 conversions are exact. */
#pragma push
#pragma dont_inline on
void drawRectCornerColors(s16 left,s16 top,s16 right,s16 bottom,const u32 *colors,f32 depth)
{
    fscranimQuadBuffer buffer;
    u32 localColors[4];
    fscranimPoint2D points[4];
    s32 i;
    buffer.positions=points; buffer.colors=localColors; buffer.uvs=0; buffer.vertexCount=4;
    points[0].x=(f32)left; points[0].y=(f32)top;
    points[1].x=(f32)right; points[1].y=(f32)top;
    points[2].x=(f32)right; points[2].y=(f32)bottom;
    points[3].x=(f32)left; points[3].y=(f32)bottom;
    for (i=0;i<4;i++) localColors[i]=colors[i];
    drawScreenQuadStrip(&buffer,4,0,priorityToDepth(depth));
}
#pragma pop

/* NON_MATCHING: hudDrawFilledRect - pass 1: typed complete quad descriptor and point/color arrays replace separately inferred stack locals; s16-to-f32 conversions are exact. */
#pragma push
#pragma dont_inline on
void hudDrawFilledRect(s16 left,s16 top,s16 right,s16 bottom,u32 color,f32 depth)
{
    fscranimQuadBuffer buffer;
    u32 localColors[4];
    fscranimPoint2D points[4];
    s32 i;
    buffer.positions=points; buffer.colors=localColors; buffer.uvs=0; buffer.vertexCount=4;
    points[0].x=(f32)left; points[0].y=(f32)top;
    points[1].x=(f32)right; points[1].y=(f32)top;
    points[2].x=(f32)right; points[2].y=(f32)bottom;
    points[3].x=(f32)left; points[3].y=(f32)bottom;
    for (i=0;i<4;i++) localColors[i]=color;
    drawScreenQuadStrip(&buffer,4,0,priorityToDepth(depth));
}
#pragma pop

/* NON_MATCHING: sourceIsReferencedEarlier - pass 1: typed source/reference traversal retains do-once behavior for negative nonzero reference counts and uses constant nonzero word subtraction. */
#pragma push
#pragma dont_inline on
s32 sourceIsReferencedEarlier(collisionSourceObject *source,void *needle,s32 objectCount,s32 itemCount)
{
    u32 i;
    s32 referenceCount,remaining=(s32)((u32)objectCount-1U);
    while (remaining>0) {
        collisionSourceReferences *references=source->references;
        if (references->count!=0) {
            i=0;
            referenceCount=references->count;
            do {
                if (references->items[i]==needle) return 1;
                i++;
                referenceCount=(s32)((u32)referenceCount-1U);
            } while (referenceCount>0);
        }
        source++; remaining--;
    }
    if ((u32)source->references->count!=0) {
        for (i=0;itemCount>0 && i<(u32)itemCount;i++) if (source->references->items[i]==needle) return 1;
    }
    return 0;
}
#pragma pop

/* NON_MATCHING: collisionCastSegment - pass 1: typed contact/segment copies replace words; cached-slot path deliberately does not add a null-slot check. */
s32 collisionCastSegment(collisionVector3 *output,collisionVector3 *start,collisionVector3 *end,collisionContact *contact)
{
    collisionContact temporary=*contact;
    collisionSegment segment;
    collisionObjectSlot *slot=lbl_8034752C;
    s32 index=0,result=0,remaining=lbl_80347528;
    segment.start=*start; segment.end=*end;
    if (temporary.slotId==0xFFFF) {
        do {
            if (slot->objects!=0) {
                temporary.objectIndex=-1;
                result=collisionSlotCastSegmentFromContact(output,&temporary,&segment,slot);
                if (result!=0) { temporary.slotId=slot->id; temporary.slotIndex=(s16)index; break; }
                remaining--;
            }
            index++; slot++;
        } while (remaining>0);
    } else if (temporary.slotIndex<0) {
        do {
            if (slot->objects!=0) {
                if (slot->id==temporary.slotId) {
                    temporary.slotIndex=(s16)index; temporary.objectIndex=-1;
                    result=collisionSlotCastSegmentFromContact(output,&temporary,&segment,slot); break;
                }
                remaining--;
            }
            index++; slot++;
        } while (remaining>0);
    } else result=collisionSlotCastSegmentFromContact(output,&temporary,&segment,&slot[temporary.slotIndex]);
    if (result!=0) *contact=temporary;
    return result;
}

/* NON_MATCHING: collisionSegmentHitNeighborObjects - pass 1: typed neighbor-only traversal retains the wildcard path integer value of output r3, confirmed from original instructions; normal hit paths retain exact integer results. */
s32 collisionSegmentHitNeighborObjects(collisionVector3 *output,collisionVector3 *start,collisionVector3 *end,collisionContact *contact)
{
    collisionContact temporary=*contact;
    collisionSegment segment;
    collisionObjectSlot *slot=lbl_8034752C;
    collisionObject *object;
    s32 index=0,remaining=lbl_80347528,i;
    s32 result=(s32)(u32)output;
    s16 neighbor;
    segment.start=*start; segment.end=*end;
    /* [V] Either wildcard skips the query with original r3=output intact. */
    if (temporary.slotId!=0xFFFF && temporary.objectId!=0xFFFF) {
        result=0;
        if (temporary.slotIndex<0) {
            do {
                if (slot->objects!=0) {
                    if (slot->id==temporary.slotId) {
                        temporary.slotIndex=(s16)index; temporary.objectIndex=-1; break;
                    }
                    remaining--;
                }
                index++; slot++;
            } while (remaining>0);
            if (temporary.slotIndex<0) return 0;
        } else slot+=temporary.slotIndex;
        if (temporary.objectIndex<0) temporary.objectIndex=findObject(slot,temporary.objectId);
        if (temporary.objectIndex>=0) {
            object=&slot->objects[temporary.objectIndex];
            for (i=0;i<object->neighborCount;i++) {
                neighbor=object->neighbors[i];
                result=collisionTestSegmentAgainstObject(output,&temporary,&segment,&slot->objects[neighbor]);
                if (result!=0) {
                    temporary.objectId=slot->objects[neighbor].id; temporary.objectIndex=neighbor; break;
                }
            }
        }
    }
    if (result!=0) *contact=temporary;
    return result;
}

/* [V] Numeric definitions follow split81 private 8034C458-8034C5A8.
 * Values were checked against original .sdata2 directives. The shared/interleaved
 * tail, all tables and zero state remain external. Literal placement is pending. */
#pragma section sconst_type ".sdata2" ".sbss2"
#define UNIT21_SDATA2 __declspec(section ".sdata2")
UNIT21_SDATA2 const f64 lbl_8034C458 = -2.02;
UNIT21_SDATA2 const f64 lbl_8034C460 = 0.01;
UNIT21_SDATA2 const f64 lbl_8034C468 = 0.21;
UNIT21_SDATA2 const f32 lbl_8034C470 = 8.0f;
UNIT21_SDATA2 const f32 lbl_8034C474 = 2.0f;
UNIT21_SDATA2 const f64 lbl_8034C478 = 4503599627370496.0;
UNIT21_SDATA2 const f32 lbl_8034C480 = 0.454902f;
UNIT21_SDATA2 const f32 lbl_8034C484 = 0.75294125f;
UNIT21_SDATA2 const f32 lbl_8034C488 = 0.53333336f;
UNIT21_SDATA2 const f32 lbl_8034C48C = 0.5019608f;
UNIT21_SDATA2 const f32 lbl_8034C490 = 13.0f;
UNIT21_SDATA2 const f32 lbl_8034C494 = 0.20392159f;
UNIT21_SDATA2 const f32 lbl_8034C498 = 0.2509804f;
UNIT21_SDATA2 const f32 lbl_8034C49C = 200.0f;
UNIT21_SDATA2 const f32 lbl_8034C4A0 = 2.02f;
UNIT21_SDATA2 const f32 lbl_8034C4A4 = 0.09019608f;
UNIT21_SDATA2 const f32 lbl_8034C4A8 = 0.15294118f;
UNIT21_SDATA2 const f32 lbl_8034C4AC = 0.654902f;
UNIT21_SDATA2 const f32 lbl_8034C4B0 = 80.0f;
UNIT21_SDATA2 const f32 lbl_8034C4B4 = 0.5f;
UNIT21_SDATA2 const f32 lbl_8034C4B8 = 1.0f;
UNIT21_SDATA2 const f32 lbl_8034C4BC = 188.0f;
UNIT21_SDATA2 const f32 lbl_8034C4C0 = 32.0f;
UNIT21_SDATA2 const f32 lbl_8034C4C4 = 50.0f;
UNIT21_SDATA2 const f32 lbl_8034C4C8 = 250.0f;
UNIT21_SDATA2 const f32 lbl_8034C4CC = 10.0f;
UNIT21_SDATA2 const f32 lbl_8034C4D0 = 220.0f;
UNIT21_SDATA2 const f32 lbl_8034C4D4 = 168.0f;
UNIT21_SDATA2 const f32 lbl_8034C4D8 = 2.01f;
UNIT21_SDATA2 const f32 lbl_8034C4DC = 0.4039216f;
UNIT21_SDATA2 const f32 lbl_8034C4E0 = 0.43529415f;
UNIT21_SDATA2 const f32 lbl_8034C4E4 = 0.56078434f;
UNIT21_SDATA2 const f32 lbl_8034C4E8 = 0.5294118f;
UNIT21_SDATA2 const f32 lbl_8034C4EC = 0.49803925f;
UNIT21_SDATA2 const f32 lbl_8034C4F0 = 0.24705884f;
UNIT21_SDATA2 const f32 lbl_8034C4F4 = 5.0f;
UNIT21_SDATA2 const f32 lbl_8034C4F8 = 0.18431373f;
UNIT21_SDATA2 const f32 lbl_8034C4FC = 1.99f;
UNIT21_SDATA2 const f32 lbl_8034C500 = 19.0f;
UNIT21_SDATA2 const f32 lbl_8034C504 = 0.5921569f;
UNIT21_SDATA2 const f32 lbl_8034C508 = 1.98f;
UNIT21_SDATA2 const f32 lbl_8034C50C = 0.7176471f;
UNIT21_SDATA2 const f32 lbl_8034C510 = 88.0f;
UNIT21_SDATA2 const f32 lbl_8034C514 = 0.7490196f;
UNIT21_SDATA2 const f32 lbl_8034C518 = 1.97f;
UNIT21_SDATA2 const f32 lbl_8034C51C = 0.75f;
UNIT21_SDATA2 const f32 hudRedTintRed = 0.9019608f;
UNIT21_SDATA2 const f32 hudTintLowChannel = 0.1254902f;
UNIT21_SDATA2 const f32 hudTintHighChannel = 0.98039216f;
UNIT21_SDATA2 const f32 hudBlueTintRed = 0.078431375f;
UNIT21_SDATA2 const f32 hudBlueTintGreen = 0.8627451f;
UNIT21_SDATA2 const f32 hudTintFullChannel = 1.0f;
UNIT21_SDATA2 const f32 lbl_8034C538 = 0.0f;
UNIT21_SDATA2 const f32 lbl_8034C53C = 182.04445f;
UNIT21_SDATA2 const f32 lbl_8034C540 = 0.01f;
UNIT21_SDATA2 static const f32 unit21PoolAlignment = 0.0f;
UNIT21_SDATA2 const f64 lbl_8034C548 = 0.001;
UNIT21_SDATA2 const f64 lbl_8034C550 = 4503601774854144.0;
UNIT21_SDATA2 const f32 lbl_8034C558 = 10.0f;
UNIT21_SDATA2 const f32 lbl_8034C55C = 9.0f;
UNIT21_SDATA2 const f32 lbl_8034C560 = 0.2f;
UNIT21_SDATA2 const f32 lbl_8034C564 = 0.1f;
UNIT21_SDATA2 const f32 lbl_8034C568 = 0.05f;
UNIT21_SDATA2 const f32 lbl_8034C56C = 12.0f;
UNIT21_SDATA2 const f32 lbl_8034C570 = 30.0f;
UNIT21_SDATA2 const f32 lbl_8034C574 = 360.0f;
UNIT21_SDATA2 const f32 lbl_8034C578 = 5.0f;
UNIT21_SDATA2 const f32 lbl_8034C57C = 60.0f;
UNIT21_SDATA2 const f32 lbl_8034C580 = 4.0f;
UNIT21_SDATA2 const f32 lbl_8034C584 = 90.0f;
UNIT21_SDATA2 const f32 lbl_8034C588[2] = {0.5f, 0.0f};
UNIT21_SDATA2 const f32 lbl_8034C590 = 65536.0f;
UNIT21_SDATA2 const f32 lbl_8034C594 = 0.0f;
UNIT21_SDATA2 const f32 lbl_8034C598 = 0.01f;
UNIT21_SDATA2 const f32 lbl_8034C59C = 0.1f;
UNIT21_SDATA2 const f32 lbl_8034C5A0 = -1.0f;
UNIT21_SDATA2 const f32 lbl_8034C5A4 = 1.0f;
extern const f32 lbl_8034C5A8;
extern const f32 lbl_8034C5AC;
extern const f32 lbl_8034C5B0[2];

extern const f32 lbl_8034C428,lbl_8034C42C,lbl_8034C430;
extern const char *lbl_802F8968[];
extern const char lbl_802D95B0[];
extern hudStatusFlagsView *lbl_80309DE4[];
extern void drawStateInitDefault(hudDrawContext *);
extern s32 drawStatePush(hudDrawContext *);
extern s32 drawStatePop(hudDrawContext *);
extern s32 fn_80299040(hudTextureList *);
extern void fn_80291064(hudTexturedVertex *,s32,s32);
extern s32 sprintf(char *,const char *,...);
extern void buildCyclingPaletteColors(u32 *,s16,u32);

/* NON_MATCHING: hudDrawTextureStrips - pass 1: typed vertices replace inferred stack slots; signed-halfword x wrapping and constant division bounds are explicit. */
void hudDrawTextureStrips(s16 left,s16 top,hudTextureList *texture,u16 index,s32 blend,u32 alpha,f32 depth)
{
    hudDrawContext context;
    hudTexturedVertex vertices[4];
    f32 z,bottom,x1,u1,v0,v1;
    s32 i;
    u32 color;
    drawStateInitDefault(&context);
    if (blend!=0) { context.blendSource=8; context.blendDestination=10; }
    if (texture==0) return;
    fn_80299040(texture); textureSelectClampedIndex(texture,index);
    if (drawStatePush(&context)==0) return;
    color=(alpha<<24)|0xFFFFFFU;
    z=priorityToDepth(depth); bottom=lbl_8034C428+(f32)top;
    for (i=0;i<2;i++) {
        /* Divisors are exactly 1 and 2; both numerators fit a signed word. */
        left=(s16)((s32)left+i*64);
        v0=lbl_8034C430*(f32)((i+2)*64);
        v1=lbl_8034C430*(f32)((i+3)*64-1);
        x1=(f32)left+(f32)(64/(i+1));
        u1=lbl_8034C430*(f32)(256/(i+1)-1);
        vertices[0].x=(f32)left; vertices[0].y=(f32)top; vertices[0].u=lbl_8034C42C; vertices[0].v=v0;
        vertices[1].x=(f32)left; vertices[1].y=bottom; vertices[1].u=lbl_8034C42C; vertices[1].v=v1;
        vertices[2].x=x1; vertices[2].y=(f32)top; vertices[2].u=u1; vertices[2].v=v0;
        vertices[3].x=x1; vertices[3].y=bottom; vertices[3].u=u1; vertices[3].v=v1;
        vertices[0].z=vertices[1].z=vertices[2].z=vertices[3].z=z;
        vertices[0].color=vertices[1].color=vertices[2].color=vertices[3].color=color;
        fn_80291064(vertices,4,1);
    }
    drawStatePop(0);
}

/* NON_MATCHING: hudDrawNumberSideMarker - pass 1: typed vertices preserve post-push blend edits and FMA UV expressions; external earlier pool symbols remain external. */
void hudDrawNumberSideMarker(s16 left,s32 top,s16 variant,hudTextureList *texture,s32 blend,u32 alpha,f32 depth)
{
    hudDrawContext context;
    hudTexturedVertex vertices[4];
    f32 u0,v0,u1,v1,z;
    s32 width,height,i;
    s16 y;
    u32 color;
    drawStateInitDefault(&context);
    if (drawStatePush(&context)==0) return;
    fn_80299040(texture);
    textureSelectClampedIndex(texture,(u16)texFindIndexByNamePrefix(texture,lbl_802F8968[1]));
    if (blend!=0) { context.blendSource=8; context.blendDestination=10; }
    if (variant==0) { u0=0.454902f; v0=0.75294125f; width=24; height=16; y=(s16)((u32)top+2U); }
    else { u0=0.5019608f; v0=0.53333336f; width=21; height=13; y=(s16)((u32)top+5U); }
    color=(alpha<<24)|0x14DCFAU;
    z=priorityToDepth(depth-2.0f);
    v1=lbl_8034C430*(f32)(height*4)+v0;
    u1=lbl_8034C430*(f32)(width*4)+u0;
    vertices[0].x=(f32)left; vertices[0].y=(f32)y; vertices[0].u=u0; vertices[0].v=v0;
    vertices[1].x=(f32)left; vertices[1].y=(f32)((s32)y+height); vertices[1].u=u0; vertices[1].v=v1;
    vertices[2].x=(f32)((s32)left+width); vertices[2].y=(f32)y; vertices[2].u=u1; vertices[2].v=v0;
    vertices[3].x=(f32)((s32)left+width); vertices[3].y=(f32)((s32)y+height); vertices[3].u=u1; vertices[3].v=v1;
    for (i=0;i<4;i++) { vertices[i].z=z; vertices[i].color=color; }
    fn_80291064(vertices,4,1); drawStatePop(0);
}

/* NON_MATCHING: hudDrawIconQuad - pass 1: typed quad construction replaces stack fields; formatting pool stays external and context push remains after vertex construction. */
void hudDrawIconQuad(s16 left,s16 top,s16 right,s16 bottom,hudTextureList *texture,hudIconInfo *info,s32 blend,f32 depth)
{
    hudDrawContext context;
    hudTexturedVertex vertices[4];
    char name[16];
    f32 z;
    s32 i;
    drawStateInitDefault(&context);
    if (blend!=0) { context.blendSource=8; context.blendDestination=10; }
    sprintf(name,lbl_802D95B0,info->textureNumber);
    fn_80299040(texture);
    textureSelectClampedIndex(texture,(u16)texFindIndexByNamePrefix(texture,name));
    z=priorityToDepth(depth);
    for (i=0;i<4;i++) {
        vertices[i].x=(f32)(i<2?left:right); vertices[i].u=i<2?lbl_8034C42C:0.75f;
        vertices[i].y=(f32)((i&1)?bottom:top); vertices[i].v=(i&1)?0.75f:lbl_8034C42C;
        vertices[i].z=z; vertices[i].color=info->color;
    }
    if (drawStatePush(&context)!=0) { fn_80291064(vertices,4,1); drawStatePop(0); }
}

/* NON_MATCHING: hudBuildStatusCornerColors - pass 1: typed bounded color array replaces unrolled alpha loop; initialized colors are derived immediates, not copied tables. */
void hudBuildStatusCornerColors(u32 *output,s16 index,s16 phase,u32 alpha)
{
    hudStatusFlagsView *status=lbl_80309DE4[index];
    u32 colors[5];
    s32 count=0,i;
    if (status->flags&0x10) { buildCyclingPaletteColors(output,phase,alpha); return; }
    colors[0]=0;
    if (status->flags&4) colors[++count]=0x0000FF00U;
    if (status->flags&8) colors[++count]=0x00FFFF00U;
    if (status->flags&0x40) colors[++count]=0x000064FFU;
    if (status->flags&1) colors[++count]=0x00FF00FFU;
    for (i=0;i<=count;i++) colors[i]|=alpha<<24;
    switch (count) {
    case 1: output[0]=output[1]=output[2]=output[3]=colors[1]; break;
    case 2: output[0]=output[1]=colors[1]; output[2]=output[3]=colors[2]; break;
    case 3: output[0]=colors[1]; output[1]=colors[2]; output[2]=colors[3]; output[3]=colors[0]; break;
    case 4: output[0]=colors[1]; output[1]=colors[2]; output[2]=colors[3]; output[3]=colors[4]; break;
    default: output[0]=output[1]=output[2]=output[3]=colors[0]; break;
    }
}

extern u32 sbStatusPanelActiveResource;
extern s32 lbl_803475CC;
extern UnkTask *lbl_803475A8;
extern struct { u8 pad0[0x18]; s32 mode; } lbl_80311AD4;
extern UnkTask *taskCreateAfterParent(UnkTask *,UnkTaskCallback);
/* [V] The callers pass the state from its position on (addi r3,r31,0xc before each of the six
 * calls, 8021F308..802205A0): x..boundParameters is spriteDrawTile's sprite record. */
extern void spriteDrawTile(f32 *,s32,u32,f32);
extern f32 njSin(s32);
extern f32 njCos(s32);
extern f64 floor(f64);

static hudSpriteTaskWork *unit21NewWork(UnkTask *task)
{
    task->unk24=fn_801E1C7C(0x60);
    memset(task->unk24,0,0x60);
    return task->unk24;
}

/* [V] Both callers' text is produced by signed-word decimal formatting:
 * length <=11, hence exponent <=10. The wrapped positive divisors are
 * nonzero and never -1, even for INT_MIN numerators. */
/* NON_MATCHING: hudSpawnNumberDigitTasks - pass 1: bounded decimal loop and typed task work replace the unrolled power loop; whole-word remainder wraps before narrowing. */
void hudSpawnNumberDigitTasks(hudStatusActor *actor,hudTextureList *texture,s32 value,s16 count,s16 tint,f32 depth)
{
    s32 i,n,exponent=(s16)(count-1),quotient;
    u32 divisor;
    hudSpriteTaskWork *work;
    for (i=0;i<count;i++) {
        work=unit21NewWork(taskCreateAfterParent(actor->task,hudGetSpriteTaskCallback(3)));
        work->sprite.source=actor; work->sprite.texture=texture;
        work->sprite.index=texFindIndexByNamePrefix(texture,lbl_802F8968[1]);
        divisor=1;
        for (n=0;n<(s16)exponent;n++) divisor*=10U;
        quotient=value/(s32)divisor;
        exponent--;
        work->digit=(s16)quotient;
        work->row=(s16)i; work->tint=tint; work->depth=depth;
        value=(s32)((u32)value-(u32)quotient*divisor);
    }
}

typedef struct hudNumberTintPalette { u32 colors[4]; } hudNumberTintPalette;
extern const hudNumberTintPalette lbl_802D95A0;
/* NON_MATCHING: drawZeroPaddedNumber - pass 1: typed complete quads and bounded decimal loop replace stack words and unrolled powers. */
void drawZeroPaddedNumber(hudTextureList *texture,s16 left,s16 top,s32 value,s16 count,s16 tint,u32 alpha,f32 depth)
{
    hudNumberTintPalette palette=lbl_802D95A0;
    hudDrawContext context;
    hudTexturedVertex vertices[4];
    s32 i,j,n,exponent=(s16)(count-1),quotient,x=left,digit;
    u32 divisor,color;
    f32 z,u,v,u1,v1;
    drawStateInitDefault(&context);
    if (drawStatePush(&context)==0) return;
    fn_80299040(texture);
    textureSelectClampedIndex(texture,(u16)texFindIndexByNamePrefix(texture,lbl_802F8968[1]));
    color=(alpha<<24)|palette.colors[(tint>=1 && tint<=3)?tint:0];
    z=priorityToDepth(depth);
    for (i=0;i<count;i++) {
        divisor=1;
        for (n=0;n<(s16)exponent;n++) divisor*=10U;
        quotient=value/(s32)divisor;
        digit=(s16)quotient;
        value=(s32)((u32)value-(u32)quotient*divisor);
        u=lbl_8034C430*(f32)((digit%4)*56);
        v=lbl_8034C430*(f32)((digit/4)*68);
        /* [V] Original fmuls then fadds, not FMA. */
        u1=0.20392159f+u; v1=0.2509804f+v;
        for (j=0;j<4;j++) {
            vertices[j].x=j<2?(f32)x:13.0f+(f32)x;
            vertices[j].y=(j&1)?lbl_8034C428+(f32)top:(f32)top;
            vertices[j].u=j<2?u:u1; vertices[j].v=(j&1)?v1:v;
            vertices[j].z=z; vertices[j].color=color;
        }
        fn_80291064(vertices,4,1);
        exponent--; x+=13;
    }
    drawStatePop(0);
}

typedef struct hudCyclingRgbPalette { u8 components[12]; } hudCyclingRgbPalette;
extern const hudCyclingRgbPalette lbl_802D9594;
/* NON_MATCHING: buildCyclingPaletteColors - pass 1: typed RGB interpolation loop changes reciprocal division scheduling; caller-proven phase 0..39 retains every palette index. */
void buildCyclingPaletteColors(u32 *output,s16 phase,u32 alpha)
{
    hudCyclingRgbPalette palette=lbl_802D9594;
    s16 pairs[4][2];
    s32 i,j,from,to,component,remainder=phase%10;
    u32 color;
    pairs[0][0]=((phase+10)/10)%4; pairs[0][1]=phase/10;
    pairs[1][0]=((phase+20)/10)%4; pairs[1][1]=pairs[0][0];
    pairs[2][0]=((phase+30)/10)%4; pairs[2][1]=pairs[1][0];
    pairs[3][0]=phase/10; pairs[3][1]=pairs[2][0];
    for (i=0;i<4;i++) {
        from=pairs[i][0]*3; to=pairs[i][1]*3; color=alpha<<24;
        for (j=0;j<3;j++) {
            component=palette.components[to+j]+remainder*(((s32)palette.components[from+j]-(s32)palette.components[to+j])/10);
            color|=(u32)(u8)component<<((2-j)*8);
        }
        output[i]=color;
    }
}

static f32 unit21LayerDepth(hudSpriteTaskWork *work)
{
    return (f32)(-(0.001*(f64)work->delay-(f64)(0.01f+work->depth)));
}

#ifdef PORT_GUEST
/* The port: what jumps on a ship's panel goes where the panel does (sb_status_panel_and_impact.c). */
extern void port_hud_anchor(s32 percent);
extern s32 sbStatusPanelAnchor(const void *panel);
#define PANEL_TILE(work,...) do { \
    s32 anchor=sbStatusPanelAnchor((work)->sprite.source); \
    if (anchor!=0) port_hud_anchor(anchor); \
    spriteDrawTile(__VA_ARGS__); \
    if (anchor!=0) port_hud_anchor(0); \
} while (0)
#else
#define PANEL_TILE(work,...) spriteDrawTile(__VA_ARGS__)
#endif

/* NON_MATCHING: hudUpdateFadingSpriteTask - pass 1: complete typed fade callback uses original float-to-word casts and preserves floating zero-lifetime division and ordered clamp. */
void hudUpdateFadingSpriteTask(UnkTask *input)
{
    hudSpriteTask *task=(hudSpriteTask *)input;
    hudSpriteTaskWork *work=task->work;
    hudSpriteFadeParams *fade=task->fade;
    hudDrawContext context;
    s32 draw=0;
    f32 depth;
    if (sbStatusPanelActiveResource==0 && task->phase<=1) task->phase=2;
    switch (task->phase) {
    case 0:
        if (work->sprite.texture==0 || (u32)work->sprite.index+0x10000U==0xFFFFU) { task->phase=2; break; }
        work->life=fade->life; task->priority=work->depth; task->phase=1;
        /* fall through */
    case 1:
        if (fade->mode==1) { work->sprite.scaleX+=fade->scaleX; work->sprite.scaleY+=fade->scaleY; }
        work->alpha=(f32)work->life*(fade->alpha/(f32)fade->life);
        if (work->alpha<=0.0f) work->alpha=0.0f;
        work->life=(s16)(work->life-1);
        if (work->life<=0) task->phase=2;
        draw=1; break;
    case 2: task->phase=3; break;
    case 3: task->flags|=0x40; break;
    }
    if (draw==1) {
        drawStateInitDefault(&context);
        work->sprite.angle=(s32)(182.04445f*work->rotation);
        hudSetDrawContextTint(&context,work->tint,work->alpha);
        depth=unit21LayerDepth(work);
        if (drawStatePush(&context)!=0) {
            PANEL_TILE(work,&work->sprite.x,0,0x23,priorityToDepth(depth)); drawStatePop(0);
        }
    }
}

static hudSpriteTaskWork *unit21CloneFade(hudSpriteTaskWork *source,const hudSpriteFadeParams *fade)
{
    UnkTask *task=taskCreateAfterCurrent(lbl_803475A8,hudUpdateFadingSpriteTask);
    hudSpriteTaskWork *work=unit21NewWork(task);
    hudSpriteFadeParams *parameters=fn_801E1C7C(0x10);
    ((hudSpriteTask *)task)->fade=parameters;
    memset(parameters,0,0x10);
    memCopy(work,source,0x60);
    memCopy(parameters,fade,0x10);
    return work;
}

/* NON_MATCHING: hudUpdateBouncingDigitTask - pass 1: typed six-state digit task and cloned fade ownership replace inferred stack/register variables; draw gating and ordered alpha cap are preserved. */
void hudUpdateBouncingDigitTask(UnkTask *input)
{
    hudSpriteTask *task=(hudSpriteTask *)input;
    hudSpriteTaskWork *work=task->work;
    hudStatusActor *actor=work->sprite.source;
    hudDrawContext context;
    hudSpriteDimensions size;
    hudTextureRectangle rectangle;
    hudSpriteFadeParams fade;
    s32 draw=0,bounce=0,offset;
    f32 depth,angle;
    switch (task->phase) {
    case 0:
        if (work->sprite.texture==0 || (u32)work->sprite.index+0x10000U==0xFFFFU) {
            actor->flags&=~0x10000000U; task->phase=4; break;
        }
        size.width=13; size.height=16;
        rectangle.bounds[0]=(s16)((work->digit%4)*56);
        rectangle.bounds[1]=(s16)((work->digit/4)*68);
        rectangle.bounds[2]=(s16)(rectangle.bounds[0]+52);
        rectangle.bounds[3]=(s16)(rectangle.bounds[1]+64);
        spriteSetRegionAndPivot(&work->sprite,&size,&rectangle,0);
        work->sprite.scaleX=work->sprite.scaleY=1.0f;
        work->wait=(s16)(work->row*3); work->alpha=0.0f; work->rotation=0.0f;
        work->life=40; work->sprite.z=0.0f; task->priority=work->depth;
        if (work->wait!=0) {
            task->phase=2; work->life=(s16)(work->life-1); work->wait=(s16)(work->wait-1); break;
        }
        task->phase=1;
        /* fall through */
    case 1:
        actor->flags|=0x00400000U;
        offset=work->row*3;
        if (work->life>20-offset) {
            angle=9.0f*(f32)(40-offset-work->life);
            bounce=(s32)(10.0f*njSin((s32)(182.04445f*angle)));
        }
        if (work->life==30-offset) {
            fade.scaleX=fade.scaleY=0.2f; fade.alpha=1.0f; fade.mode=1; fade.life=10;
            unit21CloneFade(work,&fade)->delay=0;
        }
        work->alpha+=0.1f;
        if (work->alpha>=1.0f) work->alpha=1.0f;
        work->life=(s16)(work->life-1);
        if (work->life<20-work->row*3) {
            work->rotation=0.0f; work->sprite.scaleY=work->sprite.scaleX=1.0f; task->phase=3;
        }
        draw=1; break;
    case 2:
        actor->flags|=0x00400000U;
        work->life=(s16)(work->life-1); work->wait=(s16)(work->wait-1);
        if (work->wait<=0) task->phase=1;
        draw=1; break;
    case 3:
        actor->flags|=0x00400000U; work->life=(s16)(work->life-1);
        if (work->life<0) {
            actor->flags&=~0x00400000U; actor->flags|=0x00200000U; actor->delay=10; task->phase=4;
        }
        draw=1; break;
    case 4: task->phase=5; break;
    case 5: task->flags|=0x40; break;
    }
    if (draw==1) {
        work->sprite.x=(f32)(work->sprite.boundParameters->width/2)+(actor->panel.textX+(f32)(work->row*13));
        work->sprite.y=actor->panel.textY+(f32)(work->sprite.boundParameters->height/2);
        work->sprite.y-=(f32)(s16)bounce;
        drawStateInitDefault(&context); hudSetDrawContextTint(&context,work->tint,work->alpha);
        depth=work->depth-0.05f;
        if (lbl_803475CC==6 && (sbStatusPanelActiveResource==0 || lbl_80311AD4.mode==15)) return;
        if (drawStatePush(&context)!=0) {
            PANEL_TILE(work,&work->sprite.x,0,0x22,priorityToDepth(depth)); drawStatePop(0);
        }
    }
}

/* NON_MATCHING: hudUpdatePulsingIconTask - pass 1: typed row task retains all six phases and separate multiply/add rounding, with original angle casts and double FMA depth. */
void hudUpdatePulsingIconTask(UnkTask *input)
{
    hudSpriteTask *task=(hudSpriteTask *)input;
    hudSpriteTaskWork *work=task->work;
    hudStatusActor *actor=work->sprite.source;
    hudIconRow *row=&actor->panel.rows[work->row];
    hudDrawContext context;
    hudSpriteDimensions size;
    hudTextureRectangle rectangle;
    s32 draw=0;
    f32 sine,depth,scale;
    switch (task->phase) {
    case 0:
        if (work->sprite.texture==0 || (u32)work->sprite.index+0x10000U==0xFFFFU) {
            actor->flags&=~0x10000000U; task->phase=4; break;
        }
        size.width=size.height=24;
        rectangle.bounds[0]=rectangle.bounds[1]=0; rectangle.bounds[2]=rectangle.bounds[3]=192;
        spriteSetRegionAndPivot(&work->sprite,&size,&rectangle,0);
        work->sprite.x=12.0f+row->x; work->sprite.y=12.0f+row->y;
        work->sprite.scaleX=work->sprite.scaleY=1.0f;
        work->wait=work->delay; work->alpha=1.0f; work->rotation=0.0f; work->life=30;
        task->priority=work->depth; work->sprite.z=0.0f;
        if (work->wait!=0) { task->phase=2; work->wait=(s16)(work->wait-1); break; }
        task->phase=1;
        /* fall through */
    case 1:
        actor->flags|=0x01000000U; work->life=(s16)(work->life-1);
        if (work->life<=0) task->phase=3;
        work->rotation+=30.0f;
        if (work->rotation>=360.0f) work->rotation-=360.0f;
        sine=njSin((s32)(182.04445f*work->rotation));
        scale=5.0f/(f32)(30-work->life);
        scale*=sine;
        work->sprite.scaleX=work->sprite.scaleY=1.0f+scale;
        draw=1; break;
    case 2:
        actor->flags|=0x01000000U; work->sprite.scaleX=work->sprite.scaleY=1.0f;
        work->wait=(s16)(work->wait-1); if (work->wait<=0) task->phase=1;
        draw=1; break;
    case 3:
        actor->flags|=0x01000000U; work->life=(s16)(work->life-1);
        if (work->life<0) {
            actor->flags&=~0x01000000U; actor->flags|=0x00200000U; actor->delay=30; task->phase=4;
        }
        draw=1; break;
    case 4: task->phase=5; break;
    case 5: task->flags|=0x40; break;
    }
    if (draw==1) {
        work->sprite.x=12.0f+row->x; work->sprite.y=12.0f+row->y;
        drawStateInitDefault(&context); context.alpha=work->alpha; context.red=context.green=context.blue=1.0f;
        depth=unit21LayerDepth(work);
        if (drawStatePush(&context)!=0) {
            PANEL_TILE(work,&work->sprite.x,0,0x22,priorityToDepth(depth)); drawStatePop(0);
        }
    }
}

/* NON_MATCHING: hudUpdateDissolvingIconStripTask - pass 1: typed strip task retains six phases, zero-guarded 24/life division, halfword wrap and the original upper alpha clamp. */
void hudUpdateDissolvingIconStripTask(UnkTask *input)
{
    hudSpriteTask *task=(hudSpriteTask *)input;
    hudSpriteTaskWork *work=task->work;
    hudStatusActor *actor=work->sprite.source;
    hudIconRow *row=&actor->panel.rows[work->row];
    hudDrawContext context;
    hudSpriteDimensions size;
    hudTextureRectangle rectangle;
    s32 draw=0;
    f32 movement=0.0f,depth,cosine;
    switch (task->phase) {
    case 0:
        if (work->sprite.texture==0 || (u32)work->sprite.index+0x10000U==0xFFFFU) {
            actor->flags&=~0x10000000U; task->phase=4; break;
        }
        actor->flags|=0x04000000U;
        size.width=24; size.height=1;
        rectangle.bounds[0]=0; rectangle.bounds[1]=(s16)((24-work->delay)*8-7);
        rectangle.bounds[2]=192; rectangle.bounds[3]=(s16)((24-work->delay)*8);
        spriteSetRegionAndPivot(&work->sprite,&size,&rectangle,6);
        work->sprite.x=12.0f+row->x; work->sprite.y=row->y+(f32)(24-work->delay);
        work->sprite.scaleX=work->sprite.scaleY=1.0f;
        work->wait=(s16)(work->delay+30); work->alpha=1.0f; work->rotation=0.0f; work->life=20;
        task->priority=work->depth; work->sprite.z=0.0f;
        if (work->wait!=0) { task->phase=2; work->wait=(s16)(work->wait-1); break; }
        task->phase=1;
        /* fall through */
    case 1:
        actor->flags|=0x04000000U; work->life=(s16)(work->life-1);
        if (work->life<5) { work->alpha-=0.2f; if (work->alpha>=1.0f) work->alpha=1.0f; }
        work->rotation+=60.0f;
        if (work->rotation>=360.0f) work->rotation-=360.0f;
        if (work->life!=0) {
            cosine=njCos((s32)(182.04445f*work->rotation));
            /* Numerator 24 cannot overflow for any nonzero signed-halfword divisor. */
            movement=(f32)(24/work->life)*cosine;
        }
        if (work->life<0) {
            movement=0.0f; work->alpha=work->rotation=0.0f;
            work->sprite.scaleY=work->sprite.scaleX=1.0f; task->phase=3;
        }
        draw=1; break;
    case 2:
        actor->flags|=0x04000000U; work->wait=(s16)(work->wait-1);
        if (work->wait<=0) task->phase=1;
        draw=1; break;
    case 3:
        actor->flags&=~0x04000000U; actor->flags|=0x00200000U; actor->delay=30; task->phase=4; break;
    case 4: task->phase=5; break;
    case 5: task->flags|=0x40; break;
    }
    if (draw==1) {
        work->sprite.x=(12.0f+row->x)+movement; work->sprite.y=row->y+(f32)(24-work->delay);
        drawStateInitDefault(&context); work->sprite.angle=0;
        context.alpha=work->alpha; context.red=context.green=context.blue=1.0f;
        depth=0.01f+work->depth;
        if (drawStatePush(&context)!=0) {
            PANEL_TILE(work,&work->sprite.x,0,0x22,priorityToDepth(depth)); drawStatePop(0);
        }
    }
}

extern s16 mldGetResourceType(collisionSourceResource *);
extern s32 mldGetResourceIndex(collisionSourceResource *);
extern void debugPrintf(const char *,...);
extern const char lbl_802D95EC[];

/* NON_MATCHING: collisionBuildObjectSlot - pass 1: typed two-pass loader preserves word allocation arithmetic, halfword count stores, resource deduplication and first-free registry behavior; angles use original signed-word casts. */
s16 collisionBuildObjectSlot(u16 id,collisionSourceDirectory *directory)
{
    collisionSourceObject *source,*first=directory->objects;
    collisionSourceReferences *references;
    collisionSourceResource *resource;
    collisionGeometryKey *keys,*nextKey;
    collisionObject *objects,*nextObject;
    collisionObjectSlot slot;
    u32 objectCount=0,keyCount=0,specialCount=0,keyIndex=0,extraCount,size,objectOffset;
    s32 i,j,nonzero,kind,firstFree=-1;
    source=first;
    for (i=0;i<directory->count;i++,source++) {
        references=source->references;
        if (references->count!=0) {
            nonzero=0;
            for (j=0;j<references->count;j++) {
                resource=references->items[j];
                if (resource!=0) {
                    nonzero=(s32)((u32)nonzero+1U);
                    if (sourceIsReferencedEarlier(first,resource,i+1,j)==0) {
                        keyCount++;
                        kind=mldGetResourceType(resource);
                        if (kind!=5 && kind!=7) debugPrintf(lbl_802D95EC,first->id,j);
                        else { specialCount++; resource->index=-1; }
                    }
                }
            }
            if (nonzero!=0) objectCount++;
        }
    }
    if ((s16)objectCount==0 && (s16)keyCount==0) return -1;
    extraCount=(u32)(s32)(s16)keyCount-specialCount;
    objectOffset=(u32)(s32)(s16)keyCount*8U+extraCount*28U;
    size=objectOffset+(u32)(s32)(s16)objectCount*144U;
    keys=fn_801E1C7C(size);
    if (keys==0) return 0;
    objects=(collisionObject *)((u8 *)keys+objectOffset);
    slot.objects=objects; slot.keys=keys; slot.id=id;
    slot.objectCount=(s16)objectCount; slot.keyCount=(s16)keyCount;
    /* [V] Final slot word is keyCount in its high half and zero in its low half. */
    slot.padE[0]=slot.padE[1]=0;
    nextKey=keys; nextObject=objects; source=first;
    for (i=0;i<directory->count;i++,source++) {
        references=source->references;
        if (references->count!=0) {
            nonzero=0;
            for (j=0;j<references->count;j++) {
                resource=references->items[j];
                if (resource!=0) {
                    nonzero=(s32)((u32)nonzero+1U);
                    if ((u32)mldGetResourceIndex(resource)+0x10000U==0xFFFFU) {
                        kind=mldGetResourceType(resource);
                        resource->index=(s32)((u32)(s32)(s16)keyIndex|0x80000000U);
                        nextKey->geometry=resource->payload;
                        nextKey->index=(s16)keyIndex;
                        nextKey->kind=kind==5?2:1;
                        nextKey++; keyIndex++;
                    }
                }
            }
            if (nonzero!=0) {
                nextObject->currentKey=(s16)(u16)mldGetResourceIndex(references->items[0]);
                nextObject->firstKey=nextObject->currentKey;
                nextObject->flags=0; nextObject->state=0; nextObject->animation=0;
                nextObject->speed=0.0f; nextObject->time=0.0f;
                nextObject->key=&keys[nextObject->currentKey];
                nextObject->position=(collisionVector3 *)nextObject->previousPosition;
                nextObject->scale=(collisionVector3 *)nextObject->previousScale;
                nextObject->angles=(collisionAngles3 *)nextObject->previousRotation;
                nextObject->offset=(collisionVector3 *)nextObject->previousOffset;
                nextObject->offsetAngles=(collisionAngles3 *)nextObject->previousOffsetAngles;
                nextObject->previousPosition[0]=source->position.x;
                nextObject->previousPosition[1]=source->position.y;
                nextObject->previousPosition[2]=source->position.z;
                nextObject->previousScale[0]=source->scale.x;
                nextObject->previousScale[1]=source->scale.y;
                nextObject->previousScale[2]=source->scale.z;
                nextObject->previousRotation[0]=(s32)(182.04445f*source->angles.x);
                nextObject->previousRotation[1]=(s32)(182.04445f*source->angles.y);
                nextObject->previousRotation[2]=(s32)(182.04445f*source->angles.z);
                nextObject->previousOffsetAngles[2]=nextObject->previousOffsetAngles[1]=nextObject->previousOffsetAngles[0]=0;
                nextObject->previousOffset[2]=nextObject->previousOffset[1]=nextObject->previousOffset[0]=0.0f;
                nextObject->id=(u16)source->id; nextObject->neighborCount=0;
                nextObject++;
            }
        }
    }
    for (i=0;i<lbl_8034752A;i++) {
        if (lbl_8034752C[i].objects!=0) {
            if (lbl_8034752C[i].id==id) break;
        } else if (firstFree<0) firstFree=i;
    }
    if (firstFree!=-1) {
        lbl_8034752C[firstFree]=slot;
        lbl_80347528=(s16)(lbl_80347528+1);
    }
    if ((s16)firstFree<0) memFree(keys);
    return (s16)firstFree;
}

extern const f32 lbl_8034C444;
static void unit21Quad(hudTexturedVertex *vertices,f32 left,f32 top,f32 right,f32 bottom,
    f32 u0,f32 v0,f32 u1,f32 v1,f32 z,u32 color)
{
    s32 i;
    for (i=0;i<4;i++) {
        vertices[i].x=i<2?left:right; vertices[i].y=(i&1)?bottom:top;
        vertices[i].u=i<2?u0:u1; vertices[i].v=(i&1)?v1:v0;
        vertices[i].z=z; vertices[i].color=color;
    }
}

/* NON_MATCHING: hudDrawGaugeBar - pass 1: complete typed gauge/frame quads replace inferred stack words; original signed-word casts, ordered float branches and the three inherited UV/color patterns are retained. */
void hudDrawGaugeBar(hudStatusPanel *panel,hudTextureList *texture)
{
    hudDrawContext context;
    hudTexturedVertex vertices[4];
    s32 left,top,right,alpha,i;
    s16 edge;
    u32 color;
    f32 fraction,mix,red,green,z;
    drawStateInitDefault(&context); fn_80299040(texture);
    textureSelectClampedIndex(texture,(u16)texFindIndexByNamePrefix(texture,lbl_802F8968[0]));
    left=(s32)(panel->x); top=(s32)(panel->y);
    alpha=(s32)((f32)floor(200.0f*((f32)panel->alpha/lbl_8034C444)));
    color=((u32)alpha<<24)|0x00C8C8C8U;
    z=priorityToDepth(panel->depth-2.02f);
    unit21Quad(vertices,(f32)(s16)left,(f32)(s16)top,(f32)((s16)left+96),(f32)((s16)top+8),
        0.09019608f,0.09019608f,0.15294118f,0.654902f,z,color);
    if (drawStatePush(&context)!=0) { fn_80291064(vertices,4,1); drawStatePop(0); }
    drawStateInitDefault(&context);
    left=(s32)(lbl_8034C428+panel->x); top=(s32)(panel->y);
    fraction=panel->fill;
    edge=(s16)((u32)(s32)(s16)left+(u32)(s32)((f32)floor(80.0f*fraction)));
    if (fraction>lbl_8034C42C && edge==(s16)left) edge=(s16)((s16)left+1);
    alpha=(s32)((f32)floor(lbl_8034C444*((f32)panel->alpha/lbl_8034C444)));
    if (fraction>0.5f) {
        mix=2.0f*(1.0f-fraction);
        red=32.0f+(f32)floor(188.0f*mix);
        green=250.0f-(f32)floor(50.0f*mix);
    } else {
        mix=-(2.0f*fraction-1.0f);
        red=220.0f+(f32)floor(10.0f*mix);
        green=200.0f-(f32)floor(168.0f*mix);
    }
    color=((u32)alpha<<24)|((u32)(u8)(s32)(red)<<16)|((u32)(u8)(s32)(green)<<8)|0x20U;
    z=priorityToDepth(panel->depth-2.01f);
    unit21Quad(vertices,(f32)(s16)left,(f32)(s16)top,(f32)edge,(f32)((s16)top+5),
        0.4039216f,0.5294118f,0.43529415f,0.56078434f,z,color);
    context.blendSource=8; context.blendDestination=10;
    if (drawStatePush(&context)!=0) { fn_80291064(vertices,4,1); drawStatePop(0); }
    drawStateInitDefault(&context);
    if (drawStatePush(&context)!=0) {
        left=(s32)(panel->x); top=(s32)(panel->y);
        for (i=0;i<4;i++) {
            vertices[i].x=i<2?(f32)(s16)left:lbl_8034C428+(f32)(s16)left;
            vertices[i].y=(i&1)?(f32)((s16)top+8):(f32)(s16)top;
            vertices[i].u=i<2?lbl_8034C42C:0.49803925f;
            vertices[i].v=(i&1)?0.24705884f:lbl_8034C42C;
            vertices[i].z=priorityToDepth(panel->depth-2.0f);
            vertices[i].color=((u32)panel->alpha<<24)|0x00FFFFFFU;
        }
        fn_80291064(vertices,4,1);
        left=(s16)(s32)(lbl_8034C428+panel->x);
        top=(s16)(s32)(5.0f+panel->y);
        vertices[0].x=vertices[1].x=(f32)left; vertices[2].x=vertices[3].x=(f32)(left+3);
        vertices[0].y=vertices[2].y=(f32)top; vertices[1].y=vertices[3].y=(f32)(top+3);
        vertices[0].u=vertices[1].u=0.49803925f; vertices[2].u=vertices[3].u=0.56078434f;
        vertices[0].v=vertices[2].v=0.18431373f; vertices[1].v=0.24705884f; vertices[3].v=0.49803925f;
        for (i=0;i<4;i++) vertices[i].z=priorityToDepth(panel->depth-1.99f);
        fn_80291064(vertices,4,1);
        left=(s16)(s32)(19.0f+panel->x); top=(s16)(s32)(5.0f+panel->y);
        vertices[0].x=vertices[1].x=(f32)left; vertices[2].x=vertices[3].x=(f32)(left+69);
        vertices[0].y=vertices[2].y=(f32)top; vertices[1].y=vertices[3].y=(f32)(top+3);
        vertices[0].u=vertices[1].u=0.5921569f; vertices[2].u=vertices[3].u=0.7176471f;
        vertices[0].v=0.18431373f; vertices[2].v=0.5921569f;
        /* [V] Both bottom v values retain 0.24705884 from the preceding quad. */
        vertices[3].v=vertices[1].v;
        for (i=0;i<4;i++) vertices[i].z=priorityToDepth(panel->depth-1.98f);
        fn_80291064(vertices,4,1);
        left=(s16)(s32)(88.0f+panel->x); top=(s16)(s32)(5.0f+panel->y);
        vertices[0].x=vertices[1].x=(f32)left; vertices[2].x=vertices[3].x=(f32)(left+8);
        vertices[0].y=vertices[2].y=(f32)top; vertices[1].y=vertices[3].y=(f32)(top+3);
        vertices[0].u=vertices[1].u=0.7490196f; vertices[2].u=vertices[3].u=1.0f;
        vertices[0].v=vertices[2].v=0.18431373f; vertices[1].v=vertices[3].v=0.24705884f;
        for (i=0;i<4;i++) vertices[i].z=priorityToDepth(panel->depth-1.97f);
        fn_80291064(vertices,4,1);
    }
    /* [V] The final pop is unconditional, including failed third push. */
    drawStatePop(0);
}

extern const f32 lbl_8034C440,lbl_8034C448,lbl_8034C44C;
extern const char lbl_8034C450[];
extern s32 strcmp(const char *,const char *);
extern s32 atoi(const char *);

static void unit21StatusBackground(hudStatusActor *actor,s32 left,s32 top,u32 alpha,f32 depth)
{
    u32 colors[4];
    if (actor->mode==0) {
        actor->phase=(s16)(actor->phase+1);
        if (actor->phase>39) actor->phase=0;
        hudBuildStatusCornerColors(colors,actor->index,actor->phase,(u8)alpha);
        drawRectCornerColors((s16)left,(s16)((u32)top-16U),(s16)((u32)left+96U),(s16)top,colors,depth);
    } else hudDrawFilledRect((s16)left,(s16)((u32)top-16U),(s16)((u32)left+96U),(s16)top,alpha<<24,depth);
}

static void unit21RowColor(hudStatusPanel *panel,hudIconRow *row)
{
    row->color=((u32)(s32)((f32)floor((f32)row->alpha*((f32)panel->alpha/lbl_8034C444)))<<24)|0xFFFFFFU;
}

static void unit21SpawnRow(hudStatusActor *actor,hudTextureList *texture,s16 selector,s16 row,s16 delay,s16 number,f32 depth,s32 global)
{
    UnkTaskCallback callback=hudGetSpriteTaskCallback(selector);
    UnkTask *task=global?taskCreateAfterCurrent(lbl_803475A8,callback):taskCreateAfterParent(actor->task,callback);
    hudSpriteTaskWork *work=unit21NewWork(task);
    char name[16];
    work->sprite.source=actor; work->sprite.texture=texture;
    sprintf(name,lbl_802D95B0,number);
    work->sprite.index=texFindIndexByNamePrefix(texture,name);
    work->delay=delay; work->row=row; work->depth=depth;
}

static void unit21Timer(hudStatusActor *actor,u32 first,u32 second)
{
    actor->timer=(s16)(actor->timer-1);
    if (actor->timer<=0) { actor->flags&=~first; actor->flags&=~second; }
}

static s32 unit21StartRows(hudStatusActor *actor)
{
    s32 i,start=0;
    if (actor->flags&0x20000000U) {
        for (i=0;i<3;i++) if (actor->panel.rows[i].textureNumber>=0) { actor->timer=60; start=1; break; }
        actor->flags&=~0x20000000U;
    } else unit21Timer(actor,0x20000000U,0x10000000U);
    return start;
}

static void unit21Number(hudStatusActor *actor,hudTextureList *texture,s32 left,s32 top)
{
    hudStatusPanel *panel=&actor->panel;
    s16 digits;
    s32 value;
    if (actor->flags&0x00800000U) {
        digits=(s16)strlen(panel->text); value=atoi(panel->text);
        hudSpawnNumberDigitTasks(actor,texture,value,digits,panel->tint,panel->depth);
        actor->flags&=~0x00800000U; actor->timer=60;
    } else if (!(actor->flags&0x00400000U)) {
        digits=(s16)strlen(panel->text); value=atoi(panel->text);
        drawZeroPaddedNumber(texture,(s16)left,(s16)top,value,digits,panel->tint,panel->alpha,
            (f32)(-(0.01*(f64)actor->index-(-2.02))));
    }
    unit21Timer(actor,0x00800000U,0x00400000U);
}

/* NON_MATCHING: hudDrawStatusPanel - pass 1: all eleven external-table switch cases are expressed as normal C with typed panel/row/task layouts; shared helpers change scheduling, while wrapped coordinates, flags, per-row timers and all task creation paths are retained. */
void hudDrawStatusPanel(hudStatusActor *actor,hudTextureList *texture,s16 mode)
{
    hudStatusPanel *panel=&actor->panel;
    hudIconRow *row;
    s32 left,top,alpha,count,i,j,start,textLeft=0,iconLeft=0,length;
    s32 x,y,right,bottom;
    f32 depth;
    if (texture==0) return;
    if (actor->kind!=9) hudDrawGaugeBar(panel,texture);
    alpha=(s32)((f32)floor(lbl_8034C440*((f32)panel->alpha/lbl_8034C444)));
    left=(s32)(panel->x); top=(s32)(panel->y);
    switch (mode) {
    case 1: case 2:
        unit21StatusBackground(actor,left,top,(u32)alpha,lbl_8034C448);
        hudDrawTextureStrips((s16)left,(s16)((u32)top-16U),panel->texture,(u16)panel->textureIndex,0,(u32)(s32)(s8)panel->alpha,lbl_8034C44C);
        break;
    case 3: case 6: case 8: case 10:
        if (strcmp(panel->text,lbl_8034C450)!=0) {
            left=(s16)((u32)left+48U-(u32)strlen(panel->text)*6U);
            panel->textX=(f32)(s16)left; panel->textY=(f32)(s16)((u32)top-16U);
            unit21Number(actor,texture,left,(s32)((u32)top-16U));
            if (mode==10) {
                hudDrawNumberSideMarker((s16)((u32)left-25U),(s32)((u32)top-16U),0,texture,0,panel->alpha,panel->depth);
                hudDrawNumberSideMarker((s16)((u32)left+(u32)strlen(panel->text)*13U+1U),(s32)((u32)top-16U),1,texture,0,panel->alpha,panel->depth);
            }
        } else {
            if (actor->flags&0x00800000U) actor->flags&=~0x00800000U;
            unit21StatusBackground(actor,left,top,(u32)alpha,(f32)((f64)panel->depth-0.21));
            hudDrawTextureStrips((s16)left,(s16)((u32)top-16U),panel->texture,(u16)panel->textureIndex,0,(u32)(s32)(s8)panel->alpha,panel->depth);
        }
        break;
    case 4:
        count=0;
        while (count<3 && panel->rows[count].textureNumber>=0) count++;
        length=(s8)strlen(panel->text);
        switch (count) {
        case 0: textLeft=(s16)((u32)left+48U-(u32)length*6U); break;
        case 1: textLeft=(s16)((u32)(s32)(s16)left+24U-(u32)length*6U); iconLeft=(s16)((s16)left+60); break;
        case 2: textLeft=(s16)((u32)(s32)(s16)left+24U-(u32)length*6U); iconLeft=(s16)((s16)left+48); break;
        case 3:
            iconLeft=(s16)((u32)left+(length>2?36U:24U));
            textLeft=(s16)((u32)left+12U-(u32)length*6U); break;
        }
        start=unit21StartRows(actor);
        iconLeft=(s16)iconLeft;
        for (i=0;i<count;i++,iconLeft+=24) {
            row=&panel->rows[i];
            if (row->textureNumber>=0) {
                x=(s16)iconLeft; right=(s16)(x+24); bottom=(s16)top;
                row->x=(f32)x; row->y=(f32)(s16)((u32)top-24U);
                unit21RowColor(panel,row);
                if (start==1) unit21SpawnRow(actor,texture,0,(s16)i,0,row->textureNumber,panel->depth,0);
                else if (!(actor->flags&0x10000000U)) hudDrawIconQuad((s16)x,(s16)((u32)top-24U),(s16)right,(s16)bottom,texture,(hudIconInfo *)row,0,panel->depth);
            }
        }
        y=(s32)(panel->y-lbl_8034C428);
        if (strcmp(panel->text,lbl_8034C450)!=0) {
            panel->textX=(f32)(s16)textLeft; panel->textY=(f32)(s16)y;
            unit21Number(actor,texture,textLeft,y);
        } else actor->flags&=~0x00800000U;
        break;
    case 5: case 9:
        count=1;
        while (count<3 && panel->rows[count].textureNumber>=0) count++;
        iconLeft=(s16)((u32)left+48U-(u32)count*12U);
        start=0;
        if (mode==5) start=unit21StartRows(actor);
        for (i=0;i<3;i++,iconLeft+=24) {
            row=&panel->rows[i];
            if (row->textureNumber<0) continue;
            x=(s16)iconLeft; right=(s16)(x+24); bottom=(s16)top;
            row->x=(f32)x; row->y=(f32)(s16)((u32)top-24U);
            unit21RowColor(panel,row);
            if (mode==9) {
                if (actor->flags&0x02000000U) {
                    unit21SpawnRow(actor,texture,2,(s16)i,0,row->textureNumber,panel->depth,0);
                    actor->flags&=~0x02000000U; actor->timer=60;
                } else if (!(actor->flags&0x01000000U)) hudDrawIconQuad((s16)x,(s16)((u32)top-24U),(s16)right,(s16)bottom,texture,(hudIconInfo *)row,0,panel->depth);
                unit21Timer(actor,0x02000000U,0x01000000U);
            } else if (start==1) {
                unit21SpawnRow(actor,texture,0,(s16)i,0,row->textureNumber,panel->depth,0);
                actor->flags&=~0x20000000U; actor->timer=60;
            } else if (!(actor->flags&0x10000000U)) hudDrawIconQuad((s16)x,(s16)((u32)top-24U),(s16)right,(s16)bottom,texture,(hudIconInfo *)row,0,panel->depth);
        }
        break;
    }
    if (!(mode==1 || mode==2 || mode==6 || mode==8)) return;
    start=0;
    if (actor->flags&0x08000000U) {
        for (i=0;i<8;i++) if (panel->rows[i].textureNumber>=0 && panel->rows[i].state==2) {
            actor->timer=120; start=1; break;
        }
        actor->flags&=~0x08000000U;
    } else unit21Timer(actor,0x08000000U,0x04000000U);
    for (i=0;i<8;i++) {
        row=&panel->rows[i];
        if (row->textureNumber<0) continue;
        x=(s32)(panel->x+(f32)((i%4)*24));
        y=(s32)((8.0f+panel->y)+(f32)((i/4)*24));
        right=(s16)((u32)x+24U); bottom=(s16)((u32)y+24U);
        row->x=(f32)(s16)x; row->y=(f32)(s16)y;
        unit21RowColor(panel,row);
        if (row->state!=2) {
            depth=panel->depth-2.0f;
            hudDrawIconQuad((s16)x,(s16)y,(s16)right,(s16)bottom,texture,(hudIconInfo *)row,0,depth);
        } else if (start==1) {
            actor->flags|=0x04000000U;
            for (j=0;j<24;j++) unit21SpawnRow(actor,texture,1,(s16)i,(s16)j,row->textureNumber,panel->depth,1);
        }
    }
}

/* [V] The stationary child has mode 0 for its entire lifetime. F0EC only
 * reads the two scale increments in mode 1; scheduler cleanup only frees
 * this parameter block. The original copies two unwritten stack words
 * into those inactive fields. Retain the allocator's existing zero fill
 * without reading indeterminate C locals or creating a live default. */
static hudSpriteTaskWork *unit21StationaryFade(hudSpriteTaskWork *source)
{
    UnkTask *task=taskCreateAfterCurrent(lbl_803475A8,hudUpdateFadingSpriteTask);
    hudSpriteTaskWork *work=unit21NewWork(task);
    hudSpriteFadeParams *fade=fn_801E1C7C(0x10);
    ((hudSpriteTask *)task)->fade=fade;
    memset(fade,0,0x10);
    memCopy(work,source,0x60);
    fade->alpha=0.5f; fade->mode=0; fade->life=10;
    return work;
}

/* NON_MATCHING: hudUpdateZoomingIconTask - pass 1: complete typed pulse task preserves both sine calls, FMA scales and all six phases; inactive child scale increments have no readers, so their indeterminate stack copy is omitted. */
void hudUpdateZoomingIconTask(UnkTask *input)
{
    hudSpriteTask *task=(hudSpriteTask *)input;
    hudSpriteTaskWork *work=task->work;
    hudStatusActor *actor=work->sprite.source;
    hudIconRow *row=&actor->panel.rows[work->row];
    hudDrawContext context;
    hudSpriteDimensions size;
    hudTextureRectangle rectangle;
    hudSpriteTaskWork *child;
    s32 draw=0;
    s16 childDelay;
    f32 sine,angle,depth;
    switch (task->phase) {
    case 0:
        if (work->sprite.texture==0 || (u32)work->sprite.index+0x10000U==0xFFFFU) {
            actor->flags&=~0x10000000U; task->phase=4; break;
        }
        size.width=size.height=24;
        rectangle.bounds[0]=rectangle.bounds[1]=0; rectangle.bounds[2]=rectangle.bounds[3]=192;
        spriteSetRegionAndPivot(&work->sprite,&size,&rectangle,0);
        work->sprite.x=row->x+(f32)(work->sprite.boundParameters->width/2);
        work->sprite.y=row->y+(f32)(work->sprite.boundParameters->height/2);
        work->sprite.scaleX=work->sprite.scaleY=5.0f;
        work->wait=work->delay; work->alpha=1.0f; work->rotation=0.0f; work->life=20;
        task->priority=work->depth; work->sprite.z=0.0f;
        if (work->wait!=0) { task->phase=2; work->wait=(s16)(work->wait-1); break; }
        task->phase=1;
        /* fall through */
    case 1:
        actor->flags|=0x10000000U;
        angle=-(9.0f*(f32)(work->life-10)-90.0f);
        sine=njSin((s32)(182.04445f*angle));
        work->sprite.scaleX=-(4.0f*sine-5.0f);
        angle=-(9.0f*(f32)(work->life-10)-90.0f);
        sine=njSin((s32)(182.04445f*angle));
        work->sprite.scaleY=-(4.0f*sine-5.0f);
        work->life=(s16)(work->life-1);
        if (work->life<10) {
            work->rotation=0.0f; work->sprite.scaleY=work->sprite.scaleX=1.0f; task->phase=3;
        } else {
            childDelay=work->life;
            child=unit21StationaryFade(work); child->delay=childDelay;
        }
        draw=1; break;
    case 2:
        actor->flags|=0x10000000U; work->wait=(s16)(work->wait-1);
        if (work->wait<=0) task->phase=1;
        draw=1; break;
    case 3:
        actor->flags|=0x10000000U; work->life=(s16)(work->life-1);
        if (work->life<0) {
            actor->flags&=~0x10000000U; actor->flags|=0x00200000U; actor->delay=30; task->phase=4;
        }
        draw=1; break;
    case 4: task->phase=5; break;
    case 5: task->flags|=0x40; break;
    }
    if (draw==1) {
        work->sprite.x=row->x+(f32)(work->sprite.boundParameters->width/2);
        work->sprite.y=row->y+(f32)(work->sprite.boundParameters->height/2);
        drawStateInitDefault(&context);
        work->sprite.angle=(s32)(182.04445f*work->rotation);
        context.alpha=work->alpha; context.red=context.green=context.blue=1.0f;
        depth=unit21LayerDepth(work);
        if (drawStatePush(&context)!=0) {
            PANEL_TILE(work,&work->sprite.x,0,0x22,priorityToDepth(depth)); drawStatePop(0);
        }
    }
}

extern const char lbl_802D9608[],lbl_802D95D4[];
/* [V] Shipped MLD connection lists that reach this path have at most ten
 * entries; corpus details are in the ignored proof. The warning is retained
 * and no truncation or synthetic neighbor is introduced. */
/* NON_MATCHING: collisionBuildObjectSlotWithNeighbors - pass 1: typed connection lists and source lookup replace the inferred stack loop; the shipped corpus proves the 16-ID capacity, and missing-target diagnostics retain the accepted prefix. */
s16 collisionBuildObjectSlotWithNeighbors(u16 id,collisionSourceDirectory *directory)
{
    s16 result=collisionBuildObjectSlot(id,directory);
    collisionSourceObject *source=directory->objects,*found;
    collisionSourceLinks *links;
    collisionNeighborList list;
    s32 i,j,k;
    u32 target;
    if (result<0) return result;
    for (i=0;i<directory->count;i++,source++) {
        links=source->connections;
        if (links->count==0 || source->references->count==0) continue;
        list.id=(u16)source->id; list.count=(s16)links->count;
        if (list.count>16) debugPrintf(lbl_802D9608,list.id,links->count);
        j=0;
        do {
            target=links->items[j]; found=0;
            if ((u32)directory->count>target) {
                found=&directory->objects[target];
                if (found->index!=target) {
                    found=directory->objects;
                    for (k=0;k<directory->count;k++,found++) if (found->index==target) break;
                    if (k>=directory->count) found=0;
                }
            }
            if (found!=0) list.neighbors[j]=(u16)found->id;
            else {
                debugPrintf(lbl_802D95D4,list.id,target&0x7FFFFFFFU);
                list.count=(s16)j; break;
            }
            j++;
        } while (j<links->count);
        collisionSetObjectNeighbors(id,&list);
    }
    return result;
}

s32 objectFindContactAtPoint(collisionObject *object,collisionVector3 *point,collisionContact *contact)
{
    collisionGeometryKey *key=object->key;
    s32 result;
    if (key==0) return 0;
    pushObjectMatrix(object);
    switch (key->kind) {
    case 1:
        if (contact->options&1) result=collisionGroundFindFrontSideTriangleAtPointXZ(point,key->geometry,contact);
        else if (contact->options&4) result=collisionGroundFindNearestHeightTriangle(point,key->geometry,contact);
        else result=collisionGroundFindTriangleAtPointXZ(point,key->geometry,contact);
        break;
    case 2:
        if (!(contact->options&1)) result=collisionNodeTreeFindTriangleAtPointXZ(point,key->geometry,contact);
        else result=collisionNodeTreeFindFrontSideTriangleAtPointXZ(point,key->geometry,contact);
        break;
    default: result=0; break;
    }
    njPopMatrixEx();
    if (result!=0) contact->flags=(u16)collisionDecodeSurfaceFlags(contact->flags);
    return result;
}
