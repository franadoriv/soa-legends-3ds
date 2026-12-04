/* UNIT_STATUS: Matching */
#include "game/collision/collision_object_surface.h"
#include "game/collision/collision_geometry.h"

extern collisionObjectSlot *lbl_8034752C;
extern s16 lbl_80347528;

static inline s16 findObject(collisionObjectSlot *slot, u16 objectId)
{
    collisionObject *object = slot->objects;
    s32 objectIndex;
    for (objectIndex = 0; objectIndex < slot->objectCount; object++, objectIndex++) {
        if (object->id == objectId) return (s16)objectIndex;
    }
    return -1;
}

/* ORIGINAL_BUG: collisionSnapPointToObjectSurface - only candidateContact.options is initialized; success copies unwritten reserved26 and, for kind 1/options 1, polygon before replacing only the cache fields at 0x28-0x2F. */
s32 collisionSnapPointToObjectSurface(collisionVector3 *point, collisionContact *contact, u16 slotId, u16 objectId)
{
    collisionContact candidateContact;
    collisionObjectSlot *slot = lbl_8034752C;
    s32 slotIndex;
    s16 objectIndex;
    s32 contactFound;
    s32 slotsRemaining;

    contactFound = 0;
    slotIndex = 0;
    slotsRemaining = lbl_80347528;
    candidateContact.options = contact->options;
    if (slotId == 0xFFFF) {
        do {
            if (slot->objects != 0) {
                objectIndex = findObject(slot, objectId);
                if (objectIndex >= 0) {
                    contactFound = objectFindContactAtPoint(&slot->objects[objectIndex], point, &candidateContact);
                    if (contactFound != 0) slotId = slot->id;
                    break;
                }
                slotsRemaining--;
            }
            slotIndex++;
            slot++;
        } while (slotsRemaining > 0);
    } else {
        do {
            if (slot->objects != 0 && slotId == slot->id) {
                objectIndex = findObject(slot, objectId);
                if (objectIndex >= 0) {
                    contactFound = objectFindContactAtPoint(&slot->objects[objectIndex], point, &candidateContact);
                }
                break;
            }
            slotIndex++;
            slot++;
        } while (slotsRemaining > 0);
    }
    if (contactFound != 0) {
        triangleSolvePlaneHeightAtXZ((collisionMathVector3 *)candidateContact.vertices, &point->y, point->x, point->z);
        *contact = candidateContact;
        contact->objectId = objectId;
        contact->slotId = slotId;
        contact->slotIndex = slotIndex;
        contact->objectIndex = objectIndex;
    }
    return contactFound;
}
