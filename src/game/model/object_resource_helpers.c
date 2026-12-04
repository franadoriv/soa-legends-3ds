/* UNIT_STATUS: Matching */
#include "game/model/object_resource_helpers.h"

extern s32 strncmp(const char *, const char *, u32);
extern s32 strcmp(const char *, const char *);

u32 mldChunkHeaderTags[10] = {
    0x4E4A434D, 0x4E4D444D, 0x4E53534D, 0x4E43414D, 0x4E4C494D,
    0x4E4A4341, 0x4E4A4C49, 0x4E4A544C, 0x4E4A424D, 0
};

/* [V] Code descriptor keys, lengths, suffix groups and packed return values
 * checked against the assigned table. Strings stay inline in the records. */
collisionObjectNameTable collisionObjectNameCodes = {{
    {"GeneralAlpha", 12, 0, "", 0x80000003},
    {"doorwall", 8, 0, "", 0x7A000004},
    {"esahaiti", 8, 0, "", 0x80000005},
    {"fldGansyo", 9, 0, "", 0x78000006},
    {"fldGeneral", 10, 0, "", 0x78000007},
    {"fldGeneralAlpha", 15, 0, "", 0x78000007},
    {"fldGoscript", 11, 0, "", 0x80000008},
    {"fldHakken", 9, 0, "", 0x78000009},
    {"fldHakken2", 10, 0, "", 0x78000009},
    {"fldIsland", 9, 0, "", 0x7800000A},
    {"fldManship", 10, 2, "A", 0x7800000B},
    {"", 0, 2, "B", 0x7800000B},
    {"", 0, 2, "C", 0x7800000B},
    {"", 0, 2, "D", 0x7800000B},
    {"", 0, 2, "E", 0x7800000B},
    {"", 0, 2, "F", 0x7800000B},
    {"fldName", 7, 0, "", 0x8000000C},
    {"fldShip", 7, 0, "", 0x2800000D},
    {"goscript", 8, 0, "", 0x80000008},
    {"hasigo", 6, 2, "1", 0x8000000E},
    {"", 0, 2, "2", 0x8000000F},
    {"", 0, 2, "3", 0x80000010},
    {"house", 5, 0, "", 0x78000011},
    {"housein", 7, 2, "1", 0x78400012},
    {"", 0, 2, "2", 0x78400013},
    {"kisiue", 6, 0, "", 0x80000014},
    {"lockfstn", 8, 0, "", 0x80000015},
    {"man", 3, 0, "", 0x78400016},
    {"moonfish", 8, 0, "", 0x2A820017},
    {"motmv", 5, 0, "", 0x80000018},
    {"motrand", 7, 0, "", 0x80000019},
    {"motrandse", 9, 0, "", 0x8000001A},
    {"motscpt", 7, 0, "", 0x7800001B},
    {"motscptCol", 10, 0, "", 0x8000001C},
    {"noritama", 8, 0, "", 0x7800001D},
    {"objPeopleAct", 12, 0, "", 0x7800001E},
    {"objPlayerAct", 12, 0, "", 0x28000001},
    {"plaDefaultAct", 13, 0, "", 0x28000001},
    {"playersub", 9, 0, "", 0x28000001},
    {"roll", 4, 2, "1", 0x7800001F},
    {"", 0, 3, "ax", 0x78000020},
    {"", 0, 4, "mot", 0x78000021},
    {"rope", 4, 2, "1", 0x80000022},
    {"", 0, 2, "2", 0x80000023},
    {"salenter", 8, 0, "", 0x80000024},
    {"salexit", 7, 0, "", 0x80000025},
    {"salout", 6, 0, "", 0x80000026},
    {"tama", 4, 4, "oti", 0x80000027},
    {"", 0, 3, "ue", 0x80000028},
    {"timingPmot", 10, 0, "", 0x80000029},
    {"treasure", 8, 0, "", 0x78C0002A},
    {"wall", 4, 0, "", 0x7800002B},
    {"wall", 4, 4, "mot", 0x7800002C},
    {"", 0, 3, "uv", 0x7800002D},
    {"zzzz", 4, 0, "", 0xFFFFFFFF}
}, 0};

static inline s32 mldIsChunkHeaderTag(s32 chunkTag)
{
    if (chunkTag > 0) {
        u32 *tag = mldChunkHeaderTags;
        while (*tag != 0 && (u32)chunkTag != *tag) {
            tag++;
        }
        return *tag != 0;
    }
    return 0;
}

void *mldGetChunkPayload(void *data)
{
    s32 hasHeader;
    if (data == 0) {
        return 0;
    }
    hasHeader = mldIsChunkHeaderTag(*(s32 *)data);
    if (hasHeader == 1) {
        data = (u8 *)data + 8;
    }
    return data;
}

s32 mldSkipChunkHeader(void **dataPointer)
{
    void *data = *dataPointer;
    s32 hasHeader;
    if (data == 0) {
        *dataPointer = 0;
        return 0;
    }
    hasHeader = mldIsChunkHeaderTag(*(s32 *)data);
    if (hasHeader == 1) {
        *dataPointer = (u8 *)data + 8;
    }
    return hasHeader;
}

u32 collisionLookupObjectCode(const char *objectName)
{
    collisionObjectNameEntry *entry = collisionObjectNameCodes.entries;
    const char *nameCursor = objectName;
    s32 remainingEntries = 55;
    do {
        s32 prefixInitial = (s8)entry->namePrefix[0];
        s32 nameInitial = (s8)nameCursor[0];
        if (prefixInitial == nameInitial) {
            s32 prefixLength = entry->prefixLength;
            if (prefixLength > 0 && strncmp(nameCursor, entry->namePrefix, prefixLength) == 0) {
                if (nameCursor[prefixLength] == 0 && entry->suffixSize == 0) {
                    return entry->collisionCode;
                }
                if (nameCursor[prefixLength] != 0 && entry->suffixSize > 0) {
                    nameCursor += prefixLength;
                    do {
                        if (strcmp(nameCursor, entry->suffix) == 0) {
                            return entry->collisionCode;
                        }
                        remainingEntries--;
                        entry++;
                    } while (entry->prefixLength == 0 && remainingEntries > 0);
                    nameCursor = objectName;
                    remainingEntries++;
                    entry--;
                }
            }
        } else if (prefixInitial > nameInitial) {
            break;
        }
        entry++;
    } while (--remainingEntries > 0);
    return 0xFFFFFFFF;
}
