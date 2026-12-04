#ifndef GAME_BATTLE_BATTLE_ACTION_HELPERS_H
#define GAME_BATTLE_BATTLE_ACTION_HELPERS_H

#include "game/battle/battle_setup.h"

/* [V] Complete body checks establish these fields and32/36/48/40/20-byte
 * strides. [I] Record names and the full shared-table extents are unknown. */
typedef struct battleActionSelection {
    u32 actionKind; s8 targetSlot; u8 unk5; s16 actionId; u8 unk8[0x18];
} battleActionSelection;
typedef struct battleActionDefinition36 {
    u8 unk0[0x12]; s8 itemEffect; u8 itemTargetMode; u8 unk14[2];
    s8 skillEffect; u8 skillTargetMode; u8 unk18[0xC];
} battleActionDefinition36;
typedef struct battleAbilityDefinition {
    u8 unk0[0x15]; s8 effect; u8 targetMode; u8 unk17[0x19];
} battleAbilityDefinition;
typedef struct battleWeaponDefinition {
    u8 unk0[0x11]; s8 characterId; u8 unk12[3]; s8 attackEffectIndex; u8 unk16[0xA];
} battleWeaponDefinition;
typedef struct battleEquipmentDefinition {
    u8 unk0[0x11]; s8 characterMask; u8 unk12[0x16];
} battleEquipmentDefinition;
typedef struct battleWeaponEffectDefinition {
    u8 unk0[0x11]; s8 effect; u8 unk12[2];
} battleWeaponEffectDefinition;
typedef struct battleEnemyAttackDefinition {
    u8 unk0[0x58]; s8 attackEffect;
} battleEnemyAttackDefinition;
typedef struct battleMenuSortEntry { s16 unk0, sortKey; } battleMenuSortEntry;

extern const s32 battleEventSoundGroups[248];

s32 battleGetEventSoundGroup(void);
s32 equipCanSlotEquipItem(s32, u32);
void battleStorePartySlotStats(s32);
u32 battleGetSelectedActionKind(void);
s32 battleGetEnemySkillEffect(u32);
s32 battleGetItemEffect(u32);
s32 battleGetAbilityEffect(u32);
s32 battleGetActorActionEffect(s32);
s32 battleGetActionTargetMode(s32);
s32 battleIsActorActive(battleActorStats *);
s32 battleIsSlotActive(s8);
void battleCreateMusicTask(s32);
s32 battleCompareMenuSortKeys(battleMenuSortEntry *, battleMenuSortEntry *);

#endif
