#ifndef GAME_FIELD_FLD_OBJECT_ACTIONS_H
#define GAME_FIELD_FLD_OBJECT_ACTIONS_H

#include "game/task.h"

/* [V] Offsets/access widths checked in 8010D8C0-8010DEE8.
 * [I] Partial declarations retain unknown names and unused fields. */
typedef struct fldMultipleVector { f32 x,y,z; } fldMultipleVector;
typedef struct fldMultipleAngles { s32 x,y,z; } fldMultipleAngles;
typedef struct fldMultipleParameters {
    u8 unk0[0x2C];
    u32 radiusTenths,heightOffsetTenths,movementLagScale66ths;
} fldMultipleParameters;
typedef struct fldMultipleMapRecord {
    u8 unk0[0x10];
    fldMultipleParameters *parameters;
} fldMultipleMapRecord;
typedef struct fldMultipleWork {
    u8 unk0[0x38];
    fldMultipleVector position;
    fldMultipleAngles angles;
    u8 unk50[0x70];
    fldMultipleAngles rotationOffset;
    u8 unkCC[0x34];
    void *textureList;
    u8 unk104[0x6C];
    s16 state,statePhase;
    u8 unk174[0x54];
    fldMultipleMapRecord *mapRecord;
    u8 unk1CC[0x40];
    s32 smoothedYawOffset,radiusTenths,heightOffsetTenths;
    u8 unk218[0x24];
    fldMultipleVector previousPlayerPosition;
    u32 unk248;
    fldMultipleVector smoothedMovementLag;
    f32 movementLagScale;
} fldMultipleWork;

#ifdef __MWERKS__
typedef char fldMultipleWorkSize[sizeof(fldMultipleWork)==0x25C ? 1 : -1];
#endif

void fldMultiple(UnkTask *);
void objDefaultAct(UnkTask *);
void objPeopleAct(UnkTask *);

#endif
