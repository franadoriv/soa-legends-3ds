#include "game/system/party_inventory.h"
#include "game/task.h"
#include "game/system/game_state.h"
#ifdef PORT_GUEST
#include "port_cheats.h"
#endif

extern const WeaponRecord lbl_802C5790[];
extern const EquipmentRecord lbl_802C6190[];
extern const EquipmentRecord lbl_802C6E10[];
extern const UsableItemRecord lbl_802C7C34[];
extern const KeyItemRecord lbl_802C8774[];
extern const ShipWeaponRecord lbl_802D7E4C[];
extern const ShipAccessoryRecord lbl_802D83EC[];
extern const ShipItemRecord lbl_802D8A2C[];
extern const s8 lbl_802D4600[];
extern void *lbl_802F6918[];
extern const s16 lbl_802D4618[8];
extern const s16 lbl_802D4628[8];
extern BOOL shipCrewIsActive(s8 index);
extern void qsort(void *base, u32 count, u32 size,
                  s32 (*compare)(const void *, const void *));

/* [V] itemGetCategory returns one of 0..7 for every signed-halfword input.
 * The switch callers therefore never take their assembly's out-of-range edge. */
/* NON_MATCHING: itemGetCategory - pass 1: signed-halfword interval tests have different branch/return sharing. */
#pragma dont_inline on
s32 itemGetCategory(s16 item)
{
    if (item < 0x50) return 0;
    if (item < 0xA0) return 1;
    if (item < 0xF0) return 2;
    if (item < 0x140) return 3;
    if (item < 0x190) return 4;
    if (item < 0x1B8) return 5;
    if (item < 0x1E0) return 6;
    return 7;
}
#pragma dont_inline reset

/* NON_MATCHING: itemGetCategoryFirstId - Jump-table relocation differs from the reference pool. */
s32 itemGetCategoryFirstId(s16 item)
{
    switch (itemGetCategory(item)) {
    case 0: return 0;
    case 1: return 0x50;
    case 2: return 0xA0;
    case 3: return 0xF0;
    case 4: return 0x140;
    case 5: return 0x190;
    case 6: return 0x1B8;
    case 7: return 0x1E0;
    }
    return 0;
}

/* NON_MATCHING: inventoryGetCategoryEntryCount - Jump-table relocation differs from the reference pool. */
#pragma dont_inline on
s32 inventoryGetCategoryEntryCount(s16 item)
{
    switch (itemGetCategory(item)) {
    case 0: return 0x50;
    case 1: return 0x50;
    case 2: return 0x50;
    case 3: return 0x50;
    case 4: return 0x50;
    case 5: return 0x28;
    case 6: return 0x28;
    case 7: return 0x1E;
    }
    return 0;
}
#pragma dont_inline reset

/* NON_MATCHING: itemGetSellRatePercent - Jump-table relocation differs from the reference pool. */
u32 itemGetSellRatePercent(s16 item)
{
    switch (itemGetCategory(item)) {
    case 0: return lbl_802C5790[item].queryByte;
    case 1: return lbl_802C6190[item - 0x50].queryByte;
    case 2: return lbl_802C6E10[item - 0xA0].queryByte;
    case 3: return lbl_802C7C34[item - 0xF0].queryByte;
    case 4: return lbl_802C8774[item - 0x140].queryByte;
    case 5: return lbl_802D7E4C[item - 0x190].queryByte;
    case 6: return lbl_802D83EC[item - 0x1B8].queryByte;
    case 7: return lbl_802D8A2C[item - 0x1E0].queryByte;
    }
    return 0;
}

/* NON_MATCHING: itemGetPrice - Jump-table relocation differs from the reference pool. */
u32 itemGetPrice(s16 item)
{
    switch (itemGetCategory(item)) {
    case 0: return lbl_802C5790[item].value;
    case 1: return lbl_802C6190[item - 0x50].value;
    case 2: return lbl_802C6E10[item - 0xA0].value;
    case 3: return lbl_802C7C34[item - 0xF0].value;
    case 4: return lbl_802C8774[item - 0x140].value;
    case 5: return lbl_802D7E4C[item - 0x190].value;
    case 6: return lbl_802D83EC[item - 0x1B8].value;
    case 7: return lbl_802D8A2C[item - 0x1E0].value;
    }
    return 0;
}

/* NON_MATCHING: itemGetHelpText - pass 1: typed pointer-array indexing folds the original per-category base adjustments. */
#pragma dont_inline on
void *itemGetHelpText(s16 item)
{
    if (item == -1) return 0;
    switch (itemGetCategory(item)) {
    case 0: return lbl_802F6918[0x3E + item];
    case 1: return lbl_802F6918[0x8E + item - 0x50];
    case 2: return lbl_802F6918[0xDE + item - 0xA0];
    case 3: return lbl_802F6918[0x12E + item - 0xF0];
    case 4: return lbl_802F6918[0x17E + item - 0x140];
    case 5: return lbl_802F6918[0x1CE + item - 0x190];
    case 6: return lbl_802F6918[0x1F6 + item - 0x1B8];
    case 7: return lbl_802F6918[0x21E + item - 0x1E0];
    }
    return 0;
}
#pragma dont_inline reset

#ifdef PORT_GUEST
/* The port: a name too long for its record in the European disc's language is read from where it was put
 * (port/host/lang.c). */
extern const void *port_text(const void *text);
#define ITEM_NAME(name) port_text(name)
#else
#define ITEM_NAME(name) (name)
#endif

/* NON_MATCHING: itemGetName - Jump-table relocation differs from the reference pool. */
#pragma dont_inline on
const void *itemGetName(s16 item)
{
    if (item == -1) return 0;
    switch (itemGetCategory(item)) {
    case 0: return ITEM_NAME(&lbl_802C5790[item]);
    case 1: return ITEM_NAME(&lbl_802C6190[item - 0x50]);
    case 2: return ITEM_NAME(&lbl_802C6E10[item - 0xA0]);
    case 3: return ITEM_NAME(&lbl_802C7C34[item - 0xF0]);
    case 4: return ITEM_NAME(&lbl_802C8774[item - 0x140]);
    case 5: return ITEM_NAME(&lbl_802D7E4C[item - 0x190]);
    case 6: return ITEM_NAME(&lbl_802D83EC[item - 0x1B8]);
    case 7: return ITEM_NAME(&lbl_802D8A2C[item - 0x1E0]);
    }
    return 0;
}
#pragma dont_inline reset

/* NON_MATCHING: inventoryGetItemCount - Inventory search loop lowering and jump-table relocation remain different. */
#pragma dont_inline on
s32 inventoryGetItemCount(s16 item)
{
    InventoryEntry *entries;
    s32 capacity = (s8)inventoryGetCategoryEntryCount(item);
    s32 i;
    switch (itemGetCategory(item)) {
    case 0: entries = gameState.inventory.groups.weapons; break;
    case 1: entries = gameState.inventory.groups.armor; break;
    case 2: entries = gameState.inventory.groups.accessories; break;
    case 3: entries = gameState.inventory.groups.items; break;
    case 4: entries = gameState.inventory.groups.keyItems; break;
    case 5: entries = gameState.inventory.groups.shipWeapons; break;
    case 6: entries = gameState.inventory.groups.shipAccessories; break;
    case 7: entries = gameState.inventory.groups.shipItems; break;
    }
    for (i = 0; i < capacity; ++i) {
        if (entries[i].item == item) return (u8)entries[i].count;
    }
    return 0;
}
#pragma dont_inline reset

/* NON_MATCHING: inventoryGetOwnedItemMask - pass 1: typed state arrays and counted loops change accumulation registers and branch sharing. */
s32 inventoryGetOwnedItemMask(void)
{
    s32 i;
    s8 mask = 0;
    for (i = 0; i < 6; ++i) {
        if ((s8)inventoryGetItemCountInGroup((s16)(i + 0x146), 4) != 0) mask |= 1 << i;
    }
    return mask;
}

void charSetEquipment2(s32 index, s16 item)
{
    gameState.characters[index].accessoryId = item;
    partyRecalcDerivedStats();
}

void characterSetEquipment1(s32 index, s16 item)
{
    gameState.characters[index].armorId = item;
    partyRecalcDerivedStats();
}

void setCharacterEquipment0AndRecalc(s32 index, s16 item)
{
    gameState.characters[index].weaponId = item;
    partyRecalcDerivedStats();
}

/* NON_MATCHING: inventorySortGroup - Local initializer pool relocations and inventory addressing remain different. */
void inventorySortGroup(s32 group, u32 flags)
{
    s16 counts[8] = { 80, 80, 80, 80, 80, 40, 40, 30 };
    s16 offsets[8] = { 0, 80, 160, 240, 320, 430, 470, 400 };
    s32 (*compare)(const void *, const void *) = inventoryCompareItemsBySortB;
    if (flags & 1) compare = inventoryCompareEntriesBySortA;
    qsort(&gameState.inventory.entries[offsets[group]], (u32)counts[group], 4, compare);
}

/* NON_MATCHING: inventoryCompareItemsBySortB - Typed record indexing and jump-table lowering remain different. */
s32 inventoryCompareItemsBySortB(const void *left, const void *right)
{
    s16 leftItem = *(const s16 *)left;
    s16 rightItem = *(const s16 *)right;
    u8 leftSortKey, rightSortKey;
    if (leftItem == -1 && rightItem == -1) return 0;
    if (leftItem == -1) return 1;
    if (rightItem == -1) return -1;
    switch (itemGetCategory(leftItem)) {
    case 0: leftSortKey = lbl_802C5790[leftItem].sortB; rightSortKey = lbl_802C5790[rightItem].sortB; break;
    case 1: leftSortKey = lbl_802C6190[leftItem-0x50].sortB; rightSortKey = lbl_802C6190[rightItem-0x50].sortB; break;
    case 2: leftSortKey = lbl_802C6E10[leftItem-0xA0].sortB; rightSortKey = lbl_802C6E10[rightItem-0xA0].sortB; break;
    case 3: leftSortKey = lbl_802C7C34[leftItem-0xF0].sortB; rightSortKey = lbl_802C7C34[rightItem-0xF0].sortB; break;
    case 4: leftSortKey = lbl_802C8774[leftItem-0x140].sortB; rightSortKey = lbl_802C8774[rightItem-0x140].sortB; break;
    case 5: leftSortKey = lbl_802D7E4C[leftItem-0x190].sortB; rightSortKey = lbl_802D7E4C[rightItem-0x190].sortB; break;
    case 6: leftSortKey = lbl_802D83EC[leftItem-0x1B8].sortB; rightSortKey = lbl_802D83EC[rightItem-0x1B8].sortB; break;
    case 7: leftSortKey = lbl_802D8A2C[leftItem-0x1E0].sortB; rightSortKey = lbl_802D8A2C[rightItem-0x1E0].sortB; break;
    }
    return leftSortKey - rightSortKey;
}

/* NON_MATCHING: inventoryCompareEntriesBySortA - Typed record indexing and jump-table lowering remain different. */
s32 inventoryCompareEntriesBySortA(const void *left, const void *right)
{
    s16 leftItem = *(const s16 *)left;
    s16 rightItem = *(const s16 *)right;
    u8 leftSortKey, rightSortKey;
    if (leftItem == -1 && rightItem == -1) return 0;
    if (leftItem == -1) return 1;
    if (rightItem == -1) return -1;
    switch (itemGetCategory(leftItem)) {
    case 0: leftSortKey = lbl_802C5790[leftItem].sortA; rightSortKey = lbl_802C5790[rightItem].sortA; break;
    case 1: leftSortKey = lbl_802C6190[leftItem-0x50].sortA; rightSortKey = lbl_802C6190[rightItem-0x50].sortA; break;
    case 2: leftSortKey = lbl_802C6E10[leftItem-0xA0].sortA; rightSortKey = lbl_802C6E10[rightItem-0xA0].sortA; break;
    case 3: leftSortKey = lbl_802C7C34[leftItem-0xF0].sortA; rightSortKey = lbl_802C7C34[rightItem-0xF0].sortA; break;
    case 4: leftSortKey = lbl_802C8774[leftItem-0x140].sortA; rightSortKey = lbl_802C8774[rightItem-0x140].sortA; break;
    case 5: leftSortKey = lbl_802D7E4C[leftItem-0x190].sortA; rightSortKey = lbl_802D7E4C[rightItem-0x190].sortA; break;
    case 6: leftSortKey = lbl_802D83EC[leftItem-0x1B8].sortA; rightSortKey = lbl_802D83EC[rightItem-0x1B8].sortA; break;
    case 7: leftSortKey = lbl_802D8A2C[leftItem-0x1E0].sortA; rightSortKey = lbl_802D8A2C[rightItem-0x1E0].sortA; break;
    }
    return leftSortKey - rightSortKey;
}

/* NON_MATCHING: shipCrewCountActiveByType - pass 1: typed state arrays and counted loops change accumulation registers and branch sharing. */
s32 shipCrewCountActiveByType(void)
{
    s8 i;
    s32 result = 0;
    for (i = 0; i < 0x16; ++i) {
        if (shipCrewIsActive(i) != 0) result += lbl_802D4600[i] == 0 ? 1 : 0x100;
    }
    return result;
}

void inventorySpendAbilityUpgradeItems(s8 count)
{
    s32 i;
    for (i = 0; i < count; ++i) inventoryRemoveItem(0x102);
}

s32 inventoryGetAbilityUpgradeItemCount(void)
{
    return inventoryGetItemCount(0x102);
}

s32 effectGetValueForKind(const ItemEffect *effect, s32 kind)
{
    s32 result = 0;
    if (effect->kind == kind) result = effect->value;
    return result;
}

/* [V] qsort callback at menuBuildSpecialAbilityList compares signed halfwords at +0xA. */
typedef struct menuSortRecord {
    u8 prefix[0xA];
    s16 key;
} menuSortRecord;

s32 sortRecordCompareByKey(const menuSortRecord *leftRecord, const menuSortRecord *rightRecord)
{
    return leftRecord->key - rightRecord->key;
}

BOOL colorIsTranslucent(u32 color);

void actorSequenceSetCursor(actorWork *actor, s16 cursor);

void actorSequenceStart(actorWork *actor, s16 step);

extern void actorDrawTextureRange(actorWork *, u8, u8);
extern void actorDrawSequenceMotionFrame(actorWork *);
extern void actorDrawSequenceFrame(actorWork *);
extern void actorDrawOrRecordModel(s32, actorWork *);

void actorDrawMotion(actorWork *actor);

void actorDrawSequenceAndAdvance(actorWork *actor, s32 advanceSequence, s32 advanceMotion);

void actorDrawAndStepSequenceMotion(actorWork *actor);
void actorDrawAndStepMotion(actorWork *actor);
void actorDrawAndStepSequence(actorWork *actor);

void actorDrawStaticModel(actorWork *actor);

void actorRecordModelWithActorState(actorWork *actor);
void actorRecordModelWithCurrentState(actorWork *actor);

extern f32 lbl_8030E820[4];
extern s32 lbl_80347538;

void modelSetCaptureRegion(const f32 *color);

/* [V] The original callback consists of a single blr. */
void fn_801E74C4(void);
void modelSetBrightnessLevel(s32 value);

extern s32 lbl_803475CC;
extern s32 lbl_80311AD4[];

BOOL mapIsFieldModeFinishing(void);

void modelSetRotationYAtDepth(actorModelTree *model, s16 depth, u32 value);

void modelSetRotationXAtDepth(actorModelTree *model, s16 depth, u32 value);

void modelUpdateNodeFlagsAtDepth(actorModelTree *model, s16 depth, u32 mask, u32 bits);

void actorSetMotionByIndex(u32 index, actorWork *actor, f32 speed);

extern actorMotion *mldFindMotionWithAppends(actorWork *, s32);

void actorChangeMotionByIndex(s32 index, actorWork *actor);

extern void modelNodeClearTextureClamp(actorModelNode *);
extern void modelNodeOffsetUv(actorModelNode *, void *, void *);
extern void PPCSync(void);
extern void GXInvalidateVtxCache(void);

void modelClearTextureClamp(actorModelTree *model);

void modelOffsetUv(actorModelTree *model, void *a, void *b, s32 mode);

/* [V] drawStateCopyCurrent copies ten words; drawStatePush consumes the same layout. */
typedef struct actorDrawState {
    u32 flags;
    u32 attributeAndMask;
    u32 attributeOrMask;
    f32 constantMaterial[4];
    u32 sourceBlend;
    u32 destinationBlend;
    u32 fogEnabled;
} actorDrawState;

extern void drawStateCopyCurrent(actorDrawState *);
extern s32 drawStatePush(const actorDrawState *);
extern s32 lbl_80347530;
extern s32 lbl_80347540;

void actorPushDrawState(actorWork *actor);

typedef struct modelDrawObjectContext {
    void *object;
    u32 reserved;
} modelDrawObjectContext;
extern modelDrawObjectContext modelCurrentDrawObject;

extern s32 mldSkipChunkHeader(void **);
extern void modelRunBeforeDrawCallbacks(void *);
extern void modelRunAfterDrawCallbacks(void *);
extern void drawSubmitObject(void *, u32);
extern void fn_801CF158(void *, u32);
extern void fn_801CF0C8(void *, u32);
extern void fn_801CF0F8(void *, u32);
extern void drawRecordCaptureObject(void *, const f32 *);

void modelDrawByMode(u32 mode, void *object);

extern s32 lbl_80313698[3];
extern void texApplyLodBiasIndex(s32);
extern void fn_8029D000(void (*callback)(s32));

void texInitLodBiasCallback(void);

extern f32 lbl_8030E814[3];
extern void *lbl_803475E4;
extern s32 lbl_80347534;
extern s32 lbl_8034753C;
extern void fn_80295FEC(void *, u32);
extern s32 fn_801CAE84(void);

void actorDrawInitDefaults(void);

typedef struct actorScreenQuad {
    f32 (*positions)[2];
    u32 *colors;
    u32 reserved;
    u32 count;
} actorScreenQuad;
extern f32 priorityToDepth(f32);
extern void drawScreenQuadStrip(const actorScreenQuad *, s32, s32, f32);

void drawGradientRect(const u32 *colors, s16 x0, s16 y0, s16 x1, s16 y1, f32 depth);

void drawSolidColorRect2D(u32 color, s16 x0, s16 y0, s16 x1, s16 y1, f32 depth);

extern void njRotateZXY(void *, u32, u32, u32);
extern void billboardRotateZXY(void *, u32, u32, u32);
extern void billboardRotateCameraPitch(void *, u32, u32, u32);
extern void billboardRotateCameraYaw(void *, u32, u32, u32);
extern void billboardRotateCameraRoll(void *, u32, u32, u32);
extern void billboardRotateCameraXY(void *, u32, u32, u32);

void actorApplyBillboardRotation(void *matrix, const actorWork *actor);

void modelApplyBillboardRotationByMode(void *matrix, s16 mode, u32 x, u32 y, u32 z);

typedef struct actorModelVector { f32 x, y, z; } actorModelVector;
typedef struct actorModelAngles { u32 x, y, z; } actorModelAngles;
typedef f32 actorModelMatrix[3][4];
extern void motionInitTrackReader(actorMotion *, f32);
extern s32 motionSampleTranslation(actorModelVector *, u32);
extern s32 motionSampleRotation(actorModelAngles *, u32);
extern s32 motionSampleScale(actorModelVector *, u32);

u32 motionSampleTransformAtFrame(actorMotion *motion, actorModelVector *translation,
               actorModelAngles *rotation, actorModelVector *scale, f32 frame);

u32 motionSampleTranslationRotationAtFrame(actorMotion *motion, actorModelVector *translation,
               actorModelAngles *rotation, f32 frame);

extern void njUnitMatrix(actorModelMatrix *);
extern void njTranslate(actorModelMatrix *, f32, f32, f32);
extern void njRotateXYZ(actorModelMatrix *, u32, u32, u32);
extern void njCalcPoint(const actorModelMatrix *, const actorModelVector *, actorModelVector *);
extern const actorModelVector lbl_802F6800;

void motionCalcPositionDelta(actorModelVector *delta, actorMotion *motion, f32 frame, f32 previous);

typedef struct modelMotionFramePair {
    void *firstMotion;
    void *secondMotion;
    f32 firstFrame;
    f32 secondFrame;
} modelMotionFramePair;
extern void drawSubmitMotionLink(void *, void *, u32, f32);
extern void fn_801CEEBC(void *, void *, u32, f32);
extern void fn_801CEE4C(void *, void *, u32, f32);
extern void drawSubmitMotionShape(void *, void *, void *, u32, f32);
extern void drawSubmitMotionShapeLinks(void *, void *, void *, u32, f32);
extern void fn_801CEDD8(void *, void *, void *, u32, f32);
extern void fn_801CED60(void *, void *, void *, u32, f32);

void modelDrawMotionBlend(u32 mode, void *object, modelMotionFramePair *source, modelMotionFramePair *target, f32 weight);

extern void *mldGetChunkPayload(void *);
extern void drawSubmitMotion(void *, void *, u32, f32);
extern void fn_801CF090(void *, void *, u32, f32);
extern void fn_801CF020(void *, void *, u32, f32);
extern void fn_801CEFA8(void *, void *, void *, u32, f32);
extern void fn_801CEF30(void *, void *, void *, u32, f32);

void modelDrawWithMotion(u32 mode, void *object, void *source, void *target, f32 weight);

extern void njPushMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern void njScale(actorModelMatrix *, f32, f32, f32);
extern void njPopMatrixEx(void);
extern void drawSubmitModel(void *, u32);
extern void fn_801CF218(void *, u32);
extern void fn_801CF188(void *, u32);
extern void fn_801CF1B8(void *, u32);

void modelDrawBillboardNodeHierarchy(u32 x, u32 y, u32 z, s32 mode, actorModelNode *node);

/* NON_MATCHING: itemGetEffectValue - pass 1: typed effect arrays and category dispatch change pointer induction and local helper inlining. */
s32 itemGetEffectValue(s32 item, s32 kind)
{
    s32 total = 0;
    s32 i;
    const ItemEffect *effects;
    switch (itemGetCategory((s16)item)) {
    case 0: {
        const WeaponRecord *record = &lbl_802C5790[(s16)item];
        if (record->effect.kind == kind) total = record->effect.value;
        if (kind == 0x10) total = (s16)(total + record->base18);
        if (kind == 0x13) total += record->base1A;
        break;
    }
    case 1:
        effects = lbl_802C6190[(s16)item - 0x50].effects;
        for (i = 0; i < 4; ++i) {
            if (effects[i].kind == kind) total = (s16)(total + effects[i].value);
        }
        break;
    case 2:
        effects = lbl_802C6E10[(s16)item - 0xA0].effects;
        for (i = 0; i < 4; ++i) {
            if (effects[i].kind == kind) total = (s16)(total + effects[i].value);
        }
        break;
    case 5: {
        const ShipWeaponRecord *record = &lbl_802D7E4C[(s16)item - 0x190];
        if (record->effect.kind == kind) total = (s16)(total + record->effect.value);
        if (kind == 0x10) total = (s16)(total + record->base14);
        if (kind == 0x13) total += record->base16;
        break;
    }
    case 6:
        effects = lbl_802D83EC[(s16)item - 0x1B8].effects;
        for (i = 0; i < 4; ++i) {
            if (effects[i].kind == kind) total = (s16)(total + effects[i].value);
        }
        break;
    }
    return total;
}

typedef struct characterDerivedStats {
    s16 effect0;
    s16 reserved2;
    s16 maximumHp;
    s16 aggregate6;
    s16 aggregate8;
    s16 effectA, effectC, effectE;
    u8 reserved10[4];
    u32 flags;
    s32 experienceRemaining;
    s16 resistances[6];
    s16 properties[16];
    s16 stats[5];
    s16 battleStats[5];
    u8 reserved5C[4];
    s32 skillExperienceRemaining[6];
} characterDerivedStats;
typedef struct partyDerivedStats {
    characterDerivedStats characters[6];
    s16 aggregate0;
    s16 aggregate1;
    s8 partyCount;
    s8 modifiers[5];
    s8 rank;
    u8 reserved2DB;
    s32 shipMaximumHp;
} partyDerivedStats;
extern partyDerivedStats lbl_8030B4D4;

/* NON_MATCHING: getCharacterSkillRemaining - pass 1: typed motion/color state locals change register allocation and literal/address selection. */
s32 getCharacterSkillRemaining(s32 character, s32 skill)
{
    return lbl_8030B4D4.characters[character].skillExperienceRemaining[skill];
}

/* NON_MATCHING: characterGetExperienceRemaining - pass 1: typed motion/color state locals change register allocation and literal/address selection. */
s32 characterGetExperienceRemaining(s32 character)
{
    return lbl_8030B4D4.characters[character].experienceRemaining;
}

extern s32 rand(void);
extern u32 __cvt_fp2unsigned(f64);
extern f64 fabs(f64);
extern void fldActorGetRecordAngles(actorWork *, actorModelAngles *);

/* NON_MATCHING: pickRandomDirectionWithinRadius - Local array and direction-selection register allocation remain different. */
u32 pickRandomDirectionWithinRadius(actorWork *actor, u8 direction, u8 radius)
{
    u8 candidates[8];
    u32 count = 0;
    u32 selected = 8;
    u32 i, index;
    f32 randomFraction;
    actorModelAngles angles;
    if (actor == 0 || actor->modelData == 0 || direction >= 8) return 8;
    {
        u8 directions[8];
        directions[0] = 0;
        directions[1] = 1;
        directions[2] = 2;
        directions[3] = 3;
        directions[4] = 4;
        directions[5] = 5;
        directions[6] = 6;
        directions[7] = 7;
        for (i = 0; i < 8; ++i) {
            s32 difference = (s32)directions[i] - direction;
            u32 distance;
            distance = (u32)(f32)fabs((f32)difference) & 7;
            if (distance > 4) distance = 8 - distance;
            if (distance <= radius) candidates[count++] = directions[i];
        }
    }
    /* [V] rand.s masks its result to 15 bits. Both products are single
     * precision, count is 1..8, and the unsigned conversion input is [0,9). */
    randomFraction = 0.000030517578125f * (f32)rand();
    index = __cvt_fp2unsigned((f32)(count + 1) * randomFraction);
    if (index < count) selected = candidates[index];
    if ((u8)selected != 8) {
        if (actor != 0 && actor->modelData != 0) {
            fldActorGetRecordAngles(actor, &angles);
            angles.y += (u32)(u8)selected << 13;
        } else selected = 8;
    }
    return selected;
}

typedef struct modelUvSnapshotTrack {
    u32 wordCount;
    s16 *polygonChunks;
    s16 *savedUvWords;
} modelUvSnapshotTrack;
typedef struct modelUvSnapshot {
    u32 trackCount;
    modelUvSnapshotTrack *tracks;
    actorModelNode *rootNode;
} modelUvSnapshot;
extern s32 mldGetPolygonChunkStride(s32 opcode);
extern void *fn_801E1C7C(u32 size);
extern void memFree(void *);
extern void DCStoreRange(void *, u32);

void modelCollectUvSnapshotTracks(actorModelNode *node, modelUvSnapshotTrack **trackOutput, s16 **indexOutput);

void modelCountUvSnapshotStorage(actorModelNode *node, u32 *tracks, u32 *indices);

modelUvSnapshot *modelCreateUvSnapshot(actorModelNode *node);

void modelApplyUvSnapshotOffset(modelUvSnapshot *geometry, s32 x, s32 y);

void modelRestoreUvAndFreeSnapshot(modelUvSnapshot *geometry);

extern s16 *mldFindPolygonChunk(s16 *commands, s32 opcode);
extern s16 *mldFindNextPolygonChunk(s16 *cursor, s32 opcode);

void modelNodeClearTextureClamp(actorModelNode *node);

extern void fn_80299040(void *);
extern void drawStatePop(s32);

void actorDrawBillboardNodeHierarchy(actorWork *actor);

extern void charRecalcDerivedStats(s32 character);
extern s32 playerCalcRank(void);

/* NON_MATCHING: partyRecalcDerivedStats - pass 1: counted party/aggregate loops replace original unrolled passes and signed-halfword clamp placement. */
s32 partyRecalcDerivedStats(void)
{
    s32 i;
    s32 firstAggregateTotal = 0;
    s32 secondAggregateTotal = 0;
    BOOL suppressSecondAggregate = 0;
    for (i = 0; i < 5; ++i) lbl_8030B4D4.modifiers[i] = -1;
    lbl_8030B4D4.partyCount = 0;
    for (i = 0; i < 4; ++i) {
        if (gameState.party[i] != -1) ++lbl_8030B4D4.partyCount;
    }
    for (i = 0; i < 6; ++i) charRecalcDerivedStats(i);
    for (i = 0; i < 4; ++i) {
        characterDerivedStats *character;
        s32 index = gameState.party[i];
        if (index == -1) break;
        character = &lbl_8030B4D4.characters[index];
        if (character->flags & 0x10000) suppressSecondAggregate = 1;
        firstAggregateTotal += character->aggregate8;
        secondAggregateTotal += character->aggregate6;
    }
    if ((s16)firstAggregateTotal >= 100) firstAggregateTotal = 99;
    if ((s16)secondAggregateTotal >= 100) secondAggregateTotal = 99;
    lbl_8030B4D4.aggregate0 = (s16)firstAggregateTotal;
    lbl_8030B4D4.aggregate1 = (s16)secondAggregateTotal;
    if (suppressSecondAggregate == 1) lbl_8030B4D4.aggregate1 = 0;
    return playerCalcRank();
}

/* NON_MATCHING: partyInsertCharacter - pass 1: counted party/aggregate loops replace original unrolled passes and signed-halfword clamp placement. */
#pragma dont_inline on
BOOL partyInsertCharacter(s32 index)
{
    s32 i, pass, j;
    for (i = 0; i < 4; ++i) {
        if (gameState.party[i] == index) return 0;
        if (gameState.party[i] == -1) {
            gameState.party[i] = (s8)index;
            lbl_8030B4D4.partyCount = (s8)((u8)lbl_8030B4D4.partyCount + 1U);
            for (pass = 0; pass < 4; ++pass) {
                for (j = 0; j < 3; ++j) {
                    s8 left = gameState.party[j];
                    s8 right = gameState.party[j + 1];
                    if (right != -1 && left > right) {
                        gameState.party[j] = right;
                        gameState.party[j + 1] = left;
                    }
                }
            }
            partyRecalcDerivedStats();
            return 1;
        }
    }
    return 0;
}
#pragma dont_inline reset

/* NON_MATCHING: inventoryDecrementItem - pass 1: typed inventory entries change search/count loop registers and narrowing placement. */
void inventoryDecrementItem(s16 item, u32 group)
{
    InventoryEntry *entries;
    s32 capacity;
    s32 i;
    switch (group) {
    case 0: entries = gameState.inventory.groups.weapons; capacity = 80; break;
    case 1: entries = gameState.inventory.groups.armor; capacity = 80; break;
    case 2: entries = gameState.inventory.groups.accessories; capacity = 80; break;
    case 3: entries = gameState.inventory.groups.items; capacity = 80; break;
    case 4: entries = gameState.inventory.groups.keyItems; capacity = 80; break;
    case 5: entries = gameState.inventory.groups.shipWeapons; capacity = 40; break;
    case 6: entries = gameState.inventory.groups.shipAccessories; capacity = 40; break;
    case 7: entries = gameState.inventory.groups.shipItems; capacity = 30; break;
    }
    for (i = 0; i < capacity; ++i) {
        if (entries[i].item == item) {
            entries[i].count = (s8)((u8)entries[i].count - 1U);
            if (entries[i].count <= 0) entries[i].item = -1;
            return;
        }
    }
}

/* NON_MATCHING: inventoryGetItemCountInGroup - pass 1: typed inventory entries change search/count loop registers and narrowing placement. */
s32 inventoryGetItemCountInGroup(s16 item, u32 group)
{
    InventoryEntry *entries;
    s32 capacity;
    s32 i;
    switch (group) {
    case 0: entries = gameState.inventory.groups.weapons; capacity = 80; break;
    case 1: entries = gameState.inventory.groups.armor; capacity = 80; break;
    case 2: entries = gameState.inventory.groups.accessories; capacity = 80; break;
    case 3: entries = gameState.inventory.groups.items; capacity = 80; break;
    case 4: entries = gameState.inventory.groups.keyItems; capacity = 80; break;
    case 5: entries = gameState.inventory.groups.shipWeapons; capacity = 40; break;
    case 6: entries = gameState.inventory.groups.shipAccessories; capacity = 40; break;
    case 7: entries = gameState.inventory.groups.shipItems; capacity = 30; break;
    }
    for (i = 0; i < capacity; ++i) {
        if (entries[i].item == item) return (u8)entries[i].count;
    }
    return 0;
}

/* NON_MATCHING: inventoryAddItemToGroup - pass 1: typed inventory entries change search/count loop registers and narrowing placement. */
void inventoryAddItemToGroup(s16 item, u32 group)
{
    InventoryEntry *entries;
    s32 capacity;
    s32 i;
    switch (group) {
    case 0: entries = gameState.inventory.groups.weapons; capacity = 80; break;
    case 1: entries = gameState.inventory.groups.armor; capacity = 80; break;
    case 2: entries = gameState.inventory.groups.accessories; capacity = 80; break;
    case 3: entries = gameState.inventory.groups.items; capacity = 80; break;
    case 4: entries = gameState.inventory.groups.keyItems; capacity = 80; break;
    case 5: entries = gameState.inventory.groups.shipWeapons; capacity = 40; break;
    case 6: entries = gameState.inventory.groups.shipAccessories; capacity = 40; break;
    case 7: entries = gameState.inventory.groups.shipItems; capacity = 30; break;
    }
    for (i = 0; i < capacity; ++i) {
        if (entries[i].item == item) {
            if (entries[i].count < 99) entries[i].count = (s8)((u8)entries[i].count + 1U);
            return;
        }
    }
    for (i = 0; i < capacity; ++i) {
        if (entries[i].item == -1) {
            entries[i].item = item;
            entries[i].count = 1;
            return;
        }
    }
}

#pragma dont_inline on
void inventoryRemoveItemFromGroup2(s16 item)
{
    inventoryDecrementItem(item, 2);
}
#pragma dont_inline reset

#pragma dont_inline on
void inventoryAddItemToGroup2(s16 item)
{
    inventoryAddItemToGroup(item, 2);
}
#pragma dont_inline reset

#pragma dont_inline on
void inventoryRemoveItemGroup1(s16 item)
{
    inventoryDecrementItem(item, 1);
}
#pragma dont_inline reset

#pragma dont_inline on
void inventoryAddItemToGroup1(s16 item)
{
    inventoryAddItemToGroup(item, 1);
}
#pragma dont_inline reset

#pragma dont_inline on
void inventoryRemoveGroup0Item(s16 item)
{
    inventoryDecrementItem(item, 0);
}
#pragma dont_inline reset

#pragma dont_inline on
void inventoryAddItemToGroup0(s16 item)
{
    inventoryAddItemToGroup(item, 0);
}
#pragma dont_inline reset

/* NON_MATCHING: inventoryRemoveItem - The compiler merges two argument moves after the classifier call. */
#pragma dont_inline on
void inventoryRemoveItem(s16 item)
{
    inventoryDecrementItem(item, (u32)itemGetCategory(item));
}
#pragma dont_inline reset

/* NON_MATCHING: inventoryAddItem - The compiler merges two argument moves after the classifier call. */
void inventoryAddItem(s16 item)
{
    inventoryAddItemToGroup(item, (u32)itemGetCategory(item));
}

/* NON_MATCHING: itemGetEffectValueByKind - pass 1: typed effect arrays and category dispatch change pointer induction and local helper inlining. */
s32 itemGetEffectValueByKind(s16 item, s32 kind)
{
    const ItemEffect *effects = lbl_802C6E10[item - 0xA0].effects;
    s32 i;
    for (i = 0; i < 4; ++i) {
        if (effects[i].kind == kind) return (s8)effects[i].value;
    }
    return -1;
}

extern const f32 lbl_8034C154;
extern const f64 lbl_8034C158;

/* NON_MATCHING: partyHpMeetsThresholds - pass 1: typed state arrays and counted loops change accumulation registers and branch sharing. */
BOOL partyHpMeetsThresholds(void)
{
    s32 i;
    s32 current = 0;
    s32 maximum = 0;
    for (i = 0; i < 5; ++i) {
        s32 index = gameState.party[i];
        if (index != -1) {
            CharacterRecord *character = &gameState.characters[index];
            if ((f32)character->currentHp / (f32)character->maximumHp < lbl_8034C154) return 0;
            maximum += character->maximumHp;
            current += character->currentHp;
        }
    }
    return !((f64)((f32)current / (f32)maximum) < lbl_8034C158);
}

typedef struct actorModelHeader {
    s32 count;
    u8 reserved4[0x10];
    u32 flags;
    u8 reserved18[0xC];
    u32 nearDistance, farDistance, radius, speed, field34, mode, flag;
} actorModelHeader;

extern void texAnimDrawFrameWithMotion(u32, void *, s32, actorMotion *, f32);
extern void texAnimDrawFrame(u32, void *, s32);
extern void fn_80296EEC(s32, s32, s32);

/* [V] The six rotation cases preserve the explicit zero arguments and the
 * inverse word rotations, including unsigned negation at INT_MIN. */
static void actorHelperTransform(actorWork *actor)
{
    u32 x = actor->angles[0], y = actor->angles[1], z = actor->angles[2];
    njTranslate(0, actor->translation[0], actor->translation[1], actor->translation[2]);
    if (actor->usePivotTransform != 0) {
        njRotateZXY(0, x, y, z);
        njTranslate(0, actor->pivot[0], actor->pivot[1], actor->pivot[2]);
        switch (actor->billboard) {
        case 0: njRotateZXY(0, actor->orientation[0], actor->orientation[1], actor->orientation[2]); break;
        case 1: billboardRotateZXY(0, 0U-x, 0U-y, 0U-z); break;
        case 2: billboardRotateCameraPitch(0, 0U-x, actor->orientation[1], actor->orientation[2]); break;
        case 3: billboardRotateCameraYaw(0, actor->orientation[0], 0U-y, actor->orientation[2]); break;
        case 4: billboardRotateCameraRoll(0, actor->orientation[0], actor->orientation[1], 0U-z); break;
        case 5: billboardRotateCameraXY(0, 0U-x, 0U-y, actor->orientation[2]); break;
        }
    } else {
        switch (actor->billboard) {
        case 0: njRotateZXY(0, x, y, z); break;
        case 1: billboardRotateZXY(0, 0, 0, 0); break;
        case 2: billboardRotateCameraPitch(0, 0, y, z); break;
        case 3: billboardRotateCameraYaw(0, x, 0, z); break;
        case 4: billboardRotateCameraRoll(0, x, y, 0); break;
        case 5: billboardRotateCameraXY(0, 0, 0, z); break;
        }
    }
    njScale(0, actor->scale[0], actor->scale[1], actor->scale[2]);
}

static void actorDrawMaterialMode(actorWork *actor, s32 mode)
{
    if (actor->modelData != 0 && actor->modelData->header->count > 4 &&
        (actor->modelData->header->flags & 1)) fn_80296EEC(1, 3, mode);
}

void actorDrawSequenceMotionFrame(actorWork *actor);

void actorDrawSequenceFrame(actorWork *actor);

void actorDrawOrRecordModel(s32 mode, actorWork *actor);

/* [V] The unsigned frame-count conversion is rounded to f32 before the
 * comparison, and subtraction of one wraps as an unsigned word. */
static f32 actorDrawFrame(f32 frame, u32 count)
{
    if (frame >= (f32)count) return (f32)(count - 1U);
    if (frame < 0.0f) return 0.0f;
    return frame;
}

void actorDrawMotionBlend(actorWork *actor);

void actorDrawTextureRangeWithWrapOffset(actorWork *actor, u8 texture, u8 textureFrame, u32 extra);

typedef struct actorDrawSceneKey { s32 number, variant; u8 letter; } actorDrawSceneKey;
extern actorDrawSceneKey lbl_80311AC0;
extern s32 lbl_80347E68;
extern void fn_802947CC(s32);

void actorDrawTextureRange(actorWork *actor, u8 texture, u8 frame);

/* [V] A track contains signed command indices followed by signed coordinate
 * pairs; even zero strip/vertex counts take one iteration in the original. */
static s16 moonfishTrackShift(modelUvSnapshot *geometry, s32 axis, u32 delta, BOOL detect)
{
    s32 tracks = geometry->trackCount;
    modelUvSnapshotTrack *track = geometry->tracks;
    s16 overflow = 0;
    do {
        s32 words = track->wordCount - 1;
        s16 *indices = track->savedUvWords;
        do {
            s16 *command = track->polygonChunks + *indices++;
            s32 width = mldGetPolygonChunkStride((u8)command[0]);
            s32 strips = (s32)command[2] & ~0xC000U;
            words--;
            command += 3;
            do {
                s32 vertices = *command++;
                if (vertices < 0) vertices = -vertices;
                words -= vertices * 2;
                command += (s32)((u32)width * (u32)vertices);
                do {
                    s16 value = (s16)((u32)(s32)indices[axis] + delta);
                    indices[axis] = value;
                    if (detect && (value <= -0x4000 || value >= 0x800)) overflow = value;
                    indices += 2;
                } while (--vertices > 0);
            } while (--strips > 0);
        } while (words > 0);
        ++track;
    } while (--tracks > 0);
    return overflow;
}

void modelUvSnapshotShiftV(modelUvSnapshot *geometry, s32 delta);

void modelUvSnapshotShiftU(modelUvSnapshot *geometry, s32 delta);

extern void DCStoreRangeNoSync(void *, u32);
static s16 *moonfishCommandShift(s16 *command, u32 x, u32 y, s16 *overflow, BOOL detect)
{
    s32 opcode;
    do {
        s32 width, words;
        opcode = (u8)*command++;
        width = mldGetPolygonChunkStride(opcode);
        words = width >= 0 ? *command++ : (u16)width;
        if (width > 0 && opcode >= 0x41 && opcode < 0x49 && opcode != 0x43 && opcode != 0x46) {
            s32 strips = (s32)*command & ~0xC000U;
            s16 *strip = command + 1;
            do {
                s32 vertices = *strip;
                s16 *coordinate = strip + 2;
                if (vertices < 0) vertices = -vertices;
                do {
                    coordinate[0] = (s16)((u32)(s32)coordinate[0] + x);
                    if (detect && (coordinate[0] <= -0x4000 || coordinate[0] >= 0x4000)) overflow[0] = coordinate[0];
                    coordinate[1] = (s16)((u32)(s32)coordinate[1] + y);
                    if (detect && (coordinate[1] <= -0x4000 || coordinate[1] >= 0x4000)) overflow[1] = coordinate[1];
                    coordinate += width;
                } while (--vertices > 0);
                strip = coordinate - 1;
            } while (--strips > 0);
        }
        command += words;
    } while (opcode != 0xFF);
    return command;
}

void modelNodeOffsetUv(actorModelNode *node, void *xArgument, void *yArgument);

typedef struct characterInitialData {
    u8 name[11];
    u8 reservedB[4];
    s8 mp;
    u8 kind;
    u8 reserved11;
    s16 equipment[3];
    u8 reserved18[2];
    s16 current, maximum, hpGrowth;
    u8 reserved20[4];
    s16 effectE;
    u8 reserved26[2];
    u32 experience;
    f32 mpGrowth;
    u8 reserved30[4];
    s16 resistances[6];
    s16 properties[16];
    s16 stats[5];
    u8 reserved6A[2];
    f32 growth[5];
    s32 skillExperience[6];
} characterInitialData;
typedef struct playerRankRecord { u8 prefix[0x19]; u8 maximumScore; u8 tail[8]; } playerRankRecord;
typedef struct characterAbilityThreshold { s8 kind, level; } characterAbilityThreshold;
typedef struct characterProgressionTables {
    s32 characterExperienceThresholds[6][99];
    s16 skillExperienceThresholds[216];
    characterAbilityThreshold abilityThresholds[60];
    u8 reservedB70[4];
} characterProgressionTables;
typedef struct characterWeaponEvolution { s8 requiredProgress, nextWeapon, reserved, alternateWeapon; } characterWeaponEvolution;
extern const characterInitialData lbl_802C4860[];
extern const s8 lbl_802C9184[6][198];
extern const playerRankRecord lbl_802C8E54[];
extern const characterWeaponEvolution lbl_802C9628[];
extern characterProgressionTables *lbl_803474D8;
extern u32 lbl_80310B3C[];
extern void *memset(void *, s32, u32);
extern void memSwapWords(void *, void *, s32);
void characterRebuildFromExperience(s32);
s32 characterSetExperienceAndLevelUp(s32, u32);
void characterSetSkillExperience(s32, s32, s32);

static PartyRecord *inventoryActive(void) { return (PartyRecord *)gameState.party; }
static void inventoryFlag(u32 bit, BOOL value)
{
    if (value) lbl_80310B3C[bit >> 5] |= 1U << (bit & 31);
    else lbl_80310B3C[bit >> 5] &= ~(1U << (bit & 31));
}

/* NON_MATCHING: playerGetRankRecord - pass 1: typed rank-array stride changes multiply/address lowering. */
const playerRankRecord *playerGetRankRecord(void) { return &lbl_802C8E54[(s8)playerCalcRank()]; }

/* NON_MATCHING: characterInitFromTemplate - pass 1: typed template copies and counted arrays replace the original unrolled byte stores. */
void characterInitFromTemplate(s32 index)
{
    CharacterRecord *character = &gameState.characters[index];
    const characterInitialData *base = &lbl_802C4860[index];
    s32 i;
    for (i = 0; i < 11; ++i) character->name[i] = base->name[i];
    character->unkC = 0;
    character->currentMp = base->mp;
    character->maximumMp = base->mp;
    character->mpGrowth = (f32)base->mp;
    character->weaponElement = base->kind;
    character->tier = 0;
    character->currentHp = base->current;
    character->maximumHp = base->maximum;
    character->spiritGain = lbl_802C9184[index][0];
    character->stat1E = lbl_802C9184[index][1];
    character->stat20 = 1;
    character->stat22 = 0;
    for (i = 0; i < 5; ++i) character->stats[i] = base->stats[i];
    for (i = 0; i < 8; ++i) character->learnedSkillBits[i] = 0;
    character->experience = base->experience;
    for (i = 0; i < 6; ++i) character->skillExperience[i] = base->skillExperience[i];
    characterRebuildFromExperience(index);
}

/* NON_MATCHING: partyResetData - pass 1: typed party/inventory initialization uses counted copies instead of unrolled stores. */
#pragma dont_inline on
void partyResetData(PartyRecord *party)
{
    s32 i;
    memset(party->inventory.groups.weapons, -1, 0x140);
    memset(party->inventory.groups.armor, -1, 0x140);
    memset(party->inventory.groups.accessories, -1, 0x140);
    memset(party->inventory.groups.items, -1, 0x140);
    memset(party->inventory.groups.keyItems, -1, 0x140);
    memset(party->inventory.groups.shipWeapons, -1, 0xA0);
    memset(party->inventory.groups.shipAccessories, -1, 0xA0);
    memset(party->inventory.groups.shipItems, -1, 0x78);
    for (i = 0; i < 5; ++i) party->members[i] = -1;
    party->count = 0;
    /* Template byte/halfword source addresses are format fields, not text copies. */
    party->kind = (u8)lbl_802C4860[2].equipment[0];
    party->stage = party->progress = 0;
    for (i = 0; i < 17; ++i) party->name[i] = ((const u8 *)&lbl_802C5790[32])[i];
    party->value1A = party->value1C = party->value1E = 0;
    party->value20 = 100;
    party->money = party->value28 = 0;
}
#pragma dont_inline reset

/* NON_MATCHING: characterSetSkillExperience - pass 1: typed flat threshold/learned tables and structured searches change induction and bit-mask lowering. */
#pragma dont_inline on
void characterSetSkillExperience(s32 index, s32 skill, s32 experience)
{
    CharacterRecord *character = &gameState.characters[index];
    characterDerivedStats *derived = &lbl_8030B4D4.characters[index];
    s32 previousExperience = character->skillExperience[skill];
    s32 offset = index * 36 + skill * 6;
    s32 level, i;
    if (experience > 9999) experience = 9999;
    character->skillExperience[skill] = experience;
    character->skillLevels[skill] = 6;
    for (level = 0; level < 7; ++level) {
        s16 threshold = lbl_803474D8->skillExperienceThresholds[offset + level];
        if (threshold > experience) {
            character->skillLevels[skill] = (s8)level;
            derived->skillExperienceRemaining[skill] = (s32)((u32)(s32)threshold - (u32)experience);
            break;
        }
        if (threshold > previousExperience) {
            for (i = 0; i < 36; ++i) {
                if (lbl_803474D8->abilityThresholds[i].kind == skill && lbl_803474D8->abilityThresholds[i].level == level + 1) {
                    character->learnedSkillBits[i / 8] |= 1U << (i % 8);
                    break;
                }
            }
        }
    }
    if (character->skillLevels[skill] == 6) derived->skillExperienceRemaining[skill] = 0;
}
#pragma dont_inline reset

/* NON_MATCHING: characterUnlockTierAbilities - pass 1: typed learned-bit array and counted descriptor traversal change mask and loop registers. */
void characterUnlockTierAbilities(s32 index)
{
    CharacterRecord *character = &gameState.characters[index];
    s32 i;
    for (i = 36; i < 60; ++i) {
        if (lbl_803474D8->abilityThresholds[i].kind == index && lbl_803474D8->abilityThresholds[i].level <= character->tier)
            character->learnedSkillBits[i / 8] |= 1U << (i % 8);
    }
}

/* NON_MATCHING: characterRebuildFromExperience - pass 1: typed experience/skill arrays and a shared learned-bit traversal change inline expansion. */
void characterRebuildFromExperience(s32 index)
{
    CharacterRecord *character = &gameState.characters[index];
    u32 experience = character->experience;
    s32 skill;
    character->experience = 0;
    characterSetExperienceAndLevelUp(index, 0);
    characterSetExperienceAndLevelUp(index, experience);
    for (skill = 0; skill < 6; ++skill) {
        s32 previousSkillExperience = character->skillExperience[skill];
        character->skillExperience[skill] = 0;
        characterSetSkillExperience(index, skill, 0);
        characterSetSkillExperience(index, skill, previousSkillExperience);
    }
    characterUnlockTierAbilities(index);
}

/* NON_MATCHING: partyRemoveMemberAndOwnedEquipment - pass 1: typed party compaction replaces the compiler's unrolled byte-shift loop. */
BOOL partyRemoveMemberAndOwnedEquipment(s32 index)
{
    s32 i, j;
    CharacterRecord *character = &gameState.characters[index];
    inventoryFlag((u32)index + 0x408U, 0);
    inventoryFlag((u32)index + 0x402U, 1);
    for (i = 0; i < 4; ++i) {
        if (gameState.party[i] == index) {
            for (j = i; j < 3; ++j) gameState.party[j] = gameState.party[j + 1];
            gameState.party[3] = -1;
            lbl_8030B4D4.partyCount = (s8)((u8)lbl_8030B4D4.partyCount - 1U);
            inventoryRemoveGroup0Item(character->weaponId);
            inventoryRemoveItemGroup1(character->armorId);
            inventoryRemoveItemFromGroup2(character->accessoryId);
            partyRecalcDerivedStats();
            if (index == 2) gameState.flagsB50 &= ~4U;
            return 1;
        }
    }
    return 0;
}

/* NON_MATCHING: partyRemoveMemberAndClearSecondaryEquipment - pass 1: typed party compaction replaces the compiler's unrolled byte-shift loop. */
BOOL partyRemoveMemberAndClearSecondaryEquipment(s32 index)
{
    s32 i, j;
    CharacterRecord *character = &gameState.characters[index];
    inventoryFlag((u32)index + 0x408U, 0);
    inventoryFlag((u32)index + 0x402U, 1);
    for (i = 0; i < 4; ++i) {
        if (gameState.party[i] == index) {
            for (j = i; j < 3; ++j) gameState.party[j] = gameState.party[j + 1];
            gameState.party[3] = -1;
            lbl_8030B4D4.partyCount = (s8)((u8)lbl_8030B4D4.partyCount - 1U);
            inventoryRemoveGroup0Item(character->weaponId);
            character->armorId = character->accessoryId = -1;
            partyRecalcDerivedStats();
            if (index == 2) gameState.flagsB50 &= ~4U;
            return 1;
        }
    }
    return 0;
}

/* NON_MATCHING: partyAddMemberFromTemplate - pass 1: typed character/template indexing and flag helper change address and mask registers. */
BOOL partyAddMemberFromTemplate(s32 index)
{
    const characterInitialData *base = &lbl_802C4860[index];
    CharacterRecord *character = &gameState.characters[index];
    inventoryFlag((u32)index + 0x408U, 1);
    inventoryFlag((u32)index + 0x402U, 1);
    inventoryAddItemToGroup0(base->equipment[0]); character->weaponId = base->equipment[0];
    inventoryAddItemToGroup1(base->equipment[1]); character->armorId = base->equipment[1];
    inventoryAddItemToGroup2(base->equipment[2]); character->accessoryId = base->equipment[2];
    if (partyInsertCharacter(index)) {
        if (index == 2) gameState.flagsB50 |= 4;
        return 1;
    }
    inventoryRemoveGroup0Item(base->equipment[0]);
    inventoryRemoveItemGroup1(base->equipment[1]);
    inventoryRemoveItemFromGroup2(base->equipment[2]);
    return 0;
}

/* [V] One bit of the learned table, tested with a signed quotient and remainder. A negative skill makes
 * the shift count 57 to 63, for which the console's shift gives 0; C leaves such a count undefined, so
 * other compilers get the same result spelled out. */
BOOL characterHasLearnedSkill(const CharacterRecord *character, s8 skill)
{
#ifdef __MWERKS__
    return ((s8)character->learnedSkillBits[skill / 8] & (1 << (skill % 8))) != 0;
#else
    s32 remainder = skill % 8;
    u32 shift = (u32)remainder & 63U;
    u32 mask = shift < 32 ? 1U << shift : 0U;
    return ((u32)(s32)(s8)character->learnedSkillBits[skill / 8] & mask) != 0;
#endif
}

typedef struct ResourceEntry { s32 id; u32 offset; } ResourceEntry;
typedef struct ResourceGroup { s16 id; s8 members[8]; } ResourceGroup;
typedef struct ResourceTable { ResourceEntry entries[84]; ResourceGroup groups[1]; } ResourceTable;
typedef struct ResourceRecord { u8 prefix[0x15]; u8 kind; } ResourceRecord;
extern ResourceTable *lbl_803474B8;
extern const char lbl_802D468C[];
extern void debugPrintf(const char *, ...);

/* NON_MATCHING: fn_801F53A4 - pass 1: typed resource/group records and structured lookup change loop and error-path registers. */
BOOL fn_801F53A4(s32 group)
{
    ResourceTable *resources = lbl_803474B8;
    s32 memberIndex, recordIndex;
    for (memberIndex = 0; memberIndex < 8; ++memberIndex) {
        s8 memberId = resources->groups[group].members[memberIndex];
        ResourceRecord *memberRecord = 0;
        if (memberId == -1) break;
        for (recordIndex = 0; recordIndex < 84; ++recordIndex) {
            if (resources->entries[recordIndex].id == memberId) {
                memberRecord = (ResourceRecord *)((u8 *)lbl_803474B8 + resources->entries[recordIndex].offset);
                break;
            }
        }
        if (recordIndex == 84) debugPrintf(lbl_802D468C, resources->entries + 84, memberId);
        if (memberRecord->kind != 1) return 0;
    }
    return 1;
}

static s16 inventoryEquipmentEffect(CharacterRecord *character, s32 kind)
{
    s16 total = 0;
    if (character->weaponId != -1) total = (s16)itemGetEffectValue(character->weaponId, kind);
    if (character->armorId != -1) total = (s16)((u32)(s32)total + (u32)itemGetEffectValue(character->armorId, kind));
    if (character->accessoryId != -1) total = (s16)((u32)(s32)total + (u32)itemGetEffectValue(character->accessoryId, kind));
    return total;
}

void characterCalcBattleStats(characterDerivedStats *derived, s32 index);

static BOOL inventoryHasEffect(const ItemEffect *effects, u8 kind)
{
    s32 i;
    for (i = 0; i < 4; ++i) if ((u8)effects[i].kind == kind) return 1;
    return 0;
}

/* NON_MATCHING: charRecalcDerivedStats - pass 1: typed derived-state arrays and shared effect helpers replace unrolled field and flag blocks. */
void charRecalcDerivedStats(s32 index)
{
    CharacterRecord *character = &gameState.characters[index];
    characterDerivedStats *derived = &lbl_8030B4D4.characters[index];
    const characterInitialData *base = &lbl_802C4860[index];
    const ItemEffect *effects;
    s32 i, j;
    s16 value;
    derived->experienceRemaining = (s32)((u32)lbl_803474D8->characterExperienceThresholds[index][character->level] - character->experience);
    for (i = 0; i < 6; ++i)
        derived->skillExperienceRemaining[i] = (s32)((u32)(s32)lbl_803474D8->skillExperienceThresholds[index * 36 + i * 6 + character->skillLevels[i]] - (u32)character->skillExperience[i]);
    derived->effect0 = inventoryEquipmentEffect(character, 0x48);
    derived->maximumHp = character->maximumHp;
    derived->maximumHp = (s16)(derived->maximumHp + inventoryEquipmentEffect(character, 0x4C));
    if (derived->maximumHp > 9999) derived->maximumHp = 9999;
    derived->aggregate8 = character->stat1E;
    derived->aggregate8 = (s16)(derived->aggregate8 + inventoryEquipmentEffect(character, 0x4B));
    derived->aggregate6 = character->spiritGain;
    derived->aggregate6 = (s16)(derived->aggregate6 + inventoryEquipmentEffect(character, 0x4A));
    if (derived->aggregate6 > derived->aggregate8) derived->aggregate6 = derived->aggregate8;
    derived->effectE = base->effectE;
    derived->effectE = (s16)(derived->effectE + inventoryEquipmentEffect(character, 0x49));
    for (i = 0; i < 6; ++i) {
        derived->resistances[i] = base->resistances[i];
        derived->resistances[i] = (s16)(derived->resistances[i] + inventoryEquipmentEffect(character, 0x20 + i));
    }
    for (i = 0; i < 16; ++i) {
        derived->properties[i] = base->properties[i];
        derived->properties[i] = (s16)(derived->properties[i] + inventoryEquipmentEffect(character, 0x30 + i));
    }
    for (i = 0; i < 5; ++i) {
        derived->stats[i] = character->stats[i];
        derived->stats[i] = (s16)(derived->stats[i] + inventoryEquipmentEffect(character, i));
        if (derived->stats[i] > 999) derived->stats[i] = 999;
    }
    characterCalcBattleStats(derived, index);
    effects = lbl_802C6E10[character->accessoryId - 0xA0].effects;
    for (i = 0; i < 5; ++i) {
        u8 kind;
        s8 modifier = -1;
        switch (i) { case 0: kind = 0x50; break; case 1: kind = 0x52; break; case 2: kind = 0x51; break; case 3: kind = 0x53; break; case 4: kind = 0x54; break; }
        for (j = 0; j < 4; ++j) {
            if ((u8)effects[j].kind == kind) { modifier = (s8)effects[j].value; break; }
        }
        if (modifier != -1) lbl_8030B4D4.modifiers[i] = modifier;
    }
    derived->flags &= 0xFFF8FFB3U;
    derived->flags &= ~0x10000U;
    if ((character->armorId != -1 && inventoryHasEffect(lbl_802C6190[character->armorId - 0x50].effects, 0x44)) ||
        (character->accessoryId != -1 && inventoryHasEffect(lbl_802C6E10[character->accessoryId - 0xA0].effects, 0x44))) derived->flags |= 0x10000;
    if (inventoryEquipmentEffect(character, 0x40) != 0) derived->flags |= 8;
    if (inventoryEquipmentEffect(character, 0x41) != 0) derived->flags |= 4;
    if (inventoryEquipmentEffect(character, 0x42) != 0) derived->flags |= 0x40;
    value = inventoryEquipmentEffect(character, 0x4E);
    if ((s8)value != 0) { derived->flags |= 0x40000; derived->effectA = (s8)value; }
    derived->effectC = 0;
    value = inventoryEquipmentEffect(character, 0x4D);
    if ((s8)value != 0) { derived->flags |= 0x20000; derived->effectC = (s8)value; }
    value = inventoryEquipmentEffect(character, 0x4F);
    for (i = 0; i < 16; ++i) derived->properties[i] = (s16)(derived->properties[i] + (s8)value);
}

/* NON_MATCHING: characterCalcBattleStats - pass 1: shared effect accumulation and typed stat arrays replace repeated equipment-query blocks. */
void characterCalcBattleStats(characterDerivedStats *derived, s32 index)
{
    CharacterRecord *character = &gameState.characters[index];
    s32 i;
    for (i = 0; i < 5; ++i) {
        s16 base;
        switch (i) {
        case 0: base = derived->stats[0]; break;
        case 1: case 2: base = derived->stats[2]; break;
        case 3: base = 0; break;
        case 4: base = derived->stats[3]; break;
        }
        derived->battleStats[i] = base;
        derived->battleStats[i] = (s16)(derived->battleStats[i] + inventoryEquipmentEffect(character, 0x10 + i));
        if (derived->battleStats[i] > 999) derived->battleStats[i] = 999;
    }
}

extern const f32 lbl_8034C140, lbl_8034C144, lbl_8034C148, lbl_8034C14C, lbl_8034C150;
#pragma fp_contract off
/* NON_MATCHING: characterSetExperienceAndLevelUp - Typed progression arrays change conversion scheduling and loop lowering. */
s32 characterSetExperienceAndLevelUp(s32 index, u32 experience)
{
    CharacterRecord *character = &gameState.characters[index];
    characterDerivedStats *derived = &lbl_8030B4D4.characters[index];
    const characterInitialData *base = &lbl_802C4860[index];
    u32 previousExperience = character->experience;
    s32 level, levelsGained = 0, i;
    if ((s32)experience > 99999999) experience = 99999999;
    character->experience = experience;
    for (level = 0; level < 99; ++level) {
        s32 threshold = lbl_803474D8->characterExperienceThresholds[index][level];
        if (threshold > (s32)experience) break;
        if (threshold > (s32)previousExperience) {
            s8 mp;
            s32 hp;
            ++levelsGained;
            for (i = 0; i < 5; ++i) {
                f32 nominal = base->growth[i] * (f32)level;
                f32 minimum, random, result;
                s16 difference;
                nominal = nominal + (f32)base->stats[i];
                minimum = nominal * lbl_8034C140;
                random = lbl_8034C148 * (f32)rand();
                random = lbl_8034C144 * random;
                result = nominal * random;
                result = result + minimum;
                difference = (s16)(f32)(result - (f32)character->stats[i]);
                if (difference <= 0 || (f32)difference >= (f32)(lbl_8034C14C * base->growth[i])) {
                    minimum = nominal * lbl_8034C140;
                    random = lbl_8034C148 * (f32)rand();
                    random = lbl_8034C144 * random;
                    result = nominal * random;
                    result = result + minimum;
                }
                if (result < (f32)character->stats[i]) result = (f32)character->stats[i];
                if (result > lbl_8034C150) result = lbl_8034C150;
                character->stats[i] = (s16)result;
            }
            character->mpGrowth = character->mpGrowth + base->mpGrowth;
            mp = (s8)character->mpGrowth;
            if (mp > 99) { mp = 99; character->mpGrowth = 99.0f; }
            character->currentMp = (s8)((u8)character->currentMp + (u32)(s32)(s8)(mp - (u8)character->maximumMp));
            character->maximumMp = mp;
            if (character->currentMp > character->maximumMp) character->currentMp = character->maximumMp;
            {
                f32 random = lbl_8034C148 * (f32)rand();
                f32 result = (f32)character->stats[2] * random;
                result = result * lbl_8034C154;
                hp = (s32)((u32)(s32)result + (u32)(s32)base->hpGrowth);
            }
            character->maximumHp = (s16)((u32)(s32)character->maximumHp + (u32)hp);
            if (character->maximumHp > 9999) {
                hp = (s32)((u32)hp - (u32)(character->maximumHp - 9999));
                character->maximumHp = 9999;
            }
            character->currentHp = (s16)((u32)(s32)character->currentHp + (u32)hp);
            character->stat1E = lbl_802C9184[index][level * 2 + 1];
            character->spiritGain = lbl_802C9184[index][level * 2];
        }
    }
    character->level = (s8)level;
    /* The bgt edge requires level > 99, unreachable after the counted loop. */
    derived->experienceRemaining = -1;
    return levelsGained;
}
#pragma fp_contract on



extern const u32 lbl_802D4638[6][7];
/* NON_MATCHING: partyAddMember - pass 1: typed party/template arrays and structured progression loops change pointer induction. */
BOOL partyAddMember(s32 index)
{
    CharacterRecord *character = &gameState.characters[index];
    s32 i, j;
    inventoryFlag((u32)index + 0x408U, 1);
    inventoryFlag((u32)index + 0x402U, 1);
    inventoryAddItemToGroup0(character->weaponId);
    if (character->armorId != -1) inventoryAddItemToGroup1(character->armorId);
    if (character->accessoryId != -1) inventoryAddItemToGroup2(character->accessoryId);
    if (partyInsertCharacter(index)) {
        if (index == 2) gameState.flagsB50 |= 4;
        if (index == 5 && lbl_80311AC0.variant == 0x11) {
            for (i = 3; i <= 5; ++i) {
                CharacterRecord *other = &gameState.characters[i];
                characterSetExperienceAndLevelUp(i, other->experience + lbl_802D4638[i - 3][0]);
                for (j = 0; j < 6; ++j) characterSetSkillExperience(i, j, (s32)((u32)other->skillExperience[j] + lbl_802D4638[i - 3][j + 1]));
            }
            for (i = 3; i <= 5; ++i) {
                gameState.characters[i].currentHp = gameState.characters[i].maximumHp;
                gameState.characters[i].currentMp = gameState.characters[i].maximumMp;
            }
        }
        partyRecalcDerivedStats();
        return 1;
    }
    inventoryRemoveGroup0Item(character->weaponId);
    return 0;
}

/* NON_MATCHING: partyMergeBackup - pass 1: typed inventory/party loops replace eight duplicated inventory transfers and unrolled sorting. */
void partyMergeBackup(void)
{
    PartyRecord *active = inventoryActive();
    PartyRecord *backup = &gameState.backup;
    s32 group, i, j;
    active->money += backup->money;
    active->count = (u8)(active->count + backup->count);
    active->value1C = (s16)(active->value1C + backup->value1C);
    active->value1E = (s16)(active->value1E + backup->value1E);
    active->value28 += backup->value28;
    for (group = 0; group < 8; ++group) {
        InventoryEntry *entries;
        s32 capacity;
        switch (group) {
        case 0: entries = backup->inventory.groups.weapons; capacity = 80; break;
        case 1: entries = backup->inventory.groups.armor; capacity = 80; break;
        case 2: entries = backup->inventory.groups.accessories; capacity = 80; break;
        case 3: entries = backup->inventory.groups.items; capacity = 80; break;
        case 4: entries = backup->inventory.groups.keyItems; capacity = 80; break;
        case 5: entries = backup->inventory.groups.shipWeapons; capacity = 40; break;
        case 6: entries = backup->inventory.groups.shipAccessories; capacity = 40; break;
        case 7: entries = backup->inventory.groups.shipItems; capacity = 30; break;
        }
        for (i = 0; i < capacity; ++i) {
            s16 item = entries[i].item;
            s8 count = entries[i].count;
            if (item != -1) for (j = 0; j < count; ++j) inventoryAddItemToGroup(item, group);
        }
    }
    for (i = 0; i < 4; ++i) {
        s8 member = backup->members[i];
        if (member != -1) {
            for (j = 0; j < 4; ++j) {
                if (active->members[j] == -1) {
                    if (member == 2) gameState.flagsB50 |= 4;
                    active->members[j] = member;
                    inventoryFlag((u32)(s32)member + 0x408U, 1);
                    lbl_8030B4D4.partyCount = (s8)((u8)lbl_8030B4D4.partyCount + 1U);
                    break;
                }
            }
        }
    }
    for (i = 0; i < 4; ++i) for (j = 0; j < 3; ++j) {
        s8 left = active->members[j], right = active->members[j + 1];
        if (right != -1 && left > right) { active->members[j] = right; active->members[j + 1] = left; }
    }
    partyResetData(backup);
    partyRecalcDerivedStats();
}

/* NON_MATCHING: partySwapActiveWithBackup - pass 1: typed party copying and flag loops replace unrolled member masks and byte copies. */
void partySwapActiveWithBackup(void)
{
    PartyRecord *active = inventoryActive();
    PartyRecord *backup = &gameState.backup;
    s32 i;
    backup->kind = active->kind;
    backup->stage = active->stage;
    backup->progress = active->progress;
    backup->value20 = active->value20;
    for (i = 0; i < 17; ++i) backup->name[i] = active->name[i];
    backup->value20 = active->value20;
    for (i = 0; i < 4; ++i) if (active->members[i] != -1) {
        inventoryFlag((u32)(s32)active->members[i] + 0x408U, 0);
        if (active->members[i] == 2) gameState.flagsB50 &= ~4U;
    }
    memSwapWords(active, backup, 0x82C);
    lbl_8030B4D4.partyCount = 0;
    for (i = 0; i < 4; ++i) if (active->members[i] != -1) {
        lbl_8030B4D4.partyCount = (s8)((u8)lbl_8030B4D4.partyCount + 1U);
        inventoryFlag((u32)(s32)active->members[i] + 0x408U, 1);
        if (active->members[i] == 2) gameState.flagsB50 |= 4;
    }
    partyRecalcDerivedStats();
}

void characterEvolveWeapon(s32 item);

static u32 inventoryWordShift(u32 value, u32 amount)
{
    return (amount & 32) ? 0 : value << (amount & 31);
}

/* NON_MATCHING: itemGetEquipAvailability - pass 1: typed compatibility records and counted equipment scans replace repeated party cases. */
s32 itemGetEquipAvailability(s32 index, s32 itemWord)
{
    s16 item = (s16)itemWord;
    s32 group = itemGetCategory(item);
    s32 count = inventoryGetItemCount(item);
    s32 i;
    switch (group) {
    case 0:
        return index == lbl_802C5790[item].owner ? 2 : 0;
    case 1: case 2:
        {
            s8 allowed = group == 1 ? lbl_802C6190[(s16)(itemWord - 0x50)].owner : lbl_802C6E10[(s16)(itemWord - 0xA0)].owner;
            if (!(inventoryWordShift(1, 5U - (u32)index) & (u32)(s32)allowed)) return 0;
            for (i = 0; i < 4; ++i) {
                s8 member = gameState.party[i];
                CharacterRecord *character = &gameState.characters[member];
                s16 equipped = group == 1 ? character->armorId : character->accessoryId;
                if (item == equipped && index != member) {
                    count = (s32)((u32)count - 1U);
                    if ((s8)count <= 0) return 1;
                }
            }
            return 2;
        }
    case 5:
        {
            const ShipWeaponRecord *record;
            if (gameState.ship.id == -1) return 0;
            record = &lbl_802D7E4C[(s16)(itemWord - 0x190)];
            if (!(inventoryWordShift(1, 5U - (u32)(s32)gameState.ship.id) & (u32)(s32)record->owner)) return 0;
            if (index == 4) return record->kind == 3 ? 1 : 0;
            if (record->kind == 3) return 0;
            for (i = 0; i < 5; ++i) if (gameState.ship.cannons[i] == item && index != i) {
                count = (s32)((u32)count - 1U);
                if ((s8)count <= 0) return 1;
            }
            return 2;
        }
    case 6:
        if (gameState.ship.id == -1) return 0;
        if (!(inventoryWordShift(1, 5U - (u32)(s32)gameState.ship.id) & (u32)(s32)lbl_802D83EC[(s16)(itemWord - 0x1B8)].owner)) return 0;
        for (i = 0; i < 3; ++i) if (gameState.ship.accessories[i] == item && index != i) {
            count = (s32)((u32)count - 1U);
            if ((s8)count <= 0) return 1;
        }
        return 2;
    }
    return 0;
}

typedef struct menuItemRow {
    u8 enabled;
    s8 count;
    s8 owner;
    u8 reserved3;
    s16 magnitude, item, effect, key;
    const void *data;
    void *text;
} menuItemRow;
typedef struct menuItemList {
    s32 subjectIndex, category;
    s8 pageIndex;
    u8 pageCount, listMode;
    s8 unlockCost;
    s32 nextUnlockRow;
    menuItemRow rows[6];
} menuItemList;
typedef struct characterAbilityRecord {
    u8 prefix[0x11];
    s8 owner;
    s16 key;
    u8 flags;
    s8 effect;
    u8 magnitude;
    s8 character;
    u8 reserved18[4];
    s16 healAmount;
    u8 reserved1E[0xC];
    s16 shipHealAmount;
    u8 reserved2C[4];
} characterAbilityRecord;
extern const characterAbilityRecord lbl_802C4BF0[];
extern const void *lbl_802F6DD0[];
extern const s16 lbl_8034C138;
typedef struct playerRankProgress {
    u8 prefix[6]; s8 mode; u8 reserved7[0x2C];
    u8 achievement33; u8 reserved34[0x1A];
    u8 littleEndian[4]; u8 reserved52[0x17];
    u8 override69; u8 reserved6A[2]; u8 achievement6C; s8 achievement6D;
} playerRankProgress;
extern playerRankProgress lbl_80310A1C;
static void inventoryMenuClear(menuItemList *menu, BOOL keys)
{
    s32 i;
    for (i = 0; i < 6; ++i) {
        menu->rows[i].item = -1;
        if (keys) menu->rows[i].key = 10000;
        menu->rows[i].enabled = 0;
        menu->rows[i].data = 0;
        menu->rows[i].text = 0;
    }
}
static void inventoryMenuSort(menuItemList *menu)
{
    qsort(menu->rows, 6, 0x14, (s32 (*)(const void *, const void *))sortRecordCompareByKey);
}

/* NON_MATCHING: menuFillEquipmentItemPage - pass 1: typed menu rows and structured eligibility scan change page-count and equipment dispatch registers. */
void menuFillEquipmentItemPage(menuItemList *menu, const InventoryEntry *entries, s32 capacity, s32 type)
{
    s32 i, total = 0, emitted = 0;
    s32 index = menu->subjectIndex;
    CharacterRecord *character = &gameState.characters[index];
    for (i = 0; i < capacity; ++i) {
        s16 item = entries[i].item;
        if (item != -1 && itemGetEquipAvailability(index, item) == 2) {
            if (menu->pageIndex * 6 <= total && emitted < 6) {
                menuItemRow *row = &menu->rows[emitted++];
                row->item = item;
                row->enabled = 1;
                row->count = -2;
                row->data = itemGetName(item);
                row->text = itemGetHelpText(item);
                switch (type) {
                case 1: if (item == character->weaponId) row->count = -1; row->owner = lbl_802C5790[item].owner; break;
                case 2: if (item == character->armorId) row->count = -1; break;
                case 3: if (item == character->accessoryId) row->count = -1; break;
                case 6: if (item == gameState.ship.cannons[index]) row->count = -1; break;
                case 7: if (item == gameState.ship.accessories[index]) row->count = -1; break;
                }
            }
            ++total;
        }
    }
    menu->pageCount = (u8)(total / 6 + (total % 6 != 0));
}

/* NON_MATCHING: menuBuildEquipmentItemList - pass 1: typed inventory selection and shared menu reset/search replace five repeated category paths. */
void menuBuildEquipmentItemList(menuItemList *menu)
{
    InventoryEntry *entries;
    s32 capacity, i;
    s32 type = menu->category;
    menu->listMode = 0;
    inventoryMenuClear(menu, 0);
    switch (type) {
    case 1: entries = gameState.inventory.groups.weapons; capacity = 80; break;
    case 2: entries = gameState.inventory.groups.armor; capacity = 80; break;
    case 3: entries = gameState.inventory.groups.accessories; capacity = 80; break;
    case 6: entries = gameState.inventory.groups.shipWeapons; capacity = 40; break;
    case 7: entries = gameState.inventory.groups.shipAccessories; capacity = 40; break;
    default: return;
    }
    for (i = 0; i < capacity; ++i) if (entries[i].item != -1 && itemGetEquipAvailability(menu->subjectIndex, entries[i].item) == 2) break;
    if (i == capacity) { menu->category = -1; return; }
    menuFillEquipmentItemPage(menu, entries, capacity, type);
}

/* NON_MATCHING: menuFillInventoryPageRows - pass 1: typed menu/item records and counted party scan replace byte-pointer category lowering. */
void menuFillInventoryPageRows(menuItemList *menu, const InventoryEntry *entries, s32 capacity, s32 type)
{
    s32 i, total = 0, emitted = 0, j;
    for (i = 0; i < capacity; ++i) {
        s16 item = entries[i].item;
        if (item != -1) {
            if (menu->pageIndex * 6 <= total && emitted < 6) {
                menuItemRow *row = &menu->rows[emitted++];
                row->item = item;
                row->enabled = 0;
                row->count = entries[i].count;
                switch (type) {
                case 0:
                    {
                        s16 offset = (s16)(item - 0xF0);
                        const UsableItemRecord *record = &lbl_802C7C34[offset];
                        row->data = record;
                        row->text = (void *)lbl_802F6DD0[offset];
                        row->owner = -1;
                        row->magnitude = record->magnitude;
                        row->effect = record->effect;
                        if (record->flags & 4) {
                            if (record->effect == 0x35 || record->effect == 0x4B || record->effect == 0x4C) {
                                for (j = 0; j < 4; ++j) if (gameState.party[j] == 2) { row->enabled = 1; break; }
                            } else row->enabled = 1;
                        }
                    }
                    break;
                case 4:
                    {
                        s32 group = itemGetCategory(item);
                        row->data = itemGetName(item);
                        row->text = itemGetHelpText(item);
                        row->magnitude = 0xF0;
                        if (group == 7) {
                            const ShipItemRecord *record = &lbl_802D8A2C[(s16)(item - 0x1E0)];
                            row->effect = record->effect;
                            if ((record->flags & 4) && gameState.ship.id != -1 &&
                                (lbl_80310A1C.mode < 0 || lbl_80310A1C.mode > 4) && lbl_80310A1C.mode != 12) row->enabled = 1;
                        }
                    }
                    break;
                case 1:
                    row->owner = lbl_802C5790[item].owner;
                    /* fallthrough */
                default:
                    row->data = itemGetName(item);
                    row->text = itemGetHelpText(item);
                    break;
                }
            }
            ++total;
        }
    }
    menu->pageCount = (u8)(total / 6 + (total % 6 != 0));
}

/* NON_MATCHING: menuBuildLearnedSpellList - pass 1: typed spell/menu arrays and shared learned-bit test replace unrolled eligibility scans. */
void menuBuildLearnedSpellList(menuItemList *menu)
{
    CharacterRecord *character = &gameState.characters[menu->subjectIndex];
    s32 i, emitted = 0;
    s32 type = menu->category;
    menu->listMode = 0;
    inventoryMenuClear(menu, 1);
    for (i = 0; i < 36; ++i) if (characterHasLearnedSkill(character, (s8)i) && type == lbl_802C4BF0[i].owner) break;
    if (i == 36) { menu->category = -1; menu->pageCount = 0; return; }
    for (i = 0; i < 36; ++i) {
        const characterAbilityRecord *spell = &lbl_802C4BF0[i];
        if (characterHasLearnedSkill(character, (s8)i) && spell->owner == type) {
            menuItemRow *row = &menu->rows[emitted++];
            row->enabled = (spell->flags & 4) && character->currentMp > 0 ? 1 : 0;
            row->item = (s16)i;
            row->count = -2;
            row->magnitude = spell->magnitude;
            row->effect = spell->effect;
            row->data = spell;
            row->key = spell->key;
            row->text = lbl_802F6918[i];
        }
    }
    inventoryMenuSort(menu);
}

/* NON_MATCHING: menuBuildSpecialAbilityList - pass 1: typed spell/menu records, learned tests and structured selection change register lifetimes. */
void menuBuildSpecialAbilityList(menuItemList *menu)
{
    CharacterRecord *character = &gameState.characters[menu->subjectIndex];
    s32 start, end, i, emitted = 0;
    menu->listMode = 1;
    menu->nextUnlockRow = -1;
    inventoryMenuClear(menu, 1);
    if (menu->category == 0) { start = 36; end = 59; }
    else if (menu->category == 1 && (character->learnedSkillBits[7] & 0x30)) { start = 60; end = 61; }
    else { menu->category = -1; return; }
    for (i = start; i <= end; ++i) {
        const characterAbilityRecord *spell = &lbl_802C4BF0[i];
        if (spell->character == menu->subjectIndex) {
            menuItemRow *row = &menu->rows[emitted++];
            row->item = (s16)i;
            row->count = -2;
            row->magnitude = spell->magnitude;
            row->effect = spell->effect;
            row->key = lbl_803474D8->abilityThresholds[i].level;
            if (characterHasLearnedSkill(character, (s8)i)) {
                row->enabled = 1; row->data = spell; row->text = lbl_802F6918[i];
            } else if (menu->category == 0) {
                row->enabled = 0; row->data = &lbl_8034C138; row->text = lbl_802F6918[i];
            }
        }
    }
    inventoryMenuSort(menu);
    menu->unlockCost = 99;
    for (i = 0; i < 6; ++i) {
        menuItemRow *row = &menu->rows[i];
        if (row->item != -1 && !characterHasLearnedSkill(character, (s8)row->item) && menu->category == 0) {
            s32 difference = row->key - character->tier;
            if (difference < menu->unlockCost) { menu->nextUnlockRow = i; menu->unlockCost = (s8)difference; }
        }
    }
    if (menu->nextUnlockRow != -1 && (s8)inventoryGetItemCount(0x102) - menu->unlockCost >= 0) menu->rows[menu->nextUnlockRow].enabled = 1;
}

/* NON_MATCHING: spellApplyHeal - pass 1: typed spell/character fields and explicit word wrap change branch and clamp sharing. */
#pragma dont_inline on
void spellApplyHeal(s32 source, s32 target, s32 spellIndex)
{
    const characterAbilityRecord *spell = &lbl_802C4BF0[spellIndex];
    if (target == 6) {
        if ((u8)spell->effect == 0x1F) {
            gameState.ship.currentHp = (s32)((u32)gameState.ship.currentHp + (u32)(spell->shipHealAmount * 10));
            if (gameState.ship.currentHp > lbl_8030B4D4.shipMaximumHp) gameState.ship.currentHp = lbl_8030B4D4.shipMaximumHp;
        } else gameState.ship.currentHp = lbl_8030B4D4.shipMaximumHp;
    } else {
        CharacterRecord *character = &gameState.characters[target];
        if ((u8)spell->effect == 0x1F) {
            character->currentHp = (s16)(character->currentHp + spell->healAmount);
            if (character->currentHp > character->maximumHp) character->currentHp = character->maximumHp;
        } else character->currentHp = character->maximumHp;
    }
}
#pragma dont_inline reset

/* NON_MATCHING: menuBuildInventoryItemList - pass 1: typed inventory selection replaces six unrolled ten-entry existence scans. */
void menuBuildInventoryItemList(menuItemList *menu)
{
    InventoryEntry *entries;
    s32 capacity, i, type = menu->category;
    menu->listMode = 0;
    inventoryMenuClear(menu, 0);
    switch (type) {
    case 0: entries = gameState.inventory.groups.items; capacity = 80; break;
    case 1: entries = gameState.inventory.groups.weapons; capacity = 80; break;
    case 2: entries = gameState.inventory.groups.armor; capacity = 80; break;
    case 3: entries = gameState.inventory.groups.accessories; capacity = 80; break;
    case 4: entries = &gameState.inventory.entries[400]; capacity = 110; break;
    case 5: entries = gameState.inventory.groups.keyItems; capacity = 80; break;
    default: return;
    }
    for (i = 0; i < capacity; ++i) if (entries[i].item != -1) break;
    if (i == capacity) { menu->category = -1; return; }
    menuFillInventoryPageRows(menu, entries, capacity, type);
}

extern void shipRecalcStats(void);
static void inventoryConsume(s16 item, s8 chance)
{
    /* rand is exactly 0..32767; constant divisor 100 cannot overflow. */
    if (chance != 0 && chance > rand() % 100) inventoryRemoveItem(item);
}

/* NON_MATCHING: itemApplyShipConsumableEffect - pass 1: typed vehicle/item fields and shared consumption helper merge repeated RNG paths. */
#pragma dont_inline on
BOOL itemApplyShipConsumableEffect(s32 itemWord, s16 effect)
{
    s16 item = (s16)itemWord;
    switch (effect) {
    case 0x64:
        gameState.ship.currentHp = (s32)((u32)gameState.ship.currentHp + (u32)(lbl_802D8A2C[itemWord - 0x1E0].amount * 10));
        if (gameState.ship.currentHp > lbl_8030B4D4.shipMaximumHp) gameState.ship.currentHp = lbl_8030B4D4.shipMaximumHp;
        if (item >= 0x1E0 && item <= 0x1FD) inventoryConsume(item, lbl_802D8A2C[item - 0x1E0].consume);
        break;
    case 0x65:
        gameState.ship.currentHp = lbl_8030B4D4.shipMaximumHp;
        if (item >= 0x1E0 && item <= 0x1FD) inventoryConsume(item, lbl_802D8A2C[item - 0x1E0].consume);
        break;
    case 0x73:
        gameState.ship.level = (u8)((u8)gameState.ship.level + 1U);
        shipRecalcStats();
        if (item >= 0x1E0 && item <= 0x1FD) inventoryConsume(item, lbl_802D8A2C[item - 0x1E0].consume);
        break;
    }
    partyRecalcDerivedStats();
    return 1;
}
#pragma dont_inline reset

static void inventoryRestore(CharacterRecord *character, const UsableItemRecord *record, BOOL hp, BOOL mp)
{
    if (hp) {
        switch (record->effect) {
        case 0x32: case 0x1F:
            character->currentHp = (s16)(character->currentHp + record->amount);
            if (character->currentHp > character->maximumHp) character->currentHp = character->maximumHp;
            break;
        case 0x33: case 0x20: character->currentHp = character->maximumHp; break;
        }
    }
    if (mp) {
        switch (record->effect) {
        case 0x32: case 0x30:
            character->currentMp = (s8)((u8)character->currentMp + record->amount);
            if (character->currentMp > character->maximumMp) character->currentMp = character->maximumMp;
            break;
        case 0x33: case 0x31: character->currentMp = character->maximumMp; break;
        }
    }
}

/* NON_MATCHING: itemApplyConsumableEffect - pass 1: typed consumable records and shared restore/consume helpers replace duplicated switch bodies. */
BOOL itemApplyConsumableEffect(s32 index, s32 itemWord, s8 effect)
{
    const UsableItemRecord *record = &lbl_802C7C34[itemWord - 0xF0];
    CharacterRecord *character = &gameState.characters[index];
    PartyRecord *party = inventoryActive();
    s16 item = (s16)itemWord;
    s32 i;
    switch (effect) {
    case 0x1F: case 0x20: case 0x30: case 0x31: case 0x32: case 0x33:
        {
            BOOL hp = effect == 0x1F || effect == 0x20 || effect == 0x32 || effect == 0x33;
            BOOL mp = effect == 0x30 || effect == 0x31 || effect == 0x32 || effect == 0x33;
            if (record->magnitude == 1) inventoryRestore(character, record, hp, mp);
            else for (i = 0; i < 4; ++i) if (gameState.party[i] != -1)
                inventoryRestore(&gameState.characters[gameState.party[i]], record, hp, mp);
        }
        break;
    case 0x36: case 0x37: case 0x38: case 0x39: case 0x3A:
        i = effect - 0x36;
        character->stats[i] = (s16)(character->stats[i] + record->amount);
        if (character->stats[i] > 999) character->stats[i] = 999;
        break;
    case 0x3B:
        character->maximumHp = (s16)(character->maximumHp + record->amount);
        if (character->maximumHp > 9999) character->maximumHp = 9999;
        break;
    case 0x3C:
        character->maximumMp = (s8)((u8)character->maximumMp + record->amount);
        character->mpGrowth = character->mpGrowth + (f32)record->amount;
        if (character->maximumMp > 99) { character->maximumMp = 99; character->mpGrowth = 99.0f; }
        break;
    case 0x35:
        party->progress = (s8)((u8)party->progress + 1U);
        if (item >= 0xF0 && item < 0x140) inventoryConsume(item, lbl_802C7C34[item - 0xF0].consume);
        characterEvolveWeapon(0x103);
        gameState.eventB4C = 1;
        partyRecalcDerivedStats();
        return 1;
    case 0x4B:
        party->stage = (s8)((u8)party->stage + 1U);
        if (item >= 0xF0 && item < 0x140) inventoryConsume(item, lbl_802C7C34[item - 0xF0].consume);
        characterEvolveWeapon(0x121);
        gameState.eventB4C = 2;
        partyRecalcDerivedStats();
        return 1;
    case 0x4C:
        {
            s8 count = party->progress;
            for (i = 0; i < count; ++i) inventoryAddItemToGroup(0x103, 3);
            count = party->stage;
            for (i = 0; i < count; ++i) inventoryAddItemToGroup(0x121, 3);
            party->progress = party->stage = 0;
            party->kind = 0x20;
            inventoryRemoveGroup0Item(gameState.characters[2].weaponId);
            inventoryAddItemToGroup0(0x20);
            gameState.characters[2].weaponId = 0x20;
            gameState.eventB4C = 3;
        }
        break;
    default: return 0;
    }
    if (item >= 0xF0 && item < 0x140) inventoryConsume(item, lbl_802C7C34[item - 0xF0].consume);
    partyRecalcDerivedStats();
    return 1;
}

/* NON_MATCHING: applySpellOrItem - pass 1: typed character/item dispatch and counted party iteration change call argument registers. */
BOOL applySpellOrItem(s32 source, s32 target, s32 type, s32 item, s32 single)
{
    s32 i;
    switch (type) {
    case 0:
#ifdef PORT_GUEST
        if (!port_cheat(PORT_CHEAT_MAGIC))
#endif
        gameState.characters[source].currentMp = (s8)((u8)gameState.characters[source].currentMp - 1U);
        if (single == 1) spellApplyHeal(source, target, item);
        else for (i = 0; i < 4; ++i) if (gameState.party[i] != -1) spellApplyHeal(source, gameState.party[i], item);
        break;
    case 1: itemApplyConsumableEffect(target, item, lbl_802C7C34[item - 0xF0].effect); break;
    case 5: itemApplyShipConsumableEffect(item, lbl_802D8A2C[item - 0x1E0].effect); break;
    }
    return 1;
}

extern void *akFioLoadFile(const char *);
extern void memCopy(void *, const void *, u32);
extern const char lbl_802C4848[];
extern characterProgressionTables lbl_80313B20;
extern void shipResetData(void);
void partyInitNewGameState(void)
{
    void *data = akFioLoadFile(lbl_802C4848);
    s32 i;
    memCopy(&lbl_80313B20, data, 0xB74);
    lbl_803474D8 = &lbl_80313B20;
    memFree(data);
    for (i = 0; i < 6; ++i) characterInitFromTemplate(i);
    partyResetData(inventoryActive());
    partyResetData(&gameState.backup);
    shipResetData();
    partyRecalcDerivedStats();
    shipRecalcStats();
}

/* NON_MATCHING: characterEvolveWeapon - pass 1: typed upgrade records and structured paths change base adjustment and branch sharing. */
void characterEvolveWeapon(s32 item)
{
    PartyRecord *party = inventoryActive();
    u8 previousWeapon = party->kind;
    s32 nextWeapon = -1;
    const characterWeaponEvolution *upgrade;
    gameState.transition = 0;
    if (party->stage >= 3 && party->progress >= 30) {
        gameState.transition = 2; nextWeapon = 0x2F;
    } else if (item == 0x103) {
        upgrade = &lbl_802C9628[(s32)previousWeapon - 0x20];
        if (upgrade->requiredProgress <= party->progress && upgrade->nextWeapon != -1) {
            gameState.transition = 1; nextWeapon = upgrade->nextWeapon + 0x20;
        }
    } else {
        upgrade = &lbl_802C9628[(s32)previousWeapon - 0x20];
        if (upgrade->alternateWeapon != -1) { gameState.transition = 1; nextWeapon = upgrade->alternateWeapon + 0x20; }
    }
    if (nextWeapon != -1) {
        party->kind = (u8)nextWeapon;
        inventoryRemoveGroup0Item((s16)previousWeapon);
        inventoryAddItemToGroup0((s16)nextWeapon);
        gameState.characters[2].weaponId = (s16)nextWeapon;
    }
    /* The reference indexes nextWeapon even when it is -1; retain that address. */
    upgrade = &lbl_802C9628[nextWeapon - 0x20];
    gameState.flagsB50 &= ~0x40U;
    if (upgrade->nextWeapon != upgrade->alternateWeapon) gameState.flagsB50 |= 0x40;
}

static BOOL inventoryFlagTest(u32 bit) { return (lbl_80310B3C[bit >> 5] & (1U << (bit & 31))) != 0; }
/* NON_MATCHING: playerCalcRank - pass 1: typed progress/rank fields and counted flag scans change register and branch sharing. */
s32 playerCalcRank(void)
{
    s32 i;
    lbl_8030B4D4.rank = 23;
    if (gameState.rankScore < 226) {
        for (i = 0; i < 24; ++i) if (lbl_802C8E54[i].maximumScore >= gameState.rankScore) {
            lbl_8030B4D4.rank = (s8)i;
            break;
        }
    } else {
        s32 count = 0, missing = 0, achievements, flags = 0;
        u32 percentage;
        u32 word = (u32)lbl_80310A1C.littleEndian[0] | ((u32)lbl_80310A1C.littleEndian[1] << 8) |
            ((u32)lbl_80310A1C.littleEndian[2] << 16) | ((u32)lbl_80310A1C.littleEndian[3] << 24);
        BOOL fullSet;
        for (i = 0; i < 119; ++i) if (inventoryFlagTest(i + 0x800)) ++count;
        /* 0 <= count <= 119; rounded f32 quotient/product lies in [0,100]. */
        percentage = __cvt_fp2unsigned((f32)(100.0f * (f32)((f32)count / 119.0f)));
        for (i = 1; i < 9; ++i) {
            s16 item = (s16)(i + 0x1D6);
            if ((s8)inventoryGetItemCountInGroup(item, itemGetCategory(item)) < 1 && i != 6) ++missing;
        }
        fullSet = lbl_80310A1C.achievement6D >= 12 && (lbl_80310B3C[0xE4 / 4] & 0x780U) == 0x780U;
        if (lbl_80310A1C.achievement33 == 0x58 && percentage == 100 && lbl_80310A1C.achievement6C == 8 && (lbl_80310B3C[0x48 / 4] & 0x400)) lbl_8030B4D4.rank = 15;
        else if (lbl_80310A1C.achievement6C == 8) lbl_8030B4D4.rank = 16;
        else if ((s8)lbl_80310A1C.achievement33 == 0x58 && percentage >= 90) lbl_8030B4D4.rank = 17;
        else if (fullSet) lbl_8030B4D4.rank = 18;
        else if (word > 1000) lbl_8030B4D4.rank = 19;
        else if (gameState.defeatedEnemyCount >= 2500) lbl_8030B4D4.rank = 20;
        else if (gameState.money >= 1000000 && missing == 0) lbl_8030B4D4.rank = 21;
        else {
            for (i = 0; i < 22; ++i) if (!inventoryFlagTest(i + 0x40F)) ++flags;
            lbl_8030B4D4.rank = flags == 0 ? 22 : 14;
        }
        achievements = percentage >= 90;
        if (lbl_80310A1C.achievement33 == 0x58) ++achievements;
        if (lbl_80310A1C.achievement6C == 8) ++achievements;
        if (fullSet) ++achievements;
        if (gameState.defeatedEnemyCount >= 2500) ++achievements;
        flags = 0;
        for (i = 0; i < 22; ++i) if (inventoryFlagTest(i + 0x40F)) ++flags;
        if (flags == 22) ++achievements;
        if (achievements == 6) {
            lbl_80310B3C[0x164 / 4] |= 4;
            lbl_80310B3C[0x88 / 4] |= 0x100;
            lbl_80310B3C[0x164 / 4] |= 0x10;
        }
    }
    if (lbl_80310A1C.override69 == 1) lbl_8030B4D4.rank = 23;
    return (u8)lbl_8030B4D4.rank;
}

typedef struct moonfishCatchDialog { u32 state, spare; const void *data; } moonfishCatchDialog;
typedef struct moonfishCaptureCooldown { s32 elapsedFrames; u32 spare; } moonfishCaptureCooldown;
typedef struct moonfishCameraView { f32 position[3], direction[3]; } moonfishCameraView;
typedef struct moonfishControllerState { u8 prefix[8]; u32 pressed; } moonfishControllerState;
typedef struct moonfishSharedState {
    f32 scale[3];
    f32 previousCameraPosition[3], cameraPosition[3], beamStep[3], beamOrigin[3];
    actorModelAngles anchors[30];
    actorModelVector targets[30], positions[30];
} moonfishSharedState;
typedef struct moonfishScriptDialogState { u8 prefix[0x15C8]; s32 dialogActive; } moonfishScriptDialogState;
typedef struct moonfishModelResource { void *model; u32 spare; actorMotion texture; } moonfishModelResource;
typedef struct moonfishModelResources { u32 count, spare; moonfishModelResource *body, *beam, *particle; } moonfishModelResources;
extern moonfishCameraView lbl_803119E0;
extern moonfishSharedState lbl_803136A8;
extern actorModelVector lbl_8031384C[], lbl_803139B4[];
extern actorWork *lbl_80347450;
extern moonfishControllerState *lbl_80311A60[];
extern moonfishScriptDialogState lbl_8030CEA0;
extern s32 lbl_80347440, lbl_80347408;
extern s32 lbl_80347778, lbl_8034777C;
extern UnkTask *moonfishBodyTask;
extern s16 lbl_80347784;
extern s16 gap_08_80347786_sbss;
extern moonfishCatchDialog *moonfishCatchDialogWork;
extern s32 lbl_8034778C, lbl_80347790, lbl_80347794, lbl_80347798, lbl_8034779C;
extern moonfishCaptureCooldown lbl_803477A0;
extern s32 sndPlaySequence(s32, s32, s32);
extern void sndStopHandle(s32), sndSetHandleVolume(s32, s8);
extern void *memCallocField(s32, u32);
extern void scptEventTryAddRecord(u32, u32, u32, moonfishCatchDialog *), scptEventRemoveFirstRecordByKind(u32);
extern const u8 lbl_802C4824[];
extern const actorModelVector lbl_802C47B4[7];
extern const s32 lbl_802C4808[7];
extern f32 lbl_802F6810[3];
extern actorModelAngles lbl_802F681C;
extern f32 lbl_802F6828[3];
extern void animStartMotion(actorWork *, u32);
extern BOOL fldActorHasParameterCount(actorWork *, u32), fldActorHasRecordMotions(actorWork *);
extern void fldActorSyncColliderTransform(actorWork *);
extern f32 fldActorGetScaledParameterAlt(actorWork *, u32);
extern void calcRotatedOffsetXYZ(const actorModelAngles *, f32 *, f32);
extern f32 vec3DistanceOrZero(const f32 *, const f32 *);
extern BOOL vecIsWithinDistanceXZ(const f32 *, const f32 *, f32);
extern void calcAnglesFromPointToPoint(const f32 *, const f32 *, actorModelAngles *);
extern void vecAnglesFromDirection(actorModelAngles *, const f32 *);
extern f32 fn_80290008(const f32 *, const f32 *);
extern f64 sin(f64), cos(f64);
extern void cameraSetLookInputOverride(const f32 *, s32);

void moonfishUpdateCatchDialog(actorWork *actor);

#pragma fp_contract off
void moonfishUpdateProximitySounds(actorWork *actor, s32 playerDistance);

void moonfishUpdateColorCycle(actorWork *actor, s32 slow);
#pragma fp_contract on

typedef struct LineDrawRequest { f32 (*positions)[3]; u8 *color; u32 *unused; u32 count; } LineDrawRequest;
extern void fn_802AA2F0(LineDrawRequest *, s32, u32);
void moonfishDrawCaptureBeamLine(const f32 *from, const f32 *to);

extern f32 __fmadds(f32, f32, f32), __fnmsubs(f32, f32, f32);
extern f64 __fmadd(f64, f64, f64), __fnmsub(f64, f64, f64);
extern void colliderUpdateWorldShapes(void *);
extern void *colliderFindHitByMaskAndNotify(u32, void *);
static f32 moonfishPlayerDistance(actorWork *actor)
{
    f32 player[3], origin[3];
    s32 i;
    for (i = 0; i < 3; ++i) player[i] = lbl_80347450->translation[i];
    for (i = 0; i < 3; ++i) origin[i] = actor->origin[i];
    return fn_80290008(player, origin);
}
static BOOL moonfishParentDead(UnkTask *task)
{
    if (task->unk8->unk18 & 0x40) { task->unk18 |= 0x40; return 1; }
    return 0;
}
static void moonfishFaceCamera(actorWork *actor)
{
    actorModelAngles angles;
    vecAnglesFromDirection(&angles, lbl_803119E0.direction);
    actor->angles[0] = angles.x - 0x4000U;
    actor->angles[1] = angles.y;
    actor->angles[2] = angles.z;
}

#pragma fp_contract off
void moonfishUpdatePulseParticle(UnkTask *task);

void moonfishUpdateFallingParticle(UnkTask *task);

static void moonfishCameraSweep(actorWork *actor, s8 phase)
{
    f32 angle = (f32)((3.14 * (f64)actor->phaseAngle) / 180.0);
    f32 amount = (f32)(0.5 * sin((f64)angle));
    s32 i;
    for (i = 0; i < 3; ++i) actor->translation[i] = __fnmsubs(lbl_803119E0.direction[i], amount, actor->translation[i]);
    actor->phaseAngle = (s16)(actor->phaseAngle + 18);
    if (actor->phaseAngle >= 180) {
        actor->substate = 0;
        actor->phaseAngle = 72;
        for (i = 0; i < 3; ++i) actor->translation[i] = lbl_803119E0.position[i];
        actor->phase = phase;
    }
}

void moonfishUpdateCameraAttachment(UnkTask *task);
#pragma fp_contract on

extern u32 fldActorPickBiasedOctant(actorWork *, u8);
static void actorHelperMotion(actorWork *actor, u16 motion)
{
    if (actor != 0 && actor->motionIndex != motion) {
        actor->motionIndex = motion;
        animStartMotion(actor, actor->motionIndex);
    }
}
static BOOL moonfishIdle(actorWork *actor)
{
    u8 motion = 0;
    s32 i;
    if (actor->timer <= 0 && (f32)(0.000030517578125f * (f32)rand()) < 0.5f) motion = actor->idleMotion;
    if (motion == 0) return 0;
    for (i = 0; i < 3; ++i) actor->velocity[i] = 0.0f;
    for (i = 0; i < 3; ++i) actor->previousPosition[i] = actor->translation[i];
    actorHelperMotion(actor, motion);
    return 1;
}
static BOOL moonfishAtRadius(actorWork *actor)
{
    if (fldActorHasParameterCount(actor, 15) && (f32)actor->modelData->header->radius != 0.0f)
        return vec3DistanceOrZero(actor->translation, actor->modelData->origin) >= (f32)actor->modelData->header->radius;
    return 0;
}
static u8 actorHelperOctant(u32 target, u32 base)
{
    /* Original subf/addi wrap before srawi/addze (signed /8192). All
     * constant divisors here are positive and cannot overflow. */
    s32 difference = (s32)(target - base + 0x1000U);
    s8 octant = (s8)((difference / 8192) % 8);
    if (octant < 0) octant += 8;
    return (u8)octant;
}
static u8 moonfishModelDirection(actorWork *actor, BOOL narrow)
{
    actorModelAngles target, base;
    u8 direction;
    if (actor == 0 || actor->modelData == 0) return 8;
    calcAnglesFromPointToPoint(actor->translation, actor->modelData->origin, &target);
    fldActorGetRecordAngles(actor, &base);
    direction = actorHelperOctant(target.y, base.y);
    return narrow ? (u8)pickRandomDirectionWithinRadius(actor, direction, 1) : (u8)fldActorPickBiasedOctant(actor, direction);
}
static u8 moonfishTargetDirection(actorWork *actor)
{
    actorModelAngles base;
    u32 target = actor->targetAngle;
    fldActorGetRecordAngles(actor, &base);
    return (u8)fldActorPickBiasedOctant(actor, actorHelperOctant(target, base.y));
}
static u32 actorHelperDirectionAngle(actorWork *actor, u8 direction)
{
    actorModelAngles base;
    fldActorGetRecordAngles(actor, &base);
    return (u32)((s32)(base.y + ((u32)direction << 13)) % 65536);
}
static s16 moonfishDirectionState(actorWork *actor, u8 direction, s16 stopped, s16 moving)
{
    if (actor == 0) return 22;
    if (direction == 8) return stopped;
    if (actor->targetAngle != actorHelperDirectionAngle(actor, direction)) {
        /* The reference queries the base angle again on this path. */
        actor->targetAngle = actorHelperDirectionAngle(actor, direction);
        actor->nextState = (s8)moving;
        return 7;
    }
    return moving;
}

s16 moonfishSelectWanderState(actorWork *actor, s32 forceDecision);

s16 moonfishSelectPostReturnState(actorWork *actor, s32 forceDecision);

s16 moonfishSelectReturnToOriginState(actorWork *actor, s32 forceDecision);

s16 moonfishSelectBoundaryRecoveryState(actorWork *actor, s32 forceDecision);

extern actorModelAngles lbl_803136E4[];
extern void actorGetNode23Offset(actorWork *, actorModelVector *, u32);
extern s32 njPushMatrix(const void *), fn_80291E18(s32);
extern void njProjectScreen(const void *, const actorModelVector *, actorModelVector *);
extern s32 cameraIsActorWithinViewAngles(moonfishCameraView *, actorWork *);

static void moonfishTick(s16 *timer) { if (*timer > 0) --*timer; }
static void moonfishRememberPosition(actorWork *actor)
{
    s32 i;
    for (i = 0; i < 3; ++i) actor->previousPosition[i] = actor->translation[i];
}
static void moonfishStartWalk(actorWork *actor)
{
    lbl_802F681C.y = actor->targetAngle;
    calcRotatedOffsetXYZ(&lbl_802F681C, actor->velocity, actor->movementSpeed);
    actor->velocity[1] = 0.0f;
    actorHelperMotion(actor, actor->desiredMotion);
}
static void moonfishWalk(actorWork *actor)
{
    s32 i;
    for (i = 0; i < 3; ++i) actor->translation[i] += actor->velocity[i];
    fldActorSyncColliderTransform(actor);
}
static void moonfishStartWait(actorWork *actor)
{
    s32 i;
    actorHelperMotion(actor, actor->desiredMotion);
    for (i = 0; i < 3; ++i) actor->velocity[i] = 0.0f;
    actor->wait = 15;
}
static void moonfishWait(actorWork *actor)
{
    s32 wait;
    actorDrawMotion(actor);
    wait = actor->wait;
    if (wait > 0) --wait;
    actor->wait = (s16)wait;
    if (actor->wait <= 0) actor->wrapped = 0;
}

#pragma fp_contract off
void moonfishUpdateMovement(actorWork *actor);

static void moonfishQuadrant(const actorModelVector *screen)
{
    if (screen->x <= 320.0f && screen->y <= 270.0f) lbl_80347794 = 3;
    if (screen->x <= 320.0f && screen->y > 270.0f) lbl_80347794 = 4;
    if (screen->x > 320.0f && screen->y <= 270.0f) lbl_80347794 = 5;
    if (screen->x > 320.0f && screen->y > 270.0f) lbl_80347794 = 6;
}
static f32 moonfishCursorStep(void)
{
    f32 step = (f32)lbl_8034777C / 10.0f;
    step = 5.0f * step; step *= 0.0078125f; step = 16384.0f * step; step *= 0.0078125f;
    return step;
}
s32 moonfishUpdateAutoAim(actorWork *actor, f32 playerDistance);

void moonfishUpdateBody(UnkTask *task);

static void moonfishBeginBeam(actorWork *actor)
{
    actor->substate = 1;
    sndPlaySequence(0, 1, 0x22);
    actor->phase = 1;
    lbl_80347794 = 9;
}
void moonfishUpdateCaptureBeam(UnkTask *task);

typedef struct moonfishIndicatorTile {
    s16 width, height, x, y, u0, v0, u1, v1, texture;
    u16 reserved12;
} moonfishIndicatorTile;
typedef struct moonfishIndicatorSprite {
    f32 x, y, unused, scaleX, scaleY;
    s32 angle;
    void *resource;
    moonfishIndicatorTile *tile;
} moonfishIndicatorSprite;
extern const moonfishIndicatorTile lbl_802C47A0;
extern s32 fldPlayerGetCharacterIndex(void);
extern s32 scptTskInit(UnkTask *);
extern void fldPlayerSetFirstPersonToggleLock(s32);
extern s32 scptTskUpdateActor(actorWork *);
extern void scptTskReleaseActor(actorWork *), mapReleaseTaskRecordAndCollider(UnkTask *);
extern void fldActorSetCameraPreset(s32, actorWork *);
extern UnkTask *fldCreateObjectTask(UnkTask *, void (*)(UnkTask *));
extern s32 texLoadTexList(void *), texListRelease(void *, s32);
extern void spriteDrawTile(moonfishIndicatorSprite *, s32, u32, f32);

static void moonfishChildModel(UnkTask *task, actorWork *parent, moonfishModelResource *blob)
{
    actorWork *child = task->unk24;
    child->model = blob->model;
    child->textureList = &blob->texture;
    child->modelData = parent->modelData;
}
static void moonfishChildOrigin(actorWork *child, actorWork *parent)
{
    s32 i;
    for (i = 0; i < 3; ++i) child->origin[i] = parent->translation[i];
}
static void moonfishStopSounds(actorWork *actor)
{
    if (actor->soundOn0 != 0) { sndStopHandle(actor->sound0); actor->soundOn0 = 0; }
    if (actor->soundOn1 != 0) { sndStopHandle(actor->sound1); actor->soundOn1 = 0; }
}
static void moonfishIndicator(actorWork *actor, u32 nearDistance)
{
    moonfishIndicatorTile tile = lbl_802C47A0;
    moonfishIndicatorSprite sprite;
    f32 depth = 0.0f / (f32)nearDistance;
    BOOL selected = lbl_80347794 == 8;
    if (lbl_803477A0.elapsedFrames == 0) actor->indicatorAngle += 0x16C;
    sprite.angle = (s32)actor->indicatorAngle;
    sprite.resource = actor->modelData->texture;
    sprite.scaleX = sprite.scaleY = 0.5f;
    sprite.x = 320.0f; sprite.y = 240.0f;
    sprite.tile = &tile;
    tile.texture = selected && lbl_803477A0.elapsedFrames == 0;
    spriteDrawTile(&sprite, 0, 0x21, priorityToDepth(-1.0799999f + depth));
}
void moonfish(UnkTask *task);
#pragma fp_contract on

/* Owned numeric pool: GEAE8P .sdata2 8034BFF0..8034C138. */
extern const f32 actorDrawZero;
extern const f64 actorDrawSignedIntToDoubleBias;
extern const f32 actorDrawDisabledMaterialAlpha;
extern const f32 actorDrawOne;
extern const f32 actorDrawBlendUpperClamp;
extern const f64 actorDrawUnsignedIntToDoubleBias;
extern const f64 lbl_8034C018;
extern const f32 lbl_8034C020;
extern const f32 lbl_8034C024;
extern const f32 lbl_8034C028;
extern const f32 lbl_8034C02C;
extern const f32 lbl_8034C030;
extern const f32 lbl_8034C034;
extern const f32 lbl_8034C038;
extern const f32 lbl_8034C03C;
extern const f64 lbl_8034C040;
extern const f64 lbl_8034C048;
extern const f32 lbl_8034C050;
extern const f32 lbl_8034C054;
extern const f32 lbl_8034C058;
extern const f32 lbl_8034C05C;
extern const f32 moonfishParticleDegreesToRadians;
extern const f32 moonfishParticleSpawnRadius;
extern const f32 moonfishParticleSpawnHeightBase;
extern const f32 lbl_8034C06C;
extern const f32 lbl_8034C070;
extern const f32 lbl_8034C074;
extern const f32 lbl_8034C078;
extern const f32 lbl_8034C07C;
extern const f32 lbl_8034C080;
extern const f32 lbl_8034C084;
extern const f64 lbl_8034C088;
extern const f32 lbl_8034C090;
extern const f32 lbl_8034C094;
extern const f32 lbl_8034C098;
extern const f64 lbl_8034C0A0;
extern const f32 moonfishAngleUnitsPerDegree;
extern const f64 moonfishCameraSweepAmplitude;
extern const f64 moonfishApproximatePi;
extern const f64 moonfishDegreesPerHalfTurn;
extern const f32 moonfishNearMovementSpeedScale;
extern const f32 moonfishAutoAimCenterY;
extern const f32 moonfishAutoAimQuarterTurn;
extern const f32 moonfishAutoAimInputScale;
extern const f32 moonfishAutoAimMinX;
extern const f32 moonfishAutoAimMaxX;
extern const f32 moonfishAutoAimMinY;
extern const f32 moonfishAutoAimMaxY;
extern const f64 moonfishColorCompareZero;
extern const f32 moonfishTurnDecayRate;
extern const f64 moonfishBobAmplitude;
extern const f64 moonfishVolumeUnitsPerPercent;
extern const f32 moonfishFullVolumePercent;
extern const f32 moonfishWanderDecisionDistance;
extern const f32 moonfishRecoveryDecisionDistance;
extern const f32 fldActorAdjacentOctantProbability;
const f32 playerRankPercentScale = 100.0f;
const f32 playerRankDiscoveryTotal = 119.0f;
const f64 partyInitSignedIntToDoubleBias = 4503601774854144.0;
const f32 characterMaximumMpFloat = 99.0f;
const f64 characterGrowthSignedIntToDoubleBias = 4503601774854144.0;
