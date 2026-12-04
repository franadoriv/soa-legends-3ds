#include "game/field/fld_wall_passage.h"

extern void mapUpdateObjectVisibility(fldWallPassageWork *);
extern void mapReleaseTaskRecordAndCollider(UnkTask *);
extern void pchangemot(UnkTask *);
extern void texLoadTexList(void *);
extern void texListRelease(void *, s32);
extern void actorDrawMotion(fldWallPassageWork *);
extern void modelClearTextureClamp(void *);
extern void modelOffsetUv(void *, s16, s16, s32);
extern s32 scptTskInit(UnkTask *);
extern s32 scptTskUpdateActor(void *);
extern void scptTskReleaseActor(void *);
extern void fn_8029CE6C(s32, s32, s32, s32, s32, s32);
extern fldWallColliderHit *collisionFindFirstHit(void *);
extern fldWallColliderHit *colliderFindNextHit(void *, fldWallColliderHit *);
extern void scptStartActorEvent(u16);
extern s32 colliderTestOverlap(void *, void *);
extern void debugPrintf(const char *, ...);
extern void mapSetGroundObjectIds(u32, u32);
extern void fldShipSetPositionAndHeading(vec3f *, s32 *);
extern fldWallPassageWork *lbl_80347450;
extern fldWallSceneView lbl_80311AC0;
extern s32 lbl_80347564;

/* [V] The existing diagnostic and its one trailing padding byte. */
const char fldWallMissingExitMessage[23] = "NOT FOUND SALEXIT : %d";
__declspec(section ".rodata") const u8 gap_04_802B24C7_rodata = 0;

#define ARGUMENT(p, i) ((p)->count > (i) ? (p)->values[i] : 0)

static inline fldWallRecord *fldWallFindRecordById(fldWallRecordList *records, u16 objectId)
{
    u32 count = records->count;
    fldWallRecord *entry = records->records;
    while ((s32)count != 0) {
        if ((u16)entry->id == objectId) return entry;
        entry++;
        count--;
    }
    return 0;
}

void wallmot(UnkTask *task)
{
    fldWallPassageWork *work = task->unk24;
    s32 drawOrder;
    mapUpdateObjectVisibility(work);
    switch (task->unk19[0]) {
    case 0:
    case 0xFE:
        if (work->textureList != 0) texLoadTexList(work->textureList);
        work->motion = (void *)ARGUMENT(work->record->motions, 0);
        work->secondaryMotion = (void *)ARGUMENT(work->record->motions, 1);
        work->motionSpeed = (f32)ARGUMENT(work->record->parameters, 8) / 100.0f;
        drawOrder = ARGUMENT(work->record->parameters, 3);
        if (drawOrder > 0) task->unk20 = -10000.0f + drawOrder;
        task->unk19[0] = 10;
        break;
    case 10:
        actorDrawMotion(work);
        break;
    case 0xFF:
        if (work->textureList != 0) texListRelease(work->textureList, 0);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

void walluv(UnkTask *task)
{
    fldWallPassageWork *work = task->unk24;
    s32 drawOrder, axisMode;
    s16 uOffset, vOffset;
    mapUpdateObjectVisibility(work);
    switch (task->unk19[0]) {
    case 0:
    case 0xFE:
        if (work->textureList != 0) texLoadTexList(work->textureList);
        modelClearTextureClamp(work->model);
        scptTskInit(task);
        work->motion = (void *)ARGUMENT(work->record->motions, 0);
        work->secondaryMotion = (void *)ARGUMENT(work->record->motions, 1);
        work->motionSpeed = (f32)ARGUMENT(work->record->parameters, 10) / 100.0f;
        drawOrder = ARGUMENT(work->record->parameters, 3);
        if (drawOrder > 0) task->unk20 = -10000.0f + drawOrder;
        task->unk19[0] = 10;
        break;
    case 10:
        if (lbl_80311AC0.previousSceneNumber == 0x74 && (s32)lbl_80311AC0.scenePart == 0x63 && work->visibilityOffset <= -1.0f) {
            scptTskUpdateActor(task->unk24);
            break;
        }
        uOffset = ARGUMENT(work->record->parameters, 8);
        vOffset = ARGUMENT(work->record->parameters, 9);
        axisMode = -1;
        if (uOffset != 0 && vOffset != 0) axisMode = 2;
        else if (uOffset != 0) axisMode = 0;
        else if (vOffset != 0) axisMode = 1;
        if (axisMode != -1) modelOffsetUv(work->model, uOffset, vOffset, axisMode);
        if (scptTskUpdateActor(task->unk24) == 0) {
            if (ARGUMENT(work->record->parameters, 4) & 4) {
                fn_8029CE6C(6, 0x80, 0, 6, 0x80, 1);
                actorDrawMotion(work);
                fn_8029CE6C(4, 0, 0, 7, 0, 1);
            } else {
                actorDrawMotion(work);
            }
        }
        break;
    case 0xFF:
        if (work->textureList != 0) texListRelease(work->textureList, 0);
        scptTskReleaseActor(task->unk24);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

/* [V] Both reference callbacks contain only blr. */
void hikaritubu(UnkTask *task) {}
void housi(UnkTask *task) {}

void kyoriA(UnkTask *task)
{
    pchangemot(task);
}

void salout(UnkTask *task)
{
    fldWallColliderHit *hit;
    s32 controlledActorInside;
    switch (task->unk19[0]) {
    case 0:
    case 0xFE:
        if (lbl_80347450 == 0) break;
        hit = collisionFindFirstHit(((fldWallPassageWork *)task->unk24)->collider);
        if (hit != 0) {
            do {
                if (lbl_80347450->objectId == hit->objectId) task->unk19[0] = 10;
                hit = colliderFindNextHit(((fldWallPassageWork *)task->unk24)->collider, hit);
            } while (hit != 0);
        }
        break;
    case 10:
        if (lbl_80347450 == 0) break;
        controlledActorInside = 0;
        hit = collisionFindFirstHit(((fldWallPassageWork *)task->unk24)->collider);
        if (hit != 0) {
            do {
                if (lbl_80347450->objectId == hit->objectId) controlledActorInside = 1;
                hit = colliderFindNextHit(((fldWallPassageWork *)task->unk24)->collider, hit);
            } while (hit != 0);
        }
        if (controlledActorInside == 0) {
            scptStartActorEvent(((fldWallPassageWork *)task->unk24)->objectId);
            task->unk19[0] = 0;
        }
        break;
    case 0xFF:
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

void salexit(UnkTask *task)
{
    switch (task->unk19[0]) {
    case 0xFE:
    case 0xFF:
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

/* NON_MATCHING: salenter - Lookup and callback registers differ after loop/goto/inline-helper, signedness, declaration-order, register-local, inline-off and scheduling-off probes; missing exits, collision checks and coordinate transfer reviewed. */
void salenter(UnkTask *task)
{
    s32 heading;
    vec3f position;
    fldWallPassageWork *work;
    fldWallRecord *exitRecord, *entryRecord;
    u32 destinationGroundId;
    u16 entryHeading, exitHeading;
    switch (task->unk19[0]) {
    case 0:
    case 0xFE:
        work = task->unk24;
        exitRecord = fldWallFindRecordById(work->recordList, ARGUMENT(work->record->parameters, 8));
        work->exitRecord = exitRecord;
        if (exitRecord == 0) {
            /* [V] The reference supplies no additional diagnostic argument. */
            debugPrintf(fldWallMissingExitMessage);
        }
        task->unk19[0] = 1;
        task->unk20 = -10000.0f;
        break;
    case 1:
        if (lbl_80347450 == 0 || lbl_80347450->collider == 0) break;
        work = task->unk24;
        if (colliderTestOverlap(work->collider, lbl_80347450->collider) == 0) break;
        entryRecord = work->record;
        position.x = lbl_80347450->position.x - entryRecord->position.x;
        position.y = lbl_80347450->position.y - entryRecord->position.y;
        position.z = lbl_80347450->position.z - entryRecord->position.z;
        entryHeading = (s32)(182.04445f * entryRecord->headingDegrees);
        heading = (u16)lbl_80347450->heading - entryHeading;
        exitRecord = ((fldWallPassageWork *)task->unk24)->exitRecord;
        destinationGroundId = ARGUMENT(exitRecord->parameters, 8);
        mapSetGroundObjectIds(destinationGroundId, ARGUMENT(exitRecord->parameters, 9));
        if (lbl_80347450->groundContact != 0) {
            lbl_80347450->groundContact->objectId = destinationGroundId;
            lbl_80347450->groundContact->objectIndex = -1;
            lbl_80347450->groundContact->slotIndex = -1;
        }
        exitHeading = (s32)(182.04445f * exitRecord->headingDegrees);
        vecRotateY(&position, &position, exitHeading - entryHeading);
        position.x = exitRecord->position.x + position.x;
        position.y = exitRecord->position.y + position.y;
        position.z = exitRecord->position.z + position.z;
        heading = exitHeading + heading;
        fldShipSetPositionAndHeading(&position, &heading);
        break;
    case 0xFF:
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

void stage0122(UnkTask *task)
{
    switch (task->unk19[0]) {
    case 0:
    case 0xFE:
        if (lbl_80347450 != 0) {
            lbl_80347564 = 1;
            task->unk19[0] = 1;
        }
        break;
    case 1:
        break;
    case 0xFF:
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}
