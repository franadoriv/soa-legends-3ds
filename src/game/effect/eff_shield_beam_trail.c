#include "game/effect/eff_shield_beam_trail.h"
#include "game/effect/eff_screen_edges.h"
void *memcpy(void *, const void *, u32);
f32 __fmadds(f32, f32, f32);
f32 __fmsubs(f32, f32, f32);

typedef struct effFadedTrailParams {
    u32 parameterWordCount;
    u32 unk4;
    u32 unk8;
    u32 unkC;
    u32 unk10;
    u32 unk14;
    u32 drawFlags;
    u32 unk1C;
    u32 unk20;
    u32 unk24;
    u32 unk28;
    u32 unk2C;
    u32 unk30;
    u32 unk34;
    u32 unk38;
    u32 unk3C;
    u32 unk40;
    u32 unk44;
    u32 startImmediately;
    u32 useTexture;
    u32 blendMode;
    u32 loopTextureFrames;
    u32 projectToScreen;
    s32 startRed;
    s32 startGreen;
    s32 startBlue;
    s32 interpolateColor;
    s32 endRed;
    s32 endGreen;
    s32 endBlue;
    u32 edgeFadePercent;
    u32 edgeColorMode;
    u32 edgeAlphaPercent;
    s32 edgeStartRed;
    s32 edgeStartGreen;
    s32 edgeStartBlue;
    s32 edgeEndRed;
    s32 edgeEndGreen;
    s32 edgeEndBlue;
    f32 firstEdgeOffsetX;
    f32 firstEdgeOffsetY;
    f32 firstEdgeOffsetZ;
    f32 secondEdgeOffsetX;
    f32 secondEdgeOffsetY;
    f32 secondEdgeOffsetZ;
    u32 headFadeLength;
    u32 maxNodeCount;
    u32 tailFadeLength;
    u32 textureRepeatNodes;
    s32 fadeInFrames;
    s32 fadeOutFrames;
    s32 lifetimeFrames;
    s32 scrollUStep;
    s32 scrollVStep;
    u32 unkD8;
    u32 unkDC;
    u32 unkE0;
    u32 unkE4;
    u32 unkE8;
    u32 unkEC;
    u32 unkF0;
    u32 unkF4;
    u32 unkF8;
    u32 unkFC;
    u32 unk100;
    u32 unk104;
    u32 unk108;
    u32 unk10C;
    u32 unk110;
    u32 unk114;
    u32 unk118;
    u32 unk11C;
    u32 unk120;
    u32 unk124;
    u32 unk128;
    u32 unk12C;
    u32 unk130;
    u32 unk134;
    u32 unk138;
    u32 unk13C;
    u32 unk140;
    u32 unk144;
    u32 unk148;
    u32 unk14C;
    u32 unk150;
    u32 unk154;
    u32 unk158;
    u32 unk15C;
    u32 unk160;
    u32 unk164;
    u32 unk168;
    u32 unk16C;
    u32 unk170;
    u32 unk174;
    u32 unk178;
    u32 unk17C;
    u32 unk180;
    u32 unk184;
    u32 unk188;
    u32 unk18C;
    u32 unk190;
    u32 unk194;
    u32 unk198;
    u32 unk19C;
    u32 unk1A0;
    u32 unk1A4;
    u32 unk1A8;
    u32 unk1AC;
    u32 unk1B0;
    u32 unk1B4;
    u32 unk1B8;
    u32 unk1BC;
    u32 unk1C0;
    u32 unk1C4;
    u32 unk1C8;
    u32 unk1CC;
    u32 unk1D0;
    u32 unk1D4;
    u32 unk1D8;
    u32 unk1DC;
    u32 unk1E0;
    u32 unk1E4;
    u32 unk1E8;
    u32 unk1EC;
    u32 unk1F0;
    u32 unk1F4;
    u32 unk1F8;
    u32 unk1FC;
} effFadedTrailParams;
typedef struct effBeamParams {
    u32 parameterWordCount;
    u32 unk4;
    u32 unk8;
    u32 unkC;
    u32 unk10;
    u32 unk14;
    u32 unk18;
    u32 unk1C;
    u32 unk20;
    u32 unk24;
    u32 unk28;
    u32 unk2C;
    u32 unk30;
    u32 unk34;
    u32 unk38;
    u32 unk3C;
    u32 unk40;
    u32 unk44;
    u32 startImmediately;
    u32 targetTaskIdOffset;
    u32 targetNodeIndex;
    f32 targetOffsetX;
    f32 targetOffsetY;
    f32 targetOffsetZ;
    f32 minHalfWidth;
    f32 halfWidthRandomRange;
    u32 nodeScatterPercent;
    u32 pathBulgePercent;
    s32 randomizeBulgeAngle;
    u32 blendMode;
    s32 centerRed;
    s32 centerGreen;
    s32 centerBlue;
    f32 edgeWidth;
    s32 edgeRed;
    s32 edgeGreen;
    s32 edgeBlue;
    f32 unk94;
    f32 endpointScatterRadius;
    u32 useTexture;
    s32 textureFrame;
    u32 visibleFramesMin;
    u32 visibleFramesRandomRange;
    u32 hiddenFramesRandomRange;
    s32 segmentCount;
    u32 lifetimeFrames;
    u32 useForwardEndpoint;
    f32 forwardLength;
    u32 perspectiveWidth;
    u32 unkC4;
    u32 unkC8;
    u32 unkCC;
    u32 unkD0;
    u32 unkD4;
    u32 unkD8;
    u32 unkDC;
    u32 unkE0;
    u32 unkE4;
    u32 unkE8;
    u32 unkEC;
    u32 unkF0;
    u32 unkF4;
    u32 unkF8;
    u32 unkFC;
    u32 unk100;
    u32 unk104;
    u32 unk108;
    u32 unk10C;
    u32 unk110;
    u32 unk114;
    u32 unk118;
    u32 unk11C;
    u32 unk120;
    u32 unk124;
    u32 unk128;
    u32 unk12C;
    u32 unk130;
    u32 unk134;
    u32 unk138;
    u32 unk13C;
    u32 unk140;
    u32 unk144;
    u32 unk148;
    u32 unk14C;
    u32 unk150;
    u32 unk154;
    u32 unk158;
    u32 unk15C;
    u32 unk160;
    u32 unk164;
    u32 unk168;
    u32 unk16C;
    u32 unk170;
    u32 unk174;
    u32 unk178;
    u32 unk17C;
    u32 unk180;
    u32 unk184;
    u32 unk188;
    u32 unk18C;
    u32 unk190;
    u32 unk194;
    u32 unk198;
    u32 unk19C;
    u32 unk1A0;
    u32 unk1A4;
    u32 unk1A8;
    u32 unk1AC;
    u32 unk1B0;
    u32 unk1B4;
    u32 unk1B8;
    u32 unk1BC;
    u32 unk1C0;
    u32 unk1C4;
    u32 unk1C8;
    u32 unk1CC;
    u32 unk1D0;
    u32 unk1D4;
    u32 unk1D8;
    u32 unk1DC;
    u32 unk1E0;
    u32 unk1E4;
    u32 unk1E8;
    u32 unk1EC;
    u32 unk1F0;
    u32 unk1F4;
    u32 unk1F8;
    u32 unk1FC;
} effBeamParams;
typedef struct effTrailStripParams {
    u32 parameterWordCount;
    u32 unk4;
    u32 unk8;
    u32 unkC;
    u32 unk10;
    u32 unk14;
    u32 drawFlags;
    u32 unk1C;
    u32 unk20;
    u32 unk24;
    u32 unk28;
    u32 unk2C;
    u32 unk30;
    u32 unk34;
    u32 unk38;
    u32 unk3C;
    u32 unk40;
    u32 unk44;
    u32 startImmediately;
    u32 useTexture;
    u32 blendMode;
    u32 loopTextureFrames;
    u32 projectToScreen;
    u32 red;
    u32 green;
    u32 blue;
    f32 firstEdgeOffsetX;
    f32 firstEdgeOffsetY;
    f32 firstEdgeOffsetZ;
    f32 secondEdgeOffsetX;
    f32 secondEdgeOffsetY;
    f32 secondEdgeOffsetZ;
    u32 headFadeNodes;
    u32 maxNodeCount;
    u32 tailFadeNodes;
    u32 textureRepeatNodes;
    s32 lifetimeFrames;
    s32 scrollUStep;
    s32 scrollVStep;
    u32 unk9C;
    u32 unkA0;
    u32 unkA4;
    u32 unkA8;
    u32 unkAC;
    u32 unkB0;
    u32 unkB4;
    u32 unkB8;
    u32 unkBC;
    u32 unkC0;
    u32 unkC4;
    u32 unkC8;
    u32 unkCC;
    u32 unkD0;
    u32 unkD4;
    u32 unkD8;
    u32 unkDC;
    u32 unkE0;
    u32 unkE4;
    u32 unkE8;
    u32 unkEC;
    u32 unkF0;
    u32 unkF4;
    u32 unkF8;
    u32 unkFC;
    u32 unk100;
    u32 unk104;
    u32 unk108;
    u32 unk10C;
    u32 unk110;
    u32 unk114;
    u32 unk118;
    u32 unk11C;
    u32 unk120;
    u32 unk124;
    u32 unk128;
    u32 unk12C;
    u32 unk130;
    u32 unk134;
    u32 unk138;
    u32 unk13C;
    u32 unk140;
    u32 unk144;
    u32 unk148;
    u32 unk14C;
    u32 unk150;
    u32 unk154;
    u32 unk158;
    u32 unk15C;
    u32 unk160;
    u32 unk164;
    u32 unk168;
    u32 unk16C;
    u32 unk170;
    u32 unk174;
    u32 unk178;
    u32 unk17C;
    u32 unk180;
    u32 unk184;
    u32 unk188;
    u32 unk18C;
    u32 unk190;
    u32 unk194;
    u32 unk198;
    u32 unk19C;
    u32 unk1A0;
    u32 unk1A4;
    u32 unk1A8;
    u32 unk1AC;
    u32 unk1B0;
    u32 unk1B4;
    u32 unk1B8;
    u32 unk1BC;
    u32 unk1C0;
    u32 unk1C4;
    u32 unk1C8;
    u32 unk1CC;
    u32 unk1D0;
    u32 unk1D4;
    u32 unk1D8;
    u32 unk1DC;
    u32 unk1E0;
    u32 unk1E4;
    u32 unk1E8;
    u32 unk1EC;
    u32 unk1F0;
    u32 unk1F4;
    u32 unk1F8;
    u32 unk1FC;
} effTrailStripParams;

/* [V] Both divisions are signed. The nonzero divisor is selected by the
 * original. Traversal indices of the allocated, acyclic 0x5C-byte list
 * are positive and below INT_MAX in the 32-bit address space. With -1,
 * the remainder is zero; with any other divisor division cannot overflow.
 * The multiply intentionally wraps before the second signed division. */
static s16 trailCoordinate(u32 index, u32 period)
{
    s32 divisor = period ? (s32)period : 1;
    s32 remainder = (s32)(index - 1) % divisor;
    return (s16)((s32)((u32)remainder * 255U) / divisor);
}
const f32 effBeamDefaultSortDepth[2] = { -100.0f, 0.0f };
/* NON_MATCHING: effShieldUpdateActiveTask - pass 1: typed bit-preserving position copies change register allocation; ADED0 receives work and parent, signed reset byte, nullable parent data, original three mode consumers and completion reset/transition. */
void effShieldUpdateActiveTask(UnkTask *task, BWork *work) {
    u8 shieldState;
    effShieldEffect * shield;
    BParams * parameters;

    parameters = work->resource->parameters;
    shield = work->unk268;
    if ((s8) work->needsReset != 0) {
        effUpdateAttachmentFromParameters(work, work->parent);
    }
    scptTskUpdateActor(work);
    updateWorkWorldTransform(work);
    if ((s8) work->needsReset != 0) {
        effShieldResetNodes(work, shield);
        work->needsReset = 0U;
    } else if ((s32) parameters->unk44 <= 0) {
        memcpy(&shield->positionX, &work->positionX, sizeof(BVec));
        shield->rotationX = (s32) work->rotationX;
        shield->rotationY = (s32) work->rotationY;
        shield->rotationZ = (s32) work->rotationZ;
    }
    shieldState = shield->state;
    switch ((s8) shieldState) {
    case 0:
        effShieldUpdateAssembly(work, shield);
        break;
    case 1:
        effShieldUpdatePulse(work, shield);
        break;
    case 2:
        effShieldUpdateDispersal(work, shield);
        break;
    }
    if ((s32) shield->state == 3) {
        if ((u32) parameters->unk10 != 0U) {
            effShieldResetNodes(work, shield);
            return;
        }
        ((BWork *)task->unk24)->completed = 1;
        task->unk19[0] = 1;
        return;
    }
    effShieldUpdateAndDrawNodes(work, shield);
}

/* NON_MATCHING: effSilverShild - pass 1: typed task and ring cleanup change branch allocation; All states, two-word original B45D4 call, task priority, list-next read before free, optional effect block and retry count. */
void effSilverShild(UnkTask *task) {
    s32 nodeMissing;
    u8 taskState;
    effShieldEffect * shield;
    BWork * work;
    effShieldNode * releasedNode;
    effShieldEffect * releasedShield;
    BParent * parent;
    effShieldNode * node;

    work = task->unk24;
    if (task->unk18 & 0x20) {
        task->unk19[0] = 0xFF;
    }
    taskState = task->unk19[0];
    switch ((s32) taskState) {
    case 0x0:
        task->unk1B = 0xFA;
        work->unk26C = 1;
        scptTskInit(task);
        parent = work->parent;
        if (parent != 0) {
            parent->hidden = 0;
            parent->drawCallback = &effScriptDrawNoOp;
            parent->cleanupCallback = &effFinishEffectCycle;
        }
        work->unk268 = memCallocField(1, 0x114U);
        work->flags = (s32) (work->flags | 0x1800);
        work->depthFadeMode = 0;
        effShieldInitRingMesh(work, work->unk268);
        task->unk19[0] = 1;
        task->unk20 = -200.0f;
        /* fallthrough */
    case 0x1:
        scptTskUpdateActor(work);
        return;
    case 0x2:
        effShieldUpdateActiveTask(task, work);
        return;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        shield = work->unk268;
        if (shield != 0) {
            node = shield->nodes;
            if (node == 0) {

            } else {
loop_24:
                if (node != 0) {
                    releasedNode = node;
                    nodeMissing = releasedNode == 0;
                    node = node->next;
                    if (nodeMissing == 0) {
                        memFreeField(releasedNode);
                    }
                    goto loop_24;
                }
                shield->outermostRing = 0;
                shield->nodes = 0;
            }
            releasedShield = work->unk268;
            if (releasedShield != 0) {
                memFreeField(releasedShield);
                work->unk268 = 0;
            }
        }
        mapReleaseTaskRecordAndCollider(task);
        return;
    case 0x4:
        if ((u32) work->resource->parameters->unk0 >= 0x33U) {
            task->unk19[0] = 0;
        }
        return;
    }
}

/* NON_MATCHING: effDrawFadedTrail - Vector copies still emit memcpy calls; stack layout, registers and literal placement differ. */
void effDrawFadedTrail(BWork *work) {
    BDrawState draw;
    BQuad quad;
    BVec corners[4];
    BPoint screen[4];
    u8 blendAlpha;
    f32 alphaScale;
    f32 one;
    f32 maxAlpha;
    f32 edgeAlphaScale;
    s16 firstU;
    s16 secondU;
    s16 scrollUBeforeLowWrap;
    s16 scrollUBeforeHighWrap;
    s16 scrollVBeforeLowWrap;
    s16 scrollVBeforeHighWrap;
    s32 textureFrameCount;
    u32 edgeColorMode;
    effFadedTrailParams * parameters;
    BTrailNode * alphaNeighbor;
    BTrailNode * edgeColorNeighbor;
    BTrailNode * innerCornerNeighbor;
    BTrailNode * colorNeighbor;
    BTrailNode * firstEdgeNeighbor;
    BTrailNode * secondEdgeNeighbor;
    BTrailNode * outerCornerNeighbor;
    BTrailNode * node;

    blendAlpha = 0;
    parameters = (effFadedTrailParams *)work->resource->parameters;
    drawStateInitDefault(&draw);
    node = work->effectWork;
    edgeAlphaScale = (f32) parameters->edgeAlphaPercent / 100.0f;
    if (edgeAlphaScale <= lbl_80348E88) {
        edgeAlphaScale = lbl_80348ED8;
    } else if (edgeAlphaScale > lbl_80348E70) {
        edgeAlphaScale = lbl_80348E70;
    }
    setBlendModeFactors(&draw, parameters->blendMode, &blendAlpha);
    if ((u32) parameters->blendMode == 3U) {
        quad.premultiply = 1;
    } else {
        quad.premultiply = 0;
    }
    draw.unk24 = work->unk2C;
    fn_80296E4C(0U);
    fn_80296ED4(0x2000);
    fn_80296EEC(1, 3, 0);
    one = lbl_80348E70;
    maxAlpha = lbl_80348E9C;
loop_37:
    if ((node != 0) && ((void *) node->unk58 != 0)) {
        if (node->unk3C & 1) {
            memcpy(&corners[0], &node->unk24, sizeof(BVec));
            innerCornerNeighbor = node->unk58;
            memcpy(&corners[1], &innerCornerNeighbor->unk24, sizeof(BVec));
            memcpy(&corners[2], &innerCornerNeighbor->unk30, sizeof(BVec));
            memcpy(&corners[3], &node->unk30, sizeof(BVec));
            quad.top = node->unk54;
            quad.bottom = node->unk56;
        } else {
            memcpy(&corners[0], &node->unkC, sizeof(BVec));
            outerCornerNeighbor = node->unk58;
            memcpy(&corners[1], &outerCornerNeighbor->unkC, sizeof(BVec));
            memcpy(&corners[2], &outerCornerNeighbor->unk18, sizeof(BVec));
            memcpy(&corners[3], &node->unk18, sizeof(BVec));
            quad.top = 0;
            quad.bottom = 0xFF;
        }
        if ((u32) parameters->projectToScreen == 1U) {
            njProjectScreen(0, &corners[0].x, &screen[0].x);
            njProjectScreen(0, &corners[1].x, &screen[1].x);
            njProjectScreen(0, &corners[2].x, &screen[2].x);
            njProjectScreen(0, &corners[3].x, &screen[3].x);
        }
        if (((u32) parameters->useTexture == 1U) && ((u32) work->textures != 0U)) {
            textureFrameCount = effCountTextureFrameEntries(work, 0x3DU);
            quad.frame = effGetTextureFrameId(effGetParameterWord(work, 0x3DU), node->unk4C, textureFrameCount);
            quad.texture = work->textures;
        } else {
            quad.texture = 0U;
        }
        alphaScale = one + work->alphaOffset;
        quad.first.channel.a = (u8)((f32) node->first.channel.a * alphaScale);
        alphaNeighbor = node->unk58;
        quad.second.channel.a = (u8)((f32) alphaNeighbor->first.channel.a * alphaScale);
        quad.scrollU = work->unk208;
        quad.scrollV = work->unk20A;
        firstU = node->unk50;
        quad.left = firstU;
        secondU = alphaNeighbor->unk50;
        quad.right = secondU;
        if (firstU > secondU) {
            quad.right = 0xFF;
        }
        quad.first.channel.r = node->first.channel.r;
        quad.first.channel.g = node->first.channel.g;
        quad.first.channel.b = node->first.channel.b;
        colorNeighbor = node->unk58;
        quad.second.channel.r = colorNeighbor->first.channel.r;
        quad.second.channel.g = colorNeighbor->first.channel.g;
        quad.second.channel.b = colorNeighbor->first.channel.b;
        quad.colored = 1;
        quad.fade = 0;
        quad.first.channel.a = (u8)((f32) ((u8) quad.first.channel.a * blendAlpha) / maxAlpha);
        quad.second.channel.a = (u8)((f32) ((u8) quad.second.channel.a * blendAlpha) / maxAlpha);
        drawStatePush(&draw);
        if ((u32) parameters->projectToScreen == 1U) {
            effDrawScreenQuadAtPoints(&quad, &screen[0].x, (u32) work->unk176, -1.99f);
        } else {
            effDrawQuadAtPoints(&quad, &corners[0].x, (u32) work->unk176, 0);
        }
        if (node->unk3C & 1) {
            quad.first.channel.a = (u8)((f32) (u8) quad.first.channel.a * edgeAlphaScale);
            quad.second.channel.a = (u8)((f32) (u8) quad.second.channel.a * edgeAlphaScale);
            edgeColorMode = parameters->edgeColorMode;
            if ((edgeColorMode == 1U) || (edgeColorMode == 2U)) {
                quad.first.channel.r = node->second.channel.r;
                quad.first.channel.g = node->second.channel.g;
                quad.first.channel.b = node->second.channel.b;
                edgeColorNeighbor = node->unk58;
                quad.second.channel.r = edgeColorNeighbor->second.channel.r;
                quad.second.channel.g = edgeColorNeighbor->second.channel.g;
                quad.second.channel.b = edgeColorNeighbor->second.channel.b;
            }
            quad.fade = 1;
            memcpy(&corners[0], &node->unkC, sizeof(BVec));
            firstEdgeNeighbor = node->unk58;
            memcpy(&corners[1], &firstEdgeNeighbor->unkC, sizeof(BVec));
            memcpy(&corners[2], &firstEdgeNeighbor->unk24, sizeof(BVec));
            memcpy(&corners[3], &node->unk24, sizeof(BVec));
            quad.top = 0;
            quad.bottom = node->unk54;
            if ((u32) parameters->projectToScreen == 1U) {
                njProjectScreen(0, &corners[0].x, &screen[0].x);
                njProjectScreen(0, &corners[1].x, &screen[1].x);
                njProjectScreen(0, &corners[2].x, &screen[2].x);
                njProjectScreen(0, &corners[3].x, &screen[3].x);
            }
            if ((u32) parameters->projectToScreen == 1U) {
                effDrawScreenQuadAtPoints(&quad, &screen[0].x, (u32) work->unk176, -1.99f);
            } else {
                effDrawQuadAtPoints(&quad, &corners[0].x, (u32) work->unk176, 0);
            }
            memcpy(&corners[0], &node->unk18, sizeof(BVec));
            secondEdgeNeighbor = node->unk58;
            memcpy(&corners[1], &secondEdgeNeighbor->unk18, sizeof(BVec));
            memcpy(&corners[2], &secondEdgeNeighbor->unk30, sizeof(BVec));
            memcpy(&corners[3], &node->unk30, sizeof(BVec));
            quad.top = 0xFF;
            quad.bottom = node->unk56;
            if ((u32) parameters->projectToScreen == 1U) {
                njProjectScreen(0, &corners[0].x, &screen[0].x);
                njProjectScreen(0, &corners[1].x, &screen[1].x);
                njProjectScreen(0, &corners[2].x, &screen[2].x);
                njProjectScreen(0, &corners[3].x, &screen[3].x);
            }
            if ((u32) parameters->projectToScreen == 1U) {
                effDrawScreenQuadAtPoints(&quad, &screen[0].x, (u32) work->unk176, -1.99f);
            } else {
                effDrawQuadAtPoints(&quad, &corners[0].x, (u32) work->unk176, 0);
            }
        }
        drawStatePop(0);
        node = node->unk58;
        goto loop_37;
    }
    fn_80296EEC(1, 3, 1);
    work->unk208 = (s16) (work->unk208 + (s16) parameters->scrollUStep);
    work->unk20A = (s16) (work->unk20A + (s16) parameters->scrollVStep);
    scrollUBeforeLowWrap = work->unk208;
    if (scrollUBeforeLowWrap < -0xFF) {
        work->unk208 = (s16) (scrollUBeforeLowWrap + 0x1FE);
    }
    scrollUBeforeHighWrap = work->unk208;
    if (scrollUBeforeHighWrap > 0xFF) {
        work->unk208 = (s16) (scrollUBeforeHighWrap - 0x1FE);
    }
    scrollVBeforeLowWrap = work->unk20A;
    if (scrollVBeforeLowWrap < -0xFF) {
        work->unk20A = (s16) (scrollVBeforeLowWrap + 0x1FE);
    }
    scrollVBeforeHighWrap = work->unk20A;
    if (scrollVBeforeHighWrap > 0xFF) {
        work->unk20A = (s16) (scrollVBeforeHighWrap - 0x1FE);
    }
}

/* NON_MATCHING: effUpdateFadedTrail - Vector copies still emit memcpy calls; division scheduling, registers and literal placement differ. */
void effUpdateFadedTrail(BWork *work) {
    BMatrix matrix;
    BVec secondEdgeOffset;
    BVec firstEdgeOffset;
    BVec rotatedSecondEdge;
    BVec rotatedFirstEdge;
    f32 nodeCountIncrement;
    f32 requestedEdgeFadeRatio;
    f32 edgeSpanZ;
    f32 edgeInsetZ;
    f32 colorFraction;
    f32 fadePositionStep;
    f32 edgeBlueDelta;
    f32 edgeGreenDelta;
    f32 edgeRedDelta;
    f32 blueDelta;
    f32 greenDelta;
    f32 edgeInsetX;
    f32 redDelta;
    f32 nodeCount;
    f32 fadePosition;
    f32 edgeFadeRatio;
    s16 edgeInsetV;
    s16 remainingFrames;
    s32 finalFrameIndex;
    s32 edgeStartBlue;
    s32 edgeStartGreen;
    s32 edgeStartRed;
    s32 lifetimeFrames;
    s32 startRed;
    s32 fadeOutFrames;
    s32 startGreen;
    s32 fadeInFrames;
    s32 startBlue;
    s32 textureFrameCount;
    s32 advancedFrameIndex;
    s32 initialFrameCount;
    s32 initialColor;
    s32 currentFrameIndex;
    s32 elapsedFrames;
    u32 edgeColorMode;
    u32 tailFadeStart;
    u32 textureRepeatNodes;
    u32 edgeFadePercent;
    u32 tailFadeLength;
    u32 nodeIndex;
    u32 texturePeriod;
    effFadedTrailParams * parameters;
    BTrailNode * newNode;
    BTrailNode * node;
    BTrailNode * countNode;
    BTrailNode * previousNode;

    remainingFrames = work->unk1FC;
    parameters = (effFadedTrailParams *)work->resource->parameters;
    lifetimeFrames = parameters->lifetimeFrames;
    fadeInFrames = parameters->fadeInFrames;
    fadeOutFrames = parameters->fadeOutFrames;
    elapsedFrames = (s32)((u32)lifetimeFrames - (u32)remainingFrames);
    if (remainingFrames < 0) {
        elapsedFrames = -1 - remainingFrames;
    }
    nodeCount = lbl_80348E70;
    node = work->effectWork;
    nodeCountIncrement = nodeCount;
    countNode = node;
loop_4:
    if (countNode != 0) {
        nodeCount += nodeCountIncrement;
        countNode = countNode->unk58;
        goto loop_4;
    }
    fadePositionStep = (f32) parameters->maxNodeCount / nodeCount;
    newNode = memCallocField(1, 0x5CU);
    newNode->unk3C = 0;
    textureFrameCount = effCountTextureFrameEntries(work, 0x3DU);
    if (elapsedFrames < fadeInFrames) {
        work->alphaOffset = (f32) (((lbl_80348E70 / (f32) fadeInFrames) * (f32) elapsedFrames) + lbl_80348EF4);
    } else if (elapsedFrames == fadeInFrames) {
        work->alphaOffset = (f32) lbl_80348E88;
    } else if (elapsedFrames > 0) {
        if ((elapsedFrames > (s32) ((s32)((u32)lifetimeFrames - (u32)fadeOutFrames))) && (lifetimeFrames > 0)) {
            work->alphaOffset = (f32) (((lbl_80348E70 / (f32) fadeOutFrames) * (f32) ((s32)((u32)lifetimeFrames - (u32)elapsedFrames))) + lbl_80348EF4);
        } else if (elapsedFrames == lifetimeFrames) {
            work->alphaOffset = (f32) lbl_80348EF4;
        }
    }
    memcpy(&newNode->unk0, &work->positionX, sizeof(BVec));
    memcpy(&newNode->unkC, &newNode->unk0, sizeof(BVec));
    memcpy(&newNode->unk18, &newNode->unk0, sizeof(BVec));
    firstEdgeOffset.x = parameters->firstEdgeOffsetX;
    firstEdgeOffset.y = parameters->firstEdgeOffsetY;
    firstEdgeOffset.z = parameters->firstEdgeOffsetZ;
    secondEdgeOffset.x = parameters->secondEdgeOffsetX;
    secondEdgeOffset.y = parameters->secondEdgeOffsetY;
    secondEdgeOffset.z = parameters->secondEdgeOffsetZ;
    njUnitMatrix(&matrix);
    njRotateXYZ(&matrix, work->rotationX, work->rotationY, work->rotationZ);
    njCalcPoint(&matrix, &firstEdgeOffset.x, &rotatedFirstEdge.x);
    njCalcPoint(&matrix, &secondEdgeOffset.x, &rotatedSecondEdge.x);
    newNode->unkC = (f32) (newNode->unkC + rotatedFirstEdge.x);
    newNode->unk10 = (f32) (newNode->unk10 + rotatedFirstEdge.y);
    newNode->unk14 = (f32) (newNode->unk14 + rotatedFirstEdge.z);
    newNode->unk18 = (f32) (newNode->unk18 + rotatedSecondEdge.x);
    newNode->unk1C = (f32) (newNode->unk1C + rotatedSecondEdge.y);
    newNode->unk20 = (f32) (newNode->unk20 + rotatedSecondEdge.z);
    edgeFadePercent = parameters->edgeFadePercent;
    if (edgeFadePercent != 0) {
        edgeFadeRatio = lbl_80348ED8;
        requestedEdgeFadeRatio = 0.005f * (f32) edgeFadePercent;
        if (requestedEdgeFadeRatio > edgeFadeRatio) {

        } else {
            edgeFadeRatio = requestedEdgeFadeRatio;
        }
        firstEdgeOffset.x = newNode->unk18 - newNode->unkC;
        edgeInsetV = (s16)(lbl_80348E9C * edgeFadeRatio);
        firstEdgeOffset.y = newNode->unk1C - newNode->unk10;
        edgeSpanZ = newNode->unk20 - newNode->unk14;
        firstEdgeOffset.z = edgeSpanZ;
        newNode->unk54 = edgeInsetV;
        newNode->unk56 = (s16) (0xFF - edgeInsetV);
        edgeInsetX = firstEdgeOffset.x * edgeFadeRatio;
        edgeInsetZ = edgeSpanZ * edgeFadeRatio;
        firstEdgeOffset.x = edgeInsetX;
        firstEdgeOffset.y *= edgeFadeRatio;
        firstEdgeOffset.z = edgeInsetZ;
        newNode->unk24 = (f32) (newNode->unkC + edgeInsetX);
        newNode->unk28 = (f32) (newNode->unk10 + firstEdgeOffset.y);
        newNode->unk2C = (f32) (newNode->unk14 + edgeInsetZ);
        newNode->unk30 = (f32) (newNode->unk18 - firstEdgeOffset.x);
        newNode->unk34 = (f32) (newNode->unk1C - firstEdgeOffset.y);
        newNode->unk38 = (f32) (newNode->unk20 - edgeInsetZ);
        newNode->unk3C = (s32) (newNode->unk3C | 1);
    } else {
        memcpy(&newNode->unk24, &newNode->unkC, sizeof(BVec));
        memcpy(&newNode->unk30, &newNode->unk18, sizeof(BVec));
    }
    if ((u32) parameters->headFadeLength != 0) {
        newNode->first.channel.a = 0;
    } else {
        newNode->first.channel.a = 0xFF;
    }
    newNode->first.channel.r = (u8) parameters->startRed;
    newNode->first.channel.g = (u8) parameters->startGreen;
    newNode->first.channel.b = (u8) parameters->startBlue;
    initialColor = (s32) newNode->first.word;
    if (!(initialColor & 0xFFFFFF)) {
        newNode->first.word = (u32) (initialColor | 0xFF0000 | 0xFFFF);
    }
    edgeColorMode = parameters->edgeColorMode;
    if ((edgeColorMode != 1U) && (edgeColorMode != 2U)) {
        newNode->second.word = newNode->first.word;
    } else {
        newNode->second.channel.r = (u8) parameters->edgeStartRed;
        newNode->second.channel.g = (u8) parameters->edgeStartGreen;
        newNode->second.channel.b = (u8) parameters->edgeStartBlue;
        if (!(newNode->second.word & 0xFFFFFF)) {
            newNode->second.word = newNode->first.word;
        }
    }
    startRed = parameters->startRed;
    startGreen = parameters->startGreen;
    startBlue = parameters->startBlue;
    edgeStartRed = parameters->edgeStartRed;
    edgeStartGreen = parameters->edgeStartGreen;
    edgeStartBlue = parameters->edgeStartBlue;
    redDelta = (f32) ((s32)((u32)parameters->endRed - (u32)startRed));
    greenDelta = (f32) ((s32)((u32)parameters->endGreen - (u32)startGreen));
    blueDelta = (f32) ((s32)((u32)parameters->endBlue - (u32)startBlue));
    edgeRedDelta = (f32) ((s32)((u32)parameters->edgeEndRed - (u32)edgeStartRed));
    edgeGreenDelta = (f32) ((s32)((u32)parameters->edgeEndGreen - (u32)edgeStartGreen));
    newNode->unk4C = 0;
    edgeBlueDelta = (f32) ((s32)((u32)parameters->edgeEndBlue - (u32)edgeStartBlue));
    initialFrameCount = effCountTextureFrameEntries(work, 0x3DU);
    newNode->unk48 = (s32) ((u32)effGetTextureFrameDuration(effGetParameterWord(work, 0x3DU), 0, initialFrameCount) - 1U);
    fadePosition = fadePositionStep + fadePositionStep;
    previousNode = newNode;
    nodeIndex = 2U;
    newNode->unk52 = 0;
    newNode->unk50 = 0;
    newNode->unk58 = node;
    work->effectWork = newNode;
loop_62:
    if (node != 0) {
        if (nodeIndex > (u32) parameters->maxNodeCount) {
            previousNode->unk58 = 0;
loop_36:
            if (node != 0) {
                previousNode = node;
                node = node->unk58;
                if (previousNode != 0) {
                    memFreeField(previousNode);
                    previousNode = 0;
                }
                goto loop_36;
            }
        } else {
            if ((f32) parameters->headFadeLength > fadePosition) {
                node->first.channel.a = (u8)((lbl_80348E9C / (f32) work->resource->parameters->unkB4) * fadePosition);
            } else {
                node->first.channel.a = -1;
            }
            tailFadeLength = parameters->tailFadeLength;
            tailFadeStart = parameters->maxNodeCount - tailFadeLength;
                if ((f32) tailFadeStart <= fadePosition) {
                node->first.channel.a = (u8)((lbl_80348E9C / (f32) tailFadeLength) * ((f32) tailFadeLength - (fadePosition - (f32)(s32)tailFadeStart)));
            }
            colorFraction = (f32) (s32)(nodeIndex - 1) / (f32) parameters->maxNodeCount;
            if ((u32) parameters->interpolateColor == 1U) {
                node->first.channel.r = (u8)((redDelta * colorFraction) + (f32) startRed);
                node->first.channel.g = (u8)((greenDelta * colorFraction) + (f32) startGreen);
                node->first.channel.b = (u8)((blueDelta * colorFraction) + (f32) startBlue);
            }
            if ((u32) parameters->edgeColorMode == 2U) {
                node->second.channel.r = (u8)((edgeRedDelta * colorFraction) + (f32) edgeStartRed);
                node->second.channel.g = (u8)((edgeGreenDelta * colorFraction) + (f32) edgeStartGreen);
                node->second.channel.b = (u8)((edgeBlueDelta * colorFraction) + (f32) edgeStartBlue);
            }
            textureRepeatNodes = parameters->textureRepeatNodes;
            texturePeriod = 1;
            if (textureRepeatNodes != 0) {
                texturePeriod = textureRepeatNodes;
            }
            node->unk50 = trailCoordinate(nodeIndex, texturePeriod);
            if (((s32) node->unk48 == 0) && (currentFrameIndex = node->unk4C, ((currentFrameIndex < textureFrameCount) != 0))) {
                node->unk4C = (s32) (currentFrameIndex + 1);
                if (((s32) node->unk4C == textureFrameCount) && ((u32) parameters->loopTextureFrames == 1U)) {
                    node->unk4C = 0;
                }
                advancedFrameIndex = node->unk4C;
                if (advancedFrameIndex < textureFrameCount) {
                    node->unk48 = (s32) ((u32)effGetTextureFrameDuration(effGetParameterWord(work, 0x3DU), advancedFrameIndex, textureFrameCount) - 1U);
                }
            } else if ((s32) node->unk4C != textureFrameCount) {
                node->unk48 = (s32) ((s32)((u32)node->unk48 - (u32)1));
            }
            finalFrameIndex = node->unk4C;
            if ((finalFrameIndex == textureFrameCount) && (finalFrameIndex > 0)) {
                node->unk4C = (s32) (textureFrameCount - 1);
            }
            fadePosition += fadePositionStep;
            previousNode = node;
            node = node->unk58;
            nodeIndex += 1;
        }
        goto loop_62;
    }
}

/* NON_MATCHING: eff_polyBoard2 - pass 1: typed task-state branches and cleanup change registers; Scene-forced FF, all states, signed/unsigned byte comparisons, reset/clear/negative lifetime path, list cleanup and texture release. */
void eff_polyBoard2(UnkTask *task) {
    s16 remainingFrames;
    s32 idleNodeMissing;
    s32 resetNodeMissing;
    s32 cleanupNodeMissing;
    s32 parentHidden;
    u8 taskState;
    void * loadedTextures;
    void * releasedTextures;
    BWork * work;
    BTrailNode * releasedIdleNode;
    BTrailNode * releasedResetNode;
    BParent * parent;
    BTrailNode * releasedCleanupNode;
    BParent * initialParent;
    BTrailNode * idleNode;
    BTrailNode * resetNode;
    BTrailNode * cleanupNode;

    work = task->unk24;
    if (task->unk18 & 0x20) {
        task->unk19[0] = 0xFF;
    }
    if ((s32) lbl_80311AD4[6] == 0xF) {
        task->unk19[0] = 0xFF;
    }
    taskState = task->unk19[0];
    switch ((s32) taskState) {
    case 0x0:
        task->unk1B = 0xFA;
        work->unk26C = 1;
        if ((u32) work->resource->parameters->unk0 < 0x3EU) {
            task->unk19[0] = 4;
            return;
        }
        scptTskInit(task);
        initialParent = work->parent;
        if (initialParent != 0) {
            initialParent->hidden = 0;
            initialParent->drawCallback = &effScriptDrawNoOp;
            initialParent->cleanupCallback = &effFinishEffectCycle;
        }
        work->textures = eff_getTexture(work);
        loadedTextures = work->textures;
        if (loadedTextures != 0) {
            texLoadTexList(loadedTextures);
        }
        effInitAttachmentFromParameters(work);
        work->flags = (s32) (work->flags | 0x1000);
        task->unk20 = -16.0f;
        if ((u32) work->resource->parameters->unk48 == 1U) {
            ((BWork *)task->unk24)->needsReset = 1;
            task->unk19[0] = 2;
        } else {
            ((BWork *)task->unk24)->completed = 1;
            task->unk19[0] = 1;
        }
    case 0x1:
        if ((s8) work->completed != 0) {
            idleNode = work->effectWork;
            if (idleNode != 0) {
loop_29:
                if (idleNode != 0) {
                    releasedIdleNode = idleNode;
                    idleNodeMissing = releasedIdleNode == 0;
                    idleNode = idleNode->unk58;
                    if (idleNodeMissing == 0) {
                        memFreeField(releasedIdleNode);
                    }
                    goto loop_29;
                }
                work->effectWork = 0;
            }
            work->completed = 0U;
        }
        if ((scptTskUpdateActor(work) != 0) && (scptTskConsumeActorTaskRequest(work) == 1)) {
            ((BWork *)task->unk24)->needsReset = 1;
            task->unk19[0] = 2;
        case 0x2:
            effUpdateAttachmentFromParameters(work, work->parent);
            scptTskUpdateActor(work);
            updateWorkWorldTransform(work);
            if ((s32) work->needsReset == 1) {
                work->needsReset = 0U;
                work->completed = 0U;
                work->unk1FC = (s16) work->resource->parameters->unkCC;
                if ((s16) work->unk1FC == 0) {
                    work->unk1FC = -1;
                }
                work->unk208 = 0;
                work->unk20A = 0;
                resetNode = work->effectWork;
                if (resetNode != 0) {
loop_42:
                    if (resetNode != 0) {
                        releasedResetNode = resetNode;
                        resetNodeMissing = releasedResetNode == 0;
                        resetNode = resetNode->unk58;
                        if (resetNodeMissing == 0) {
                            memFreeField(releasedResetNode);
                        }
                        goto loop_42;
                    }
                    work->effectWork = 0;
                    return;
                }
            } else {
                effUpdateFadedTrail(work);
                parent = work->parent;
                if (parent != 0) {
                    parentHidden = parent->hidden;
                } else {
                    parentHidden = 1;
                }
                if ((parentHidden == 0) && ((s32) work->drawSuppressed == 0)) {
                    effDrawFadedTrail(work);
                }
                remainingFrames = work->unk1FC;
                if (remainingFrames > 0) {
                    work->unk1FC = (s16) (remainingFrames - 1);
                    return;
                }
                if (remainingFrames == 0) {
                    ((BWork *)task->unk24)->completed = 1;
                    task->unk19[0] = 1;
                    return;
                }
                if ((s32) -(remainingFrames + 1) <= (s16) work->resource->parameters->unkCC) {
                    work->unk1FC = (s16) (remainingFrames - 1);
                    return;
                }
            }
        } else {
            return;
        }
        break;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        releasedTextures = work->textures;
        if ((releasedTextures != 0) && (((BTextureList *)releasedTextures)->desc->imageRef != 0)) {
            texListRelease(releasedTextures, 0);
        }
        cleanupNode = work->effectWork;
        if (cleanupNode != 0) {
loop_63:
            if (cleanupNode != 0) {
                releasedCleanupNode = cleanupNode;
                cleanupNodeMissing = releasedCleanupNode == 0;
                cleanupNode = cleanupNode->unk58;
                if (cleanupNodeMissing == 0) {
                    memFreeField(releasedCleanupNode);
                }
                goto loop_63;
            }
            work->effectWork = 0;
        }
        work->unk264 = 0;
        work->unk260 = 0;
        work->effectWork = 0;
        mapReleaseTaskRecordAndCollider(task);
        return;
    case 0x4:
        if ((u32) work->resource->parameters->unk0 >= 0x3EU) {
            task->unk19[0] = 0;
        }
        break;
    }
}

/* NON_MATCHING: effDrawBeam - Beam quad register allocation, instruction scheduling and literal placement differ. */
void effDrawBeam(BWork *work) {
    BDrawState draw;
    BQuad quad;
    BMatrix matrix;
    BVec viewTranslation;
    BVec viewPoint;
    BPoint points[2];
    BPoint edge[4];
    BPoint center[4];
    s32 savedDrawFlags;
    f64 integerConversionBias;
    u8 blendAlpha;
    BBeamNode * node;
    f32 outerHalfWidth;
    f32 outerOffsetY;
    f32 segmentScreenLength;
    f32 normalX;
    f32 screenDeltaYSquared;
    f32 outerOffsetX;
    f32 edgeWidth;
    f32 negativeOne;
    f32 zero;
    f32 screenWidth;
    f32 normalY;
    f32 half;
    f32 halfWidth;
    f32 centerOffsetX;
    f32 centerOffsetY;
    f32 widthScale;
    f32 depth;
    f32 previousOuterRightY;
    f32 previousOuterRightX;
    f32 previousOuterLeftY;
    f32 previousOuterLeftX;
    f32 previousCenterRightY;
    f32 previousCenterRightX;
    f32 previousCenterLeftY;
    f32 previousCenterLeftX;
    s32 edgeBlue;
    s32 edgeGreen;
    s32 edgeRed;
    s32 centerBlue;
    s32 centerGreen;
    s32 centerRed;
    s32 effectFlags;
    s32 culled;
    s32 textured;
    s32 useEdgeColor;
    s32 firstSegment;
    s32 restoreSceneDrawFlags;
    s32 overrideSceneDrawFlags;
    s8 alpha;
    effBeamParams * parameters;
    BParams * commonParameters;

    blendAlpha = 0;
    firstSegment = 1;
    node = work->effectWork;
    useEdgeColor = 0;
    parameters = (effBeamParams *)work->resource->parameters;
    textured = 0;
    savedDrawFlags = 0;
    edgeWidth = (f32) fabs(parameters->edgeWidth);
    drawStateInitDefault(&draw);
    setBlendModeFactors(&draw, parameters->blendMode, &blendAlpha);
    if ((u32) parameters->blendMode == 3U) {
        quad.premultiply = 1;
    } else {
        quad.premultiply = 0;
    }
    centerRed = parameters->centerRed;
    centerGreen = parameters->centerGreen;
    centerBlue = parameters->centerBlue;
    if ((centerRed != 0) || (centerGreen != 0) || (centerBlue != 0)) {
        quad.colored = 1;
    } else {
        quad.colored = 0;
    }
    if ((u32) parameters->useTexture != 0U) {
        textured = 1;
        quad.frame = (s16) parameters->textureFrame;
    }
    quad.scrollV = 0;
    quad.scrollU = 0;
    quad.left = 0;
    quad.right = 0xFF;
    quad.top = 0;
    quad.bottom = 0xFF;
    quad.fade = 0;
    edgeRed = parameters->edgeRed;
    edgeGreen = parameters->edgeGreen;
    edgeBlue = parameters->edgeBlue;
    if (((edgeRed != 0) || (edgeGreen != 0) || (edgeBlue != 0)) && (quad.colored != 0)) {
        useEdgeColor = 1;
    }
    draw.unk24 = work->unk2C;
    drawStatePush(&draw);
    overrideSceneDrawFlags = 0;
    quad.texture = 0;
    if (((s32) lbl_80311AC0.unk4 >= 0x1F4) && ((s32) lbl_80311AC0.unk4 < 0x258)) {
        overrideSceneDrawFlags = 1;
    }
    if (((u32) (-overrideSceneDrawFlags | overrideSceneDrawFlags) >> 0x1FU) != 0) {
        savedDrawFlags = (s32) work->unk176;
        if (((s32) lbl_80311AC0.unk0 != 0x219) && ((s32) lbl_80311AC0.unk0 != 0x1FA)) {
            commonParameters = work->resource->parameters;
            if ((s32) commonParameters->unk0 > 4) {
                effectFlags = commonParameters->unk14;
            } else {
                effectFlags = 0;
            }
            if (effectFlags & 4) {
                goto block_25;
            }
            work->unk176 = (u16) (work->unk176 | 0x1000);
        } else {
block_25:
            work->unk176 = (u16) (work->unk176 | 0x5000);
        }
    }
    negativeOne = lbl_80348EF4;
    zero = lbl_80348E88;
    screenWidth = lbl_80348E8C;
    half = lbl_80348ED8;
    integerConversionBias = lbl_80348EA0;
loop_70:
    if ((node != 0) && ((f32 *) node->unk10 != 0)) {
        culled = 0;
        njProjectScreen(0, node, &points[0].x);
        njProjectScreen(0, node->unk10, &points[1].x);
        fn_80291C44(&matrix);
        njCalcVector(&matrix, node, &viewPoint.x);
        njGetTranslation(&matrix, &viewTranslation.x);
        depth = negativeOne * (viewPoint.z + viewTranslation.z);
        if (depth < zero) {
            culled = 1;
        }
        if (!(depth < zero)) {
            depth *= lbl_80348EF4;
        }
        if (((u32) parameters->perspectiveWidth != 0U) && (depth < lbl_80348E88)) {
            widthScale = 0.1f * ((lbl_80348EF4 / depth) * lbl_803118AC.unk18);
        } else {
            widthScale = lbl_80348E70;
        }
        if ((!(effScreenPlace(points[0].x) < screenWidth) || !(effScreenPlace(points[0].x) > lbl_80348E88) || !(points[0].y < lbl_80348E90) || !(points[0].y > lbl_80348E88)) && (!(effScreenPlace(points[1].x) < lbl_80348E8C) || !(effScreenPlace(points[1].x) > lbl_80348E88) || !(points[1].y < lbl_80348E90) || !(points[1].y > lbl_80348E88))) {
            culled = 1;
        }
        screenDeltaYSquared = (f32) pow((f64) (points[1].y - points[0].y), 2.0);
        segmentScreenLength = fn_80291A5C((f32) pow((f64) (points[1].x - points[0].x), 2.0) + screenDeltaYSquared);
        halfWidth = node->unkC;
        normalX = widthScale * ((points[1].y - points[0].y) / segmentScreenLength);
        normalY = widthScale * ((points[1].x - points[0].x) / segmentScreenLength);
        outerHalfWidth = halfWidth + edgeWidth;
        centerOffsetX = halfWidth * normalX;
        centerOffsetY = halfWidth * normalY;
        outerOffsetX = normalX * outerHalfWidth;
        outerOffsetY = normalY * outerHalfWidth;
        if (firstSegment != 0) {
            center[0].x = points[0].x - centerOffsetX;
            center[0].y = points[0].y + centerOffsetY;
            center[1].x = points[0].x + centerOffsetX;
            center[1].y = points[0].y - centerOffsetY;
        } else {
            center[0].x = previousCenterLeftX;
            center[0].y = previousCenterLeftY;
            center[1].x = previousCenterRightX;
            center[1].y = previousCenterRightY;
        }
        previousCenterLeftX = points[1].x - centerOffsetX;
        previousCenterLeftY = points[1].y + centerOffsetY;
        quad.first.channel.a = 0xFF;
        previousCenterRightX = points[1].x + centerOffsetX;
        previousCenterRightY = points[1].y - centerOffsetY;
        center[3].x = previousCenterLeftX;
        center[3].y = previousCenterLeftY;
        center[2].x = previousCenterRightX;
        center[2].y = previousCenterRightY;
        if (quad.colored != 0) {
            quad.second.channel.r = (u8) centerRed;
            quad.first.channel.r = (u8) centerRed;
            quad.second.channel.g = (u8) centerGreen;
            quad.first.channel.g = (u8) centerGreen;
            quad.second.channel.b = (u8) centerBlue;
            quad.first.channel.b = (u8) centerBlue;
        }
        if (textured != 0) {
            quad.texture = work->textures;
        }
        alpha = (s8)(0.003921569f * (f32) (quad.first.channel.a * blendAlpha));
        quad.second.channel.a = alpha;
        quad.first.channel.a = alpha;
        if (culled == 0) {
            effDrawScreenQuadAtPoints(&quad, &center[0].x, (u32) work->unk176, depth);
        }
        quad.second.channel.a = 0;
        quad.texture = 0;
        quad.first.channel.a = (u8)(half * (f32) (u8) quad.first.channel.a);
        if (useEdgeColor != 0) {
            quad.second.channel.r = (u8) edgeRed;
            quad.first.channel.r = (u8) edgeRed;
            quad.second.channel.g = (u8) edgeGreen;
            quad.first.channel.g = (u8) edgeGreen;
            quad.second.channel.b = (u8) edgeBlue;
            quad.first.channel.b = (u8) edgeBlue;
        }
        if (zero != edgeWidth) {
            edge[0].x = center[0].x;
            edge[0].y = center[0].y;
            edge[3].x = center[3].x;
            edge[3].y = center[3].y;
            if (firstSegment != 0) {
                edge[1].x = points[0].x - outerOffsetX;
                edge[1].y = points[0].y + outerOffsetY;
            } else {
                edge[1].x = previousOuterLeftX;
                edge[1].y = previousOuterLeftY;
            }
            previousOuterLeftX = points[1].x - outerOffsetX;
            previousOuterLeftY = points[1].y + outerOffsetY;
            edge[2].x = previousOuterLeftX;
            edge[2].y = previousOuterLeftY;
            if (culled == 0) {
                effDrawScreenQuadAtPoints(&quad, &edge[0].x, (u32) work->unk176, depth);
            }
            edge[0].x = center[1].x;
            edge[0].y = center[1].y;
            edge[3].x = center[2].x;
            edge[3].y = center[2].y;
            if (firstSegment != 0) {
                edge[1].x = points[0].x + outerOffsetX;
                edge[1].y = points[0].y - outerOffsetY;
            } else {
                edge[1].x = previousOuterRightX;
                edge[1].y = previousOuterRightY;
            }
            previousOuterRightX = points[1].x + outerOffsetX;
            previousOuterRightY = points[1].y - outerOffsetY;
            edge[2].x = previousOuterRightX;
            edge[2].y = previousOuterRightY;
            if (culled == 0) {
                effDrawScreenQuadAtPoints(&quad, &edge[0].x, (u32) work->unk176, depth);
            }
        }
        if (firstSegment != 0) {
            firstSegment = 0;
        }
        node = node->unk10;
        goto loop_70;
    }
    restoreSceneDrawFlags = 0;
    if (((s32) lbl_80311AC0.unk4 >= 0x1F4) && ((s32) lbl_80311AC0.unk4 < 0x258)) {
        restoreSceneDrawFlags = 1;
    }
    if (((u32) (-restoreSceneDrawFlags | restoreSceneDrawFlags) >> 0x1FU) != 0) {
        work->unk176 = (u16) savedDrawFlags;
    }
    drawStatePop(0);
}

#pragma fp_contract off
/* NON_MATCHING: effUpdateBeamPath - Vector stack layout, random-angle instruction scheduling, registers and literal placement differ. */
void effUpdateBeamPath(BWork *work) {
    BMatrix matrix;
    BVec rotatedDisplacement;
    BAngles directionAngles;
    BVec endpoint;
    BVec localDisplacement;
    u32 scatterPercentWord;
    s32 integerConversionHighWord;
    f32 nodeX;
    f32 nodeY;
    f32 nodeZ;
    f32 bulgeZ;
    f32 originY;
    f32 pathStepFraction;
    f32 originZ;
    f32 endpointScatterRadius;
    f32 distanceYSquared;
    f32 segmentLength;
    f32 halfSegmentLength;
    f32 distanceXSquared;
    f32 stepZ;
    f32 stepY;
    f32 stepX;
    f32 bulgeDistanceXSquared;
    f32 scatterScale;
    f32 bulgeDistanceYSquared;
    f32 beamLength;
    f32 midpointZ;
    f32 midpointY;
    f32 midpointX;
    f32 angleStepDegrees;
    f32 bulgeScale;
    f32 scatterPercent;
    f32 widthRandomRange;
    f32 randomWidthSample;
    f32 bulgeX;
    f32 minHalfWidth;
    f32 bulgeDiameter;
    f32 bulgeRadiusSquared;
    f32 originX;
    f32 pathOffsetZ;
    f32 pathOffsetY;
    f32 pathOffsetX;
    s32 endpointScatterPitch;
    s32 nodeScatterPitch;
    s32 randomizeBulgeAngle;
    s32 targetMissing;
    s32 nodeIndex;
    s32 reachedNodeCount;
    u32 scatterPercentValue;
    u32 targetTaskIdOffset;
    BBeamNode * firstNode;
    effBeamParams * parameters;
    BBeamNode * node;
    BWork * targetWork;

    targetWork = 0;
    reachedNodeCount = 0;
    targetMissing = 0;
    parameters = (effBeamParams *)work->resource->parameters;
    if ((u32) parameters->useForwardEndpoint != 0U) {
        localDisplacement.y = lbl_80348E88;
        localDisplacement.x = lbl_80348E88;
        localDisplacement.z = parameters->forwardLength;
        rotateVectorXYZ(&localDisplacement.x, &localDisplacement.x, work->rotationX, work->rotationY, work->rotationZ);
        endpoint.x = localDisplacement.x + work->positionX;
        endpoint.y = localDisplacement.y + work->positionY;
        endpoint.z = localDisplacement.z + work->positionZ;
    } else {
        targetTaskIdOffset = parameters->targetTaskIdOffset;
        if (targetTaskIdOffset != 0U) {
            targetWork = taskGetWorkById((u16) (targetTaskIdOffset + work->unk1DC));
        }
        if (targetWork == 0) {
            targetMissing = 1;
        }
        if (targetWork != 0) {
            targetWork = scptTskGetControlledActor(targetWork);
        }
        localDisplacement.x = parameters->targetOffsetX;
        localDisplacement.y = parameters->targetOffsetY;
        localDisplacement.z = parameters->targetOffsetZ;
        if (targetMissing == 0) {
            effGetNodeTransformWithOffset(targetWork, parameters->targetNodeIndex, &endpoint.x, 0, &localDisplacement.x, 0, 1U);
        } else {
            endpoint.x = localDisplacement.x;
            endpoint.y = localDisplacement.y;
            endpoint.z = localDisplacement.z;
        }
    }
    endpointScatterRadius = parameters->endpointScatterRadius;
    if (lbl_80348E88 != endpointScatterRadius) {
        njUnitMatrix(&matrix);
        localDisplacement.z = endpointScatterRadius;
        localDisplacement.y = lbl_80348E88;
        localDisplacement.x = lbl_80348E88;
        endpointScatterPitch = (s32)(lbl_80348F28 * (360.0f * (lbl_80348F1C * (f32) rand())));
        njRotateXYZ(&matrix, endpointScatterPitch, (s32)(lbl_80348F28 * (360.0f * (lbl_80348F1C * (f32) rand()))), 0);
        njCalcPoint(&matrix, &localDisplacement.x, &rotatedDisplacement.x);
        endpoint.x += rotatedDisplacement.x;
        endpoint.y += rotatedDisplacement.y;
        endpoint.z += rotatedDisplacement.z;
    }
    minHalfWidth = parameters->minHalfWidth;
    firstNode = work->effectWork;
    randomWidthSample = (f32) rand();
    firstNode->unk0 = (f32) work->positionX;
    firstNode->unk4 = (f32) work->positionY;
    widthRandomRange = parameters->halfWidthRandomRange * (lbl_80348F1C * randomWidthSample);
    firstNode->unk8 = (f32) work->positionZ;
    firstNode->unkC = (f32) (__fmadds(widthRandomRange, lbl_80348F1C * (f32)rand(), minHalfWidth));
    if (firstNode->unkC < lbl_80348E88) {
        firstNode->unkC = (f32) lbl_80348ED8;
    }
    nodeIndex = 2;
    node = firstNode->unk10;
    distanceYSquared = (f32) pow((f64) (endpoint.y - work->positionY), 2.0);
    distanceXSquared = (f32) pow((f64) (endpoint.x - work->positionX), 2.0);
    beamLength = fn_80291A5C((f32) pow((f64) (endpoint.z - work->positionZ), 2.0) + (distanceXSquared + distanceYSquared));
    segmentLength = beamLength / (f32) work->unk22C;
    vecCalcDirectionAnglesMasked((BVec *)&work->positionX, &endpoint, &directionAngles, 0, 3U);
    directionAngles.z = (s32)(lbl_80348F28 * (360.0f * (lbl_80348F1C * (f32) rand())));
    scatterPercentValue = parameters->nodeScatterPercent;
    angleStepDegrees = 360.0f / (f32) work->unk22C;
    originX = work->positionX;
    originY = work->positionY;
    originZ = work->positionZ;
    pathStepFraction = work->unk258;
    stepX = pathStepFraction * (endpoint.x - originX);
    stepY = pathStepFraction * (endpoint.y - originY);
    bulgeDiameter = beamLength * (0.4f + (lbl_80348F1C * (f32) rand()));
    stepZ = pathStepFraction * (endpoint.z - originZ);
    scatterPercentWord = scatterPercentValue;
    integerConversionHighWord = 0x43300000;
    pathOffsetX = stepX;
    randomizeBulgeAngle = parameters->randomizeBulgeAngle;
    pathOffsetY = stepY;
    pathOffsetZ = stepZ;
    bulgeRadiusSquared = bulgeDiameter * (lbl_80348E74 * bulgeDiameter);
    midpointX = lbl_80348ED8 * (endpoint.x + originX);
    localDisplacement.y = lbl_80348E88;
    midpointY = lbl_80348ED8 * (endpoint.y + originY);
    midpointZ = lbl_80348ED8 * (endpoint.z + originZ);
    localDisplacement.x = lbl_80348E88;
    bulgeScale = lbl_80348EF8 * (f32) parameters->pathBulgePercent;
    scatterPercent = (f32) scatterPercentValue;
    halfSegmentLength = lbl_80348ED8 * segmentLength;
loop_28:
    if (reachedNodeCount == 0) {
block_16:
        if (nodeIndex > (s32) work->unk22C) {
            reachedNodeCount = 1;
        } else {
            nodeX = work->positionX + pathOffsetX;
            pathOffsetX += stepX;
            node->unk0 = nodeX;
            nodeY = work->positionY + pathOffsetY;
            pathOffsetY += stepY;
            node->unk4 = nodeY;
            nodeZ = work->positionZ + pathOffsetZ;
            pathOffsetZ += stepZ;
            node->unk8 = nodeZ;
            node->unkC = (f32) (__fmadds(widthRandomRange, lbl_80348F1C * (f32)rand(), minHalfWidth));
            if (node->unkC < lbl_80348E88) {
                node->unkC = (f32) lbl_80348ED8;
            }
            if ((void *) node->unk10 != 0) {
                if (lbl_80348E88 != bulgeScale) {
                    bulgeDistanceYSquared = (f32) pow((f64) (midpointY - node->unk4), 2.0);
                    bulgeDistanceXSquared = (f32) pow((f64) (midpointX - node->unk0), 2.0);
                    lbl_802E0EF0.x = fn_80291A5C(bulgeRadiusSquared - ((f32) pow((f64) (midpointZ - node->unk8), 2.0) + (bulgeDistanceXSquared + bulgeDistanceYSquared)));
                    if (randomizeBulgeAngle != 0) {
                        directionAngles.z = (s32)((u32)directionAngles.z + (u32)(s32)(lbl_80348F28 * __fmsubs(3.0f, angleStepDegrees * (lbl_80348F1C * (f32)rand()), angleStepDegrees)));
                    }
                    njUnitMatrix(&matrix);
                    njRotateZXY(&matrix, directionAngles.x, directionAngles.y, directionAngles.z);
                    njCalcPoint(&matrix, &lbl_802E0EF0, &rotatedDisplacement.x);
                    bulgeX = rotatedDisplacement.x * bulgeScale;
                    bulgeZ = rotatedDisplacement.z * bulgeScale;
                    rotatedDisplacement.x = bulgeX;
                    rotatedDisplacement.y *= bulgeScale;
                    rotatedDisplacement.z = bulgeZ;
                    node->unk0 = (f32) (node->unk0 + bulgeX);
                    node->unk4 = (f32) (node->unk4 + rotatedDisplacement.y);
                    node->unk8 = (f32) (node->unk8 + bulgeZ);
                }
                if (lbl_80348E88 != scatterPercent) {
                    scatterScale = lbl_80348EF8 * (scatterPercent * (lbl_80348F1C * (f32) rand()));
                    njUnitMatrix(&matrix);
                    localDisplacement.z = halfSegmentLength * scatterScale;
                    nodeScatterPitch = (s32)(lbl_80348F28 * (360.0f * (lbl_80348F1C * (f32) rand())));
                    njRotateXYZ(&matrix, nodeScatterPitch, (s32)(lbl_80348F28 * (360.0f * (lbl_80348F1C * (f32) rand()))), 0);
                    njCalcPoint(&matrix, &localDisplacement.x, &rotatedDisplacement.x);
                    node->unk0 = (f32) (node->unk0 + rotatedDisplacement.x);
                    node->unk4 = (f32) (node->unk4 + rotatedDisplacement.y);
                    node->unk8 = (f32) (node->unk8 + rotatedDisplacement.z);
                }
            }
            node = node->unk10;
            nodeIndex += 1;
        }
        goto loop_28;
    }
    if (node != 0) {
        goto block_16;
    }
}

#pragma fp_contract on
/* NON_MATCHING: effRebuildBeamNodes - pass 1: full-word count comparison and typed beam allocations change registers; Free/read-next, wrapped B0+1 full-word signed comparison before halfword narrowing; head/node link creation including zero/narrowed counts. */
void effRebuildBeamNodes(BWork *work) {
    s32 nodeCount;
    s32 nodeMissing;
    s32 nodeIndex;
    s32 finished;
    BBeamNode * releasedNode;
    BBeamNode * firstNode;
    BBeamNode * newNode;
    BBeamNode * node;
    BBeamNode * head;

    finished = 0;
    node = work->effectWork;
loop_3:
    if (node != 0) {
        releasedNode = node;
        nodeMissing = releasedNode == 0;
        node = node->unk10;
        if (nodeMissing == 0) {
            memFreeField(releasedNode);
        }
        goto loop_3;
    }
    work->effectWork = 0;
    work->unk22C = 0;
    firstNode = memCallocField(1, 0x18U);
    head = firstNode;
    firstNode->unk10 = 0;
    nodeIndex = 2;
    work->effectWork = head;
    nodeCount = (s32)(work->resource->parameters->unkB0 + 1U);
    if (nodeCount <= 1) {
        nodeCount = 2;
    }
    work->unk22C = nodeCount;
    work->unk258 = (f32) (lbl_80348E70 / (f32) ((u16) work->unk22C - 1));
loop_10:
    if (finished == 0) {
        if (nodeIndex > (s32) (u16) work->unk22C) {
            finished = 1;
        } else {
            newNode = memCallocField(1, 0x18U);
            newNode->unk10 = head;
            head = newNode;
            nodeIndex += 1;
            work->effectWork = newNode;
        }
        goto loop_10;
    }
}

/* NON_MATCHING: eff_Grum - Task-state branch layout, stack offsets, registers and literal placement differ. */
void eff_Grum(UnkTask *task) {
    BVec originDisplacement;
    BVec localDisplacement;
    BMatrix matrix;
    f32 originOffsetValue;
    f32 sortDepth;
    s16 remainingFrames;
    s32 nodeMissing;
    s32 cleanupNodeMissing;
    s32 scatterPitch;
    s32 depthParameter;
    s32 parentHidden;
    u16 hiddenFrames;
    BParams * initialParameters;
    BParams * resetParameters;
    BParams * intervalParameters;
    BParams * depthParameters;
    u8 taskState;
    void * loadedTextures;
    BTextureList *releasedTextures;
    BWork * work;
    BBeamNode * releasedIdleNode;
    BParent * parent;
    BBeamNode * releasedCleanupNode;
    BParent * initialParent;
    BBeamNode * idleNode;
    BBeamNode * cleanupNode;

    work = task->unk24;
    if (task->unk18 & 0x20) {
        task->unk19[0] = 0xFF;
    }
    if ((s32) lbl_80311AD4[6] == 0xF) {
        task->unk19[0] = 0xFF;
    }
    taskState = task->unk19[0];
    switch ((s32) taskState) {
    case 0x0:
        task->unk1B = 0xFA;
        work->unk26C = 1;
        if ((u32) work->resource->parameters->unk0 < 0x33U) {
            task->unk19[0] = 4;
            return;
        }
        work->needsReset = 0U;
        work->completed = 0U;
        work->unk22E = 0U;
        work->unk22C = 0;
        initialParameters = work->resource->parameters;
        work->unk230 = (s16)(((f32) initialParameters->unkA8 * (lbl_80348F1C * (f32) rand())) + (f32) initialParameters->unkA4);
        work->unk1FC = (s16) work->resource->parameters->unkB4;
        if ((s16) work->unk1FC == 0) {
            work->unk1FC = -1;
        }
        work->textures = eff_getTexture(work);
        loadedTextures = work->textures;
        if (loadedTextures != 0) {
            texLoadTexList(loadedTextures);
        }
        scptTskInit(task);
        initialParent = work->parent;
        if (initialParent != 0) {
            initialParent->hidden = 0;
            initialParent->drawCallback = &effScriptDrawNoOp;
            initialParent->cleanupCallback = &effFinishEffectCycle;
        }
        effInitAttachmentFromParameters(work);
        depthParameters = work->resource->parameters;
        if ((s32) depthParameters->unk0 > 3) {
            depthParameter = depthParameters->unk10;
        } else {
            depthParameter = 0;
        }
        if (depthParameter > 0) {
            sortDepth = (f32) -depthParameter;
        } else {
            sortDepth = effBeamDefaultSortDepth[0];
        }
        task->unk20 = sortDepth;
        if ((u32) work->resource->parameters->unk48 == 1U) {
            ((BWork *)task->unk24)->needsReset = 1;
            task->unk19[0] = 2;
        } else {
            ((BWork *)task->unk24)->completed = 1;
            task->unk19[0] = 1;
        }
    case 0x1:
        if ((s8) work->completed != 0) {
            idleNode = work->effectWork;
loop_36:
            if (idleNode != 0) {
                releasedIdleNode = idleNode;
                nodeMissing = releasedIdleNode == 0;
                idleNode = idleNode->unk10;
                if (nodeMissing == 0) {
                    memFreeField(releasedIdleNode);
                }
                goto loop_36;
            }
            work->effectWork = 0;
            work->unk22C = 0;
            work->completed = 0U;
        }
        if ((scptTskUpdateActor(work) != 0) && (scptTskConsumeActorTaskRequest(work) == 1)) {
            ((BWork *)task->unk24)->needsReset = 1;
            task->unk19[0] = 2;
        case 0x2:
            effUpdateAttachmentFromParameters(work, work->parent);
            if ((scptTskUpdateActor(work) != 0) && (scptTskConsumeActorTaskRequest(work) == 2)) {
                ((BWork *)task->unk24)->completed = 1;
                task->unk19[0] = 1;
                return;
            }
            updateWorkWorldTransform(work);
            if ((s8) work->needsReset != 0) {
                work->needsReset = 0U;
                work->completed = 0U;
                work->unk22E = 0U;
                work->unk22C = 0;
                resetParameters = work->resource->parameters;
                work->unk230 = (s16)(((f32) resetParameters->unkA8 * (lbl_80348F1C * (f32) rand())) + (f32) resetParameters->unkA4);
                work->unk1FC = (s16) work->resource->parameters->unkB4;
                if ((s16) work->unk1FC == 0) {
                    work->unk1FC = -1;
                }
                effRebuildBeamNodes(work);
                work->needsReset = 0U;
            }
            originOffsetValue = ((effBeamParams *)work->resource->parameters)->unk94;
            if (originOffsetValue == lbl_80348E88) {
                njUnitMatrix(&matrix);
                localDisplacement.z = originOffsetValue;
                localDisplacement.y = lbl_80348E88;
                localDisplacement.x = lbl_80348E88;
                scatterPitch = (s32)(lbl_80348F28 * (360.0f * (lbl_80348F1C * (f32) rand())));
                njRotateXYZ(&matrix, scatterPitch, (s32)(lbl_80348F28 * (360.0f * (lbl_80348F1C * (f32) rand()))), 0);
                njCalcPoint(&matrix, &localDisplacement.x, &originDisplacement.x);
                work->positionX = (f32) (work->positionX + originDisplacement.x);
                work->positionY = (f32) (work->positionY + originDisplacement.y);
                work->positionZ = (f32) (work->positionZ + originDisplacement.z);
            }
            hiddenFrames = work->unk22E;
            if (hiddenFrames == 0) {
                parent = work->parent;
                if (parent != 0) {
                    parentHidden = parent->hidden;
                } else {
                    parentHidden = 1;
                }
                if ((parentHidden == 0) && ((s32) work->drawSuppressed == 0)) {
                    effUpdateBeamPath(work);
                    effDrawBeam(work);
                }
            } else {
                work->unk22E = (u16) (hiddenFrames - 1);
            }
            if ((u32) work->resource->parameters->unkAC != 0U) {
                work->unk230 = (s16) ((u16) work->unk230 - 1);
                if ((u16) work->unk230 == 0) {
                    work->unk22E = (u16)((f32)work->resource->parameters->unkAC * (lbl_80348F1C * (f32)rand()));
                    if ((u16) work->unk22E == 0) {
                        work->unk22E = 1U;
                    }
                    intervalParameters = work->resource->parameters;
                    work->unk230 = (s16)(((f32) intervalParameters->unkA8 * (lbl_80348F1C * (f32) rand())) + (f32) intervalParameters->unkA4);
                }
            }
            remainingFrames = work->unk1FC;
            if (remainingFrames > 0) {
                work->unk1FC = (s16) (remainingFrames - 1);
                return;
            }
            if (remainingFrames == 0) {
                ((BWork *)task->unk24)->completed = 1;
                task->unk19[0] = 1;
                return;
            }
        } else {
            return;
        }
        break;
    case 0xFF:
    case 0x3:
        cleanupNode = work->effectWork;
loop_70:
        if (cleanupNode != 0) {
            releasedCleanupNode = cleanupNode;
            cleanupNodeMissing = releasedCleanupNode == 0;
            cleanupNode = cleanupNode->unk10;
            if (cleanupNodeMissing == 0) {
                memFreeField(releasedCleanupNode);
            }
            goto loop_70;
        }
        work->effectWork = 0;
        work->unk22C = 0;
        releasedTextures = work->textures;
        if ((releasedTextures != 0) && (((BTextureList *)releasedTextures)->desc->imageRef != 0)) {
            texListRelease(releasedTextures, 0);
        }
        scptTskReleaseActor(work);
        work->unk264 = 0;
        work->unk260 = 0;
        work->effectWork = 0;
        mapReleaseTaskRecordAndCollider(task);
        return;
    case 0x4:
        if ((u32) work->resource->parameters->unk0 >= 0x33U) {
            task->unk19[0] = 0;
        }
        break;
    }
}

/* NON_MATCHING: effDrawTrailStrip - Vector copies still emit memcpy calls; stack layout, registers and literal placement differ. */
void effDrawTrailStrip(BWork *work) {
    BDrawState draw;
    BQuad quad;
    BVec corners[4];
    BPoint screen[4];
    u8 blendAlpha;
    s16 firstU;
    s16 scrollUBeforeLowWrap;
    s16 scrollUBeforeHighWrap;
    s16 scrollVBeforeLowWrap;
    s16 scrollVBeforeHighWrap;
    s16 secondU;
    s32 green;
    s32 textureFrameCount;
    s32 red;
    s32 blue;
    s32 screenDrawFlags;
    s32 worldDrawFlags;
    effTrailStripParams * drawParameters;
    BTrailNode * cornerNeighbor;
    BTrailNode * alphaNeighbor;
    effTrailStripParams * scrollParameters;
    effTrailStripParams * colorParameters;
    BTrailNode * node;

    blendAlpha = 0;
    node = work->effectWork;
loop_25:
    if ((node != 0) && ((void *) node->unk58 != 0)) {
        memcpy(&corners[0], &node->unkC, sizeof(BVec));
        cornerNeighbor = node->unk58;
        memcpy(&corners[1], &cornerNeighbor->unkC, sizeof(BVec));
        memcpy(&corners[2], &cornerNeighbor->unk18, sizeof(BVec));
        memcpy(&corners[3], &node->unk18, sizeof(BVec));
        if ((u32) work->resource->parameters->unk58 == 1U) {
            njProjectScreen(0, &corners[0].x, &screen[0].x);
            njProjectScreen(0, &corners[1].x, &screen[1].x);
            njProjectScreen(0, &corners[2].x, &screen[2].x);
            njProjectScreen(0, &corners[3].x, &screen[3].x);
        }
        if (((u32) work->resource->parameters->unk4C == 1U) && ((u32) work->textures != 0U)) {
            textureFrameCount = effCountTextureFrameEntries(work, 0x26U);
            quad.frame = effGetTextureFrameId(effGetParameterWord(work, 0x26U), node->unk4C, textureFrameCount);
            quad.texture = work->textures;
        } else {
            quad.texture = 0U;
        }
        quad.first.channel.a = node->first.channel.a;
        alphaNeighbor = node->unk58;
        quad.second.channel.a = alphaNeighbor->first.channel.a;
        quad.scrollU = work->unk208;
        quad.scrollV = work->unk20A;
        quad.fade = 0;
        firstU = node->unk50;
        quad.left = firstU;
        secondU = alphaNeighbor->unk50;
        quad.right = secondU;
        quad.top = 0;
        quad.bottom = 0xFF;
        if (firstU > secondU) {
            quad.right = 0xFF;
        }
        colorParameters = (effTrailStripParams *)work->resource->parameters;
        red = colorParameters->red;
        quad.first.channel.r = (u8) red;
        quad.second.channel.r = (u8) red;
        green = colorParameters->green;
        quad.first.channel.g = (u8) green;
        quad.second.channel.g = (u8) green;
        blue = colorParameters->blue;
        quad.first.channel.b = (u8) blue;
        quad.second.channel.b = (u8) blue;
        if (((u8) red != 0) || ((u8) green != 0) || ((u8) blue != 0)) {
            quad.colored = 1;
        } else {
            quad.colored = 0;
        }
        drawStateInitDefault(&draw);
        setBlendModeFactors(&draw, work->resource->parameters->unk50, &blendAlpha);
        quad.first.channel.a = (u8)(0.003921569f * (f32) (quad.first.channel.a * blendAlpha));
        quad.second.channel.a = (u8)(0.003921569f * (f32) (quad.second.channel.a * blendAlpha));
        if ((u32) work->resource->parameters->unk50 == 3U) {
            quad.premultiply = 1;
        } else {
            quad.premultiply = 0;
        }
        draw.unk24 = work->unk2C;
        drawStatePush(&draw);
        fn_80296E4C(0U);
        fn_80296ED4(0x2000);
        drawParameters = (effTrailStripParams *)work->resource->parameters;
        if ((u32) drawParameters->projectToScreen == 1U) {
            screenDrawFlags = drawParameters->drawFlags;
            if (screenDrawFlags & 0x80000) {
                work->unk176 = (u16) screenDrawFlags;
                effDrawScreenQuadAtPoints(&quad, &screen[0].x, (u32) work->unk176, -1.99f);
            } else {
                effDrawScreenQuadAtPoints(&quad, &screen[0].x, (u32) work->unk176, -1.99f);
            }
        } else {
            worldDrawFlags = drawParameters->drawFlags;
            if (worldDrawFlags & 0x80000) {
                work->unk176 = (u16) worldDrawFlags;
                effDrawQuadAtPoints(&quad, &corners[0].x, (u32) work->unk176, 1);
            } else {
                effDrawQuadAtPoints(&quad, &corners[0].x, (u32) work->unk176, 0);
            }
        }
        drawStatePop(0);
        node = node->unk58;
        goto loop_25;
    }
    scrollParameters = (effTrailStripParams *)work->resource->parameters;
    work->unk208 = (s16) (work->unk208 + (s16) scrollParameters->scrollUStep);
    work->unk20A = (s16) (work->unk20A + (s16) scrollParameters->scrollVStep);
    scrollUBeforeLowWrap = work->unk208;
    if (scrollUBeforeLowWrap < -0xFF) {
        work->unk208 = (s16) (scrollUBeforeLowWrap + 0x1FE);
    }
    scrollUBeforeHighWrap = work->unk208;
    if (scrollUBeforeHighWrap > 0xFF) {
        work->unk208 = (s16) (scrollUBeforeHighWrap - 0x1FE);
    }
    scrollVBeforeLowWrap = work->unk20A;
    if (scrollVBeforeLowWrap < -0xFF) {
        work->unk20A = (s16) (scrollVBeforeLowWrap + 0x1FE);
    }
    scrollVBeforeHighWrap = work->unk20A;
    if (scrollVBeforeHighWrap > 0xFF) {
        work->unk20A = (s16) (scrollVBeforeHighWrap - 0x1FE);
    }
}

/* NON_MATCHING: effUpdateTrailStrip - Vector copies still emit memcpy calls; signed division scheduling, stack layout and registers differ. */
void effUpdateTrailStrip(BWork *work) {
    BMatrix matrix;
    BVec secondEdgeOffset;
    BVec firstEdgeOffset;
    BVec rotatedSecondEdge;
    BVec rotatedFirstEdge;
    s32 finalFrameIndex;
    s32 initialFrameCount;
    s32 textureFrameCount;
    s32 currentFrameIndex;
    u32 tailFadeStart;
    u32 textureRepeatNodes;
    u32 initialHeadFadeNodes;
    u32 headFadeNodes;
    u32 tailFadeNodes;
    u32 nodeIndex;
    u32 texturePeriod;
    BTrailNode * newNode;
    BParams * fadeParameters;
    effTrailStripParams * parameters;
    BParams * lengthParameters;
    BTrailNode * node;
    BTrailNode * previousNode;

    node = work->effectWork;
    newNode = memCallocField(1, 0x5CU);
    memcpy(&newNode->unk0, &work->positionX, sizeof(BVec));
    memcpy(&newNode->unkC, &newNode->unk0, sizeof(BVec));
    memcpy(&newNode->unk18, &newNode->unk0, sizeof(BVec));
    parameters = (effTrailStripParams *)work->resource->parameters;
    firstEdgeOffset.x = parameters->firstEdgeOffsetX;
    firstEdgeOffset.y = parameters->firstEdgeOffsetY;
    firstEdgeOffset.z = parameters->firstEdgeOffsetZ;
    secondEdgeOffset.x = parameters->secondEdgeOffsetX;
    secondEdgeOffset.y = parameters->secondEdgeOffsetY;
    secondEdgeOffset.z = parameters->secondEdgeOffsetZ;
    njUnitMatrix(&matrix);
    njRotateXYZ(&matrix, work->rotationX, work->rotationY, work->rotationZ);
    njCalcPoint(&matrix, &firstEdgeOffset.x, &rotatedFirstEdge.x);
    njCalcPoint(&matrix, &secondEdgeOffset.x, &rotatedSecondEdge.x);
    newNode->unkC = (f32) (newNode->unkC + rotatedFirstEdge.x);
    newNode->unk10 = (f32) (newNode->unk10 + rotatedFirstEdge.y);
    newNode->unk14 = (f32) (newNode->unk14 + rotatedFirstEdge.z);
    newNode->unk18 = (f32) (newNode->unk18 + rotatedSecondEdge.x);
    newNode->unk1C = (f32) (newNode->unk1C + rotatedSecondEdge.y);
    newNode->unk20 = (f32) (newNode->unk20 + rotatedSecondEdge.z);
    initialHeadFadeNodes = work->resource->parameters->unk80;
    if (initialHeadFadeNodes > 1U) {
        newNode->first.channel.a = (u8)((lbl_80348E9C / (f32) initialHeadFadeNodes) * lbl_80348E70);
    } else {
        newNode->first.channel.a = -1;
    }
    newNode->unk4C = 0;
    initialFrameCount = effCountTextureFrameEntries(work, 0x26U);
    newNode->unk48 = (s32) ((u32)effGetTextureFrameDuration(effGetParameterWord(work, 0x26U), 0, initialFrameCount) - 1U);
    previousNode = newNode;
    nodeIndex = 2U;
    newNode->unk52 = 0;
    newNode->unk50 = 0;
    newNode->unk58 = node;
    work->effectWork = newNode;
loop_30:
    if (node != 0) {
        lengthParameters = work->resource->parameters;
        if (nodeIndex > (u32) lengthParameters->unk84) {
            previousNode->unk58 = 0;
loop_8:
            if (node != 0) {
                previousNode = node;
                node = node->unk58;
                if (previousNode != 0) {
                    memFreeField(previousNode);
                    previousNode = 0;
                }
                goto loop_8;
            }
        } else {
            headFadeNodes = lengthParameters->unk80;
            if (headFadeNodes > nodeIndex) {
                node->first.channel.a = (u8)((lbl_80348E9C / (f32) headFadeNodes) * (f32) nodeIndex);
            } else {
                node->first.channel.a = -1;
            }
            fadeParameters = work->resource->parameters;
            tailFadeNodes = fadeParameters->unk88;
            tailFadeStart = fadeParameters->unk84 - tailFadeNodes;
            if (tailFadeStart <= nodeIndex) {
                node->first.channel.a = (u8)((lbl_80348E9C / (f32) tailFadeNodes) * (f32) (tailFadeNodes - (nodeIndex - tailFadeStart)));
            }
            texturePeriod = 1;
            textureRepeatNodes = work->resource->parameters->unk8C;
            if (textureRepeatNodes != 0) {
                texturePeriod = textureRepeatNodes;
            }
            node->unk50 = trailCoordinate(nodeIndex, texturePeriod);
            if (((s32) node->unk48 == 0) && (currentFrameIndex = node->unk4C, ((currentFrameIndex < effCountTextureFrameEntries(work, 0x26U)) != 0))) {
                node->unk4C = (s32) (currentFrameIndex + 1);
                if (((s32) node->unk4C == effCountTextureFrameEntries(work, 0x26U)) && ((u32) work->resource->parameters->unk54 == 1U)) {
                    node->unk4C = 0;
                }
                if ((s32) node->unk4C < effCountTextureFrameEntries(work, 0x26U)) {
                    textureFrameCount = effCountTextureFrameEntries(work, 0x26U);
                    node->unk48 = (s32) ((u32)effGetTextureFrameDuration(effGetParameterWord(work, 0x26U), node->unk4C, textureFrameCount) - 1U);
                }
            } else if ((s32) node->unk4C != effCountTextureFrameEntries(work, 0x26U)) {
                node->unk48 = (s32) ((s32)((u32)node->unk48 - (u32)1));
            }
            finalFrameIndex = node->unk4C;
            if ((finalFrameIndex == effCountTextureFrameEntries(work, 0x26U)) && (finalFrameIndex > 0)) {
                node->unk4C = (s32) (effCountTextureFrameEntries(work, 0x26U) - 1);
            }
            previousNode = node;
            node = node->unk58;
            nodeIndex += 1;
        }
        goto loop_30;
    }
}

/* NON_MATCHING: eff_polyBoard - pass 1: typed trail-task dispatch changes branch allocation; All states and scene forced cleanup, duplicate texture lookup retained, reset/clear path, depth sort key and parent visibility checks. */
void eff_polyBoard(UnkTask *task) {
    BVec point;
    s16 remainingFrames;
    s32 idleNodeMissing;
    s32 resetNodeMissing;
    s32 cleanupNodeMissing;
    s32 parentHidden;
    u8 taskState;
    void * loadedTextures;
    void * releasedTextures;
    BWork * work;
    BTrailNode * releasedIdleNode;
    BTrailNode * releasedResetNode;
    BParent * parent;
    BTrailNode * releasedCleanupNode;
    BParent * initialParent;
    BTrailNode * idleNode;
    BTrailNode * resetNode;
    BTrailNode * cleanupNode;

    work = task->unk24;
    if (task->unk18 & 0x20) {
        task->unk19[0] = 0xFF;
    }
    if ((s32) lbl_80311AD4[6] == 0xF) {
        task->unk19[0] = 0xFF;
    }
    taskState = task->unk19[0];
    switch ((s32) taskState) {
    case 0x0:
        task->unk1B = 0xFA;
        work->unk26C = 1;
        if ((u32) work->resource->parameters->unk0 < 0x27U) {
            task->unk19[0] = 4;
            return;
        }
        scptTskInit(task);
        initialParent = work->parent;
        if (initialParent != 0) {
            initialParent->hidden = 0;
            initialParent->drawCallback = &effScriptDrawNoOp;
            initialParent->cleanupCallback = &effFinishEffectCycle;
        }
        work->textures = eff_getTexture(work);
        loadedTextures = work->textures;
        if (loadedTextures != 0) {
            texLoadTexList(loadedTextures);
        }
        effInitAttachmentFromParameters(work);
        work->textures = eff_getTexture(work);
        work->flags = (s32) (work->flags | 0x1000);
        if ((u32) work->resource->parameters->unk48 == 1U) {
            ((BWork *)task->unk24)->needsReset = 1;
            task->unk19[0] = 2;
        } else {
            ((BWork *)task->unk24)->completed = 1;
            task->unk19[0] = 1;
        }
    case 0x1:
        if ((s32) work->completed == 1) {
            idleNode = work->effectWork;
            if (idleNode != 0) {
loop_29:
                if (idleNode != 0) {
                    releasedIdleNode = idleNode;
                    idleNodeMissing = releasedIdleNode == 0;
                    idleNode = idleNode->unk58;
                    if (idleNodeMissing == 0) {
                        memFreeField(releasedIdleNode);
                    }
                    goto loop_29;
                }
                work->effectWork = 0;
            }
            work->completed = 0U;
        }
        if ((scptTskUpdateActor(work) != 0) && (scptTskConsumeActorTaskRequest(work) == 1)) {
            ((BWork *)task->unk24)->needsReset = 1;
            task->unk19[0] = 2;
        case 0x2:
            effUpdateAttachmentFromParameters(work, work->parent);
            scptTskUpdateActor(work);
            updateWorkWorldTransform(work);
            if ((s32) work->needsReset == 1) {
                work->needsReset = 0U;
                work->completed = 0U;
                work->unk1FC = (s16) work->resource->parameters->unk90;
                if ((s16) work->unk1FC == 0) {
                    work->unk1FC = -1;
                }
                work->unk208 = 0;
                work->unk20A = 0;
                resetNode = work->effectWork;
                if (resetNode != 0) {
loop_42:
                    if (resetNode != 0) {
                        releasedResetNode = resetNode;
                        resetNodeMissing = releasedResetNode == 0;
                        resetNode = resetNode->unk58;
                        if (resetNodeMissing == 0) {
                            memFreeField(releasedResetNode);
                        }
                        goto loop_42;
                    }
                    work->effectWork = 0;
                    return;
                }
            } else {
                effUpdateTrailStrip(work);
                njCalcPoint(0, work + 0x24C, &point.x);
                task->unk20 = -200.0f + point.z;
                parent = work->parent;
                if (parent != 0) {
                    parentHidden = parent->hidden;
                } else {
                    parentHidden = 1;
                }
                if ((parentHidden == 0) && ((s32) work->drawSuppressed == 0)) {
                    effDrawTrailStrip(work);
                }
                remainingFrames = work->unk1FC;
                if (remainingFrames > 0) {
                    work->unk1FC = (s16) (remainingFrames - 1);
                    return;
                }
                if (remainingFrames == 0) {
                    ((BWork *)task->unk24)->completed = 1;
                    task->unk19[0] = 1;
                    return;
                }
            }
        } else {
            return;
        }
        break;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        cleanupNode = work->effectWork;
        if (cleanupNode != 0) {
loop_58:
            if (cleanupNode != 0) {
                releasedCleanupNode = cleanupNode;
                cleanupNodeMissing = releasedCleanupNode == 0;
                cleanupNode = cleanupNode->unk58;
                if (cleanupNodeMissing == 0) {
                    memFreeField(releasedCleanupNode);
                }
                goto loop_58;
            }
            work->effectWork = 0;
        }
        releasedTextures = work->textures;
        if ((releasedTextures != 0) && (((BTextureList *)releasedTextures)->desc->imageRef != 0)) {
            texListRelease(releasedTextures, 0);
        }
        work->unk264 = 0;
        work->unk260 = 0;
        work->effectWork = 0;
        mapReleaseTaskRecordAndCollider(task);
        return;
    case 0x4:
        if ((u32) work->resource->parameters->unk0 >= 0x27U) {
            task->unk19[0] = 0;
        }
        break;
    }
}
