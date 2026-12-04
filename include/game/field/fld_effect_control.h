#ifndef GAME_FIELD_FLD_EFFECT_CONTROL_H
#define GAME_FIELD_FLD_EFFECT_CONTROL_H

#include "types.h"
#include "game/task.h"
#include "game/field/fld_utilities.h"

/* [V] Access widths, callback registers and member locations checked against
 * C3D0-CBB8 and collider notification at 80222E00-80223104.
 * [I] Local views and names, not recovered original declarations. */
typedef struct fldDoorSelfCollider fldDoorSelfCollider;
typedef struct fldDoorColliderView fldDoorColliderView;
struct fldDoorColliderView {
    s32 (*acceptCollision)(fldDoorSelfCollider *, fldDoorColliderView *);
    u8 pad4[0xC];
    u16 collisionMask;
    u8 pad12[2];
    s16 collisionFlags;
};

typedef struct fldDoorEventParameters {
    u32 parameterCount;
    u8 pad4[0x24];
    void *eventPayload;
    u32 eventId;
} fldDoorEventParameters;

typedef struct fldSkyEncounterCellTable {
    u32 kind;
    /* [I] Variable-length resource tail; extent supplied by its allocation. */
    u8 packedEncounterCodes[1];
} fldSkyEncounterCellTable;

typedef struct fldControlResourceView {
    u8 pad0[0x10];
    void *data;
} fldControlResourceView;

typedef struct fldControlSoundState {
    s8 volumes[9];
    u8 pad9[3];
    u32 handles[9];
    u8 pad30[0x18];
} fldControlSoundState;

typedef struct fldControlGroundContactView {
    u8 pad0[0x24];
    u16 surfaceFlags;
} fldControlGroundContactView;

typedef struct fldControlActorView {
    u8 pad0[0x38];
    fldVector3 position;
    u8 pad44[0x174];
    fldControlGroundContactView *groundContact;
    fldDoorColliderView *triggerCollider;
    u8 pad1C0[8];
    fldControlResourceView *resource;
    u8 pad1CC[0x90];
    fldControlSoundState *soundState;
} fldControlActorView;

typedef struct fldControlPopupAndSoundStateView {
    s32 remainingFrames[6];
    s32 pickupCount[6];
    s32 textureId[6];
    s32 animationPhase[6];
    /* [V] C518 forms this address as BSS33B0 + 0x60. The splitter
     * labels that continuation separately as BSS3410. Remains external. */
    s32 nearestSoundDistances[9];
} fldControlPopupAndSoundStateView;

typedef struct fldControlSaveView {
    u8 pad0[6];
    s8 sceneVariant;
    u8 pad7[0x24];
    s8 encounterMapVariant;
} fldControlSaveView;

typedef struct fldControlDiagnostics {
    s32 byteOffsets[4];
    char timeout[0x14];
    char invalidVariant[0x28];
} fldControlDiagnostics;

void kdoor1(UnkTask *task);
s32 fldDoorFilterCollision(fldDoorSelfCollider *selfCollider, fldDoorColliderView *otherCollider);
void fldEfcontrol(UnkTask *task);

extern fldControlPopupAndSoundStateView lbl_803033B0;
extern const fldControlDiagnostics lbl_802B0DC8;
extern u8 lbl_80310A1C[];
extern UnkTask *lbl_80346C30;
extern s32 lbl_80346CD0, lbl_80346CD4, lbl_80346CD8;
extern u32 lbl_80346CE4;
extern u16 lbl_80346CE8;
extern s32 lbl_80346D78;
extern s32 lbl_803473A8;
extern u16 lbl_8034740E;
extern void *lbl_80347450;

void fldUpdateMusicVolumesNoop(void);
void fldUpdateSixZoneMusicVolumes(void);
void fldUpdateThreeZoneMusicVolumes(void);
void fldUpdateFishPickupPopups(void);
s32 scptEventRemoveFirstRecord(u32 kind, u32 id);
s32 scptEventTryAddRecord(u32 kind, u32 id, u32 flags, void *argument);
void mapReleaseTaskRecordAndCollider(UnkTask *task);
void fldFlightHudSetCompassMode(s32 id);
void debugPrintf(const char *format, ...);
void sndSetSeqVolumeFade(u32 handle, s8 volume, s16 parameter);
void sndStopHandle(u32 handle);
u32 sndPlaySequence(s32 bank, s8 group, s8 id);
void fn_80290E98(u32 value);
void fn_80290EA8(s32 value);
void *memset(void *destination, s32 value, u32 size);

#ifdef __MWERKS__
typedef char fldControlActorViewSizeCheck[sizeof(fldControlActorView) == 0x260 ? 1 : -1];
typedef char fldControlSoundStateSizeCheck[sizeof(fldControlSoundState) == 0x48 ? 1 : -1];
#endif

#endif
