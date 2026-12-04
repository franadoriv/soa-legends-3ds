#ifndef GAME_SHIP_BATTLE_SB_HUD_H
#define GAME_SHIP_BATTLE_SB_HUD_H

#include "types.h"

/* [V] Accessed offsets checked in the three drawing wrappers.
 * [I] These are partial layouts, not recovered engine type names. */
typedef struct sbHudDrawParams {
    s32 image;
    f32 depth;
    f32 angle;
    s32 drawFlags;
    s32 blendMode;
    f32 brightness;
    f32 alpha;
} sbHudDrawParams;

typedef struct sbHudMldRecordView {
    u8 unk0[0x20];
    void *textureList;
} sbHudMldRecordView;

typedef struct sbHudMldContainerView {
    u32 recordCount;
    sbHudMldRecordView *records;
} sbHudMldContainerView;

void sbHudDrawGaugeImage(sbHudDrawParams *);
void sbHudDrawStatusImage(sbHudDrawParams *);
void sbHudDrawCommandImage(sbHudDrawParams *);
void sbHudRelease(void);
void sbHudInit(void);
void sbHudReleaseResources(void);
void sbHudLoadResources(void);

#endif
