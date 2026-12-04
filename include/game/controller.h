#ifndef GAME_CONTROLLER_H
#define GAME_CONTROLLER_H

#include "types.h"

/* [V] 0x1C-byte copies and pointer-table setup in padUpdateInputState; word/axis
 * accesses independently checked in padUpdateButtonRepeat. [I] Button meanings and the
 * complete repeat/remapping policy are not established. See docs/engine.md. */
typedef struct UnkControllerState {
    u32 unk0;       /* [V] +0x00 word copied/tested as bits. */
    u32 unk4;       /* [V] +0x04 word receives complement in padUpdateInputState. */
    u32 unk8;       /* [V] +0x08 word copied to the snapshot. */
    u32 unkC;       /* [V] +0x0C word updated with directional bits. */
    u8 unk10[4];   /* [I] +0x10 uninterpreted bytes. */
    s16 unk14;     /* [V] +0x14 signed axis access. */
    s16 unk16;     /* [V] +0x16 signed axis access. */
    u8 unk18[4];   /* [I] +0x18 uninterpreted bytes. */
} UnkControllerState;

/* [V] Symbol spans six words, padUpdateInputState writes pointer slots 0-3 and 5.
 * [I] Slot 4's role is unknown; do not assume six physical controllers. */
extern UnkControllerState *lbl_80311A60[6];
/* [V] No arguments are consumed by these routines. Void return is [I]. */
void padUpdateControllerState(void);
void padUpdateInputState(void);
void padUpdateButtonRepeat(void);

#endif
