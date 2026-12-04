#ifndef GAME_SYSTEM_MLL_AND_CREW_FLAGS_H
#define GAME_SYSTEM_MLL_AND_CREW_FLAGS_H

#include "game/file.h"

/* [V] Header count at +4, records at +8 with 0x20 stride, offset at
 * record +0x14 and length at +0x18. Verified from all three accessors.
 * [I] Other fields and the historical container type remain unknown. */
typedef struct mllArchiveEntry {
    u8 filename[0x14];
    u32 dataOffset;
    u32 dataSize;
    u8 unk1C[4];
} mllArchiveEntry;

typedef struct mllArchive {
    u8 unk0[4];
    s16 entryCount;
    u8 unk6[2];
    mllArchiveEntry entries[1];
} mllArchive;

u32 mllCalcTotalSize(mllArchive *archive);
u32 mllGetEntrySize(mllArchive *archive, s32 entryIndex);
void *mllGetEntryData(mllArchive *archive, s32 entryIndex);
BOOL mllIsLoadDone(fioLoadHandle *handle);
fioLoadHandle *mllRequestLoad(const char *path);
void *mllLoadFile(const char *path);
void shipCrewClearActive(s32 crewId);
void shipCrewSetActive(s32 crewId);
void shipCrewRecruit(s32 crewId);
BOOL shipCrewIsActive(s8 crewId);
BOOL shipCrewIsRecruited(s8 crewId);
void texApplyLodBiasIndex(s32 biasIndex);

#endif
