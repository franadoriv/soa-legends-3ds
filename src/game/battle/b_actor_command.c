/* UNIT_STATUS: Matching */
#include "game/battle/b_actor_command.h"
#include "game/memory.h"

extern UnkTask *lbl_80309700[];
extern bEffectActorStatsView *lbl_80309DE4[];
extern s8 lbl_80347334;

void bApplyActorCommand(s16 actorSlot, s16 commandState, s16 effectKind)
{
    bActorEffectCommand *command;
    bBattleTaskWorkView *actorWork = lbl_80309700[actorSlot]->unk24;
    command = fn_801E1C7C(sizeof(*command));
    command->targetSlot = actorSlot;
    command->amount = actorWork->unk3C;
    command->secondaryAmount = actorWork->secondaryAmount;
    command->resultKind = commandState;
    command->unk4 = 15;
    command->effectKind = effectKind;
    bDispatchActorEffect(command);
    memFree(command);

    switch (effectKind) {
    case 61: case 62:
        if (actorSlot == lbl_80347334) {
            bActorEffectCommand *followupCommand;
            /* [V] The original writes the released first command here. */
            command->effectKind = 0;
            followupCommand = fn_801E1C7C(sizeof(*followupCommand));
            followupCommand->targetSlot = lbl_80347334;
            followupCommand->amount = lbl_80309DE4[lbl_80347334]->currentHp;
            followupCommand->resultKind = commandState;
            followupCommand->unk4 = 15;
            followupCommand->effectKind = 0;
            bDispatchActorEffect(followupCommand);
            memFree(followupCommand);
        }
        break;
    case 44: {
        bActorEffectCommand *followupCommand;
        bBattleTaskWorkView *currentActorWork;
        /* [V] This second route also writes after the original release. */
        command->effectKind = 0;
        currentActorWork = lbl_80309700[lbl_80347334]->unk24;
        followupCommand = fn_801E1C7C(sizeof(*followupCommand));
        followupCommand->targetSlot = lbl_80347334;
        followupCommand->amount = currentActorWork->unk3C;
        followupCommand->resultKind = commandState;
        followupCommand->unk4 = 15;
        followupCommand->effectKind = 31;
        bDispatchActorEffect(followupCommand);
        memFree(followupCommand);
        break;
    }
    }
}
