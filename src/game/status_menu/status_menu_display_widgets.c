#include "game/status_menu/status_menu_display_widgets.h"
#include "game/graphics/text_font.h"
#include "game/system/game_state.h"

typedef StatusMenuWidget Widget;
typedef StatusMenuAnimation Animation;
typedef StatusMenuSpriteLayout SpriteLayout;
typedef StatusMenuSpriteView Sprite;
typedef statusMenuCharacterPanelConfig CharacterPanelConfig;
typedef statusMenuCharacterDataView Character;
typedef statusMenuCharacterStatsView CharacterStats;
typedef struct statusMenuHelpTextConfig { s32 unk0; const u8 *text; } statusMenuHelpTextConfig;
typedef struct statusMenuExperienceLabels { const u8 *experience,*experienceRemaining; } statusMenuExperienceLabels;

extern StatusMenuContext lbl_80306F88;
extern StatusMenuItemDetail lbl_803072E8[6];
extern StatusMenuState lbl_80307638[22];
extern CharacterStats lbl_8030B4D4[];
extern statusMenuEquipmentNameView lbl_802C6190[],lbl_802C6E10[];
extern statusMenuOptionLabels lbl_802E9908[];
extern statusMenuExperienceLabels lbl_803467C0;
extern UnkTask *lbl_8034710C;
extern s32 lbl_803475D8,lbl_80347128;
extern void *lbl_803470E8,*lbl_803470F0,*lbl_803470F4;
extern const u8 lbl_802B45CC[],lbl_802EBB20[],lbl_8034B3D8[],lbl_8034B3F4[];
extern const f32 lbl_8034B350,lbl_8034B354,lbl_8034B358,lbl_8034B35C;
extern const f32 lbl_8034B3C0,lbl_8034B3C4,lbl_8034B3C8,lbl_8034B3CC,lbl_8034B3D0,lbl_8034B3D4;
extern const f32 lbl_8034B3E8,lbl_8034B3EC,lbl_8034B3F0;
extern void menuAnimUpdateEdgePoints(Animation *),mapEnqueueRenderRequest(Widget *),fn_80296EEC(s32,s32,s32);
extern Sprite *spriteImageArchiveGetImage(void *,s32);
extern void spriteDrawFieldImageTilesWithState(Sprite *,s32,s32,f32,f32,f32,f32);
extern s32 statusMenuGetOptionSelection(s32),itemGetCategory(s32),getCharacterSkillRemaining(s32,s32),characterGetExperienceRemaining(s32);
extern void charRecalcDerivedStats(s32);
extern const u8 *itemGetName(s32);
extern void *playerGetRankRecord(s32);

#pragma dont_inline on

/* NON_MATCHING: statusMenuInitDisplayList - pass 1: unused query scratch and narrowed argument scheduling differ. */
void statusMenuInitDisplayList(statusMenuDisplayList *list,s32 characterIndex,s32 category,u32 scope,s32 page)
{
    u8 queryScratch[0x80];
    list->scope=scope; list->characterIndex=characterIndex; list->category=category;
    if((s8)category==-1) { list->valid=0; return; }
    statusMenuFillDisplayList(list,queryScratch,characterIndex,(s8)category,list->scope,(s8)page);
}

/* NON_MATCHING: statusMenuFillDisplayList - pass 1: six typed row copies use different unrolling and stack allocation. */
void statusMenuFillDisplayList(statusMenuDisplayList *list,void *unusedScratch,s32 characterIndex,s32 category,s32 unusedScope,s32 page)
{
    StatusMenuListQuery query;
    s32 rowIndex;
    statusMenuQueryListPage(&query,characterIndex,category,page,list->scope);
    if(category!=query.unk4) { list->valid=0; return; }
    list->valid=1;
    for(rowIndex=0;rowIndex<6;rowIndex++) {
        list->rows[rowIndex].count=query.unk10[rowIndex].unk1;
        list->rows[rowIndex].text=query.unk10[rowIndex].unkC;
        list->rows[rowIndex].unkC=query.unk10[rowIndex].unk10;
        list->rows[rowIndex].enabled=query.unk10[rowIndex].unk0;
        list->rows[rowIndex].iconIndex=query.unk10[rowIndex].unk2>>8;
        list->rows[rowIndex].entryId=query.unk10[rowIndex].unk6;
    }
}

s32 statusMenuGetEquippedWeaponColor(s32 weaponId,u32 *elementColor)
{
    s32 partyIndex;
    *elementColor=0;
    for(partyIndex=0;partyIndex<lbl_80306F88.partyCount;partyIndex++) {
        Character *character=(Character *)&gameState.characters[gameState.party[partyIndex]];
        if(weaponId==character->weaponId) {
            switch(character->weaponElement) {
            case 0: *elementColor=0xFF20FF0A; break;
            case 1: *elementColor=0xFFFF4020; break;
            case 2: *elementColor=0xFFC800FF; break;
            case 3: *elementColor=0xFF0096FF; break;
            case 4: *elementColor=0xFFFFC800; break;
            case 5: *elementColor=0xFFDCDCDC; break;
            default: *elementColor=0xFFFFFFFF; break;
            }
            return 1;
        }
    }
    return 0;
}

void statusMenuHelpTextTask(UnkTask *task) {
    f32 savedTextPriority;
    statusMenuHelpTextConfig *textConfig;
    s32 textY;
    s32 textX;
    u8 taskState;
    Widget *textWidget;
    Animation *animation;
    Widget *widget;

    animation = &((Widget *)task->unk24)->unk8;
    if ((s32) lbl_803475D8 != 0) {
        task->unk19[0] = 0xFFU;
    }
    taskState = task->unk19[0];
    switch ((s32) taskState) {
    case 0:
    case 0xFE:
        task->unk19[0] = 1U;
        /* fallthrough */
    case 0x1:
        statusMenuUpdateWidgetAnimation(animation);
        menuAnimUpdateEdgePoints(animation);
        widget = task->unk24;
        if ((s32) widget->unk0 == 1) {
            statusMenuDrawWidgetFrame(widget);
            textWidget = task->unk24;
            textConfig = textWidget->unkBC;
            if ((u8 *) textConfig->text != 0) {
                textX = (s32) textWidget->unk8.unk24;
                textY = (s32) textWidget->unk8.unk28;
                savedTextPriority = textGetPriority();
                textSetPriority(lbl_8034B350 + textWidget->unk74.unk0);
                textPushColor();
                textSetColor(0xFF201008U);
                textQueueString((s16) ((u32)textX + 0x14), (s16) ((u32)textY + 0xC), textConfig->text);
                textPopColor(1);
                textSetPriority(savedTextPriority);
            }
        }
        return;
    case 0x64:
        task->unk19[0] = 0xFFU;
        return;
    case 0xFF:
        widgetFreeBuffers(task->unk24);
        task->unk18 = (u8) (task->unk18 | 0x40);
        break;
    }
}

void statusMenuInitHelpTextSprites(SpriteLayout *layout) {
    layout->unk0 = (f32) lbl_8034B354;
    layout->unk4 = (f32) lbl_8034B358;
    layout->unk10 = (f32) lbl_8034B35C;
    layout->unk14 = (f32) lbl_8034B358;
    layout->unk18 = (f32) lbl_8034B35C;
    layout->unk1C = (f32) lbl_8034B358;
    layout->unk8 = 0;
    layout->unkC = 0;
    initAllocSpriteGroupArrays(layout, 1, 0, 1);
    *layout->unk20 = spriteImageArchiveGetImage(lbl_803470F0, 0x27);
    layout->unk24->x = (f32) lbl_8034B358;
    layout->unk24->y = (f32) lbl_8034B358;
    *layout->unk2C = spriteImageArchiveGetImage(lbl_803470E8, 4);
    layout->unk30->x = (f32) lbl_8034B358;
    layout->unk30->y = (f32) lbl_8034B358;
    layout->unk44 = 0;
}

void statusMenuInitOptionConfig(s32 *optionIndexOut, s32 optionIndex) {
    *optionIndexOut = (s32) (s8)optionIndex;
}

void statusMenuOptionTask(UnkTask *task) {
    Widget *widget;
    u8 taskState;
    Animation *animation;

    animation = &((Widget *)task->unk24)->unk8;
    if ((s32) lbl_803475D8 != 0) {
        task->unk19[0] = 0xFFU;
    }
    taskState = task->unk19[0];
    switch ((s32) taskState) {
    case 0:
    case 0xFE:
        task->unk19[0] = 1U;
        /* fallthrough */
    case 0x1:
        statusMenuUpdateWidgetAnimation(animation);
        menuAnimUpdateEdgePoints(animation);
        widget = task->unk24;
        if ((s32) widget->unk0 == 1) {
            statusMenuDrawWidgetFrame(widget);
            statusMenuDrawOption(task->unk24);
        }
        return;
    case 0x64:
        task->unk19[0] = 0xFFU;
        return;
    case 0xFF:
        widgetFreeBuffers(task->unk24);
        task->unk18 = (u8) (task->unk18 | 0x40);
        break;
    }
}

/* NON_MATCHING: statusMenuDrawOption - Text-coordinate scheduling and register allocation differ. */
void statusMenuDrawOption(Widget *widget) {
    f32 savedTextPriority;
    s16 panelX;
    s16 panelY;
    s16 textY;
    s16 selectedChoice;
    s32 *optionIndex;

    optionIndex = widget->unkBC;
    panelX = (s16) widget->unk8.unk24;
    panelY = (s16) widget->unk8.unk28;
    savedTextPriority = textGetPriority();
    textSetPriority(10.0f + widget->unk74.unk0);
    textPushColor();
    textSetColor(0xFF201008U);
    textY = panelY + 0x11;
    textQueueString((s16) (panelX + 0x12), textY, (&lbl_802E9908[*optionIndex])->label);
    selectedChoice = statusMenuGetOptionSelection((s8) *optionIndex);
    switch (selectedChoice) {
    case 0:
        textPushColor();
        textSetColor(0x40201008U);
        textQueueString((s16) (panelX + 0x102), textY, (&lbl_802E9908[*optionIndex])->secondChoice);
        textPopColor(1);
        textQueueString((s16) (panelX + 0x92), textY, (&lbl_802E9908[*optionIndex])->firstChoice);
        break;
    case 1:
        textPushColor();
        textSetColor(0x40201008U);
        textQueueString((s16) (panelX + 0x92), textY, (&lbl_802E9908[*optionIndex])->firstChoice);
        textPopColor(1);
        textQueueString((s16) (panelX + 0x102), textY, (&lbl_802E9908[*optionIndex])->secondChoice);
        break;
    }
    textPopColor(1);
    textSetPriority(savedTextPriority);
}

void statusMenuInitOptionSprites(SpriteLayout *layout, s32 optionIndex) {
    layout->unk0 = (f32) ((150.0f * (f32) (s8)optionIndex) + -5590.0f);
    layout->unk4 = 0.0f;
    layout->unk10 = 1.0f;
    layout->unk14 = 0.0f;
    layout->unk18 = 1.0f;
    layout->unk1C = 0.0f;
    layout->unk8 = 0;
    layout->unkC = 0;
    initAllocSpriteGroupArrays(layout, 1, 0, 1);
    *layout->unk20 = spriteImageArchiveGetImage(lbl_803470F0, 0x5C);
    layout->unk24->x = 0.0f;
    layout->unk24->y = 0.0f;
    *layout->unk2C = spriteImageArchiveGetImage(lbl_803470E8, 0xA);
    layout->unk30->x = 0.0f;
    layout->unk30->y = 0.0f;
    layout->unk44 = spriteImageArchiveGetImage(lbl_803470F0, 0x5B);
}

void statusMenuCharacterPanelTask(UnkTask *task) {
    Animation *animation;
    Widget *widget;
    CharacterPanelConfig *config;
    u8 taskState;
    u8 displayMode;

    taskState = task->unk19[0];
    widget = task->unk24;
    config = widget->unkBC;
    animation = &widget->unk8;
    switch ((s32) taskState) {
    case 0:
    case 0xFE:
        task->unk19[0] = 1U;
        /* fallthrough */
    case 0x1:
        if ((s32) lbl_803475D8 != 0) {
            task->unk19[0] = 0xFFU;
        }
        statusMenuUpdateWidgetAnimation(animation);
        menuAnimUpdateEdgePoints(animation);
        if ((s32) ((Widget *)task->unk24)->unk0 == 1) {
            fn_80296EEC(0, 3, 0);
            statusMenuDrawWidgetFrame(task->unk24);
            fn_80296EEC(1, 3, 1);
            displayMode = config->displayMode;
            switch ((s8) displayMode) {
            case 1:
                statusMenuDrawCharacterDetailPanel(task->unk24);
                return;
            case 0:
                statusMenuDrawPartyStatGridCell(task->unk24);
                return;
            case 2:
                statusMenuDrawCharacterComparisonStats(task->unk24);
                return;
            case 3:
                statusMenuDrawCharacterComparisonStats(task->unk24);
                statusMenuDrawAnimatedComparisonMarker(task->unk24);
                return;
            }
        }
        break;
    case 0x64:
        task->unk19[0] = 0xFFU;
        return;
    case 0xFF:
        widgetFreeBuffers(widget);
        task->unk18 = (u8) (task->unk18 | 0x40);
        break;
    }
}

/* NON_MATCHING: statusMenuDrawCharacterDetailPanel - Draw-call scheduling, register allocation and literal references differ. */
void statusMenuDrawCharacterDetailPanel(Widget *widget) {
    f32 savedTextPriority;
    s16 experienceLabelX;
    s16 equipmentExperienceLabelX;
    s16 panelY;
    s16 panelX;
    s32 summaryLeftX;
    s32 baseStatsTopY;
    s32 battleStatsTopY;
    s32 battleStatsBottomY;
    s32 remainingStatsTopY;
    s32 summaryBottomY;
    s32 skill2ValueX;
    s32 skill3ValueX;
    s32 skill4ValueX;
    s32 skill5ValueX;
    s32 lastBaseStatX;
    s32 experienceValueX;
    s32 battleStatsRightX;
    s32 equipmentExperienceValueX;
    s32 skill0ValueX;
    s32 skill1ValueX;
    s32 summaryTopY;
    s32 summaryRightX;
    s32 baseStatsLeftX;
    s32 battleStatsLeftX;
    s32 remainingStatsLeftX;
    s32 skill0ExperienceRemaining;
    s32 skill1ExperienceRemaining;
    s32 skill2ExperienceRemaining;
    s32 skill3ExperienceRemaining;
    s32 skill4ExperienceRemaining;
    s32 skill5ExperienceRemaining;
    const u8 *weaponName;
    const u8 *armorName;
    const u8 *accessoryName;
    u8 detailGroup;
    u8 summaryPanelIndex;
    u8 equipmentPanelIndex;
    u8 skillIndex;
    CharacterPanelConfig *config;

    config = widget->unkBC;
    if (widget->unk8.unk20 > lbl_8034B3C0) {
        widget->unk74.unk0 = (f32) (lbl_8034B3C4 + ((lbl_8034B3CC * (f32) (s8) config->panelIndex) + lbl_8034B3C8));
    } else {
        widget->unk74.unk0 = (f32) ((lbl_8034B3CC * (f32) (s8) config->panelIndex) + lbl_8034B3C8);
    }
    statusMenuRefreshCharacterPanelConfig(config, config->characterIndex, config->panelIndex, config->detailGroup, config->displayMode);
    panelX = (s16) widget->unk8.unk24;
    panelY = (s16) widget->unk8.unk28;
    savedTextPriority = textGetPriority();
    textPushColor();
    textSetColor(0xFF201008U);
    textSetPriority(lbl_8034B3D0 + (lbl_8034B3D4 + widget->unk74.unk0));
    detailGroup = config->detailGroup;
    switch ((s8) detailGroup) {
    case 0:
        summaryPanelIndex = config->panelIndex;
        switch ((s8) summaryPanelIndex) {
        case 0:
            summaryLeftX = panelX + 0x8B;
            summaryTopY = panelY + 0xA;
            statusMenuDrawSignedNumber(config->maximumHp, 0xFF201008U, 0, (f32) summaryLeftX, (f32) summaryTopY, lbl_8034B3D4 + widget->unk74.unk0);
            summaryRightX = panelX + 0x10D;
            statusMenuDrawSignedNumber(config->maximumMp, 0xFF201008U, 0, (f32) summaryRightX, (f32) summaryTopY, lbl_8034B3D4 + widget->unk74.unk0);
            summaryBottomY = panelY + 0x22;
            statusMenuDrawSignedNumber(config->unk68, 0xFF201008U, 0, (f32) summaryLeftX, (f32) summaryBottomY, lbl_8034B3D4 + widget->unk74.unk0);
            statusMenuDrawSignedNumber(config->unk6C, 0xFF201008U, 0, (f32) summaryRightX, (f32) summaryBottomY, lbl_8034B3D4 + widget->unk74.unk0);
            break;
        case 1:
            baseStatsLeftX = panelX + 0x8B;
            baseStatsTopY = panelY + 0xA;
            statusMenuDrawSignedNumber(config->baseStat0, 0xFF201008U, 0, (f32) baseStatsLeftX, (f32) baseStatsTopY, lbl_8034B3D4 + widget->unk74.unk0);
            statusMenuDrawSignedNumber(config->baseStat2, 0xFF201008U, 0, (f32) (panelX + 0x10D), (f32) baseStatsTopY, lbl_8034B3D4 + widget->unk74.unk0);
            statusMenuDrawSignedNumber(config->baseStat1, 0xFF201008U, 0, (f32) baseStatsLeftX, (f32) (panelY + 0x22), lbl_8034B3D4 + widget->unk74.unk0);
            break;
        case 2:
            lastBaseStatX = panelX + 0x8B;
            statusMenuDrawSignedNumber(config->baseStat3, 0xFF201008U, 0, (f32) lastBaseStatX, (f32) (panelY + 0xA), lbl_8034B3D4 + widget->unk74.unk0);
            statusMenuDrawSignedNumber(config->baseStat4, 0xFF201008U, 0, (f32) lastBaseStatX, (f32) (panelY + 0x22), lbl_8034B3D4 + widget->unk74.unk0);
            break;
        case 3:
            experienceLabelX = panelX + 0x1C;
            textQueueString(experienceLabelX, (s16) (panelY + 6), lbl_803467C0.experience);
            textQueueString(experienceLabelX, (s16) (panelY + 0x1E), lbl_803467C0.experienceRemaining);
            experienceValueX = panelX + 0x110;
            statusMenuDrawSignedNumber(config->experience, 0xFF201008U, 0, (f32) experienceValueX, (f32) (panelY + 0xA), lbl_8034B3D4 + widget->unk74.unk0);
            if ((s32) config->level != 0x63) {
                statusMenuDrawSignedNumber(config->experienceRemaining, 0xFF201008U, 0, (f32) experienceValueX, (f32) (panelY + 0x22), lbl_8034B3D4 + widget->unk74.unk0);
            } else {
                textQueueString((s16) (panelX + 0xBC), (s16) (panelY + 0x22), lbl_802B45CC);
            }
            break;
        }
        break;
    case 1:
        equipmentPanelIndex = config->panelIndex;
        switch ((s8) equipmentPanelIndex) {
        case 0:
            weaponName = config->weaponName;
            if (weaponName != 0) {
                textQueueString((s16) (panelX + 0x32), (s16) (panelY + 6), weaponName);
            } else {
                textQueueString((s16) (panelX + 0x32), (s16) (panelY + 6), lbl_802EBB20);
            }
            armorName = config->armorName;
            if (armorName != 0) {
                textQueueString((s16) (panelX + 0x32), (s16) (panelY + 0x1E), armorName);
            } else {
                textQueueString((s16) (panelX + 0x32), (s16) (panelY + 0x1E), lbl_802EBB20);
            }
            break;
        case 1:
            accessoryName = config->accessoryName;
            if (accessoryName != 0) {
                textQueueString((s16) (panelX + 0x32), (s16) (panelY + 6), accessoryName);
            } else {
                textQueueString((s16) (panelX + 0x32), (s16) (panelY + 6), lbl_802EBB20);
            }
            break;
        case 2:
            battleStatsLeftX = panelX + 0x8B;
            battleStatsTopY = panelY + 0xA;
            statusMenuDrawSignedNumber(config->battleStat0, 0xFF201008U, 0, (f32) battleStatsLeftX, (f32) battleStatsTopY, lbl_8034B3D4 + widget->unk74.unk0);
            battleStatsRightX = panelX + 0x10D;
            statusMenuDrawSignedNumber(config->battleStat1, 0xFF201008U, 0, (f32) battleStatsRightX, (f32) battleStatsTopY, lbl_8034B3D4 + widget->unk74.unk0);
            battleStatsBottomY = panelY + 0x22;
            statusMenuDrawSignedNumber(config->baseStat1, 0xFF201008U, 0, (f32) battleStatsLeftX, (f32) battleStatsBottomY, lbl_8034B3D4 + widget->unk74.unk0);
            statusMenuDrawSignedNumber(config->battleStat2, 0xFF201008U, 0, (f32) battleStatsRightX, (f32) battleStatsBottomY, lbl_8034B3D4 + widget->unk74.unk0);
            break;
        case 3:
            remainingStatsLeftX = panelX + 0x8B;
            remainingStatsTopY = panelY + 0xA;
            statusMenuDrawSignedNumber(config->battleStat3, 0xFF201008U, 0, (f32) remainingStatsLeftX, (f32) remainingStatsTopY, lbl_8034B3D4 + widget->unk74.unk0);
            statusMenuDrawSignedNumber(config->battleStat4, 0xFF201008U, 0, (f32) (panelX + 0x10D), (f32) remainingStatsTopY, lbl_8034B3D4 + widget->unk74.unk0);
            statusMenuDrawSignedNumber(config->baseStat4, 0xFF201008U, 0, (f32) remainingStatsLeftX, (f32) (panelY + 0x22), lbl_8034B3D4 + widget->unk74.unk0);
            break;
        case 4:
            equipmentExperienceLabelX = panelX + 0x1C;
            textQueueString(equipmentExperienceLabelX, (s16) (panelY + 6), lbl_803467C0.experience);
            textQueueString(equipmentExperienceLabelX, (s16) (panelY + 0x1E), lbl_803467C0.experienceRemaining);
            equipmentExperienceValueX = panelX + 0x110;
            statusMenuDrawSignedNumber(config->experience, 0xFF201008U, 0, (f32) equipmentExperienceValueX, (f32) (panelY + 0xA), lbl_8034B3D4 + widget->unk74.unk0);
            if ((s32) config->level != 0x63) {
                statusMenuDrawSignedNumber(config->experienceRemaining, 0xFF201008U, 0, (f32) equipmentExperienceValueX, (f32) (panelY + 0x22), lbl_8034B3D4 + widget->unk74.unk0);
            } else {
                textQueueString((s16) (panelX + 0xBC), (s16) (panelY + 0x22), lbl_802B45CC);
            }
            break;
        }
        break;
    case 2:
        skillIndex = config->panelIndex;
        switch ((s8) skillIndex) {
        case 0:
            skill0ValueX = panelX + 0x104;
            statusMenuDrawSignedNumber(config->skillLevel0, 0xFF201008U, 0, (f32) skill0ValueX, (f32) (panelY + 0xA), lbl_8034B3D4 + widget->unk74.unk0);
            skill0ExperienceRemaining = config->skillExperienceRemaining0;
            if (skill0ExperienceRemaining > 0) {
                statusMenuDrawSignedNumber(skill0ExperienceRemaining, 0xFF201008U, 0, (f32) skill0ValueX, (f32) (panelY + 0x22), lbl_8034B3D4 + widget->unk74.unk0);
            } else {
                textQueueString((s16) (panelX + 0xE0), (s16) (panelY + 0x22), lbl_8034B3D8);
            }
            break;
        case 1:
            skill1ValueX = panelX + 0x104;
            statusMenuDrawSignedNumber(config->skillLevel1, 0xFF201008U, 0, (f32) skill1ValueX, (f32) (panelY + 0xA), lbl_8034B3D4 + widget->unk74.unk0);
            skill1ExperienceRemaining = config->skillExperienceRemaining1;
            if (skill1ExperienceRemaining > 0) {
                statusMenuDrawSignedNumber(skill1ExperienceRemaining, 0xFF201008U, 0, (f32) skill1ValueX, (f32) (panelY + 0x22), lbl_8034B3D4 + widget->unk74.unk0);
            } else {
                textQueueString((s16) (panelX + 0xE0), (s16) (panelY + 0x22), lbl_8034B3D8);
            }
            break;
        case 2:
            skill2ValueX = panelX + 0x104;
            statusMenuDrawSignedNumber(config->skillLevel2, 0xFF201008U, 0, (f32) skill2ValueX, (f32) (panelY + 0xA), lbl_8034B3D4 + widget->unk74.unk0);
            skill2ExperienceRemaining = config->skillExperienceRemaining2;
            if (skill2ExperienceRemaining > 0) {
                statusMenuDrawSignedNumber(skill2ExperienceRemaining, 0xFF201008U, 0, (f32) skill2ValueX, (f32) (panelY + 0x22), lbl_8034B3D4 + widget->unk74.unk0);
            } else {
                textQueueString((s16) (panelX + 0xE0), (s16) (panelY + 0x22), lbl_8034B3D8);
            }
            break;
        case 3:
            skill3ValueX = panelX + 0x104;
            statusMenuDrawSignedNumber(config->skillLevel3, 0xFF201008U, 0, (f32) skill3ValueX, (f32) (panelY + 0xA), lbl_8034B3D4 + widget->unk74.unk0);
            skill3ExperienceRemaining = config->skillExperienceRemaining3;
            if (skill3ExperienceRemaining > 0) {
                statusMenuDrawSignedNumber(skill3ExperienceRemaining, 0xFF201008U, 0, (f32) skill3ValueX, (f32) (panelY + 0x22), lbl_8034B3D4 + widget->unk74.unk0);
            } else {
                textQueueString((s16) (panelX + 0xE0), (s16) (panelY + 0x22), lbl_8034B3D8);
            }
            break;
        case 4:
            skill4ValueX = panelX + 0x104;
            statusMenuDrawSignedNumber(config->skillLevel4, 0xFF201008U, 0, (f32) skill4ValueX, (f32) (panelY + 0xA), lbl_8034B3D4 + widget->unk74.unk0);
            skill4ExperienceRemaining = config->skillExperienceRemaining4;
            if (skill4ExperienceRemaining > 0) {
                statusMenuDrawSignedNumber(skill4ExperienceRemaining, 0xFF201008U, 0, (f32) skill4ValueX, (f32) (panelY + 0x22), lbl_8034B3D4 + widget->unk74.unk0);
            } else {
                textQueueString((s16) (panelX + 0xE0), (s16) (panelY + 0x22), lbl_8034B3D8);
            }
            break;
        case 5:
            skill5ValueX = panelX + 0x104;
            statusMenuDrawSignedNumber(config->skillLevel5, 0xFF201008U, 0, (f32) skill5ValueX, (f32) (panelY + 0xA), lbl_8034B3D4 + widget->unk74.unk0);
            skill5ExperienceRemaining = config->skillExperienceRemaining5;
            if (skill5ExperienceRemaining > 0) {
                statusMenuDrawSignedNumber(skill5ExperienceRemaining, 0xFF201008U, 0, (f32) skill5ValueX, (f32) (panelY + 0x22), lbl_8034B3D4 + widget->unk74.unk0);
            } else {
                textQueueString((s16) (panelX + 0xE0), (s16) (panelY + 0x22), lbl_8034B3D8);
            }
            break;
        }
        break;
    }
    textPopColor(1);
    textSetPriority(savedTextPriority);
}

/* NON_MATCHING: statusMenuInitCharacterDetailSprites - pass 2: instructions match except the compiler-generated conversion bias relocation; pool ownership is outside this unit. */
void statusMenuInitCharacterDetailSprites(Widget *widget, s32 detailGroup, s32 panelIndex, f32 opacity) {
    u8 characterIndex;
    CharacterPanelConfig *config;
    SpriteLayout *layout;
    Sprite *skillLabelSprite;
    Sprite *iconSprite;

    layout = &widget->unk74;
    config = widget->unkBC;
    layout->unk0 = (f32) ((lbl_8034B3CC * (f32) (s8) config->panelIndex) + lbl_8034B3C8);
    layout->unk4 = (f32) lbl_8034B3C0;
    layout->unk10 = (f32) lbl_8034B3E8;
    layout->unk14 = opacity;
    layout->unk18 = (f32) lbl_8034B3E8;
    layout->unk1C = (f32) lbl_8034B3C0;
    layout->unk8 = 0;
    layout->unkC = 0;
    switch ((s8)detailGroup) {
    case 0:
        switch ((s8)panelIndex) {
        case 0:
            initAllocSpriteGroupArrays(layout, 1, 8, 1);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F0, 0xA), 0, 0, 0);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x1B), 0x1C, 6, 2);
            spriteSetSlotInGroup(layout, 1, spriteImageArchiveGetImage(lbl_803470F4, 0x28), 0x34, 0xA, 2);
            spriteSetSlotInGroup(layout, 2, spriteImageArchiveGetImage(lbl_803470F4, 0x1C), 0xA0, 6, 2);
            spriteSetSlotInGroup(layout, 3, spriteImageArchiveGetImage(lbl_803470F4, 0x29), 0xB8, 0xA, 2);
            spriteSetSlotInGroup(layout, 4, spriteImageArchiveGetImage(lbl_803470F4, 0x19), 0x1C, 0x1E, 2);
            spriteSetSlotInGroup(layout, 5, spriteImageArchiveGetImage(lbl_803470F4, 0x26), 0x34, 0x22, 2);
            spriteSetSlotInGroup(layout, 6, spriteImageArchiveGetImage(lbl_803470F4, 0x55), 0xA0, 0x1E, 2);
            spriteSetSlotInGroup(layout, 7, spriteImageArchiveGetImage(lbl_803470F4, 4), 8, 6, 2);
            break;
        case 1:
            initAllocSpriteGroupArrays(layout, 1, 7, 1);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F0, 0xA), 0, 0, 0);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x17), 0x1C, 6, 2);
            spriteSetSlotInGroup(layout, 1, spriteImageArchiveGetImage(lbl_803470F4, 0x24), 0x34, 0xA, 2);
            spriteSetSlotInGroup(layout, 2, spriteImageArchiveGetImage(lbl_803470F4, 0x18), 0xA0, 6, 2);
            spriteSetSlotInGroup(layout, 3, spriteImageArchiveGetImage(lbl_803470F4, 0x25), 0xB8, 0xA, 2);
            spriteSetSlotInGroup(layout, 4, spriteImageArchiveGetImage(lbl_803470F4, 0x12), 0x1C, 0x1E, 2);
            spriteSetSlotInGroup(layout, 5, spriteImageArchiveGetImage(lbl_803470F4, 0x1F), 0x34, 0x22, 2);
            spriteSetSlotInGroup(layout, 6, spriteImageArchiveGetImage(lbl_803470F4, 4), 8, 6, 2);
            break;
        case 2:
            initAllocSpriteGroupArrays(layout, 1, 5, 1);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F0, 0xA), 0, 0, 0);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x1A), 0x1C, 6, 2);
            spriteSetSlotInGroup(layout, 1, spriteImageArchiveGetImage(lbl_803470F4, 0x27), 0x34, 0xA, 2);
            spriteSetSlotInGroup(layout, 2, spriteImageArchiveGetImage(lbl_803470F4, 0x16), 0x1C, 0x1E, 2);
            spriteSetSlotInGroup(layout, 3, spriteImageArchiveGetImage(lbl_803470F4, 0x23), 0x34, 0x22, 2);
            spriteSetSlotInGroup(layout, 4, spriteImageArchiveGetImage(lbl_803470F4, 4), 8, 6, 2);
            break;
        case 3:
            initAllocSpriteGroupArrays(layout, 1, 1, 1);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F0, 0xA), 0, 0, 0);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x36), 0xC, 0x1F, 2);
            break;
        }
        break;
    case 1:
        switch ((s8)panelIndex) {
        case 0:
            initAllocSpriteGroupArrays(layout, 3, 1, 1);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F0, 0xA), 0, 0, 0);
            characterIndex = config->characterIndex;
            switch ((s8) characterIndex) {
            case 0:
                iconSprite = spriteImageArchiveGetImage(lbl_803470F0, 0x2B);
                break;
            case 1:
                iconSprite = spriteImageArchiveGetImage(lbl_803470F0, 0x2C);
                break;
            case 2:
                iconSprite = spriteImageArchiveGetImage(lbl_803470F0, 0x2D);
                break;
            case 3:
                iconSprite = spriteImageArchiveGetImage(lbl_803470F0, 0x2E);
                break;
            case 4:
                iconSprite = spriteImageArchiveGetImage(lbl_803470F0, 0x2F);
                break;
            case 5:
                iconSprite = spriteImageArchiveGetImage(lbl_803470F0, 0x30);
                break;
            }
            personTintSprite((s32) config->characterIndex, iconSprite);
            spriteSetSlotInGroup(layout, 1, iconSprite, 0x1C, 6, 0);
            spriteSetSlotInGroup(layout, 2, spriteImageArchiveGetImage(lbl_803470F0, 0x31), 0x1C, 0x1E, 0);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x38), 0x12, 6, 2);
            break;
        case 1:
            initAllocSpriteGroupArrays(layout, 2, 1, 1);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F0, 0xA), 0, 0, 0);
            spriteSetSlotInGroup(layout, 1, spriteImageArchiveGetImage(lbl_803470F0, 0x33), 0x1C, 6, 0);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x38), 0x12, 6, 2);
            break;
        case 2:
            initAllocSpriteGroupArrays(layout, 1, 9, 1);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F0, 0xA), 0, 0, 0);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x10), 0x1C, 6, 2);
            spriteSetSlotInGroup(layout, 1, spriteImageArchiveGetImage(lbl_803470F4, 0x1D), 0x34, 0xA, 2);
            spriteSetSlotInGroup(layout, 2, spriteImageArchiveGetImage(lbl_803470F4, 0x11), 0xA0, 6, 2);
            spriteSetSlotInGroup(layout, 3, spriteImageArchiveGetImage(lbl_803470F4, 0x1E), 0xB8, 0xA, 2);
            spriteSetSlotInGroup(layout, 4, spriteImageArchiveGetImage(lbl_803470F4, 0x12), 0x1C, 0x1E, 2);
            spriteSetSlotInGroup(layout, 5, spriteImageArchiveGetImage(lbl_803470F4, 0x1F), 0x34, 0x22, 2);
            spriteSetSlotInGroup(layout, 6, spriteImageArchiveGetImage(lbl_803470F4, 0x13), 0xA0, 0x1E, 2);
            spriteSetSlotInGroup(layout, 7, spriteImageArchiveGetImage(lbl_803470F4, 0x20), 0xB8, 0x22, 2);
            spriteSetSlotInGroup(layout, 8, spriteImageArchiveGetImage(lbl_803470F4, 4), 8, 6, 2);
            break;
        case 3:
            initAllocSpriteGroupArrays(layout, 1, 7, 1);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F0, 0xA), 0, 0, 0);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x14), 0x1C, 6, 2);
            spriteSetSlotInGroup(layout, 1, spriteImageArchiveGetImage(lbl_803470F4, 0x21), 0x34, 0xA, 2);
            spriteSetSlotInGroup(layout, 2, spriteImageArchiveGetImage(lbl_803470F4, 0x15), 0xA0, 6, 2);
            spriteSetSlotInGroup(layout, 3, spriteImageArchiveGetImage(lbl_803470F4, 0x22), 0xB8, 0xA, 2);
            spriteSetSlotInGroup(layout, 4, spriteImageArchiveGetImage(lbl_803470F4, 0x16), 0x1C, 0x1E, 2);
            spriteSetSlotInGroup(layout, 5, spriteImageArchiveGetImage(lbl_803470F4, 0x23), 0x34, 0x22, 2);
            spriteSetSlotInGroup(layout, 6, spriteImageArchiveGetImage(lbl_803470F4, 4), 8, 6, 2);
            break;
        case 4:
            initAllocSpriteGroupArrays(layout, 1, 1, 1);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F0, 0xA), 0, 0, 0);
            spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x36), 0xC, 0x1F, 2);
            break;
        }
        break;
    case 2:
        switch ((s8)panelIndex) {
        case 0:
            iconSprite = spriteImageArchiveGetImage(lbl_803470F0, 0x34);
            skillLabelSprite = spriteImageArchiveGetImage(lbl_803470F4, 0x2B);
            break;
        case 1:
            iconSprite = spriteImageArchiveGetImage(lbl_803470F0, 0x35);
            skillLabelSprite = spriteImageArchiveGetImage(lbl_803470F4, 0x2C);
            break;
        case 2:
            iconSprite = spriteImageArchiveGetImage(lbl_803470F0, 0x37);
            skillLabelSprite = spriteImageArchiveGetImage(lbl_803470F4, 0x2E);
            break;
        case 3:
            iconSprite = spriteImageArchiveGetImage(lbl_803470F0, 0x36);
            skillLabelSprite = spriteImageArchiveGetImage(lbl_803470F4, 0x2D);
            break;
        case 4:
            iconSprite = spriteImageArchiveGetImage(lbl_803470F0, 0x38);
            skillLabelSprite = spriteImageArchiveGetImage(lbl_803470F4, 0x2F);
            break;
        case 5:
            iconSprite = spriteImageArchiveGetImage(lbl_803470F0, 0x39);
            skillLabelSprite = spriteImageArchiveGetImage(lbl_803470F4, 0x30);
            break;
        }
        initAllocSpriteGroupArrays(layout, 2, 5, 1);
        spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F0, 0xA), 0, 0, 0);
        spriteSetSlotInGroup(layout, 1, iconSprite, 0xC, 6, 0);
        spriteSetSlotInGroup(layout, 0, skillLabelSprite, 0x24, 0xA, 2);
        spriteSetSlotInGroup(layout, 1, spriteImageArchiveGetImage(lbl_803470F4, 0x31), 0x38, 0xA, 2);
        spriteSetSlotInGroup(layout, 2, spriteImageArchiveGetImage(lbl_803470F4, 0x32), 0x71, 0xA, 2);
        spriteSetSlotInGroup(layout, 3, spriteImageArchiveGetImage(lbl_803470F4, 0x33), 0x71, 0x22, 2);
        spriteSetSlotInGroup(layout, 4, spriteImageArchiveGetImage(lbl_803470F4, 0x2A), 7, 6, 2);
        break;
    default:
        initAllocSpriteGroupArrays(layout, 1, 1, 1);
        spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F0, 0xA), 0, 0, 0);
        spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x10), 0x1C, 6, 2);
        break;
    }
    *layout->unk2C = spriteImageArchiveGetImage(lbl_803470E8, 2);
    layout->unk30->x = (f32) lbl_8034B3C0;
    layout->unk30->y = (f32) lbl_8034B3C0;
    config->detailGroup = detailGroup;
    layout->unk44 = spriteImageArchiveGetImage(lbl_803470F0, 4);
}

/* [V] Sole caller 80199024 passes row in r4. For every call, row is 0..126
 * and its original conversion scratch r29 is (row * 64) ^ 0x80000000.
 * All intervening callees preserve that word. The actor default below
 * reconstructs those exact address bits from the existing row argument;
 * it does not select a replacement sprite or require a new ABI argument.
 * See ignored build/w103-c00c-retry/proof.md for the whole-caller proof. */
/* NON_MATCHING: statusMenuInitPartyStatGridSprites - pass 2: caller-r29 fallback preservation adds a save; conversion-pool relocation also differs. */
void statusMenuInitPartyStatGridSprites(Widget *widget,s32 row,s32 column,f32 opacity)
{
    SpriteLayout *layout=&widget->unk74;
    CharacterPanelConfig *config=widget->unkBC;
    register Sprite *sprite;

    /* Replace the row-based reconstruction described above with the original
     * incoming r29. Its checked save slot is 0x14 in the 0x20-byte frame.
     * Other compilers have no r29: they take that reconstruction itself. */
#ifdef __MWERKS__
    asm {
        stw r29, 0x14(r1)
        mr sprite, r29
    }
#else
    sprite=(Sprite *)(((u32)row*64U)^0x80000000U);
#endif
    layout->unk0=lbl_8034B3CC*(f32)(s8)config->panelIndex+lbl_8034B3C8;
    layout->unk4=lbl_8034B3C0;
    layout->unk10=lbl_8034B3E8;
    layout->unk14=opacity;
    layout->unk18=lbl_8034B3E8;
    layout->unk1C=lbl_8034B3C0;
    layout->unk8=0;
    layout->unkC=0;
    switch((s8)column) {
    case 0:
        initAllocSpriteGroupArrays(layout,1,9,1);
        spriteSetSlotInGroup(layout,0,spriteImageArchiveGetImage(lbl_803470F0,0xA),0,0,0);
        spriteSetSlotInGroup(layout,0,spriteImageArchiveGetImage(lbl_803470F4,0x10),0x1C,6,2);
        spriteSetSlotInGroup(layout,1,spriteImageArchiveGetImage(lbl_803470F4,0x1D),0x34,0xA,2);
        spriteSetSlotInGroup(layout,2,spriteImageArchiveGetImage(lbl_803470F4,0x11),0xA0,6,2);
        spriteSetSlotInGroup(layout,3,spriteImageArchiveGetImage(lbl_803470F4,0x1E),0xB8,0xA,2);
        spriteSetSlotInGroup(layout,4,spriteImageArchiveGetImage(lbl_803470F4,0x12),0x1C,0x1E,2);
        spriteSetSlotInGroup(layout,5,spriteImageArchiveGetImage(lbl_803470F4,0x1F),0x34,0x22,2);
        spriteSetSlotInGroup(layout,6,spriteImageArchiveGetImage(lbl_803470F4,0x13),0xA0,0x1E,2);
        spriteSetSlotInGroup(layout,7,spriteImageArchiveGetImage(lbl_803470F4,0x20),0xB8,0x22,2);
        spriteSetSlotInGroup(layout,8,spriteImageArchiveGetImage(lbl_803470F4,4),8,6,2);
        break;
    case 1:
        initAllocSpriteGroupArrays(layout,1,7,1);
        spriteSetSlotInGroup(layout,0,spriteImageArchiveGetImage(lbl_803470F0,0xA),0,0,0);
        spriteSetSlotInGroup(layout,0,spriteImageArchiveGetImage(lbl_803470F4,0x14),0x1C,6,2);
        spriteSetSlotInGroup(layout,1,spriteImageArchiveGetImage(lbl_803470F4,0x21),0x34,0xA,2);
        spriteSetSlotInGroup(layout,2,spriteImageArchiveGetImage(lbl_803470F4,0x15),0xA0,6,2);
        spriteSetSlotInGroup(layout,3,spriteImageArchiveGetImage(lbl_803470F4,0x22),0xB8,0xA,2);
        spriteSetSlotInGroup(layout,4,spriteImageArchiveGetImage(lbl_803470F4,0x16),0x1C,0x1E,2);
        spriteSetSlotInGroup(layout,5,spriteImageArchiveGetImage(lbl_803470F4,0x23),0x34,0x22,2);
        spriteSetSlotInGroup(layout,6,spriteImageArchiveGetImage(lbl_803470F4,4),8,6,2);
        break;
    case 2:
        initAllocSpriteGroupArrays(layout,3,1,1);
        spriteSetSlotInGroup(layout,0,spriteImageArchiveGetImage(lbl_803470F0,0xA),0,0,0);
        switch((s8)config->characterIndex) {
        case 0: sprite=spriteImageArchiveGetImage(lbl_803470F0,0x2B); break;
        case 1: sprite=spriteImageArchiveGetImage(lbl_803470F0,0x2C); break;
        case 2: sprite=spriteImageArchiveGetImage(lbl_803470F0,0x2D); break;
        case 3: sprite=spriteImageArchiveGetImage(lbl_803470F0,0x2E); break;
        case 4: sprite=spriteImageArchiveGetImage(lbl_803470F0,0x2F); break;
        case 5: sprite=spriteImageArchiveGetImage(lbl_803470F0,0x30); break;
        default: break;
        }
        personTintSprite(config->characterIndex,sprite);
        spriteSetSlotInGroup(layout,1,sprite,0x1C,6,0);
        spriteSetSlotInGroup(layout,2,spriteImageArchiveGetImage(lbl_803470F0,0x31),0x1C,0x1E,0);
        spriteSetSlotInGroup(layout,0,spriteImageArchiveGetImage(lbl_803470F4,0x38),0x12,6,2);
        break;
    case 3:
        initAllocSpriteGroupArrays(layout,2,1,1);
        spriteSetSlotInGroup(layout,0,spriteImageArchiveGetImage(lbl_803470F0,0xA),0,0,0);
        spriteSetSlotInGroup(layout,1,spriteImageArchiveGetImage(lbl_803470F0,0x33),0x1C,6,0);
        spriteSetSlotInGroup(layout,0,spriteImageArchiveGetImage(lbl_803470F4,0x38),0x12,6,2);
        break;
    case 4:
        initAllocSpriteGroupArrays(layout,1,1,1);
        spriteSetSlotInGroup(layout,0,spriteImageArchiveGetImage(lbl_803470F0,0xA),0,0,0);
        spriteSetSlotInGroup(layout,0,spriteImageArchiveGetImage(lbl_803470F4,0x36),0xC,0x1F,2);
        break;
    default:
        initAllocSpriteGroupArrays(layout,1,0,1);
        spriteSetSlotInGroup(layout,0,spriteImageArchiveGetImage(lbl_803470F0,0xA),0,0,0);
        break;
    }
    *layout->unk2C=spriteImageArchiveGetImage(lbl_803470E8,2);
    layout->unk30->x=lbl_8034B3C0;
    layout->unk30->y=lbl_8034B3C0;
    layout->unk44=spriteImageArchiveGetImage(lbl_803470F0,4);
#ifdef __MWERKS__
    asm { lwz r29, 0x14(r1) }
#endif
}

void statusMenuInitCharacterComparisonSprites(Widget *widget, f32 opacity) {
    SpriteLayout *layout;

    layout = &widget->unk74;
    widget->unk74.unk0 = (f32) lbl_8034B3EC;
    layout->unk4 = (f32) lbl_8034B3C0;
    layout->unk10 = (f32) lbl_8034B3E8;
    layout->unk14 = opacity;
    layout->unk18 = (f32) lbl_8034B3E8;
    layout->unk1C = (f32) lbl_8034B3C0;
    layout->unk8 = 0;
    layout->unkC = 0;
    initAllocSpriteGroupArrays(layout, 1, 8, 1);
    spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F0, 0xA), 0, 0, 0);
    spriteSetSlotInGroup(layout, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x10), 0x10, 6, 2);
    spriteSetSlotInGroup(layout, 1, spriteImageArchiveGetImage(lbl_803470F4, 0x11), 0x58, 6, 2);
    spriteSetSlotInGroup(layout, 2, spriteImageArchiveGetImage(lbl_803470F4, 0x12), 0xA0, 6, 2);
    spriteSetSlotInGroup(layout, 3, spriteImageArchiveGetImage(lbl_803470F4, 0x13), 0xE8, 6, 2);
    spriteSetSlotInGroup(layout, 4, spriteImageArchiveGetImage(lbl_803470F4, 0x14), 0x10, 0x1E, 2);
    spriteSetSlotInGroup(layout, 5, spriteImageArchiveGetImage(lbl_803470F4, 0x15), 0x58, 0x1E, 2);
    spriteSetSlotInGroup(layout, 6, spriteImageArchiveGetImage(lbl_803470F4, 0x16), 0xA0, 0x1E, 2);
    spriteSetSlotInGroup(layout, 7, spriteImageArchiveGetImage(lbl_803470F4, 0x35), 6, 6, 2);
    *layout->unk2C = spriteImageArchiveGetImage(lbl_803470E8, 2);
    layout->unk30->x = (f32) lbl_8034B3C0;
    layout->unk30->y = (f32) lbl_8034B3C0;
    layout->unk44 = spriteImageArchiveGetImage(lbl_803470F0, 1);
}

/* NON_MATCHING: statusMenuDrawCharacterComparisonStats - Draw-call scheduling, register allocation and literal references differ. */
void statusMenuDrawCharacterComparisonStats(Widget *widget) {
    f32 savedTextPriority;
    s16 panelX;
    s16 panelY;
    s32 battleStat0Comparison;
    s32 battleStat1Comparison;
    s32 baseStat1Comparison;
    s32 battleStat2Comparison;
    s32 battleStat3Comparison;
    s32 battleStat4Comparison;
    s32 baseStat4Comparison;
    s32 thirdColumnX;
    s32 secondColumnX;
    s32 firstColumnX;
    s32 bottomLabelY;
    s32 topLabelY;
    u32 statColor;
    u8 displayMode;
    CharacterPanelConfig *config;
    Sprite *battleStat0LabelSprite;
    Sprite *battleStat1LabelSprite;
    Sprite *baseStat1LabelSprite;
    Sprite *battleStat2LabelSprite;
    Sprite *battleStat3LabelSprite;
    Sprite *battleStat4LabelSprite;
    Sprite *baseStat4LabelSprite;

    config = widget->unkBC;
    statusMenuRefreshCharacterPanelConfig(config, config->characterIndex, 0U, 0U, config->displayMode);
    displayMode = config->displayMode;
    switch ((s8) displayMode) {
    case 2:
        if ((s32) lbl_80347128 == 1) {
            equipPreviewStatChanges(config);
            if ((s32) config->battleStat0Comparison == 1) {
                config->battleStat0Comparison = 0;
            }
            if ((s32) config->battleStat1Comparison == 1) {
                config->battleStat1Comparison = 0;
            }
            if ((s32) config->baseStat1Comparison == 1) {
                config->baseStat1Comparison = 0;
            }
            if ((s32) config->battleStat2Comparison == 1) {
                config->battleStat2Comparison = 0;
            }
            if ((s32) config->battleStat3Comparison == 1) {
                config->battleStat3Comparison = 0;
            }
            if ((s32) config->battleStat4Comparison == 1) {
                config->battleStat4Comparison = 0;
            }
            if ((s32) config->baseStat4Comparison == 1) {
                config->baseStat4Comparison = 0;
            }
        }
        break;
    case 3:
        equipPreviewStatChanges(config);
        break;
    }
    panelX = (s16) widget->unk8.unk24;
    panelY = (s16) widget->unk8.unk28;
    savedTextPriority = textGetPriority();
    textSetPriority(lbl_8034B3F0 + widget->unk74.unk0);
    textPushColor();
    textSetColor(0xFF201008U);
    statColor = 0xFF201008;
    battleStat0LabelSprite = spriteImageArchiveGetImage(lbl_803470F4, 0x10);
    firstColumnX = panelX + 0x10;
    topLabelY = panelY + 6;
    battleStat0LabelSprite->unk14 = (f32) firstColumnX;
    battleStat0LabelSprite->unk18 = (f32) topLabelY;
    spriteDrawFieldImageTilesWithState(battleStat0LabelSprite, widget->unk74.unkC, widget->unk74.unk8, lbl_8034B3F0 + widget->unk74.unk0, widget->unk74.unk4, lbl_8034B3E8, lbl_8034B3E8);
    battleStat0Comparison = config->battleStat0Comparison;
    if (battleStat0Comparison == 1) {
        textQueueString((s16) (panelX + 0x3F), (s16) (panelY + 0xA), lbl_8034B3F4);
    } else {
        switch (battleStat0Comparison) {
        case 2:
            statColor = 0xFF2B5000;
            break;
        case 3:
            statColor = 0xFF800000;
            break;
        case 0:
            statColor = 0xFF201008;
            break;
        }
        statusMenuDrawSignedNumber(config->battleStat0, statColor, 0, (f32) (panelX + 0x3F), (f32) (panelY + 0xA), lbl_8034B3F0 + widget->unk74.unk0);
    }
    battleStat1LabelSprite = spriteImageArchiveGetImage(lbl_803470F4, 0x11);
    secondColumnX = panelX + 0x58;
    battleStat1LabelSprite->unk14 = (f32) secondColumnX;
    battleStat1LabelSprite->unk18 = (f32) topLabelY;
    spriteDrawFieldImageTilesWithState(battleStat1LabelSprite, widget->unk74.unkC, widget->unk74.unk8, lbl_8034B3F0 + widget->unk74.unk0, widget->unk74.unk4, lbl_8034B3E8, lbl_8034B3E8);
    battleStat1Comparison = config->battleStat1Comparison;
    if (battleStat1Comparison == 1) {
        textQueueString((s16) (panelX + 0x87), (s16) (panelY + 0xA), lbl_8034B3F4);
    } else {
        switch (battleStat1Comparison) {
        case 2:
            statColor = 0xFF2B5000;
            break;
        case 3:
            statColor = 0xFF800000;
            break;
        case 0:
            statColor = 0xFF201008;
            break;
        }
        statusMenuDrawSignedNumber(config->battleStat1, statColor, 0, (f32) (panelX + 0x87), (f32) (panelY + 0xA), lbl_8034B3F0 + widget->unk74.unk0);
    }
    baseStat1LabelSprite = spriteImageArchiveGetImage(lbl_803470F4, 0x12);
    thirdColumnX = panelX + 0xA0;
    baseStat1LabelSprite->unk14 = (f32) thirdColumnX;
    baseStat1LabelSprite->unk18 = (f32) topLabelY;
    spriteDrawFieldImageTilesWithState(baseStat1LabelSprite, widget->unk74.unkC, widget->unk74.unk8, lbl_8034B3F0 + widget->unk74.unk0, widget->unk74.unk4, lbl_8034B3E8, lbl_8034B3E8);
    baseStat1Comparison = config->baseStat1Comparison;
    if (baseStat1Comparison == 1) {
        textQueueString((s16) (panelX + 0xCF), (s16) (panelY + 0xA), lbl_8034B3F4);
    } else {
        switch (baseStat1Comparison) {
        case 2:
            statColor = 0xFF2B5000;
            break;
        case 3:
            statColor = 0xFF800000;
            break;
        case 0:
            statColor = 0xFF201008;
            break;
        }
        statusMenuDrawSignedNumber(config->baseStat1, statColor, 0, (f32) (panelX + 0xCF), (f32) (panelY + 0xA), lbl_8034B3F0 + widget->unk74.unk0);
    }
    battleStat2LabelSprite = spriteImageArchiveGetImage(lbl_803470F4, 0x13);
    battleStat2LabelSprite->unk14 = (f32) (panelX + 0xE8);
    battleStat2LabelSprite->unk18 = (f32) topLabelY;
    spriteDrawFieldImageTilesWithState(battleStat2LabelSprite, widget->unk74.unkC, widget->unk74.unk8, lbl_8034B3F0 + widget->unk74.unk0, widget->unk74.unk4, lbl_8034B3E8, lbl_8034B3E8);
    battleStat2Comparison = config->battleStat2Comparison;
    if (battleStat2Comparison == 1) {
        textQueueString((s16) (panelX + 0x117), (s16) (panelY + 0xA), lbl_8034B3F4);
    } else {
        switch (battleStat2Comparison) {
        case 2:
            statColor = 0xFF2B5000;
            break;
        case 3:
            statColor = 0xFF800000;
            break;
        case 0:
            statColor = 0xFF201008;
            break;
        }
        statusMenuDrawSignedNumber(config->battleStat2, statColor, 0, (f32) (panelX + 0x117), (f32) (panelY + 0xA), lbl_8034B3F0 + widget->unk74.unk0);
    }
    battleStat3LabelSprite = spriteImageArchiveGetImage(lbl_803470F4, 0x14);
    bottomLabelY = panelY + 0x1E;
    battleStat3LabelSprite->unk14 = (f32) firstColumnX;
    battleStat3LabelSprite->unk18 = (f32) bottomLabelY;
    spriteDrawFieldImageTilesWithState(battleStat3LabelSprite, widget->unk74.unkC, widget->unk74.unk8, lbl_8034B3F0 + widget->unk74.unk0, widget->unk74.unk4, lbl_8034B3E8, lbl_8034B3E8);
    battleStat3Comparison = config->battleStat3Comparison;
    if (battleStat3Comparison == 1) {
        textQueueString((s16) (panelX + 0x3F), (s16) (panelY + 0x22), lbl_8034B3F4);
    } else {
        switch (battleStat3Comparison) {
        case 2:
            statColor = 0xFF2B5000;
            break;
        case 3:
            statColor = 0xFF800000;
            break;
        case 0:
            statColor = 0xFF201008;
            break;
        }
        statusMenuDrawSignedNumber(config->battleStat3, statColor, 0, (f32) (panelX + 0x3F), (f32) (panelY + 0x22), lbl_8034B3F0 + widget->unk74.unk0);
    }
    battleStat4LabelSprite = spriteImageArchiveGetImage(lbl_803470F4, 0x15);
    battleStat4LabelSprite->unk14 = (f32) secondColumnX;
    battleStat4LabelSprite->unk18 = (f32) bottomLabelY;
    spriteDrawFieldImageTilesWithState(battleStat4LabelSprite, widget->unk74.unkC, widget->unk74.unk8, lbl_8034B3F0 + widget->unk74.unk0, widget->unk74.unk4, lbl_8034B3E8, lbl_8034B3E8);
    battleStat4Comparison = config->battleStat4Comparison;
    if (battleStat4Comparison == 1) {
        textQueueString((s16) (panelX + 0x87), (s16) (panelY + 0x22), lbl_8034B3F4);
    } else {
        switch (battleStat4Comparison) {
        case 2:
            statColor = 0xFF2B5000;
            break;
        case 3:
            statColor = 0xFF800000;
            break;
        case 0:
            statColor = 0xFF201008;
            break;
        }
        statusMenuDrawSignedNumber(config->battleStat4, statColor, 0, (f32) (panelX + 0x87), (f32) (panelY + 0x22), lbl_8034B3F0 + widget->unk74.unk0);
    }
    baseStat4LabelSprite = spriteImageArchiveGetImage(lbl_803470F4, 0x16);
    baseStat4LabelSprite->unk14 = (f32) thirdColumnX;
    baseStat4LabelSprite->unk18 = (f32) bottomLabelY;
    spriteDrawFieldImageTilesWithState(baseStat4LabelSprite, widget->unk74.unkC, widget->unk74.unk8, lbl_8034B3F0 + widget->unk74.unk0, widget->unk74.unk4, lbl_8034B3E8, lbl_8034B3E8);
    baseStat4Comparison = config->baseStat4Comparison;
    if (baseStat4Comparison == 1) {
        textQueueString((s16) (panelX + 0xCF), (s16) (panelY + 0x22), lbl_8034B3F4);
    } else {
        switch (baseStat4Comparison) {
        case 2:
            statColor = 0xFF2B5000;
            break;
        case 3:
            statColor = 0xFF800000;
            break;
        case 0:
            statColor = 0xFF201008;
            break;
        }
        statusMenuDrawSignedNumber(config->baseStat4, statColor, 0, (f32) (panelX + 0xCF), (f32) (panelY + 0x22), lbl_8034B3F0 + widget->unk74.unk0);
    }
    textPopColor(1);
    textSetPriority(savedTextPriority);
}

/* NON_MATCHING: statusMenuDrawPartyStatGridCell - pass 2: register allocation and implicit double-conversion literal relocation differ after bounded permuter and three manual attempts. */
void statusMenuDrawPartyStatGridCell(Widget *widget) {
    f32 savedTextPriority;
    s16 panelX;
    s16 panelY;
    s32 battleStatsLeftX;
    s32 remainingStatsTopY;
    s32 detailCoordinate;
    s32 battleStatsTopY;
    s32 battleStatsRightX;
    s32 remainingStatsLeftX;
    const u8 *weaponName;
    const u8 *armorName;
    const u8 *accessoryName;
    u8 column;
    CharacterPanelConfig *config;

    config = widget->unkBC;
    statusMenuRefreshCharacterPanelConfig(config, config->characterIndex, config->panelIndex, config->detailGroup, config->displayMode);
    if (widget->unk8.unk20 > lbl_8034B3C0) {
        widget->unk74.unk0 = (f32) (lbl_8034B3CC + ((lbl_8034B3CC * (f32) (s8) config->panelIndex) + lbl_8034B3C8));
    } else {
        widget->unk74.unk0 = (f32) ((lbl_8034B3CC * (f32) (s8) config->panelIndex) + lbl_8034B3C8);
    }
    panelX = (s16) widget->unk8.unk24;
    panelY = (s16) widget->unk8.unk28;
    savedTextPriority = textGetPriority();
    textPushColor();
    textSetColor(0xFF201008U);
    textSetPriority(lbl_8034B3D4 + widget->unk74.unk0);
    column = config->detailGroup;
    switch ((s8) column) {
    case 0:
        battleStatsLeftX = panelX + 0x8B;
        battleStatsTopY = panelY + 0xA;
        statusMenuDrawSignedNumber(config->battleStat0, 0xFF201008U, 0, (f32) battleStatsLeftX, (f32) battleStatsTopY, lbl_8034B3F0 + widget->unk74.unk0);
        battleStatsRightX = panelX + 0x10D;
        statusMenuDrawSignedNumber(config->battleStat1, 0xFF201008U, 0, (f32) battleStatsRightX, (f32) battleStatsTopY, lbl_8034B3F0 + widget->unk74.unk0);
        detailCoordinate = panelY + 0x22;
        statusMenuDrawSignedNumber(config->baseStat1, 0xFF201008U, 0, (f32) battleStatsLeftX, (f32) detailCoordinate, lbl_8034B3F0 + widget->unk74.unk0);
        statusMenuDrawSignedNumber(config->battleStat2, 0xFF201008U, 0, (f32) battleStatsRightX, (f32) detailCoordinate, lbl_8034B3F0 + widget->unk74.unk0);
        break;
    case 1:
        remainingStatsLeftX = panelX + 0x8B;
        remainingStatsTopY = panelY + 0xA;
        statusMenuDrawSignedNumber(config->battleStat3, 0xFF201008U, 0, (f32) remainingStatsLeftX, (f32) remainingStatsTopY, lbl_8034B3F0 + widget->unk74.unk0);
        statusMenuDrawSignedNumber(config->battleStat4, 0xFF201008U, 0, (f32) (panelX + 0x10D), (f32) remainingStatsTopY, lbl_8034B3F0 + widget->unk74.unk0);
        statusMenuDrawSignedNumber(config->baseStat4, 0xFF201008U, 0, (f32) remainingStatsLeftX, (f32) (panelY + 0x22), lbl_8034B3F0 + widget->unk74.unk0);
        break;
    case 2:
        weaponName = config->weaponName;
        if (weaponName != 0) {
            textQueueString((s16) (panelX + 0x32), (s16) (panelY + 6), weaponName);
        } else {
            textQueueString((s16) (panelX + 0x32), (s16) (panelY + 6), lbl_802EBB20);
        }
        armorName = config->armorName;
        if (armorName != 0) {
            textQueueString((s16) (panelX + 0x32), (s16) (panelY + 0x1E), armorName);
        } else {
            textQueueString((s16) (panelX + 0x32), (s16) (panelY + 0x1E), lbl_802EBB20);
        }
        break;
    case 3:
        accessoryName = config->accessoryName;
        if (accessoryName != 0) {
            textQueueString((s16) (panelX + 0x32), (s16) (panelY + 6), accessoryName);
        } else {
            textQueueString((s16) (panelX + 0x32), (s16) (panelY + 6), lbl_802EBB20);
        }
        break;
    case 4:
        detailCoordinate = panelX + 0x1C;
        textQueueString((s16) detailCoordinate, (s16) (panelY + 6), lbl_803467C0.experience);
        textQueueString((s16) detailCoordinate, (s16) (panelY + 0x1E), lbl_803467C0.experienceRemaining);
        detailCoordinate = panelX + 0x110;
        statusMenuDrawSignedNumber(config->experience, 0xFF201008U, 0, (f32) detailCoordinate, (f32) (panelY + 0xA), lbl_8034B3F0 + widget->unk74.unk0);
        if ((s32) config->level != 0x63) {
            statusMenuDrawSignedNumber(config->experienceRemaining, 0xFF201008U, 0, (f32) detailCoordinate, (f32) (panelY + 0x22), lbl_8034B3F0 + widget->unk74.unk0);
        } else {
            textQueueString((s16) (panelX + 0xBC), (s16) (panelY + 0x22), lbl_802B45CC);
        }
        break;
    }
    textPopColor(1);
    textSetPriority(savedTextPriority);
}

/* NON_MATCHING: equipPreviewStatChanges - pass 1: conditional equipment save/restore and seven comparison registers differ. */
void equipPreviewStatChanges(CharacterPanelConfig *config) {
    s16 previousArmorId;
    s16 previousAccessoryId;
    s16 previewBattleStat4;
    s16 equipmentCategory;
    s16 previewBaseStat4;
    s16 previewBattleStat0;
    s16 previewBattleStat1;
    s16 previewBaseStat1;
    s16 previewBattleStat2;
    s16 previewBattleStat3;
    s16 savedEquipmentId;
    s32 previousBattleStat0;
    s32 previousBaseStat4;
    s32 candidateItemId;
    s32 previousBattleStat1;
    s32 previousBaseStat1;
    s32 previousBattleStat2;
    s32 previousBattleStat3;
    s32 previousBattleStat4;
    u8 characterIndex;
    CharacterStats *stats;
    Character *character;

    characterIndex = config->characterIndex;
    character = (Character *)&gameState.characters[(s8)characterIndex];
    config->weaponId = (s32) character->weaponId;
    stats = &lbl_8030B4D4[(s8)characterIndex];
    config->armorId = (s32) character->armorId;
    config->accessoryId = (s32) character->accessoryId;
    candidateItemId = lbl_803072E8[4].itemId;
    equipmentCategory = itemGetCategory((s16) candidateItemId);
    switch (equipmentCategory) {
    case 0:
        savedEquipmentId = character->weaponId;
        character->weaponId = (s16) candidateItemId;
        break;
    case 1:
        previousArmorId = character->armorId;
        savedEquipmentId = previousArmorId;
        if (candidateItemId == previousArmorId) {
            character->armorId = -1;
        } else {
            character->armorId = (s16) candidateItemId;
        }
        break;
    case 2:
        previousAccessoryId = character->accessoryId;
        savedEquipmentId = previousAccessoryId;
        if (candidateItemId == previousAccessoryId) {
            character->accessoryId = -1;
        } else {
            character->accessoryId = (s16) candidateItemId;
        }
        break;
    }
    charRecalcDerivedStats((s8) config->characterIndex);
    previewBattleStat0 = stats->battleStat0;
    previousBattleStat0 = config->battleStat0;
    previewBattleStat1 = stats->battleStat1;
    previewBaseStat1 = stats->baseStat1;
    previewBattleStat2 = stats->battleStat2;
    previewBattleStat3 = stats->battleStat3;
    previewBattleStat4 = stats->battleStat4;
    previewBaseStat4 = stats->baseStat4;
    if (previewBattleStat0 == previousBattleStat0) {
        config->battleStat0Comparison = 1;
    } else if (previewBattleStat0 < previousBattleStat0) {
        config->battleStat0Comparison = 3;
    } else {
        config->battleStat0Comparison = 2;
    }
    config->battleStat0 = (s32) previewBattleStat0;
    previousBattleStat1 = config->battleStat1;
    if (previewBattleStat1 == previousBattleStat1) {
        config->battleStat1Comparison = 1;
    } else if (previewBattleStat1 < previousBattleStat1) {
        config->battleStat1Comparison = 3;
    } else {
        config->battleStat1Comparison = 2;
    }
    config->battleStat1 = (s32) previewBattleStat1;
    previousBaseStat1 = config->baseStat1;
    if (previewBaseStat1 == previousBaseStat1) {
        config->baseStat1Comparison = 1;
    } else if (previewBaseStat1 < previousBaseStat1) {
        config->baseStat1Comparison = 3;
    } else {
        config->baseStat1Comparison = 2;
    }
    config->baseStat1 = (s32) previewBaseStat1;
    previousBattleStat2 = config->battleStat2;
    if (previewBattleStat2 == previousBattleStat2) {
        config->battleStat2Comparison = 1;
    } else if (previewBattleStat2 < previousBattleStat2) {
        config->battleStat2Comparison = 3;
    } else {
        config->battleStat2Comparison = 2;
    }
    config->battleStat2 = (s32) previewBattleStat2;
    previousBattleStat3 = config->battleStat3;
    if (previewBattleStat3 == previousBattleStat3) {
        config->battleStat3Comparison = 1;
    } else if (previewBattleStat3 < previousBattleStat3) {
        config->battleStat3Comparison = 3;
    } else {
        config->battleStat3Comparison = 2;
    }
    config->battleStat3 = (s32) previewBattleStat3;
    previousBattleStat4 = config->battleStat4;
    if (previewBattleStat4 == previousBattleStat4) {
        config->battleStat4Comparison = 1;
    } else if (previewBattleStat4 < previousBattleStat4) {
        config->battleStat4Comparison = 3;
    } else {
        config->battleStat4Comparison = 2;
    }
    config->battleStat4 = (s32) previewBattleStat4;
    previousBaseStat4 = config->baseStat4;
    if (previewBaseStat4 == previousBaseStat4) {
        config->baseStat4Comparison = 1;
    } else if (previewBaseStat4 < previousBaseStat4) {
        config->baseStat4Comparison = 3;
    } else {
        config->baseStat4Comparison = 2;
    }
    config->baseStat4 = (s32) previewBaseStat4;
    switch (equipmentCategory) {
    case 0:
        character->weaponId = savedEquipmentId;
        break;
    case 1:
        character->armorId = savedEquipmentId;
        break;
    case 2:
        character->accessoryId = savedEquipmentId;
        break;
    }
    charRecalcDerivedStats((s8) config->characterIndex);
}

/* NON_MATCHING: statusMenuRefreshCharacterPanelConfig - pass 1: signed actor narrowing and typed equipment pointer scheduling differ. */
void statusMenuRefreshCharacterPanelConfig(CharacterPanelConfig *config, s32 characterIndex, u32 panelIndex, u32 detailGroup, u32 displayMode) {
    CharacterStats *stats;
    Character *character;

    config->displayMode = displayMode;
    config->panelIndex = panelIndex;
    config->detailGroup = detailGroup;
    character = (Character *)&gameState.characters[(s8)characterIndex];
    config->characterIndex = characterIndex;
    stats = &lbl_8030B4D4[(s8)characterIndex];
    config->level = (u8) character->level;
    config->battleStat0 = (s32) stats->battleStat0;
    config->battleStat0Comparison = 0;
    config->battleStat1 = (s32) stats->battleStat1;
    config->battleStat1Comparison = 0;
    config->baseStat1 = (s32) stats->baseStat1;
    config->baseStat1Comparison = 0;
    config->battleStat2 = (s32) stats->battleStat2;
    config->battleStat2Comparison = 0;
    config->battleStat3 = (s32) stats->battleStat3;
    config->battleStat3Comparison = 0;
    config->battleStat4 = (s32) stats->battleStat4;
    config->battleStat4Comparison = 0;
    config->baseStat4 = (s32) stats->baseStat4;
    config->baseStat4Comparison = 0;
    config->weaponId = (s32) character->weaponId;
    if ((s32) config->weaponId == -1) {
        config->weaponName = 0;
    } else {
        config->weaponName = itemGetName(character->weaponId);
    }
    config->armorId = (s32) character->armorId;
    if ((s32) config->armorId == -1) {
        config->armorName = 0;
    } else {
        config->armorName = lbl_802C6190[character->armorId-0x50].bytes;
    }
    config->accessoryId = (s32) character->accessoryId;
    if ((s32) config->accessoryId == -1) {
        config->accessoryName = 0;
    } else {
        config->accessoryName = lbl_802C6E10[character->accessoryId-0xA0].bytes;
    }
    config->experience = (s32) character->experience;
    config->experienceRemaining = characterGetExperienceRemaining((s8)characterIndex);
    config->maximumHp = (s32) character->maximumHp;
    config->maximumMp = (s32) (s8) character->maximumMp;
    config->unk68 = (s32) character->unk1C;
    config->unk6C = (s32) character->unk1E;
    config->baseStat0 = (s32) stats->baseStat0;
    config->baseStat2 = (s32) stats->baseStat2;
    config->baseStat3 = (s32) stats->baseStat3;
    config->rankRecord = playerGetRankRecord((s32) gameState.rankScore);
    config->skillLevel0 = (s32) (s8) character->skillLevel0;
    config->skillLevel1 = (s32) (s8) character->skillLevel1;
    config->skillLevel2 = (s32) (s8) character->skillLevel2;
    config->skillLevel3 = (s32) (s8) character->skillLevel3;
    config->skillLevel4 = (s32) (s8) character->skillLevel4;
    config->skillLevel5 = (s32) (s8) character->skillLevel5;
    config->skillExperienceRemaining0 = getCharacterSkillRemaining((s8)characterIndex, 0);
    config->skillExperienceRemaining1 = getCharacterSkillRemaining((s8)characterIndex, 1);
    config->skillExperienceRemaining2 = getCharacterSkillRemaining((s8)characterIndex, 2);
    config->skillExperienceRemaining3 = getCharacterSkillRemaining((s8)characterIndex, 3);
    config->skillExperienceRemaining4 = getCharacterSkillRemaining((s8)characterIndex, 4);
    config->skillExperienceRemaining5 = getCharacterSkillRemaining((s8)characterIndex, 5);
}


/* NON_MATCHING: statusMenuSelectionCursorTask - pass 1: explicit r4/r5/r6 inputs and wrapped position arithmetic change register allocation. */
void statusMenuSelectionCursorTask(UnkTask *task,s32 row,s32 inset,s32 column)
{
    Widget *widget=task->unk24;
    Animation *animation=&widget->unk8;
    f32 x,y;
    if(widget->unk4==103) {
        if(lbl_80307638[15].unk4==0) inset=24;
        else inset=0;
        row=lbl_80307638[16].unk4;
        column=(s16)((lbl_80307638[16].unk44%2)*248);
    }
    x=(f32)((s16)column+48);
    y=(f32)(s32)((u32)row*24+(s16)inset+131U);
    statusMenuSetWidgetTargetPosition(animation,x,y); statusMenuSetWidgetPosition(animation,x,y);
    switch(task->unk19[0]) {
    case 0: case 254: task->unk19[0]=1;
    case 1:
        statusMenuUpdateWidgetAnimation(animation); menuAnimUpdateEdgePoints(animation);
        widget=task->unk24;
        if(widget->unk0==1) {
            widget->unk74.unk18=((StatusMenuParentWork *)lbl_8034710C->unk24)->unk0->unk74;
            mapEnqueueRenderRequest(task->unk24);
        }
        break;
    case 100: task->unk19[0]=255; break;
    case 255: widgetFreeBuffers(task->unk24); task->unk18|=0x40; break;
    }
}
