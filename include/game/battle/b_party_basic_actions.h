#ifndef GAME_BATTLE_B_PARTY_BASIC_ACTIONS_H
#define GAME_BATTLE_B_PARTY_BASIC_ACTIONS_H

#include "game/task.h"
#include "game/system/character_record.h"
#include "game/system/game_state.h"

/* [V] Field widths/offsets and table strides follow the loads/stores in
 * 80084E38-80085CE0; ability bits are read by 801F3F88 at +0x2C.
 * [I] Descriptive names and padding are local interpretations. */
typedef struct bPartyBasicTaskWorkView {
    s16 actorSlot;
    s16 characterId;
    u32 commandFlags;
    u8 pad8[0xC];
    s8 routeLength;
    u8 pad15[0x27];
    s32 pendingEffectAmount;
} bPartyBasicTaskWorkView;

typedef struct bPartyBasicSelectionView {
    u8 pad0[4];
    u8 targetSlot;
    u8 pad5;
    s16 actionId;
    u8 pad8[5];
    s8 reservedCost;
    u8 padE[0x12];
} bPartyBasicSelectionView;

typedef struct bPartyBasicPlaybackView {
    s32 actionState;
    s8 targetSlot;
    u8 pad5;
    s16 actionId;
    u8 success;
    u8 pad9[7];
} bPartyBasicPlaybackView;

typedef struct bPartyBasicActorView {
    u8 pad0[0x10];
    u32 actionFlags;
    u8 pad14[8];
    u32 statusFlags;
    u8 pad20[0xDE];
    u8 charges;
    u8 padFF;
} bPartyBasicActorView;

typedef struct bPartyBasicAbilityDefinitionView {
    u8 pad0[0x15];
    s8 effectKind;
    u8 targetMode;
    u8 pad17;
    s8 effectMode;
    u8 pad19[0x17];
} bPartyBasicAbilityDefinitionView;

typedef struct bPartyBasicSpiritView {
    u8 pad0[8];
    s16 currentSpirit;
} bPartyBasicSpiritView;


typedef char bPartyBasicTaskWorkSizeCheck[sizeof(bPartyBasicTaskWorkView) == 0x40 ? 1 : -1];
typedef char bPartyBasicSelectionSizeCheck[sizeof(bPartyBasicSelectionView) == 0x20 ? 1 : -1];
typedef char bPartyBasicPlaybackSizeCheck[sizeof(bPartyBasicPlaybackView) == 0x10 ? 1 : -1];
typedef char bPartyBasicAbilityDefinitionSizeCheck[sizeof(bPartyBasicAbilityDefinitionView) == 0x30 ? 1 : -1];

extern bPartyBasicSelectionView lbl_80309174[12];
extern bPartyBasicPlaybackView lbl_80309730[12];
extern UnkTask *lbl_80309700[12];
extern bPartyBasicActorView *lbl_80309DE4[12];
extern s16 lbl_80309DCC[12];
extern bPartyBasicSpiritView *lbl_80347390;
extern const bPartyBasicAbilityDefinitionView lbl_802C4BF0[];

s32 bPartyActorRefreshAttackTarget(s32);
s32 bPartyActorRefreshActionTarget(s32);
void bPartyActorRunEscape(UnkTask *);
void bPartyActorFocus(UnkTask *);
void bPartyActorGuard(UnkTask *);

#endif
