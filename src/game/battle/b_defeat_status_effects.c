#include "game/battle/b_defeat_status_effects.h"
#ifdef PORT_GUEST
#include "port_cheats.h"
#define PARTY_UNHARMED(slot) ((slot) < 4 && port_cheat(PORT_CHEAT_HEALTH)) /* one of the port's cheats */
#else
#define PARTY_UNHARMED(slot) 0
#endif

extern UnkTask *lbl_80309700[12];
extern bDefeatStatusEffectActorView *lbl_80309DE4[12];
extern bDefeatStatusEffectStateView lbl_80309730[12];
extern void bQueueActionEffect(s32, s32, s32, s32);
extern void bQueueActionDamage(s32, s32, s32, s32);

void bQueueStatusReset(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    if (lbl_80309DE4[(s16)targetSlot]->statusFlags & 0x2150) {
        ((bDefeatStatusEffectWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind0 = -1;
        ((bDefeatStatusEffectWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = -1;
    } else {
        bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
    }
}

/* NON_MATCHING: bQueueInstantDefeatOrDamage - Five pointer/parameter forms retain one extra EXTSH of targetSlot before6AFD0, whose entry discards those same upper bits; R9/R10, incoming R26, all routes and writes are preserved. */
void bQueueInstantDefeatOrDamage(s32 sourceSlot, s16 targetSlot, s32 effectMode, s8 effectKind)
{
    bDefeatStatusEffectWorkView *targetWork = (bDefeatStatusEffectWorkView *)lbl_80309700[targetSlot]->unk24;
    if (lbl_80309DE4[targetSlot]->instantDefeatMultiplier != 0 &&
        !(lbl_80309DE4[targetSlot]->statusFlags & 0x40) && !PARTY_UNHARMED(targetSlot)) {
        targetWork->effectKind1 = (s8)effectKind;
        lbl_80309730[targetSlot].hitResult = 5;
    } else {
        bQueueActionDamage(sourceSlot, targetSlot, effectMode, 0);
        targetWork->effectKind1 = -1;
    }
}

void bQueueInstantDefeatAttempt(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    if (PARTY_UNHARMED((s16)targetSlot)) {
        ((bDefeatStatusEffectWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind0 = -1;
        ((bDefeatStatusEffectWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = -1;
        return;
    }
    bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
    if (((bDefeatStatusEffectWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind0 != -1) {
        lbl_80309730[(s16)targetSlot].hitResult = 5;
    }
}
