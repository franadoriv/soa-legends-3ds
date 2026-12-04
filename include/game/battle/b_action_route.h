#ifndef GAME_BATTLE_B_ACTION_ROUTE_H
#define GAME_BATTLE_B_ACTION_ROUTE_H

#include "game/task.h"

/* [V] Access widths and strides follow 80081FEC-80082840. The 11 by 11
 * grid is also copied with length 0x79 at 80082D98-80082DEC.
 * [I] Names and partial structure views describe these accesses only. */
typedef struct bRouteGridPoint {
    u8 x, y;
} bRouteGridPoint;

typedef struct bActionEffectPlanView {
    s32 actionKind;
    s8 targetSlot;
    u8 unk5;
    s16 actionId;
    u8 unk8[0x18];
} bActionEffectPlanView;

typedef struct bAbilityEffectDefinitionView {
    u8 unk0[0x15];
    u8 effectKind;
    u8 unk16[2];
    u8 effectMode;
    u8 unk19[0x17];
} bAbilityEffectDefinitionView;

typedef struct bItemSkillEffectDefinitionView {
    u8 unk0[0x12];
    u8 itemEffectKind;
    u8 unk13[3];
    u8 skillEffectKind;
    u8 unk17[0xD];
} bItemSkillEffectDefinitionView;

typedef struct bActionRouteWorkView {
    u8 unk0[0xC];
    bRouteGridPoint gridPosition;
    u8 unkE[6];
    u8 routeLength;
    u8 routeIndex;
    s8 routeMode;
    /* This window ends at the grid; it does not establish a valid path limit. */
    union {
        bRouteGridPoint points[30];
        struct {
            u8 unk17[0x20];
            u8 resultPending;
            u8 unk38[0x1B];
        } action;
    } route;
    s8 distanceGrid[11 * 11];
} bActionRouteWorkView;

typedef char bRouteGridPointSizeCheck[sizeof(bRouteGridPoint) == 2 ? 1 : -1];
typedef char bActionEffectPlanViewSizeCheck[sizeof(bActionEffectPlanView) == 0x20 ? 1 : -1];
typedef char bAbilityEffectDefinitionViewSizeCheck[sizeof(bAbilityEffectDefinitionView) == 0x30 ? 1 : -1];
typedef char bItemSkillEffectDefinitionViewSizeCheck[sizeof(bItemSkillEffectDefinitionView) == 0x24 ? 1 : -1];
typedef char bActionRouteWorkViewSizeCheck[sizeof(bActionRouteWorkView) == 0xCC ? 1 : -1];

s8 bGetActorSelectedActionEffect(s16);
s32 bGetCurrentActorSelectedActionEffect(void);
void bResolveCurrentActionOnActor(s32);
s32 bActorRouteHasMovingStartAndMultipleSegments(s32);
u8 bBuildActorRouteFromDistanceGrid(bActionRouteWorkView *);
s32 bStepToRouteDistanceNeighbor(bRouteGridPoint *, s32, s8 *, bRouteGridPoint *);

#endif
