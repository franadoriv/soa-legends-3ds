#include "game/collision/collision_slot_surface_contact.h"
#include "game/collision/collision_geometry.h"

extern const f32 lbl_8034C5A8;

/* ORIGINAL_BUG: collisionSlotFindSurfaceContact - options is the only initialized contact field; kind 1/options 1 leaves polygon unwritten before copying it, and a failed surfaceHeight query leaves surfaceHeight unwritten before use. */
/* NON_MATCHING: collisionSlotFindSurfaceContact - two source forms tried; temporary floating-point registers still differ in the surfaceHeight comparisons. */
s32 collisionSlotFindSurfaceContact(collisionObjectSlot *slot, collisionVector3 *point, collisionContact *contact)
{
    collisionContact candidateContact;
    collisionVector3 queryPosition;
    f32 surfaceHeight;
    f32 verticalDistance;
    f32 nearestVerticalDistance;
    collisionObject *object = slot->objects;
    s32 contactFound = 0;
    s32 objectIndex;

    if (contact->options & 1) {
        candidateContact.options = 1;
        queryPosition.x = point->x;
        queryPosition.y = point->y;
        queryPosition.z = point->z;
        for (objectIndex = 0; objectIndex < slot->objectCount; object++, objectIndex++) {
            if (objectFindContactAtPoint(object, &queryPosition, &candidateContact) != 0) {
                triangleSolvePlaneHeightAtXZ((collisionMathVector3 *)candidateContact.vertices, &surfaceHeight, queryPosition.x, queryPosition.z);
                if (contactFound != 0) {
                    verticalDistance = queryPosition.y - surfaceHeight;
                    if (lbl_8034C5A8 <= verticalDistance && nearestVerticalDistance > verticalDistance) {
                        nearestVerticalDistance = verticalDistance;
                        contact->vertices[0] = candidateContact.vertices[0];
                        contact->vertices[1] = candidateContact.vertices[1];
                        contact->vertices[2] = candidateContact.vertices[2];
                        contact->flags = candidateContact.flags;
                        contact->objectId = object->id;
                        contact->objectIndex = objectIndex;
                        contact->polygon = candidateContact.polygon;
                        point->y = surfaceHeight;
                    }
                } else {
                    nearestVerticalDistance = queryPosition.y - surfaceHeight;
                    if (lbl_8034C5A8 <= nearestVerticalDistance) {
                        contactFound = 1;
                        contact->vertices[0] = candidateContact.vertices[0];
                        contact->vertices[1] = candidateContact.vertices[1];
                        contact->vertices[2] = candidateContact.vertices[2];
                        contact->flags = candidateContact.flags;
                        contact->objectId = object->id;
                        contact->objectIndex = objectIndex;
                        contact->polygon = candidateContact.polygon;
                        point->y = surfaceHeight;
                    }
                }
            }
        }
    } else {
        for (objectIndex = 0; objectIndex < slot->objectCount; object++, objectIndex++) {
            contactFound = objectFindContactAtPoint(object, point, contact);
            if (contactFound == 1) {
                triangleSolvePlaneHeightAtXZ((collisionMathVector3 *)contact->vertices, &point->y, point->x, point->z);
                contact->objectIndex = objectIndex;
                contact->objectId = object->id;
                break;
            }
        }
    }
    return contactFound;
}
