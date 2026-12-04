#ifndef GAME_SYSTEM_GAMEPLAY_UTILITIES_H
#define GAME_SYSTEM_GAMEPLAY_UTILITIES_H
#include "types.h"
#include "game/task.h"
#include "game/field/fscranim.h"
#include "game/system/game_state.h"
typedef struct hudDrawContext hudDrawContext;
/* [V] Load widths and strides from 8021A0BC-8021BF80; names are [I]. */
typedef struct shipStatModifier { s8 kind; u8 pad1; s16 value; } shipStatModifier;
typedef struct shipEquipmentDefinition {
    u8 pad0[0x12]; s8 kind; u8 pad13; s16 power, cost;
    s8 category, attribute; shipStatModifier modifier; u8 pad1E[6];
} shipEquipmentDefinition;
typedef struct shipAccessoryDefinition { u8 pad0[0x12]; shipStatModifier modifiers[4]; u8 pad22[6]; } shipAccessoryDefinition;
typedef struct shipCrewDefinition { u8 pad0[0x12]; shipStatModifier modifier; u8 pad16[14]; } shipCrewDefinition;
typedef struct shipDefinition {
    u8 name[17], pad11[3]; s32 baseMaxHp;
    s16 stat18, stat1A, stat1C, stat1E, stat20, stat22;
    s16 elements[6], equipment[5], accessories[3];
    s32 value, pad44, hpGrowthPerLevel;
    s16 growth4C, growth4E, growth50, growth52, growth54, growth56;
    u8 pad58[12];
} shipDefinition;
typedef struct shipEquipmentStats { s16 power, cost; s8 category, attribute; } shipEquipmentStats;
typedef struct shipDerivedStats {
    s32 maxHp; s16 stat4, stat6, stat8, elements[6], stat16, stat18, stat1A, stat1C;
    u8 pad1E[2]; s32 value; shipEquipmentStats equipment[5]; u8 pad42[2];
} shipDerivedStats;
typedef struct shipStatsStateView { u8 pad0[0x2DC]; shipDerivedStats ship; } shipStatsStateView;
typedef char shipEquipmentDefinitionSize[sizeof(shipEquipmentDefinition)==0x24?1:-1];
typedef char shipAccessoryDefinitionSize[sizeof(shipAccessoryDefinition)==0x28?1:-1];
typedef char shipDefinitionSize[sizeof(shipDefinition)==0x64?1:-1];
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
void shipSetDefinition(s32 id);
void shipReplaceEquipmentFromDefinition(s32 id);
void shipLoadDefinitionAndSpecialEquipment(s32 id);
void shipInitLevelAndEquipmentFromDefinition(s32 id);
void shipSetupById(s32 id);
void shipResetData(void);

/* [V] Registry strides 0x10/0x90 and cached indices from 802258BC-80226060. */
typedef struct collisionVector3 collisionVector3;
typedef struct collisionAngles3 collisionAngles3;
typedef struct collisionGeometryKey { void *geometry; s16 kind, index; } collisionGeometryKey;
typedef struct collisionObject {
    s32 firstKey; s16 currentKey; u16 flags; collisionGeometryKey *key;
    void *animation; f32 time; s32 state; f32 speed;
    collisionVector3 *position,*scale; collisionAngles3 *angles;
    collisionVector3 *offset; collisionAngles3 *offsetAngles;
    f32 previousPosition[3],previousScale[3]; s32 previousRotation[3];
    f32 previousOffset[3]; s32 previousOffsetAngles[3];
    s16 neighbors[16],neighborCount; u16 id;
} collisionObject;
typedef struct collisionObjectSlot {
    collisionObject *objects; collisionGeometryKey *keys;
    u16 id; s16 objectCount, keyCount; u8 padE[2];
} collisionObjectSlot;
typedef struct collisionObjectRequest {
    u8 pad0[0x24]; s16 state, flags; u16 slotId, objectId;
    s16 slotIndex, objectIndex, keyIndex, polygon;
} collisionObjectRequest;
typedef char collisionObjectSize[sizeof(collisionObject)==0x90?1:-1];
typedef char collisionObjectSlotSize[sizeof(collisionObjectSlot)==0x10?1:-1];
collisionObjectRequest * collisionContactCreate(u16 slotId, u16 objectId, s16 keyIndex);
void collisionContactInit(u16 slotId, u16 objectId, collisionObjectRequest *request);
collisionObject * collisionResolveContactObject(collisionObjectRequest *request);
collisionObject * collisionFindObjectById(u16 slotId, u16 objectId);
collisionObject * collisionSetObjectKey(u16 slotId, u16 objectId, s16 keyOffset);
s16 collisionFindObjectSlotIndex(collisionObjectSlot *slots, s16 count, u16 id);
void collisionReleaseAllObjectSlots(void);
s16 collisionReleaseObjectSlot(u16 id);
void collisionInitObjectSlots(void);
void colliderInitList(void);

/* [V] Variable-length collision shapes: box 0xC4, sphere 0x24, capsule 0x3C.
 * Collider header is 0x34, followed by count consecutive shapes. */
struct collisionVector3 { f32 x,y,z; };
struct collisionAngles3 { s32 x,y,z; };
typedef f32 collisionMatrix4[4][4];
typedef struct collisionSphere { collisionVector3 center; f32 radius; } collisionSphere;
typedef struct collisionCapsule { collisionVector3 start,end; f32 radius; } collisionCapsule;
typedef struct collisionBox { collisionVector3 vertices[8]; } collisionBox;
typedef struct collisionBoxShape { s32 kind; collisionBox original, transformed; } collisionBoxShape;
typedef struct collisionSphereShape { s32 kind; collisionSphere original, transformed; } collisionSphereShape;
typedef struct collisionCapsuleShape { s32 kind; collisionCapsule original, transformed; } collisionCapsuleShape;
typedef union collisionShape {
    s32 kind; collisionBoxShape box; collisionSphereShape sphere; collisionCapsuleShape capsule;
} collisionShape;
typedef struct collisionCollider collisionCollider;
struct collisionCollider {
    s32 (*callback)(collisionCollider *, collisionCollider *);
    void *owner; u32 context; s16 count; u16 order, mask, id;
    s16 flags, pad16; collisionVector3 *position, *scale; collisionAngles3 *angles;
    collisionVector3 *offset; collisionAngles3 *offsetAngles;
    collisionCollider *previous,*next;
};
typedef struct collisionSphereCollider {
    collisionCollider collider; collisionSphereShape shape;
    collisionVector3 position,scale; collisionAngles3 angles;
} collisionSphereCollider;
typedef struct collisionCapsuleCollider {
    collisionCollider collider; collisionCapsuleShape shape;
    collisionVector3 position,scale; collisionAngles3 angles;
} collisionCapsuleCollider;
typedef struct collisionBoxCollider {
    collisionCollider collider; collisionBoxShape shape;
    collisionVector3 position,scale; collisionAngles3 angles;
} collisionBoxCollider;
typedef struct collisionOverlapInfo {
    u8 pad0[12]; s32 firstKind; collisionShape *first; u32 firstContext;
    s32 secondKind; collisionShape *second; u32 secondContext;
} collisionOverlapInfo;
typedef char collisionColliderSize[sizeof(collisionCollider)==0x34?1:-1];
typedef char collisionSphereColliderSize[sizeof(collisionSphereCollider)==0x7C?1:-1];
typedef char collisionCapsuleColliderSize[sizeof(collisionCapsuleCollider)==0x94?1:-1];
typedef char collisionBoxColliderSize[sizeof(collisionBoxCollider)==0x11C?1:-1];
collisionCollider * colliderCreateCapsule(collisionCapsule *definition);
collisionCollider * colliderCreateSphere(collisionSphere *definition);
collisionCollider * colliderCreateBox(collisionBox *definition);
void boxSortVertices(collisionBox *);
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
collisionCollider * colliderFindHitByMaskAndNotify(u16 mask, collisionCollider *input);
collisionCollider * colliderFindNextHit(collisionCollider *input, collisionCollider *after);
collisionCollider * collisionFindFirstHit(collisionCollider *input);
collisionCollider * colliderFindOverlapById(u16 id, collisionCollider *input);
collisionCollider * colliderFindOverlapByMask(u16 mask, collisionCollider *input);
u32 collisionDecodeSurfaceFlags(u16 value);
void boxSortVertices(collisionBox *box);
void collisionObjectSampleAnimationOffset(collisionObject *object);
void collisionObjectSaveBaseTransform(collisionObject *object);
void collisionObjectSaveTransformValues(collisionObject *object);
void collisionObjectSaveTransform(collisionObject *object);
void collisionObjectCommitTransformChanges(collisionObject *object);
void collisionObjectRemapPointFromSavedTransform(collisionVector3 *output,collisionVector3 *input,collisionObject *object);
s32 collisionObjectCarryContactPoint(collisionVector3 *output,collisionVector3 *input,collisionObject *object,collisionObjectRequest *request);
s32 collisionCarryContactPoint(collisionVector3 *output,collisionVector3 *input,collisionObjectRequest *request);

typedef struct collisionNeighborList { u16 id; s16 count; u16 neighbors[16]; } collisionNeighborList;
collisionObject * collisionSetObjectNeighbors(u16 slotId,collisionNeighborList *list);

typedef struct collisionLine { collisionVector3 origin,direction; } collisionLine;
typedef struct collisionPlane { collisionVector3 point,normal; } collisionPlane;
void sphereSphereGetSeparation(collisionVector3 *output,collisionSphere *first,collisionSphere *second);
void collisionSphereCapsuleSeparation(collisionVector3 *output,collisionSphere *sphere,collisionCapsule *capsule);
void collisionCapsuleVsCapsuleSeparation(collisionVector3 *output,collisionCapsule *first,collisionCapsule *second);
void capsuleBoxSeparation(collisionVector3 *output,collisionCapsule *capsule,collisionBox *box);
void sphereBoxSeparation(collisionVector3 *output,collisionSphere *sphere,collisionBox *box);
void boxShapeSeparation(collisionVector3 *output,collisionBox *box,collisionShape *shape);
void shapeComputeSeparation(collisionVector3 *output,collisionShape *first,collisionShape *second);

typedef struct collisionContact {
    collisionVector3 vertices[3]; u16 flags, reserved26, slotId,objectId;
    s16 slotIndex,objectIndex; u16 options; s16 polygon;
} collisionContact;
typedef struct collisionFloorCeilingSample {
    collisionVector3 position; f32 ceiling,floor; s16 ceilingValid,floorValid;
    u16 ceilingFlags,floorFlags,ceilingSlot,ceilingObject,floorSlot,floorObject;
} collisionFloorCeilingSample;
typedef struct collisionFloorProbe {
    collisionVector3 position; f32 height; s16 valid;
    u16 flags,slotId,objectId;
} collisionFloorProbe;
typedef struct collisionSegment { collisionVector3 start,end; } collisionSegment;
typedef char collisionContactSize[sizeof(collisionContact)==0x34?1:-1];
typedef char collisionFloorCeilingSampleSize[sizeof(collisionFloorCeilingSample)==0x24?1:-1];
typedef char collisionFloorProbeSize[sizeof(collisionFloorProbe)==0x18?1:-1];
s32 objectFindContactAtPoint(collisionObject *object,collisionVector3 *point,collisionContact *contact);
s32 collisionTestSegmentAgainstObject(collisionVector3 *output,collisionContact *contact,collisionSegment *segment,collisionObject *object);
void collisionSlotQueryFloorCeiling(collisionObjectSlot *slot,collisionFloorCeilingSample *samples,s32 count);
void collisionSlotProbeFloorHeights(collisionObjectSlot *slot,collisionFloorProbe *samples,s32 count);
s32 collisionQueryFloorCeilingSamples(u16 id,collisionFloorCeilingSample *samples,s32 count);
s32 collisionProbeSurfaceHeights(u16 id,collisionFloorProbe *samples,s32 count);
s32 collisionSlotFindNearestSegmentHit(collisionVector3 *output,collisionContact *contact,collisionSegment *segment,collisionObjectSlot *slot);
s32 collisionSlotCastSegmentFromContact(collisionVector3 *output,collisionContact *contact,collisionSegment *segment,collisionObjectSlot *slot);
s32 collisionSlotFindSurfaceContact(collisionObjectSlot *,collisionVector3 *,collisionContact *);
s32 collisionSlotSnapPointToSurface(collisionObjectSlot *slot,collisionVector3 *point,collisionContact *contact);
s32 collisionSnapPointToSurface(collisionVector3 *point,collisionContact *contact);

typedef struct hudTextureEntry { const char *name; u32 words[2]; } hudTextureEntry;
typedef struct hudTextureList { hudTextureEntry *entries; u32 count; } hudTextureList;
typedef struct hudSpriteTile {
    s16 width,height,pivotX,pivotY,rectangle[4],index,zero;
} hudSpriteTile;
/* [V] From x on this is the record spriteDrawTile draws (x, y, z, scales, angle, texture list, tile):
 * that function is given state+0xC, and hudSpriteTile is its 0x14-byte tile. */
typedef struct hudSpriteState {
    void *source; hudTextureList *texture; s32 index;
    f32 x,y,z,scaleX,scaleY; s32 angle;
    hudTextureList *boundTexture; hudSpriteTile *boundParameters;
    hudSpriteTile parameters;
} hudSpriteState;
typedef struct hudSpriteDimensions { s16 width,height; } hudSpriteDimensions;
typedef struct hudTextureRectangle { s16 bounds[4]; } hudTextureRectangle;
s32 textureSelectClampedIndex(hudTextureList *texture,u16 index);
s32 texFindIndexByNamePrefix(hudTextureList *texture,const char *name);
extern const f32 hudRedTintRed,hudTintLowChannel,hudTintHighChannel,hudBlueTintRed,hudBlueTintGreen,hudTintFullChannel;
hudDrawContext * hudSetDrawContextTint(hudDrawContext *state,s16 tint,f32 alpha);
hudSpriteState * spriteSetRegionAndPivot(hudSpriteState *state,hudSpriteDimensions *size,hudTextureRectangle *rectangle,s16 mode);
UnkTaskCallback hudGetSpriteTaskCallback(s16 index);

typedef struct collisionModelNodeView {
    u32 flags; void *asset; collisionVector3 position; collisionAngles3 angles; collisionVector3 scale;
    struct collisionModelNodeView *previous,*next;
} collisionModelNodeView;
typedef struct collisionModelView { u8 pad0[8]; collisionModelNodeView root; } collisionModelView;
typedef struct collisionModelResourceView { u32 tag; void *data; } collisionModelResourceView;
typedef struct collisionSceneObjectView {
    u32 tag,context; u8 pad8[12]; collisionModelResourceView *resource; u8 pad18[12];
    char name[32]; collisionVector3 position; collisionAngles3 angles; collisionVector3 scale;
} collisionSceneObjectView;
typedef struct collisionActorView {
    u8 pad0[0x38]; collisionVector3 position; collisionAngles3 angles; collisionVector3 scale;
    u8 pad5C[0x88]; collisionModelView *model; u8 padE8[0xD4]; collisionCollider *collider;
} collisionActorView;
collisionCollider * colliderCreateForObject(collisionSceneObjectView *scene,collisionActorView *actor);
void drawRectCornerColors(s16 left,s16 top,s16 right,s16 bottom,const u32 *colors,f32 depth);
void hudDrawFilledRect(s16 left,s16 top,s16 right,s16 bottom,u32 color,f32 depth);

typedef struct collisionSourceResource { u32 tag; s32 index; u32 word8,wordC; u8 payload[1]; } collisionSourceResource;
typedef struct collisionSourceLinks { s32 count; u32 items[1]; } collisionSourceLinks;
typedef struct collisionSourceReferences { s32 count; collisionSourceResource *items[1]; } collisionSourceReferences;
typedef struct collisionSourceObject {
    u32 index,id; collisionSourceLinks *connections; u8 padC[12];
    collisionSourceReferences *references; u8 pad1C[0x28];
    collisionVector3 position,angles,scale;
} collisionSourceObject;
typedef struct collisionSourceDirectory { s32 count; collisionSourceObject *objects; } collisionSourceDirectory;
typedef char collisionSourceObjectSize[sizeof(collisionSourceObject)==0x68?1:-1];
s32 sourceIsReferencedEarlier(collisionSourceObject *source,void *needle,s32 objectCount,s32 itemCount);
s32 collisionCastSegment(collisionVector3 *output,collisionVector3 *start,collisionVector3 *end,collisionContact *contact);
s32 collisionSegmentHitNeighborObjects(collisionVector3 *output,collisionVector3 *start,collisionVector3 *end,collisionContact *contact);

/* [V] State copy/init spans ten words; only words 7/8 are edited here. */
struct hudDrawContext {
    u32 flags; s32 texture; u32 word8; f32 alpha,red,green,blue;
    s32 blendSource,blendDestination; u32 word24;
};
typedef struct hudTexturedVertex { f32 x,y,z,u,v; u32 color; } hudTexturedVertex;
typedef struct hudIconInfo { u32 color; u8 pad4[0x16]; s16 textureNumber; } hudIconInfo;
typedef struct hudStatusFlagsView { u8 pad0[0x1C]; u32 flags; } hudStatusFlagsView;
void hudDrawTextureStrips(s16 left,s16 top,hudTextureList *texture,u16 index,s32 blend,u32 alpha,f32 depth);
void hudDrawNumberSideMarker(s16 left,s32 top,s16 variant,hudTextureList *texture,s32 blend,u32 alpha,f32 depth);
void hudDrawIconQuad(s16 left,s16 top,s16 right,s16 bottom,hudTextureList *texture,hudIconInfo *info,s32 blend,f32 depth);
void hudBuildStatusCornerColors(u32 *output,s16 index,s16 phase,u32 alpha);

/* [V] UI row stride 0x24; panel +0x78 and task work 0x60, from
 * 8021C62C and the five task callbacks. Names are [I]. */
typedef struct hudIconRow {
    u32 color; f32 x,y; u8 padC[14]; s16 textureNumber,field1C,state,field20;
    u8 alpha,pad23;
} hudIconRow;
typedef struct hudStatusPanel {
    char text[16]; f32 x,y,textX,textY; hudTextureList *texture;
    hudIconRow rows[8]; u8 pad144[0x28]; f32 fill,depth;
    s16 textureIndex,tint; u8 alpha,pad179[3];
} hudStatusPanel;
typedef struct hudStatusActor {
    u32 flags; u8 pad4[12]; s16 index,kind; u8 pad14[0x2E]; s16 timer;
    u8 pad44[6]; s16 mode; u8 pad4C[0x2C]; hudStatusPanel panel;
    UnkTask *task; s16 field1F8,phase,delay,field1FE; u32 field200;
} hudStatusActor;
typedef struct hudSpriteTaskWork {
    hudSpriteState sprite; f32 alpha,rotation,depth;
    s16 field4C,delay,wait,digit,row,field56,field58,field5A,life,tint;
} hudSpriteTaskWork;
typedef struct hudSpriteFadeParams { f32 scaleX,scaleY,alpha; s16 mode,life; } hudSpriteFadeParams;
typedef struct hudSpriteTask {
    UnkTaskCallback callback; UnkTask *next,*parent; u8 padC[4];
    u32 workSize; s32 inherited; u8 flags,phase,pad1A,level; u8 pad1C[4];
    f32 priority; hudSpriteTaskWork *work; hudSpriteFadeParams *fade; u8 pad2C[0x14];
} hudSpriteTask;
typedef char hudIconRowSize[sizeof(hudIconRow)==0x24?1:-1];
typedef char hudStatusPanelSize[sizeof(hudStatusPanel)==0x17C?1:-1];
typedef char hudStatusActorSize[sizeof(hudStatusActor)==0x204?1:-1];
typedef char hudSpriteTaskWorkSize[sizeof(hudSpriteTaskWork)==0x60?1:-1];
typedef char hudSpriteTaskSize[sizeof(hudSpriteTask)==0x40?1:-1];
void hudSpawnNumberDigitTasks(hudStatusActor *,hudTextureList *,s32,s16,s16,f32);
void drawZeroPaddedNumber(hudTextureList *,s16,s16,s32,s16,s16,u32,f32);
void buildCyclingPaletteColors(u32 *,s16,u32);
void hudDrawGaugeBar(hudStatusPanel *,hudTextureList *);
void hudDrawStatusPanel(hudStatusActor *,hudTextureList *,s16);
void hudUpdateFadingSpriteTask(UnkTask *);
void hudUpdateBouncingDigitTask(UnkTask *);
void hudUpdatePulsingIconTask(UnkTask *);
void hudUpdateDissolvingIconStripTask(UnkTask *);
void hudUpdateZoomingIconTask(UnkTask *);
s16 collisionBuildObjectSlot(u16,collisionSourceDirectory *);
s16 collisionBuildObjectSlotWithNeighbors(u16,collisionSourceDirectory *);

#endif
