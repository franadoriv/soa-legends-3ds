#include "game/collision/collider_model.h"
#include "game/memory.h"

extern void *memset(void *, s32, u32);
extern f64 __fabs(f64);
extern s32 mldCountChunkVertices(void *);
extern s32 mldCollectUniqueChunkPositions(colliderModelVector3 *, void *, s32);
extern s32 mldCopyChunkPositions(colliderModelVector3 *, void *, s32);
extern s16 *mldFindPolygonChunkInRange(void *, s16, s16);
extern void njPushMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern void njUnitMatrix(void *);
extern void njTranslate(void *, f32, f32, f32);
extern void njRotateXYZ(void *, s32, s32, s32);
extern void njScale(void *, f32, f32, f32);
extern void njCalcPoint(void *, const colliderModelVector3 *, colliderModelVector3 *);
extern void njUnitTransPortion(void *);
extern void njUnitRotPortion(void *);
extern void njPopMatrixEx(void);

void colliderOrderBoxCorners(colliderModelVector3 *corners)
{
    s32 cornerIndex, candidateIndex;
    colliderModelVector3 heightSwap, lowerRightZSwap, lowerLeftZSwap, upperRightZSwap, upperLeftZSwap, lowerXSwap, upperXSwap;
    for (cornerIndex = 0; cornerIndex < 7; cornerIndex++) {
        for (candidateIndex = cornerIndex + 1; candidateIndex < 8; candidateIndex++) {
            if (corners[cornerIndex].y < corners[candidateIndex].y) {
                heightSwap = corners[candidateIndex];
                corners[candidateIndex] = corners[cornerIndex];
                corners[cornerIndex] = heightSwap;
            }
        }
    }
    for (cornerIndex = 0; cornerIndex < 3; cornerIndex++) {
        for (candidateIndex = cornerIndex + 1; candidateIndex < 4; candidateIndex++) {
            if (corners[cornerIndex].x > corners[candidateIndex].x) {
                upperXSwap = corners[candidateIndex];
                corners[candidateIndex] = corners[cornerIndex];
                corners[cornerIndex] = upperXSwap;
            }
        }
    }
    for (cornerIndex = 4; cornerIndex < 7; cornerIndex++) {
        for (candidateIndex = cornerIndex + 1; candidateIndex < 8; candidateIndex++) {
            if (corners[cornerIndex].x > corners[candidateIndex].x) {
                lowerXSwap = corners[candidateIndex];
                corners[candidateIndex] = corners[cornerIndex];
                corners[cornerIndex] = lowerXSwap;
            }
        }
    }
    if (corners[0].z < corners[1].z) {
        upperLeftZSwap = corners[1];
        corners[1] = corners[0];
        corners[0] = upperLeftZSwap;
    }
    if (corners[2].z > corners[3].z) {
        upperRightZSwap = corners[3];
        corners[3] = corners[2];
        corners[2] = upperRightZSwap;
    }
    if (corners[4].z < corners[5].z) {
        lowerLeftZSwap = corners[5];
        corners[5] = corners[4];
        corners[4] = lowerLeftZSwap;
    }
    if (corners[6].z > corners[7].z) {
        lowerRightZSwap = corners[7];
        corners[7] = corners[6];
        corners[6] = lowerRightZSwap;
    }
}

/* NON_MATCHING: colliderBuildFromModelTree - Register allocation and scheduling differ after vertexCount/shapeBytes, pointer lifetime, signed-shift and compiler-option probes; both traversal passes and every record case were reviewed. */
colliderHeaderView *colliderBuildFromModelTree(colliderModelNodeView *root)
{
    colliderModelVector3 corners[9];
    colliderModelVector3 spherePoint, capsuleEndpoint;
    colliderModelNodeView *node;
    colliderChunkModelView *chunkModel;
    colliderHeaderView *collider;
    u8 *shapeCursor;
    u8 *shapeRecord;
    s32 capsuleCount, sphereCount, boxCount;
    u32 shapeBytes;
    s32 vertexCount, cornerIndex;
    u32 shapeKind;
    s16 *materialChunk;

    capsuleCount = 0;
    sphereCount = 0;
    boxCount = 0;
    for (node = root->child; node != 0; node = node->sibling) {
        chunkModel = node->model;
        if (chunkModel != 0) {
            vertexCount = mldCountChunkVertices(chunkModel->vertexChunks);
            if (vertexCount == 24) {
                vertexCount = mldCollectUniqueChunkPositions(corners, chunkModel->vertexChunks, 9);
            }
            if (vertexCount == 8) {
                materialChunk = mldFindPolygonChunkInRange(chunkModel->polygonChunks, 0x11, 0x17);
                shapeKind = materialChunk != 0 ? (u16)(*materialChunk >> 11) & 7 : 0;
                if (shapeKind == 1) {
                    sphereCount++;
                } else if (shapeKind == 2) {
                    capsuleCount++;
                } else {
                    boxCount++;
                }
            }
        }
    }
    shapeBytes = boxCount * (s32)0xC4;
    shapeBytes += capsuleCount * (s32)0x3C;
    shapeBytes += sphereCount * (s32)0x24;
    if (shapeBytes == 0) {
        return 0;
    }
    collider = fn_801E1A74(1, shapeBytes + 0x34);
    if (collider == 0) {
        return 0;
    }
    memset(collider, 0, shapeBytes + 0x34);
    collider->shapeCount = boxCount;
    collider->shapeCount += sphereCount;
    collider->shapeCount += capsuleCount;
    collider->allocationSize = shapeBytes + 0x34;
    shapeCursor = (u8 *)collider + 0x34;

    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njUnitMatrix(0);
    njTranslate(0, root->position.x, root->position.y, root->position.z);
    njRotateXYZ(0, root->rotation[0], root->rotation[1], root->rotation[2]);
    njScale(0, root->scale.x, root->scale.y, root->scale.z);
    for (node = root->child; node != 0; node = node->sibling) {
        chunkModel = node->model;
        if (chunkModel != 0) {
            vertexCount = mldCountChunkVertices(chunkModel->vertexChunks);
            if (vertexCount == 8) {
                mldCopyChunkPositions(corners, chunkModel->vertexChunks, 8);
            } else if (vertexCount == 24) {
                vertexCount = mldCollectUniqueChunkPositions(corners, chunkModel->vertexChunks, 9);
            }
            if (vertexCount == 8) {
                colliderOrderBoxCorners(corners);
                materialChunk = mldFindPolygonChunkInRange(chunkModel->polygonChunks, 0x11, 0x17);
                shapeKind = materialChunk != 0 ? (u16)(*materialChunk >> 11) & 7 : 0;
                njPushMatrixEx();
                fn_80286EE8();
                fn_8028B498();
                njTranslate(0, node->position.x, node->position.y, node->position.z);
                njRotateXYZ(0, node->rotation[0], node->rotation[1], node->rotation[2]);
                njScale(0, node->scale.x, node->scale.y, node->scale.z);
                if (shapeKind == 1) {
                    shapeRecord = shapeCursor;
                    *(u32 *)shapeCursor = 1;
                    shapeCursor += 0x24;
                    *(f32 *)(shapeRecord + 0x10) = __fabs(corners[3].x - corners[0].x);
                    *(f32 *)(shapeRecord + 0x10) *= 0.5f;
                    spherePoint.x = corners[0].x + *(f32 *)(shapeRecord + 0x10);
                    spherePoint.y = corners[0].y - *(f32 *)(shapeRecord + 0x10);
                    spherePoint.z = corners[0].z - *(f32 *)(shapeRecord + 0x10);
                    njCalcPoint(0, &spherePoint, (colliderModelVector3 *)(shapeRecord + 4));
                    njUnitTransPortion(0);
                    njUnitRotPortion(0);
                    spherePoint.x = *(f32 *)(shapeRecord + 0x10);
                    spherePoint.y = spherePoint.z = 0.0f;
                    njCalcPoint(0, &spherePoint, corners);
                    *(f32 *)(shapeRecord + 0x10) = corners[0].x;
                } else if (shapeKind == 2) {
                    shapeRecord = shapeCursor;
                    *(u32 *)shapeCursor = 2;
                    *(f32 *)(shapeRecord + 0x1C) = __fabs(corners[3].x - corners[0].x);
                    *(f32 *)(shapeRecord + 0x1C) *= 0.5f;
                    capsuleEndpoint.x = corners[0].x + *(f32 *)(shapeRecord + 0x1C);
                    capsuleEndpoint.y = corners[0].y;
                    capsuleEndpoint.z = corners[0].z - *(f32 *)(shapeRecord + 0x1C);
                    shapeCursor += 0x3C;
                    njCalcPoint(0, &capsuleEndpoint, (colliderModelVector3 *)(shapeRecord + 4));
                    capsuleEndpoint.x = corners[4].x + *(f32 *)(shapeRecord + 0x1C);
                    capsuleEndpoint.y = corners[4].y;
                    capsuleEndpoint.z = corners[4].z - *(f32 *)(shapeRecord + 0x1C);
                    njCalcPoint(0, &capsuleEndpoint, (colliderModelVector3 *)(shapeRecord + 0x10));
                } else {
                    shapeRecord = shapeCursor;
                    *(u32 *)shapeCursor = 0;
                    shapeCursor += 0xC4;
                    for (cornerIndex = 0; cornerIndex < 8; cornerIndex++) {
                        njCalcPoint(0, &corners[cornerIndex], (colliderModelVector3 *)(shapeRecord + 4 + cornerIndex * 12));
                    }
                }
                njPopMatrixEx();
            }
        }
    }
    njPopMatrixEx();
    return collider;
}
