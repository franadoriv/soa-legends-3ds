#ifndef GAME_BATTLE_B_ITEM_MODEL_H
#define GAME_BATTLE_B_ITEM_MODEL_H

#include "game/battle/b_model_recolor.h"

/* [V] Offsets and access widths checked in 8000F718-80010340.
 * [I] Partial layouts describe observed uses, not recovered declarations. */
typedef struct bItemModelVector { f32 x, y, z; } bItemModelVector;
typedef struct bWeaponElementColor { u8 alpha, red, green, blue; } bWeaponElementColor;
typedef struct bItemModelMotionHeader { u32 unk0, frameCount; } bItemModelMotionHeader;
typedef struct bItemModelResourceView {
    u8 unk0[8]; void *records; char fileName[0x24];
} bItemModelResourceView;
typedef struct bItemModelTemplateView {
    bStageModelNode *model; void *unk4, *textures;
    bItemModelMotionHeader *motion; bItemModelResourceView *resource;
    s16 nodeCount, unk16, unk18, unk1A;
    bItemModelVector position; s32 angleX, angleY, angleZ;
    bItemModelVector scale; void *unk40;
    u8 drawFlags, unk45[3]; void *unk48;
} bItemModelTemplateView;
typedef struct bItemModelActorView {
    u8 slotId; u8 unk1[0x153]; void *modelNodes; u8 unk158[0xC];
    f32 alphaDelta; u8 unk168[0x78]; UnkTask *itemModelTask1, *itemModelTask2, *itemModelTask3;
    u32 hiddenItemModelFlags; s8 weaponModelVariant, weaponElement;
} bItemModelActorView;
typedef struct bItemModelEffectWork {
    s16 frame; u8 unk2[2]; u32 flags; UnkTask *owner; void *attachmentMatrix;
    f32 alphaDelta; s16 unk14; u8 unk16[0x12]; u32 renderFlags;
    s16 nodeIndex; u8 unk2E[2]; bItemModelVector position, rotationDegrees;
    s16 weaponModelVariant; s8 weaponElement; u8 unk4B; f32 motionFrame;
} bItemModelEffectWork;
typedef struct bItemModelTaskWork {
    bItemModelTemplateView modelTemplate; void *data; u8 unk50[0xA]; s16 weaponModelVariant, weaponElement;
} bItemModelTaskWork;
typedef struct bItemModelStatsView {
    u8 unk0[0xB6]; s16 weaponId; u8 unkB8[0x48]; u8 weaponElement;
} bItemModelStatsView;

u32 bGetWeaponElementColor(s8, s8, bWeaponElementColor *);
s32 bActorGetWeaponElement(s32);
void bActorApplyWeaponElementColor(bStageModelNode *, s8);
s8 bActorQueueItemModelResources(void *, char *, s32, s8, s32);
s8 bActorGetWeaponModelVariant(s32);
s32 bActorGetItemModelTask(UnkTask *, UnkTask **, s16);
void bActorRequestItemModelsStop(UnkTask *);
void bEffectItemModelTask(UnkTask *);
s32 bActorGetItemModelTemplate(UnkTask *, s16, bItemModelTemplateView **);

#endif
