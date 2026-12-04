#ifndef GAME_FIELD_FLD_MANSHIP_H
#define GAME_FIELD_FLD_MANSHIP_H

#include "game/task.h"

/* [V] Accesses, indexed option words and saved 0x70-byte extent checked in
 * 800F8A50-800FF218. [I] Original declarations and unused fields remain open. */
typedef struct fldManshipVector { f32 x,y,z; } fldManshipVector;
typedef struct fldManshipAngles { s32 x,y,z; } fldManshipAngles;
typedef union fldManshipParameters {
    struct {
        u32 count,unk4,unk8,unkC,priority,unk14,unk18,unk1C,unk20;
        s32 routeMode;
        u32 maxSpeedHundredths,turnRateHundredthsDegrees,bankScale;
        s32 bankMode;
        u32 routePointCount;
        s32 routeCoordinates[3];
    } fields;
    u32 words[1]; /* [I] Variable-length option stream, indexed in words. */
} fldManshipParameters;
typedef struct fldManshipTextureReferenceView { u8 unk0[0xC]; u32 *storage; } fldManshipTextureReferenceView;
typedef struct fldManshipTextureEntryView { u8 unk0[8]; fldManshipTextureReferenceView *textureReference; } fldManshipTextureEntryView;
typedef struct fldManshipTextureList { fldManshipTextureEntryView *entries; u32 textureCount; } fldManshipTextureList;
typedef struct fldManshipMotionTable { s32 count; void *entries[1]; } fldManshipMotionTable;
typedef struct fldManshipMapRecord {
    u32 unk0,actorId;
    u8 unk8[8];
    fldManshipParameters *parameters;
    u8 unk14[8];
    fldManshipMotionTable *motionTable;
    fldManshipTextureList *eventTextures;
    u8 unk24[0x30];
    f32 initialYawDegrees;
} fldManshipMapRecord;
/* [V] Remaining placeholder field names below give their containing work's absolute offsets. */
typedef struct fldManshipRouteState {
    s8 resourcesInitialized;
    u8 unk1ED[0xF];
    s16 unk1FC,proximityOptionIndex,pursuitSoundTimer,eventMarkerTimer;
    u8 unk204[8];
    s32 previousYaw;
    s32 routePointIndex;
    s32 routeReversed;
    u32 stopListBaseIndex;
    u8 movementState;
    u8 unk21D[0xF];
    fldManshipAngles savedRotation;
    u32 unk238;
    fldManshipVector savedPosition;
    u32 unk248;
    fldManshipVector velocity;
    f32 unk258;
} fldManshipRouteState;
typedef struct fldManshipCellUnloadState { s32 unloadRequested; } fldManshipCellUnloadState;
typedef struct fldManshipWork {
    u8 unk0[8];
    u32 depthFadeMode;
    f32 depthFadeStart,depthFadeEnd;
    u8 unk14[0x18];
    u32 visible;
    u8 unk30[8];
    fldManshipVector position;
    fldManshipAngles rotation;
    u8 unk50[0x9C];
    void *secondaryMotion;
    u8 unkF0[0x10];
    fldManshipTextureList *textureList;
    u8 unk104[0x72];
    u16 flags;
    u8 unk178[2];
    u16 id;
    u8 unk17C[0x40];
    void *collider;
    u8 unk1C0[8];
    fldManshipMapRecord *mapRecord;
    u8 unk1CC[0x20];
    fldManshipRouteState state;
    fldManshipRouteState *savedState;
    fldManshipCellUnloadState *cellUnloadState;
} fldManshipWork;

#ifdef __MWERKS__
typedef char fldManshipRouteStateSize[sizeof(fldManshipRouteState)==0x70 ? 1 : -1];
typedef char fldManshipWorkSize[sizeof(fldManshipWork)==0x264 ? 1 : -1];
#endif

void fldManshipF(UnkTask *);
void fldManshipE(UnkTask *);
void fldManshipD(UnkTask *);
void fldManshipC(UnkTask *);
void fldManshipB(UnkTask *);
void fldManshipA(UnkTask *);
s32 fldManshipAdvanceRouteAndCheckStop(fldManshipWork *);
void fldManshipAlignToRoutePoint(fldManshipWork *);
void fldManshipMoveTowardPlayer(fldManshipWork *);
void fldManshipMoveTowardRoutePoint(fldManshipWork *);
void fldUpdatePriorityMinDistance(s32,f32);

#endif
