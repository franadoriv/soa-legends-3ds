#include "game/battle/b_action_turn_priority.h"

/* UNIT_STATUS: Matching */

extern s32 battleGetEnemySkillEffect(s32);

typedef char bTurnPriorityAbilitySizeCheck[(sizeof(bTurnPriorityAbilityView) == 48) ? 1 : -1];

s32 bGetActionTurnPriorityClass(s32 actorSlot)
{
    switch (lbl_80309174[actorSlot].commandKind) {
    case 4:
        return 1;
    case 6:
        if (actorSlot <= 3) {
            return 2;
        }
        break;
    case 2:
        if (lbl_802C4BF0[(u8)lbl_80309174[actorSlot].actionId].effectMode == 2) {
            return 2;
        }
        break;
    case 12:
        switch ((u8)battleGetEnemySkillEffect(lbl_80309174[actorSlot].actionId)) {
        case 0x25:
        case 0x26:
        case 0x27:
        case 0x28:
        case 0x2A:
        case 0x43:
            return 2;
        }
        break;
    case 8:
        if (lbl_80309174[actorSlot].actionId == 0x3D) {
            return 2;
        }
        break;
    case 0:
    case 1:
    case 3:
    case 5:
    case 7:
    case 9:
    case 10:
    case 11:
    default:
        break;
    }
    return 0;
}
