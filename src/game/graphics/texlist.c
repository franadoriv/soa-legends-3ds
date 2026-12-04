/* UNIT_STATUS: Matching */
#include "game/graphics/texlist.h"

extern s32 fn_80299040(texListView *);

void texSetTextureListIfNotEmpty(texListView *textureList)
{
    if (textureList != 0 && textureList->textureCount != 0) fn_80299040(textureList);
}
