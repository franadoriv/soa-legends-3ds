#include "game/effect/eff_shield_ring_mesh.h"

extern BMatrix lbl_802B1128;
extern f32 lbl_80348F34;
void njRotateX(void *, s32);
void njTranslate(void *, f32, f32, f32);

/* ORIGINAL_BUG: effShieldInitRingMesh - a ring count of one or less skips assigning the firstOuterNode and lastNode pointers (r25/r27), then reads them at 800B4E2C-800B4E4C. */
/* NON_MATCHING: effShieldInitRingMesh - two forms reviewed; typed ring construction differs in register/stack allocation, matrix-copy scheduling and conversion-constant relocations. */
void effShieldInitRingMesh(BWork *work, effShieldEffect *effect)
{
    BColor colors[2];
    BAngles angles;
    BVec point;
    effShieldMeshParameters *parameters;
    effShieldMeshEffect *meshEffect;
    effShieldNode *node, *previousNode, *innerNode, *ringTail, *firstOuterNode, *lastNode, *innerRingAnchor;
    s32 ringCount, requestedRingCount, polarAngleStep, vertexTiltAngle, ringAngle;
    s32 ringIndex, ringSize, nodeIndex, innerIndex, outerNodeIndex, nodesPerInnerNode, repeatIndex, ringAnchorFound;
    u32 nodeCount;
    u8 firstPulseAlpha, secondPulseAlpha;
    f32 fraction, panelHeight, scaleStep;

    meshEffect = (effShieldMeshEffect *)effect;
    parameters = (effShieldMeshParameters *)work->resource->parameters;
    effect->flags = 0;
    if (work->unk268 != 0) {
        work->unk268->blendColor.word = -1;
        work->unk268->flags |= 0x200;
    }
    meshEffect->geometry.radius = parameters->radius;
    effect->polarDivisions = parameters->halfPolarDivisions;
    requestedRingCount = parameters->requestedRingCount;
    if (requestedRingCount > effect->polarDivisions) {
        requestedRingCount = effect->polarDivisions;
    }
    effect->polarDivisions *= 2;
    firstPulseAlpha = parameters->firstPulseAlpha;
    secondPulseAlpha = parameters->secondPulseAlpha;
    colors[0].channel.r = parameters->firstRed;
    colors[0].channel.g = parameters->firstGreen;
    colors[0].channel.b = parameters->firstBlue;
    colors[1].channel.r = parameters->secondRed;
    colors[1].channel.g = parameters->secondGreen;
    colors[1].channel.b = parameters->secondBlue;
    effect->pulseHalfPeriod = parameters->pulseHalfPeriod;
    colors[1].channel.a = parameters->firstPulseAlpha;
    colors[0].channel.a = parameters->firstPulseAlpha;
    effect->alpha = firstPulseAlpha;
    drawStateInitDefault(&effect->draw);
    if (parameters->useAlternateDrawMode != 0) {
        effect->draw.unk20 = 0xA;
    } else {
        effect->draw.unk20 = 6;
    }
    effect->holdFrames = parameters->holdFrames;
    if (parameters->assembleEnabled != 0) {
        effect->flags |= 1;
    }
    effect->disperseMode = parameters->disperseMode;
    effect->verticalSpeedRange = parameters->verticalSpeedMax;
    effect->verticalSpeedMin = parameters->verticalSpeedMin;
    effect->verticalAcceleration = parameters->verticalAcceleration;
    effect->accelerationFrames = parameters->accelerationFrames;
    effect->rotationSpeedXRange = parameters->rotationSpeedXRange;
    effect->rotationSpeedYRange = parameters->rotationSpeedYRange;
    effect->rotationSpeedZRange = parameters->rotationSpeedZRange;
    effect->disperseInterval = parameters->disperseInterval;
    effect->disperseNodesPerStep = parameters->disperseNodesPerStep;
    effect->disperseDelayFrames = parameters->disperseDelayFrames;
    if (parameters->disperseScaleFrames == 0) {
        scaleStep = lbl_80348E70;
    } else {
        scaleStep = lbl_80348E70 / (f32)parameters->disperseScaleFrames;
    }
    effect->disperseScaleStep = scaleStep;
    effect->assembleRotationSpace = parameters->assembleRotationSpace;
    if (parameters->assembleScaleFrames == 0) {
        scaleStep = lbl_80348E70;
    } else {
        scaleStep = lbl_80348E70 / (f32)parameters->assembleScaleFrames;
    }
    effect->assembleScaleStep = scaleStep;
    effect->assembleInterval = parameters->assembleInterval;
    effect->assembleNodesPerStep = parameters->assembleNodesPerStep;
    effect->assembleBlendFrames = parameters->assembleBlendFrames;
    effect->assembleFinishFrames = parameters->assembleFinishFrames;
    if (parameters->keepBlendAlpha != 0) {
        effect->flags |= 0x40;
    }
    effect->assembleStartScale = parameters->assembleStartScale;
    effect->assembleRotation = (s32)(lbl_80348F28 * (f32)parameters->assembleRotationDegrees);
    effect->assembleOffsetRange = parameters->assembleOffsetRange;
    if (effect->assembleBlendFrames != 0) effect->flags |= 0x10;
    if (effect->assembleFinishFrames != 0) effect->flags |= 0x20;
    if (effect->assembleRotation != 0) effect->flags |= 4;
    if (effect->assembleStartScale != lbl_80348E88) effect->flags |= 8;
    if (effect->assembleOffsetRange != lbl_80348E88) effect->flags |= 2;
    if (effect->rotationSpeedXRange != 0 || effect->rotationSpeedYRange != 0 || effect->rotationSpeedZRange != 0) {
        effect->flags |= 0x100;
    }
    if (effect->verticalSpeedRange != lbl_80348E88 || effect->verticalSpeedMin != lbl_80348E88 ||
        effect->verticalAcceleration != lbl_80348E88) {
        effect->flags |= 0x80;
    }
    effect->frame = 0;
    effect->verticalSpeedRange -= effect->verticalSpeedMin;
    effect->pulseAngleStep = lbl_80348EE0 / (f32)effect->pulseHalfPeriod;
    work->unk200 = firstPulseAlpha;
    work->unk202 = secondPulseAlpha;
    fraction = lbl_80348E70 / (f32)effect->polarDivisions;
    polarAngleStep = (s32)(lbl_80348EC8 * (f64)(lbl_80348F2C * fraction));
    /* [V] 800B4980 loads a float; the shared header currently declares F30 double. */
    vertexTiltAngle = (s32)(lbl_80348EC8 * (f64)(*(f32 *)&lbl_80348F30 * fraction));
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njUnitMatrix(0);
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    point.z = lbl_80348E88;
    point.x = lbl_80348E88;
    point.y = meshEffect->geometry.radius;
    angles.y = 0;
    angles.x = 0;
    angles.z = vertexTiltAngle;
    meshEffect->geometry.height = meshEffect->geometry.radius * njCos(vertexTiltAngle);
    njRotateEx(&angles, 1);
    njCalcPoint(0, &point, &effect->vertices[0]);
    njPopMatrixEx();
    angles.y = 0x2AAA;
    ringIndex = 1;
    angles.z = 0;
    if (requestedRingCount > effect->polarDivisions) {
        fraction = lbl_80348F34 * (f32)effect->polarDivisions + lbl_80348E70;
    } else {
        fraction = (f32)requestedRingCount;
    }
    ringCount = (s32)fraction;
    effect->ringCount = ringCount;
    njRotateEx(&angles, 1);
    njCalcPoint(0, &effect->vertices[0], &effect->vertices[1]);
    njCalcPoint(0, &effect->vertices[1], &effect->vertices[3]);
    njCalcPoint(0, &effect->vertices[3], &effect->vertices[5]);
    njCalcPoint(0, &effect->vertices[5], &effect->vertices[4]);
    njCalcPoint(0, &effect->vertices[4], &effect->vertices[2]);
    effect->vertices[2].color.word = effect->vertices[3].color.word =
        effect->vertices[5].color.word = colors[1].word;
    effect->vertices[0].color.word = effect->vertices[1].color.word =
        effect->vertices[4].color.word = colors[0].word;
    panelHeight = effect->vertices[0].y;
    effect->vertices[0].y = effect->vertices[1].y = effect->vertices[2].y =
        effect->vertices[3].y = effect->vertices[4].y = effect->vertices[5].y = lbl_80348E88;
    njPopMatrixEx();
    node = memCallocField(1, 0x80);
    innerNode = node;
    ringTail = innerNode;
    ringAngle = polarAngleStep;
    nodeCount = 1;
    ringSize = 6;
    node->matrix = lbl_802B1128;
    node->scaleProgress = lbl_80348E88;
    effect->nodes = ringTail;
    for (; ringIndex < ringCount; ringIndex++) {
        nodeCount += (u32)ringSize;
        innerIndex = 0;
        outerNodeIndex = 0;
        for (nodeIndex = 0; nodeIndex < ringSize; nodeIndex++) {
            previousNode = node;
            node = memCallocField(1, 0x80);
            if (nodeIndex == 0) {
                innerNode->outerRing = node;
                firstOuterNode = node;
                node->innerRing = innerNode;
            } else {
                previousNode->next = node;
            }
            node->scaleProgress = innerNode->scaleProgress;
        }
        ringTail->next = firstOuterNode;
        lastNode = node;
        ringTail = node;
        node = firstOuterNode;
        angles.x = 0;
        angles.y = 0x2AAA;
        ringAnchorFound = 0;
        njSetMatrix(0, &innerNode->matrix);
        while (innerNode->outerRing == 0 || ringAnchorFound == 0) {
            if (innerNode->outerRing != 0) {
                innerRingAnchor = innerNode;
                ringAnchorFound = 1;
            }
            nodesPerInnerNode = 1;
            if (ringIndex != 1) {
                if (innerIndex % (ringIndex - 1) == 0) nodesPerInnerNode = 2;
            } else {
                nodesPerInnerNode = 6;
            }
            for (repeatIndex = 0; repeatIndex < nodesPerInnerNode; repeatIndex++) {
                if (outerNodeIndex % ringIndex > 1 && ringIndex % 2 == 0) {
                    njPushMatrixEx();
                    fn_80286EE8();
                    fn_8028B498();
                    if (innerNode->next == firstOuterNode) {
                        njSetMatrix((s32)&node->matrix, &innerRingAnchor->matrix);
                    } else {
                        njSetMatrix((s32)&node->matrix, &innerNode->next->matrix);
                    }
                    njRotateY((s32)&node->matrix, -0x2AAA);
                    njRotateX(&node->matrix, polarAngleStep);
                    njRotateY((s32)&node->matrix, 0x2AAA);
                    njPopMatrixEx();
                    node->rotationSpeedY = 0x2AAA;
                } else {
                    fn_80291C44(&node->matrix);
                    njRotateX(&node->matrix, polarAngleStep);
                }
                lastNode = node;
                node = node->next;
                outerNodeIndex++;
                njRotateEx(&angles, 1);
            }
            if (node == 0) break;
            innerNode = innerNode->next;
            njSetMatrix(0, &innerNode->matrix);
            innerIndex++;
        }
        ringAngle = (s32)((u32)ringAngle + (u32)polarAngleStep);
        innerNode = firstOuterNode;
        ringSize += 6;
        njSin(ringAngle);
    }
    effect->outermostRing = firstOuterNode;
    node = memCallocField(1, 0x80);
    node->innerRing = effect->outermostRing;
    effect->outermostRing->outerRing = node;
    lastNode->next = node;
    effect->nodeCount = nodeCount;
    if (effect->assembleNodesPerStep == 0) effect->assembleNodesPerStep = nodeCount;
    if (effect->disperseNodesPerStep == 0) effect->disperseNodesPerStep = nodeCount;
    for (node = effect->nodes; node != 0; node = node->next) {
        njTranslate(&node->matrix, lbl_80348E88, panelHeight, lbl_80348E88);
    }
    njPopMatrixEx();
    for (node = effect->nodes; node != 0; node = node->next) {
        if (node->rotationSpeedY != 0) {
            njRotateY((s32)&node->matrix, node->rotationSpeedY);
            node->rotationSpeedY = 0;
        }
    }
}
