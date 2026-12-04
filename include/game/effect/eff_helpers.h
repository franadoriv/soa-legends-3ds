#ifndef GAME_EFFECT_EFF_HELPERS_H
#define GAME_EFFECT_EFF_HELPERS_H

#include "types.h"
#include "game/task.h"

/* [V] 800A10E8 loads this zero; DOL bytes at 0x80348D70 are 0x00000000. */
extern const f32 lbl_80348D70;

/* [V] Checked 800A1210's lfs relocation and the pool's DOL bytes (0x43360B61). */
extern const f32 lbl_80348DB8;

/* [V] Field widths and layouts checked against 8009E910-800A3680.
 * [I] Descriptive type/field names; historical declarations are unknown. */
typedef struct effVector { f32 x, y, z; } effVector;
typedef struct effAngles { s32 x, y, z; } effAngles;
typedef struct effMatrix { f32 values[16]; } effMatrix;
typedef struct effColor { u8 a, r, g, b; } effColor;
typedef struct effTexCoord { s16 u, v; } effTexCoord;
typedef struct effScreenPoint { f32 x, y; } effScreenPoint;
typedef struct effTextureList { u32 entries; u32 count; } effTextureList;
typedef struct effParameterWords { u32 count; u32 values[1]; } effParameterWords;
typedef struct effMotion {
    u8 unknown[8];
    u16 channels;
    u16 flags;
} effMotion;
typedef struct effMaterialChunk { s16 kind; u16 halfwordCount; u32 colors[3]; } effMaterialChunk;
typedef struct effChunkMesh { u32 vertexChunks; void *commands; } effChunkMesh;
typedef struct effModelNode effModelNode;
struct effModelNode {
    u32 flags;
    effChunkMesh *mesh;
    effVector position;
    effAngles rotation;
    effVector scale;
    effModelNode *child;
    effModelNode *sibling;
};
typedef struct effModel { u32 unknown[2]; effModelNode root; } effModel;
typedef struct effConfig {
    u8 unknown[0x10];
    effParameterWords *parameters;
    u8 unknown14[0xC];
    effTextureList *texture;
    char name[0x14];
} effConfig;
typedef struct effWork effWork;
typedef struct effContext {
    u32 unknown;
    UnkTask *task;
    effWork *child;
    u8 unknownC[0x16C];
    s32 mode;
    u32 target;
    u32 node;
    effVector position;
    effAngles rotation;
} effContext;
struct effWork {
    u8 unknown[0x38];
    effVector position;
    effAngles rotation;
    effVector scale;
    u8 unknown5C[0xC];
    effAngles baseRotation;
    u8 unknown74[0x40];
    effVector localPosition;
    effAngles localRotation;
    u8 unknownCC[0x18];
    effModel *model;
    effMotion *motion;
    u32 unknownEC;
    effMotion *blendMotion;
    u8 unknownF4[0xC];
    effTextureList *texture;
    effVector offset;
    effAngles offsetRotation;
    u8 unknown11C[0xC];
    effVector basePosition;
    u8 unknown134[0x38];
    s16 localTransform;
    u8 unknown16E[0x1E];
    f32 frame;
    u8 unknown190[0xC];
    s32 blendDisabled;
    f32 blendFrame;
    f32 blendWeight;
    u8 unknown1A8[0x20];
    effConfig *config;
    u8 unknown1CC[0xC];
    effContext *parent;
    s32 idOffset;
    u8 unknown1E0[0x2C];
    effAngles worldRotation;
    u8 unknown218[0x34];
    effVector worldPosition;
    u8 unknown258[8];
    UnkTask *linkedTask;
    u8 unknown264[8];
    u8 controlled;
    u8 unknown26D[3];
};
typedef struct effBlendFactors {
    u8 unknown[0x1C];
    s32 source;
    s32 destination;
} effBlendFactors;
typedef struct effQuadStyle {
    u8 unknown[8];
    s16 frame, uLeft, uRight, vTop, vBottom;
    u16 fadeTop;
    s32 premultiply;
    s32 colored;
    effColor leftColor, rightColor;
    s16 scrollU, scrollV;
    effTextureList *texture;
} effQuadStyle;
typedef struct effSprite {
    f32 width, height;
    s16 frame;
    u16 orientation;
    s32 premultiply;
    s32 colored;
    effColor color;
    s16 scrollU, scrollV;
    effTextureList *texture;
} effSprite;
typedef struct effScreenVertex { effScreenPoint position; effColor color; } effScreenVertex;
typedef struct effScreenPolygon {
    u8 unknown[8];
    s16 frame;
    u8 alpha, unknownB;
    effScreenVertex vertices[4];
    s16 scrollU, scrollV;
    effTextureList *texture;
} effScreenPolygon;
typedef struct effTransformOutput { effVector *position; effAngles *rotation; } effTransformOutput;
typedef struct effScreenPacket { effScreenPoint *positions; effColor *colors; effTexCoord *uv; s32 count; } effScreenPacket;
typedef struct effWorldPacket { effVector *positions; effColor *colors; effTexCoord *uv; s32 count; } effWorldPacket;
typedef struct effTexturedVertex { effVector position; f32 u, v; effColor color; } effTexturedVertex;
typedef struct effColoredVertex { effVector position; effColor color; } effColoredVertex;

typedef char effWorkSize[(sizeof(effWork) == 0x270) ? 1 : -1];
typedef char effContextSize[(sizeof(effContext) == 0x19C) ? 1 : -1];
typedef char effModelNodeSize[(sizeof(effModelNode) == 0x34) ? 1 : -1];
typedef char effSpriteSize[(sizeof(effSprite) == 0x20) ? 1 : -1];
typedef char effQuadStyleSize[(sizeof(effQuadStyle) == 0x2C) ? 1 : -1];
typedef char effScreenPolygonSize[(sizeof(effScreenPolygon) == 0x44) ? 1 : -1];

void setBlendModeFactors(effBlendFactors *, s32, u8 *);
effModelNode *effFindNodeTransformByIndex(effModelNode *, u32, u32, effTransformOutput *);
effModelNode *nodeFindByMaterialColorGetTransform(effModelNode *, u32, u32, effTransformOutput *);
effModelNode *effGetNodeTransform(effWork *, u32, effVector *, effAngles *);
/* [V] FDA0 preserves the nested call's r3 across restoring its saved
 * transforms. Callers at 8015CC64 and 8015D014 consume that node pointer. */
effModelNode *effGetNodeTransformWithOffset(effWork *, u32, effVector *, effAngles *, const effVector *, const effAngles *, u32);
void attachWorkToTargetNode(effWork *);
f32 calcPowerEaseFactor(s32, s32, u32, f32);
void effUpdateWorldTransformAndMatrix(effWork *, effMatrix *);
void updateWorkWorldTransform(effWork *);
/* [V] The third argument of 10A8 is forwarded by callers but unused here. */
s32 effGetTextureFrameDuration(u32 *, s32, s32);
s32 effGetTextureFrameId(u32 *, s32, s32);
void vecExtendFromOrigin(effVector *, const effVector *, f32);
void calcCirclePointXZ(effVector *, const effVector *, s32, f32);
void vecRotateXZAroundPoint(effVector *, const effVector *, s32);
void effMatrixToAnglesYXZ(const effMatrix *, effAngles *);
void effMatrixToAnglesZYX(const effMatrix *, effAngles *);
/* [V] 1948's callers pass position in r3 and destination angles in r4;
 * the position is unused and none consumes the incidental r3 on return. */
void effCopyCameraAnglesMasked(const effVector *, effAngles *, u8);
void vecCalcDirectionAnglesMasked(const effVector *, const effVector *, effAngles *, s8, u8);
u32 *effGetParameterWord(effWork *, u32);
s32 effCountTextureFrameEntries(effWork *, u32);
effTextureList *eff_getTexture(effWork *);
void effDrawScreenPolygon(effScreenPolygon *, s32, u32, s32, f32);
void effDrawScreenQuadAtPoints(effQuadStyle *, effScreenPoint *, u32, f32);
void effDrawQuadAtPoints(effQuadStyle *, effVector *, u32, s32);
void effDrawTexturedSpriteStrip(effSprite *, const effVector *, const effAngles *, u32);
void effDrawSpriteQuad(effSprite *, const effVector *, const effAngles *);
void effDrawOrientedSprite(effSprite *, const effVector *, const effAngles *, s32, s32, u32, s32);
void spriteDrawBillboard(effSprite *, const effVector *, s32, s32, u32, s32);
s32 effGetParentTaskStateIndex(const effWork *);
void effResetAttachmentCache(void);

#endif
