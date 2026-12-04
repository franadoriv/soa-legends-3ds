#include "game/battle/b_action_banner.h"

extern bActionBannerDisplay *lbl_80347320;
extern s32 lbl_8034733C;
extern s16 lbl_80347376;
extern s8 lbl_80347334;
extern bActionBannerActionView lbl_80309730[12];
extern bActionBannerSkillOrItemNameView lbl_802AD440[], lbl_802C7C34[];
extern bActionBannerAbilityNameView lbl_802C4BF0[];

extern s32 bAreResourceRequestsLoaded(void), bIsPresentationWorkIdle(void);
extern s32 actorGetActionKind(s32);

/* [V] The centering scan reads byte six, beyond the first terminator. */
static const s8 bActionBannerFocusText[7] = "Focus";

#pragma readonly_strings on
#pragma dont_inline on

/* NON_MATCHING: battleUpdateActionBanner - Aggregate literal/switch metadata differs; all instructions, target bytes and table destinations agree. */
bActionBannerDisplay *battleUpdateActionBanner(void)
{
    s32 actorSlot;
    s32 commandKind;
    s32 targetActionKind;

    if (lbl_8034733C != 4) return 0;
    actorSlot = lbl_80347334;
    if (lbl_80347376 & 0x2000) {
        lbl_80347320->commandKind = lbl_80309730[actorSlot].commandKind;
        lbl_80347320->actionId = lbl_80309730[actorSlot].actionId;
        lbl_80347320->useSpiritGaugeTiming = 0;
        bSetActionBannerTextCentered((s8 *)"Do nothing");
        return lbl_80347320;
    }
    switch (lbl_80347320->state) {
    case 0:
        lbl_80347320->state = 10;
        return 0;
    case 10:
        if (bAreResourceRequestsLoaded() == 0) return 0;
        commandKind = lbl_80309730[actorSlot].commandKind;
        lbl_80347320->commandKind = commandKind;
        lbl_80347320->actionId = lbl_80309730[actorSlot].actionId;
        lbl_80347320->useSpiritGaugeTiming = 0;
        switch (commandKind) {
        case 5:
            lbl_80347320->state = 1;
            bSetActionBannerTextCentered((s8 *)"    Attack    ");
            break;
        case 6:
            lbl_80347320->state = 1;
            bSetActionBannerTextCentered((s8 *)"Critical Hit");
            break;
        case 7:
            lbl_80347320->state = 1;
            bSetActionBannerTextCentered((s8 *)"    Attack    ");
            break;
        case 9:
            lbl_80347320->state = 2;
            lbl_80347320->useSpiritGaugeTiming = 1;
            bSetActionBannerTextCentered((s8 *)bActionBannerFocusText);
            break;
        case 10:
            lbl_80347320->state = 2;
            bSetActionBannerTextCentered((s8 *)"      Run      ");
            break;
        case 12:
            lbl_80347320->state = 2;
            lbl_80347320->useSpiritGaugeTiming = 0;
            switch (lbl_80309730[actorSlot].hitResult) {
            case 0:
            case 6:
                lbl_80347320->state = 3;
                lbl_80347320->failureDelayFrames = 60;
                break;
            }
            bSetActionBannerCommandText(actorSlot, lbl_80347320->actionId, commandKind);
            break;
        case 11:
        case 13:
            lbl_80347320->state = 2;
            lbl_80347320->useSpiritGaugeTiming = 0;
            bSetActionBannerCommandText(actorSlot, lbl_80347320->actionId, commandKind);
            break;
        default:
            return 0;
        }
        break;
    case 1:
        targetActionKind = actorGetActionKind(lbl_80309730[actorSlot].targetSlot);
        switch (targetActionKind) {
        case 4:
            bSetActionBannerTextCentered((s8 *)"Counter Attack");
            break;
        case 5:
            bSetActionBannerTextCentered((s8 *)"Counter Attack");
            break;
        default:
            if (lbl_80347320->commandKind != lbl_80309730[actorSlot].commandKind) return 0;
            break;
        }
        break;
    case 2:
        if (lbl_80347320->commandKind != lbl_80309730[actorSlot].commandKind) {
            if (bIsPresentationWorkIdle() != 0) return 0;
        }
        break;
    case 3:
        if (lbl_80347320->failureDelayFrames-- <= 0) {
            if (lbl_80347320->actionId < 36) bSetActionBannerTextCentered((s8 *)"Magic failure");
            else bSetActionBannerTextCentered((s8 *)"S.Move failure");
            lbl_80347320->state = 2;
        }
        break;
    default:
        return 0;
    }
    return lbl_80347320;
}

void bSetActionBannerCommandText(s32 actorSlot, s32 actionId, s32 commandKind)
{
    s8 *actionName;

    switch (commandKind) {
    case 11:
        actionName = lbl_802AD440[actionId + 36].name;
        break;
    case 12:
        if (actorSlot <= 3) {
            actionName = lbl_802C4BF0[actionId].name;
            lbl_80347320->useSpiritGaugeTiming = 1;
        } else {
            actionName = lbl_802AD440[actionId].name;
        }
        break;
    case 13:
    default:
        if (actorSlot <= 3) lbl_80347320->useSpiritGaugeTiming = 1;
        actionName = lbl_802C7C34[actionId].name;
        break;
    }
    bSetActionBannerTextCentered(actionName);
}

void bSetActionBannerTextCentered(s8 *text)
{
    s32 textLength;
    s32 leftPadding, rightPadding;
    s32 paddingIndex;
    s8 *destination;

    for (textLength = 0; textLength < 18; textLength += 2) {
        if (text[textLength] == 0) break;
    }
    leftPadding = (16 - textLength) / 2;
    rightPadding = (16 - textLength) - leftPadding;
    destination = lbl_80347320->text;
    for (paddingIndex = 0; paddingIndex < leftPadding; paddingIndex++) *destination++ = ' ';
    for (paddingIndex = 0; paddingIndex < textLength; paddingIndex++) *destination++ = *text++;
    for (paddingIndex = 0; paddingIndex < rightPadding; paddingIndex++) *destination++ = ' ';
    *destination = 0;
}

#pragma dont_inline reset
#pragma readonly_strings reset
