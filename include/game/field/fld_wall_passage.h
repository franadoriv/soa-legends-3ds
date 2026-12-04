#ifndef GAME_FIELD_FLD_WALL_PASSAGE_H
#define GAME_FIELD_FLD_WALL_PASSAGE_H

#include "game/task.h"
#include "game/math/math3d.h"

/* [V] Offsets and widths checked in 80108828-80109118 and their direct
 * callees. [I] These are partial layouts; pointer fields are target-sized. */
typedef struct fldWallValueList {
    s32 count;
    u32 values[1]; /* [I] Variable-length argument tail. */
} fldWallValueList;
typedef struct fldWallRecord {
    u8 unk0[4];
    u32 id;
    u8 unk8[8];
    fldWallValueList *parameters;
    u8 unk14[8];
    fldWallValueList *motions;
    u8 unk20[0x24];
    vec3f position;
    u8 unk50[4];
    f32 headingDegrees;
    u8 unk58[0x10];
} fldWallRecord;
typedef struct fldWallRecordList {
    u32 count;
    fldWallRecord *records;
} fldWallRecordList;
typedef struct fldWallGroundContact {
    u8 unk0[0x2A];
    u16 objectId;
    s16 slotIndex, objectIndex;
} fldWallGroundContact;
typedef struct fldWallPassageWork {
    u8 unk0[0x1C];
    f32 visibilityOffset;
    u8 unk20[0x18];
    vec3f position;
    u32 rotationX;
    s32 heading;
    u8 unk4C[0x98];
    void *model, *motion, *secondaryMotion;
    u8 unkF0[0x10];
    void *textureList;
    u8 unk104[0x76];
    u16 objectId;
    u8 unk17C[0x14];
    f32 motionSpeed;
    u8 unk194[0x24];
    fldWallGroundContact *groundContact;
    void *collider;
    u8 unk1C0[8];
    fldWallRecord *record;
    fldWallRecordList *recordList;
    u8 unk1D0[0x8C];
    fldWallRecord *exitRecord;
} fldWallPassageWork;
typedef struct fldWallColliderHit {
    u8 unk0[8];
    u32 objectId;
} fldWallColliderHit;
typedef struct fldWallSceneView {
    s32 previousSceneNumber;
    u8 unk4[4];
    u8 scenePart;
} fldWallSceneView;

void wallmot(UnkTask *);
void walluv(UnkTask *);
void hikaritubu(UnkTask *);
void housi(UnkTask *);
void kyoriA(UnkTask *);
void salout(UnkTask *);
void salexit(UnkTask *);
void salenter(UnkTask *);
void stage0122(UnkTask *);

#endif
