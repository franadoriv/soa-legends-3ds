#include "game/model/motion_uv_and_moonfish.h"
#include "game/task.h"
#include "game/system/game_state.h"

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
s32 itemGetCategory(s16 item);

s32 itemGetCategoryFirstId(s16 item);

s32 inventoryGetCategoryEntryCount(s16 item);

u32 itemGetSellRatePercent(s16 item);

u32 itemGetPrice(s16 item);

void *itemGetHelpText(s16 item);

const void *itemGetName(s16 item);

s32 inventoryGetItemCount(s16 item);

s32 inventoryGetOwnedItemMask(void);

void charSetEquipment2(s32 index, s16 item);

void characterSetEquipment1(s32 index, s16 item);

void setCharacterEquipment0AndRecalc(s32 index, s16 item);

void inventorySortGroup(s32 group, u32 flags);

s32 inventoryCompareItemsBySortB(const void *left, const void *right);

s32 inventoryCompareEntriesBySortA(const void *left, const void *right);

s32 shipCrewCountActiveByType(void);

void inventorySpendAbilityUpgradeItems(s8 count);

s32 inventoryGetAbilityUpgradeItemCount(void);

s32 effectGetValueForKind(const ItemEffect *effect, s32 kind);

/* [V] qsort callback at menuBuildSpecialAbilityList compares signed halfwords at +0xA. */
typedef struct menuSortRecord {
    u8 prefix[0xA];
    s16 key;
} menuSortRecord;

s32 sortRecordCompareByKey(const menuSortRecord *a, const menuSortRecord *b);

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

void modelClearTextureClamp(actorModelTree *model) { modelNodeClearTextureClamp(&model->root); }

void modelOffsetUv(actorModelTree *model, void *uOffset, void *vOffset, s32 mode)
{
    if (mode == 0) vOffset = 0;
    else if (mode == 1) uOffset = 0;
    modelNodeOffsetUv(&model->root, uOffset, vOffset);
    PPCSync();
    GXInvalidateVtxCache();
}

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

/* NON_MATCHING: motionSampleTransformAtFrame - Typed sampler locals still change scheduling and register allocation. */
u32 motionSampleTransformAtFrame(actorMotion *motion, actorModelVector *translation,
               actorModelAngles *rotation, actorModelVector *scale, f32 frame)
{
    u32 format = motion->format;
    u32 mask = motion->channels & 7;
    u32 mode = format & 15;
    u32 option;
    const void **data;
    s32 index;
    switch (mode) {
    case 1:
        if (motion->data[0] == 0) return 0;
        option = (format >> 6) & 1;
        motionInitTrackReader(motion, frame);
        if (translation != 0 && (mask & 1)) motionSampleTranslation(translation, option);
        else if (rotation != 0 && (mask & 2)) motionSampleRotation(rotation, option);
        else if (scale != 0 && (mask & 4)) motionSampleScale(scale, option);
        else mask = 0;
        return mask;
    case 2:
        data = motion->data;
        option = (format >> 6) & 1;
        index = 0;
        motionInitTrackReader(motion, frame);
        if (motion->channels & 1) {
            if (translation != 0 && data[0] != 0) motionSampleTranslation(translation, option);
            else mask &= 0xFFFE;
            index = 1;
        }
        if (mask & 2) {
            if (rotation != 0 && data[index] != 0) motionSampleRotation(rotation, option);
            else mask &= 0xFFFD;
            ++index;
        }
        if (mask & 4) {
            if (scale != 0 && data[index] != 0) motionSampleScale(scale, option);
            else mask &= 0xFFFB;
        }
        return mask;
    case 3:
        data = motion->data;
        option = (format >> 6) & 1;
        index = 0;
        motionInitTrackReader(motion, frame);
        if (motion->channels & 1) {
            if (translation != 0 && data[0] != 0) motionSampleTranslation(translation, option);
            else mask &= 0xFFFE;
            index = 1;
        }
        if (mask & 2) {
            if (rotation != 0 && data[index] != 0) motionSampleRotation(rotation, option);
            else mask &= 0xFFFD;
            ++index;
        }
        if (mask & 4) {
            if (scale != 0 && data[index] != 0) motionSampleScale(scale, option);
            else mask &= 0xFFFB;
        }
        return mask;
    default:
        return 0;
    }
}

/* NON_MATCHING: motionSampleTranslationRotationAtFrame - pass 1: shared typed sampler branches and vector/matrix locals change scheduling and register allocation. */
u32 motionSampleTranslationRotationAtFrame(actorMotion *motion, actorModelVector *translation,
               actorModelAngles *rotation, f32 frame)
{
    u32 format = motion->format;
    u32 mask = motion->channels & 3;
    u32 mode = format & 15;
    u32 option = (format >> 6) & 1;
    const void **data;
    s32 index;
    if (mode == 1) {
        if (motion->data[0] == 0) return 0;
        motionInitTrackReader(motion, frame);
        if (translation != 0 && (mask & 1)) motionSampleTranslation(translation, option);
        else if (rotation != 0 && (mask & 2)) motionSampleRotation(rotation, option);
        else mask = 0;
        return mask;
    }
    if (mode == 2) {
        data = motion->data;
        index = 0;
        motionInitTrackReader(motion, frame);
        if (mask & 1) {
            if (translation != 0 && data[0] != 0) motionSampleTranslation(translation, option);
            else mask &= 0xFFFE;
            index = 1;
        }
        /* [V] 801E7C18 loads data[index] before testing the channel/output. */
        if (data[index] != 0 && (mask & 2) && rotation != 0) motionSampleRotation(rotation, option);
        else mask &= 0xFFFD;
        return mask;
    }
    return 0;
}

extern void njUnitMatrix(actorModelMatrix *);
extern void njTranslate(actorModelMatrix *, f32, f32, f32);
extern void njRotateXYZ(actorModelMatrix *, u32, u32, u32);
extern void njCalcPoint(const actorModelMatrix *, const actorModelVector *, actorModelVector *);
extern const actorModelVector lbl_802F6800;

void motionCalcPositionDelta(actorModelVector *delta, actorMotion *motion, f32 frame, f32 previousFrame)
{
    /* [V] The original reserves 0x40 bytes at stack +0x44 for this matrix. */
    union {
        actorModelMatrix affine;
        f32 rows[4][4];
    } matrix;
    actorModelVector oldPosition, newPosition, translation;
    actorModelAngles rotation;
    actorModelVector scale;
    u16 mask = motionSampleTransformAtFrame(motion, &translation, &rotation, &scale, previousFrame);
    njUnitMatrix(&matrix.affine);
    if (mask & 1U) njTranslate(&matrix.affine, translation.x, translation.y, translation.z);
    if (mask & 2U) njRotateXYZ(&matrix.affine, rotation.x, rotation.y, rotation.z);
    if (mask & 4U) njTranslate(&matrix.affine, scale.x, scale.y, scale.z);
    njCalcPoint(&matrix.affine, &lbl_802F6800, &oldPosition);
    motionSampleTransformAtFrame(motion, &translation, &rotation, &scale, frame);
    njUnitMatrix(&matrix.affine);
    if (mask & 1U) njTranslate(&matrix.affine, translation.x, translation.y, translation.z);
    if (mask & 2U) njRotateXYZ(&matrix.affine, rotation.x, rotation.y, rotation.z);
    if (mask & 4U) njTranslate(&matrix.affine, scale.x, scale.y, scale.z);
    njCalcPoint(&matrix.affine, &lbl_802F6800, &newPosition);
    delta->x = newPosition.x - oldPosition.x;
    delta->y = newPosition.y - oldPosition.y;
    delta->z = newPosition.z - oldPosition.z;
}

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

s32 itemGetEffectValue(s32 item, s32 kind);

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

s32 getCharacterSkillRemaining(s32 character, s32 skill);

s32 characterGetExperienceRemaining(s32 character);

extern s32 rand(void);
extern u32 __cvt_fp2unsigned(f64);
extern void fldActorGetRecordAngles(actorWork *, actorModelAngles *);

u32 pickRandomDirectionWithinRadius(actorWork *actor, u8 direction, u8 radius);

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

/* NON_MATCHING: modelCollectUvSnapshotTracks - pass 1: typed command/track traversal and recursive source change loop registers and inline expansion. */
void modelCollectUvSnapshotTracks(actorModelNode *node, modelUvSnapshotTrack **trackOutput, s16 **uvWordOutput)
{
    if (node->mesh != 0 && !(node->flags & 8)) {
        s16 *base = node->mesh->commands;
        s16 *cursor = base;
        s16 *out = *uvWordOutput;
        u32 wordCount = 0;
        u32 opcode;
        do {
            s16 *command = cursor;
            s32 vertexStride, length;
            opcode = (u8)*cursor++;
            vertexStride = mldGetPolygonChunkStride(opcode);
            length = vertexStride >= 0 ? *cursor++ : (u16)vertexStride;
            if (vertexStride > 0 && opcode >= 0x41 && opcode < 0x49 && opcode != 0x43 && opcode != 0x46) {
                s32 strips = (s32)((u32)(s32)cursor[0] & 0xFFFF3FFFU);
                s16 *vertices = cursor + 1;
                *out++ = (s16)(u32)(command - base);
                ++wordCount;
                do {
                    s32 verticesLeft = *vertices++;
                    if (verticesLeft < 0) verticesLeft = -verticesLeft;
                    wordCount += (u32)verticesLeft * 2;
                    do {
                        *out++ = vertices[1];
                        *out++ = vertices[2];
                        vertices += vertexStride;
                    } while (--verticesLeft > 0);
                } while (--strips > 0);
            }
            cursor += length;
        } while (opcode != 0xFF);
        if (wordCount != 0) {
            *out++ = -1;
            (*trackOutput)->wordCount = wordCount + 1;
            (*trackOutput)->polygonChunks = base;
            (*trackOutput)->savedUvWords = *uvWordOutput;
            *uvWordOutput = out;
            ++*trackOutput;
        }
    }
    if (node->child != 0 && !(node->flags & 0x10)) modelCollectUvSnapshotTracks(node->child, trackOutput, uvWordOutput);
    if (node->sibling != 0) modelCollectUvSnapshotTracks(node->sibling, trackOutput, uvWordOutput);
}

/* NON_MATCHING: modelCountUvSnapshotStorage - pass 1: typed command/track traversal and recursive source change loop registers and inline expansion. */
void modelCountUvSnapshotStorage(actorModelNode *node, u32 *trackCount, u32 *uvWordCount)
{
    if (node->mesh != 0 && !(node->flags & 8)) {
        s16 *cursor = node->mesh->commands;
        u32 wordCount = 0;
        u32 opcode;
        do {
            s32 vertexStride, length;
            opcode = (u8)*cursor++;
            vertexStride = mldGetPolygonChunkStride(opcode);
            length = vertexStride >= 0 ? *cursor++ : (u16)vertexStride;
            if (vertexStride > 0 && opcode >= 0x41 && opcode < 0x49 && opcode != 0x43 && opcode != 0x46) {
                s32 strips = (s32)((u32)(s32)cursor[0] & 0xFFFF3FFFU);
                s16 *vertices = cursor + 1;
                ++wordCount;
                do {
                    s32 number = vertices[0];
                    if (number < 0) number = -number;
                    wordCount += (u32)number * 2;
                    vertices += vertexStride * number + 1;
                } while (--strips > 0);
            }
            cursor += length;
        } while (opcode != 0xFF);
        if (wordCount != 0) {
            *uvWordCount += wordCount + 1;
            ++*trackCount;
        }
    }
    if (node->child != 0 && !(node->flags & 0x10)) modelCountUvSnapshotStorage(node->child, trackCount, uvWordCount);
    if (node->sibling != 0) modelCountUvSnapshotStorage(node->sibling, trackCount, uvWordCount);
}

/* NON_MATCHING: modelCreateUvSnapshot - pass 1: typed command/track traversal and recursive source change loop registers and inline expansion. */
modelUvSnapshot *modelCreateUvSnapshot(actorModelNode *node)
{
    u32 uvWordCount = 0;
    u32 trackCount = 0;
    modelUvSnapshot *result;
    modelUvSnapshotTrack *trackOutput;
    s16 *uvWordOutput;
    modelCountUvSnapshotStorage(node, &trackCount, &uvWordCount);
    if (trackCount == 0 || uvWordCount == 0) return 0;
    result = fn_801E1C7C(trackCount * 12 + uvWordCount * 2 + 12);
    if (result != 0) {
        trackOutput = (modelUvSnapshotTrack *)(result + 1);
        uvWordOutput = (s16 *)(trackOutput + trackCount);
        result->trackCount = trackCount;
        result->tracks = trackOutput;
        result->rootNode = node;
        modelCollectUvSnapshotTracks(node, &trackOutput, &uvWordOutput);
    }
    return result;
}

void modelApplyUvSnapshotOffset(modelUvSnapshot *geometry, s32 x, s32 y);

void modelRestoreUvAndFreeSnapshot(modelUvSnapshot *snapshot)
{
    modelApplyUvSnapshotOffset(snapshot, 0, 0);
    memFree(snapshot);
}

/* NON_MATCHING: modelApplyUvSnapshotOffset - pass 1: typed command/track traversal and recursive source change loop registers and inline expansion. */
void modelApplyUvSnapshotOffset(modelUvSnapshot *snapshot, s32 uOffset, s32 vOffset)
{
    u32 tracksLeft = snapshot->trackCount;
    modelUvSnapshotTrack *track = snapshot->tracks;
    s32 deltaU = (s16)uOffset;
    s32 deltaV = (s16)vOffset;
    do {
        s32 remaining = (s32)(track->wordCount - 1);
        s16 *uvWords = track->savedUvWords;
        s16 *vertices;
        do {
            s16 *command = track->polygonChunks + *uvWords++;
            s32 vertexStride = mldGetPolygonChunkStride((u8)command[0]);
            s32 strips = (s32)((u32)(s32)command[2] & 0xFFFF3FFFU);
            vertices = command + 3;
            --remaining;
            do {
                s32 number = *vertices++;
                if (number < 0) number = -number;
                remaining -= number * 2;
                do {
                    vertices[1] = (s16)((u32)(s32)uvWords[0] + (u32)deltaU);
                    vertices[2] = (s16)((u32)(s32)uvWords[1] + (u32)deltaV);
                    uvWords += 2;
                    vertices += vertexStride;
                } while (--number > 0);
            } while (--strips > 0);
        } while (remaining > 0);
        DCStoreRange(track->polygonChunks, (u32)((u8 *)vertices - (u8 *)track->polygonChunks));
        ++track;
    } while ((s32)--tracksLeft > 0);
    PPCSync();
}

extern s16 *mldFindPolygonChunk(s16 *commands, s32 opcode);
extern s16 *mldFindNextPolygonChunk(s16 *cursor, s32 opcode);

/* NON_MATCHING: modelNodeClearTextureClamp - pass 1: typed command/track traversal and recursive source change loop registers and inline expansion. */
void modelNodeClearTextureClamp(actorModelNode *node)
{
    if (node->mesh != 0 && !(node->flags & 8)) {
        s16 *command = mldFindPolygonChunk(node->mesh->commands, 8);
        while (command != 0) {
            command[0] = (s16)((u16)command[0] & 0xCFFF);
            command = mldFindNextPolygonChunk(command, 8);
        }
    }
    if (node->child != 0 && !(node->flags & 0x10)) modelNodeClearTextureClamp(node->child);
    if (node->sibling != 0) modelNodeClearTextureClamp(node->sibling);
}

extern void fn_80299040(void *);
extern void drawStatePop(s32);

void actorDrawBillboardNodeHierarchy(actorWork *actor);

extern void charRecalcDerivedStats(s32 character);
extern s32 playerCalcRank(void);

s32 partyRecalcDerivedStats(void);

BOOL partyInsertCharacter(s32 index);

void inventoryDecrementItem(s16 item, u32 group);

s32 inventoryGetItemCountInGroup(s16 item, u32 group);

void inventoryAddItemToGroup(s16 item, u32 group);

void inventoryRemoveItemFromGroup2(s16 item);

void inventoryAddItemToGroup2(s16 item);

void inventoryRemoveItemGroup1(s16 item);

void inventoryAddItemToGroup1(s16 item);

void inventoryRemoveGroup0Item(s16 item);

void inventoryAddItemToGroup0(s16 item);

void inventoryRemoveItem(s16 item);

void inventoryAddItem(s16 item);

s32 itemGetEffectValueByKind(s16 item, s32 kind);

extern const f32 lbl_8034C154;
extern const f64 lbl_8034C158;

BOOL partyHpMeetsThresholds(void);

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
static s16 moonfishTrackShift(modelUvSnapshot *snapshot, s32 axis, u32 delta, BOOL detect)
{
    s32 tracks = snapshot->trackCount;
    modelUvSnapshotTrack *track = snapshot->tracks;
    s16 overflow = 0;
    do {
        s32 words = track->wordCount - 1;
        s16 *uvWords = track->savedUvWords;
        do {
            s16 *command = track->polygonChunks + *uvWords++;
            s32 vertexStride = mldGetPolygonChunkStride((u8)command[0]);
            s32 strips = (s32)command[2] & ~0xC000U;
            words--;
            command += 3;
            do {
                s32 vertices = *command++;
                if (vertices < 0) vertices = -vertices;
                words -= vertices * 2;
                command += (s32)((u32)vertexStride * (u32)vertices);
                do {
                    s16 value = (s16)((u32)(s32)uvWords[axis] + delta);
                    uvWords[axis] = value;
                    if (detect && (value <= -0x4000 || value >= 0x800)) overflow = value;
                    uvWords += 2;
                } while (--vertices > 0);
            } while (--strips > 0);
        } while (words > 0);
        ++track;
    } while (--tracks > 0);
    return overflow;
}

/* NON_MATCHING: modelUvSnapshotShiftV - pass 1: typed track/coordinate traversal and shared shift helper replace two duplicated passes. */
void modelUvSnapshotShiftV(modelUvSnapshot *snapshot, s32 delta)
{
    s16 overflow = moonfishTrackShift(snapshot, 1, (u32)delta, 1);
    if (overflow != 0) moonfishTrackShift(snapshot, 1, overflow < 0x4000 ? 0x4000U : 0xFFFFC000U, 0);
}

/* NON_MATCHING: modelUvSnapshotShiftU - pass 1: typed track/coordinate traversal and shared shift helper replace two duplicated passes. */
void modelUvSnapshotShiftU(modelUvSnapshot *snapshot, s32 delta)
{
    s16 overflow = moonfishTrackShift(snapshot, 0, (u32)delta, 1);
    if (overflow != 0) moonfishTrackShift(snapshot, 0, overflow < 0x4000 ? 0x4000U : 0xFFFFC000U, 0);
}

extern void DCStoreRangeNoSync(void *, u32);

#pragma dont_inline on
/* NON_MATCHING: modelNodeOffsetUv - Typed command passes still change pointer induction and cache-call registers. */
void modelNodeOffsetUv(actorModelNode *node, void *uOffsetArgument, void *vOffsetArgument)
{
    u32 uOffset = (u32)uOffsetArgument, vOffset = (u32)vOffsetArgument;
    if (node->mesh != 0 && !(node->flags & 8) && node->mesh->commands != 0) {
        s16 overflowU = 0, overflowV = 0;
        s16 *command = node->mesh->commands;
        s16 *base;
        s32 opcode;
        do {
            s32 vertexStride, words;
            opcode = (u8)*command++;
            vertexStride = mldGetPolygonChunkStride(opcode);
            words = vertexStride >= 0 ? *command++ : (u16)vertexStride;
            if (vertexStride > 0) {
                switch (opcode) {
                case 0x41: case 0x42: case 0x44: case 0x45: case 0x47: case 0x48:
                    {
                        s32 strips = (s32)*command & ~0xC000U;
                        s16 *strip = command + 1;
                        do {
                            s32 vertices = *strip;
                            s16 *uv = strip + 2;
                            if (vertices < 0) vertices = -vertices;
                            do {
                                uv[0] = (s16)((u32)(s32)uv[0] + uOffset);
                                if (uv[0] <= -0x4000 || uv[0] >= 0x4000) overflowU = uv[0];
                                uv[1] = (s16)((u32)(s32)uv[1] + vOffset);
                                if (uv[1] <= -0x4000 || uv[1] >= 0x4000) overflowV = uv[1];
                                uv += vertexStride;
                            } while (--vertices > 0);
                            strip = uv - 1;
                        } while (--strips > 0);
                    }
                    break;
                }
            }
            command += words;
        } while (opcode != 0xFF);
        base = node->mesh->commands;
        DCStoreRangeNoSync(base, (u32)((u8 *)command - (u8 *)base));
        if (overflowU != 0 || overflowV != 0) {
            command = node->mesh->commands;
            if (overflowU != 0) overflowU = overflowU < 0x4000 ? 0x4000 : -0x4000;
            if (overflowV != 0) overflowV = overflowV < 0x4000 ? 0x4000 : -0x4000;
            do {
                s32 vertexStride, words;
                opcode = (u8)*command++;
                vertexStride = mldGetPolygonChunkStride(opcode);
                words = vertexStride >= 0 ? *command++ : (u16)vertexStride;
                if (vertexStride > 0) {
                    switch (opcode) {
                    case 0x41: case 0x42: case 0x44: case 0x45: case 0x47: case 0x48:
                        {
                            s32 strips = (s32)*command & ~0xC000U;
                            s16 *strip = command + 1;
                            do {
                                s32 vertices = *strip;
                                s16 *uv = strip + 2;
                                if (vertices < 0) vertices = -vertices;
                                do {
                                    uv[0] = (s16)((u32)(s32)uv[0] + (u32)(s32)overflowU);
                                    uv[1] = (s16)((u32)(s32)uv[1] + (u32)(s32)overflowV);
                                    uv += vertexStride;
                                } while (--vertices > 0);
                                strip = uv - 1;
                            } while (--strips > 0);
                        }
                        break;
                    }
                }
                command += words;
            } while (opcode != 0xFF);
        }
        base = node->mesh->commands;
        DCStoreRangeNoSync(base, (u32)((u8 *)command - (u8 *)base));
    }
    if (node->child != 0 && !(node->flags & 0x10)) modelNodeOffsetUv(node->child, uOffsetArgument, vOffsetArgument);
    if (node->sibling != 0) modelNodeOffsetUv(node->sibling, uOffsetArgument, vOffsetArgument);
}
#pragma dont_inline reset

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

const playerRankRecord *playerGetRankRecord(void);

void characterInitFromTemplate(s32 index);

void partyResetData(PartyRecord *party);

void characterSetSkillExperience(s32 index, s32 skill, s32 experience);

void characterUnlockTierAbilities(s32 index);

void characterRebuildFromExperience(s32 index);

BOOL partyRemoveMemberAndOwnedEquipment(s32 index);

BOOL partyRemoveMemberAndClearSecondaryEquipment(s32 index);

BOOL partyAddMemberFromTemplate(s32 index);

BOOL characterHasLearnedSkill(const CharacterRecord *character, s8 skill);

typedef struct ResourceEntry { s32 id; u32 offset; } ResourceEntry;
typedef struct ResourceGroup { s16 id; s8 members[8]; } ResourceGroup;
typedef struct ResourceTable { ResourceEntry entries[84]; ResourceGroup groups[1]; } ResourceTable;
typedef struct ResourceRecord { u8 prefix[0x15]; u8 kind; } ResourceRecord;
extern ResourceTable *lbl_803474B8;
extern const char lbl_802D468C[];
extern void debugPrintf(const char *, ...);

BOOL fn_801F53A4(s32 group);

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

void charRecalcDerivedStats(s32 index);

extern const f32 lbl_8034C140, lbl_8034C144, lbl_8034C148, lbl_8034C14C, lbl_8034C150;
#pragma fp_contract off
s32 characterSetExperienceAndLevelUp(s32 index, u32 experience);
#pragma fp_contract on



extern const u32 lbl_802D4638[6][7];
BOOL partyAddMember(s32 index);

void partyMergeBackup(void);

void partySwapActiveWithBackup(void);

void characterEvolveWeapon(s32 item);

static u32 inventoryWordShift(u32 value, u32 amount)
{
    return (amount & 32) ? 0 : value << (amount & 31);
}

s32 itemGetEquipAvailability(s32 index, s32 itemWord);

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

void menuFillEquipmentItemPage(menuItemList *menu, const InventoryEntry *entries, s32 capacity, s32 type);

void menuBuildEquipmentItemList(menuItemList *menu);

void menuFillInventoryPageRows(menuItemList *menu, const InventoryEntry *entries, s32 capacity, s32 type);

void menuBuildLearnedSpellList(menuItemList *menu);

void menuBuildSpecialAbilityList(menuItemList *menu);

void spellApplyHeal(s32 source, s32 target, s32 spellIndex);

void menuBuildInventoryItemList(menuItemList *menu);

extern void shipRecalcStats(void);
static void inventoryConsume(s16 item, s8 chance)
{
    /* rand is exactly 0..32767; constant divisor 100 cannot overflow. */
    if (chance != 0 && chance > rand() % 100) inventoryRemoveItem(item);
}

BOOL itemApplyShipConsumableEffect(s32 itemWord, s16 effect);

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

BOOL itemApplyConsumableEffect(s32 index, s32 itemWord, s8 effect);

BOOL applySpellOrItem(s32 source, s32 target, s32 type, s32 item, s32 single);

extern void *akFioLoadFile(const char *);
extern void memCopy(void *, const void *, u32);
extern const char lbl_802C4848[];
extern characterProgressionTables lbl_80313B20;
extern void shipResetData(void);
void partyInitNewGameState(void);

static BOOL inventoryFlagTest(u32 bit) { return (lbl_80310B3C[bit >> 5] & (1U << (bit & 31))) != 0; }
s32 playerCalcRank(void);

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
UnkTask *moonfishBodyTask;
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
/* NON_MATCHING: moonfishUpdatePulseParticle - pass 1: typed task/scale arrays and shared camera helpers replace unrolled component updates. */
void moonfishUpdatePulseParticle(UnkTask *task)
{
    actorWork *actor;
    f32 distance;
    s32 i;
    if (moonfishParentDead(task)) return;
    actor = task->unk24;
    distance = moonfishPlayerDistance(actor);
    actor = task->unk24;
    moonfishFaceCamera(actor);
    actor->translation[1] = lbl_803139B4[actor->objectIndex].y + lbl_8031384C[actor->objectIndex].y;
    actor->translation[0] = lbl_803139B4[actor->objectIndex].x + lbl_8031384C[actor->objectIndex].x;
    actor->translation[2] = lbl_803139B4[actor->objectIndex].z + lbl_8031384C[actor->objectIndex].z;
    if (actor->state == 0) {
        for (i = 0; i < 3; ++i) {
            actor->scale[i] = actor->scale[i] + 0.05f;
            if (lbl_80347794 != 0) actor->scale[i] = actor->scale[i] + 0.05f;
            if (actor->scale[i] >= 2.0f) { actor->state = 1; actor->scale[i] = 2.0f; }
        }
    } else {
        for (i = 0; i < 3; ++i) {
            actor->scale[i] = actor->scale[i] - 0.05f;
            if (lbl_80347794 != 0) actor->scale[i] = actor->scale[i] - 0.05f;
            if (actor->scale[i] <= 0.5f) { actor->state = 0; actor->scale[i] = 0.5f; }
        }
    }
    if (lbl_8034779C == 1) {
        actor->hidden = 1;
        if (distance < (f32)actor->modelData->header->farDistance) task->unk18 |= 0x40;
    } else {
        actor->hidden = 0;
        if (lbl_80347794 == 0) actorDrawMotion(actor);
        else if (moonfishPlayerDistance(actor) < (f32)actor->modelData->header->nearDistance || lbl_80347778 != 0) actorDrawMotion(actor);
    }
}

/* NON_MATCHING: moonfishUpdateFallingParticle - pass 1: typed particle fields and explicit FMA operations change FPR lifetimes and stack layout. */
void moonfishUpdateFallingParticle(UnkTask *task)
{
    actorWork *actor;
    f32 size, angle, radius, height, random;
    s32 i;
    if (moonfishParentDead(task)) return;
    actor = task->unk24;
    switch (actor->state) {
    case 0:
        random = 0.000030517578125f * (f32)rand();
        size = __fmadds(0.5f, random, 0.01f);
        angle = 0.017453289f * (f32)(rand() % 360);
        radius = 1.8f * (f32)(0.000030517578125f * (f32)rand());
        random = 0.000030517578125f * (f32)rand();
        for (i = 0; i < 3; ++i) actor->scale[i] = size;
        height = __fmadds(5.0f, random, -3.0f);
        actor->translation[0] = (f32)__fmadd((f64)radius, sin((f64)angle), (f64)lbl_803139B4[actor->objectIndex].x);
        actor->translation[2] = (f32)__fmadd((f64)radius, cos((f64)angle), (f64)lbl_803139B4[actor->objectIndex].z);
        if (actor->motionIndex == 0) {
            random = 0.000030517578125f * (f32)rand();
            actor->translation[1] = __fnmsubs(30.0f, random, (f32)(height + lbl_803139B4[actor->objectIndex].y));
            actor->motionIndex = 1;
        } else actor->translation[1] = height + lbl_803139B4[actor->objectIndex].y;
        actor->color[0] = 255.0f;
        random = 0.000030517578125f * (f32)rand();
        actor->pivot[1] = __fmadds(0.2f, random, 0.1f);
        actor->desiredMotion = (u16)(rand() % 8);
        actor->state = (s16)(actor->state + 1);
        return;
    case 1:
        actor->translation[1] = actor->translation[1] - actor->pivot[1];
        actor->color[0] = actor->color[0] - (f32)(rand() % 15 + 5);
        if (actor->color[0] <= 0.0f) {
            actor->color[0] = 0.0f;
            actor->state = lbl_8034779C == 1 ? 2 : 0;
        }
        moonfishFaceCamera(actor);
        actorDrawMotion(actor);
        if (actor->desiredMotion < 4) for (i = 0; i < 3; ++i) actor->scale[i] = actor->scale[i] + 0.05f;
        else for (i = 0; i < 3; ++i) actor->scale[i] = actor->scale[i] - 0.05f;
        {
            u16 old = actor->desiredMotion;
            actor->desiredMotion = (u16)(old + 1U);
            if (old >= 8) actor->desiredMotion = 0;
        }
        return;
    case 2: if (lbl_8034779C == 0) actor->state = 0; break;
    }
}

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
/* NON_MATCHING: moonfishUpdateCaptureBeam - pass 1: typed beam state and explicit double fused ray arithmetic change register and stack allocation. */
void moonfishUpdateCaptureBeam(UnkTask *task)
{
    actorWork *actor;
    actorModelAngles angles;
    f32 distance;
    f64 radial;
    s32 i, old;
    if (moonfishParentDead(task)) return;
    actor = task->unk24;
    distance = moonfishPlayerDistance(actor);
    vecAnglesFromDirection(&angles, lbl_803119E0.direction);
    switch (actor->substate) {
    case 0:
        if (lbl_80347778 == 2) {
            if (lbl_80347784 == 2 && actor->phase == 0) moonfishBeginBeam(actor);
        } else if (lbl_80347440 == 1 && distance < (f32)actor->modelData->header->nearDistance &&
                   ((*lbl_80311A60)->pressed & 0x100) && lbl_803477A0.elapsedFrames == 0 && actor->phase == 0) {
            if (lbl_80347794 != 0) {
                if (lbl_80347794 == 8) moonfishBeginBeam(actor);
            } else {
                lbl_803477A0.elapsedFrames = 1;
                sndPlaySequence(0, 1, 3);
            }
        }
        if (lbl_803477A0.elapsedFrames > 0) {
            old = lbl_803477A0.elapsedFrames;
            lbl_803477A0.elapsedFrames = (s32)((u32)old + 1);
            if (old > 30) lbl_803477A0.elapsedFrames = 0;
        }
        return;
    case 1:
        vecAnglesFromDirection(&angles, lbl_803119E0.direction);
        radial = -1.600000023841858 * sin((f32)(0.00009587378f * (f32)(s32)angles.x));
        lbl_803136A8.beamOrigin[0] = (f32)((f64)(f32)(3.75f * lbl_803119E0.direction[0]) +
            __fmadd(sin((f32)(0.00009587378f * (f32)(s32)angles.y)), radial, lbl_803119E0.position[0]));
        lbl_803136A8.beamOrigin[1] = (f32)((f64)(f32)(3.75f * lbl_803119E0.direction[1]) +
            __fmadd(-1.600000023841858, cos((f32)(0.00009587378f * (f32)(s32)angles.x)), lbl_803119E0.position[1]));
        radial = -1.600000023841858 * sin((f32)(0.00009587378f * (f32)(s32)angles.x));
        lbl_803136A8.beamOrigin[2] = (f32)((f64)(f32)(3.75f * lbl_803119E0.direction[2]) +
            __fmadd(cos((f32)(0.00009587378f * (f32)(s32)angles.y)), radial, lbl_803119E0.position[2]));
        for (i = 0; i < 3; ++i) actor->translation[i] = lbl_803136A8.beamOrigin[i];
        actor->angles[0] = 0U - angles.x;
        actor->angles[1] = angles.y - 0x8000U;
        actor->angles[2] = angles.z;
        lbl_803136A8.beamStep[0] = (lbl_803139B4[actor->objectIndex].x - lbl_803119E0.position[0]) / 10.0f;
        lbl_803136A8.beamStep[2] = (lbl_803139B4[actor->objectIndex].z - lbl_803119E0.position[2]) / 10.0f;
        lbl_803136A8.beamStep[1] = ((f32)(2.5f + lbl_803139B4[actor->objectIndex].y) - lbl_803119E0.position[1]) / 10.0f;
        actor->phaseAngle = 0; actor->motionIndex = 0; actor->substate = 2; actor->stage = 0;
        for (i = 0; i < 3; ++i) actor->scale[i] = 1.0f;
        /* fallthrough */
    case 2:
        for (i = 0; i < 3; ++i) actor->translation[i] += lbl_803136A8.beamStep[i];
        moonfishDrawCaptureBeamLine(lbl_803136A8.beamOrigin, actor->translation);
        old = actor->phaseAngle; actor->phaseAngle = (s16)(old + 1);
        if (old > 9) { actor->substate = 3; actor->phaseAngle = 0; }
        actor->frame = 0.0f; actorDrawMotion(actor); return;
    case 3:
        if (actor->stage == 0) actorHelperMotion(actor, 14);
        if (actor->frame >= (f32)((f32)actor->motion->frameCount - 1.0f)) {
            sndPlaySequence(0, 1, 0x25); actor->frame = 0.0f;
        }
        for (i = 0; i < 3; ++i) {
            if (actor->stage == 0) {
                actor->scale[i] += 0.5f;
                if (actor->scale[i] > 3.5f) { actor->scale[i] = 3.5f; actor->stage = 1; lbl_8034779C = 1; }
            } else {
                actor->scale[i] -= 0.5f;
                if (actor->scale[i] < 1.0f) { actor->scale[i] = 1.0f; actor->stage = 2; actor->substate = 4; }
            }
        }
        moonfishDrawCaptureBeamLine(lbl_803136A8.beamOrigin, actor->translation); actorDrawMotion(actor); return;
    case 4:
        for (i = 0; i < 3; ++i) actor->translation[i] = (f32)__fnmsub(2.0, lbl_803136A8.beamStep[i], actor->translation[i]);
        moonfishDrawCaptureBeamLine(lbl_803136A8.beamOrigin, actor->translation);
        old = actor->phaseAngle; actor->phaseAngle = (s16)(old + 1);
        if (old >= 4) { actor->substate = 0; actor->phaseAngle = 0; actor->phase = 2; }
        actor->frame = 0.0f; actorDrawMotion(actor); return;
    }
}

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
/* NON_MATCHING: moonfish - pass 1: typed lifecycle/child setup helpers and explicit fused scale arithmetic change switch and stack scheduling. */
void moonfish(UnkTask *task)
{
    s32 cameraMode = fldPlayerGetCharacterIndex();
    actorWork *actor = task->unk24;
    actorWork *child;
    UnkTask *childTask;
    f32 distance, speed, scale;
    s32 i, j, old;
    u32 flag;
    switch (task->unk19[0]) {
    case 0:
        scptTskInit(task);
        lbl_80347794 = 0; lbl_803477A0.elapsedFrames = 0;
        for (i = 0; i < 3; ++i) { lbl_803136A8.previousCameraPosition[i] = 0.0f; lbl_803136A8.scale[i] = 1.0f; }
        lbl_8034779C = 0; actor->phaseTimer = 0; actor->phase = 0; actor->ready = 0;
        lbl_80347790 = 0; lbl_8034778C = 0;
        fldPlayerSetFirstPersonToggleLock(0);
        lbl_80347778 = actor->modelData->header->mode;
        lbl_80347784 = 0;
        actor->objectIndex = (u16)(actor->modelData->header->flag - 0xAF0);
        actor->pivot[1] = 0.5f; actor->state = 0; actor->timer = 0; lbl_8034777C = 300;
        task->unk19[0] = inventoryFlagTest(actor->modelData->header->flag) ? 8 : 1;
        return;
    case 1:
        if (actor->textureList != 0) texLoadTexList(actor->textureList);
        if (actor->modelData->texture != 0) texLoadTexList(actor->modelData->texture);
        moonfishChildOrigin(actor, actor);
        actor->secondaryMotion = (s32)actor->modelData->motions->count > 1 ? actor->modelData->motions->entries[1] : 0;
        fldActorSetCameraPreset(0, actor);
        actor->flags74 = 0; actor->kind = 0; task->unk19[0] = 5; actor->state = 0;
        moonfishBodyTask = fldCreateObjectTask(task, moonfishUpdateBody);
        moonfishChildModel(moonfishBodyTask, actor, actor->modelData->resources->body);
        actorHelperMotion(moonfishBodyTask->unk24, 10);
        texLoadTexList(((actorWork *)moonfishBodyTask->unk24)->textureList);
        child = moonfishBodyTask->unk24;
        for (i = 0; i < 3; ++i) { child->translation[i] = actor->translation[i]; child->angles[i] = actor->angles[i]; }
        child->usePivotTransform = 1; child->state = 1; child->phase = 0;
        child->speed = fldActorGetScaledParameterAlt(actor, 12);
        child = moonfishBodyTask->unk24;
        speed = 0.0f;
        if (fldActorHasParameterCount(child, 15)) speed = (f32)child->modelData->header->speed * 0.03f;
        child->movementSpeed = speed; child->desiredMotion = 11;
        child = moonfishBodyTask->unk24;
        moonfishChildOrigin(child, actor);
        child->colorTimer = 0; child->colorIndex = 0; child->field230 = 0;
        child->objectIndex = (u16)(actor->modelData->header->flag - 0xAF0);
        child->drawMode = actor->drawMode;
        if (lbl_80310B3C[0x48 / 4] & 0x10) {
            childTask = fldCreateObjectTask(task, moonfishUpdateCaptureBeam);
            moonfishChildModel(childTask, actor, actor->modelData->resources->beam);
            texLoadTexList(((actorWork *)childTask->unk24)->textureList);
            actorHelperMotion(childTask->unk24, 14);
            child = childTask->unk24;
            for (i = 0; i < 3; ++i) child->pivot[i] = 0.0f;
            child->usePivotTransform = 1; child->state = 2; child->speed = 1.0f; child->drawMode = actor->drawMode;
            moonfishChildOrigin(child, actor); child->substate = 0;
            actor->phaseFrames = (s16)child->motion->frameCount;
            child->objectIndex = (u16)(actor->modelData->header->flag - 0xAF0);
        }
        actor->indicatorAngle = 0;
        for (i = 0; i < 4; ++i) {
            childTask = fldCreateObjectTask(task, moonfishUpdatePulseParticle);
            moonfishChildModel(childTask, actor, actor->modelData->resources->particle);
            child = childTask->unk24;
            child->secondaryMotion = (s32)actor->modelData->motions->count > 3 ? actor->modelData->motions->entries[3] : 0;
            texLoadTexList(child->textureList);
            child = childTask->unk24;
            scale = __fmadds(0.4f, (f32)i, 0.5f);
            for (j = 0; j < 3; ++j) child->scale[j] = scale;
            child->state = (s16)(-5 * i); child->drawMode = actor->drawMode; child->phaseFrames = 0;
            moonfishChildOrigin(child, actor);
            child->objectIndex = (u16)(actor->modelData->header->flag - 0xAF0);
        }
        for (i = 0; i < 30; ++i) {
            childTask = fldCreateObjectTask(task, moonfishUpdateFallingParticle);
            moonfishChildModel(childTask, actor, actor->modelData->resources->particle);
            child = childTask->unk24;
            child->secondaryMotion = (s32)actor->modelData->motions->count > 3 ? actor->modelData->motions->entries[3] : 0;
            texLoadTexList(child->textureList);
            child = childTask->unk24;
            child->state = 0; child->motionIndex = 0; child->desiredMotion = 0; child->drawMode = actor->drawMode;
            moonfishChildOrigin(child, actor);
            child->objectIndex = (u16)(actor->modelData->header->flag - 0xAF0);
        }
        return;
    case 7: case 255:
        {
            f32 delta[2] = {0.0f, 0.0f};
            lbl_80347794 = 0; actor->phase = 0;
            cameraSetLookInputOverride(delta, 0); fldPlayerSetFirstPersonToggleLock(0); lbl_803477A0.elapsedFrames = 0;
            for (i = 0; i < 3; ++i) lbl_803136A8.scale[i] = 1.0f;
            if (actor->textureList != 0 && actor->textureList->frameCount != 0) texListRelease(actor->textureList, 0);
            moonfishStopSounds(actor);
        }
        /* fallthrough */
    case 8:
        scptTskReleaseActor(actor); mapReleaseTaskRecordAndCollider(task); return;
    case 254: return;
    default:
        scptTskUpdateActor(actor);
        distance = moonfishPlayerDistance(actor);
        if (lbl_80347778 != 2) {
            for (i = 0; i < 3; ++i) { lbl_803136A8.previousCameraPosition[i] = lbl_803136A8.cameraPosition[i]; lbl_803136A8.cameraPosition[i] = lbl_803119E0.position[i]; }
            if (cameraMode == 0 && lbl_80347440 == 1 &&
                lbl_803136A8.previousCameraPosition[0] == lbl_803119E0.position[0] &&
                lbl_803136A8.previousCameraPosition[1] == lbl_803119E0.position[1] &&
                lbl_803136A8.previousCameraPosition[2] == lbl_803119E0.position[2] && (lbl_80310B3C[0x48 / 4] & 0x10)) {
                lbl_80347790 = 1;
                old = actor->timer; actor->timer = (s16)(old + 1);
                if (old >= 15) {
                    moonfishUpdateCameraAttachment(task);
                    if (distance < (f32)actor->modelData->header->nearDistance && actor->phase == 0) {
                        moonfishIndicator(actor, actor->modelData->header->nearDistance);
                        if (actor->state == 0) lbl_80347794 = 0;
                    }
                    actor->timer = 15;
                }
            } else {
                lbl_80347790 = 0; lbl_80347794 = 0; actor->pivot[1] = 0.5f;
                actor->state = 0; actor->timer = 0; lbl_8034779C = 0; lbl_8034777C = 300;
            }
        } else {
            lbl_80347790 = 1;
            if (lbl_80347784 >= 1) moonfishUpdateCameraAttachment(task);
            if (actor->phase == 0) {
                if (lbl_80347784 == 1) moonfishIndicator(actor, actor->modelData->header->nearDistance);
                if (actor->state == 0) lbl_80347794 = 0;
            }
        }
        old = actor->phaseTimer; actor->phaseTimer = (s8)((u8)old + 1);
        if (old >= 45) {
            if ((actor->phase < 3 && (!(lbl_80310B3C[0x80 / 4] & 1) || actor->objectIndex == 17) &&
                 !(lbl_80310B3C[0x160 / 4] & 0x80000000) && (lbl_80310B3C[0x48 / 4] & 0x10) &&
                 lbl_80347408 == 0 && distance <= (f32)actor->modelData->header->farDistance && cameraMode == 0) ||
                (lbl_80347778 != 0 && distance <= (f32)actor->modelData->header->farDistance))
                moonfishUpdateProximitySounds(actor, (s32)distance);
            else moonfishStopSounds(actor);
            actor->phaseTimer = 45;
        }
        if (distance < (f32)actor->modelData->header->nearDistance || lbl_80347778 == 2) {
            moonfishUpdateCatchDialog(actor); fldPlayerSetFirstPersonToggleLock(actor->phase);
        }
        if ((u8)actor->phase == 5) {
            task->unk19[0] = 255;
            flag = actor->modelData->header->flag;
            lbl_80310B3C[flag >> 5] |= 1U << (flag & 31);
        }
        if (lbl_80347778 == 2 && ((*lbl_80311A60)->pressed & 0x100) && lbl_80347784 < 2) ++lbl_80347784;
        return;
    }
}
#pragma fp_contract on

/* [V] Only split80 private numeric definitions below are assigned here. */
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
const f32 moonfishParticleDegreesToRadians = 0.017453289f;
const f32 moonfishParticleSpawnRadius = 1.8f;
const f32 moonfishParticleSpawnHeightBase = -3.0f;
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
extern const f32 playerRankPercentScale;
extern const f32 playerRankDiscoveryTotal;
extern const f64 partyInitSignedIntToDoubleBias;
extern const f32 characterMaximumMpFloat;
extern const f64 characterGrowthSignedIntToDoubleBias;
