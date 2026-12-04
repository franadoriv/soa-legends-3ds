#include "game/field/fld_fish_pickup_popups.h"

extern fldFishPickupPopupState lbl_803033B0;
extern const char lbl_802B0E14[];

/* [V] The full-table path in fldAddFishPickupPopup writes the last word of the
 * preceding 0x20-byte object (symbols.txt and stwx at 8009D258).
 * [I] The other bytes and the original object's type are unknown. */
typedef struct fldFishPopupPrecedingState {
    u8 unk0[0x1C];
    s32 unk1C;
} fldFishPopupPrecedingState;

extern fldFishPopupPrecedingState battleTransitionCamera;

extern s32 findEntryIndex(const void *base, const void *key, s32 count, s32 size);
extern void fldDrawFishPickupPopup(s32 textureId, s32 alpha, s32 pickupCount, s32 shadowAlpha,
                       f32 screenY, f32 labelScale, f32 digitScale);
extern void debugPrintf(const char *format, ...);
/* [V] modelOffsetUv forwards all four arguments, then GXInvalidateVtxCache
 * leaves 0xCC010000 in r3. Keep that return value through the wrapper.
 * Other units' existing void/narrow-coordinate declarations need review. */
extern u32 modelOffsetUv(void *model, s32 uOffset, s32 vOffset, s32 axisMode);

/* NON_MATCHING: fldUpdateFishPickupPopups - pass 2: zero-offset pointer setup and loop-update scheduling still differ after the bounded permuter run and three compiled source-shape attempts; all switch paths and arguments reviewed. */
void fldUpdateFishPickupPopups(void)
{
    f32 growScale;
    f32 labelScale;
    f32 digitScale;
    s32 *remainingFrames;
    s32 *animationPhase;
    s32 *pickupCount;
    s32 *textureId;
    s32 currentAnimationPhase;
    s32 frames;
    s32 nextAnimationPhase;
    s32 slot;
    s32 screenY;
    s32 alpha;
    s32 shadowAlpha;

    screenY = 260;
    slot = 0;
    remainingFrames = &lbl_803033B0.remainingFrames[0];
    animationPhase = lbl_803033B0.animationPhase;
    pickupCount = lbl_803033B0.pickupCount;
    textureId = lbl_803033B0.textureId;
    for (; slot < 6; slot++) {
        frames = *remainingFrames;
        if (frames > 0) {
            currentAnimationPhase = *animationPhase;
            switch (currentAnimationPhase) {
            case 0:
            case 1:
            case 2:
                nextAnimationPhase = currentAnimationPhase + 1;
                growScale = 0.5f * (f32)nextAnimationPhase;
                fldDrawFishPickupPopup(*textureId, nextAnimationPhase * 50, *pickupCount, 255,
                            (f32)screenY, growScale, growScale);
                *animationPhase = (s32)((u32)*animationPhase + 1);
                break;
            case 3:
                if (frames > 45) {
                    shadowAlpha = (s32)((u32)(frames - 45) * 50);
                } else {
                    shadowAlpha = 0;
                }
                if (frames >= 5) {
                    alpha = 255;
                    labelScale = 1.5f;
                    digitScale = 0.022222223f * (f32)(frames - 5) + 1.5f;
                } else {
                    alpha = frames * 50;
                    digitScale = 0.3f * (f32)frames;
                    labelScale = digitScale;
                }
                fldDrawFishPickupPopup(*textureId, alpha, *pickupCount, shadowAlpha,
                            (f32)screenY, labelScale, digitScale);
                *remainingFrames = (s32)((u32)*remainingFrames - 1);
                if (*remainingFrames == 0) {
                    *animationPhase = 0;
                }
                break;
            }
        }
        remainingFrames++;
        animationPhase++;
        pickupCount++;
        screenY -= 35;
        textureId++;
    }
}

/* NON_MATCHING: fldAddFishPickupPopup - pass 1: explicit full-table writes preserve the returning diagnostic path without negative array indexing. */
void fldAddFishPickupPopup(s32 textureId)
{
    s32 inactiveFrames;
    s32 textureKey;
    s32 slotIndex;

    textureKey = textureId;
    slotIndex = findEntryIndex(lbl_803033B0.textureId, &textureKey, 6, 4);
    if (slotIndex == -1 || lbl_803033B0.remainingFrames[slotIndex] == 0) {
        inactiveFrames = 0;
        slotIndex = findEntryIndex(lbl_803033B0.remainingFrames, &inactiveFrames, 6, 4);
        if (slotIndex == -1) {
            debugPrintf(lbl_802B0E14);
            /* [V] The diagnostic returns. The original slotIndex remains -1,
             * so its three stores address pickupCount[5], remainingFrames[5], and the
             * preceding object's final word, respectively. */
            lbl_803033B0.pickupCount[5] = textureKey;
            lbl_803033B0.remainingFrames[5] = 1;
            battleTransitionCamera.unk1C = 50;
            return;
        }
        lbl_803033B0.textureId[slotIndex] = textureKey;
        lbl_803033B0.pickupCount[slotIndex] = 1;
    } else {
        lbl_803033B0.pickupCount[slotIndex] = (s32)((u32)lbl_803033B0.pickupCount[slotIndex] + 1);
    }
    lbl_803033B0.remainingFrames[slotIndex] = 50;
}

u32 fldScrollEffectModelUV(void *model, s32 uOffset, s32 vOffset, s32 axisMode)
{
    return modelOffsetUv(model, uOffset, vOffset, axisMode);
}
