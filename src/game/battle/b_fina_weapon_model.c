#include "game/battle/b_fina_weapon_model.h"

extern UnkTask *lbl_80309700[12];
extern bFinaWeaponStatsView *lbl_80309DE4[12];
extern bFinaWeaponNamePoolView lbl_802B04C8;
extern s32 bParseResourceFileName(char *, s32 *);
extern void fn_8008F75C(char *, char *, char *, const char *);
extern s32 strcmp(const char *, const char *);
extern s32 sprintf(char *, const char *, ...);

const char bFinaWeaponEmptyString[8] = "";

s32 bFinaWeaponMatchesResourceId(s32 resourceId)
{
    char fileName[32];
    /* [V] The classifier can leave this original SP+8 output unwritten. */
    s32 parsedResourceId;
    bFinaWeaponBuildModelFileName(fileName);
    if (strcmp(fileName, bFinaWeaponEmptyString) != 0) {
        bParseResourceFileName(fileName, &parsedResourceId);
        return resourceId == parsedResourceId;
    }
    return 0;
}

void bFinaWeaponBuildModelFileName(char *fileName)
{
    char errorMessage[256];
    bFinaWeaponNamePoolView *namePool = &lbl_802B04C8;
    s16 actorSlot = -1;
    s32 slotIndex;
    s16 modelId;
    for (slotIndex = 0; slotIndex < 12; slotIndex++) {
        if (lbl_80309700[slotIndex] != 0) {
            bFinaWeaponActorWorkView *actorWork = lbl_80309700[slotIndex]->unk24;
            if (actorWork->modelId == 2 && actorWork->slotId < 4) {
                actorSlot = slotIndex;
                break;
            }
        }
    }
    if (actorSlot != -1) {
        s16 weaponId = lbl_80309DE4[actorSlot]->weaponId;
        modelId = weaponId;
        modelId -= 22;
        if ((s16)modelId < 10 || (s16)modelId > 25) {
            modelId = 10;
            sprintf(errorMessage, namePool->invalidWeaponIdFormat, weaponId);
            fn_8008F75C(namePool->invalidModelIdTitle, errorMessage, namePool->resumeInstruction, bFinaWeaponEmptyString);
        }
        sprintf(fileName, namePool->modelFileNameFormat, modelId);
    } else {
        sprintf(fileName, bFinaWeaponEmptyString);
    }
}

s32 bFinaWeaponGetModelId(s16 actorSlot)
{
    char errorMessage[256];
    bFinaWeaponNamePoolView *namePool = &lbl_802B04C8;
    s16 weaponId = lbl_80309DE4[actorSlot]->weaponId;
    s32 modelId = weaponId - 22;
    if ((s16)modelId < 10 || (s16)modelId > 25) {
        modelId = 10;
        sprintf(errorMessage, namePool->invalidWeaponIdFormat, weaponId);
        fn_8008F75C(namePool->invalidModelIdTitle, errorMessage, namePool->resumeInstruction, bFinaWeaponEmptyString);
    }
    return modelId;
}
