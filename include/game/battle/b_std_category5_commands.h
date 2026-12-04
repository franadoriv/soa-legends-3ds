#ifndef GAME_BATTLE_B_STD_CATEGORY5_COMMANDS_H
#define GAME_BATTLE_B_STD_CATEGORY5_COMMANDS_H

#include "game/battle/b_effect_commands.h"
#include "game/battle/b_std_entry_loader.h"

/* [V] All nineteen complete void callbacks checked in800372E0-8003732C. */
void fn_800372E0(void);
void fn_800372E4(void);
void fn_800372E8(void);
void fn_800372EC(void);
void fn_800372F0(void);
void fn_800372F4(void);
void fn_800372F8(void);
void fn_800372FC(void);
void fn_80037300(void);
void fn_80037304(void);
void fn_80037308(void);
void fn_8003730C(void);
void fn_80037310(void);
void fn_80037314(void);
void fn_80037318(void);
void fn_8003731C(void);
void fn_80037320(void);
void fn_80037324(void);
void fn_80037328(void);

s32 bStdDispatchCategory5Command(u32, void *, UnkTask *);
s32 bStdAllocCategory5CommandPayload(bStdEntry *);

#endif
