#ifndef GAME_MODEL_MLD_GROUP_H
#define GAME_MODEL_MLD_GROUP_H

#include "game/task.h"
#include "game/file.h"

/* [V] Layouts checked against all loads/stores in 80109118-8010B258.
 * [I] Field names describe their uses, not recovered source declarations. */
typedef struct mldVector { f32 x, y, z; } mldVector;
typedef struct mldAngles { s32 x, y, z; } mldAngles;
typedef union mldRotation {
    mldVector f;
    mldAngles i;
} mldRotation;
typedef union mldParameterValue { s32 s; u32 u; f32 f; } mldParameterValue;
typedef struct mldParameters {
    s32 count;
    mldParameterValue value[7];
} mldParameters;
typedef struct mldMotion {
    void *data;
    u32 frames;
    u16 components, format;
} mldMotion;
typedef struct mldTextureList {
    struct { u32 unknown[2]; void *data; } *items;
    u32 count;
} mldTextureList;
typedef struct mldEntry {
    u32 index, id;
    u8 reserved08[8];
    mldParameters *parameters;
    u32 reserved14;
    struct { u32 count, firstResource; } *auxiliaryResources;
    u32 reserved1C;
    mldTextureList *textures;
    char name[0x14];
    UnkTask *task;
    u8 reserved3C[0x2C];
} mldEntry;
typedef struct mldGroup {
    u32 count;
    mldEntry *entries;
} mldGroup;
typedef struct mldGroupRecord {
    s32 id;
    mldGroup *group;
    fioLoadHandle *file;
    char name[0x20];
    s32 externallyOwned;
    struct mldGroupRecord *next;
} mldGroupRecord;
typedef struct mldEntrySearchResult {
    mldGroup *group;
    mldEntry *entry;
    UnkTask *task;
} mldEntrySearchResult;
typedef struct mldLoadResult {
    char *name;
    mldGroup *group;
    u32 size;
} mldLoadResult;
typedef struct mldColliderView {
    u8 reserved00[0x18];
    mldVector *position;
    u32 reserved1C;
    mldRotation *rotation;
    mldVector *positionOffset;
    mldAngles *rotationOffset;
} mldColliderView;
typedef struct mldParentBinding {
    u8 reserved00[0x178];
    s32 mode;
    u32 target, transform;
} mldParentBinding;
typedef struct mldActorWork {
    u8 reserved00[0x38];
    mldVector position;
    mldRotation rotation;
    mldVector scale;
    u8 reserved5C[0x58];
    mldVector positionOffset;
    mldAngles rotationOffset;
    u8 reservedCC[0x1C];
    mldMotion *motion;
    u8 reservedEC[0x14];
    mldTextureList *textures;
    u8 reserved104[0x6C];
    s16 state170, defaultMotionIndex;
    u16 reserved174, flags, reserved178, id;
    u8 reserved17C[0x10];
    f32 frame, speed;
    u32 reserved194, wrapped;
    u8 reserved19C[0x20];
    mldColliderView *collision;
    u8 reserved1C0[8];
    mldEntry *resource;
    u8 reserved1CC[0xC];
    mldParentBinding *parent;
    u8 reserved1DC[0x30];
    mldRotation baseRotation;
    u8 reserved218[0x34];
    mldVector basePosition;
} mldActorWork;
typedef struct fldMoonQuadData {
    mldTextureList *textures;
    f32 vertices[12];
    u32 colors[4];
    s16 texcoords[8];
    f32 *vertexData;
    u32 *colorData;
    s16 *texcoordData;
    u32 count;
    mldVector position;
    mldAngles rotation;
    mldVector scale;
} fldMoonQuadData;
typedef struct fldMoonDrawState {
    u32 flags, color, unknown8;
    f32 values[4];
    s32 mode, blend;
    u32 unknown24;
} fldMoonDrawState;
typedef struct mldEntryIndex {
    mldEntry **entries;
    u32 reserved;
} mldEntryIndex;

#ifdef __MWERKS__
typedef char mldEntrySize[sizeof(mldEntry) == 0x68 ? 1 : -1];
typedef char mldGroupRecordSize[sizeof(mldGroupRecord) == 0x34 ? 1 : -1];
typedef char mldActorWorkSize[sizeof(mldActorWork) == 0x258 ? 1 : -1];
typedef char fldMoonQuadDataSize[sizeof(fldMoonQuadData) == 0x88 ? 1 : -1];
typedef char fldMoonDrawStateSize[sizeof(fldMoonDrawState) == 0x28 ? 1 : -1];
#endif

void mldUnregisterGroupOrId(s32, mldGroup *);
mldEntry *mldFindEntryByIdCached(u16, mldGroup **);
mldEntry *mldFindEntryByIdCachedAlt(u16, mldGroup **);
s32 mldRegisterGroupById(s32, mldGroup *);
mldGroupRecord *mldFindGroupRecordByBaseName(char *);
s32 mldFindGroupEntryById(u32, mldGroup *, mldEntrySearchResult *);
UnkTask *mldFindTaskById(u32);
void mldUnregisterGroup(mldGroup *);
void mldUnregisterGroupAlt(mldGroup *);
mldGroupRecord *mldRegisterGroupRecord(s32, s32, mldGroup *, char *);
mldGroupRecord *mldRegisterBorrowedGroup(s32, mldGroup *, char *);
mldGroupRecord *mldRegisterOwnedGroup(s32, mldGroup *, char *);
void mldReleaseAllGroupRecords(void);
void mldInitGroupRecords(void);
void mldUnloadGroupByName(char *);
void mldReleaseGroup(mldGroup *);
mldGroup *mldTakeLoadedGroup(fioLoadHandle *);
void mldOnGroupFileLoaded(u32, mldLoadResult *);
fioLoadHandle *mldRequestGroupLoad(char *, u16);
mldGroup *mldInitLoadedGroup(mldGroup *, char *, u16);
mldGroup *mldLoadAndRegister(char *, u16);
void mldFreeEntryIdIndex(void);
void mldBuildEntryIdIndex(void);
UnkTask *mldLookupTaskById(u32);
mldEntry *mldLookupEntryById(u32);
mldEntry *mldIndexEntryById(mldEntry *);
s32 fldGetMapNameCount(void);
void mldCreateEntryTasks(mldGroup *);
s32 modifiCopyMotionState(UnkTask *, mldActorWork *);
void modifi2(UnkTask *);
void modifi(UnkTask *);
void fldMoon2(UnkTask *);
s32 motscptColCopyMotionAndBaseTransform(UnkTask *, mldActorWork *);
s32 motscptCopyMotionState(UnkTask *, mldActorWork *);
void motscptSyncCollisionTransform(mldActorWork *);
void motscptCol(UnkTask *);
void motscpt(UnkTask *);
/* [V] The callback table at 802E2888 refers to this task wrapper. It
 * forwards r3 to motscpt; neither the task dispatch nor motscpt has a
 * return-value contract. */
void doorwall(UnkTask *);

#endif
