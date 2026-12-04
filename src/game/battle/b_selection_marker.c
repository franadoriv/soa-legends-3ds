#include "game/battle/b_selection_marker.h"
#include "game/model/animation_frames.h"
#include "game/memory.h"

/* UNIT_STATUS: Matching */

typedef struct bSelectionMarkerVector { f32 x, y, z; } bSelectionMarkerVector;
typedef struct bSelectionMarkerEffect {
    void *model;
    bSelectionMarkerMotion *motion;
    texAnimBinding *binding;
    bSelectionMarkerVector position, rotation, scale;
    u32 unk30;
} bSelectionMarkerEffect;

typedef struct bSelectionMarkerWork {
    bSelectionMarkerResource *resource;
    bSelectionMarkerEffect *effect;
    f32 motionFrame;
} bSelectionMarkerWork;

typedef struct bSelectionMarkerActorView {
    u8 unk0[0xAC];
    s8 markerScaleX, markerScaleZ;
} bSelectionMarkerActorView;

extern bSelectionMarkerResource *lbl_80346AA0;
extern UnkTask *lbl_80346AA4;
extern UnkTask *lbl_803475A8;
extern texAnimCache lbl_803474E4;
extern bSelectionMarkerActorView *lbl_80309DE4[12];
extern s32 lbl_80347328, lbl_8034732C, lbl_8034733C;
extern bSelectionMarkerResource *mldLoadAramSlot(s32);
extern void texListRelease(void *, s32);
extern void texLoadTexList(void *);
extern void bActorGetWorldPositionById(bSelectionMarkerVector *, s8);
extern void bActorGetAnglesById(bSelectionMarkerVector *, s8);
extern void njPushMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern void njTranslate(void *, f32, f32, f32);
extern void njRotateXYZ(void *, s32, s32, s32);
extern void njScale(void *, f32, f32, f32);
extern void njPopMatrixEx(void);

#define W ((bSelectionMarkerWork *)task->unk24)

void bSelectionMarkerRequestStop(void)
{
    if (lbl_80346AA4) lbl_80346AA4->unk19[0] = 3;
}

void bSelectionMarkerCreateTask(bSelectionMarkerResource *resource)
{
    lbl_80346AA4 = taskCreateAfterCurrent(lbl_803475A8, bSelectionMarkerTask);
    lbl_80346AA4->unk24 = fn_801E1C7C(sizeof(bSelectionMarkerWork));
    ((bSelectionMarkerWork *)lbl_80346AA4->unk24)->resource = resource;
}

void bSelectionMarkerTask(UnkTask *task)
{
    bSelectionMarkerVector actorTransform;
    s32 commandActorId, targetActorId;

    switch (task->unk19[0]) {
    case 0:
    case 0xFE:
        W->effect = fn_801E1C7C(sizeof(bSelectionMarkerEffect));
        W->effect->binding = fn_801E1C7C(sizeof(texAnimBinding));
        W->effect->model = W->resource->records->models->firstModel->model;
        W->effect->motion = W->resource->records->motions->firstMotion;
        W->effect->unk30 = 0;
        W->effect->position.x = 0.0f;
        W->effect->position.y = 0.0f;
        W->effect->position.z = 0.0f;
        W->effect->rotation.x = 0.0f;
        W->effect->rotation.y = 0.1f;
        W->effect->rotation.z = 0.0f;
        /* [V] The original writes only this same component three times. */
        W->effect->scale.x = 1.0f;
        W->effect->scale.x = 1.0f;
        W->effect->scale.x = 1.0f;
        W->motionFrame = 0.0f;
        W->effect->binding = texAnimCacheAcquireBinding(&lbl_803474E4, W->effect->model,
            &lbl_80346AA0->records->models->firstModel->textures, lbl_80346AA0->records->textures, 0);
        task->unk19[0] = 2;
        break;
    case 1:
    case 2:
        switch (lbl_8034733C) {
        case 1:
            commandActorId = lbl_8034732C;
            targetActorId = lbl_80347328;
            W->effect->unk30 = 1;
            bActorGetWorldPositionById(&actorTransform, (s8)commandActorId);
            W->effect->position.x = actorTransform.x;
            W->effect->position.y = actorTransform.y;
            W->effect->position.z = actorTransform.z;
            bActorGetAnglesById(&actorTransform, (s8)commandActorId);
            /* [V] All three orientation stores target +0x1C. */
            W->effect->rotation.y = actorTransform.x;
            W->effect->rotation.y = actorTransform.y;
            W->effect->rotation.y = actorTransform.z;
            W->effect->scale.x = lbl_80309DE4[commandActorId]->markerScaleX;
            W->effect->scale.y = 1.0f;
            W->effect->scale.z = lbl_80309DE4[commandActorId]->markerScaleZ;
            if (targetActorId != commandActorId) {
                texAnimBinding *binding;
                f32 motionFrame;
                s32 angleX, angleY, angleZ;
                bSelectionMarkerEffect *effect;

                effect = W->effect;
                motionFrame = W->motionFrame;
                angleX = 182.04445f * effect->rotation.x;
                angleY = 182.04445f * effect->rotation.y;
                angleZ = 182.04445f * effect->rotation.z;
                binding = effect->binding;
                njPushMatrixEx();
                fn_80286EE8();
                fn_8028B498();
                njTranslate(0, effect->position.x, effect->position.y, effect->position.z);
                njRotateXYZ(0, angleX, angleY, angleZ);
                njScale(0, effect->scale.x, effect->scale.y, effect->scale.z);
                texAnimDrawFrameWithMotion(0x5002, binding, 0, effect->motion, motionFrame);
                njPopMatrixEx();
            }
            if (targetActorId != -1) {
                bSelectionMarkerEffect *effect;
                s32 angleX, angleY, angleZ;
                texAnimBinding *binding;
                f32 motionFrame;
                s32 textureFrame;

                W->effect->unk30 = 1;
                bActorGetWorldPositionById(&actorTransform, (s8)targetActorId);
                W->effect->position.x = actorTransform.x;
                W->effect->position.y = actorTransform.y;
                W->effect->position.z = actorTransform.z;
                bActorGetAnglesById(&actorTransform, (s8)targetActorId);
                W->effect->rotation.y = actorTransform.x;
                W->effect->rotation.y = actorTransform.y;
                W->effect->rotation.y = actorTransform.z;
                W->effect->scale.x = lbl_80309DE4[targetActorId]->markerScaleX;
                W->effect->scale.y = 1.0f;
                W->effect->scale.z = lbl_80309DE4[targetActorId]->markerScaleZ;
                if (targetActorId >= 0 && targetActorId <= 3) textureFrame = 1;
                else textureFrame = 2;
                effect = W->effect;
                motionFrame = W->motionFrame;
                angleX = 182.04445f * effect->rotation.x;
                angleY = 182.04445f * effect->rotation.y;
                angleZ = 182.04445f * effect->rotation.z;
                binding = effect->binding;
                njPushMatrixEx();
                fn_80286EE8();
                fn_8028B498();
                njTranslate(0, effect->position.x, effect->position.y, effect->position.z);
                njRotateXYZ(0, angleX, angleY, angleZ);
                njScale(0, effect->scale.x, effect->scale.y, effect->scale.z);
                texAnimDrawFrameWithMotion(0x5002, binding, textureFrame, effect->motion, motionFrame);
                njPopMatrixEx();
            }
            W->motionFrame += 1.0f;
            if (W->motionFrame >= (f32)W->effect->motion->frameCount) {
                W->motionFrame -= (f32)W->effect->motion->frameCount;
            }
            break;
        case 4: break;
        }
        break;
    case 3:
        /* [V] Preserve the original reload through the released record. */
        memFree(W->effect);
        memFree(W->effect->binding);
        task->unk19[0] = 0xFF;
        break;
    case 0xFF:
        task->unk18 |= 0x40;
        lbl_80346AA4 = 0;
        break;
    }
}

#undef W

void bSelectionMarkerReleaseResources(void)
{
    texAnimCacheDestroy(&lbl_803474E4);
    if (lbl_80346AA0) {
        texListRelease(lbl_80346AA0->records->textures, 1);
        memFree(lbl_80346AA0);
        lbl_80346AA0 = 0;
    }
}

void bSelectionMarkerLoadResources(void)
{
    lbl_80346AA0 = mldLoadAramSlot(4);
    texLoadTexList(lbl_80346AA0->records->textures);
    texAnimCacheInit(&lbl_803474E4, 1);
}
