#ifndef GAME_SCRIPT_SCPT_ACTOR_H
#define GAME_SCRIPT_SCPT_ACTOR_H

#include "game/task.h"

/* [V] Access widths, strides and allocated extents checked in 8015C8F4-8015F6C0.
 * [I] These views describe the binary; original declarations remain unknown. */
typedef struct scptActorVector { f32 x,y,z; } scptActorVector;
typedef struct scptActorAngles { s32 x,y,z; } scptActorAngles;
typedef struct scptActorWork scptActorWork;
typedef struct scptActorContext scptActorContext;
typedef struct scptActorPart {
    u32 evalFlags; u8 unk4[0x10]; scptActorAngles rotation;
    scptActorVector scale; struct scptActorPart *child;
} scptActorPart;
typedef struct scptActorTextureEntry { u32 name,unk4,unk8; } scptActorTextureEntry;
typedef struct scptActorTextureList { scptActorTextureEntry *entries; } scptActorTextureList;
typedef struct scptActorParameters { s32 count; u32 unk4[8]; u32 playerFacingMode; } scptActorParameters;
typedef struct scptActorResource {
    u32 unk0,id; u8 unk8[8]; scptActorParameters *parameters;
    u8 unk14[0xC]; scptActorTextureList *textures; char name[1];
} scptActorResource;
typedef struct scptActorGround { u8 unk0[0x2A]; u16 objectId; } scptActorGround;
/* [V] 80224588 advances by0x18; 8022445C writes the three metadata halfwords. */
typedef struct scptActorGroundProbe { scptActorVector position; f32 height; s16 hit; u16 unk12,unk14,unk16; } scptActorGroundProbe;
typedef union scptActorCommandValue {
    u32 u; s32 s; f32 f; scptActorPart *part;
} scptActorCommandValue;
typedef struct scptActorCommand {
    u32 status; void *scriptRecord; s16 phase; u8 unkA[2]; s32 unkC; u32 unk10;
    u8 unk14[6]; u16 partId;
    scptActorCommandValue param0,param1,param2,param3,param4,param5,param6,param7,param8,param9;
} scptActorCommand;
typedef s32 (*scptActorCallback)(scptActorWork *,void *);
typedef void (*scptActorCleanup)(UnkTask *,scptActorWork *);
typedef struct scptActorMatrix { f32 m[4][4]; } scptActorMatrix;
typedef struct scptActorPartReplacement {
    s32 enabled; scptActorMatrix matrix;
    void *textures; u32 modelId;
} scptActorPartReplacement;
struct scptActorContext {
    u32 flags; UnkTask *task; scptActorWork *actor;
    s16 pendingCommands,visibilityState; s32 visibilitySide; s16 visibilityKey,visibilityDigit,defaultMotionIndex,unk1A;
    u16 unk1C; s16 restoreTextureIndex; f32 savedMotionSpeed;
    scptActorVector initialPosition,initialTargetPosition;
    scptActorAngles initialRotation,initialPartRotation;
    struct { u32 x,y,z; } partRotationPhases; scptActorAngles partRotationOffsets;
    scptActorTextureEntry *replacementTexture; u32 unk70; scptActorTextureEntry *liveTexture;
    scptActorTextureEntry savedTexture;
    scptActorPart *redTaggedNode,*greenTaggedNode,*blueTaggedNode; u32 motion;
    scptActorPartReplacement redPartReplacement,greenPartReplacement,bluePartReplacement;
    s32 attachmentState; u32 attachmentTargetId,attachmentFlags; u8 unk184[0x18]; f32 shadowParameter; u32 unk1A0;
    scptActorCommand *commands[47];
    scptActorCallback callbacks[47]; scptActorCleanup cleanup;
};
struct scptActorWork {
    u8 unk0[0x1C]; f32 visibilityOffset; u8 unk20[0xC]; u32 unk2C; u8 unk30[8];
    scptActorVector position; scptActorAngles rotation;
    scptActorVector scale,velocity,rotationStep; u8 unk74[0x70];
    void *model,*motion,*secondaryMotion,*previousMotion; u8 unkF4[0x10];
    scptActorVector targetPosition; scptActorAngles targetRotation; u8 unk11C[0x4C];
    s16 commandPhase; u8 unk16A[2]; s16 attachmentMode; u8 unk16E[4];
    u16 defaultMotionIndex; u8 unk174[2]; u16 modelId; u8 unk178[2]; u16 id;
    u8 unk17C[8]; u32 unk184; u8 unk188[4]; f32 motionFrame,motionSpeed;
    u8 unk194[0xC]; f32 previousMotionFrame; u8 unk1A4[0x14];
    scptActorGround *ground; void *collider; u8 unk1C0[8];
    scptActorResource *resource; u8 unk1CC[8]; u32 scriptControlActive;
    scptActorContext *scriptContext; u8 unk1DC[0x90]; u8 unk26C; u8 unk26D[3];
};
typedef struct scptActorEventKey { u32 kind,key,packedOrder; } scptActorEventKey;
typedef struct scptActorEventRecord { u32 kind,key,packedOrder; scptActorCommand *command; } scptActorEventRecord;
typedef struct scptActorDispatchEntry { scptActorCallback callback; s32 continueDispatch; } scptActorDispatchEntry;

#ifdef __MWERKS__
typedef char scptActorPartSize[sizeof(scptActorPart)==0x30?1:-1];
typedef char scptActorCommandSize[sizeof(scptActorCommand)==0x44?1:-1];
typedef char scptActorPartReplacementSize[sizeof(scptActorPartReplacement)==0x4C?1:-1];
typedef char scptActorContextSize[sizeof(scptActorContext)==0x320?1:-1];
typedef char scptActorWorkSize[sizeof(scptActorWork)==0x270?1:-1];
typedef char scptActorTextureEntrySize[sizeof(scptActorTextureEntry)==0xC?1:-1];
typedef char scptActorGroundProbeSize[sizeof(scptActorGroundProbe)==0x18?1:-1];
#endif

s32 scptCmdSetAutomaticVisibility(scptActorWork *,scptActorCommand *);
s32 scptCmdSetActorSequenceCursor(scptActorWork *,scptActorCommand *);
s32 scptCmdTurnActorToPlayer(scptActorWork *);
s32 scptCmdRotateActorPartTo(scptActorWork *,scptActorCommand *);
s32 scptCmdSetActorDefaultMotion(scptActorWork *,scptActorCommand *);
s32 scptCmdScaleActorPartTo(scptActorWork *,scptActorCommand *);
s32 scptCmdScaleActorTo(scptActorWork *,scptActorCommand *);
s32 scptCmdFadeOutActor(scptActorWork *,scptActorCommand *);
s32 scptCmdFadeInActor(scptActorWork *,scptActorCommand *);
s32 scptCmdFadeOutActorOverride(scptActorWork *,scptActorCommand *);
s32 scptCmdChangeParts(scptActorWork *,scptActorCommand *);
s32 scptCmdCountDownFrames(scptActorWork *,scptActorCommand *);
s32 scptCmdRotateActorPartYawBy(scptActorWork *,scptActorCommand *);
s32 scptCmdPlaceActorFacingPoint(scptActorWork *,scptActorCommand *);
s32 scptCmdSetActorPose(scptActorWork *,scptActorCommand *);
s32 scptCmdReplaceActorTexture(scptActorWork *,scptActorCommand *);
s32 scptCmdSetActorRestoreTexture(scptActorWork *,scptActorCommand *);
s32 scptCmdDisableActorShadow(scptActorWork *);
s32 scptCmdEnableActorShadow(scptActorWork *,scptActorCommand *);
s32 scptCmdEndActorControl(scptActorWork *),scptCmdBeginActorControl(scptActorWork *),scptTskDefaultUpdate(void);
void scptTskStepVisibility(scptActorWork *),scptTskResolveVisibilityEvents(scptActorWork *);
s32 scptTskUpdateActor(scptActorWork *);
void scptTskSetActorCallback(scptActorWork *,s32,scptActorCallback);
void scptTskReleaseActor(scptActorWork *);
s32 scptTskInit(UnkTask *);
scptActorWork *scptTskGetControlledActor(scptActorWork *),*taskGetWorkById(u32);
s32 scptTskHasControlledActor(scptActorWork *),scptTskConsumeActorTaskRequest(scptActorWork *);
s32 scptTskMatchVisibilityEventKey(scptActorEventKey *,scptActorEventKey *);
void scptTskCaptureReplacementMatrices(scptActorPart *),scptTskDrawActor(scptActorWork *,scptActorContext *),scptTskDetachActor(scptActorWork *);

#endif
