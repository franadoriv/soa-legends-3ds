#ifndef GAME_FIELD_FLD_FISH_PICKUP_POPUPS_H
#define GAME_FIELD_FLD_FISH_PICKUP_POPUPS_H

#include "types.h"

/* [V] Four six-word arrays: accesses in fldUpdateFishPickupPopups/fldAddFishPickupPopup and the
 * 0x60-byte shared BSS extent. [I] Original names are unknown. */
typedef struct fldFishPickupPopupState {
    s32 remainingFrames[6];
    s32 pickupCount[6];
    s32 textureId[6];
    s32 animationPhase[6];
} fldFishPickupPopupState;

#ifdef __MWERKS__
typedef char fldFishPickupPopupStateSize[sizeof(fldFishPickupPopupState) == 0x60 ? 1 : -1];
#endif

void fldUpdateFishPickupPopups(void);
void fldAddFishPickupPopup(s32 textureId);
/* [V] Four forwarded register arguments; final r3 is preserved as a word. */
u32 fldScrollEffectModelUV(void *model, s32 uOffset, s32 vOffset, s32 axisMode);

#endif
