#include "game/shop/wshop_bounty_poster.h"
#include "game/graphics/text_font.h"

extern wshopBountyProgressView lbl_80310A1C;
extern const char lbl_802B8F94[], lbl_802B8F70[];
extern const char *lbl_802EBF7C[];
extern char *strcpy(char *, const char *);

u32 wshopBountyRewards[8] = {1000, 2000, 4000, 5000, 8000, 20000, 20000, 30000};

/* ORIGINAL_BUG: wshopDrawBountyNameAndReward - statuses outside 0..3 leave the local text buffer unwritten before textQueueString reads it. */
/* NON_MATCHING: wshopDrawBountyNameAndReward - two forms tried; signed index narrowing is hoisted and status/table setup uses different registers. */
void wshopDrawBountyNameAndReward(s16 nameX, s16 nameY, s16 rewardX, s16 rewardY, s32 bountyIndex)
{
    char bountyName[32];

    switch (lbl_80310A1C.bountyStatuses[(s16)bountyIndex]) {
    case 0:
        strcpy(bountyName, lbl_802B8F94);
        break;
    case 1:
    case 2:
        strcpy(bountyName, lbl_802EBF7C[(s16)bountyIndex]);
        break;
    case 3:
        if ((s16)bountyIndex != 5) {
            strcpy(bountyName, lbl_802EBF7C[(s16)bountyIndex]);
        } else {
            strcpy(bountyName, lbl_802B8F70);
        }
        break;
    }
    textQueueString(nameX, nameY, (const u8 *)bountyName);
    textQueueDecimalNumber(rewardX, rewardY, wshopBountyRewards[(s16)bountyIndex], 0xC005);
}
