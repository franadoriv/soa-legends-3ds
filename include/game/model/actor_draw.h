#ifndef GAME_MODEL_ACTOR_DRAW_H
#define GAME_MODEL_ACTOR_DRAW_H

#include "types.h"
#include "game/system/character_record.h"
#include "game/system/game_state.h"

/* [V] Field widths and array strides below are from GEAE8P loads/stores in
 * itemGetEffectValueByKind, inventoryGetItemCount..inventoryCompareEntriesBySortA. Names describe access roles only. */
typedef struct ItemEffect {
    s8 kind;
    u8 reserved;
    s16 value;
} ItemEffect;

typedef struct WeaponRecord {
    u8 prefix[0x11];
    s8 owner;
    u8 queryByte;
    u8 sortA;
    u8 sortB;
    u8 reserved15;
    u16 value;
    s16 base18;
    s16 base1A;
    ItemEffect effect;
} WeaponRecord;

typedef struct EquipmentRecord {
    u8 prefix[0x11];
    s8 owner;
    u8 queryByte;
    u8 sortA;
    u8 sortB;
    u8 reserved15;
    u16 value;
    ItemEffect effects[4];
} EquipmentRecord;

typedef struct UsableItemRecord {
    u8 prefix[0x11];
    u8 flags;
    s8 effect;
    u8 magnitude;
    s8 consume;
    u8 queryByte;
    u8 sortA;
    u8 sortB;
    u16 value;
    u8 reserved1A[2];
    s16 amount;
    u8 reserved1E[6];
} UsableItemRecord;

typedef struct KeyItemRecord {
    u8 prefix[0x11];
    u8 queryByte;
    u8 sortA;
    u8 sortB;
    u16 value;
} KeyItemRecord;

typedef struct ShipWeaponRecord {
    u8 prefix[0x11];
    s8 owner;
    u8 kind;
    u8 reserved13;
    s16 base14;
    s16 base16;
    u8 reserved18[2];
    ItemEffect effect;
    u16 value;
    u8 queryByte;
    u8 sortA;
    u8 sortB;
    u8 tail;
} ShipWeaponRecord;

typedef struct ShipAccessoryRecord {
    u8 prefix[0x11];
    s8 owner;
    ItemEffect effects[4];
    u16 value;
    u8 queryByte;
    u8 sortA;
    u8 sortB;
    u8 tail;
} ShipAccessoryRecord;

typedef struct ShipItemRecord {
    u8 prefix[0x11];
    u8 flags;
    u8 effect;
    u8 reserved13;
    s8 consume;
    u8 reserved15;
    u16 value;
    u8 queryByte;
    u8 sortA;
    u8 sortB;
    u8 reserved1B;
    s16 amount;
    u8 reserved1E[6];
} ShipItemRecord;






/* [V] actorSequenceSetCursor/801E5F1C access all fields of this sequence header. */
typedef struct actorDrawSequence {
    s16 current;
    s16 count;
    const u32 *table;
    u32 wrapped;
    s16 cursor;
    s16 timer;
    s16 delay;
    s16 step;
} actorDrawSequence;

typedef struct actorMotion {
    const void **data;
    u32 frameCount;
    u16 channels;
    u16 format;
} actorMotion;

typedef struct actorMotionTable {
    u32 count;
    actorMotion *entries[1];
} actorMotionTable;

typedef struct actorModelResources {
    u8 prefix[0x10];
    struct actorModelHeader *header;
    struct moonfishModelResources *resources;
    u8 reserved18[4];
    actorMotionTable *motions;
    void *texture;
    u8 reserved24[0x20];
    f32 origin[3];
} actorModelResources;

typedef struct actorWork {
    s32 unk0;
    s32 kind;
    s32 unk8;
    u8 reservedC[8];
    u32 mask;
    u32 flags;
    f32 color[4];
    u32 fogEnabled;
    u32 sourceBlend;
    u32 destinationBlend;
    f32 translation[3];
    u32 angles[3];
    f32 scale[3];
    f32 velocity[3];
    u32 angularVelocity[3];
    u16 flags74;
    u8 reserved76[2];
    u8 reserved78[0x3C];
    f32 pivot[3];
    u32 orientation[3];
    u8 reservedCC[0x18];
    void *model;
    actorMotion *motion;
    void *secondaryMotion;
    actorMotion *previousMotion;
    void *previousSecondaryMotion;
    u8 reservedF8[8];
    actorMotion *textureList;
    f32 previousPosition[3];
    u32 previousAngles[3];
    u8 reserved11C[0x48];
    f32 movementSpeed;
    s16 state;
    u8 reserved16A[2];
    s16 usePivotTransform;
    s16 billboard;
    u16 motionIndex;
    u16 desiredMotion;
    u16 reserved174;
    u16 drawMode;
    u16 reserved178;
    u16 id;
    u32 field17C;
    s32 wait;
    s32 hidden;
    u8 reserved188[4];
    f32 frame;
    f32 speed;
    u8 reserved194[4];
    s32 wrapped;
    s32 motionBlendComplete;
    f32 previousFrame;
    f32 blend;
    f32 blendStep;
    void *drawData;
    actorDrawSequence *sequence;
    u32 field1B4[2];
    void *collision;
    u8 reserved1C0[8];
    actorModelResources *modelData;
    u8 reserved1CC[0x20];
    s8 phase;
    s8 phaseTimer;
    u8 savedMotion;
    u8 reserved1EF[0xD];
    s16 timer;
    s16 timer2;
    s16 savedState;
    s16 substate;
    s16 stage;
    s16 phaseAngle;
    s16 ready;
    s16 phaseFrames;
    u32 targetAngle;
    u32 indicatorAngle;
    u8 reserved214[8];
    u8 idleMotion;
    s8 nextState;
    u8 soundOn0, soundOn1;
    u8 reserved220[0xC];
    u16 colorTimer, colorIndex, field230, objectIndex;
    u8 reserved234[8];
    s32 sound0, sound1;
    u8 reserved244[8];
    f32 origin[3];
} actorWork;

typedef struct actorModelNode actorModelNode;
typedef struct actorModelMesh {
    u32 unk0;
    s16 *commands;
} actorModelMesh;
struct actorModelNode {
    u32 flags;
    actorModelMesh *mesh;
    f32 translation[3];
    u32 rotation[3];
    f32 scale[3];
    actorModelNode *child;
    actorModelNode *sibling;
};
typedef struct actorModelTree {
    u8 prefix[8];
    actorModelNode root;
} actorModelTree;

/* [V] Compile-time stride checks for target MWCC's layout. */
typedef char WeaponRecordSizeCheck[sizeof(WeaponRecord) == 0x20 ? 1 : -1];
typedef char EquipmentRecordSizeCheck[sizeof(EquipmentRecord) == 0x28 ? 1 : -1];
typedef char UsableItemRecordSizeCheck[sizeof(UsableItemRecord) == 0x24 ? 1 : -1];
typedef char KeyItemRecordSizeCheck[sizeof(KeyItemRecord) == 0x16 ? 1 : -1];
typedef char ShipWeaponRecordSizeCheck[sizeof(ShipWeaponRecord) == 0x24 ? 1 : -1];
typedef char ShipAccessoryRecordSizeCheck[sizeof(ShipAccessoryRecord) == 0x28 ? 1 : -1];
typedef char ShipItemRecordSizeCheck[sizeof(ShipItemRecord) == 0x24 ? 1 : -1];
typedef char actorDrawSequenceSizeCheck[sizeof(actorDrawSequence) == 0x14 ? 1 : -1];
typedef char actorWorkSizeCheck[sizeof(actorWork) == 0x258 ? 1 : -1];
typedef char actorModelNodeSizeCheck[sizeof(actorModelNode) == 0x34 ? 1 : -1];

s32 itemGetCategory(s16 item);
s32 itemGetCategoryFirstId(s16 item);
s32 inventoryGetCategoryEntryCount(s16 item);
s32 inventoryGetItemCount(s16 item);
u32 itemGetSellRatePercent(s16 item);
u32 itemGetPrice(s16 item);
void *itemGetHelpText(s16 item);
const void *itemGetName(s16 item);
s32 inventoryCompareItemsBySortB(const void *left, const void *right);
s32 inventoryCompareEntriesBySortA(const void *left, const void *right);
void inventoryDecrementItem(s16 item, u32 group);
s32 inventoryGetItemCountInGroup(s16 item, u32 group);
void inventoryAddItemToGroup(s16 item, u32 group);
void inventoryRemoveItem(s16 item);
void inventoryAddItem(s16 item);
s32 partyRecalcDerivedStats(void);
void actorDrawTextureRangeWithWrapOffset(actorWork *, u8, u8, u32);

#endif
