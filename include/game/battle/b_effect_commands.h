#ifndef GAME_BATTLE_B_EFFECT_COMMANDS_H
#define GAME_BATTLE_B_EFFECT_COMMANDS_H

#include "game/task.h"

/* [V] The lookup reads signed halfwords at +0/+2 and a callback at +0x28.
 * [I] The label and the other callback retain their unknown source types. */
typedef s32 (*bCommandCallback)(void *, UnkTask *);
typedef struct bCommandRegistryRecord {
    s16 commandId;
    s16 category;
    u8 commandLabel[0x20];
    void (*unk24)(void);
    bCommandCallback handler;
} bCommandRegistryRecord;

typedef struct bEffectCommandEntryView {
    u8 unk0[0xC];
    void *payload;
} bEffectCommandEntryView;

bCommandCallback bCommandFindRegistryCallback(u32, bCommandRegistryRecord *, s16);
s32 bEffectDispatchCommand(u32, void *, UnkTask *);
s32 bEffectCmdStartShortMotionLoop(bEffectCommandEntryView *, UnkTask *);
s32 bEffectCmdFade(bEffectCommandEntryView *, UnkTask *);
s32 bEffectCmdResetYaw(bEffectCommandEntryView *, UnkTask *);
s32 bEffectCmdConfigureMotionPlayback(bEffectCommandEntryView *, UnkTask *);
s32 bEffectCmdDipAndRise(bEffectCommandEntryView *, UnkTask *);
s32 bEffectCmdAnimateStatus(bEffectCommandEntryView *, UnkTask *);
s32 bEffectCmdRestoreHeight(bEffectCommandEntryView *, UnkTask *);
s32 bEffectCmdLowerAndTurn(bEffectCommandEntryView *, UnkTask *);
s32 bEffectCmdMoveRelativeToTarget(bEffectCommandEntryView *, UnkTask *);
s32 bEffectCmdSpinAroundOffset(bEffectCommandEntryView *, UnkTask *);
s32 bEffectCmdSetBaseOffset(bEffectCommandEntryView *, UnkTask *);
s32 bEffectCmdSpinLocal(bEffectCommandEntryView *, UnkTask *);
s32 bEffectCmdTiltLocal(bEffectCommandEntryView *, UnkTask *);
s32 bEffectCmdBob(bEffectCommandEntryView *, UnkTask *);
s32 bEffectCmdSetTransform(bEffectCommandEntryView *, UnkTask *);
s32 bEffectCmdStartCamera(bEffectCommandEntryView *, UnkTask *);

#endif
