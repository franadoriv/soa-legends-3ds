#ifndef GAME_SOUND_SCENE_AUDIO_NAMETAG_H
#define GAME_SOUND_SCENE_AUDIO_NAMETAG_H

#include "game/task.h"

/* [V] Access widths and pointer chain checked in 80128F2C-8012910C.
 * [I] Names describe the observed uses; original declarations are unknown. */
typedef struct sbNametagParameters {
    s32 parameterCount;
    u8 unk4[0x38];
    u32 objectId;
} sbNametagParameters;

typedef struct sbNametagDefinition {
    u8 unk0[0x10];
    sbNametagParameters *parameters;
    u8 unk14[0xC];
    void *panelResource;
} sbNametagDefinition;

typedef struct sbNametagWork {
    u8 unk0[0x1C8];
    sbNametagDefinition *definition;
} sbNametagWork;

s32 sndPollSceneSampleLoad(void);
void sndBeginSceneSampleLoad(void);
void nametag(UnkTask *task);

#endif
