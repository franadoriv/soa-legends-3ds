#include "game/field/fld_utilities.h"

extern s32 sprintf(char *, const char *, ...);
extern s32 memcmp(const void *, const void *, u32);
extern void debugPrintf(const char *, ...);
extern f32 priorityToDepth(f32);
extern f32 fn_80291A5C(f32);
extern f32 __fmadds(f32, f32, f32);
extern void fn_80297DC8(u32);
extern void fn_80291064(gfxTexturedColorVertex *, s32, s32);
extern void fn_80299040(void *);
extern void fn_80298FE4(s32);
extern void njPushMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern void njTranslate(void *, f32, f32, f32);
extern void njRotateXYZ(void *, s32, s32, s32);
extern void njScale(void *, f32, f32, f32);
extern void fn_80288FC8(void *);
extern void fn_802872D4(void *);
extern void njPopMatrixEx(void);
extern void billboardRotateZXY(s32, s32, s32, s32);
extern void fn_8028A8C0(gfxTexturedColorVertex *, s32, s32);
extern void modelOffsetUv(void *, s32, s32, s32);
extern void fldBattleResultsUpdate(void);
extern void fldBattleResultsAllocWork(void);

extern const char lbl_802B0D00[];
extern const char lbl_802B0D20[];
extern const char lbl_802B0D40[];
extern const s32 lbl_802B0CF0[4];
extern const s32 lbl_802DFF1C[0x2E];
extern s32 lbl_80311AD4[11];
extern fldManshipActorView *lbl_80347450;
extern fldManshipSaveTable *lbl_80347468;
extern s32 lbl_80346DD4;

static fldManshipState fldManshipStateBuffer;
static fldManshipActorView *fldManshipActorSlots[0x40];
static s32 fldManshipStateIsNew;
static s32 fldManshipSavedStateCount;

/* NON_MATCHING: fldManshipStoreState - pass 1: indexed and advancing-pointer copy probes give different unrolling; lookup, removal, and full registry scan reviewed. */
void fldManshipStoreState(u16 id, const fldManshipState *state)
{
    char message[0x34];
    char removeMessage[0x34];
    u16 actorId = id;
    s32 savedSlot;
    s32 scanIndex;
    u8 *savedBytes;
    const s32 *stateByteOffset;

    if (lbl_80311AD4[6] != 8) {
        savedSlot = findEntryIndex(lbl_80347468, &actorId, 0x40, 2);
        if (savedSlot == -1) {
            sprintf(message, lbl_802B0D00, (s32)lbl_80347450->position.x,
                (s32)lbl_80347450->position.z);
            debugPrintf(message);
            return;
        }
        savedBytes = lbl_80347468->records[savedSlot];
        stateByteOffset = lbl_802DFF1C;
        for (scanIndex = 0; scanIndex < 0x2E; scanIndex++, stateByteOffset++) {
            *savedBytes++ = ((const u8 *)state)[*stateByteOffset];
        }
    } else {
        savedSlot = findEntryIndex(lbl_80347468, &actorId, 0x40, 2);
        if (savedSlot == -1) {
            sprintf(removeMessage, lbl_802B0D20, (s32)lbl_80347450->position.x,
                (s32)lbl_80347450->position.z);
            debugPrintf(removeMessage);
            return;
        }
        lbl_80347468->ids[savedSlot] = 0;
        fldManshipSavedStateCount = (s32)((u32)fldManshipSavedStateCount - 1);
    }
    for (scanIndex = 0; scanIndex < 0x40; scanIndex++) {
        if (fldManshipActorSlots[scanIndex] != 0 && actorId == fldManshipActorSlots[scanIndex]->id) {
            fldManshipActorSlots[scanIndex] = 0;
            break;
        }
    }
}

s32 fldManshipIsNewState(void)
{
    return fldManshipStateIsNew;
}

/* NON_MATCHING: fldManshipAcquireState - pass 1: indexed and advancing-pointer restore probes give different unrolling; full registry, existing slot, and allocation failure paths reviewed. */
fldManshipState *fldManshipAcquireState(fldManshipActorView *actor)
{
    char message[0x34];
    u16 emptyId;
    s32 savedSlot;
    s32 scanIndex;
    u8 *savedBytes;
    const s32 *stateByteOffset;

    for (scanIndex = 0; scanIndex < sizeof(fldManshipStateBuffer); scanIndex++) {
        ((u8 *)&fldManshipStateBuffer)[scanIndex] = 0;
    }
    for (scanIndex = 0; scanIndex < 0x40; scanIndex++) {
        if (fldManshipActorSlots[scanIndex] == 0) {
            fldManshipActorSlots[scanIndex] = actor;
            break;
        }
    }
    savedSlot = findEntryIndex(lbl_80347468, &actor->id, 0x40, 2);
    if (savedSlot == -1) {
        emptyId = 0;
        savedSlot = findEntryIndex(lbl_80347468, &emptyId, 0x40, 2);
        if (savedSlot == -1) {
            sprintf(message, lbl_802B0D40, (s32)lbl_80347450->position.x,
                (s32)lbl_80347450->position.z, actor->id);
            debugPrintf(message);
            return 0;
        }
        lbl_80347468->ids[savedSlot] = actor->id;
        fldManshipStateIsNew = 1;
        fldManshipSavedStateCount = (s32)((u32)fldManshipSavedStateCount + 1);
    } else {
        savedBytes = lbl_80347468->records[savedSlot];
        stateByteOffset = lbl_802DFF1C;
        for (scanIndex = 0; scanIndex < 0x2E; scanIndex++, stateByteOffset++) {
            ((u8 *)&fldManshipStateBuffer)[*stateByteOffset] = *savedBytes++;
        }
        fldManshipStateIsNew = 0;
    }
    fldManshipStateBuffer.active = 1;
    return &fldManshipStateBuffer;
}

void fldWorldToCellLocalPos(fldVector3 *point, fldVector3 *result)
{
    f32 centerZ = 7200.0f + ((f32)(s32)-(2400.0f *
        (f32)(s32)((7200.0f - point->z) / 2400.0f)) - 1200.0f);
    f32 centerX = 8400.0f + ((f32)(s32)-(2400.0f *
        (f32)(s32)((8400.0f - point->x) / 2400.0f)) - 1200.0f);
    f32 x = point->x;
    result->x = x - centerX;
    result->y = point->y;
    result->z = point->z - centerZ;
}

#pragma fp_contract off
void vecSetLength(fldVector3 *vector, f32 length)
{
    f32 x = vector->x;
    f32 y;
    f32 z;
    f32 factor;
    if (x == 0.0f && vector->y == 0.0f && vector->z == 0.0f) {
        vector->x = length;
        return;
    }
    y = vector->y;
    z = vector->z;
    factor = __fmadds(x, x, y * y);
    z = z * z;
    factor = length / fn_80291A5C(z + factor);
    vector->x *= factor;
    vector->y *= factor;
    vector->z *= factor;
}
#pragma fp_contract on

s32 findEntryIndex(const void *base, const void *key, s32 entryCount, s32 entrySize)
{
    s32 entryIndex;
    const u8 *entry;
    switch (entrySize) {
    case 1:
        for (entry = base, entryIndex = 0; entryIndex < entryCount; entry++, entryIndex++) {
            if (memcmp(entry, key, 1) == 0) return entryIndex;
        }
        break;
    case 2:
        for (entry = base, entryIndex = 0; entryIndex < entryCount; entry += 2, entryIndex++) {
            if (memcmp(entry, key, 2) == 0) return entryIndex;
        }
        break;
    case 4:
        for (entry = base, entryIndex = 0; entryIndex < entryCount; entry += 4, entryIndex++) {
            if (memcmp(entry, key, 4) == 0) return entryIndex;
        }
        break;
    }
    return -1;
}

s32 countDecimalDigits(s32 number)
{
    s32 digitCount;
    for (digitCount = 1; digitCount < 15; digitCount++) {
        number /= 10;
        if (number == 0) return digitCount;
    }
    return 0;
}

/* NON_MATCHING: getDecimalDigit - pass 1: unsigned power setup and signed-division registers differ; original caller digit bound 1..10 verified. */
s32 getDecimalDigit(register s32 number, s32 digitPosition)
{
    register u32 divisor = 1;
    s32 powerIndex;
    s32 exponent = (s32)((u32)digitPosition - 1);
    for (powerIndex = 0; powerIndex < exponent; powerIndex++) {
        divisor *= 10;
    }
    /* [V] All active assembly/data references are the two calls in CAC04.
     * Both count down from 90278(number), whose repeated signed division by
     * ten returns 1..10 for every s32. Thus digitPosition is 1..10 at every call and
     * divisor is a nonzero power of ten through 1000000000. */
    number /= (s32)divisor;
    return number % 10;
}

void gfxDrawTexturedRect(u32 texture, u32 color, f32 x, f32 y, f32 priority,
    f32 width, f32 height, f32 u, f32 v, f32 uWidth, f32 vHeight)
{
    gfxTexturedColorVertex vertices[4];
    f32 right = x + width;
    f32 bottom = y + height;
    f32 z;
    f32 uRight;
    f32 vBottom;
    vertices[0].position.x = x;
    vertices[2].position.x = x;
    vertices[0].position.y = y;
    vertices[1].position.x = right;
    vertices[1].position.y = y;
    vertices[2].position.y = bottom;
    vertices[3].position.x = right;
    vertices[3].position.y = bottom;
    z = priorityToDepth(priority);
    uRight = u + uWidth;
    vertices[3].position.z = z;
    vBottom = v + vHeight;
    vertices[2].position.z = z;
    vertices[1].position.z = z;
    vertices[0].position.z = z;
    vertices[0].u = u;
    vertices[0].v = v;
    vertices[1].u = uRight;
    vertices[1].v = v;
    vertices[2].u = u;
    vertices[2].v = vBottom;
    vertices[3].u = uRight;
    vertices[3].v = vBottom;
    vertices[3].color = color;
    vertices[2].color = color;
    vertices[1].color = color;
    vertices[0].color = color;
    fn_80297DC8(texture);
    fn_80291064(vertices, 4, 1);
}

void zeroBytes(u8 *bytes, u32 size)
{
    u32 byteIndex;
    for (byteIndex = 0; byteIndex < size; byteIndex++) {
        *bytes++ = 0;
    }
}

/* NON_MATCHING: fldCalcBlendWeight - pass 1: wrapped-distance selection branches differ after two probes; negated less-than preserves the original unordered branch. */
f32 fldCalcBlendWeight(s32 sampleX, s32 sampleZ, f32 targetX, f32 targetZ)
{
    f32 dx = targetX - (f32)sampleX;
    f32 dz;
    f32 wrappedDistance;
    f32 biasedDistance;
    if (dx < 0.0f) dx = -dx;
    dz = targetZ - (f32)sampleZ;
    if (dz < 0.0f) dz = -dz;
    wrappedDistance = 16800.0f - dx;
    /* [V] Original bge takes the replacement path for unordered compares too. */
    if (!(dx < wrappedDistance)) {
        dx = wrappedDistance;
    }
    wrappedDistance = 14400.0f - dz;
    if (!(dz < wrappedDistance)) {
        dz = wrappedDistance;
    }
    biasedDistance = 1.0f + fn_80291A5C(dx * dx + dz * dz);
    return 1000000.0f / (biasedDistance * biasedDistance);
}

void drawObjectWithTransform(gfxObjectTransform *transform)
{
    fn_80299040(transform->textureList);
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njTranslate(0, transform->translation.x, transform->translation.y, transform->translation.z);
    njRotateXYZ(0, transform->rotation.x, transform->rotation.y, transform->rotation.z);
    njScale(0, transform->scale.x, transform->scale.y, transform->scale.z);
    fn_80288FC8(transform->object);
    njPopMatrixEx();
}

void drawTransformedObject(gfxObjectTransform *transform)
{
    fn_80299040(transform->textureList);
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njTranslate(0, transform->translation.x, transform->translation.y, transform->translation.z);
    njRotateXYZ(0, transform->rotation.x, transform->rotation.y, transform->rotation.z);
    njScale(0, transform->scale.x, transform->scale.y, transform->scale.z);
    fn_802872D4(transform->object);
    njPopMatrixEx();
}

/* NON_MATCHING: gfxDrawTransformedQuad - pass 1: local-array and pointer declaration orders retain scheduling differences; all four vertices use signed halfword UV loads. */
void gfxDrawTransformedQuad(s32 useQuadRotation, gfxQuad *quad)
{
    s32 stripOrder[4];
    gfxTexturedColorVertex vertices[4];
    s32 *orderCursor = stripOrder;
    gfxTexturedColorVertex *outVertex = vertices;
    s32 stripVertex;
    s32 quadVertex;
    s32 xyAngle;
    stripOrder[0] = lbl_802B0CF0[0];
    stripOrder[1] = lbl_802B0CF0[1];
    stripOrder[2] = lbl_802B0CF0[2];
    stripOrder[3] = lbl_802B0CF0[3];
    for (stripVertex = 0; stripVertex < 4; stripVertex++, outVertex++) {
        quadVertex = *orderCursor++;
        outVertex->position.x = quad->positions[quadVertex].x;
        outVertex->position.y = quad->positions[quadVertex].y;
        outVertex->position.z = quad->positions[quadVertex].z;
        outVertex->u = 0.003921569f * (f32)quad->uvs[quadVertex].u;
        outVertex->v = 0.003921569f * (f32)quad->uvs[quadVertex].v;
        outVertex->color = quad->vertexColors[quadVertex];
    }
    fn_80299040(quad->textureList);
    fn_80298FE4(0);
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njTranslate(0, quad->translation.x, quad->translation.y, quad->translation.z);
    if (useQuadRotation == 0) {
        billboardRotateZXY(0, 0, 0, 0);
    } else {
        xyAngle = quad->rotation.y;
        njRotateXYZ(0, xyAngle, xyAngle, quad->rotation.z);
    }
    njScale(0, quad->scale.x, quad->scale.y, quad->scale.z);
    fn_8028A8C0(vertices, 4, 1);
    njPopMatrixEx();
}

void gfxInitQuad(gfxQuad *quad)
{
    quad->rotation.x = 0;
    quad->rotation.y = 0;
    quad->rotation.z = 0;
    quad->scale.x = 1.0f;
    quad->scale.y = 1.0f;
    quad->scale.z = 1.0f;
    quad->positions = quad->points;
    quad->vertexColors = quad->colors;
    quad->uvs = quad->texcoords;
    quad->vertexCount = 4;
    quad->positions[0].x = -1.0f;
    quad->positions[0].y = -1.0f;
    quad->positions[1].x = 1.0f;
    quad->positions[1].y = -1.0f;
    quad->positions[2].x = 1.0f;
    quad->positions[2].y = 1.0f;
    quad->positions[3].x = -1.0f;
    quad->positions[3].y = 1.0f;
    quad->uvs[0].u = 0;
    quad->uvs[0].v = 0;
    quad->uvs[1].u = 0x100;
    quad->uvs[1].v = 0;
    quad->uvs[2].u = 0x100;
    quad->uvs[2].v = 0x100;
    quad->uvs[3].u = 0;
    quad->uvs[3].v = 0x100;
    quad->positions[0].z = 0.0f;
    quad->vertexColors[0] = -1;
    quad->positions[1].z = 0.0f;
    quad->vertexColors[1] = -1;
    quad->positions[2].z = 0.0f;
    quad->vertexColors[2] = -1;
    quad->positions[3].z = 0.0f;
    quad->vertexColors[3] = -1;
}

void mldScrollObjectUV(void *object, s32 uOffset, s32 vOffset)
{
    if ((s16)uOffset != 0 && (s16)vOffset != 0) {
        modelOffsetUv(object, uOffset, vOffset, 2);
    } else if ((s16)uOffset != 0) {
        modelOffsetUv(object, uOffset, vOffset, 0);
    } else if ((s16)vOffset != 0) {
        modelOffsetUv(object, uOffset, vOffset, 1);
    }
}

/* NON_MATCHING: fldGetWorldCellCenter - pass 1: direct-store and precomputed-center probes retain temporary-register and stack-slot differences; both input coordinates precede stores. */
void fldGetWorldCellCenter(fldVector3 *point, fldVector3 *result)
{
    f32 centerZ = 7200.0f + ((f32)(s32)-(2400.0f *
        (f32)(s32)((7200.0f - point->z) / 2400.0f)) - 1200.0f);
    f32 centerX = 8400.0f + ((f32)(s32)-(2400.0f *
        (f32)(s32)((8400.0f - point->x) / 2400.0f)) - 1200.0f);
    result->x = centerX;
    result->y = 0.0f;
    result->z = centerZ;
}

void fldGridCellToWorldCenter(fldIntVector3 *grid, fldVector3 *result)
{
    result->x = (2400.0f * -(f32)grid->x + 8400.0f) - 1200.0f;
    result->y = 0.0f;
    result->z = (2400.0f * -(f32)grid->z + 7200.0f) - 1200.0f;
}

s32 fldMakeCellRelativeAndClassify(fldVector3 *point, fldIntVector3 *grid)
{
    s32 relativeColumn;
    s32 relativeRow;
    s32 relativeX;
    s32 pointColumn = (s32)((8400.0f - point->x) / 2400.0f);
    s32 pointRow = (s32)((7200.0f - point->z) / 2400.0f);
    grid->x = (s32)((u32)grid->x - (u32)pointColumn);
    relativeColumn = grid->x;
    if (relativeColumn <= -6) grid->x = 1;
    else if (relativeColumn >= 6) grid->x = -1;
    grid->z = (s32)((u32)grid->z - (u32)pointRow);
    relativeRow = grid->z;
    if (relativeRow <= -5) grid->z = 1;
    else if (relativeRow >= 5) grid->z = -1;
    relativeX = grid->x;
    if (relativeX == 0 && grid->z == 0) return 0x43;
    if ((f32)__fabs((f32)relativeX) <= 1.0f &&
        (f32)__fabs((f32)grid->z) <= 1.0f) return 0x41;
    return 0x4E;
}

void fldWorldToGridCell(fldVector3 *point, fldIntVector3 *grid)
{
    grid->x = (s32)((8400.0f - point->x) / 2400.0f);
    grid->y = 0;
    grid->z = (s32)((7200.0f - point->z) / 2400.0f);
}

s32 fldPollBattleResults(void)
{
    fldBattleResultsUpdate();
    return lbl_80346DD4;
}

void fldInitBattleResults(void)
{
    fldBattleResultsAllocWork();
}

/* [V] The B50 pool object is float -1 followed by an unused zero word. */
__declspec(section ".sdata2") const f32 fldUtilitiesPoolTail = 0.0f;
