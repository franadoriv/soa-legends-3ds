#ifndef GAME_BATTLE_B_AI_PARTY_TARGET_SELECTORS_H
#define GAME_BATTLE_B_AI_PARTY_TARGET_SELECTORS_H

#include "types.h"

/* [V] Partial actor view: lwz at 0x1C and lha at 0x82/0x94 in
 * bAiSelectHighestPhysicalAttackPartyMember and bAiSelectHighestMagicAttackPartyMember. The historical field names are unknown. */
typedef struct bAiPartyTargetActorView {
    u8 pad0[0x1C];
    u32 statusFlags;
    u8 pad20[0x62];
    s16 magicAttack;
    u8 pad84[0x10];
    s16 physicalAttack;
} bAiPartyTargetActorView;

extern s32 lbl_80302C98[4];
extern bAiPartyTargetActorView *lbl_80309DE4[12];

s32 battleIsSlotActive(s8 slot);
s32 rand(void);

s32 bAiSelectHighestPhysicalAttackPartyMember(void);
s32 bAiSelectHighestMagicAttackPartyMember(void);
s32 bAiSelectRandomPartyMemberPreferNoStatus80(void);
s32 bAiSelectRandomPartyMemberPreferNoStatus1000(void);
s32 bAiSelectRandomPartyMemberPreferUnweakened(void);
s32 bAiSelectRandomPartyMemberPreferNoStatus400(void);
s32 bAiSelectRandomPartyMemberPreferNoStatus200(void);
s32 bAiSelectRandomPartyMemberPreferNoStatus800(void);
s32 bAiSelectRandomPartyMemberPreferNoStatus4000(void);

#endif
