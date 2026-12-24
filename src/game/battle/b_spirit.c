#include "game/battle/b_spirit.h"
#ifdef PORT_GUEST
#include "port_cheats.h"
#endif

extern s32 battleIsSlotActive(s32);

typedef char bRoundSpiritCharacterSizeCheck[(sizeof(bRoundSpiritCharacterView) == 120) ? 1 : -1];
typedef char bRoundSpiritEncounterSizeCheck[(sizeof(bRoundSpiritEncounterView) == 12) ? 1 : -1];

static s32 bSumPartyRoundSpiritGain(void)
{
    bRoundSpiritCharacterView *characterStats = lbl_8030B4D4;
    bTurnQueueActorView **actorStats = lbl_80309DE4;
    s16 *characterIds = lbl_80309DCC;
    s32 spiritGain = 0;
    s32 partySlot = 0;

    for (; partySlot <= 3; partySlot++, characterIds++, actorStats++) {
        if (battleIsSlotActive((s8)partySlot) != 0 && ((*actorStats)->statusFlags & 0x3100) == 0) {
            spiritGain += characterStats[*characterIds].spiritGain;
            spiritGain += (*actorStats)->unk10C;
        }
    }
    return spiritGain;
}

/* NON_MATCHING: bRestorePartySpiritForRound - Loop register allocation, initialization and equivalent record-load addressing differ; complete effects verified. */
void bRestorePartySpiritForRound(void)
{
    s32 spiritGain = bSumPartyRoundSpiritGain();

    lbl_80347390->currentSpirit += spiritGain;
    lbl_80347390->availableSpirit += spiritGain;
#ifdef PORT_GUEST
    if (port_cheat(PORT_CHEAT_SPIRIT)) lbl_80347390->currentSpirit = lbl_80347390->maximumSpirit;
#endif
    if (lbl_80347390->currentSpirit > lbl_80347390->maximumSpirit) {
        lbl_80347390->currentSpirit = lbl_80347390->maximumSpirit;
    }
    lbl_80347390->availableSpirit = lbl_80347390->currentSpirit;
}
