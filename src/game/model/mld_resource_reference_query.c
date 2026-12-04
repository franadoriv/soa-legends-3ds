#include "game/model/mld_resource_reference_query.h"

/* UNIT_STATUS: Matching */

extern mldResource *lbl_803473A0;

s32 bMldResourceHasSingleReference(mldResource *resource)
{
    mldResource *current = lbl_803473A0;

    if (lbl_803473A0->modelData == 0) {
        return 0;
    }
    for (;;) {
        if (current == resource) {
            return current->referenceCount == 1;
        }
        if (current->next != 0) {
            current = current->next;
        } else {
            return 0;
        }
    }
}
