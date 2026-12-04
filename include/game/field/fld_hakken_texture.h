#ifndef GAME_FIELD_FLD_HAKKEN_TEXTURE_H
#define GAME_FIELD_FLD_HAKKEN_TEXTURE_H
#include "game/task.h"
/* [V] Layouts follow 800DDE60-800DE228 and render-state callee accesses.
 * [I] Original names and unused fields remain unknown. */
typedef struct fldDiscoveryVector { f32 x, y, z; } fldDiscoveryVector;
typedef struct fldDiscoveryTextureList { u32 entriesAddress, textureCount; } fldDiscoveryTextureList;
typedef struct fldDiscoveryResource { u8 pad0[0x20]; fldDiscoveryTextureList *textureList; } fldDiscoveryResource;
typedef struct fldDiscoveryScriptContext { u8 pad0[0x30]; fldDiscoveryVector initialTargetPosition; } fldDiscoveryScriptContext;
typedef struct fldDiscoveryWork {
    u8 pad0[0x1C]; f32 alpha;
    u8 pad20[0x18]; fldDiscoveryVector position;
    u8 pad44[0xBC]; fldDiscoveryTextureList *textureList;
    fldDiscoveryVector basePosition;
    u8 pad110[0xB8]; fldDiscoveryResource *resource;
    u8 pad1CC[0xC]; fldDiscoveryScriptContext *scriptContext;
} fldDiscoveryWork;
typedef struct drawTextureRectState {
    u32 flags; s32 attributeAndMask, attributeOrMask; f32 materialAlpha, materialRed, materialGreen, materialBlue;
    s32 sourceBlend, destinationBlend, fogEnabled;
} drawTextureRectState;
typedef struct drawTextureRectVertex { f32 x, y, z, u, v; u32 color; } drawTextureRectVertex;
s32 fldRestoreDiscoveryBasePosition(UnkTask *task);
void drawTextureRect(s32, s32, s32, s32, fldDiscoveryTextureList *, s32, f32, f32);
void hakkenTexture(UnkTask *task);
#endif
