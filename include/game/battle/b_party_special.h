#ifndef GAME_BATTLE_B_PARTY_SPECIAL_H
#define GAME_BATTLE_B_PARTY_SPECIAL_H

#include "game/task.h"
#include "game/system/character_record.h"
#include "game/system/game_state.h"

/* [V] Field widths/offsets and table strides follow the loads/stores in
 * 80084E38-80085CE0; ability bits are read by 801F3F88 at +0x2C.
 * [I] Descriptive names and padding are local interpretations. */
typedef struct bPartyAbilityTaskWorkView {
    s16 actorSlot;
    s16 characterId;
    u32 commandFlags;
    u8 pad8[0xC];
    s8 motionState;
    u8 pad15[0x27];
    s32 pendingEffectAmount;
} bPartyAbilityTaskWorkView;

typedef struct bPartyAbilitySelectionView {
    u8 pad0[4];
    u8 targetSlot;
    u8 pad5;
    s16 actionId;
    u8 pad8[5];
    s8 reservedCost;
    u8 padE[0x12];
} bPartyAbilitySelectionView;

typedef struct bPartyAbilityPlaybackView {
    s32 state;
    s8 targetSlot;
    u8 pad5;
    s16 actionId;
    u8 success;
    u8 pad9[7];
} bPartyAbilityPlaybackView;

typedef struct bPartyAbilityActorView {
    u8 pad0[0x10];
    u32 actionFlags;
    u8 pad14[8];
    u32 statusFlags;
    u8 pad20[0xDE];
    u8 charges;
    u8 padFF;
} bPartyAbilityActorView;

typedef struct bPartyAbilityDefinitionView {
    u8 pad0[0x15];
    s8 effectKind;
    u8 targetMode;
    u8 pad17;
    s8 effectMode;
    u8 pad19[0x17];
} bPartyAbilityDefinitionView;

typedef struct bPartyAbilitySpiritView {
    u8 pad0[8];
    s16 currentSpirit;
} bPartyAbilitySpiritView;


typedef char bPartyAbilityTaskWorkSizeCheck[sizeof(bPartyAbilityTaskWorkView) == 0x40 ? 1 : -1];
typedef char bPartyAbilitySelectionSizeCheck[sizeof(bPartyAbilitySelectionView) == 0x20 ? 1 : -1];
typedef char bPartyAbilityPlaybackSizeCheck[sizeof(bPartyAbilityPlaybackView) == 0x10 ? 1 : -1];
typedef char bPartyAbilityDefinitionSizeCheck[sizeof(bPartyAbilityDefinitionView) == 0x30 ? 1 : -1];

extern bPartyAbilitySelectionView lbl_80309174[12];
extern bPartyAbilityPlaybackView lbl_80309730[12];
extern UnkTask *lbl_80309700[12];
extern bPartyAbilityActorView *lbl_80309DE4[12];
extern s16 lbl_80309DCC[12];
extern bPartyAbilitySpiritView *lbl_80347390;
extern const bPartyAbilityDefinitionView lbl_802C4BF0[];

void bPartyActorRunPartySpecial(UnkTask *);
void bPartyActorUseAbility(UnkTask *);
void bPartyActorSelectRandomLearnedSpecial(s16);
s32 bPartyActorRefreshAttackTarget(s32);
s32 bPartyActorRefreshActionTarget(s32);
void bPartyActorRunEscape(UnkTask *);
void bPartyActorFocus(UnkTask *);
void bPartyActorGuard(UnkTask *);

#endif
