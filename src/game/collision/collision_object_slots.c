#include "game/collision/collision_object_slots.h"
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
s32 shipCrewIsValidId(s32 value);
s32 shipIsValidEquipmentId(s32 value);
s32 shipIsValidId(s32 value);

s32 shipCrewGetModifierValue(s32 entry, s32 kind);

s32 shipCrewBuildActiveRoster(s8 *roster);

s32 shipSumModifierValueByKind(ShipRecord *ship, s8 *roster, s32 kind);
s32 shipGetEquipmentAttribute(ShipRecord *ship, s8 *roster, shipEquipmentDefinition *item);
s32 shipGetEquipmentCategory(ShipRecord *ship, s8 *roster, shipEquipmentDefinition *item);

s32 shipCalcEquipmentCost(ShipRecord *ship, s8 *roster, shipEquipmentDefinition *item);

s32 shipCalcEquipmentPower(ShipRecord *ship, s8 *roster, shipEquipmentDefinition *item);

s32 shipCalcValue(ShipRecord *ship, s8 *roster);

s32 fn_8021A83C(ShipRecord *ship, s8 *roster);

s32 fn_8021A880(ShipRecord *ship, s8 *roster);

s32 fn_8021A940(ShipRecord *ship, s8 *roster);

s32 fn_8021A9C4(ShipRecord *ship, s8 *roster);

s32 fn_8021AB60(ShipRecord *ship, s8 *roster);

s32 fn_8021AC20(ShipRecord *ship, s8 *roster);

s32 fn_8021ACE0(ShipRecord *ship, s8 *roster);

s32 shipCalcMaxHp(ShipRecord *ship, s8 *roster);

s32 shipCalcElementStat(ShipRecord *ship, s8 *roster, s32 element);

void shipFillEquipmentSlotStats(shipEquipmentStats *output, ShipRecord *ship, s8 *roster, s32 slot);

void shipFillStats(shipDerivedStats *output, ShipRecord *ship, s8 *roster);

void shipFillStatsWithActiveCrew(shipDerivedStats *output, ShipRecord *ship);

void shipRecalcStats(void);

void shipRestoreHpToMaximum(void);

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

void shipSetDefinition(s32 id);

void shipReplaceEquipmentFromDefinition(s32 id);

void shipLoadDefinitionAndSpecialEquipment(s32 id);

void shipInitLevelAndEquipmentFromDefinition(s32 id);

void shipSetupById(s32 id);

void shipResetData(void);

extern collisionObjectSlot lbl_803154B0[8];
extern collisionObjectSlot *lbl_8034752C;
extern s16 lbl_80347528, lbl_8034752A;
extern s32 lbl_803474C0, lbl_803474C4;
extern void *fn_801E1C7C(u32);
extern void memFree(void *);
static inline s16 findObject(collisionObjectSlot *slot, u16 objectId)
{
    s32 objectIndex;
    for (objectIndex = 0; objectIndex < slot->objectCount; objectIndex++) {
        if (slot->objects[objectIndex].id == objectId) return (s16)objectIndex;
    }
    return -1;
}

collisionObjectRequest * collisionContactCreate(u16 slotId, u16 objectId, s16 queryOptions)
{
    collisionObjectRequest *contact = fn_801E1C7C(0x34);
    if (contact != 0) {
        contact->state = contact->flags = 0;
        contact->objectId = objectId; contact->slotId = slotId;
        contact->slotIndex = contact->objectIndex = -1;
        contact->keyIndex = queryOptions;
    }
    return contact;
}

void collisionContactInit(u16 slotId, u16 objectId, collisionObjectRequest *contact)
{
    contact->state = contact->flags = 0;
    contact->objectId = objectId; contact->slotId = slotId;
    contact->slotIndex = contact->objectIndex = -1;
    contact->keyIndex = 0;
}

/* NON_MATCHING: collisionResolveContactObject - pass 1: typed search replaces repeated loops; cached object-ID mismatch retains cache state. */
collisionObject * collisionResolveContactObject(collisionObjectRequest *contact)
{
    collisionObjectSlot *slots = lbl_8034752C;
    collisionObjectSlot *slot;
    s16 slotIndex, objectIndex; s32 slotNumber;
    if (contact->slotIndex >= 0) {
        slot = &slots[contact->slotIndex];
        if (slot->objects == 0 || slot->id != contact->slotId) {
            contact->slotIndex = -1;
            return 0;
        }
        if (contact->objectIndex >= 0) {
            collisionObject *object = &slot->objects[contact->objectIndex];
            return object->id == contact->objectId ? object : 0;
        }
        objectIndex = findObject(slot, contact->objectId);
        if (objectIndex < 0) return 0;
        contact->objectIndex = objectIndex;
        return &slot->objects[objectIndex];
    }
    if (contact->slotId != 0xFFFF) {
        slotIndex = collisionFindObjectSlotIndex(slots, lbl_8034752A, contact->slotId);
        if (slotIndex < 0) return 0;
        slot = &slots[slotIndex]; objectIndex = findObject(slot, contact->objectId);
        if (objectIndex < 0) return 0;
        contact->slotIndex = slotIndex; contact->objectIndex = objectIndex;
        return &slot->objects[objectIndex];
    }
    for (slotNumber = 0; slotNumber < lbl_8034752A; slotNumber++) {
        slot = &slots[slotNumber];
        if (slot->objects != 0) {
            objectIndex = findObject(slot, contact->objectId);
            if (objectIndex >= 0) {
                contact->slotId = slot->id;
                contact->slotIndex = (s16)slotNumber; contact->objectIndex = objectIndex;
                return &slot->objects[objectIndex];
            }
        }
    }
    return 0;
}

/* NON_MATCHING: collisionFindObjectById - pass 1: typed registry and shared search replace two pointer induction loops. */
collisionObject * collisionFindObjectById(u16 slotId, u16 objectId)
{
    collisionObjectSlot *slot = lbl_8034752C;
    s16 slotIndex, objectIndex; s32 slotNumber;
    if (slotId != 0xFFFF) {
        slotIndex = collisionFindObjectSlotIndex(slot, lbl_8034752A, slotId);
        if (slotIndex < 0) return 0;
        slot += slotIndex; objectIndex = findObject(slot, objectId);
        if (objectIndex >= 0) return &slot->objects[objectIndex];
        return 0;
    }
    for (slotNumber = 0; slotNumber < lbl_8034752A; slotNumber++, slot++) {
        if (slot->objects != 0) {
            objectIndex = findObject(slot, objectId);
            if (objectIndex >= 0) return &slot->objects[objectIndex];
        }
    }
    return 0;
}

/* NON_MATCHING: collisionSetObjectKey - pass 1: typed search consolidates branches; full wrapped key is compared and indexed before narrowing. */
collisionObject * collisionSetObjectKey(u16 slotId, u16 objectId, s16 keyOffset)
{
    collisionObjectSlot *slot = lbl_8034752C;
    collisionObject *object = 0;
    s16 slotIndex, objectIndex; s32 slotNumber, keyIndex;
    if (slotId != 0xFFFF) {
        slotIndex = collisionFindObjectSlotIndex(slot, lbl_8034752A, slotId);
        if (slotIndex >= 0) {
            slot += slotIndex; objectIndex = findObject(slot, objectId);
            if (objectIndex >= 0) object = &slot->objects[objectIndex];
        }
    } else {
        for (slotNumber = 0; slotNumber < lbl_8034752A; slotNumber++, slot++) {
            if (slot->objects != 0) {
                objectIndex = findObject(slot, objectId);
                if (objectIndex >= 0) { object = &slot->objects[objectIndex]; break; }
            }
        }
    }
    if (object != 0) {
        if (keyOffset >= 0) {
            keyIndex = (s32)((u32)object->firstKey + (u32)(s32)keyOffset);
            if (keyIndex < slot->keyCount) {
                object->currentKey = (s16)keyIndex; object->key = &slot->keys[keyIndex];
            } else object = 0;
        } else { object->currentKey = -1; object->key = 0; }
    }
    return object;
}

#pragma dont_inline on
s16 collisionFindObjectSlotIndex(collisionObjectSlot *slots, s16 slotCount, u16 slotId)
{
    collisionObjectSlot *slot;
    s32 slotIndex;
    if (slotId != 0xFFFF) {
        for (slotIndex = 0; slotIndex < slotCount; slotIndex++) {
            slot = &slots[slotIndex];
            if (slot->objects != 0 && slot->id == slotId) return (s16)slotIndex;
        }
    } else {
        for (slotIndex = 0; slotIndex < slotCount; slotIndex++) if (slots[slotIndex].objects != 0) return (s16)slotIndex;
    }
    return -1;
}
#pragma dont_inline off

void collisionReleaseAllObjectSlots(void)
{
    s32 slotIndex;
    for (slotIndex = 0; slotIndex < lbl_8034752A; slotIndex++) {
        collisionObjectSlot *slot = &lbl_8034752C[slotIndex];
        if (lbl_8034752C[slotIndex].objects != 0) {
            memFree(slot->keys); slot->objects = 0; slot->id = 0xFFFF;
        }
    }
    lbl_80347528 = 0;
}

s16 collisionReleaseObjectSlot(u16 slotId)
{
    collisionObjectSlot *slot;
    s16 slotIndex = collisionFindObjectSlotIndex(lbl_8034752C, lbl_8034752A, slotId);
    if (slotIndex >= 0) {
        slot = &lbl_8034752C[slotIndex];
        memFree(slot->keys); slot->objects = 0; slot->id = 0xFFFF;
        lbl_80347528 = (s16)(lbl_80347528 - 1);
    }
    return slotIndex;
}

/* NON_MATCHING: collisionInitObjectSlots - pass 1: typed registry clear replaces byte induction. */
void collisionInitObjectSlots(void)
{
    s32 slotIndex;
    lbl_803474C4 = 0; lbl_803474C0 = 0;
    lbl_8034752C = lbl_803154B0; lbl_8034752A = 8;
    for (slotIndex = 0; slotIndex < lbl_8034752A; slotIndex++) {
        lbl_8034752C[slotIndex].objects = 0; lbl_8034752C[slotIndex].id = 0xFFFF;
    }
    lbl_80347528 = 0;
    colliderInitList();
}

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

collisionCollider * colliderCreateCapsule(collisionCapsule *definition);

collisionCollider * colliderCreateSphere(collisionSphere *definition);

collisionCollider * colliderCreateBox(collisionBox *definition);

collisionShape * collTestCapsuleAgainstShape(collisionCapsule *input, collisionShape *shape);

collisionShape * collisionTestSphereVsShape(collisionSphere *input, collisionShape *shape);

collisionShape * collisionTestBoxAgainstShape(collisionBox *input, collisionShape *shape);

collisionShape * colliderTransformShape(collisionMatrix4 *matrix, collisionVector3 *scale, collisionShape *shape);

void colliderUpdateWorldShapes(collisionCollider *collider);

void colliderInitList(void);

void colliderDestroy(collisionCollider *collider);

void colliderListRemove(collisionCollider *collider);

void colliderListInsert(collisionCollider *collider);

s32 colliderTestOverlap(collisionCollider *first, collisionCollider *second);

static inline void notifyCollision(collisionCollider *first,collisionCollider *second)
{
    if (first->callback==0 || first->callback(first,second)!=0) first->flags=(s16)(first->flags|0x4000);
    if (second->callback==0 || second->callback(second,first)!=0) second->flags=(s16)(second->flags|0x4000);
}

collisionCollider * colliderFindHitByMaskAndNotify(u16 mask, collisionCollider *input);

collisionCollider * colliderFindNextHit(collisionCollider *input, collisionCollider *after);

collisionCollider * collisionFindFirstHit(collisionCollider *input);

collisionCollider * colliderFindOverlapById(u16 id, collisionCollider *input);

collisionCollider * colliderFindOverlapByMask(u16 mask, collisionCollider *input);

u32 collisionDecodeSurfaceFlags(u16 value);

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

void boxSortVertices(collisionBox *box);

void collisionObjectSampleAnimationOffset(collisionObject *object);

void collisionObjectSaveBaseTransform(collisionObject *object);

void collisionObjectSaveTransformValues(collisionObject *object);

void collisionObjectSaveTransform(collisionObject *object);

void collisionObjectCommitTransformChanges(collisionObject *object);

void collisionObjectRemapPointFromSavedTransform(collisionVector3 *output,collisionVector3 *input,collisionObject *object);

s32 collisionObjectCarryContactPoint(collisionVector3 *output,collisionVector3 *input,collisionObject *object,collisionObjectRequest *request);

s32 collisionCarryContactPoint(collisionVector3 *output,collisionVector3 *input,collisionObjectRequest *request);

collisionObject * collisionSetObjectNeighbors(u16 slotId,collisionNeighborList *list);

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

void sphereSphereGetSeparation(collisionVector3 *output,collisionSphere *first,collisionSphere *second);

void collisionSphereCapsuleSeparation(collisionVector3 *output,collisionSphere *sphere,collisionCapsule *capsule);

void collisionCapsuleVsCapsuleSeparation(collisionVector3 *output,collisionCapsule *first,collisionCapsule *second);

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

void capsuleBoxSeparation(collisionVector3 *output,collisionCapsule *capsule,collisionBox *box);

void sphereBoxSeparation(collisionVector3 *output,collisionSphere *sphere,collisionBox *box);

void boxShapeSeparation(collisionVector3 *output,collisionBox *box,collisionShape *shape);

void shapeComputeSeparation(collisionVector3 *output,collisionShape *first,collisionShape *second);

extern s32 segmentIntersectNodeTree(collisionVector3 *,collisionSegment *,void *,collisionContact *);
extern s32 collisionNodeTreeFindFrontSideTriangleAtPointXZ(collisionVector3 *,void *,collisionContact *);
extern s32 collisionNodeTreeFindTriangleAtPointXZ(collisionVector3 *,void *,collisionContact *);
extern s32 collisionGroundFindNearestHeightTriangle(collisionVector3 *,void *,collisionContact *);
extern s32 collisionGroundFindFrontSideTriangleAtPointXZ(collisionVector3 *,void *,collisionContact *);
extern s32 collisionGroundFindTriangleAtPointXZ(collisionVector3 *,void *,collisionContact *);
extern s32 triangleSolvePlaneHeightAtXZ(collisionContact *,f32 *,f32,f32);

s32 objectFindContactAtPoint(collisionObject *object,collisionVector3 *point,collisionContact *contact);

s32 collisionTestSegmentAgainstObject(collisionVector3 *output,collisionContact *contact,collisionSegment *segment,collisionObject *object);

void collisionSlotQueryFloorCeiling(collisionObjectSlot *slot,collisionFloorCeilingSample *samples,s32 count);

void collisionSlotProbeFloorHeights(collisionObjectSlot *slot,collisionFloorProbe *samples,s32 count);

s32 collisionQueryFloorCeilingSamples(u16 id,collisionFloorCeilingSample *samples,s32 count);

s32 collisionProbeSurfaceHeights(u16 id,collisionFloorProbe *samples,s32 count);

s32 collisionSlotFindNearestSegmentHit(collisionVector3 *output,collisionContact *contact,collisionSegment *segment,collisionObjectSlot *slot);

s32 collisionSlotCastSegmentFromContact(collisionVector3 *output,collisionContact *contact,collisionSegment *segment,collisionObjectSlot *slot);

s32 collisionSlotSnapPointToSurface(collisionObjectSlot *slot,collisionVector3 *point,collisionContact *contact);

s32 collisionSnapPointToSurface(collisionVector3 *point,collisionContact *contact);

extern u32 strlen(const char *);
extern s32 fn_80298FE4(s32);
extern UnkTaskCallback const lbl_802F89A8[];

s32 textureSelectClampedIndex(hudTextureList *texture,u16 index);

s32 texFindIndexByNamePrefix(hudTextureList *texture,const char *name);

hudDrawContext * hudSetDrawContextTint(hudDrawContext *state,s16 tint,f32 alpha);

hudSpriteState * spriteSetRegionAndPivot(hudSpriteState *state,hudSpriteDimensions *size,hudTextureRectangle *rectangle,s16 mode);

UnkTaskCallback hudGetSpriteTaskCallback(s16 index);

extern u32 collisionLookupObjectCode(const char *);
extern collisionCollider *colliderBuildFromModelTree(collisionModelNodeView *);
extern collisionModelView *mldGetModelChunk(void *);

collisionCollider * colliderCreateForObject(collisionSceneObjectView *scene,collisionActorView *actor);

extern f32 priorityToDepth(f32);
extern void drawScreenQuadStrip(fscranimQuadBuffer *,s32,s32,f32);

void drawRectCornerColors(s16 left,s16 top,s16 right,s16 bottom,const u32 *colors,f32 depth);

void hudDrawFilledRect(s16 left,s16 top,s16 right,s16 bottom,u32 color,f32 depth);

s32 sourceIsReferencedEarlier(collisionSourceObject *source,void *needle,s32 objectCount,s32 itemCount);

s32 collisionCastSegment(collisionVector3 *output,collisionVector3 *start,collisionVector3 *end,collisionContact *contact);

s32 collisionSegmentHitNeighborObjects(collisionVector3 *output,collisionVector3 *start,collisionVector3 *end,collisionContact *contact);

/* [V] Split81 assigns no data here; all named numeric objects stay external. */
#pragma section sconst_type ".sdata2" ".sbss2"
#define UNIT21_SDATA2 __declspec(section ".sdata2")
extern const f64 lbl_8034C458;
extern const f64 lbl_8034C460;
extern const f64 lbl_8034C468;
extern const f32 lbl_8034C470;
extern const f32 lbl_8034C474;
extern const f64 lbl_8034C478;
extern const f32 lbl_8034C480;
extern const f32 lbl_8034C484;
extern const f32 lbl_8034C488;
extern const f32 lbl_8034C48C;
extern const f32 lbl_8034C490;
extern const f32 lbl_8034C494;
extern const f32 lbl_8034C498;
extern const f32 lbl_8034C49C;
extern const f32 lbl_8034C4A0;
extern const f32 lbl_8034C4A4;
extern const f32 lbl_8034C4A8;
extern const f32 lbl_8034C4AC;
extern const f32 lbl_8034C4B0;
extern const f32 lbl_8034C4B4;
extern const f32 lbl_8034C4B8;
extern const f32 lbl_8034C4BC;
extern const f32 lbl_8034C4C0;
extern const f32 lbl_8034C4C4;
extern const f32 lbl_8034C4C8;
extern const f32 lbl_8034C4CC;
extern const f32 lbl_8034C4D0;
extern const f32 lbl_8034C4D4;
extern const f32 lbl_8034C4D8;
extern const f32 lbl_8034C4DC;
extern const f32 lbl_8034C4E0;
extern const f32 lbl_8034C4E4;
extern const f32 lbl_8034C4E8;
extern const f32 lbl_8034C4EC;
extern const f32 lbl_8034C4F0;
extern const f32 lbl_8034C4F4;
extern const f32 lbl_8034C4F8;
extern const f32 lbl_8034C4FC;
extern const f32 lbl_8034C500;
extern const f32 lbl_8034C504;
extern const f32 lbl_8034C508;
extern const f32 lbl_8034C50C;
extern const f32 lbl_8034C510;
extern const f32 lbl_8034C514;
extern const f32 lbl_8034C518;
extern const f32 lbl_8034C51C;
extern const f32 hudRedTintRed;
extern const f32 hudTintLowChannel;
extern const f32 hudTintHighChannel;
extern const f32 hudBlueTintRed;
extern const f32 hudBlueTintGreen;
extern const f32 hudTintFullChannel;
extern const f32 lbl_8034C538;
extern const f32 lbl_8034C53C;
extern const f32 lbl_8034C540;
UNIT21_SDATA2 static const f32 unit21PoolAlignment = 0.0f;
extern const f64 lbl_8034C548;
extern const f64 lbl_8034C550;
extern const f32 lbl_8034C558;
extern const f32 lbl_8034C55C;
extern const f32 lbl_8034C560;
extern const f32 lbl_8034C564;
extern const f32 lbl_8034C568;
extern const f32 lbl_8034C56C;
extern const f32 lbl_8034C570;
extern const f32 lbl_8034C574;
extern const f32 lbl_8034C578;
extern const f32 lbl_8034C57C;
extern const f32 lbl_8034C580;
extern const f32 lbl_8034C584;
extern const f32 lbl_8034C588[2];
extern const f32 lbl_8034C590;
extern const f32 lbl_8034C594;
extern const f32 lbl_8034C598;
extern const f32 lbl_8034C59C;
extern const f32 lbl_8034C5A0;
extern const f32 lbl_8034C5A4;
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

void hudDrawTextureStrips(s16 left,s16 top,hudTextureList *texture,u16 index,s32 blend,u32 alpha,f32 depth);

void hudDrawNumberSideMarker(s16 left,s32 top,s16 variant,hudTextureList *texture,s32 blend,u32 alpha,f32 depth);

void hudDrawIconQuad(s16 left,s16 top,s16 right,s16 bottom,hudTextureList *texture,hudIconInfo *info,s32 blend,f32 depth);

void hudBuildStatusCornerColors(u32 *output,s16 index,s16 phase,u32 alpha);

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

/* [V] Gekko fctiwz low-word results: NaN/negative overflow -> INT_MIN,
 * positive overflow -> INT_MAX. The only C cast is in its representable
 * truncated range. See the ignored proof for the architecture reference. */
static s32 unit21Truncate(f64 value)
{
    if (!(value>=-2147483648.0)) return (-2147483647-1);
    if (value>=2147483648.0) return 2147483647;
    return (s32)value;
}

static hudSpriteTaskWork *unit21NewWork(UnkTask *task)
{
    task->unk24=fn_801E1C7C(0x60);
    memset(task->unk24,0,0x60);
    return task->unk24;
}

/* [V] Both callers' text is produced by signed-word decimal formatting:
 * length <=11, hence exponent <=10. The wrapped positive divisors are
 * nonzero and never -1, even for INT_MIN numerators. */
void hudSpawnNumberDigitTasks(hudStatusActor *actor,hudTextureList *texture,s32 value,s16 count,s16 tint,f32 depth);

extern const u32 lbl_802D95A0[4];
void drawZeroPaddedNumber(hudTextureList *texture,s16 left,s16 top,s32 value,s16 count,s16 tint,u32 alpha,f32 depth);

extern const u8 lbl_802D9594[12];
void buildCyclingPaletteColors(u32 *output,s16 phase,u32 alpha);

static f32 unit21LayerDepth(hudSpriteTaskWork *work)
{
    return (f32)(-(0.001*(f64)work->delay-(f64)(0.01f+work->depth)));
}

void hudUpdateFadingSpriteTask(UnkTask *input);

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

void hudUpdateBouncingDigitTask(UnkTask *input);

void hudUpdatePulsingIconTask(UnkTask *input);

void hudUpdateDissolvingIconStripTask(UnkTask *input);

extern s16 mldGetResourceType(collisionSourceResource *);
extern s32 mldGetResourceIndex(collisionSourceResource *);
extern void debugPrintf(const char *,...);
extern const char lbl_802D95EC[];

s16 collisionBuildObjectSlot(u16 id,collisionSourceDirectory *directory);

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

void hudDrawGaugeBar(hudStatusPanel *panel,hudTextureList *texture);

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
    row->color=((u32)unit21Truncate((f32)floor((f32)row->alpha*((f32)panel->alpha/lbl_8034C444)))<<24)|0xFFFFFFU;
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

void hudDrawStatusPanel(hudStatusActor *actor,hudTextureList *texture,s16 mode);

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

void hudUpdateZoomingIconTask(UnkTask *input);

extern const char lbl_802D9608[],lbl_802D95D4[];
/* [V] Shipped MLD connection lists that reach this path have at most ten
 * entries; corpus details are in the ignored proof. The warning is retained
 * and no truncation or synthetic neighbor is introduced. */
s16 collisionBuildObjectSlotWithNeighbors(u16 id,collisionSourceDirectory *directory);
