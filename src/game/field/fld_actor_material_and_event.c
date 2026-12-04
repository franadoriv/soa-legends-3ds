#include "game/field/fld_actor_material_and_event.h"

/* UNIT_STATUS: Matching */

extern void fldActorInitMaterialAnimation(EventActor *);
extern s32 fldActorDrawAndStepMaterialAnimation(EventActor *);
extern s32 fldEnvUpdateActorVisibility(EventActor *);
extern void fldActorReleaseTaskResources(UnkTask *);
extern fldEventCollisionContact *collisionContactCreate(u32, u32, u32);
extern void debugPrintf(const char *, ...);
extern const char lbl_802B13E0[], lbl_802B13F8[];

void chgptnmat(UnkTask *task)
{
    EventActor *actor = task->unk24;
    switch (task->unk19[0]) {
    case 0xFE:
    case 0:
        fldActorInitMaterialAnimation(actor);
        task->unk19[0] = 1;
        break;
    case 1:
        if (fldEnvUpdateActorVisibility(actor) != 0) {
            fldActorDrawAndStepMaterialAnimation(actor);
        }
        break;
    default:
        fldActorReleaseTaskResources(task);
        break;
    }
}

s32 fldEventHookInit(EventActor *actor)
{
    s32 result = 0;
    EventDescriptor *descriptor = actor->descriptor;
    EventDefinition *definition;
    u32 flag;
    if (descriptor != 0) {
        definition = descriptor->definition;
        if (definition != 0) {
            if (definition->kind == 9) {
                flag = definition->flag;
                if (flag >= 0x600 && flag <= 0x77F) {
                    actor->eventFlag = flag;
                    actor->collisionContact = collisionContactCreate(0xFFFF, (u16) descriptor->id, 2);
                    if (actor->collisionContact != 0) {
                        result = 1;
                    }
                } else {
                    debugPrintf(lbl_802B13E0, descriptor->id, flag);
                }
            } else {
                debugPrintf(lbl_802B13F8, descriptor->id);
            }
        }
    }
    return result;
}
