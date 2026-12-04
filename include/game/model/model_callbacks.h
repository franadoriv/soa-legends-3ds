#ifndef GAME_MODEL_MODEL_CALLBACKS_H
#define GAME_MODEL_MODEL_CALLBACKS_H

#include "types.h"

/* [V] Eight 0x18-byte records; callbacks at +0/+4/+8 and +C/+10/+14
 * are read in separate passes by 801C84EC-801C86D8.
 * [I] The ownership of the second callback pass remains unknown. */
typedef void (*modelObjectCallback)(void *);
typedef struct modelDrawCallbackEntry {
    modelObjectCallback beforeDraw;
    modelObjectCallback visitNode;
    modelObjectCallback afterDraw;
    modelObjectCallback beforeDrawSecondPass;
    modelObjectCallback visitNodeSecondPass;
    modelObjectCallback afterDrawSecondPass;
} modelDrawCallbackEntry;

extern modelDrawCallbackEntry lbl_80308428[8];
void modelRemoveNodeCallback(modelObjectCallback nodeCallback);
void modelRegisterNodeCallback(modelObjectCallback nodeCallback);
void modelRunAfterDrawCallbacks(void *rootObject);
void modelRunNodeCallbacks(void *objectNode);
void modelRunBeforeDrawCallbacks(void *rootObject);
void modelInitDrawCallbacks(void);
void *vertexAdvanceByFormat(u32 chunkType, void *vertex);
void mldRelocateChunkPointers(void *resourceChunk);

#endif
