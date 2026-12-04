#ifndef GAME_FIELD_MAP_SCENE_H
#define GAME_FIELD_MAP_SCENE_H

#include "types.h"
#include "game/task.h"

/* [V] Layouts describe the lwz/lhz/lbz/lfs accesses in 800FF218-80101E64.
 * Uninterpreted ranges are padding, not recovered historical declarations. */
typedef struct MapVector { f32 x, y, z; } MapVector;
typedef struct MapAngles { s32 x, y, z; } MapAngles;
typedef struct MapValues { s32 count; u32 words[8]; } MapValues;
typedef struct MapMotion { u32 dataAddress; u32 frames; } MapMotion;
typedef struct MapMotionTable { u32 count; MapMotion *first; } MapMotionTable;
typedef struct MapCollider {
    u8 pad0[0x24];
    MapVector *position;
    MapAngles *rotation;
} MapCollider;
typedef struct MapGroundContact {
    u8 pad0[0x28];
    u16 slotId;
    u16 objectId;
    s16 slotIndex;
    s16 objectIndex;
} MapGroundContact;
typedef struct MapRecord MapRecord;
typedef struct MapFile { u32 count; MapRecord *records; } MapFile;
struct MapRecord {
    u32 index;
    u32 id;
    u8 pad8[8];
    MapValues *values;
    u8 pad14[8];
    MapMotionTable *motions;
    u8 pad20[4];
    char name[16];
    u32 visibilityGeneration;
    UnkTask *task;
    s8 claimed;
    u8 pad3D[7];
    MapVector position;
    MapVector rotation;
    MapVector scale;
};
typedef struct MapWork {
    u8 pad0[4];
    u32 unk4;
    u8 pad8[0x24];
    u32 unk2C;
    u8 pad30[8];
    f32 positionX, positionY, positionZ;
    s32 rotationX, rotationY, rotationZ;
    f32 scaleX, scaleY, scaleZ;
    u8 pad5C[0x58];
    MapVector position;
    MapAngles rotation;
    u8 padCC[0x18];
    void *model;
    MapMotion *motion;
    u8 padEC[0x14];
    void *textureList;
    u8 pad104[0x68];
    s16 unk16C, unk16E;
    u8 pad170[6];
    u16 unk176;
    s16 recordIndex, objectId;
    u32 sourceObjectId;
    u8 pad180[0xC];
    f32 motionFrame;
    u8 pad190[0x28];
    MapGroundContact *groundContact;
    MapCollider *collider;
    u8 pad1C0[8];
    MapRecord *record;
    MapFile *file;
} MapWork;
typedef struct MapScene {
    s32 previous;
    s32 number;
    u8 part;
    u8 pad9[3];
    MapFile *file;
    MapFile *extra;
} MapScene;
typedef struct MapDrawRequest {
    u8 parameters[0x1C];
    f32 depth, brightness, alpha;
    s32 kind;
} MapDrawRequest;
/* A renderer descriptor is passed opaquely and copied as exactly 0xC0 bytes. */
typedef struct MapRenderRequest { u8 descriptor[0xC0]; } MapRenderRequest;
typedef struct MapCallbackEntry { char name[16]; UnkTaskCallback callback; } MapCallbackEntry;
typedef struct MapNameEntry { s16 number; s8 part; u8 pad3; const u8 *name; } MapNameEntry;
typedef struct MapInputRepeat { s8 counts[12]; } MapInputRepeat;
typedef union MapFlags {
    u32 words[0x33];
    struct { u8 pad0[0x80]; u32 unk80, unk84, unk88; u8 pad8C[0x3C]; u32 unkC8; } fields;
} MapFlags;
typedef struct MapSystem {
    u8 pad0[6]; u8 part; u8 pad7[0x11]; s8 intro; u8 pad19[0x33]; u8 exit;
} MapSystem;
typedef struct MapResource { u32 id; MapFile *file; void *request; } MapResource;

/* [V] Four-byte-pointer target layout checks. */
typedef char MapRecordSize[(sizeof(MapRecord) == 0x68) ? 1 : -1];
typedef char MapWorkSize[(sizeof(MapWork) == 0x1D0) ? 1 : -1];
typedef char MapDrawRequestSize[(sizeof(MapDrawRequest) == 0x2C) ? 1 : -1];

void mapFlushDrawRequests(void);
void mapEnqueueDrawRequest(const void *, s32, f32, f32, f32);
void mapEnqueueRenderRequest(const MapRenderRequest *);
s32 mapGetRumbleControllerPort(void);
s32 mapTryScheduleCallback(void (*)(s32), s32);
void mapRunPendingCallbackOnce(void);
void partyRemoveMemberAndEquipment(s32);
void partyOutMember(s32);
void partyJoinMember(s32);
void mapOpenSaveMenu(void);
void mapRestorePlayerPose(void);
void mapSavePlayerPose(void);
void mapRequestExitToTitle(void);
void mapRequestFixedWarp(void);
s32 mapUpdateSceneSelector(void);
void mapSetGroundObjectIds(u32, u32);
void mapParsePendingWarpName(MapScene *);
void mapPrepareWarpByName(char *);
void mapRequestWarpByName(char *);
void mapRequestWarpSavingPlayerPose(char *);
s32 mapIsModelFileLoaded(char *);
void mapUnloadModelFile(char *);
void *mapRequestModelFile(char *);
void mapParseWarpName(MapScene *, char *);
MapRecord *mapFindRecordById(MapFile *, u16);
MapRecord *mapFileFindRecordByIndex(MapFile *, u16);
void *mapFindOrAllocPersistentData(u32, u32);
s32 mapUpdateObjectVisibility(MapWork *);
void fogSetRange(f32, f32);
void fogSetColor(u32);
void mapSetFogEnabled(s32);
void mapSetEnvironmentEnabled(s32);
void mod2p(UnkTask *);
void mapDrawMod(UnkTask *);
void mapDefaultObjectTask(UnkTask *);
void mapDefaultStageTask(UnkTask *);
void mapReleaseTaskRecordAndCollider(UnkTask *);
UnkTask *mapInitTaskFromRecord(UnkTask *, s32, MapRecord *);
UnkTask *mapCreateTaskFromRecord(UnkTask *, UnkTaskCallback, s32, MapRecord *);
UnkTask *mapConfigureFileRecordTask(UnkTask *, UnkTask *, s32, MapFile *);
UnkTask *mapInitOrCreateFileRecordTask(UnkTask *, s32, MapFile *);
UnkTask *mapCreateFileRecordChildTask(UnkTask *, s32, MapFile *);
s32 mapGetBattleEntryKind(void);
u8 mapGetBattleSoundSampleId(void);
void mapReleaseSceneResources(void);
void mapInitSceneAndLoadScript(void);
void mapInitFieldMode(void);
void mapFinishFieldMode(void);
s32 mapStartSceneLoads(void);
void mapUpdateFieldMode(void);

#endif
