#include "game/battle/battle_encounter_selection.h"

extern s32 lbl_803473C8;
extern s32 lbl_803473CC;
extern s32 lbl_803473D0;
extern s32 lbl_803473D4;
extern s32 lbl_803473D8;

extern const char lbl_802B130C[];
extern u8 lbl_80310A1C[];
extern battleEncounterSceneState lbl_80311AC0;
extern s32 lbl_80311AD4[11];
extern s32 lbl_80346CD8;
extern u8 *lbl_80346D20;
extern u8 *lbl_80346D24;
extern void *lbl_803474B8;
extern battleEncounterGroupHeader *lbl_803474BC;

extern void debugPrintf(const char *format, ...);

/* [V] scptCmdRequestBattle passes four fctiwz results (or 0x7FFFFFFF) at
 * 0x801FF350 and discards R3, then returns its own zero. */
void battleRequestEncounter(s32 useRequestedGroup, s32 groupIndex, s32 resourceId, s32 transitionId)
{
    lbl_803473D0 = useRequestedGroup;
    lbl_803473D4 = 1;
    lbl_803473CC = groupIndex;
    lbl_803473C8 = resourceId;
    lbl_803473D8 = transitionId;
}

/* NON_MATCHING: battleSelectEncounterTables - pass 1: The default path explicitly reconstructs the caller-proven R31 value and wrapped address arithmetic; this adds instructions to the original inherited-register path. */
s32 battleSelectEncounterTables(void)
{
    u32 variantGroup;
    u32 tableIndex;
    s8 sceneVariant;
    s32 tablesChanged;
    battleEncounterTableOffsetEntry *offsetEntry;
    battleEncounterGroupHeader *encounterGroups;
    void *encounterParameters;

    if (lbl_80311AC0.sceneNumber != 99) {
        encounterGroups = (battleEncounterGroupHeader *)lbl_80346D24;
        encounterParameters = lbl_80346D20;
    } else {
        if (lbl_80346CD8 < 1 || lbl_80346CD8 > 15) {
            lbl_803474BC = 0;
            lbl_803474B8 = 0;
            return 0;
        }

        sceneVariant = (s8)lbl_80310A1C[6];
        if (sceneVariant == 0) {
            variantGroup = 0;
        } else if (sceneVariant == 1) {
            variantGroup = 1;
        } else if (sceneVariant == 2) {
            variantGroup = 2;
        } else if (sceneVariant == 3) {
            variantGroup = 3;
        } else if (sceneVariant == 4) {
            variantGroup = 4;
        } else if (sceneVariant == 5 || sceneVariant == 7) {
            variantGroup = 5;
        } else if (sceneVariant == 6) {
            variantGroup = 6;
        } else if (sceneVariant == 12) {
            variantGroup = 8;
        } else if ((sceneVariant >= 8 && sceneVariant <= 11) ||
                   (sceneVariant >= 14 && sceneVariant <= 16)) {
            variantGroup = 7;
        } else {
            debugPrintf(lbl_802B130C);
            /* [V] The sole call chain 80101828 -> 800C1C24 carries
             * this address in R31 (80101860, 80101A58, 800C1EB8). */
            variantGroup = (u32)lbl_80311AD4;
        }

        /* [V] mulli/add/slwi retain only 32 bits. Integer address formation
         * preserves their wrap even for the inherited pointer-valued group;
         * it must not become signed overflow or an unbounded C array index. */
        tableIndex = (u32)lbl_80346CD8 - 1U;
        offsetEntry = (battleEncounterTableOffsetEntry *)
            ((u32)lbl_80346D20 + tableIndex * (u32)sizeof(*offsetEntry));
        encounterParameters = (void *)((u32)lbl_80346D20 + offsetEntry->relativeOffset);

        tableIndex = variantGroup * 15U + (u32)lbl_80346CD8 - 1U;
        offsetEntry = (battleEncounterTableOffsetEntry *)
            ((u32)lbl_80346D24 + tableIndex * (u32)sizeof(*offsetEntry));
        encounterGroups = (battleEncounterGroupHeader *)
            ((u32)lbl_80346D24 + offsetEntry->relativeOffset);
    }

    tablesChanged = encounterGroups != lbl_803474BC || encounterParameters != lbl_803474B8;
    if ((encounterGroups->resourceIdBytes[0] == 0x44 && encounterGroups->resourceIdBytes[1] == 0x4D) ||
        encounterGroups->encounterRate == 0) {
        lbl_803474BC = 0;
        lbl_803474B8 = 0;
        return 0;
    }
    lbl_803474BC = encounterGroups;
    lbl_803474B8 = encounterParameters;
    return tablesChanged;
}
