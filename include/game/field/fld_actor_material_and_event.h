#ifndef GAME_FIELD_FLD_ACTOR_MATERIAL_AND_EVENT_H
#define GAME_FIELD_FLD_ACTOR_MATERIAL_AND_EVENT_H

#include "types.h"
#include "game/task.h"

typedef struct EventResource EventResource;
typedef struct fldEventCollisionContact fldEventCollisionContact;
typedef struct EventVector { f32 x, y, z; } EventVector;

/* [V] Fields read by fldEventHookInit and eventhook; names are inferred. */
typedef struct EventDefinition {
    u32 kind;
    u8 pad04[0x20];
    u32 flag;
} EventDefinition;
typedef struct EventDescriptor {
    u8 pad00[4];
    u32 id;
    u8 pad08[8];
    EventDefinition *definition;
} EventDescriptor;
typedef struct EventActor {
    u8 pad00[0x38];
    EventVector position;
    u8 pad44[0xBC];
    EventResource *resource;
    u8 pad104[0xB4];
    fldEventCollisionContact *collisionContact;
    u8 pad1BC[0xC];
    EventDescriptor *descriptor;
    u8 pad1CC[0x70];
    u32 eventFlag;
} EventActor;

void chgptnmat(UnkTask *task);
s32 fldEventHookInit(EventActor *actor);

#endif
