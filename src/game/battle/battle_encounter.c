#include "game/battle/battle_encounter.h"
#include "game/system/fio.h"
#include "game/memory.h"
#include "game/system/mem_string.h"

#ifdef PORT_GUEST
/* SOAL_NO_ENCOUNTERS (port/host/debug.c): no random encounters, a testing aid. */
extern int port_no_encounters(void);
/* The menu's multipliers of the random encounters (port/host/debug.c): the decision at a frame. */
extern s32 port_encounter_roll(s32 sky, s32 counter, s32 rate, s32 rateScale, s32 roll, s32 game);
#endif

extern battleEncounterTextPoolView lbl_802B1300;
extern battleEncounterRequestView lbl_803097F0;
extern battleEncounterResourceBankView lbl_803098C8;
extern battleEncounterRateSettingsView lbl_8030B4D4;
extern battleEncounterVariantView lbl_80310A1C;
extern battleEncounterFlagView lbl_80310B3C;
extern battleEncounterSceneView lbl_80311AC0;
extern s32 lbl_80346CD0, lbl_80346CD4;
extern void *lbl_80346D20, *lbl_80346D24;
/* [V] D20/D24 separate this external pair from the owned small BSS. */
extern s32 lbl_80346D28[2];
extern s32 lbl_803473C8;
extern u32 lbl_803473CC, lbl_803473D0, lbl_803473D4;
extern s32 lbl_803473D8, lbl_803473DC, lbl_803473E4;
extern s32 lbl_80347408;
extern u16 lbl_8034740E;
extern f32 lbl_80347410;
extern s32 lbl_80347440, lbl_80347444;
extern void *lbl_80347450;
extern s32 lbl_80347464;
extern char *lbl_8034746C;
extern void *lbl_803474B8;
extern battleEncounterGroup *lbl_803474BC;
extern s32 lbl_80347504;

extern void bStagePrepareResourceRequests(s16 stageResourceId);
extern s32 battleSelectEncounterTables(void);
extern s32 fldPlayerGetStateCategory(void);
extern s32 mldGetLoadGate(void);
extern void memSetAllocationCategory(u32 category, void *data);
extern s32 fn_801F53A4(u16 formationChoice);
extern s32 rand(void);
extern s32 sprintf(char *dest, const char *format, ...);

static u8 battleEncounterParameterBackup[0x2000];
/* [V] MWCC emits tentative definitions in reverse declaration order.
 * The halfword precedes two padding bytes and the float in .sbss. */
static f32 battleEncounterRollTotal;
static u16 battleEncounterPreloadedGroup;

static inline void release_bank(void)
{
    s32 fileIndex;

    if (lbl_803473DC != 0) {
        for (fileIndex = 0; fileIndex < lbl_803098C8.fileCount; fileIndex++) {
            if (lbl_803098C8.loadedData[fileIndex] != 0) {
                memFree(lbl_803098C8.loadedData[fileIndex]);
                lbl_803098C8.loadedData[fileIndex] = 0;
            } else {
                fioCloseFile(lbl_803098C8.loadRequests[fileIndex]);
            }
        }
    }
}

/* NON_MATCHING: battleUpdateFieldEncounter - pass 1: typed bank/group indexing and register allocation remain different; all branches and ordered/unordered float tests reviewed. */
s32 battleUpdateFieldEncounter(void)
{
    f32 remainingWeight;
    f32 encounterThreshold;
    f32 encounterRoll;
#ifdef PORT_GUEST
    f32 undividedRoll;
#endif
    s32 encounterStarts;
    s32 entryIndex;
    s32 encounterReady;
    s32 battleEntryKind;
    s32 encounterBlocked;
    s32 scriptedControlBlocked;
    s32 playerControlBlocked;
    s32 stageResourceId;
    s8 rateScale;
    u16 encounterGroupIndex;
    u32 eventEncounterId;
    battleEncounterGroup *encounterGroups;
    battleEncounterGroup *nextGroup;
    battleEncounterChoice *formationChoice;

    if (lbl_803473D4 == 1) {
        lbl_803473D4 = 0;
        if (lbl_803473DC != 0) {
            release_bank();
        }
        eventEncounterId = -1;
        lbl_803473DC = 0;
        lbl_80346D28[0] = 0;
        battleEncounterRollTotal = 0.0f;
        if (lbl_803473D0 != 0) {
            eventEncounterId = lbl_803473CC;
        }
        lbl_803473D0 = eventEncounterId;
        lbl_803097F0.eventEncounterId = eventEncounterId;
        lbl_803097F0.formationIndex = lbl_803473CC;
        lbl_803097F0.stageResourceId = lbl_803473C8;
        bStagePrepareResourceRequests((s16)lbl_803473C8);
        return lbl_803473D0 == (u32)-1 ? 1 : 2;
    }
    if (lbl_80347408 == 1 || (lbl_80310B3C.flags80 & 2) ||
        (lbl_80310B3C.flags88 & 0x80)) {
        if (lbl_803473DC != 0) {
            release_bank();
            lbl_803473DC = 0;
            lbl_80346D28[0] = 0;
            battleEncounterRollTotal = 0.0f;
        }
        lbl_80310B3C.flags88 &= ~0x80;
        return 0;
    }
#ifdef PORT_GUEST
    if (port_no_encounters()) {
        return 0;
    }
#endif
    if (lbl_80347450 == 0) {
        return 0;
    }
    if (lbl_803473E4 == 1) {
        return 0;
    }
    /* [V] Every path reaching 800C1E2C has r3 set to lbl_80310B3C
     * at 800C1D40; the other predecessor returns through 800C1DE8. */
    encounterBlocked = 1;
    scriptedControlBlocked = encounterBlocked;
    playerControlBlocked = encounterBlocked;
    if (lbl_80347444 != 1 && !(lbl_80310B3C.flags84 & 0x80000000)) {
        playerControlBlocked = 0;
    }
    if (playerControlBlocked == 0 && lbl_80347440 != -1) {
        scriptedControlBlocked = 0;
    }
    if (scriptedControlBlocked == 0 && lbl_80347504 != 1) {
        encounterBlocked = 0;
    }
    if (encounterBlocked != 0) {
        return 0;
    }
    if (mldGetLoadGate() == 1) {
        return 0;
    }
    if (lbl_80311AC0.sceneNumber == 99) {
        if (lbl_80346CD0 == 0) {
            return 0;
        }
        if (battleSelectEncounterTables() == 1) {
            release_bank();
            lbl_803473DC = 0;
            lbl_80346D28[0] = 0;
            battleEncounterRollTotal = 0.0f;
        }
    }
    if (lbl_803474BC == 0) {
        return 0;
    }
    if (lbl_80347464 != 1 && fldPlayerGetStateCategory() != 0) {
        lbl_80347410 = 0.0f;
        return 0;
    }
    encounterGroupIndex = lbl_80346CD4;
    if (lbl_80311AC0.sceneNumber != 99) {
        encounterGroupIndex = lbl_8034740E;
    }
    battleEntryKind = 0;
    switch (lbl_803473DC) {
    case 0:
        if (encounterGroupIndex >= 1 && encounterGroupIndex <= 8 && lbl_80347410 != 0.0f) {
            encounterGroups = lbl_803474BC;
            lbl_80347410 = 0.0f;
            lbl_80346D28[0] = (s32)((u32)lbl_80346D28[0] + 1U);
            nextGroup = &encounterGroups[encounterGroupIndex];
            rateScale = lbl_8030B4D4.encounterRateScale;
            encounterThreshold = ((f32)lbl_80346D28[0] - 30.0f) *
                        ((f32)nextGroup[-1].encounterRate / 14400.0f);
            if (rateScale != -1) {
                encounterThreshold *= (f32)rateScale / 50.0f;
            }
            /* [V] Bare bge skips this clamp for unordered results. */
            if (encounterThreshold < 0.0f) {
                encounterThreshold = 0.0f;
            }
            encounterThreshold *= 0.5f;
            encounterRoll = 100.0f * (0.000030517578125f * (f32)rand()) - 50.0f;
            if (encounterRoll < 0.0f) {
                encounterRoll = 100.0f + encounterRoll;
            }
#ifdef PORT_GUEST
            undividedRoll = encounterRoll;
#endif
            if (lbl_80346D28[0] >= 480) {
                /* [V] mulli wraps before signed /480. Its quotient can be
                 * zero after wrapping: retain the reference's float /0. */
                encounterRoll /= (f32)((s32)((u32)lbl_80346D28[0] * 6U) / 480);
            }
            battleEncounterRollTotal += encounterRoll;
            /* [V] cror(eq,gt,eq) rejects only ordered >=, so NaN enters. */
            encounterStarts = !(encounterRoll >= encounterThreshold);
#ifdef PORT_GUEST
            encounterStarts = port_encounter_roll(lbl_80311AC0.sceneNumber == 99, lbl_80346D28[0],
                                                  nextGroup[-1].encounterRate, rateScale,
                                                  (s32)(undividedRoll * 65536.0f), encounterStarts);
#endif
            if (encounterStarts) {
                battleEncounterPreloadedGroup = 0;
                if (nextGroup[-1].stageResourceId != 0) {
                    stageResourceId = (s16)nextGroup[-1].stageResourceId;
                    do {
                        remainingWeight = 100.0f;
                        formationChoice = nextGroup[-1].choices;
                        encounterReady = 0;
                        for (entryIndex = 0; remainingWeight > 0.0f && entryIndex < 32; entryIndex++, formationChoice++) {
                            if ((f32)formationChoice->weight >= remainingWeight *
                                (0.000030517578125f * (f32)rand()) &&
                                (lbl_80311AC0.sceneNumber != 99 || lbl_80310A1C.sceneVariant > 4 ||
                                 fn_801F53A4(formationChoice->formationIndex) != 0)) {
                                lbl_803097F0.eventEncounterId = -1;
                                encounterReady = 1;
                                lbl_803097F0.stageResourceId = stageResourceId;
                                lbl_803097F0.formationIndex = nextGroup[-1].choices[entryIndex].formationIndex;
                                bStagePrepareResourceRequests(stageResourceId);
                                battleEncounterPreloadedGroup = encounterGroupIndex;
                                battleEntryKind = 1;
                                lbl_80346D28[0] = 0;
                                lbl_803098C8.fileCount = 0;
                                break;
                            }
                            remainingWeight -= (f32)formationChoice->weight;
                        }
                    } while (encounterReady == 0);
                }
            }
        }
        break;
    case 10:
        battleEncounterRollTotal = 100.0f;
        if (encounterGroupIndex != 0) {
            if (encounterGroupIndex != battleEncounterPreloadedGroup) {
                release_bank();
                lbl_803473DC = 0;
            } else {
                encounterReady = 1;
                for (entryIndex = 0; entryIndex < lbl_803098C8.fileCount; entryIndex++) {
                    if (lbl_803098C8.loadedData[entryIndex] == 0) {
                        if (fioIsLoadDone(lbl_803098C8.loadRequests[entryIndex]) == 1) {
                            lbl_803098C8.loadedData[entryIndex] = fioTakeLoadedData(lbl_803098C8.loadRequests[entryIndex]);
                        } else {
                            encounterReady = 0;
                        }
                    }
                }
                if (encounterReady == 1) {
                    for (entryIndex = 0; entryIndex < lbl_803098C8.fileCount; entryIndex++) {
                        if (lbl_803098C8.loadedData[entryIndex] != 0) {
                            memSetAllocationCategory(2, lbl_803098C8.loadedData[entryIndex]);
                        }
                    }
                    battleEntryKind = 1;
                    lbl_803473DC = 0;
                }
            }
        }
        break;
    }
    return battleEntryKind;
}

void battleReleaseFieldEncounterResources(void)
{
    if (lbl_803473DC != 0) {
        release_bank();
    }
    if (lbl_80346D20 != 0 && lbl_803474B8 != 0) {
        memCopy(battleEncounterParameterBackup, lbl_803474B8, 0x2000);
        lbl_803474B8 = battleEncounterParameterBackup;
    }
    if (lbl_80346D20 != 0) {
        memFree(lbl_80346D20);
    }
    /* [V] The second free is also guarded by D20, reloaded after the call. */
    if (lbl_80346D20 != 0) {
        memFree(lbl_80346D24);
    }
    lbl_80346D24 = 0;
    lbl_80346D20 = 0;
    lbl_80346CD0 = 0;
}

void battleLoadEncountTables(void)
{
    char groupPath[64];
    char dataPath[64];
    battleEncounterTextPoolView *pathFormats = &lbl_802B1300;

    lbl_803474BC = 0;
    lbl_80346D24 = 0;
    lbl_803474B8 = 0;
    lbl_80346D20 = 0;
    if (lbl_80311AC0.sceneNumber != 99) {
        sprintf(groupPath, pathFormats->groupPathFormat, lbl_8034746C,
                lbl_80311AC0.sceneNumber, lbl_80311AC0.sceneSuffix);
        sprintf(dataPath, pathFormats->parameterPathFormat, lbl_8034746C,
                lbl_80311AC0.sceneNumber, lbl_80311AC0.sceneSuffix);
    } else {
        /* [V] "%sa%03da.ect" takes a number the console's call does not pass: its %03d reads r6, which
         * still holds the scene number (99) loaded for the comparison above (800C24F4), so the file is
         * a099a.ect. Passed here, or the sky map has no encounter tables and its first encounter faults. */
        sprintf(groupPath, pathFormats->worldGroupPathFormat, lbl_8034746C, lbl_80311AC0.sceneNumber);
        sprintf(dataPath, pathFormats->worldParameterPathFormat, lbl_8034746C, lbl_80311AC0.sceneNumber);
    }
    if (dvdFileExists(groupPath) == 1) {
        if (dvdFileExists(dataPath) == 0) {
            debugPrintf(pathFormats->missingParametersMessage, dataPath);
        }
        lbl_80346D24 = akFioLoadFile(groupPath);
        lbl_80346D20 = akFioLoadFile(dataPath);
        if (lbl_80311AC0.sceneNumber != 99) {
            lbl_803474B8 = lbl_80346D20;
            lbl_803474BC = lbl_80346D24;
        }
    } else {
        if (dvdFileExists(dataPath) == 1) {
            debugPrintf(pathFormats->missingGroupsMessage, groupPath);
        }
    }
    lbl_80346CD0 = 0;
    lbl_80346D28[0] = 0;
    lbl_803473D4 = 0;
    lbl_803473DC = 0;
    lbl_803473D8 = -1;
    battleEncounterRollTotal = 0.0f;
    lbl_80310B3C.flags88 &= ~0x80;
}
