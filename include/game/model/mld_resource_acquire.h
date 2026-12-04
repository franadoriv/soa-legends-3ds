#ifndef GAME_MODEL_MLD_RESOURCE_ACQUIRE_H
#define GAME_MODEL_MLD_RESOURCE_ACQUIRE_H

#include "game/model/mld_model_roots.h"

/* [V] The original allocation and clear cover a 0x44-byte resource.
 * [I] The committed resource declaration describes its common prefix. */
typedef struct bMldResourceEntry {
    mldResource base;
    u32 flags;
    u32 cachedHeightBits;
} bMldResourceEntry;

s32 bAcquireMldResourceInternal(char *, char *, mldResource **, void *);
s32 bAcquireMldResourceWithData(char *, char *, mldResource **, void *);
s32 bAcquireMldResourceByName(char *, char *, mldResource **);

#endif
