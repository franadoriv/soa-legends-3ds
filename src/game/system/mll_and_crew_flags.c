#include "game/system/mll_and_crew_flags.h"
#include "game/system/fio.h"

extern BOOL shipCrewIsValidId(s32);
extern void shipRecalcStats(void);
extern void fn_80296BE4(f32, s32, s32, s32);
extern u32 lbl_80310B3C[];
extern s32 lbl_80313698[3];

/* [V] The assigned 0x40-byte table is sixteen floats, not pointers:
 * texApplyLodBiasIndex reads it with lfsx. Values checked against the reference. */
f32 texLodBiasTable[16] = {
    -4.0f, -4.0f, -2.66f, -1.33f, 0.0f, 0.5f, 1.0f, 1.5f,
    2.0f, 2.29f, 2.57f, 2.86f, 3.15f, 3.43f, 3.72f, 3.99f
};

/* NON_MATCHING: mllCalcTotalSize - Loop induction and unrolled loads differ after embedded-array, local-base and integer-address probes; signed counts and modulo-32-bit totals are preserved. */
u32 mllCalcTotalSize(mllArchive *archive)
{
    s32 count = archive->entryCount;
    u32 size = 0;
    s32 i;
    mllArchiveEntry *entries = archive->entries;
    for (i = 0; i < count; i++) {
        size += entries[i].dataSize;
    }
    size = (u32)count * 0x20 + size;
    size = size + 8;
    return size;
}

u32 mllGetEntrySize(mllArchive *archive, s32 entryIndex)
{
    return archive->entries[entryIndex].dataSize;
}

void *mllGetEntryData(mllArchive *archive, s32 entryIndex)
{
    return (void *)(archive->entries[entryIndex].dataOffset + (u32)archive);
}

BOOL mllIsLoadDone(fioLoadHandle *handle)
{
    return fioIsLoadDone(handle);
}

fioLoadHandle *mllRequestLoad(const char *path)
{
    return fioRequestLoad(path);
}

void *mllLoadFile(const char *path)
{
    return akFioLoadFile(path);
}

/* NON_MATCHING: shipCrewClearActive - Mask/load scheduling and scratch registers differ after compound, explicit-mask and pointer-local probes; validation and the exact bit clear are preserved. */
void shipCrewClearActive(s32 crewId)
{
    if (shipCrewIsValidId(crewId)) {
        crewId += 0x425;
        lbl_80310B3C[(u32)crewId >> 5] &= ~(1U << (crewId & 31));
    }
}

void shipCrewSetActive(s32 crewId)
{
    if (shipCrewIsValidId(crewId)) {
        u32 bit = (u32)crewId + 0x425;
        lbl_80310B3C[bit >> 5] |= 1U << (bit & 31);
    }
}

void shipCrewRecruit(s32 crewId)
{
    BOOL activationValue;
    activationValue = (u32)crewId;
    if (shipCrewIsValidId(crewId)) {
        u32 bit = (u32)activationValue + 0x40F;
        lbl_80310B3C[bit >> 5] |= 1U << (bit & 31);
        if (shipCrewIsValidId(crewId)) {
            activationValue = 0;
            if (shipCrewIsValidId(crewId)) {
                u32 pairedActiveBit = (s32)(s8)(crewId ^ 1) + 0x425;
                u32 bitValue = 1;
                u32 pairedActiveMask = (bitValue << (pairedActiveBit & 31)) & lbl_80310B3C[pairedActiveBit >> 5];
                /* [V] Materialize the unsigned nonzero boolean as in the
                 * inlined query, before testing it for zero. */
                if ((((0U - pairedActiveMask) | pairedActiveMask) >> 31) == 0) {
                    activationValue = bitValue;
                }
            }
            if (activationValue != 0) {
                shipCrewSetActive(crewId);
            }
        }
        shipRecalcStats();
    }
}

BOOL shipCrewIsActive(s8 crewId)
{
    u32 bit = (s32)crewId + 0x425;
    return (lbl_80310B3C[bit >> 5] & (1U << (bit & 31))) != 0;
}

BOOL shipCrewIsRecruited(s8 crewId)
{
    u32 bit = (s32)crewId + 0x40F;
    return (lbl_80310B3C[bit >> 5] & (1U << (bit & 31))) != 0;
}

void texApplyLodBiasIndex(s32 biasIndex)
{
    f32 lodBias = texLodBiasTable[biasIndex];
    fn_80296BE4(lodBias, lbl_80313698[0], lbl_80313698[1], lbl_80313698[2]);
}
