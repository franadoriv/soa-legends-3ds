#include "game/effect/eff_helpers.h"

extern s32 strcmp(const char *, const char *);
extern f64 pow(f64, f64);
extern f64 atan2(f64, f64);
extern f64 fabs(f64);
extern void *fn_802AC710(void *, const void *, u32);
extern s32 motionSampleTranslation(effVector *, u32);
extern s32 motionSampleRotation(effAngles *, u32);
extern s32 motionSampleScale(effVector *, u32);
extern void motionAdvanceNode(void);
extern void motionInitTrackReader(effMotion *, f32);
extern effMaterialChunk *mldFindPolygonChunkInRange(void *, s32, s32);
extern u16 motionSampleTransformAtFrame(effMotion *, effVector *, effAngles *, effVector *, f32);
extern UnkTask *mldLookupTaskById(u32);
extern s32 scptTskHasControlledActor(effWork *);
extern void njSetMatrix(effMatrix *, effMatrix *);
extern void njPushMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern void njTranslate(effMatrix *, f32, f32, f32);
extern void njRotateXYZ(effMatrix *, s32, s32, s32);
extern void njScale(effMatrix *, f32, f32, f32);
extern void njCalcPoint(effMatrix *, const effVector *, effVector *);
extern void njPopMatrixEx(void);
extern void fn_80291C44(effMatrix *);
extern void njUnitMatrix(effMatrix *);
extern void njTranslateEx(const effVector *);
extern void njRotateEx(const effAngles *, s32);
extern void njUnitTransPortion(effMatrix *);
extern f32 fn_80291A5C(f32);
extern f32 njCos(s32);
extern f32 njSin(s32);
extern void njCalcVectors(effMatrix *, const effVector *, effVector *, u32);
extern void njCalcPoints(effMatrix *, const effVector *, effVector *, u32);
extern void njRotateY(effMatrix *, s32);
extern void njRotateX(effMatrix *, s32);
extern void njRotateZ(effMatrix *, s32);
extern void vecDirectionToPitchYaw(const effVector *, effAngles *);
extern void fn_80299040(effTextureList *);
extern void fn_80298FE4(s32);
extern f32 priorityToDepth(f32);
extern void drawSubmitQuadStrip(effScreenPacket *, s32, s32, effTextureList *, s16, u32, f32);
extern void unprojectScreenPointAtDepth(effVector *, f32, f32, f32);
extern void drawSubmitPolygonStreams(effWorldPacket *, s32, u32, u32, effTextureList *, s16);
extern void drawQuadFromArraysWithFlags(effTextureList *, s32, effWorldPacket *, s32, u32);
extern void drawSubmitTextureStrip3D(effTextureList *, s32, effTexturedVertex *, s32, s32, u32);
extern void fn_80296EEC(s32, s32, s32);
extern void fn_8028A8C0(effTexturedVertex *, s32, s32);
extern void fn_8028A418(effColoredVertex *, s32, s32);
extern void njPushMatrix(s32);
extern void njRotateZXY(effMatrix *, s32, s32, s32);
extern void fn_80291E18(s32);

/* [V] This external block contains the identity matrix, basis vectors and
 * asset identifiers; only its typed layout is described here. */
typedef struct effSharedConstants {
    effMatrix identity;
    effVector basis[4];
    effVector rightForwardBasis[2];
    effVector upForwardBasis[2];
    effVector originA0, originAC;
    u8 unknownB8[0xC];
    effVector originC4, originD0, originDC;
    u8 unknownE8[0x18];
    char name100[0x10], name110[0x10], name120[0x10];
    char name130[0xC], name13C[0xC], name148[1];
} effSharedConstants;
extern effSharedConstants lbl_802B0E30;
extern effVector lbl_802B0E70[2], lbl_802B0E88[2];
extern effVector lbl_802B0EA0, lbl_802B0EAC, lbl_802B0EC4, lbl_802B0ED0, lbl_802B0EDC;
extern char lbl_80348D98[], lbl_80348DA0[], lbl_80348DA8[], lbl_80348DB0[];
extern effVector lbl_80303438[2], lbl_80303450[2];
extern effVector *lbl_80346778, *lbl_8034677C, *lbl_80346780, *lbl_80346784;
extern effWork *lbl_80347450;
typedef struct effSceneIds { s32 previous, number; } effSceneIds;
extern effSceneIds lbl_80311AC0;
typedef struct effCameraAnglesView {
    u8 unknown[0x1C]; s32 pitch, yaw; u8 unknown24[0x10]; s32 roll;
} effCameraAnglesView;
extern effCameraAnglesView lbl_80311970;

typedef struct effAttachmentCacheEntry {
    UnkTask *task;
    effWork *work;
    u32 target, node;
    effVector position;
    effAngles rotation;
    f32 frame;
    effMotion *motion;
} effAttachmentCacheEntry;

/* [V] Private .bss: 0x30, 0x40, 0x40 bytes; private .sbss: six
 * words followed by the eight-byte D08 pair. The pair's second word is unused. */
static effAttachmentCacheEntry effAttachmentCache;
static effMatrix effNodeRotationMatrix;
static effMatrix effNodeTransformMatrix;
static s32 effAttachmentCount;
static s32 effMotionChannels;
static u32 effNodeVisitIndex;
static s32 effUseStaticNodeTransforms;
static effModelNode *effFoundNode;
static u32 effAttachmentKind;
static struct { s32 enabled, unused; } effLinkedTransformState;

static u32 attachmentKind(const char *name)
{
    if (lbl_80311AC0.number >= 500 && lbl_80311AC0.number < 600) {
        if (strcmp(lbl_80348DB0, name) == 0 || strcmp(lbl_802B0E30.name148, name) == 0) return 6;
        if (strcmp(lbl_802B0E30.name100, name) == 0) return 3;
        if (strcmp(lbl_802B0E30.name110, name) == 0) return 4;
        return 0;
    }
    if (strcmp(lbl_802B0E30.name100, name) == 0) return 3;
    if (strcmp(lbl_802B0E30.name110, name) == 0) return 4;
    if (strcmp(lbl_802B0E30.name120, name) == 0) return 2;
    if (lbl_80311AC0.number == 107 || lbl_80311AC0.number == 209) {
        if (strcmp(lbl_80348D98, name) == 0 || strcmp(lbl_80348DA0, name) == 0 ||
            strcmp(lbl_802B0E30.name130, name) == 0) return 1;
        return 0;
    }
    if (strcmp(lbl_802B0E30.name13C, name) == 0) return 1;
    if (strcmp(lbl_80348DA8, name) == 0) return 5;
    return 0;
}

/* [V] Each subtraction/addition stays in s32 range: a positive value is
 * reduced only above 32767 and a negative value raised only below -32768. */
static void wrapAngles(effAngles *rotation)
{
    if (rotation->x >= 32768) {
        do { rotation->x -= 65536; } while (rotation->x >= 32768);
    } else if (rotation->x < -32768) {
        do { rotation->x += 65536; } while (rotation->x < -32768);
    }
    if (rotation->y >= 32768) {
        do { rotation->y -= 65536; } while (rotation->y >= 32768);
    } else if (rotation->y < -32768) {
        do { rotation->y += 65536; } while (rotation->y < -32768);
    }
    if (rotation->z >= 32768) {
        do { rotation->z -= 65536; } while (rotation->z >= 32768);
    } else if (rotation->z < -32768) {
        do { rotation->z += 65536; } while (rotation->z < -32768);
    }
}

void setBlendModeFactors(effBlendFactors *blend, s32 mode, u8 *alpha) {
    u8 alphaValue;

    if ((blend != 0) && (alpha != 0)) {
        switch (mode) {                             /* irregular */
        default:
        case 0:
            blend->source = 8;
            blend->destination = 6;
            *alpha = 0xFF;
            return;
        case 1:
            blend->source = 8;
            blend->destination = 6;
            alphaValue = *alpha;
            if (alphaValue == 0) {
                *alpha = 0x80;
                return;
            }
            if (alphaValue > 0xFFU) {
                *alpha = 0xFF;
                return;
            }
            break;
        case 2:
            blend->source = 8;
            blend->destination = 0xA;
            *alpha = 0xFF;
            return;
        case 3:
            blend->source = 0xB;
            blend->destination = 7;
            *alpha = 0xFF;
            return;
        }
    }
}


effModelNode *effFindNodeTransformByIndex(effModelNode *node, u32 interpolationMode, u32 nodeIndex, effTransformOutput *output) {
    effVector position;
    effVector scale;
    effAngles rotation;
    effModelNode *child;
    effModelNode *sibling;

    if (node != 0) {
        njSetMatrix(0, &effNodeTransformMatrix);
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        njSetMatrix(0, &effNodeRotationMatrix);
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        if ((s32) effUseStaticNodeTransforms == 0) {
            if (effMotionChannels & 1) {
                if (motionSampleTranslation(&position, interpolationMode) == 0) {
                    position.x = node->position.x;
                    position.y = node->position.y;
                    position.z = node->position.z;
                }
                njTranslate(&effNodeTransformMatrix, position.x, position.y, position.z);
            }
            if (effMotionChannels & 2) {
                if (motionSampleRotation(&rotation, interpolationMode) == 0) {
                    rotation.x = node->rotation.x;
                    rotation.y = node->rotation.y;
                    rotation.z = node->rotation.z;
                }
                njRotateXYZ(&effNodeTransformMatrix, rotation.x, rotation.y, rotation.z);
            }
            if (effMotionChannels & 4) {
                if (motionSampleScale(&scale, interpolationMode) == 0) {
                    scale.x = node->scale.x;
                    scale.y = node->scale.y;
                    scale.z = node->scale.z;
                }
                njScale(&effNodeTransformMatrix, scale.x, scale.y, scale.z);
            }
            if (effMotionChannels & 2) {
                if (motionSampleRotation(&rotation, interpolationMode) == 0) {
                    rotation.x = node->rotation.x;
                    rotation.y = node->rotation.y;
                    rotation.z = node->rotation.z;
                }
                njRotateXYZ(&effNodeRotationMatrix, rotation.x, rotation.y, rotation.z);
            }
            motionAdvanceNode();
        } else {
            if (!(node->flags & 1)) {
                njTranslate(&effNodeTransformMatrix, node->position.x, node->position.y, node->position.z);
            }
            if (!(node->flags & 2)) {
                njRotateXYZ(&effNodeTransformMatrix, node->rotation.x, node->rotation.y, node->rotation.z);
            }
            if (!(node->flags & 4)) {
                njScale(&effNodeTransformMatrix, node->scale.x, node->scale.y, node->scale.z);
            }
            if (!(node->flags & 2)) {
                njRotateXYZ(&effNodeRotationMatrix, node->rotation.x, node->rotation.y, node->rotation.z);
            }
        }
        if ((u32) effNodeVisitIndex == nodeIndex) {
            effFoundNode = node;
            njCalcPoint(&effNodeTransformMatrix, &lbl_802B0EDC, output->position);
            effMatrixToAnglesZYX(&effNodeRotationMatrix, output->rotation);
        }
        effNodeVisitIndex += 1;
        if ((effModelNode *) effFoundNode == 0) {
            child = node->child;
            if (child != 0) {
                effFoundNode = effFindNodeTransformByIndex(child, interpolationMode, nodeIndex, output);
            }
        }
        njPopMatrixEx();
        fn_80291C44(&effNodeRotationMatrix);
        njPopMatrixEx();
        fn_80291C44(&effNodeTransformMatrix);
        if ((effModelNode *) effFoundNode == 0) {
            sibling = node->sibling;
            if (sibling != 0) {
                effFoundNode = effFindNodeTransformByIndex(sibling, interpolationMode, nodeIndex, output);
            }
        }
    }
    return effFoundNode;
}


/* NON_MATCHING: nodeFindByMaterialColorGetTransform - pass 1: stack declarations and byte-swap forms tried; material-color extraction still allocates different registers. All material kinds and child/sibling paths reviewed. */
effModelNode *nodeFindByMaterialColorGetTransform(effModelNode *node, u32 interpolationMode, u32 materialColor, effTransformOutput *output) {
    effVector position;
    effAngles rotation;
    effVector scale;
    effChunkMesh *mesh;
    effModelNode *markerChild;
    effModelNode *child;
    effModelNode *sibling;
    effMaterialChunk *material;
    s16 chunkKind;
    u32 colorWord0;
    u32 colorWord1;
    u32 colorWord2;
    u32 colorRgb;

    if (node != 0) {
        njSetMatrix(0, &effNodeTransformMatrix);
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        njSetMatrix(0, &effNodeRotationMatrix);
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        if ((s32) effUseStaticNodeTransforms == 0) {
            if (effMotionChannels & 1) {
                if (motionSampleTranslation(&position, interpolationMode) == 0) {
                    position.x = node->position.x;
                    position.y = node->position.y;
                    position.z = node->position.z;
                }
                njTranslate(&effNodeTransformMatrix, position.x, position.y, position.z);
            }
            if (effMotionChannels & 2) {
                if (motionSampleRotation(&rotation, interpolationMode) == 0) {
                    rotation.x = node->rotation.x;
                    rotation.y = node->rotation.y;
                    rotation.z = node->rotation.z;
                }
                njRotateXYZ(&effNodeTransformMatrix, rotation.x, rotation.y, rotation.z);
                njRotateXYZ(&effNodeRotationMatrix, rotation.x, rotation.y, rotation.z);
            }
            if (effMotionChannels & 4) {
                if (motionSampleScale(&scale, interpolationMode) == 0) {
                    scale.x = node->scale.x;
                    scale.y = node->scale.y;
                    scale.z = node->scale.z;
                }
                njScale(&effNodeTransformMatrix, scale.x, scale.y, scale.z);
            }
            motionAdvanceNode();
        } else {
            if (!(node->flags & 1)) {
                njTranslate(&effNodeTransformMatrix, node->position.x, node->position.y, node->position.z);
            }
            if (!(node->flags & 2)) {
                njRotateXYZ(&effNodeTransformMatrix, node->rotation.x, node->rotation.y, node->rotation.z);
            }
            if (!(node->flags & 4)) {
                njScale(&effNodeTransformMatrix, node->scale.x, node->scale.y, node->scale.z);
            }
            if (!(node->flags & 2)) {
                njRotateXYZ(&effNodeRotationMatrix, node->rotation.x, node->rotation.y, node->rotation.z);
            }
        }
        mesh = node->mesh;
        if (mesh != 0) {
            material = mldFindPolygonChunkInRange(mesh->commands, 0x14, 0x17);
            if (material != 0) {
                chunkKind = material->kind;
                colorRgb = 0;
                switch ((s32) (u8) chunkKind) {       /* irregular */
                case 20:
                    colorWord0 = material->colors[0];
                    colorRgb = (colorWord0 >> 8) & 0xFF00;
                    colorRgb |= colorWord0 >> 24;
                    colorRgb |= (colorWord0 << 8) & 0xFF0000;
                    colorRgb |= colorWord0 << 24;
                    colorRgb &= 0xFFFFFF;
                    break;
                case 21:
                case 22:
                    colorWord1 = material->colors[1];
                    colorRgb = (colorWord1 >> 8) & 0xFF00;
                    colorRgb |= colorWord1 >> 24;
                    colorRgb |= (colorWord1 << 8) & 0xFF0000;
                    colorRgb |= colorWord1 << 24;
                    colorRgb &= 0xFFFFFF;
                    break;
                default:
                    break;
                case 23:
                    colorWord2 = material->colors[2];
                    colorRgb = (colorWord2 >> 8) & 0xFF00;
                    colorRgb |= colorWord2 >> 24;
                    colorRgb |= (colorWord2 << 8) & 0xFF0000;
                    colorRgb |= colorWord2 << 24;
                    colorRgb &= 0xFFFFFF;
                    break;
                }
                if (colorRgb == materialColor) {
                    effFoundNode = node;
                    markerChild = node->child;
                    if (markerChild != 0) {
                        if ((s32) effUseStaticNodeTransforms == 0) {
                            if (effMotionChannels & 1) {
                                if (motionSampleTranslation(&position, interpolationMode) == 0) {
                                    position.x = markerChild->position.x;
                                    position.y = markerChild->position.y;
                                    position.z = markerChild->position.z;
                                }
                                njTranslate(&effNodeTransformMatrix, position.x, position.y, position.z);
                            }
                            if (effMotionChannels & 2) {
                                if (motionSampleRotation(&rotation, interpolationMode) == 0) {
                                    rotation.x = markerChild->rotation.x;
                                    rotation.y = markerChild->rotation.y;
                                    rotation.z = markerChild->rotation.z;
                                }
                                njRotateXYZ(&effNodeTransformMatrix, rotation.x, rotation.y, rotation.z);
                                njRotateXYZ(&effNodeRotationMatrix, rotation.x, rotation.y, rotation.z);
                            }
                            if (effMotionChannels & 4) {
                                if (motionSampleScale(&scale, interpolationMode) == 0) {
                                    scale.x = markerChild->scale.x;
                                    scale.y = markerChild->scale.y;
                                    scale.z = markerChild->scale.z;
                                }
                                njScale(&effNodeTransformMatrix, scale.x, scale.y, scale.z);
                            }
                        } else {
                            if (!(markerChild->flags & 1)) {
                                njTranslate(&effNodeTransformMatrix, markerChild->position.x, markerChild->position.y, markerChild->position.z);
                            }
                            if (!(node->child->flags & 2)) {
                                njRotateXYZ(&effNodeTransformMatrix, markerChild->rotation.x, markerChild->rotation.y, markerChild->rotation.z);
                            }
                            if (!(node->child->flags & 4)) {
                                njScale(&effNodeTransformMatrix, markerChild->scale.x, markerChild->scale.y, markerChild->scale.z);
                            }
                            if (!(node->child->flags & 2)) {
                                njRotateXYZ(&effNodeRotationMatrix, markerChild->rotation.x, markerChild->rotation.y, markerChild->rotation.z);
                            }
                        }
                    }
                    njCalcPoint(&effNodeTransformMatrix, &lbl_802B0ED0, output->position);
                    effMatrixToAnglesZYX(&effNodeRotationMatrix, output->rotation);
                }
            }
        }
        if ((effModelNode *) effFoundNode == 0) {
            child = node->child;
            if (child != 0) {
                effFoundNode = nodeFindByMaterialColorGetTransform(child, interpolationMode, materialColor, output);
            }
        }
        njPopMatrixEx();
        fn_80291C44(&effNodeRotationMatrix);
        njPopMatrixEx();
        fn_80291C44(&effNodeTransformMatrix);
        if ((effModelNode *) effFoundNode == 0) {
            sibling = node->sibling;
            if (sibling != 0) {
                effFoundNode = nodeFindByMaterialColorGetTransform(sibling, interpolationMode, materialColor, output);
            }
        }
    }
    return effFoundNode;
}


/* NON_MATCHING: effGetNodeTransform - Transform temporary scheduling and literal relocations still differ. */
effModelNode *effGetNodeTransform(effWork *work, u32 selectorAndFlags, effVector *outputPosition, effAngles *outputRotation) {
    effAngles motionRotation;
    effAngles blendRotation;
    effAngles rotation;
    effVector motionPosition;
    effVector blendPosition;
    effVector position;
    effVector motionScale;
    effTransformOutput output;
    effModel *model;
    effMotion *blendMotion;
    effMotion *motion;
    effMotion *blendMotionForMode;
    effModelNode *blendRoot;
    effModelNode *root;
    effContext *context;
    effContext *linkedContext;
    effContext *parentContext;
    effContext *stateContext;
    effWork *transformOwner;
    effWork *sourceWork;
    UnkTask *linkedParentTask;
    UnkTask *parentTask;
    UnkTask *stateTask;
    UnkTask *ownerTask;
    f32 blendFraction;
    f32 scaledZ;
    f32 scaledY;
    f32 scaledX;
    s32 applyWorldTransform;
    s32 useNodeIndex;
    s32 applyOffset;
    s32 parentStateIndex;
    s32 linkedStateIndex;
    u16 blendSampleChannels;
    u16 sampleChannels;
    u32 interpolationMode;
    u32 nodeSelector;
    u32 blendInterpolationMode;
    u8 linkedTaskState;
    u8 parentTaskState;
    u8 taskState;
    UnkTask *linkedTask;
    UnkTask *motionTask;

    nodeSelector = selectorAndFlags;
    transformOwner = 0;
    root = 0;
    applyWorldTransform = 0;
    applyOffset = 0;
    useNodeIndex = 0;
    if (work == 0) {
        return 0;
    }
    context = work->parent;
    if (context != 0) {
        ownerTask = context->task;
    } else {
        ownerTask = 0;
    }
    model = work->model;
    sourceWork = work;
    if (model != 0) {
        root = &model->root;
    }
    motion = work->motion;
    if (motion != 0) {
        interpolationMode = ((u16) motion->flags >> 6U) & 3;
    } else {
        interpolationMode = 0;
    }
    effFoundNode = 0;
    njUnitMatrix(&effNodeTransformMatrix);
    njUnitMatrix(&effNodeRotationMatrix);
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    if (nodeSelector & 0x80000000) {
        nodeSelector &= 0x7FFFFFFF;
        applyWorldTransform = 1;
    }
    if (nodeSelector & 0x40000000) {
        nodeSelector &= 0x3FFFFFFF;
        applyOffset = 1;
    }
    if ((effMotion *) work->motion == 0) {
        linkedStateIndex = 1;
        effUseStaticNodeTransforms = 1;
        effMotionChannels = 3;
        if (ownerTask != 0) {
            switch ((s32) effAttachmentKind) {           /* switch 1; irregular */
            case 3:                                 /* switch 1 */
                if (nodeSelector == 3) {
                    if ((work != 0) && (linkedContext = work->parent, ((linkedContext == 0) == 0)) && (linkedParentTask = linkedContext->task, ((linkedParentTask == 0) == 0))) {
                        linkedTaskState = linkedParentTask->unk19[0];
                        switch ((s32) linkedTaskState) {    /* switch 2; irregular */
                        case 2:                     /* switch 2 */
                            break;
                        case 1:                     /* switch 2 */
                            linkedStateIndex = 0;
                            break;
                        default:                    /* switch 2 */
                            linkedStateIndex = 2;
                            break;
                        }
                    } else {
                        linkedStateIndex = 2;
                    }
                    if (linkedStateIndex == 1) {
                        linkedTask = ((effWork *) ownerTask->unk24)->linkedTask;
                        if (linkedTask != 0) {
                            if (!(linkedTask->unk18 & 0x40)) {
                                sourceWork = linkedTask->unk24;
                                transformOwner = work;
                                effLinkedTransformState.enabled = 1;
                            } else {
                                effLinkedTransformState.enabled = 0;
                            }
                        }
                    }
                }
                break;
            case 4:                                 /* switch 1 */
                if (nodeSelector == 3) {
                    if ((work != 0) && (parentContext = work->parent, ((parentContext == 0) == 0)) && (parentTask = parentContext->task, ((parentTask == 0) == 0))) {
                        parentTaskState = parentTask->unk19[0];
                        switch ((s32) parentTaskState) {  /* switch 3; irregular */
                        case 2:                     /* switch 3 */
                            break;
                        case 1:                     /* switch 3 */
                            linkedStateIndex = 0;
                            break;
                        default:                    /* switch 3 */
                            linkedStateIndex = 2;
                            break;
                        }
                    } else {
                        linkedStateIndex = 2;
                    }
                    if (linkedStateIndex == 1) {
                        transformOwner = work;
                        effLinkedTransformState.enabled = 1;
                    } else {
                        goto block_51;
                    }
                } else {
block_51:
                    effLinkedTransformState.enabled = 0;
                }
                break;
            }
        }
    } else {
        switch ((s32) effAttachmentKind) {               /* switch 4; irregular */
        case 1:                                     /* switch 4 */
            effUseStaticNodeTransforms = 1;
            effMotionChannels = (s32) work->motion->channels;
            break;
        case 2:                                     /* switch 4 */
            effUseStaticNodeTransforms = 0;
            motionInitTrackReader(work->motion, work->frame);
            effMotionChannels = (s32) work->motion->channels;
            if (((u32) work->config->parameters->values[17] == 0U) && (nodeSelector != 4)) {
                nodeSelector = 3;
            }
            break;
        case 3:                                     /* switch 4 */
            parentStateIndex = 0;
            effUseStaticNodeTransforms = 0;
            if ((ownerTask != 0) && (nodeSelector != 4)) {
                if ((work != 0) && (stateContext = work->parent, ((stateContext == 0) == 0)) && (stateTask = stateContext->task, ((stateTask == 0) == 0))) {
                    taskState = stateTask->unk19[0];
                    if ((s32) taskState != 2) {
                        if ((s32) taskState < 2) {
                            if ((s32) taskState < 1) {
                                goto block_74;
                            }
                        } else {
block_74:
                            parentStateIndex = 2;
                        }
                    } else {
                        parentStateIndex = 1;
                    }
                } else {
                    parentStateIndex = 2;
                }
                if (parentStateIndex == 1) {
                    motionTask = ((effWork *) ownerTask->unk24)->linkedTask;
                    if ((motionTask != 0) && !(motionTask->unk18 & 0x40)) {
                        transformOwner = work;
                        sourceWork = motionTask->unk24;
                        if ((u32) work->config->parameters->values[18] != 0U) {
                            effLinkedTransformState.enabled = 1;
                        } else {
                            effLinkedTransformState.enabled = 0;
                        }
                    }
                }
            }
            motionInitTrackReader(sourceWork->motion, sourceWork->frame);
            effMotionChannels = (s32) sourceWork->motion->channels;
            if (((u32) work->config->parameters->values[18] == 0U) && (nodeSelector != 4)) {
                nodeSelector = 3;
            }
            break;
        case 4:                                     /* switch 4 */
            effUseStaticNodeTransforms = 0;
            if (ownerTask != 0) {
                sourceWork = (effWork *) ownerTask->unk24;
                transformOwner = sourceWork;
                if ((nodeSelector != 4) && ((u32) work->config->parameters->values[18] == 0U)) {
                    effLinkedTransformState.enabled = 0;
                } else {
                    effLinkedTransformState.enabled = 1;
                }
            }
            motionInitTrackReader(sourceWork->motion, sourceWork->frame);
            effMotionChannels = (s32) sourceWork->motion->channels;
            if (((u32) work->config->parameters->values[18] == 0U) && (nodeSelector != 4)) {
                nodeSelector = 3;
            }
            break;
        default:                                    /* switch 4 */
            effUseStaticNodeTransforms = 0;
            motionInitTrackReader(work->motion, work->frame);
            effMotionChannels = (s32) work->motion->channels;
            break;
        }
    }
    if (nodeSelector >= 0x3E8U) {
        useNodeIndex = 1;
        nodeSelector -= 0x3E8;
    }
    position.z = 0.0f;
    position.y = 0.0f;
    position.x = 0.0f;
    rotation.z = 0;
    rotation.y = 0;
    rotation.x = 0;
    output.position = &position;
    output.rotation = &rotation;
    if (useNodeIndex != 0) {
        effNodeVisitIndex = 0U;
        effFindNodeTransformByIndex(root, interpolationMode, nodeSelector, &output);
    } else {
        switch ((s32) nodeSelector) {                    /* switch 5; irregular */
        case 4:                                     /* switch 5 */
            break;
        case 0:                                     /* switch 5 */
            nodeFindByMaterialColorGetTransform(root, interpolationMode, 0xFF0000U, &output);
            break;
        case 1:                                     /* switch 5 */
            nodeFindByMaterialColorGetTransform(root, interpolationMode, 0xFF00U, &output);
            break;
        case 2:                                     /* switch 5 */
            nodeFindByMaterialColorGetTransform(root, interpolationMode, 0xFFU, &output);
            break;
        case 3:                                     /* switch 5 */
            if ((s32) effUseStaticNodeTransforms == 0) {
                sampleChannels = motionSampleTransformAtFrame(sourceWork->motion, &motionPosition, &motionRotation, &motionScale, sourceWork->frame);
                if (sampleChannels & 1) {
                    position.x = motionPosition.x;
                    position.y = motionPosition.y;
                    position.z = motionPosition.z;
                }
                if (sampleChannels & 2) {
                    rotation.x = motionRotation.x;
                    rotation.y = motionRotation.y;
                    rotation.z = motionRotation.z;
                }
            }
            break;
        }
    }
    if (((s32) sourceWork->blendDisabled == 0) && ((effMotion *) sourceWork->blendMotion != 0)) {
        njUnitMatrix(&effNodeTransformMatrix);
        njUnitMatrix(&effNodeRotationMatrix);
        if (((s32) effUseStaticNodeTransforms == 0) && (blendMotion = sourceWork->blendMotion, ((blendMotion == 0) == 0))) {
            motionInitTrackReader(blendMotion, sourceWork->blendFrame);
            effMotionChannels = (s32) sourceWork->blendMotion->channels;
        } else {
            effUseStaticNodeTransforms = 1;
        }
        blendMotionForMode = sourceWork->blendMotion;
        blendRoot = &sourceWork->model->root;
        if (blendMotionForMode != 0) {
            blendInterpolationMode = ((u16) blendMotionForMode->flags >> 6U) & 3;
        } else {
            blendInterpolationMode = 0;
        }
        effFoundNode = 0;
        blendPosition.z = 0.0f;
        blendPosition.y = 0.0f;
        blendPosition.x = 0.0f;
        blendRotation.z = 0;
        blendRotation.y = 0;
        blendRotation.x = 0;
        output.position = &blendPosition;
        output.rotation = &blendRotation;
        if (useNodeIndex != 0) {
            effNodeVisitIndex = 0U;
            effFindNodeTransformByIndex(blendRoot, blendInterpolationMode, nodeSelector, &output);
        } else {
            switch ((s32) nodeSelector) {                /* switch 6; irregular */
            case 4:                                 /* switch 6 */
                break;
            case 0:                                 /* switch 6 */
                nodeFindByMaterialColorGetTransform(blendRoot, blendInterpolationMode, 0xFF0000U, &output);
                break;
            case 1:                                 /* switch 6 */
                nodeFindByMaterialColorGetTransform(blendRoot, blendInterpolationMode, 0xFF00U, &output);
                break;
            case 2:                                 /* switch 6 */
                nodeFindByMaterialColorGetTransform(blendRoot, blendInterpolationMode, 0xFFU, &output);
                break;
            case 3:                                 /* switch 6 */
                if ((s32) effUseStaticNodeTransforms == 0) {
                    blendSampleChannels = motionSampleTransformAtFrame(sourceWork->motion, &motionPosition, &motionRotation, &motionScale, sourceWork->frame);
                    if (blendSampleChannels & 1) {
                        blendPosition.x = motionPosition.x;
                        blendPosition.y = motionPosition.y;
                        blendPosition.z = motionPosition.z;
                    }
                    if (blendSampleChannels & 2) {
                        blendRotation.x = motionRotation.x;
                        blendRotation.y = motionRotation.y;
                        blendRotation.z = motionRotation.z;
                    }
                }
                break;
            }
        }
        blendFraction = 1.0f - sourceWork->blendWeight;
        position.x += blendFraction * (blendPosition.x - position.x);
        position.y += blendFraction * (blendPosition.y - position.y);
        position.z += blendFraction * (blendPosition.z - position.z);
        rotation.x = (s32)((blendFraction * (f32)(s32)((u32)blendRotation.x - (u32)rotation.x)) + (f32)rotation.x);
        rotation.y = (s32)((blendFraction * (f32)(s32)((u32)blendRotation.y - (u32)rotation.y)) + (f32)rotation.y);
        rotation.z = (s32)((blendFraction * (f32)(s32)((u32)blendRotation.z - (u32)rotation.z)) + (f32)rotation.z);
    }
    njPopMatrixEx();
    if (transformOwner != 0) {
        if ((s32) effLinkedTransformState.enabled != 0) {
            scaledX = position.x * sourceWork->scale.x;
            position.x = scaledX;
            scaledY = position.y * sourceWork->scale.y;
            position.y = scaledY;
            scaledZ = position.z * sourceWork->scale.z;
            position.z = scaledZ;
            if ((u32) effAttachmentKind == 3U) {
                position.x = scaledX + sourceWork->worldPosition.x;
                position.y = scaledY + sourceWork->worldPosition.y;
                position.z = scaledZ + sourceWork->worldPosition.z;
                rotation.x = (s32)((u32)rotation.x + (u32)sourceWork->worldRotation.x);
                rotation.y = (s32)((u32)rotation.y + (u32)sourceWork->worldRotation.y);
                rotation.z = (s32)((u32)rotation.z + (u32)sourceWork->worldRotation.z);
            } else {
                position.x = scaledX + sourceWork->basePosition.x;
                position.y = scaledY + sourceWork->basePosition.y;
                position.z = scaledZ + sourceWork->basePosition.z;
                rotation.x = (s32)((u32)rotation.x + (u32)sourceWork->baseRotation.x);
                rotation.y = (s32)((u32)rotation.y + (u32)sourceWork->baseRotation.y);
                rotation.z = (s32)((u32)rotation.z + (u32)sourceWork->baseRotation.z);
            }
        } else if ((u32) effAttachmentKind == 3U) {
            position.x = sourceWork->worldPosition.x;
            position.y = sourceWork->worldPosition.y;
            position.z = sourceWork->worldPosition.z;
            rotation.x = (s32)((u32)rotation.x + (u32)sourceWork->worldRotation.x);
            rotation.y = (s32)((u32)rotation.y + (u32)sourceWork->worldRotation.y);
            rotation.z = (s32)((u32)rotation.z + (u32)sourceWork->worldRotation.z);
        } else {
            position.x = sourceWork->basePosition.x;
            position.y = sourceWork->basePosition.y;
            position.z = sourceWork->basePosition.z;
            rotation.x = (s32)((u32)rotation.x + (u32)sourceWork->baseRotation.x);
            rotation.y = (s32)((u32)rotation.y + (u32)sourceWork->baseRotation.y);
            rotation.z = (s32)((u32)rotation.z + (u32)sourceWork->baseRotation.z);
        }
    } else {
        position.x *= sourceWork->scale.x;
        position.y *= sourceWork->scale.y;
        position.z *= sourceWork->scale.z;
    }
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njUnitMatrix(0);
    if (transformOwner != 0) {
        sourceWork = transformOwner;
    }
    if ((applyWorldTransform != 0) || (applyOffset != 0)) {
        if (applyWorldTransform != 0) {
            njTranslateEx(&sourceWork->position);
            njRotateEx(&sourceWork->rotation, 1);
            if ((s16) sourceWork->localTransform == 1) {
                njTranslateEx(&sourceWork->localPosition);
                njRotateEx(&sourceWork->localRotation, 0);
            }
        }
        njTranslateEx(&position);
        njRotateEx(&rotation, 0);
        if ((applyOffset != 0) && (transformOwner == 0)) {
            njTranslateEx(&sourceWork->offset);
            njRotateEx(&sourceWork->offsetRotation, 0);
        }
        if (outputPosition != 0) {
            njCalcPoint(0, &lbl_802B0EC4, outputPosition);
        }
        if (outputRotation != 0) {
            effMatrixToAnglesZYX(0, outputRotation);
        }
    } else {
        if (outputPosition != 0) {
            outputPosition->x = position.x;
            outputPosition->y = position.y;
            outputPosition->z = position.z;
        }
        if (outputRotation != 0) {
            outputRotation->x = rotation.x;
            outputRotation->y = rotation.y;
            outputRotation->z = rotation.z;
        }
    }
    njPopMatrixEx();
    return effFoundNode;
}


/* NON_MATCHING: effGetNodeTransformWithOffset - External string-block addressing and register allocation still differ after restoring aggregate copies. */
effModelNode *effGetNodeTransformWithOffset(effWork *work, u32 nodeSelector, effVector *outputPosition, effAngles *outputRotation, const effVector *offsetPosition, const effAngles *offsetRotation, u32 worldSpace) {
    effAngles savedRotation;
    effVector savedPosition;
    effModelNode *node;
    s32 sceneIn500Range;
    u32 selectorAndFlags;

    if (strcmp(lbl_802B0E30.name100, work->config->name) == 0) {
        effAttachmentKind = 3;
    } else if (strcmp(lbl_802B0E30.name110, work->config->name) == 0) {
        effAttachmentKind = 4;
    } else {
        sceneIn500Range = 0;
        if (((s32) lbl_80311AC0.number >= 0x1F4) && ((s32) lbl_80311AC0.number < 0x258)) {
            sceneIn500Range = 1;
        }
        if (((u32) (-sceneIn500Range | sceneIn500Range) >> 0x1FU) == 0) {
            if (strcmp(lbl_802B0E30.name120, work->config->name) == 0) {
                effAttachmentKind = 2;
            } else if ((strcmp(lbl_80348D98, work->config->name) == 0) || (strcmp(lbl_80348DA0, work->config->name) == 0) || (strcmp(lbl_802B0E30.name130, work->config->name) == 0)) {
                effAttachmentKind = 1;
            } else if (strcmp(lbl_80348DA8, work->config->name) == 0) {
                effAttachmentKind = 5;
            } else {
                effAttachmentKind = 0;
            }
        } else {
            effAttachmentKind = 0;
        }
    }
    selectorAndFlags = nodeSelector & 0x3FFFFFFF;
    if (worldSpace != 0) {
        selectorAndFlags |= 0x80000000;
    }
    if ((offsetPosition != 0) || (offsetRotation != 0)) {
        savedPosition = work->offset;
        savedRotation = work->offsetRotation;
        if (offsetPosition != 0) {
            work->offset = *offsetPosition;
        } else {
            work->offset.z = 0.0f;
            work->offset.y = 0.0f;
            work->offset.x = 0.0f;
        }
        if (offsetRotation != 0) {
            work->offsetRotation = *offsetRotation;
        } else {
            work->offsetRotation.z = 0;
            work->offsetRotation.y = 0;
            work->offsetRotation.x = 0;
        }
        node = effGetNodeTransform(work, selectorAndFlags | 0x40000000, outputPosition, outputRotation);
        work->offset = savedPosition;
        work->offsetRotation = savedRotation;
        return node;
    }
    return effGetNodeTransform(work, selectorAndFlags, outputPosition, outputRotation);
}

s32 effGetParentTaskStateIndex(const effWork *work)
{
    u8 state;
    effContext *parent;
    UnkTask *task;
    if (work != 0 && (parent = work->parent) != 0 && (task = parent->task) != 0) {
        state = task->unk19[0];
        switch (state) {
        case 1: return 0;
        case 2: return 1;
        default: return 2;
        }
    } else return 2;
}

void effResetAttachmentCache(void)
{
    extern const f32 lbl_80348D70;

    effAttachmentCache.task = 0;
    effAttachmentCache.work = 0;
    effAttachmentCache.node = 0;
    effAttachmentCache.target = 0;
    effAttachmentCache.position.z = lbl_80348D70;
    effAttachmentCache.position.y = lbl_80348D70;
    effAttachmentCache.position.x = lbl_80348D70;
    effAttachmentCache.rotation.z = 0;
    effAttachmentCache.rotation.y = 0;
    effAttachmentCache.rotation.x = 0;
    effAttachmentCache.motion = 0;
    effAttachmentCache.frame = lbl_80348D70;
    effAttachmentCount = 0;
}

/* NON_MATCHING: attachWorkToTargetNode - Cache branch layout and classifier scheduling still differ after restoring the inlined status switch and reset. */
void attachWorkToTargetNode(effWork *work)
{
    effContext *parent;
    effWork *source, *destination;
    UnkTask *task;
    effVector position, savedPosition;
    effAngles rotation, savedRotation;
    s32 reused = 0;

    if (effAttachmentCount < 0 || (effAttachmentCache.task != 0 && (effAttachmentCache.task->unk18 & 0x40))) {
        effResetAttachmentCache();
        return;
    }
    if (work == 0 || (parent = work->parent) == 0 || parent->mode == 0) return;
    if (work->controlled == 1 && effGetParentTaskStateIndex(work) == 0 && parent->mode == 3) return;
    if (effAttachmentCache.target != (u16)parent->target || effAttachmentCache.work == 0 || effAttachmentCount <= 0) {
        if ((u16)parent->target == 0xFFFF) {
            source = lbl_80347450;
            if (source == 0) return;
            if (source->parent != 0) effAttachmentCache.task = source->parent->task;
        } else {
            task = mldLookupTaskById((u16)parent->target);
            if (task == 0) return;
            effAttachmentCache.task = task;
            source = task->unk24;
        }
        effAttachmentCache.work = source;
        effAttachmentCache.target = (u16)parent->target;
    } else {
        reused = 1;
        source = effAttachmentCache.work;
    }
    if (parent->mode == 1) {
        effAttachmentCount = (s32)((u32)effAttachmentCount + 1);
        effAttachmentKind = attachmentKind(source->config->name);
        parent->target = (u16)parent->target;
        parent->target |= effAttachmentKind << 16;
        parent->mode = 3;
    } else {
        effAttachmentKind = parent->target >> 16;
        if (effAttachmentKind == 0xFFFF) {
            effAttachmentKind = attachmentKind(source->config->name);
            parent->target = (u16)parent->target;
            parent->target |= effAttachmentKind << 16;
        }
    }
    if (scptTskHasControlledActor(work) != 0) destination = parent->child;
    else destination = work;
    destination->localPosition = parent->position;
    destination->localRotation = parent->rotation;
    if (source->parent != 0 && source->parent->child != 0) source = source->parent->child;
    position.z = position.y = position.x = 0.0f;
    rotation.z = rotation.y = rotation.x = 0;
    parent = work->parent;
    if (parent->mode == 2) {
        savedPosition = source->offset;
        savedRotation = source->offsetRotation;
        source->offset = destination->localPosition;
        source->offsetRotation = destination->localRotation;
        effGetNodeTransform(source, parent->node | 0x40000000, &position, &rotation);
        source->offset = savedPosition;
        source->offsetRotation = savedRotation;
        if (work->idOffset == 0) effAttachmentCount = (s32)((u32)effAttachmentCount - 1);
    } else if (reused && effAttachmentCache.node == parent->node &&
               effAttachmentCache.motion == source->motion && effAttachmentCache.frame == source->frame &&
               effAttachmentKind != 3) {
        position = effAttachmentCache.position;
        rotation = effAttachmentCache.rotation;
    } else {
        if (reused || effAttachmentKind != 6) effGetNodeTransform(source, parent->node, &position, &rotation);
        effAttachmentCache.position = position;
        effAttachmentCache.rotation = rotation;
        effAttachmentCache.node = parent->node;
        effAttachmentCache.motion = source->motion;
        effAttachmentCache.frame = source->frame;
    }
    if (effAttachmentKind == 6 ||
        (source->localTransform == 0 && effAttachmentKind != 5 &&
         position.x == 0.0f && position.y == 0.0f && position.z == 0.0f &&
         rotation.x == 0 && rotation.y == 0 && rotation.z == 0)) {
        destination->position = source->position;
        destination->rotation = source->rotation;
        return;
    }
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); njUnitMatrix(0);
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
    njTranslateEx(&source->position);
    njRotateEx(&source->rotation, 1);
    if (effAttachmentKind == 5) {
        njTranslate(0, 0.0f, source->localPosition.y, 0.0f);
    } else if (source->localTransform != 0) {
        njTranslateEx(&source->localPosition);
        njRotateEx(&source->localRotation, 0);
    }
    njTranslateEx(&position);
    njCalcPoint(0, &lbl_802B0E30.upForwardBasis[0], &destination->position);
    njPopMatrixEx();
    njRotateEx(&source->rotation, 1);
    if (source->localTransform != 0) njRotateEx(&source->localRotation, 0);
    njRotateEx(&rotation, 0);
    effMatrixToAnglesYXZ(0, &destination->rotation);
    njPopMatrixEx();
}

/* NON_MATCHING: calcPowerEaseFactor - pass 1: ordinary math literals and pow operand scheduling differ. Nonpositive divisor returns the incoming value; all flag bytes are preserved. */
f32 calcPowerEaseFactor(s32 numerator, s32 denominator, u32 flags, f32 value)
{
    f32 fraction, result;
    /* [V] The nonpositive-divisor path returns the incoming f1 unchanged. */
    if (denominator > 0) {
        fraction = (f32)numerator / (f32)denominator;
        if ((u8)(flags >> 8) != 0) fraction = 1.0f - fraction;
        result = (f32)pow(fraction, (f32)(u8)(flags >> 16));
        value = (u8)flags == 0 ? result * value : result;
    }
    return value;
}

void effUpdateWorldTransformAndMatrix(effWork *work, effMatrix *matrix)
{
    effContext *parent = work->parent;
    effWork *source;
    effVector *position;
    effAngles *rotation;
    if (parent != 0 && parent->task != 0) {
        source = scptTskHasControlledActor(work) != 0 ? parent->child : work;
        njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); njUnitMatrix(0);
        position = &work->worldPosition;
        rotation = &work->worldRotation;
        if (source->localTransform != 0) {
            njTranslateEx(&source->position); njRotateEx(&source->rotation, 1);
            njTranslateEx(&source->localPosition); njRotateEx(&source->localRotation, 0);
            njCalcPoint(0, &lbl_802B0EAC, position);
            effMatrixToAnglesZYX(0, rotation);
        } else {
            njTranslateEx(&source->position); njRotateEx(&source->rotation, 1);
            if (source->rotation.z == 0 || (source->rotation.x == 0 && source->rotation.y == 0)) {
                *position = source->position;
                *rotation = source->rotation;
                wrapAngles(rotation);
            } else {
                *position = source->position;
                effMatrixToAnglesZYX(0, rotation);
            }
        }
        fn_80291C44(matrix); njUnitTransPortion(matrix); njPopMatrixEx();
        work->scale = source->scale;
    }
}

void updateWorkWorldTransform(effWork *work)
{
    effContext *parent = work->parent;
    UnkTask *task;
    effWork *source;
    if (parent != 0 && (task = parent->task) != 0) {
        source = scptTskHasControlledActor(work) != 0 ? parent->child : work;
        if (source->localTransform != 0) {
            njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); njUnitMatrix(0);
            njTranslateEx(&source->position); njRotateEx(&source->rotation, 1);
            njTranslateEx(&source->localPosition); njRotateEx(&source->localRotation, 0);
            njCalcPoint(0, &lbl_802B0EA0, &work->worldPosition);
            effMatrixToAnglesZYX(0, &work->worldRotation); njPopMatrixEx();
        } else if (source->rotation.z == 0 || (source->rotation.x == 0 && source->rotation.y == 0)) {
            work->worldPosition = source->position;
            work->worldRotation = source->rotation;
            wrapAngles(&work->worldRotation);
        } else {
            njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); njUnitMatrix(0);
            njTranslateEx(&source->position); njRotateEx(&source->rotation, 1);
            work->worldPosition = source->position;
            effMatrixToAnglesZYX(0, &work->worldRotation); njPopMatrixEx();
        }
        ((effWork *)task->unk24)->scale = source->scale;
    }
}

s32 effGetTextureFrameDuration(u32 *table, s32 index, s32 unused)
{
    u32 *entry = table + ((u32)index * 2 + 1);
    if (entry != 0) return *entry;
    return (s32)table;
}

s32 effGetTextureFrameId(u32 *table, s32 index, s32 count)
{
    u32 *entry;
    if (index >= count) return 0;
    entry = table + (u32)index * 2;
    if (entry != 0) return *entry;
    return (s32)table;
}


void vecExtendFromOrigin(effVector *point, const effVector *center, f32 distance)
{
    effVector origin;
    f32 length;
    f32 radialScale;
    f32 deltaX;
    f32 deltaY;
    f32 deltaZ;
    f32 zero;

    if (center != 0) {
        origin = *center;
        deltaX = point->x - origin.x;
        deltaY = point->y - origin.y;
        deltaZ = point->z - origin.z;
    } else {
        deltaX = point->x;
        origin.z = lbl_80348D70;
        deltaY = point->y;
        origin.y = lbl_80348D70;
        deltaZ = point->z;
        origin.x = lbl_80348D70;
    }
    zero = lbl_80348D70;
    if ((deltaX != zero) || (deltaY != zero) || (deltaZ != zero)) {
        length = fn_80291A5C((deltaZ * deltaZ) + ((deltaX * deltaX) + (deltaY * deltaY)));
        radialScale = (length + distance) / length;
        point->x = (deltaX * radialScale) + origin.x;
        point->y = (deltaY * radialScale) + origin.y;
        point->z = (deltaZ * radialScale) + origin.z;
    }
}

/* NON_MATCHING: calcCirclePointXZ - Signed-to-float conversion uses a compiler-generated bias literal instead of external lbl_80348D90. */
void calcCirclePointXZ(effVector *point, const effVector *center, s32 degrees, f32 radius) {
    s32 angle;

    angle = (s32)(lbl_80348DB8 * (f32) degrees);
    point->x = radius * njCos(angle);
    point->z = radius * njSin(angle);
    point->x += center->x;
    point->y = center->y;
    point->z += center->z;
}

/* NON_MATCHING: vecRotateXZAroundPoint - The vector copy is restored; floating register allocation, stack layout and literal relocations still differ. */
void vecRotateXZAroundPoint(effVector *point, const effVector *pivot, s32 angle) {
    effVector relativePoint;
    f32 deltaZ;
    f32 cosine;
    f32 sine;
    f32 deltaX;

    relativePoint = *point;
    deltaX = relativePoint.x - pivot->x;
    deltaZ = relativePoint.z - pivot->z;
    relativePoint.x = deltaX;
    relativePoint.z = deltaZ;
    if ((deltaX != 0.0f) || (deltaZ != 0.0f)) {
        fn_80291A5C((deltaX * deltaX) + (relativePoint.z * relativePoint.z));
        sine = njSin(angle);
        cosine = njCos(angle);
        point->x = (relativePoint.x * cosine) - (relativePoint.z * sine);
        point->z = (relativePoint.x * sine) + (relativePoint.z * cosine);
        point->x += pivot->x;
        point->z += pivot->z;
    }
}

/* NON_MATCHING: effMatrixToAnglesYXZ - The signed casts are restored; fabs calls, temporary scheduling and literal relocations still differ. */
void effMatrixToAnglesYXZ(const effMatrix *matrix, effAngles *angles) {
    effMatrix rotationMatrix;
    effMatrix unwindMatrix;
    effVector basis[2];
    f32 horizontalLength;
    f32 forwardZ;
    f32 forwardY;
    f32 forwardX;

    if (matrix != 0) {
        fn_802AC710(&rotationMatrix, matrix, 0x40U);
    } else {
        fn_80291C44(&rotationMatrix);
    }
    njUnitTransPortion(&rotationMatrix);
    njCalcVectors(&rotationMatrix, lbl_802B0E88, lbl_80303438, 2);
    forwardX = lbl_80346784->x;
    if (fabs(forwardX) < 0.0000009999999974752427) {
        forwardX = 0.0f;
    }
    forwardY = lbl_80346784->y;
    if (fabs(forwardY) < 0.0000009999999974752427) {
        forwardY = 0.0f;
    }
    forwardZ = lbl_80346784->z;
    if (fabs(forwardZ) < 0.0000009999999974752427) {
        forwardZ = 0.0f;
    }
    horizontalLength = fn_80291A5C((forwardX * forwardX) + (forwardZ * forwardZ));
    if ((forwardX == 0.0f) && (forwardZ == 0.0f)) {
        angles->y = 0;
    } else {
        angles->y = (s32)(0U - (u32)(s32)(10430.381f * (f32) atan2((f64) forwardX, (f64) forwardZ)));
    }
    fn_802AC710(&unwindMatrix, &lbl_802B0E30.identity, 0x40U);
    njRotateY(&unwindMatrix, angles->y);
    njCalcPoints(&unwindMatrix, lbl_80303438, basis, 2);
    lbl_80303438[0] = basis[0];
    lbl_80303438[1] = basis[1];
    angles->x = (s32)(10430.381f * (f32) atan2((f64) forwardY, (f64) horizontalLength));
    fn_802AC710(&unwindMatrix, &lbl_802B0E30.identity, 0x40U);
    njRotateX(&unwindMatrix, angles->x);
    njCalcPoints(&unwindMatrix, lbl_80303438, basis, 2);
    lbl_80303438[0] = basis[0];
    lbl_80303438[1] = basis[1];
    angles->z = (s32)(10430.381f * (f32) atan2((f64) lbl_80346780->x, (f64) lbl_80346780->y));
    angles->x = (s32)(0U - (u32)angles->x);
    angles->y = (s32)(0U - (u32)angles->y);
    angles->z = (s32)(0U - (u32)angles->z);
}

/* NON_MATCHING: effMatrixToAnglesZYX - The signed casts are restored; fabs calls, temporary scheduling and literal relocations still differ. */
void effMatrixToAnglesZYX(const effMatrix *matrix, effAngles *angles) {
    effMatrix rotationMatrix;
    effMatrix unwindMatrix;
    effVector basis[2];
    f32 xyLength;
    f32 rightZ;
    f32 rightY;
    f32 rightX;

    if (matrix != 0) {
        fn_802AC710(&rotationMatrix, matrix, 0x40U);
    } else {
        fn_80291C44(&rotationMatrix);
    }
    njUnitTransPortion(&rotationMatrix);
    njCalcVectors(&rotationMatrix, lbl_802B0E70, lbl_80303450, 2);
    rightX = lbl_80346778->x;
    if (fabs(rightX) < 0.0000009999999974752427) {
        rightX = 0.0f;
    }
    rightY = lbl_80346778->y;
    if (fabs(rightY) < 0.0000009999999974752427) {
        rightY = 0.0f;
    }
    rightZ = lbl_80346778->z;
    if (fabs(rightZ) < 0.0000009999999974752427) {
        rightZ = 0.0f;
    }
    xyLength = fn_80291A5C((rightX * rightX) + (rightY * rightY));
    if ((rightX == 0.0f) && (rightY == 0.0f)) {
        angles->z = 0;
    } else {
        angles->z = (s32)(0U - (u32)(s32)(10430.381f * (f32) atan2((f64) rightY, (f64) rightX)));
    }
    fn_802AC710(&unwindMatrix, &lbl_802B0E30.identity, 0x40U);
    njRotateZ(&unwindMatrix, angles->z);
    njCalcPoints(&unwindMatrix, lbl_80303450, basis, 2);
    lbl_80303450[0] = basis[0];
    lbl_80303450[1] = basis[1];
    angles->y = (s32)(10430.381f * (f32) atan2((f64) rightZ, (f64) xyLength));
    fn_802AC710(&unwindMatrix, &lbl_802B0E30.identity, 0x40U);
    njRotateY(&unwindMatrix, angles->y);
    njCalcPoints(&unwindMatrix, lbl_80303450, basis, 2);
    lbl_80303450[0] = basis[0];
    lbl_80303450[1] = basis[1];
    angles->x = (s32)(10430.381f * (f32) atan2((f64) lbl_8034677C->y, (f64) lbl_8034677C->z));
    angles->x = (s32)(0U - (u32)angles->x);
    angles->y = (s32)(0U - (u32)angles->y);
    angles->z = (s32)(0U - (u32)angles->z);
}


void effCopyCameraAnglesMasked(const effVector *unusedPosition, effAngles *angles, u8 axisMask) {
    if (axisMask & 1) {
        angles->x = lbl_80311970.pitch;
    }
    if (axisMask & 2) {
        angles->y = lbl_80311970.yaw;
    }
    if (axisMask & 4) {
        angles->z = lbl_80311970.roll;
    }
}

/* NON_MATCHING: vecCalcDirectionAnglesMasked - pass 1: switch and conditional forms tried; vector-load scheduling still differs. Signed mode selection and all output-mask bits reviewed. */
void vecCalcDirectionAnglesMasked(const effVector *origin, const effVector *target, effAngles *outputAngles, s8 mode, u8 axisMask) {
    effVector direction;
    effAngles angles;

    direction.x = target->x - origin->x;
    direction.y = target->y - origin->y;
    direction.z = target->z - origin->z;
    if (mode == 1) {
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        njUnitMatrix(0);
        njTranslateEx(&direction);
        effMatrixToAnglesZYX(0, &angles);
        njPopMatrixEx();
    } else if (mode == 2) {
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        njUnitMatrix(0);
        njTranslateEx(&direction);
        effMatrixToAnglesYXZ(0, &angles);
        njPopMatrixEx();
    } else {
        vecDirectionToPitchYaw(&direction, &angles);
    }
    if (axisMask & 1) {
        outputAngles->x = (s32) angles.x;
    }
    if (axisMask & 2) {
        outputAngles->y = angles.y;
    }
    if (axisMask & 4) {
        outputAngles->z = angles.z;
    }
}

u32 *effGetParameterWord(effWork *work, u32 index) {
    effParameterWords *parameters;

    parameters = work->config->parameters;
    if (index >= (u32) parameters->count) {
        return 0;
    }
    return &parameters->values[index];
}

s32 effCountTextureFrameEntries(effWork *work, u32 index)
{
    s32 count = 0;
    u32 *values = &work->config->parameters->count;
    u32 limit = *values;
    s32 done = 0;
    values++;
    if (index >= limit) return 0;
    values += index;
    while (index < limit && done == 0) {
        if (values[1] == 0) done = 1;
        else {
            count = (s32)((u32)count + 1);
            values += 2;
            index += 2;
        }
    }
    return count;
}

effTextureList *eff_getTexture(effWork *work) {
    effTextureList *configTexture;
    s32 hasConfigTexture;
    effConfig *config;
    effTextureList *texture;

    texture = 0;
    if (work != 0) {
        config = work->config;
        hasConfigTexture = 0;
        if (config != 0) {
            configTexture = config->texture;
            if ((configTexture != 0) && ((u32) configTexture->count != 0)) {
                hasConfigTexture = 1;
            }
        }
        if (hasConfigTexture != 0) {
            texture = config->texture;
        } else {
            texture = work->texture;
        }
    }
    return texture;
}

/* [V] Color products are bounded by 255*255; conversion to s32 is in
 * range, then the byte store keeps its low eight bits. */
static void scaleColor(effColor *color, f32 alpha)
{
    color->r = (u8)(s32)(alpha * (f32)color->r);
    color->g = (u8)(s32)(alpha * (f32)color->g);
    color->b = (u8)(s32)(alpha * (f32)color->b);
}

static void clampScroll(s16 *value)
{
    if (*value < -256) *value = 255;
    if (*value > 255) *value = -256;
}

/* NON_MATCHING: effDrawScreenPolygon - Typed packet accesses are restored; loop unrolling, stack layout and literal relocations still differ. */
void effDrawScreenPolygon(effScreenPolygon *polygon, s32 triangle, u32 flags, s32 custom, f32 depth)
{
    effScreenPoint points[4];
    effColor colors[4];
    effTexCoord uv[4];
    effScreenPacket packet;
    s32 count = 4, textured, i;
    s16 frame;
    packet.positions = points; packet.colors = colors; packet.uv = uv; packet.count = 4;
    packet.positions[0].x = polygon->vertices[0].position.x;
    packet.positions[0].y = polygon->vertices[0].position.y;
    packet.positions[1].x = polygon->vertices[1].position.x;
    packet.positions[1].y = polygon->vertices[1].position.y;
    packet.positions[2].x = polygon->vertices[2].position.x;
    packet.positions[2].y = polygon->vertices[2].position.y;
    packet.positions[3].x = polygon->vertices[3].position.x;
    packet.positions[3].y = polygon->vertices[3].position.y;
    if (triangle != 0) { count = 3; packet.count = 3; }
    for (i = 0; i < 4; i++) {
        packet.positions[i].x = polygon->vertices[i].position.x;
        packet.positions[i].y = polygon->vertices[i].position.y;
        packet.colors[i] = polygon->vertices[i].color;
        packet.colors[i].a = (u8)(s32)(0.003921569f * (f32)(polygon->alpha * packet.colors[i].a));
    }
    if (polygon->texture != 0) {
        frame = polygon->frame;
        if (polygon->texture->count <= (u32)frame) frame = (s16)(polygon->texture->count - 1);
        fn_80299040(polygon->texture); fn_80298FE4(frame);
        textured = 1;
        clampScroll(&polygon->scrollU); clampScroll(&polygon->scrollV);
        packet.uv[0].u = polygon->scrollU + 1; packet.uv[0].v = 1 - polygon->scrollV;
        packet.uv[1].u = polygon->scrollU + 254; packet.uv[1].v = 1 - polygon->scrollV;
        packet.uv[2].u = polygon->scrollU + 254; packet.uv[2].v = 254 - polygon->scrollV;
        packet.uv[3].u = polygon->scrollU + 1; packet.uv[3].v = 254 - polygon->scrollV;
    } else {
        textured = 0;
        /* [V] 801CCF60/801CD090 bypass frame and UV use when r5 != 1. */
        frame = 0;
    }
    depth = priorityToDepth(depth);
    drawSubmitQuadStrip(&packet, count, textured, polygon->texture, frame, custom == 1 ? flags : 0, depth);
}

/* NON_MATCHING: effDrawScreenQuadAtPoints - pass 1: typed projection/color loops and ordinary literals differ. Nonzero flag semantics, frame reset and both texture formats reviewed. */
void effDrawScreenQuadAtPoints(effQuadStyle *quad, effScreenPoint *points, u32 flags, f32 depth)
{
    effColor colors[4];
    effTexCoord uv[4];
    effVector positions[4];
    effWorldPacket packet;
    effScreenPacket input;
    s16 frame = 0;
    u32 format;
    s32 i;
    u8 alpha;
    input.positions = points; input.colors = colors; input.uv = uv; input.count = 4;
    for (i = 0; i < 4; i++) {
        alpha = i == 0 || i == 3 ? quad->leftColor.a : quad->rightColor.a;
        if (quad->fadeTop == 1 && (i == 0 || i == 1)) alpha = 0;
        input.colors[i].a = alpha;
        if (quad->colored != 0) {
            if (i == 0 || i == 3) {
                input.colors[i].r = quad->leftColor.r; input.colors[i].g = quad->leftColor.g; input.colors[i].b = quad->leftColor.b;
            } else {
                input.colors[i].r = quad->rightColor.r; input.colors[i].g = quad->rightColor.g; input.colors[i].b = quad->rightColor.b;
            }
        } else input.colors[i].b = input.colors[i].g = input.colors[i].r = 255;
        if (quad->premultiply != 0) scaleColor(&input.colors[i], 0.003921569f * (f32)alpha);
    }
    if (quad->texture != 0) {
        clampScroll(&quad->scrollU); clampScroll(&quad->scrollV);
        input.uv[0].u = quad->uLeft + quad->scrollU; input.uv[0].v = quad->vTop - quad->scrollV;
        input.uv[1].u = quad->uRight + quad->scrollU; input.uv[1].v = quad->vTop - quad->scrollV;
        input.uv[2].u = quad->uRight + quad->scrollU; input.uv[2].v = quad->vBottom - quad->scrollV;
        input.uv[3].u = quad->uLeft + quad->scrollU; input.uv[3].v = quad->vBottom - quad->scrollV;
        frame = quad->frame;
        if (quad->texture->count <= (u32)frame) frame = 0;
        fn_80299040(quad->texture); fn_80298FE4(frame);
        format = 0x80000060;
    } else format = 0x60;
    packet.positions = positions; packet.colors = colors;
    packet.uv = format & 0x80000000 ? uv : 0; packet.count = 4;
    for (i = 0; i < 4; i++) unprojectScreenPointAtDepth(&positions[i], points[i].x, points[i].y, depth);
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); njUnitMatrix(0);
    drawSubmitPolygonStreams(&packet, 4, format, flags, quad->texture, frame);
    njPopMatrixEx();
}

/* NON_MATCHING: effDrawQuadAtPoints - Typed packet accesses are restored; color-loop scheduling, stack layout and draw dispatch still differ. */
void effDrawQuadAtPoints(effQuadStyle *quad, effVector *points, u32 flags, s32 custom)
{
    effColor colors[4];
    effTexCoord uv[4];
    effWorldPacket packet;
    s16 frame;
    s32 i;
    u8 alpha;
    u32 drawFlags = 0x84000;
    packet.positions = points; packet.colors = colors; packet.uv = uv; packet.count = 4;
    for (i = 0; i < 4; i++) {
        alpha = i == 0 || i == 3 ? quad->leftColor.a : quad->rightColor.a;
        if (quad->fadeTop == 1 && (i == 0 || i == 1)) alpha = 0;
        packet.colors[i].a = alpha;
        if (quad->colored == 1) {
            if (i == 0 || i == 3) {
                packet.colors[i].r = quad->leftColor.r; packet.colors[i].g = quad->leftColor.g; packet.colors[i].b = quad->leftColor.b;
            } else {
                packet.colors[i].r = quad->rightColor.r; packet.colors[i].g = quad->rightColor.g; packet.colors[i].b = quad->rightColor.b;
            }
        } else packet.colors[i].b = packet.colors[i].g = packet.colors[i].r = 255;
        if (quad->premultiply == 1) scaleColor(&packet.colors[i], 0.003921569f * (f32)alpha);
    }
    if (quad->texture != 0) {
        frame = quad->frame;
        if (quad->texture->count <= (u32)frame) frame = (s16)(quad->texture->count - 1);
        fn_80299040(quad->texture); fn_80298FE4(frame);
        clampScroll(&quad->scrollU); clampScroll(&quad->scrollV);
        packet.uv[0].u = quad->uLeft + quad->scrollU; packet.uv[0].v = quad->vTop - quad->scrollV;
        packet.uv[1].u = quad->uRight + quad->scrollU; packet.uv[1].v = quad->vTop - quad->scrollV;
        packet.uv[2].u = quad->uRight + quad->scrollU; packet.uv[2].v = quad->vBottom - quad->scrollV;
        packet.uv[3].u = quad->uLeft + quad->scrollU; packet.uv[3].v = quad->vBottom - quad->scrollV;
    } else {
        /* [V] 80035628 overwrites r4 before reading it; the inherited frame
         * is dead in drawQuadFromArraysWithFlags's untextured branch. */
        frame = 0;
    }
    if (custom == 1) drawFlags = flags | 0x80000;
    drawQuadFromArraysWithFlags(quad->texture, frame, &packet, quad->texture != 0, drawFlags);
}

/* NON_MATCHING: effDrawTexturedSpriteStrip - pass 1: two negative-coordinate forms tried; ordinary literal relocations and packet scheduling differ. Texture-null, signed frame and color paths reviewed. */
void effDrawTexturedSpriteStrip(effSprite *sprite, const effVector *position, const effAngles *rotation, u32 flags)
{
    effTexturedVertex vertices[4];
    effColor color;
    s16 frame;
    f32 width = 0.5f * sprite->width;
    f32 height = 0.5f * sprite->height;
    color.a = sprite->color.a;
    if (sprite->colored != 0) {
        color.r = sprite->color.r; color.g = sprite->color.g; color.b = sprite->color.b;
    } else color.b = color.g = color.r = 255;
    if (sprite->premultiply != 0) scaleColor(&color, 0.003921569f * (f32)sprite->color.a);
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
    njTranslateEx(position); njRotateEx(rotation, 1);
    if (sprite->texture != 0) {
        frame = sprite->frame;
        if (sprite->texture->count <= (u32)frame) frame = (s16)(sprite->texture->count - 1);
        fn_80299040(sprite->texture); fn_80298FE4(frame);
        vertices[0].position.x = width * -1.0f; vertices[0].position.y = height;
        vertices[1].position.x = width * -1.0f; vertices[1].position.y = height * -1.0f;
        vertices[2].position.x = width; vertices[2].position.y = height;
        vertices[3].position.x = width; vertices[3].position.y = height * -1.0f;
        vertices[0].position.z = vertices[1].position.z = vertices[2].position.z = vertices[3].position.z = 0.0f;
        vertices[0].u = vertices[1].u = vertices[0].v = vertices[2].v = 0.0f;
        vertices[2].u = vertices[3].u = vertices[1].v = vertices[3].v = 1.0f;
        vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = color;
        drawSubmitTextureStrip3D(sprite->texture, frame, vertices, 4, 1, flags);
    }
    njPopMatrixEx();
}

/* NON_MATCHING: effDrawSpriteQuad - pass 1: ordinary literal relocations and vertex scheduling differ. All five UV orientations, signed scroll clamps and untextured drawing reviewed. */
void effDrawSpriteQuad(effSprite *sprite, const effVector *position, const effAngles *rotation)
{
    effTexturedVertex vertices[4];
    effColoredVertex plain[4];
    effColor color;
    f32 width = 0.5f * sprite->width;
    f32 height = 0.5f * sprite->height;
    f32 u, v;
    s16 frame;
    color.a = sprite->color.a;
    if (sprite->colored == 1) {
        color.r = sprite->color.r; color.g = sprite->color.g; color.b = sprite->color.b;
    } else color.b = color.g = color.r = 255;
    if (sprite->premultiply != 0) scaleColor(&color, 0.003921569f * (f32)sprite->color.a);
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
    njTranslateEx(position); njRotateEx(rotation, 1);
    if (sprite->texture != 0) {
        frame = sprite->frame;
        if (sprite->texture->count <= (u32)frame) frame = (s16)(sprite->texture->count - 1);
        fn_80299040(sprite->texture); fn_80298FE4(frame);
        if (sprite->scrollU == 0 && sprite->scrollV == 0) {
            vertices[0].u = vertices[1].u = vertices[0].v = vertices[2].v = 0.0f;
            vertices[2].u = vertices[3].u = vertices[1].v = vertices[3].v = 1.0f;
        } else {
            if (sprite->scrollU < -256) sprite->scrollU = 255;
            else if (sprite->scrollU > 255) sprite->scrollU = -256;
            if (sprite->scrollV < -256) sprite->scrollV = 255;
            else if (sprite->scrollV > 255) sprite->scrollV = -256;
            u = 0.003921569f * (f32)sprite->scrollU;
            v = 0.003921569f * (f32)-sprite->scrollV;
            vertices[0].u = vertices[1].u = u;
            vertices[2].u = vertices[3].u = 1.0f + u;
            vertices[0].v = vertices[2].v = v;
            vertices[1].v = vertices[3].v = 1.0f + v;
        }
        switch (sprite->orientation) {
        case 1:
            u = vertices[0].u; vertices[0].u = vertices[2].u; vertices[2].u = u;
            u = vertices[3].u; vertices[3].u = vertices[1].u; vertices[1].u = u;
            break;
        case 2:
            v = vertices[0].v; vertices[0].v = vertices[1].v; vertices[1].v = v;
            v = vertices[3].v; vertices[3].v = vertices[2].v; vertices[2].v = v;
            break;
        case 3:
            u = vertices[0].u; v = vertices[0].v;
            vertices[0].u = vertices[1].u; vertices[1].u = vertices[3].u;
            vertices[3].u = vertices[2].u; vertices[2].u = u;
            vertices[0].v = vertices[1].v; vertices[1].v = vertices[3].v;
            vertices[3].v = vertices[2].v; vertices[2].v = v;
            break;
        case 4:
            u = vertices[0].u; vertices[0].u = vertices[3].u; vertices[3].u = u;
            u = vertices[1].u; vertices[1].u = vertices[2].u; vertices[2].u = u;
            v = vertices[0].v; vertices[0].v = vertices[3].v; vertices[3].v = v;
            v = vertices[1].v; vertices[1].v = vertices[2].v; vertices[2].v = v;
            break;
        case 5:
            u = vertices[0].u; v = vertices[0].v;
            vertices[0].u = vertices[2].u; vertices[2].u = vertices[3].u;
            vertices[3].u = vertices[1].u; vertices[1].u = u;
            vertices[0].v = vertices[2].v; vertices[2].v = vertices[3].v;
            vertices[3].v = vertices[1].v; vertices[1].v = v;
            break;
        }
        vertices[0].position.x = vertices[1].position.x = -width;
        vertices[2].position.x = vertices[3].position.x = width;
        vertices[0].position.y = vertices[2].position.y = height;
        vertices[1].position.y = vertices[3].position.y = -height;
        vertices[0].position.z = vertices[1].position.z = vertices[2].position.z = vertices[3].position.z = 0.0f;
        vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = color;
        fn_80296EEC(0, 3, 0); fn_8028A8C0(vertices, 4, 1); fn_80296EEC(1, 3, 1);
    } else {
        plain[0].position.x = plain[1].position.x = -width;
        plain[2].position.x = plain[3].position.x = width;
        plain[0].position.y = plain[2].position.y = height;
        plain[1].position.y = plain[3].position.y = -height;
        plain[0].position.z = plain[1].position.z = plain[2].position.z = plain[3].position.z = 0.0f;
        plain[0].color = plain[1].color = plain[2].color = plain[3].color = color;
        fn_80296EEC(0, 3, 0); fn_8028A418(plain, 4, 1); fn_80296EEC(1, 3, 1);
    }
    njPopMatrixEx();
}

/* NON_MATCHING: effDrawOrientedSprite - Packet construction and switch order are restored; UV scheduling, stack layout and draw dispatch still differ. */
void effDrawOrientedSprite(effSprite *sprite, const effVector *position, const effAngles *rotation,
                   s32 roll, s32 unused, u32 flags, s32 custom)
{
    effVector positions[4];
    effColor colors[4];
    effTexCoord uv[4], saved;
    effWorldPacket packet;
    s16 frame;
    f32 width, height;
    s32 i;
    u32 drawFlags = 0x85000;
    packet.positions = positions; packet.colors = colors; packet.uv = uv; packet.count = 4;
    clampScroll(&sprite->scrollU); clampScroll(&sprite->scrollV);
    width = 0.5f * sprite->width;
    height = 0.5f * sprite->height;
    packet.positions[0].x = -width; packet.positions[0].y = height; packet.positions[0].z = 0.0f;
    packet.positions[1].x = width; packet.positions[1].y = height; packet.positions[1].z = 0.0f;
    packet.positions[2].x = width; packet.positions[2].y = -height; packet.positions[2].z = 0.0f;
    packet.positions[3].x = -width; packet.positions[3].y = -height; packet.positions[3].z = 0.0f;
    packet.uv[0].u = sprite->scrollU; packet.uv[0].v = -sprite->scrollV;
    packet.uv[1].u = sprite->scrollU + 255; packet.uv[1].v = -sprite->scrollV;
    packet.uv[2].u = sprite->scrollU + 255; packet.uv[2].v = 255 - sprite->scrollV;
    packet.uv[3].u = sprite->scrollU; packet.uv[3].v = 255 - sprite->scrollV;
    switch (sprite->orientation) {
    case 1:
        saved = uv[0]; uv[0] = uv[1]; uv[1] = saved;
        saved = uv[3]; uv[3] = uv[2]; uv[2] = saved;
        break;
    case 2:
        saved = uv[0]; uv[0] = uv[3]; uv[3] = saved;
        saved = uv[1]; uv[1] = uv[2]; uv[2] = saved;
        break;
    case 3:
        saved = uv[0]; uv[0] = uv[3]; uv[3] = uv[2]; uv[2] = uv[1]; uv[1] = saved;
        break;
    case 4:
        saved = uv[0]; uv[0] = uv[2]; uv[2] = saved;
        saved = uv[1]; uv[1] = uv[3]; uv[3] = saved;
        break;
    case 5:
        saved = uv[0]; uv[0] = uv[1]; uv[1] = uv[2]; uv[2] = uv[3]; uv[3] = saved;
        break;
    }
    for (i = 0; i < 4; i++) {
        packet.colors[i].a = sprite->color.a;
        if (sprite->colored == 1) {
            packet.colors[i].r = sprite->color.r;
            packet.colors[i].g = sprite->color.g;
            packet.colors[i].b = sprite->color.b;
        } else packet.colors[i].b = packet.colors[i].g = packet.colors[i].r = 255;
        if (sprite->premultiply == 1) {
            packet.colors[i].r = (u8)(s32)(0.003921569f * (f32)(sprite->color.a * packet.colors[i].r));
            packet.colors[i].g = (u8)(s32)(0.003921569f * (f32)(sprite->color.a * packet.colors[i].g));
            packet.colors[i].b = (u8)(s32)(0.003921569f * (f32)(sprite->color.a * packet.colors[i].b));
        }
    }
    if (sprite->texture != 0) {
        frame = sprite->frame;
        if (sprite->texture->count <= (u32)frame) frame = (s16)(sprite->texture->count - 1);
        fn_80299040(sprite->texture); fn_80298FE4(frame);
    } else {
        /* [V] The untextured 80035518 branch never uses its frame input. */
        frame = 0;
    }
    njPushMatrix(0);
    njTranslate(0, position->x, position->y, position->z);
    njRotateZXY(0, rotation->x, rotation->y, roll);
    if (custom == 1) drawFlags = flags | 0x80000;
    drawQuadFromArraysWithFlags(sprite->texture, frame, &packet, sprite->texture != 0, drawFlags);
    fn_80291E18(1);
}

/* NON_MATCHING: spriteDrawBillboard - Packet construction is restored; stack layout, register allocation and draw dispatch still differ. */
void spriteDrawBillboard(effSprite *sprite, const effVector *position, s32 roll, s32 unused,
                   u32 flags, s32 custom)
{
    effVector positions[4];
    effColor colors[4];
    effTexCoord uv[4];
    effWorldPacket packet;
    s16 frame;
    f32 width, height;
    s32 i;
    s32 pitch = lbl_80311970.pitch;
    s32 yaw = lbl_80311970.yaw;
    u32 drawFlags = 0x84000;
    packet.positions = positions; packet.colors = colors; packet.uv = uv; packet.count = 4;
    clampScroll(&sprite->scrollU); clampScroll(&sprite->scrollV);
    width = 0.5f * sprite->width;
    height = 0.5f * sprite->height;
    packet.positions[0].x = -width; packet.positions[0].y = height; packet.positions[0].z = 0.0f;
    packet.positions[1].x = width; packet.positions[1].y = height; packet.positions[1].z = 0.0f;
    packet.positions[2].x = width; packet.positions[2].y = -height; packet.positions[2].z = 0.0f;
    packet.positions[3].x = -width; packet.positions[3].y = -height; packet.positions[3].z = 0.0f;
    packet.uv[0].u = sprite->scrollU; packet.uv[0].v = -sprite->scrollV;
    packet.uv[1].u = sprite->scrollU + 255; packet.uv[1].v = -sprite->scrollV;
    packet.uv[2].u = sprite->scrollU + 255; packet.uv[2].v = 255 - sprite->scrollV;
    packet.uv[3].u = sprite->scrollU; packet.uv[3].v = 255 - sprite->scrollV;
    for (i = 0; i < 4; i++) {
        packet.colors[i].a = sprite->color.a;
        if (sprite->colored == 1) {
            packet.colors[i].r = sprite->color.r;
            packet.colors[i].g = sprite->color.g;
            packet.colors[i].b = sprite->color.b;
        } else packet.colors[i].b = packet.colors[i].g = packet.colors[i].r = 255;
        if (sprite->premultiply == 1) {
            packet.colors[i].r = (u8)(s32)(0.003921569f * (f32)(sprite->color.a * packet.colors[i].r));
            packet.colors[i].g = (u8)(s32)(0.003921569f * (f32)(sprite->color.a * packet.colors[i].g));
            packet.colors[i].b = (u8)(s32)(0.003921569f * (f32)(sprite->color.a * packet.colors[i].b));
        }
    }
    if (sprite->texture != 0) {
        frame = sprite->frame;
        if (sprite->texture->count <= (u32)frame) frame = (s16)(sprite->texture->count - 1);
        fn_80299040(sprite->texture); fn_80298FE4(frame);
    } else {
        /* [V] The untextured 80035518 branch never uses its frame input. */
        frame = 0;
    }
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
    njTranslate(0, position->x, position->y, position->z);
    njRotateZXY(0, pitch, yaw, roll);
    if (custom == 1) drawFlags = flags | 0x80000;
    drawQuadFromArraysWithFlags(sprite->texture, frame, &packet, sprite->texture != 0, drawFlags);
    njPopMatrixEx();
}

