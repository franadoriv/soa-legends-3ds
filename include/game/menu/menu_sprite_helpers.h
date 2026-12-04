#ifndef GAME_MENU_MENU_SPRITE_HELPERS_H
#define GAME_MENU_MENU_SPRITE_HELPERS_H

#include "game/task.h"
#include "game/model/mld_loader.h"

/* [V] Layouts describe the widths/strides in 801C3050-801C5758.
 * [I] Field meanings and original source types are not recovered. */
typedef struct MenuSpriteAnimation {
    f32 depth, x, y, targetX, targetY, stepX, stepY;
    f32 extentX, extentY, x0, y0, x1, y1, opacity;
    u8 unk38[8];
    u8 fade, expanded;
    u16 frames, delay, state;
    s16 sound;
    u8 unk4A[0x22];
} MenuSpriteAnimation;

typedef union MenuAnimationTask {
    UnkTask task;
    struct {
        u8 unk0[0x24]; void *unk24;
        MenuSpriteAnimation *firstAnimation, *secondAnimation;
        u8 unk30[0x10];
    } fields;
} MenuAnimationTask;

typedef struct TaskOwnerLink {
    u8 unk0[0x38]; UnkTask *task; u8 active;
} TaskOwnerLink;

typedef struct TaskChildWork {
    u8 unk0[0x1BC]; void *collider;
    u8 unk1C0[8]; TaskOwnerLink *ownerLink;
    u8 unk1CC[0x2C]; MenuAnimationTask *children[19];
} TaskChildWork;

typedef struct MenuSpriteVec2 { f32 x, y; } MenuSpriteVec2;
typedef struct MenuSpriteVec3 { f32 x, y, z; } MenuSpriteVec3;
typedef struct MenuRotationAngles { s32 x, y, z; } MenuRotationAngles;
typedef struct MenuSpriteVertex { f32 x, y, z, u, v; u32 color; } MenuSpriteVertex;
typedef struct MenuSpriteUV { u32 texture; f32 u0, v0, u1, v1; } MenuSpriteUV;
typedef struct MenuSpritePart {
    u32 uvIndex; f32 left, top, right, bottom; u32 color; u8 unk18[0x1C];
} MenuSpritePart;
typedef struct MenuSpriteGroup {
    MenuSpriteUV *uv; MenuSpritePart *parts; u32 count;
    u8 unkC[8]; f32 x, y;
} MenuSpriteGroup;
typedef struct menuSpriteBank menuSpriteBank;
typedef struct MenuSpriteDraw {
    MenuSpriteGroup *group;
    f32 depth, brightness, alpha;
    mldFileTextureList *bank;
    u32 color;
    u16 flags, unk1A;
} MenuSpriteDraw;
typedef struct MenuScaledSpriteDraw {
    MenuSpriteGroup *group; mldFileTextureList *bank; u32 color;
    MenuSpriteVec3 origin;
    f32 brightness, alpha, scaleX, scaleY;
    u16 flags, orientation;
} MenuScaledSpriteDraw;
typedef struct MenuSpriteQuad {
    MenuSpriteVertex *vertices; MenuSpriteUV *uv; MenuSpritePart *part;
    MenuSpriteVec3 origin; u32 color;
} MenuSpriteQuad;
typedef struct MenuSpriteLayoutEntry {
    u16 bank, entry; f32 x, y, depth; u16 textureBank, flags;
} MenuSpriteLayoutEntry;

void finishAllChildAnimations(UnkTask *), animationFinishImmediately(MenuSpriteAnimation *);
void animationUpdate(MenuSpriteAnimation *);
void animSetStateAndDelay(MenuSpriteAnimation *, u16, u16);
BOOL menuAnimIsActive(MenuSpriteAnimation *);
void menuAnimUpdateEdgePoints(MenuSpriteAnimation *);
void menuAnimSetMoveTarget(MenuSpriteAnimation *, u16, s16, f32, f32);
BOOL menuAnimSetMoveTargetXIfChanged(MenuSpriteAnimation *, u16, s16, f32);
void menuAnimSetMoveTargetX(MenuSpriteAnimation *, u16, s16, f32);
void menuAnimSetMoveTargetY(MenuSpriteAnimation *, u16, s16, f32);
void menuAnimSetCollapsed(MenuSpriteAnimation *), menuAnimSetExpanded(MenuSpriteAnimation *);
BOOL menuAnimStepExpansion(MenuSpriteAnimation *, u8), menuAnimStepExpansionAndFade(MenuSpriteAnimation *, u8);
void fn_801C3A8C(void), menuDestroyChildAtIndex(UnkTask *, u16);
void menuDrawSignedNumber(s32, u16, f32, f32);
void drawNumberAtXYZ(u16, u16, u32, f32, f32, f32, f32);
void drawNumberDigits(const MenuSpriteVec3 *, u16, u16, u32, f32);
void menuDrawAuxBankSprite(f32, f32, f32), menuLoadAuxBank(void), releaseAuxBank(void);
void spriteDrawParts(MenuSpriteDraw *);
void drawLayoutEntry(mldFileTextureList **, MenuSpriteLayoutEntry *, u32, const MenuSpriteVec2 *, u16, f32, f32, f32);
u32 menuDrawLayout(mldFileTextureList **, MenuSpriteLayoutEntry *, u32, const MenuSpriteVec2 *, f32, f32, f32);
u32 menuDrawSpriteGroupInCurrentState(MenuSpriteGroup *, mldFileTextureList *, u16, f32, f32, f32, f32, f32);
u32 menuDrawSpriteGroup(MenuSpriteGroup *, mldFileTextureList *, u16, f32, f32, f32, f32, f32);
u32 drawScaledSpriteGroup(MenuScaledSpriteDraw *);
void quadBuildScaledVertices(MenuSpriteQuad *, u8, f32, f32);
void drawSpriteGroupAt(MenuSpriteDraw *, const MenuSpriteVec2 *);
void menuDrawSpriteGroupWithColor(MenuSpriteDraw *, const MenuSpriteVec2 *);
void partFillQuadVertices(MenuSpriteVertex *, const MenuSpriteUV *, const MenuSpritePart *, u32, f32, f32, f32);
void quadSetVertexUVsRotated(MenuSpriteVertex *, const MenuSpriteUV *, u8);
void menuReleaseSpriteResources(void), menuLoadSpriteResources(const char *);
mldContainer *menuLoadMldTextureResource(const char *);
void menuEndDrawing(void), menuBeginDrawing(void), memFreeFieldIfPresent(void *);
UnkTask **taskAllocPtrArray(s32);
void taskRequestDestroyAndDetach(UnkTask *), taskArrayRequestDestroyAndDetach(UnkTask **, s32);
void calcRotatedOffsetXYZ(const MenuRotationAngles *, MenuSpriteVec3 *, f32);

#ifdef __MWERKS__
typedef char MenuSpriteAnimationSize[sizeof(MenuSpriteAnimation)==0x6C?1:-1];
typedef char MenuAnimationTaskSize[sizeof(MenuAnimationTask)==0x40?1:-1];
typedef char TaskChildWorkSize[sizeof(TaskChildWork)==0x244?1:-1];
typedef char MenuSpritePartSize[sizeof(MenuSpritePart)==0x34?1:-1];
typedef char MenuSpriteGroupSize[sizeof(MenuSpriteGroup)==0x1C?1:-1];
typedef char MenuSpriteDrawSize[sizeof(MenuSpriteDraw)==0x1C?1:-1];
typedef char MenuScaledSpriteDrawSize[sizeof(MenuScaledSpriteDraw)==0x2C?1:-1];
typedef char MenuSpriteLayoutEntrySize[sizeof(MenuSpriteLayoutEntry)==0x14?1:-1];
#endif

#endif
