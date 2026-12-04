#ifndef GAME_BATTLE_B_HUD_H
#define GAME_BATTLE_B_HUD_H

#include "game/task.h"

/* [V] Offsets used by 8002356C/80027C04 and the sprite copy at 801D497C.
 * [I] These partial types describe accesses, not recovered source names. */
typedef struct BattleHudSpriteQuad {
    f32 unk0, x0, y0, x1, y1;
    u32 color;
} BattleHudSpriteQuad;

typedef struct BattleHudSpriteImage {
    u32 uvAddress;
    BattleHudSpriteQuad *quads;
    u32 quadCount;
    f32 unkC, unk10, x, y;
} BattleHudSpriteImage;

typedef struct BattleHudSpiritAnimation {
    s32 state;
    f32 maximumSpirit, currentSpirit, availableSpirit, displayedSpirit;
    u32 unk14;
} BattleHudSpiritAnimation;

void bHudCloseElementSelector(void);
void bHudCreateElementSelector(void *);
void bHudElementSelectorTask(UnkTask *);
void bHudClosePartyStatus(void);
void bHudCreatePartyStatus(void *);
void bHudPartyStatusTask(UnkTask *);
void bHudDrawPartyStatusPanel(void *, BattleHudSpriteImage **, s8, s8);
void bHudCloseSelectionList(void);
void bHudCreateSelectionList(void *);
void bHudDrawNumber(s16, f32, f32);
BattleHudSpriteImage *bHudGetDigitSprite(s16);
void bHudSelectionListTask(UnkTask *);
void bHudDrawSelectionList(UnkTask *);
void bHudDrawSelectionListRows(UnkTask *);
void bHudTintSpriteForWeaponElement(BattleHudSpriteImage *);
void bHudCloseCommandWheel(void);
void bHudCreateCommandWheel(void *);
void bHudCommandWheelTask(UnkTask *);
void bHudGetCommandWheelLabelSprites(UnkTask *, BattleHudSpriteImage **, BattleHudSpriteImage **, BattleHudSpriteImage **, s32);
s32 bHudAnimateAlternateCommand(UnkTask *, s32 *);
void bHudDrawCommandWheelTransition(BattleHudSpriteImage **, s32, s32);
void bHudLayoutCommandWheel(BattleHudSpriteImage **, s32, f32 *);
void bHudSpiritGaugeTask(UnkTask *);
s32 bHudUpdateSpiritGaugeDisplayMode(void);
f32 bHudUpdateSpiritDisplay(void);
void bHudRequestSpiritDisplaySnap(void);
f32 bHudUpdateSpiritAnimation(BattleHudSpiritAnimation *);

#endif
