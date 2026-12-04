#ifndef GAME_MODEL_OBJECT_RESOURCE_HELPERS_H
#define GAME_MODEL_OBJECT_RESOURCE_HELPERS_H

#include "types.h"

/* [V] 0x1C-byte descriptor accesses at 801C8A34-801C8AE8 and the
 * assigned table's 55 records. [I] Original declarations are unknown. */
typedef struct collisionObjectNameEntry {
    char namePrefix[16];
    s16 prefixLength;
    s16 suffixSize;
    char suffix[4];
    u32 collisionCode;
} collisionObjectNameEntry;

typedef struct collisionObjectNameTable {
    collisionObjectNameEntry entries[55];
    u32 unk604;
} collisionObjectNameTable;

extern u32 mldChunkHeaderTags[10];
extern collisionObjectNameTable collisionObjectNameCodes;
void *mldGetChunkPayload(void *data);
s32 mldSkipChunkHeader(void **dataPointer);
u32 collisionLookupObjectCode(const char *objectName);

#endif
