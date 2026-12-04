#ifndef GAME_GRAPHICS_TEXLIST_H
#define GAME_GRAPHICS_TEXLIST_H

#include "types.h"

/* [V] Pointer and word4 tests checked in the complete52-byte reference.
 * [I] Partial layout; historical context type remains unknown. */
typedef struct texListView { u32 texturesAddress, textureCount; } texListView;

void texSetTextureListIfNotEmpty(texListView *);

#endif
