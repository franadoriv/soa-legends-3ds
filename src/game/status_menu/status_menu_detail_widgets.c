#include "game/status_menu/status_menu_detail_widgets.h"
#include "game/memory.h"
#include "game/system/game_state.h"

typedef struct statusMenuViewerContext {
    u8 header[0x10]; statusMenuWidgetTaskView *tasks[185]; u8 reserved[8]; s32 command;
    u8 reserved300[0x40]; u32 state;
} statusMenuViewerContext;
typedef struct statusMenuNavigationWork { statusMenuNavigationView *menu; } statusMenuNavigationWork;
typedef struct statusMenuNavigationTaskView { u8 header[0x24]; statusMenuNavigationWork *work; } statusMenuNavigationTaskView;
typedef struct statusMenuCursorSelections {
    u8 reserved[0x25C]; s32 spellSelectedRow; u8 pad260[0xEC]; s32 inventorySelectedRow;
    u8 pad350[0x3C]; s32 inventoryPage; u8 pad390[0xAC]; s32 equipmentSelectedRow;
    u8 pad440[0x74]; s32 abilitySelectedRow; u8 pad4B8[0xEC]; s32 shipEquipmentSelectedRow;
    u8 pad5A8[0x74]; s32 crewSelectedRow;
} statusMenuCursorSelections;
typedef struct statusMenuTextureInfoView { u8 reserved[0x20]; void *texture; } statusMenuTextureInfoView;
typedef struct statusMenuTextureChunkView { u32 tag; statusMenuTextureInfoView *info; } statusMenuTextureChunkView;
typedef struct statusMenuImageArchiveView { void *data; s32 count; u32 *offsets; void *cache, *source; } statusMenuImageArchiveView;

#ifdef __MWERKS__
typedef char statusMenuViewerContextSize[sizeof(statusMenuViewerContext) == 0x344 ? 1 : -1];
typedef char statusMenuCursorSelectionsSize[sizeof(statusMenuCursorSelections) == 0x620 ? 1 : -1];
typedef char statusMenuNavigationTaskViewSize[sizeof(statusMenuNavigationTaskView) == 0x28 ? 1 : -1];
typedef char statusMenuImageArchiveViewSize[sizeof(statusMenuImageArchiveView) == 0x14 ? 1 : -1];
typedef char statusMenuTextureChunkViewSize[sizeof(statusMenuTextureChunkView) == 8 ? 1 : -1];
#endif

extern statusMenuViewerContext lbl_80306F88;
extern statusMenuEquipmentItemCache lbl_803072E8[];
extern statusMenuCursorSelections lbl_80307638;
extern u8 lbl_80310A1C[];
extern u32 lbl_80310B3C[];
extern struct statusMenuButtonPressView { u32 reserved[2], pressed; } *lbl_80311A60[];
extern statusMenuNavigationTaskView *lbl_8034710C;
extern s32 lbl_80347110, lbl_803475D8;
extern void *lbl_80347154;
extern statusMenuImageArchiveView *lbl_803470E8, *lbl_803470F0, *lbl_803470F4;
extern u8 lbl_803467B0;
extern f32 lbl_803467B8;
extern const s32 lbl_802B4450[11], lbl_802B447C[6];
extern const u8 lbl_802B4494[], lbl_802B44A8[], lbl_802B44C0[];
extern const u8 lbl_8034B248[], lbl_8034B250[], lbl_8034B2AC[];
extern const char lbl_8034B330[];
extern const u8 lbl_802E98A0[][9], lbl_802EBB20[], lbl_802EBB34[], lbl_802EBB48[];
extern const u8 lbl_802EBB54[], lbl_802EBB68[], lbl_802EBB7C[];
extern const f32 lbl_8034B258, lbl_8034B25C, lbl_8034B260, lbl_8034B264;
extern const f32 lbl_8034B270, lbl_8034B274, lbl_8034B278, lbl_8034B27C, lbl_8034B280;
extern const f32 lbl_8034B288, lbl_8034B298, lbl_8034B29C, lbl_8034B2A0, lbl_8034B2A4, lbl_8034B2A8;
extern const f32 lbl_8034B334, lbl_8034B338, lbl_8034B33C, lbl_8034B340, lbl_8034B344, lbl_8034B348;

extern int sprintf(char *, const char *, ...);
extern char *strcat(char *, const char *);
extern void sndPlaySequence(s32, s32, s32), texLoadTexList(void *), texListRelease(void *, s32);
extern statusMenuTextureChunkView *mldLoadFile(const char *), *mldLoadTexturesAndRelocate(void *);
extern void *mllLoadFile(const u8 *), *mllGetEntryData(void *, s32), *fn_801E1584(void *, u32);
extern u32 mllGetEntrySize(void *, s32), mllCalcTotalSize(void *);
extern void memCopy(void *, const void *, u32);
extern void spriteImageArchiveReleaseCache(statusMenuImageArchiveView *), spriteImageArchiveInitFromBuffer(statusMenuImageArchiveView *, void *);
extern statusMenuImageView *spriteImageArchiveGetImage(statusMenuImageArchiveView *, s32);
extern void menuAnimSetMoveTarget(statusMenuWidgetAnimation *, u16, s16, f32, f32);
extern void animSetStateAndDelay(statusMenuWidgetAnimation *, u16, u16), menuAnimUpdateEdgePoints(statusMenuWidgetAnimation *);
extern s32 inputGetButtonPressWithRepeat(void *, s32);
extern f32 textGetPriority(void);
extern void textSetPriority(f32), textPushColor(void), textSetColor(u32), textPopColor(s32);
extern void spriteDrawImageQuadsFineDepthDefaultTexture(statusMenuImageView *, f32, f32, f32, f32, s32, s32, s32);
extern void spriteDrawImageTilesWithState(statusMenuImageView *, f32, f32, f32, f32, f32, f32, s32, s32, void *);
extern void spriteDrawImageQuadsWithStateDefaultTexture(statusMenuImageView *, f32, f32, f32, f32, s32, s32, s32);
extern void spriteDrawFieldImageTilesWithState(statusMenuImageView *, f32, f32, f32, f32, s32, s32);
extern void wshopSetWantedSpriteRightU(statusMenuImageView *, s32);
extern void wshopDrawBountyStatusText(s16, s16, s16), wshopDrawBountyNameAndReward(s16, s16, s16, s16, s16);
extern void drawTextureRect(s32, s32, s32, s32, void *, s32, f32, f32);
extern void mapEnqueueRenderRequest(statusMenuWidgetView *);
extern void *textQueueString(s16, s16, const u8 *), *textPrintf(s16, s16, const char *, ...);
extern s32 inventoryGetOwnedItemMask(void);
extern s32 statusMenuCrewGridHasEntry(statusMenuCrewAssignmentGrid *, s32, s32);
extern const u8 *statusMenuGetCrewDefinition(s8);
extern void statusMenuFillDisplayList(statusMenuListPageView *, void *, s32, s32, s32, s32);
extern s32 statusMenuGetEquippedWeaponColor(s32, u32 *);

statusMenuTextureChunkView *statusMenuWantedPosterTexture;
s16 statusMenuWantedPosterSlideX, statusMenuWantedPosterIndex;
statusMenuImageArchiveView *statusMenuWantedSecondarySpriteArchive, *statusMenuWantedFrameSpriteArchive;
void *statusMenuWantedArchiveBuffer;
statusMenuTextureChunkView *statusMenuWantedFrameTextures;

static inline s32 flag85C00(u32 index)
{
    return (lbl_80310B3C[index >> 5] & (1U << (index & 31))) != 0;
}

/* [V] Each caller supplies a six-entry index; the default is present in
 * the reference's row-icon selectors. */
static inline statusMenuImageView *personIcon85C00(s32 index)
{
    switch (index) {
    case 0: return spriteImageArchiveGetImage(lbl_803470F0, 0x2B);
    case 1: return spriteImageArchiveGetImage(lbl_803470F0, 0x2C);
    case 2: return spriteImageArchiveGetImage(lbl_803470F0, 0x2D);
    case 3: return spriteImageArchiveGetImage(lbl_803470F0, 0x2E);
    case 4: return spriteImageArchiveGetImage(lbl_803470F0, 0x2F);
    case 5: return spriteImageArchiveGetImage(lbl_803470F0, 0x30);
    default: return spriteImageArchiveGetImage(lbl_803470F0, 0x2B);
    }
}

/* NON_MATCHING: statusMenuDrawWeaponElementSelector - Typed icon arguments and selector arithmetic still change register allocation and scheduling. */
void statusMenuDrawWeaponElementSelector(statusMenuWidgetView *widget)
{
    statusMenuWeaponElementIcon icon;
    statusMenuWidgetSprites *init = &widget->unk74;
    statusMenuWeaponElementSelection *selection = widget->unkBC;
    s16 x = (s16)(widget->unk8.unk24);
    s32 y = (s32)(widget->unk8.unk28);
    s32 drawX = x, i, drawY;
    statusMenuImageView *sprite;
    for (i = 0; i < 6; ++i, drawX += 0x30) {
        if (((s32)selection->availableElements & (1U << i)) != 0) {
            icon.x = (s16)(drawX);
            icon.y = (s16)(y);
            icon.alpha = i == selection->menu->unk14 ? 1.0f : 0.5f;
            icon.elementIndex = i;
            icon.depth = 10.0f + init->unk0;
            statusMenuDrawWeaponElementIcon(&icon, init);
        }
    }
    sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x44);
    drawY = (s16)(y) + 0x11;
    sprite->unk14 = (f32)(s32)((u32)(s32)x + (u32)selection->menu->unk14 * 0x30 + 0xE);
    sprite->unk18 = (f32)drawY;
    spriteDrawImageQuadsWithStateDefaultTexture(sprite, -4000.0f, init->unk4, 1.0f, 1.0f, init->unkC, init->unk8, 1);
    sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x43);
    sprite->unk14 = (f32)(s32)((u32)(s32)x + (u32)selection->menu->unk14 * 0x30 + 0x36);
    sprite->unk18 = (f32)drawY;
    spriteDrawImageQuadsWithStateDefaultTexture(sprite, -4000.0f, init->unk4, 1.0f, 1.0f, init->unkC, init->unk8, 1);
}

/* NON_MATCHING: statusMenuDrawWeaponElementIcon - Two implicit conversion-bias relocations remain after permuting and local-order probes; explicit bias conversion changes instructions. */
void statusMenuDrawWeaponElementIcon(statusMenuWeaponElementIcon *icon, statusMenuWidgetSprites *init)
{
    statusMenuImageView *symbol;
    s16 x = icon->x, y = icon->y;
    f32 alpha, depth;
    statusMenuImageView *label;
    depth = icon->depth;
    alpha = icon->alpha;
    /* [V] Sole caller 80188150 iterates index 0..5. */
    switch (icon->elementIndex) {
    case 0:
        label = spriteImageArchiveGetImage(lbl_803470F4, 0x2B);
        symbol = spriteImageArchiveGetImage(lbl_803470F0, 0x34);
        break;
    case 1:
        label = spriteImageArchiveGetImage(lbl_803470F4, 0x2C);
        symbol = spriteImageArchiveGetImage(lbl_803470F0, 0x35);
        break;
    case 2:
        label = spriteImageArchiveGetImage(lbl_803470F4, 0x2E);
        symbol = spriteImageArchiveGetImage(lbl_803470F0, 0x37);
        break;
    case 3:
        label = spriteImageArchiveGetImage(lbl_803470F4, 0x2D);
        symbol = spriteImageArchiveGetImage(lbl_803470F0, 0x36);
        break;
    case 4:
        label = spriteImageArchiveGetImage(lbl_803470F4, 0x2F);
        symbol = spriteImageArchiveGetImage(lbl_803470F0, 0x38);
        break;
    case 5:
        label = spriteImageArchiveGetImage(lbl_803470F4, 0x30);
        symbol = spriteImageArchiveGetImage(lbl_803470F0, 0x39);
        break;
    }
    symbol->unk14 = (f32)(x + 0x1C);
    symbol->unk18 = (f32)(y + 6);
    spriteDrawImageQuadsWithStateDefaultTexture(symbol, depth, init->unk4, alpha, init->unk18 + init->unk1C, init->unkC, init->unk8, 1);
    label->unk14 = (f32)(x + 0x1E);
    label->unk18 = (f32)(y + 0x1E);
    spriteDrawFieldImageTilesWithState(label, depth, init->unk4, alpha, init->unk18 + init->unk1C, init->unkC, init->unk8);
}

/* NON_MATCHING: statusMenuDrawDisplayList - Typed row iteration and nested switches still change code layout and literal-pool references. */
void statusMenuDrawDisplayList(statusMenuWidgetView *widget)
{
    statusMenuListPageView *list = widget->unkBC;
    statusMenuListEntryView *row;
    statusMenuImageView *sprite;
    u8 scratch[0x88];
    u32 color;
    s16 query, x, y;
    s16 quantizedX[2], quantizedY[2];
    register s16 *xOut = quantizedX, *yOut = quantizedY;
    register f32 inputX, inputY;
    s32 count, i, drawY, value;
    f32 depth, saved, alpha;
    /* [V] List factories 80197998..80198A0C set kind 0..4. */
    if (list->scope == 0) query = (s16)(lbl_80307638.inventoryPage);
    else if (list->scope > 0 && list->scope < 5) query = (s16)(lbl_8034710C->work->menu->unk44);
    list->scope = list->scope;
    if (list->category == -1) list->valid = 0;
    else statusMenuFillDisplayList(list, scratch, list->characterIndex, list->category, (u8)list->scope, (s8)query);
    inputX = widget->unk8.unk24;
    asm { psq_st inputX, 0(xOut), 1, 5 }
    x = quantizedX[0];
    inputY = widget->unk8.unk28;
    asm { psq_st inputY, 0(yOut), 1, 5 }
    y = quantizedY[0];
    depth = widget->unk74.unk0 + lbl_803467B8;
    saved = textGetPriority();
    textSetPriority(widget->unk74.unk0);
    count = 0;
    for (i = 0; i < 6; ++i) if (list->rows[i].text != 0) ++count;
    drawY = y + 0xC;
    row = list->rows;
    for (i = 0; i < count; ++i, ++row, drawY += 0x18) {
        textPushColor();
        if (row->enabled == 1) {
            textSetColor(0xFF201008);
            alpha = 1.0f;
        } else {
            textSetColor(0x40201008);
            alpha = 0.25f;
        }
        switch (list->scope) {
        case 1:
            switch (list->category) {
            case 0: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x34); break;
            case 1: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x35); break;
            case 2: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x37); break;
            case 3: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x36); break;
            case 4: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x38); break;
            case 5: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x39); break;
            default: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x34); break;
            }
            break;
        case 0:
        case 3:
            switch (list->category) {
            case 0: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x32); break;
            case 1:
                sprite = personIcon85C00((s8)row->iconIndex);
                switch (row->count) {
                case -1: personTintSprite(row->iconIndex, sprite); break;
                case -2: sprite->unk4->unk14 = 0xFFFFFFFF; break;
                default:
                    if (statusMenuGetEquippedWeaponColor(row->entryId, &color) == 0) sprite->unk4->unk14 = 0xFFFFFFFF;
                    else sprite->unk4->unk14 = color;
                    break;
                }
                break;
            case 2: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x31); break;
            case 3: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x33); break;
            case 4:
                value = statusMenuGetShipEquipmentIconKind(row->entryId);
                switch (value) {
                case 0: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x3D); break;
                case 1: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x3E); break;
                case 2: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x3F); break;
                case 3:
                    if (row->entryId == 0x1AF) sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x64);
                    else sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x40);
                    break;
                case -1: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x42); break;
                case -2: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x41); break;
                default: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x41); break;
                }
                break;
            case 5: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x3C); break;
            default: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x32); break;
            }
            break;
        case 2:
            switch (list->category) {
            case 0: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x3A); break;
            case 1: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x3B); break;
            default: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x3A); break;
            }
            break;
        case 4:
            value = statusMenuGetShipEquipmentIconKind(row->entryId);
            switch (value) {
            case 0: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x3D); break;
            case 1: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x3E); break;
            case 2: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x3F); break;
            case 3:
                if (row->entryId == 0x1AF) sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x64);
                else sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x40);
                break;
            default: sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x42); break;
            }
            break;
        }
        sprite->unk14 = (f32)(x + 0x10);
        sprite->unk18 = (f32)drawY;
        spriteDrawImageQuadsWithStateDefaultTexture(sprite, depth, widget->unk74.unk4, 1.0f, alpha, widget->unk74.unkC, widget->unk74.unk8, 1);
        sprite->unk4->unk14 = 0xFFFFFFFF;
        textQueueString((s16)(x + 0x34), (s16)(drawY), row->text);
        if (list->scope >= 0 && list->scope < 5) {
            if (row->count == -1) {
                sprite = spriteImageArchiveGetImage(lbl_803470F0, 0x4F);
                sprite->unk14 = (f32)(x + 0x104);
                sprite->unk18 = (f32)drawY;
                spriteDrawImageQuadsWithStateDefaultTexture(sprite, widget->unk74.unk0, widget->unk74.unk4, 1.0f, alpha,
                           widget->unk74.unkC, widget->unk74.unk8, 1);
            } else if (row->count != -2) {
                textPrintf((s16)(x + 0x104), (s16)(drawY), lbl_8034B330, (s32)row->count);
            }
        }
        textPopColor(1);
    }
    textSetPriority(saved);
}

/* NON_MATCHING: wantedPosterViewerUpdate - pass 1: structured flag scan and normal state switch change unrolling and branch layout. */
s32 wantedPosterViewerUpdate(void)
{
    char path[40];
    s32 i, first = 0, count = 0;
    u32 input;
    statusMenuTextureChunkView *texture;
    for (i = 0; i < 8; ++i) {
        if (flag85C00(i + 0xAC8)) {
            if (first == 0) first = i + 1;
            ++count;
        }
    }
    switch (lbl_80306F88.state) {
    case 0:
        lbl_80306F88.state = 2;
        statusMenuLoadWantedViewerResources();
        statusMenuWantedPosterSlideX = 0x280;
        statusMenuWantedPosterIndex = (s16)(first - 1);
        sprintf(path, (const char *)lbl_802B4494, statusMenuWantedPosterIndex + 1);
        if ((s8)lbl_80310A1C[0x64 + statusMenuWantedPosterIndex] < 3)
            strcat(path, (const char *)lbl_8034B248);
        else
            strcat(path, (const char *)lbl_8034B250);
        texture = mldLoadFile(path);
        statusMenuWantedPosterTexture = texture;
        texLoadTexList(texture->info->texture);
        sndPlaySequence(2, 1, 4);
        break;
    case 2:
        statusMenuDrawWantedPoster(statusMenuWantedPosterSlideX, statusMenuWantedPosterIndex, 0);
        statusMenuWantedPosterSlideX = (s16)(statusMenuWantedPosterSlideX - 0x60);
        if (statusMenuWantedPosterSlideX <= 0) {
            statusMenuWantedPosterSlideX = 0;
            lbl_80306F88.state = 3;
        }
        break;
    case 3:
        statusMenuDrawWantedPoster(statusMenuWantedPosterSlideX, statusMenuWantedPosterIndex, count);
        input = lbl_80311A60[0]->pressed;
        if (input & 0x200) {
            lbl_80306F88.state = 24;
            sndPlaySequence(2, 1, 4);
        } else if ((input & 0x40) && count > 1) {
            lbl_80306F88.state = 20;
            statusMenuWantedPosterSlideX = 0;
            sndPlaySequence(2, 1, 4);
        } else if ((input & 0x20) && count > 1) {
            lbl_80306F88.state = 21;
            statusMenuWantedPosterSlideX = 0;
            sndPlaySequence(2, 1, 4);
        }
        break;
    case 24:
        statusMenuDrawWantedPoster(statusMenuWantedPosterSlideX, statusMenuWantedPosterIndex, 0);
        statusMenuAnimateWantedViewerExit();
        lbl_80306F88.state = 18;
        break;
    case 18:
        statusMenuDrawWantedPoster(statusMenuWantedPosterSlideX, statusMenuWantedPosterIndex, 0);
        statusMenuWantedPosterSlideX = (s16)(statusMenuWantedPosterSlideX + 0x60);
        if (statusMenuWantedPosterSlideX >= 0x280) {
            statusMenuWantedPosterSlideX = 0;
            lbl_80306F88.state = 19;
            texListRelease(statusMenuWantedPosterTexture->info->texture, 1);
            memFree(statusMenuWantedPosterTexture);
            statusMenuWantedPosterTexture = 0;
            statusMenuFreeWantedViewerResources();
        }
        break;
    case 19:
        if (statusMenuHasActiveWidgetAnimation() == 0) {
            lbl_80306F88.command = 0;
            lbl_80347110 = 2;
            statusMenuSetCurrentMenu(2);
        } else if (inputGetButtonPressWithRepeat(lbl_80347154, 2) || inputGetButtonPressWithRepeat(lbl_80347154, 1)) {
            statusMenuFinishWidgetAnimations();
            lbl_80306F88.command = 0;
            lbl_80347110 = 2;
            statusMenuSetCurrentMenu(2);
        }
        break;
    case 20:
        statusMenuWantedPosterSlideX = (s16)(statusMenuWantedPosterSlideX + 0x60);
        statusMenuDrawWantedPoster(statusMenuWantedPosterSlideX, statusMenuWantedPosterIndex, 0);
        if (statusMenuWantedPosterSlideX >= 0x2E0) {
            statusMenuWantedPosterSlideX = 0x280;
            do {
                statusMenuWantedPosterIndex = (s16)(statusMenuWantedPosterIndex - 1);
                if (statusMenuWantedPosterIndex < 0) statusMenuWantedPosterIndex = 7;
            } while (!flag85C00(statusMenuWantedPosterIndex + 0xAC8));
            lbl_80306F88.state = 22;
        }
        break;
    case 21:
        statusMenuWantedPosterSlideX = (s16)(statusMenuWantedPosterSlideX + 0x60);
        statusMenuDrawWantedPoster(statusMenuWantedPosterSlideX, statusMenuWantedPosterIndex, 0);
        if (statusMenuWantedPosterSlideX >= 0x2E0) {
            statusMenuWantedPosterSlideX = 0x280;
            do {
                statusMenuWantedPosterIndex = (s16)(statusMenuWantedPosterIndex + 1);
                if (statusMenuWantedPosterIndex > 7) statusMenuWantedPosterIndex = 0;
            } while (!flag85C00(statusMenuWantedPosterIndex + 0xAC8));
            lbl_80306F88.state = 22;
        }
        break;
    case 22:
        texListRelease(statusMenuWantedPosterTexture->info->texture, 1);
        memFree(statusMenuWantedPosterTexture);
        statusMenuWantedPosterTexture = 0;
        sprintf(path, (const char *)lbl_802B4494, statusMenuWantedPosterIndex + 1);
        if ((s8)lbl_80310A1C[0x64 + statusMenuWantedPosterIndex] < 3)
            strcat(path, (const char *)lbl_8034B248);
        else
            strcat(path, (const char *)lbl_8034B250);
        texture = mldLoadFile(path);
        statusMenuWantedPosterTexture = texture;
        texLoadTexList(texture->info->texture);
        lbl_80306F88.state = 23;
        sndPlaySequence(2, 1, 4);
        /* fall through */
    case 23:
        statusMenuDrawWantedPoster(statusMenuWantedPosterSlideX, statusMenuWantedPosterIndex, 0);
        statusMenuWantedPosterSlideX = (s16)(statusMenuWantedPosterSlideX - 0x60);
        if (statusMenuWantedPosterSlideX <= 0) {
            statusMenuWantedPosterSlideX = 0;
            lbl_80306F88.state = 3;
        }
        break;
    }
    return 0;
}

/* NON_MATCHING: statusMenuAnimateWantedViewerExit - Signed-to-float conversion uses a compiler bias-pool symbol instead of lbl_8034B268. */
void statusMenuAnimateWantedViewerExit(void)
{
    s32 i;
    statusMenuNavigationView *menu = lbl_8034710C->work->menu;
    statusMenuWidgetAnimation *animation = &lbl_80306F88.tasks[28]->work->unk8;
    menuAnimSetMoveTarget(animation, 6, -1, lbl_8034B258, lbl_8034B25C);
    animSetStateAndDelay(animation, 15, 0);
    for (i = 0; i < 2; ++i) {
        animation = &lbl_80306F88.tasks[137 + i]->work->unk8;
        menuAnimSetMoveTarget(animation, 6, 5, lbl_8034B258, (f32)(((i + 1) << 6) + 0x3D));
        if (menu->unk4 == i) animSetStateAndDelay(animation, 10, i);
        else animSetStateAndDelay(animation, 15, i + 1);
    }
    animation = &lbl_80306F88.tasks[96]->work->unk8;
    menuAnimSetMoveTarget(animation, 6, -1, lbl_8034B260, lbl_8034B264);
    animSetStateAndDelay(animation, 15, 0);
}

/* NON_MATCHING: statusMenuDrawWantedPoster - Initialized local tables and numeric conversions still use different pool symbols and register scheduling. */
void statusMenuDrawWantedPoster(s16 offset, s16 selection, s32 count)
{
    s32 kinds[11] = { 0, 1, 0, 1, 1, 1, 1, 0, 0, 0, 0 };
    s32 indices[6] = { 0, 2, 3, 8, 9, 10 };
    s32 i, index;
    statusMenuImageView *sprite;
    f32 depth = lbl_8034B270;
    f32 saved;
    saved = textGetPriority();
    textPushColor();
    textSetColor(0xFF201008);
    for (i = 0; i < 6; ++i) {
        index = indices[i];
        sprite = spriteImageArchiveGetImage(statusMenuWantedFrameSpriteArchive, index);
        sprite->unk14 = (f32)(s32)((u32)(s32)(sprite->unk14) + (u32)(s32)offset);
        if (kinds[index] == 0) {
            if (count > 1 || (index != 9 && index != 10))
                spriteDrawImageQuadsFineDepthDefaultTexture(sprite, depth, lbl_8034B274, lbl_8034B278, lbl_8034B278, 0, 0, 1);
        } else {
            wshopSetWantedSpriteRightU(sprite, 0x5D);
            spriteDrawImageTilesWithState(sprite, lbl_8034B278, lbl_8034B278, depth, lbl_8034B274,
                       lbl_8034B278, lbl_8034B278, 0, 0, statusMenuWantedFrameTextures->info->texture);
        }
        depth += lbl_8034B27C;
        sprite->unk14 = (f32)(s32)((u32)(s32)(sprite->unk14) - (u32)(s32)offset);
    }
    wshopDrawBountyStatusText((s16)(offset + 0x134), 0xC1, selection);
    wshopDrawBountyNameAndReward((s16)(offset + 0x14E), 0x8A, (s16)(offset + 0x203), 0xA9, selection);
    drawTextureRect((s16)(offset + 0x2A), 0xA1, (s16)(offset + 0x12A), 0x1A1,
                statusMenuWantedPosterTexture->info->texture, 0, lbl_8034B278, depth);
    textSetPriority(lbl_8034B280);
    textPopColor(1);
    textSetPriority(saved);
}

/* NON_MATCHING: statusMenuInitCrewSelectionCursorSprites - pass 1: initialization stores and compiler numeric-pool placement differ. */
void statusMenuInitCrewSelectionCursorSprites(statusMenuWidgetSprites *layout) {
    statusMenuImageView *cursorSprite;

    layout->unk0 = (f32) lbl_8034B298;
    layout->unk4 = (f32) lbl_8034B288;
    layout->unk10 = (f32) lbl_8034B29C;
    layout->unk14 = (f32) lbl_8034B29C;
    layout->unk18 = (f32) lbl_8034B29C;
    layout->unk1C = (f32) lbl_8034B288;
    layout->unk8 = 1;
    layout->unkC = 0;
    cursorSprite = spriteImageArchiveGetImage(lbl_803470F4, 0x4C);
    initAllocSpriteGroupArrays(layout, 0, 1, 0);
    *layout->unk38 = cursorSprite;
    layout->unk3C[0].x = (f32) lbl_8034B2A0;
    layout->unk3C[0].y = (f32) lbl_8034B2A4;
    layout->unk44 = 0;
}

/* NON_MATCHING: statusMenuInitCrewAssignmentGridSprites - pass 1: initialization stores and compiler numeric-pool placement differ. */
void statusMenuInitCrewAssignmentGridSprites(statusMenuWidgetSprites *layout) {
    layout->unk0 = -4090.0f;
    layout->unk4 = (f32) lbl_8034B288;
    layout->unk10 = (f32) lbl_8034B29C;
    layout->unk14 = (f32) lbl_8034B288;
    layout->unk18 = (f32) lbl_8034B29C;
    layout->unk1C = (f32) lbl_8034B288;
    layout->unk8 = 0;
    layout->unkC = 0;
    initAllocSpriteGroupArrays(layout, 1, 1, 1);
    *layout->unk38 = spriteImageArchiveGetImage(lbl_803470F4, 0x3F);
    layout->unk3C[0].x = (f32) lbl_8034B2A0;
    layout->unk3C[0].y = 28.0f;
    *layout->unk20 = spriteImageArchiveGetImage(lbl_803470F0, 0x55);
    layout->unk24[0].x = (f32) lbl_8034B288;
    layout->unk24[0].y = (f32) lbl_8034B288;
    *layout->unk2C = spriteImageArchiveGetImage(lbl_803470E8, 8);
    layout->unk30[0].x = (f32) lbl_8034B288;
    layout->unk30[0].y = (f32) lbl_8034B288;
    layout->unk44 = spriteImageArchiveGetImage(lbl_803470F0, 0x52);
}

void statusMenuInitEquipmentDetailSprites(statusMenuWidgetSprites *layout, f32 layoutValue) {
    layout->unk0 = -6190.0f;
    layout->unk4 = 0.0f;
    layout->unk10 = layoutValue;
    layout->unk14 = 0.0f;
    layout->unk18 = lbl_8034B2C4;
    layout->unk1C = 0.0f;
    layout->unk8 = 0;
    layout->unkC = 0;
    initAllocSpriteGroupArrays(layout, 1, 1, 1);
    *layout->unk20 = spriteImageArchiveGetImage(lbl_803470F0, 0x2A);
    layout->unk24[0].x = 0.0f;
    layout->unk24[0].y = 0.0f;
    *layout->unk2C = spriteImageArchiveGetImage(lbl_803470E8, 5);
    layout->unk30[0].x = 0.0f;
    layout->unk30[0].y = 0.0f;
    *layout->unk38 = spriteImageArchiveGetImage(lbl_803470F4, 0x37);
    layout->unk3C[0].x = 6.0f;
    layout->unk3C[0].y = 6.0f;
    layout->unk44 = spriteImageArchiveGetImage(lbl_803470F0, 0x28);
}

void statusMenuInitEquipmentAvailabilitySprites(statusMenuWidgetSprites *layout) {
    layout->unk0 = -6190.0f;
    layout->unk4 = 0.0f;
    layout->unk10 = lbl_8034B2C4;
    layout->unk14 = 0.0f;
    layout->unk18 = lbl_8034B2C4;
    layout->unk1C = 0.0f;
    layout->unk8 = 0;
    layout->unkC = 0;
    initAllocSpriteGroupArrays(layout, 1, 0, 1);
    *layout->unk20 = spriteImageArchiveGetImage(lbl_803470F0, 0xA);
    layout->unk24[0].x = 0.0f;
    layout->unk24[0].y = 0.0f;
    *layout->unk2C = spriteImageArchiveGetImage(lbl_803470E8, 2);
    layout->unk30[0].x = 0.0f;
    layout->unk30[0].y = 0.0f;
    layout->unk44 = spriteImageArchiveGetImage(lbl_803470F0, 4);
}

void statusMenuInitWeaponElementSelectorSprites(statusMenuWidgetSprites *layout) {
    layout->unk0 = lbl_8034B300;
    layout->unk4 = lbl_8034B304;
    layout->unk10 = lbl_8034B2E8;
    layout->unk14 = lbl_8034B304;
    layout->unk18 = lbl_8034B2E8;
    layout->unk1C = lbl_8034B304;
    layout->unk8 = 0;
    layout->unkC = 0;
    initAllocSpriteGroupArrays(layout, 1, 0, 1);
    *layout->unk20 = spriteImageArchiveGetImage(lbl_803470F0, 0xA);
    layout->unk24[0].x = lbl_8034B304;
    layout->unk24[0].y = lbl_8034B304;
    *layout->unk2C = spriteImageArchiveGetImage(lbl_803470E8, 2);
    layout->unk30[0].x = lbl_8034B304;
    layout->unk30[0].y = lbl_8034B304;
    layout->unk44 = spriteImageArchiveGetImage(lbl_803470F0, 1);
}

void statusMenuInitListSelectionCursorSprites(statusMenuWidgetSprites *layout) {
    statusMenuImageView *cursorSprite;

    layout->unk0 = lbl_8034B318;
    layout->unk4 = lbl_8034B31C;
    layout->unk10 = lbl_8034B320;
    layout->unk14 = lbl_8034B320;
    layout->unk18 = lbl_8034B320;
    layout->unk1C = lbl_8034B31C;
    layout->unk8 = 1;
    layout->unkC = 0;
    cursorSprite = spriteImageArchiveGetImage(lbl_803470F4, 0x4D);
    initAllocSpriteGroupArrays(layout, 0, 1, 0);
    *layout->unk38 = cursorSprite;
    layout->unk3C[0].x = lbl_8034B324;
    layout->unk3C[0].y = lbl_8034B328;
    layout->unk44 = 0;
}

void statusMenuInitAbilityCategoryOneSprites(void *unused, statusMenuWidgetSprites *layout, f32 layoutValue) {
    layout->unk0 = (f32) lbl_8034B334;
    layout->unk4 = lbl_8034B31C;
    layout->unk10 = lbl_8034B320;
    layout->unk14 = layoutValue;
    layout->unk18 = lbl_8034B320;
    layout->unk1C = lbl_8034B31C;
    layout->unk8 = 0;
    layout->unkC = 0;
    initAllocSpriteGroupArrays(layout, 2, 0, 0);
    layout->unk20[0] = spriteImageArchiveGetImage(lbl_803470F0, 0x22);
    layout->unk24[0].x = lbl_8034B31C;
    layout->unk24[0].y = (f32) lbl_8034B338;
    layout->unk20[1] = spriteImageArchiveGetImage(lbl_803470F0, 0x3B);
    layout->unk24[1].x = (f32) lbl_8034B33C;
    layout->unk24[1].y = (f32) lbl_8034B338;
    layout->unk44 = 0;
}

/* NON_MATCHING: statusMenuInitAbilityCategoryZeroSprites - implicit signed-to-float conversion uses a compiler bias-pool symbol instead of lbl_8034B310; an explicit bias probe changes registers and rounding instructions. */
void statusMenuInitAbilityCategoryZeroSprites(void *unused, statusMenuWidgetSprites *layout, s32 unused2, s8 tabIndex, f32 layoutValue) {
    layout->unk0 = (f32) lbl_8034B334;
    layout->unk4 = lbl_8034B31C;
    layout->unk10 = lbl_8034B320;
    layout->unk14 = layoutValue;
    layout->unk18 = lbl_8034B320;
    layout->unk1C = lbl_8034B31C;
    layout->unk8 = 0;
    layout->unkC = 0;
    initAllocSpriteGroupArrays(layout, 2, 0, 0);
    layout->unk20[0] = spriteImageArchiveGetImage(lbl_803470F0, 0x21);
    layout->unk24[0].x = lbl_8034B31C;
    layout->unk24[0].y = (f32) lbl_8034B338;
    layout->unk20[1] = spriteImageArchiveGetImage(lbl_803470F0, 0x3A);
    layout->unk24[1].x = (f32) ((tabIndex * 0x30) + 0x14);
    layout->unk24[1].y = (f32) lbl_8034B338;
    layout->unk44 = 0;
}

void statusMenuInitPlainListPageSprites(void *unused, statusMenuWidgetSprites *layout, f32 layoutValue) {
    statusMenuImageView *pageSprite;

    layout->unk0 = (f32) lbl_8034B334;
    layout->unk4 = lbl_8034B31C;
    layout->unk10 = lbl_8034B320;
    layout->unk14 = layoutValue;
    layout->unk18 = lbl_8034B320;
    layout->unk1C = lbl_8034B31C;
    layout->unk8 = 0;
    layout->unkC = 0;
    pageSprite = spriteImageArchiveGetImage(lbl_803470F0, 0x20);
    initAllocSpriteGroupArrays(layout, 1, 0, 0);
    *layout->unk20 = pageSprite;
    layout->unk24[0].x = lbl_8034B31C;
    layout->unk24[0].y = (f32) lbl_8034B340;
    layout->unk44 = 0;
}

void statusMenuInitListHeaderSprites(statusMenuWidgetSprites *layout, f32 layoutValue) {
    layout->unk0 = (f32) lbl_8034B344;
    layout->unk4 = lbl_8034B31C;
    layout->unk10 = lbl_8034B320;
    layout->unk14 = layoutValue;
    layout->unk18 = lbl_8034B320;
    layout->unk1C = lbl_8034B31C;
    layout->unk8 = 0;
    layout->unkC = 0;
    initAllocSpriteGroupArrays(layout, 1, 0, 1);
    *layout->unk20 = spriteImageArchiveGetImage(lbl_803470F0, 0x1F);
    layout->unk24[0].x = lbl_8034B31C;
    layout->unk24[0].y = (f32) lbl_8034B348;
    *layout->unk2C = spriteImageArchiveGetImage(lbl_803470E8, 3);
    layout->unk30[0].x = lbl_8034B31C;
    layout->unk30[0].y = lbl_8034B31C;
    layout->unk44 = spriteImageArchiveGetImage(lbl_803470F0, 5);
}

/* NON_MATCHING: statusMenuInitEquipmentDetailConfig - pass 1: typed cache indexing changes address scheduling. */
void statusMenuInitEquipmentDetailConfig(statusMenuEquipmentDetailConfig *detail, s8 panelIndex, s8 cacheIndex, s8 equipmentCategory, f32 value)
{
    detail->equipmentCategory = equipmentCategory;
    detail->cacheIndex = cacheIndex;
    detail->panelIndex = panelIndex;
    detail->unk4 = value;
    detail->itemCache = &lbl_803072E8[cacheIndex];
}

/* NON_MATCHING: statusMenuInitWeaponElementSelector - pass 1: typed selection mask loads may allocate different registers. */
void statusMenuInitWeaponElementSelector(statusMenuWeaponElementSelection *selection, statusMenuNavigationView *menu)
{
    selection->availableElements = inventoryGetOwnedItemMask();
    selection->menu = menu;
    selection->menu->unk1C = selection->availableElements;
    selection->menu->unk20 = selection->availableElements;
}

/* NON_MATCHING: statusMenuGetAvailableWeaponElementMask - pass 1: signed return extension may use different registers. */
s8 statusMenuGetAvailableWeaponElementMask(void) {
    return inventoryGetOwnedItemMask();
}

void statusMenuCopyCrewAssignmentGrid(statusMenuCrewAssignmentGrid *grid, statusMenuCrewAssignmentPair *source)
{
    s32 i;
    grid->activeRowsMask = 0;
    grid->pairedRowsMask = 0;
    for (i = 0; i < 11; ++source, ++i) {
        u32 mask = 1U << i;
        grid->rows[i].values[0] = source->values[0];
        if (source->values[0] != -1) {
            grid->activeRowsMask |= mask;
            if (source->values[1] != -1) grid->pairedRowsMask |= mask;
        }
        grid->rows[i].values[1] = source->values[1];
        if (source->values[0] != -1) {
            grid->activeRowsMask |= mask;
            if (source->values[1] != -1) grid->pairedRowsMask |= mask;
        }
    }
}

/* NON_MATCHING: statusMenuDrawCrewAssignmentGrid - pass 1: structured row/column traversal changes register allocation. */
#pragma dont_inline on
void statusMenuDrawCrewAssignmentGrid(s16 x, s16 y, statusMenuCrewAssignmentGrid *grid)
{
    s32 row, column;
    s32 drawY = y + 0x1E;
    for (row = 0; row < 11; ++row, drawY += 0x18) {
        if (statusMenuCrewGridHasEntry(grid, row, 0)) {
            textPushColor();
            textSetColor(0xFF201008);
            textQueueString((s16)(x + 0x24), (s16)(drawY), lbl_802E98A0[row]);
        } else {
            textPushColor();
            textSetColor(0x40201008);
            textQueueString((s16)(x + 0x24), (s16)(drawY), &lbl_803467B0);
        }
        for (column = 0; column < 2; ++column) {
            s16 drawX = (s16)(x + (column == 0 ? 0x9E : 0x146));
            if (statusMenuCrewGridHasEntry(grid, row, column)) {
                textQueueString(drawX, (s16)(drawY), statusMenuGetCrewDefinition((s8)grid->rows[row].values[column]));
            } else {
                textQueueString(drawX, (s16)(drawY), &lbl_803467B0);
            }
        }
        textPopColor(1);
    }
}
#pragma dont_inline reset

/* NON_MATCHING: statusMenuFreeWantedViewerResources - pass 1: typed resource release scheduling differs. */
void statusMenuFreeWantedViewerResources(void) {
    if ((void *) statusMenuWantedFrameSpriteArchive != 0) {
        spriteImageArchiveReleaseCache(statusMenuWantedFrameSpriteArchive);
        memFree(statusMenuWantedFrameSpriteArchive);
        statusMenuWantedFrameSpriteArchive = 0;
    }
    if ((void *) statusMenuWantedSecondarySpriteArchive != 0) {
        spriteImageArchiveReleaseCache(statusMenuWantedSecondarySpriteArchive);
        memFree(statusMenuWantedSecondarySpriteArchive);
        statusMenuWantedSecondarySpriteArchive = 0;
    }
    if ((void *) statusMenuWantedFrameTextures != 0) {
        texListRelease(statusMenuWantedFrameTextures->info->texture, 0);
        memFree(statusMenuWantedFrameTextures);
        statusMenuWantedFrameTextures = 0;
    }
    if ((void *) statusMenuWantedArchiveBuffer != 0) {
        memFree(statusMenuWantedArchiveBuffer);
        statusMenuWantedArchiveBuffer = 0;
    }
}

/* NON_MATCHING: statusMenuLoadWantedViewerResources - pass 1: resource pointer temporaries and call scheduling differ. */
void statusMenuLoadWantedViewerResources(void) {
    u32 textureEntrySize;
    u32 archiveSize;
    void *textureBuffer;
    void *archiveBuffer;
    statusMenuTextureChunkView *textureChunk;

    archiveBuffer = mllLoadFile(lbl_802B44A8);
    statusMenuWantedArchiveBuffer = archiveBuffer;
    textureEntrySize = mllGetEntrySize(archiveBuffer, 2);
    archiveSize = mllCalcTotalSize(statusMenuWantedArchiveBuffer);
    textureBuffer = fn_801E1C7C(textureEntrySize);
    memCopy(textureBuffer, mllGetEntryData(statusMenuWantedArchiveBuffer, 2), textureEntrySize);
    statusMenuWantedArchiveBuffer = fn_801E1584(statusMenuWantedArchiveBuffer, archiveSize - textureEntrySize);
    textureChunk = mldLoadTexturesAndRelocate(textureBuffer);
    statusMenuWantedFrameTextures = textureChunk;
    texLoadTexList(textureChunk->info->texture);
    statusMenuWantedFrameSpriteArchive = fn_801E1C7C(0x14U);
    spriteImageArchiveInitFromBuffer(statusMenuWantedFrameSpriteArchive, mllGetEntryData(statusMenuWantedArchiveBuffer, 0));
    statusMenuWantedSecondarySpriteArchive = fn_801E1C7C(0x14U);
    spriteImageArchiveInitFromBuffer(statusMenuWantedSecondarySpriteArchive, mllGetEntryData(statusMenuWantedArchiveBuffer, 1));
}

/* NON_MATCHING: statusMenuCrewSelectionCursorTask - Verified ID-0x66 callback domain removes the unused r4 live-in; coordinate conversion and branch scheduling still differ. */
void statusMenuCrewSelectionCursorTask(statusMenuWidgetTaskView *task) {
    f32 cursorY;
    s32 rowOffsetY;
    s32 selectedRow;
    u8 taskState;
    statusMenuWidgetAnimation *animation;
    statusMenuWidgetView *widget;
    statusMenuWidgetView *activeWidget;

    widget = task->work;
    animation = &widget->unk8;
    /* [V] Sole registration 8019786C is selected only for ID 0x66;
     * 80197974 stores that ID. Neither scheduler supplies a second argument. */
    selectedRow = lbl_80307638.crewSelectedRow;
    rowOffsetY = (s32)((u32)selectedRow * 0x18);
    cursorY = (f32)(s32)((u32)rowOffsetY + 0x7C);
    statusMenuSetWidgetTargetPosition(animation, lbl_8034B288, cursorY);
    statusMenuSetWidgetPosition(animation, lbl_8034B288, cursorY);
    taskState = task->state;
    switch ((s32) taskState) {                        /* irregular */
    case 0:
    case 0xFE:
        task->state = 1U;
        /* fallthrough */
    case 0x1:
        statusMenuUpdateWidgetAnimation(animation);
        menuAnimUpdateEdgePoints(animation);
        activeWidget = task->work;
        if ((s32) activeWidget->unk0 == 1) {
            activeWidget->unk74.unk18 = (f32) lbl_8034710C->work->menu->unk74;
            mapEnqueueRenderRequest(task->work);
            return;
        }
        return;
    case 0x64:
        task->state = 0xFFU;
        return;
    case 0xFF:
        widgetFreeBuffers(task->work);
        task->flags = (u8) (task->flags | 0x40);
        break;
    }
}

/* NON_MATCHING: statusMenuCrewAssignmentGridTask - Coordinate temporaries, literal references and callback return scheduling still differ. */
void statusMenuCrewAssignmentGridTask(statusMenuWidgetTaskView *task) {
    f32 savedTextPriority;
    s16 headerY;
    s16 gridX;
    s16 gridY;
    statusMenuCrewAssignmentGrid *grid;
    u8 taskState;
    statusMenuWidgetAnimation *animation;
    statusMenuWidgetView *widget;
    statusMenuWidgetView *gridWidget;

    animation = &task->work->unk8;
    if ((s32) lbl_803475D8 != 0) {
        task->state = 0xFFU;
    }
    taskState = task->state;
    switch ((s32) taskState) {                        /* irregular */
    case 0:
    case 0xFE:
        task->state = 1U;
        /* fallthrough */
    case 0x1:
        statusMenuUpdateWidgetAnimation(animation);
        menuAnimUpdateEdgePoints(animation);
        widget = task->work;
        if ((s32) widget->unk0 == 1) {
            statusMenuDrawWidgetFrame(widget);
            gridWidget = task->work;
            grid = gridWidget->unkBC;
            gridX = (s16)(gridWidget->unk8.unk24);
            gridY = (s16)(gridWidget->unk8.unk28);
            savedTextPriority = textGetPriority();
            textSetPriority(lbl_8034B2A8);
            textPushColor();
            textSetColor(0xFF201008U);
            headerY = gridY + 4;
            textQueueString((s16) (gridX + 0x98), headerY, lbl_8034B2AC);
            textQueueString((s16) (gridX + 0x140), headerY, lbl_802B44C0);
            statusMenuDrawCrewAssignmentGrid(gridX, gridY, grid);
            textPopColor(1);
            textSetPriority(savedTextPriority);
            return;
        }
        return;
    case 0x64:
        task->state = 0xFFU;
        return;
    case 0xFF:
        widgetFreeBuffers(task->work);
        task->flags = (u8) (task->flags | 0x40);
        break;
    }
}

/* NON_MATCHING: statusMenuEquipmentDetailTask - pass 1: typed work access and callback state dispatch change register/branch scheduling. */
void statusMenuEquipmentDetailTask(statusMenuWidgetTaskView *task) {
    statusMenuWidgetView *widget;
    statusMenuWidgetView *activeWidget;
    u8 taskState;
    statusMenuEquipmentDetailConfig *detail;
    statusMenuWidgetAnimation *animation;

    widget = task->work;
    detail = widget->unkBC;
    animation = &widget->unk8;
    if ((s32) lbl_803475D8 != 0) {
        task->state = 0xFFU;
    }
    taskState = task->state;
    switch ((s32) taskState) {                        /* irregular */
    case 0:
    case 0xFE:
        task->state = 1U;
        /* fallthrough */
    case 0x1:
        statusMenuUpdateWidgetAnimation(animation);
        menuAnimUpdateEdgePoints(animation);
        activeWidget = task->work;
        if (activeWidget->unk0 == 1) {
            statusMenuDrawWidgetFrame(activeWidget);
            if ((s32) detail->cacheIndex != 4) {
                drawEquipmentStatsPanel(task->work);
                return;
            }
            statusMenuDrawEquipmentCharacterAvailability(task->work);
            return;
        }
        return;
    case 0x64:
        task->state = 0xFFU;
        return;
    case 0xFF:
        widgetFreeBuffers(task->work);
        task->flags = (u8) (task->flags | 0x40);
        break;
    }
}

void statusMenuWeaponElementSelectorTask(statusMenuWidgetTaskView *task) {
    statusMenuWidgetView *widget;
    u8 taskState;
    statusMenuWidgetAnimation *animation;

    animation = &task->work->unk8;
    if ((s32) lbl_803475D8 != 0) {
        task->state = 0xFFU;
    }
    taskState = task->state;
    switch ((s32) taskState) {                        /* irregular */
    case 0:
    case 0xFE:
        task->state = 1U;
        /* fallthrough */
    case 0x1:
        statusMenuUpdateWidgetAnimation(animation);
        menuAnimUpdateEdgePoints(animation);
        widget = task->work;
        if (widget->unk0 == 1) {
            statusMenuDrawWidgetFrame(widget);
            statusMenuDrawWeaponElementSelector(task->work);
        }
        return;
    case 0x64:
        task->state = 0xFFU;
        return;
    case 0xFF:
        widgetFreeBuffers(task->work);
        task->flags = (u8) (task->flags | 0x40);
        break;
    }
}

/* NON_MATCHING: statusMenuListSelectionCursorTask - Bounded permuting and three local probes leave r0/r4 allocation and the implicit conversion-bias relocation different. */
void statusMenuListSelectionCursorTask(statusMenuWidgetTaskView *task) {
    f32 cursorY;
    s32 rowOffsetY;
    s32 selectedRowOrSlot;
    u8 taskState;
    statusMenuWidgetAnimation *animation;
    statusMenuWidgetView *widget;
    statusMenuWidgetView *activeWidget;

    widget = task->work;
    selectedRowOrSlot = widget->unk4;
    animation = &widget->unk8;
    /* [V] 80196AA8..80196AD8 passes only 0x61..0x67 to the factory;
     * 0x66/0x67 use different callbacks. Every reachable ID assigns selectedRowOrSlot. */
    switch (selectedRowOrSlot) {                              /* switch 1; irregular */
    case 0x61:                                      /* switch 1 */
        selectedRowOrSlot = lbl_80307638.inventorySelectedRow;
        break;
    case 0x62:                                      /* switch 1 */
        selectedRowOrSlot = lbl_80307638.spellSelectedRow;
        break;
    case 0x63:                                      /* switch 1 */
        selectedRowOrSlot = lbl_80307638.equipmentSelectedRow;
        break;
    case 0x64:                                      /* switch 1 */
        selectedRowOrSlot = lbl_80307638.abilitySelectedRow;
        break;
    case 0x65:                                      /* switch 1 */
        selectedRowOrSlot = lbl_80307638.shipEquipmentSelectedRow;
        break;
    }
    rowOffsetY = (s32)((u32)selectedRowOrSlot * 0x18);
    cursorY = (f32)(s32)((u32)rowOffsetY + 0xCC);
    statusMenuSetWidgetTargetPosition(animation, lbl_8034B308, cursorY);
    statusMenuSetWidgetPosition(animation, lbl_8034B308, cursorY);
    taskState = task->state;
    switch ((s32) taskState) {                      /* switch 2; irregular */
    case 0:
    case 0xFE:                                      /* switch 2 */
        task->state = 1U;
        /* fallthrough */
    case 0x1:                                       /* switch 2 */
        statusMenuUpdateWidgetAnimation(animation);
        menuAnimUpdateEdgePoints(animation);
        activeWidget = task->work;
        if ((s32) activeWidget->unk0 == 1) {
            activeWidget->unk74.unk18 = (f32) lbl_8034710C->work->menu->unk74;
            mapEnqueueRenderRequest(task->work);
        }
        return;
    case 0x64:                                      /* switch 2 */
        task->state = 0xFFU;
        return;
    case 0xFF:                                      /* switch 2 */
        widgetFreeBuffers(task->work);
        task->flags = (u8) (task->flags | 0x40);
        break;
    }
    return;
}

void statusMenuDisplayListTask(statusMenuWidgetTaskView *task) {
    f32 savedTextPriority;
    s32 messageX;
    s32 messageY;
    const u8 *emptyListText;
    s32 headerWidgetSlot;
    u8 taskState;
    u8 scope;
    statusMenuWidgetAnimation *animation;
    statusMenuListPageView *list;
    statusMenuWidgetView *widget;
    statusMenuWidgetView *activeWidget;
    statusMenuWidgetView *headerWidget;

    widget = task->work;
    list = widget->unkBC;
    animation = &widget->unk8;
    if ((s32) lbl_803475D8 != 0) {
        task->state = 0xFFU;
    }
    taskState = task->state;
    switch ((s32) taskState) {                        /* switch 1; irregular */
    case 0:
    case 0xFE:                                      /* switch 1 */
        task->state = 1U;
        /* fallthrough */
    case 0x1:                                       /* switch 1 */
        statusMenuUpdateWidgetAnimation(animation);
        menuAnimUpdateEdgePoints(animation);
        activeWidget = task->work;
        if ((s32) activeWidget->unk0 != 1) {
            return;
        } else {
            statusMenuDrawWidgetFrame(activeWidget);
            if ((s32) list->valid == 1) {
                statusMenuDrawDisplayList(task->work);
                return;
            }
            scope = list->scope;
            switch ((s8) scope) {               /* switch 2; irregular */
            case 1:                                 /* switch 2 */
                headerWidgetSlot = 0x3A;
                emptyListText = lbl_802EBB54;
                break;
            case 0:                                 /* switch 2 */
                headerWidgetSlot = 0x33;
                emptyListText = lbl_802EBB48;
                break;
            case 3:                                 /* switch 2 */
                headerWidgetSlot = 0x41;
                emptyListText = lbl_802EBB34;
                break;
            case 2:                                 /* switch 2 */
                headerWidgetSlot = 0x48;
                emptyListText = lbl_802EBB68;
                break;
            case 4:                                 /* switch 2 */
                headerWidgetSlot = 0x4F;
                emptyListText = lbl_802EBB7C;
                break;
            }
            if (headerWidgetSlot != (s32) task->work->unk4) {
                headerWidget = lbl_80306F88.tasks[headerWidgetSlot]->work;
                messageX = (s32)(headerWidget->unk8.unk24);
                messageY = (s32)(headerWidget->unk8.unk28);
                textPushColor();
                textSetColor(0xFF201008U);
                savedTextPriority = textGetPriority();
                textSetPriority(task->work->unk74.unk0);
                textQueueString((s16)((u32)messageX + 0x34), (s16)((u32)messageY + 0xC), emptyListText);
                textSetPriority(savedTextPriority);
                textPopColor(1);
                return;
            }
        }
        break;
    case 0x64:                                      /* switch 1 */
        task->state = 0xFFU;
        return;
    case 0xFF:                                      /* switch 1 */
        widgetFreeBuffers(task->work);
        task->flags = (u8) (task->flags | 0x40);
        break;
    }
}

/* NON_MATCHING: drawEquipmentStatsPanel - Typed cache/sprite views and structured searches still change register allocation and literal references. */
void drawEquipmentStatsPanel(statusMenuWidgetView *widget) {
    f32 savedTextPriority;
    s32 nameY;
    s16 panelX;
    s16 panelY;
    s16 characterIndex;
    s16 equippedCharacterIndex;
    s32 column3ValueX;
    s32 column3LabelX;
    s32 column2ValueX;
    s32 column2LabelX;
    s32 column1ValueX;
    s32 column1LabelX;
    s32 secondLabelY;
    s32 firstValueY;
    s32 secondValueY;
    s32 firstLabelY;
    u8 cacheIndex;
    u8 equipmentCategory;
    statusMenuEquipmentDetailConfig *detail;
    statusMenuEquipmentItemCache *item;
    statusMenuImageView *effect16Label;
    statusMenuImageView *effect17Label;
    statusMenuImageView *effect1Label;
    statusMenuImageView *effect18Label;
    statusMenuImageView *effect19Label;
    statusMenuImageView *effect20Label;
    statusMenuImageView *effect4Label;
    statusMenuEquipmentItemCache *comparedItem;
    statusMenuImageView *equipmentIcon;

    detail = widget->unkBC;
    panelX = (s16)(widget->unk8.unk24);
    panelY = (s16)(widget->unk8.unk28);
    savedTextPriority = textGetPriority();
    textSetPriority(10.0f + widget->unk74.unk0);
    textPushColor();
    textSetColor(0xFF201008U);
    cacheIndex = detail->cacheIndex;
    switch ((s8) cacheIndex) {                         /* switch 1; irregular */
    case 0:                                         /* switch 1 */
        for (characterIndex = 0; characterIndex < 6; ++characterIndex) {
            if (detail->itemCache->equippableCharacters & (1U << characterIndex)) break;
        }
        switch (characterIndex) {                          /* switch 2; irregular */
        case 0:                                     /* switch 2 */
            equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x2B);
            break;
        case 1:                                     /* switch 2 */
            equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x2C);
            break;
        case 2:                                     /* switch 2 */
            equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x2D);
            break;
        case 3:                                     /* switch 2 */
            equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x2E);
            break;
        case 4:                                     /* switch 2 */
            equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x2F);
            break;
        case 5:                                     /* switch 2 */
            equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x30);
            break;
        default:                                    /* switch 2 */
            equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x2B);
            break;
        }
        personTintSprite((s32) (s8) characterIndex, equipmentIcon);
        break;
    case 1:                                         /* switch 1 */
        equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x31);
        break;
    case 2:                                         /* switch 1 */
        equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x33);
        break;
    case 3:                                         /* switch 1 */
        comparedItem = detail->itemCache;
        equipmentCategory = comparedItem->equipmentCategory;
        switch ((s8) equipmentCategory) {                   /* switch 3; irregular */
        case 1:                                     /* switch 3 */
            for (equippedCharacterIndex = 0; equippedCharacterIndex < 6; ++equippedCharacterIndex) {
                if (comparedItem->equippableCharacters & (1U << equippedCharacterIndex)) break;
            }
            switch (equippedCharacterIndex) {                    /* switch 4; irregular */
            case 0:                                 /* switch 4 */
                equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x2B);
                break;
            case 1:                                 /* switch 4 */
                equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x2C);
                break;
            case 2:                                 /* switch 4 */
                equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x2D);
                break;
            case 3:                                 /* switch 4 */
                equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x2E);
                break;
            case 4:                                 /* switch 4 */
                equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x2F);
                break;
            case 5:                                 /* switch 4 */
                equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x30);
                break;
            default:                                /* switch 4 */
                equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x2B);
                break;
            }
            if (gameState.characters[equippedCharacterIndex].weaponId == (s32) detail->itemCache->itemId) {
                personTintSprite((s32) (s8) equippedCharacterIndex, equipmentIcon);
            } else {
                equipmentIcon->unk4->unk14 = -1;
            }
            break;
        case 2:                                     /* switch 3 */
            equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x31);
            break;
        case 3:                                     /* switch 3 */
            equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x33);
            break;
        }
        break;
    case 5:                                         /* switch 1 */
        statusMenuLoadItemDetailCache(5, gameState.characters[2].weaponId, 1);
        equipmentIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x2D);
        if ((s16) gameState.characters[2].weaponId == (s32) detail->itemCache->itemId) {
            personTintSprite(2, equipmentIcon);
        } else {
            equipmentIcon->unk4->unk14 = -1;
        }
        break;
    }
    nameY = panelY + 6;
    equipmentIcon->unk14 = (f32) (panelX + 0x18);
    equipmentIcon->unk18 = (f32) nameY;
    spriteDrawImageQuadsWithStateDefaultTexture(equipmentIcon, 10.0f + widget->unk74.unk0, widget->unk74.unk4, 1.0f, 1.0f, widget->unk74.unkC, widget->unk74.unk8, 1);
    equipmentIcon->unk4->unk14 = -1;
    item = detail->itemCache;
    if ((s32) item->itemId == -1) {
        textQueueString((s16) (panelX + 0x32), (s16)(nameY), lbl_802EBB20);
    } else {
        textQueueString((s16) (panelX + 0x32), (s16)(nameY), (const u8 *)detail->itemCache->name);
    }
    effect16Label = spriteImageArchiveGetImage(lbl_803470F4, 0x10);
    column1LabelX = panelX + 4;
    firstLabelY = panelY + 0x1E;
    effect16Label->unk14 = (f32) column1LabelX;
    effect16Label->unk18 = (f32) firstLabelY;
    spriteDrawFieldImageTilesWithState(effect16Label, 10.0f + widget->unk74.unk0, widget->unk74.unk4, 1.0f, 1.0f, widget->unk74.unkC, widget->unk74.unk8);
    column1ValueX = panelX + 0x33;
    firstValueY = panelY + 0x22;
    statusMenuDrawSignedNumber(detail->itemCache->effect16, 0xFF201008U, 0, (f32) column1ValueX, (f32) firstValueY, 10.0f + widget->unk74.unk0);
    effect17Label = spriteImageArchiveGetImage(lbl_803470F4, 0x11);
    column2LabelX = panelX + 0x4C;
    effect17Label->unk14 = (f32) column2LabelX;
    effect17Label->unk18 = (f32) firstLabelY;
    spriteDrawFieldImageTilesWithState(effect17Label, 10.0f + widget->unk74.unk0, widget->unk74.unk4, 1.0f, 1.0f, widget->unk74.unkC, widget->unk74.unk8);
    column2ValueX = panelX + 0x7B;
    statusMenuDrawSignedNumber(detail->itemCache->effect17, 0xFF201008U, 0, (f32) column2ValueX, (f32) firstValueY, 10.0f + widget->unk74.unk0);
    effect1Label = spriteImageArchiveGetImage(lbl_803470F4, 0x12);
    column3LabelX = panelX + 0x94;
    effect1Label->unk14 = (f32) column3LabelX;
    effect1Label->unk18 = (f32) firstLabelY;
    spriteDrawFieldImageTilesWithState(effect1Label, 10.0f + widget->unk74.unk0, widget->unk74.unk4, 1.0f, 1.0f, widget->unk74.unkC, widget->unk74.unk8);
    column3ValueX = panelX + 0xC3;
    statusMenuDrawSignedNumber(detail->itemCache->effect1, 0xFF201008U, 0, (f32) column3ValueX, (f32) firstValueY, 10.0f + widget->unk74.unk0);
    effect18Label = spriteImageArchiveGetImage(lbl_803470F4, 0x13);
    effect18Label->unk14 = (f32) (panelX + 0xDC);
    effect18Label->unk18 = (f32) firstLabelY;
    spriteDrawFieldImageTilesWithState(effect18Label, 10.0f + widget->unk74.unk0, widget->unk74.unk4, 1.0f, 1.0f, widget->unk74.unkC, widget->unk74.unk8);
    statusMenuDrawSignedNumber(detail->itemCache->effect18, 0xFF201008U, 0, (f32) (panelX + 0x10B), (f32) firstValueY, 10.0f + widget->unk74.unk0);
    effect19Label = spriteImageArchiveGetImage(lbl_803470F4, 0x14);
    secondLabelY = panelY + 0x36;
    effect19Label->unk14 = (f32) column1LabelX;
    effect19Label->unk18 = (f32) secondLabelY;
    spriteDrawFieldImageTilesWithState(effect19Label, 10.0f + widget->unk74.unk0, widget->unk74.unk4, 1.0f, 1.0f, widget->unk74.unkC, widget->unk74.unk8);
    secondValueY = panelY + 0x3A;
    statusMenuDrawSignedNumber(detail->itemCache->effect19, 0xFF201008U, 0, (f32) column1ValueX, (f32) secondValueY, 10.0f + widget->unk74.unk0);
    effect20Label = spriteImageArchiveGetImage(lbl_803470F4, 0x15);
    effect20Label->unk14 = (f32) column2LabelX;
    effect20Label->unk18 = (f32) secondLabelY;
    spriteDrawFieldImageTilesWithState(effect20Label, 10.0f + widget->unk74.unk0, widget->unk74.unk4, 1.0f, 1.0f, widget->unk74.unkC, widget->unk74.unk8);
    statusMenuDrawSignedNumber(detail->itemCache->effect20, 0xFF201008U, 0, (f32) column2ValueX, (f32) secondValueY, 10.0f + widget->unk74.unk0);
    effect4Label = spriteImageArchiveGetImage(lbl_803470F4, 0x16);
    effect4Label->unk14 = (f32) column3LabelX;
    effect4Label->unk18 = (f32) secondLabelY;
    spriteDrawFieldImageTilesWithState(effect4Label, 10.0f + widget->unk74.unk0, widget->unk74.unk4, 1.0f, 1.0f, widget->unk74.unkC, widget->unk74.unk8);
    statusMenuDrawSignedNumber(detail->itemCache->effect4, 0xFF201008U, 0, (f32) column3ValueX, (f32) secondValueY, 10.0f + widget->unk74.unk0);
    textPopColor(1);
    textSetPriority(savedTextPriority);
}

/* NON_MATCHING: statusMenuDrawEquipmentCharacterAvailability - Structured six-bit/person traversal still changes unrolling, register allocation and literal references. */
void statusMenuDrawEquipmentCharacterAvailability(statusMenuWidgetView *widget) {
    f32 savedTextPriority;
    f32 availabilityAlpha;
    s16 panelX;
    s16 panelY;
    s16 characterIndex;
    s32 iconY;
    s32 temp_r3;
    s32 temp_r3_2;
    s32 temp_r3_3;
    s32 characterMask;
    s32 var_ctr;
    s32 iconX;
    s32 recruitedMask;
    u32 temp_r6;
    u32 temp_r6_2;
    u32 flagId;
    CharacterRecord *character;
    u8 weaponElement;
    statusMenuImageView *elementOverlay;
    statusMenuEquipmentDetailConfig *detail;
    statusMenuImageView *characterIcon;

    detail = widget->unkBC;
    panelX = (s16)(widget->unk8.unk24);
    panelY = (s16)(widget->unk8.unk28);
    savedTextPriority = textGetPriority();
    textSetPriority(10.0f + widget->unk74.unk0);
    textPushColor();
    textSetColor(0xFF201008U);
    recruitedMask = 0;
    for (flagId = 0x402; flagId < 0x408; ++flagId) {
        if (flag85C00(flagId)) recruitedMask |= 1U << (flagId - 0x402);
    }
    character = ((CharacterRecord *)&gameState);
    characterIndex = 0;
    iconX = panelX + 0x16;
    iconY = panelY + 0xC;
    for (; characterIndex < 6; ++characterIndex, ++character, iconX += 0x30) {
        characterMask = 1 << characterIndex;
        if ((s32) ((recruitedMask & characterMask) != 0) == 1) {
            if (!(detail->itemCache->equippableCharacters & characterMask)) {
                availabilityAlpha = 0.5f;
            } else {
                availabilityAlpha = 1.0f;
            }
            switch (characterIndex) {                      /* switch 1; irregular */
            case 0:                                 /* switch 1 */
                characterIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x48);
                break;
            case 1:                                 /* switch 1 */
                characterIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x49);
                break;
            case 2:                                 /* switch 1 */
                characterIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x4A);
                break;
            case 3:                                 /* switch 1 */
                characterIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x4B);
                break;
            case 4:                                 /* switch 1 */
                characterIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x4C);
                break;
            case 5:                                 /* switch 1 */
                characterIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x4D);
                break;
            }
            weaponElement = character->weaponElement;
            elementOverlay = spriteImageArchiveGetImage(lbl_803470F0, 0x4E);
            switch ((s8) weaponElement) {                 /* switch 2; irregular */
            case 0:                                 /* switch 2 */
                elementOverlay->unk4->unk14 = 0xFF20FF0A;
                break;
            case 1:                                 /* switch 2 */
                elementOverlay->unk4->unk14 = 0xFFFF4020;
                break;
            case 2:                                 /* switch 2 */
                elementOverlay->unk4->unk14 = 0xFFC800FF;
                break;
            case 3:                                 /* switch 2 */
                elementOverlay->unk4->unk14 = 0xFF0096FF;
                break;
            case 4:                                 /* switch 2 */
                elementOverlay->unk4->unk14 = -0x3800;
                break;
            case 5:                                 /* switch 2 */
                elementOverlay->unk4->unk14 = 0xFFDCDCDC;
                break;
            }
            characterIcon->unk14 = (f32) iconX;
            characterIcon->unk18 = (f32) iconY;
            spriteDrawImageQuadsWithStateDefaultTexture(characterIcon, 10.0f + widget->unk74.unk0, widget->unk74.unk4, availabilityAlpha, 1.0f, widget->unk74.unkC, widget->unk74.unk8, 1);
            elementOverlay->unk14 = (f32) iconX;
            elementOverlay->unk18 = (f32) iconY;
            spriteDrawImageQuadsWithStateDefaultTexture(elementOverlay, 0.05f + (10.0f + widget->unk74.unk0), widget->unk74.unk4, availabilityAlpha, 1.0f, widget->unk74.unkC, widget->unk74.unk8, 1);
        }

    }
    textPopColor(1);
    textSetPriority(savedTextPriority);
}

/* NON_MATCHING: statusMenuInitCategoryListSprites - implicit signed-to-float conversion uses a different pool symbol; explicit bias probe changes code. */
void statusMenuInitCategoryListSprites(statusMenuListPageView *list, statusMenuWidgetSprites *layout, s8 categoryIndex, f32 layoutValue) {
    u8 scope;
    statusMenuImageView *categoryIcon;
    statusMenuImageView *categoryTab;

    layout->unk0 = (f32) lbl_8034B334;
    layout->unk4 = lbl_8034B31C;
    layout->unk10 = lbl_8034B320;
    layout->unk14 = layoutValue;
    layout->unk18 = lbl_8034B320;
    layout->unk1C = lbl_8034B31C;
    layout->unk8 = 0;
    layout->unkC = 0;
    scope = list->scope;
    switch ((s8) scope) {                         /* switch 1; irregular */
    case 1:                                         /* switch 1 */
        switch (categoryIndex) {                             /* switch 2; irregular */
        case 0:                                     /* switch 2 */
            categoryTab = spriteImageArchiveGetImage(lbl_803470F0, 0x21);
            categoryIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x34);
            break;
        case 1:                                     /* switch 2 */
            categoryTab = spriteImageArchiveGetImage(lbl_803470F0, 0x22);
            categoryIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x35);
            break;
        case 2:                                     /* switch 2 */
            categoryTab = spriteImageArchiveGetImage(lbl_803470F0, 0x23);
            categoryIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x37);
            break;
        case 3:                                     /* switch 2 */
            categoryTab = spriteImageArchiveGetImage(lbl_803470F0, 0x24);
            categoryIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x36);
            break;
        case 4:                                     /* switch 2 */
            categoryTab = spriteImageArchiveGetImage(lbl_803470F0, 0x25);
            categoryIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x38);
            break;
        case 5:                                     /* switch 2 */
            categoryTab = spriteImageArchiveGetImage(lbl_803470F0, 0x26);
            categoryIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x39);
            break;
        default:                                    /* switch 2 */
            categoryTab = spriteImageArchiveGetImage(lbl_803470F0, 0x21);
            categoryIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x34);
            break;
        }
        break;
    case 0:                                         /* switch 1 */
        switch (categoryIndex) {                             /* switch 3; irregular */
        case 0:                                     /* switch 3 */
            categoryTab = spriteImageArchiveGetImage(lbl_803470F0, 0x21);
            categoryIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x32);
            break;
        case 1:                                     /* switch 3 */
            categoryTab = spriteImageArchiveGetImage(lbl_803470F0, 0x22);
            categoryIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x5D);
            break;
        case 2:                                     /* switch 3 */
            categoryTab = spriteImageArchiveGetImage(lbl_803470F0, 0x23);
            categoryIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x31);
            break;
        case 3:                                     /* switch 3 */
            categoryTab = spriteImageArchiveGetImage(lbl_803470F0, 0x24);
            categoryIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x33);
            break;
        case 4:                                     /* switch 3 */
            categoryTab = spriteImageArchiveGetImage(lbl_803470F0, 0x25);
            categoryIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x41);
            break;
        case 5:                                     /* switch 3 */
            categoryTab = spriteImageArchiveGetImage(lbl_803470F0, 0x26);
            categoryIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x3C);
            break;
        default:                                    /* switch 3 */
            categoryTab = spriteImageArchiveGetImage(lbl_803470F0, 0x21);
            categoryIcon = spriteImageArchiveGetImage(lbl_803470F0, 0x32);
            break;
        }
        break;
    }
    initAllocSpriteGroupArrays(layout, 2, 0, 0);
    layout->unk20[0] = categoryTab;
    layout->unk24[0].x = lbl_8034B31C;
    layout->unk24[0].y = (f32) lbl_8034B338;
    layout->unk20[1] = categoryIcon;
    layout->unk24[1].x = (f32) ((categoryIndex * 0x30) + 0x14);
    layout->unk24[1].y = (f32) lbl_8034B338;
    layout->unk44 = 0;
}
