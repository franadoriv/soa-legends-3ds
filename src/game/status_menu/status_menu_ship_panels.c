#include "game/status_menu/status_menu_ship_panels.h"
#include "game/graphics/text_font.h"

/* [V] Complete reference bodies and assigned data reviewed in 8018E82C-80191A04.
 * The complete 8021A1C4 writer fills22 bytes. Renderer wrappers and comparison
 * callees were checked separately. [I] Historical declarations are unknown. */
typedef statusMenuShipPanelWork Work;
typedef statusMenuShipPanelConfig Config;
typedef menuPanelSpriteImage Draw;
typedef struct statusMenuShipPanelShipView {
    s8 shipId; u8 level; char name[18]; s32 currentHp;
    /* [V] Indexed dispatch spans all five primary and three secondary slots. */
    union { s16 values[8]; struct { s16 weapons[5],accessories[3]; } fields; } equipment;
} statusMenuShipPanelShipView;
typedef struct statusMenuShipPanelStatsView {
    u32 maxHp; s16 unk4,unk6,unk8; u8 unkA[0x10]; s16 unk1A,unk1C; u8 unk1E[2]; s32 value;
} statusMenuShipPanelStatsView;
typedef struct statusMenuShipPanelContextView {
    u32 unk0; statusMenuShipPanelShipView *ship; statusMenuShipPanelStatsView *shipStats; u8 unkC[0x218]; UnkTask *crewLabelTasks[79];
} statusMenuShipPanelContextView;
typedef struct statusMenuShipPanelSelectionView {
    u8 unk0[0x52C]; s32 equipmentSlotIndex; u8 unk530[0xEC]; s32 crewPairIndex;
    u8 unk620[0x74]; s32 crewLabelIndex; u8 unk698[0x3B8];
} statusMenuShipPanelSelectionView;
extern statusMenuShipPanelContextView lbl_80306F88;
extern statusMenuShipPanelSelectionView lbl_80307638;
extern s32 lbl_803475D8;
extern void *lbl_803470F0,*lbl_803470F4;
extern statusMenuShipWeaponDefinitionView lbl_802D7E4C[40];
extern statusMenuShipAccessoryDefinitionView lbl_802D83EC[40];
extern const u8 lbl_802EBB20[];
extern const u8 statusMenuShipValueLabel[6],statusMenuShipUnchangedStatText[2];
extern const char statusMenuShipHpLabel[3],statusMenuShipHpNumberFormat[4],statusMenuShipHpSeparator[2];
extern void statusMenuUpdateWidgetAnimation(statusMenuShipPanelTransform *),menuAnimUpdateEdgePoints(statusMenuShipPanelTransform *);
extern void statusMenuDrawWidgetFrame(Work *),widgetFreeBuffers(Work *),statusMenuDrawAnimatedComparisonMarker(Work *),statusMenuRecalcShipStats(void);
extern s32 statusMenuGetSelectedShipEquipmentItem(void),statusMenuGetPrimaryCrewInPair(s32),shipGetCurrentMaxHp(void),statusMenuGetCrewModifierValue(s32,s32);
extern u32 statusMenuGetStatComparisonColor(s32,s32);
extern s32 statusMenuGetItemEffect2(s32),statusMenuGetItemEffect3(s32),statusMenuGetItemEffect6(s32),statusMenuGetItemEffect4(s32);
extern s32 shipCrewBuildActiveRoster(s8 *),fn_8021A940(statusMenuShipPanelShipView *,s8 *),fn_8021A9C4(statusMenuShipPanelShipView *,s8 *);
extern Draw *spriteImageArchiveGetImage(void *,s32);
extern void spriteDrawFieldImageTilesWithState(Draw *,f32,f32,s32,s32,f32,f32);
extern void spriteDrawImageQuadsWithStateDefaultTexture(Draw *,f32,f32,s32,s32,f32,f32,s32);
extern void statusMenuDrawSignedNumber(s32,f32,f32,f32,u32,s32);

#ifdef __MWERKS__
typedef char statusMenuShipPanelShipViewSize[sizeof(statusMenuShipPanelShipView)==0x28?1:-1];
typedef char statusMenuShipPanelStatsViewSize[sizeof(statusMenuShipPanelStatsView)==0x24?1:-1];
typedef char statusMenuShipPanelContextViewSize[sizeof(statusMenuShipPanelContextView)==0x360?1:-1];
typedef char statusMenuShipPanelSelectionViewSize[sizeof(statusMenuShipPanelSelectionView)==0xA50?1:-1];
#endif

#define BASE_COLOR 0xFF201008u
#define HIGH_COLOR 0xFF2B5000u
#define LOW_COLOR 0xFF800000u
#define DEF(itemId) (lbl_802D7E4C[(itemId)-400])
#define DRAW_AT(id,dx,dy,z) do { \
    Draw *draw=spriteImageArchiveGetImage(lbl_803470F4,(id)); \
    draw->x=(f32)((s16)x+(dx)); draw->y=(f32)((s16)y+(dy)); \
    spriteDrawFieldImageTilesWithState(draw,(z),work->sprites.angle,work->sprites.drawFlags,work->sprites.blendMode, \
        work->transform.brightness,work->sprites.alpha+work->sprites.alphaOffset); \
} while(0)
#define DRAW_ICON(draw) do { \
    (draw)->x=(f32)((s16)x+16); (draw)->y=(f32)((s16)y+6); \
    spriteDrawImageQuadsWithStateDefaultTexture((draw),statusMenuShipTextDepthOffset+work->sprites.depth,work->sprites.angle,work->sprites.drawFlags,work->sprites.blendMode, \
        work->transform.brightness,work->sprites.alpha+work->sprites.alphaOffset,1); \
} while(0)
#define PANEL() do { \
    DRAW_AT(17,28,6,depth); DRAW_AT(19,160,6,depth); \
    DRAW_AT(21,28,30,depth); DRAW_AT(22,160,30,depth); \
    DRAW_AT(30,52,10,depth); DRAW_AT(32,184,10,depth); \
    DRAW_AT(34,52,34,depth); DRAW_AT(35,184,34,depth); \
} while(0)
#define BEGIN_TEXT(z) do { savedTextDepth=textGetPriority(); textSetPriority(z); textPushColor(); textSetColor(BASE_COLOR); } while(0)
#define END_TEXT() do { textPopColor(1); textSetPriority(savedTextDepth); } while(0)
#define NUMBER(value,color,dx,dy,z) statusMenuDrawSignedNumber((value),(f32)((s16)x+(dx)),(f32)((s16)y+(dy)),(z),(color),0)
#define DASH(dx,dy) textQueueString((s16)(s32)(f32)((s16)x+(dx)),(s16)(s32)(f32)((s16)y+(dy)),statusMenuShipUnchangedStatText)
#define COMPARE_STAT(field,oldValue,dx,dy) do { \
    u32 color=statusMenuGetStatComparisonColor(stats->field,(oldValue)); \
    if(color!=BASE_COLOR) NUMBER(stats->field,color,dx,dy,depth); \
    else DASH(dx,dy); \
} while(0)

extern const f32 statusMenuShipValueDepthOffset,statusMenuShipStatDepthOffset,statusMenuShipTextDepthOffset;
#pragma dont_inline off
static inline f32 title_depth(Work *work,const f32 *offset)
{
    return *offset+work->sprites.depth;
}
#pragma dont_inline on
__declspec(section ".sdata2") const f32 statusMenuShipValueDepthOffset=30.0f;
__declspec(section ".sdata2") const u8 statusMenuShipValueLabel[6]="Value";

#pragma dont_inline on

/* NON_MATCHING: statusMenuShipPanelTask - task/child/slot registers differ and redundant selector sign extensions are folded */
void statusMenuShipPanelTask(UnkTask *task)
{
    Work *work=task->unk24;
    Config *config=work->config;
    statusMenuShipPanelTransform *transform=&work->transform;
    s32 itemId,slot;
    statusMenuShipPanelShipView *ship;
    if(lbl_803475D8!=0) task->unk19[0]=255;
    switch(task->unk19[0]) {
    case 0: case 254: task->unk19[0]=1;
    case 1:
        statusMenuUpdateWidgetAnimation(transform); menuAnimUpdateEdgePoints(transform);
        work=task->unk24;
        if(work->visible!=1) break;
        statusMenuDrawWidgetFrame(work);
        switch(config->panelKind) {
        case 0: statusMenuDrawShipNameAndHp(task->unk24); break;
        case 1: case 3: statusMenuDrawShipValuePanel(task->unk24); break;
        case 2: case 4: statusMenuDrawShipStats(task->unk24); break;
        case 5: case 6:
            work=task->unk24; config=work->config; ship=lbl_80306F88.ship;
            slot=config->equipmentSlot.bytes[0];
            if(slot>=0 && slot<=4) {
                statusMenuDrawShipWeaponHeader(work,ship->equipment.values[slot]);
                statusMenuDrawShipWeaponStats(work,ship->equipment.values[config->equipmentSlot.bytes[0]]);
            } else if(slot>=5 && slot<=7) {
                statusMenuDrawShipAccessoryHeader(work,ship->equipment.values[slot]);
                statusMenuDrawShipAccessoryModifiers(work,ship->equipment.values[config->equipmentSlot.bytes[0]]);
            }
            break;
        case 7:
            work=task->unk24;
            if(work->widgetIndex==112) {
                itemId=lbl_80306F88.ship->equipment.values[lbl_80307638.equipmentSlotIndex];
                statusMenuDrawShipWeaponHeader(work,itemId); statusMenuDrawShipWeaponStats(work,itemId);
            } else {
                itemId=statusMenuGetSelectedShipEquipmentItem(); statusMenuDrawShipWeaponHeader(work,itemId); statusMenuDrawShipWeaponStats(work,itemId); statusMenuDrawAnimatedComparisonMarker(work);
            }
            break;
        case 8:
            work=task->unk24; statusMenuGetSelectedShipEquipmentItem();
            if(work->widgetIndex==114) statusMenuDrawShipStats(work);
            else { statusMenuDrawShipAccessoryStatPreview(work); statusMenuDrawAnimatedComparisonMarker(work); }
            break;
        case 9:
            work=task->unk24; itemId=statusMenuGetSelectedShipEquipmentItem(); statusMenuDrawShipWeaponHeader(work,itemId); statusMenuDrawShipWeaponStats(work,itemId); break;
        case 10:
            work=task->unk24; itemId=statusMenuGetSelectedShipEquipmentItem(); statusMenuDrawShipAccessoryHeader(work,itemId); statusMenuDrawShipAccessoryModifiers(work,itemId); break;
        case 13: case 14:
            work=task->unk24;
            if(work->widgetIndex==118) statusMenuDrawShipStats(work);
            else { statusMenuDrawShipCrewStatPreview(work); statusMenuDrawAnimatedComparisonMarker(work); }
            break;
        case 15: case 16: statusMenuDrawCrewStatModifiers(task->unk24); break;
        case 11: case 12: break;
        }
        break;
    case 100: task->unk19[0]=255; break;
    case 255: widgetFreeBuffers(task->unk24); task->unk18|=0x40; break;
    }
}

#pragma dont_inline off
/* NON_MATCHING: statusMenuDrawShipValuePanel - base coordinates and roster/stat temporaries use different registers */
void statusMenuDrawShipValuePanel(Work *work)
{
    s8 roster[22];
    s32 x,y;
    statusMenuShipPanelShipView *ship;
    statusMenuShipPanelStatsView *stats;
    f32 depth,savedTextDepth;
    shipCrewBuildActiveRoster(roster);
    x=(s32)work->transform.topX; y=(s32)work->transform.topY;
    depth=title_depth(work,&statusMenuShipValueDepthOffset);
    ship=lbl_80306F88.ship; stats=lbl_80306F88.shipStats;
    DRAW_AT(25,28,30,depth); DRAW_AT(85,160,30,depth); DRAW_AT(38,52,34,depth);
    NUMBER(fn_8021A940(ship,roster),BASE_COLOR,139,34,depth);
    NUMBER(fn_8021A9C4(ship,roster),BASE_COLOR,269,34,depth);
    BEGIN_TEXT(depth);
    textQueueString((s16)((s16)x+28),(s16)((s16)y+6),statusMenuShipValueLabel);
    NUMBER(stats->value,BASE_COLOR,227,11,depth);
    DRAW_AT(86,251,10,depth);
    END_TEXT();
}

#pragma dont_inline on
/* NON_MATCHING: statusMenuDrawCrewStatModifiers - panel-coordinate and selected-value temporaries use different registers */
void statusMenuDrawCrewStatModifiers(Work *work)
{
    s32 x=(s32)work->transform.topX,y=(s32)work->transform.topY;
    s32 crewId=work->config->crewId;
    f32 depth=statusMenuShipStatDepthOffset+(statusMenuShipTextDepthOffset+work->sprites.depth),savedTextDepth;
    PANEL();
    BEGIN_TEXT(depth);
    NUMBER(statusMenuGetCrewModifierValue(crewId,2),BASE_COLOR,139,10,depth);
    NUMBER(statusMenuGetCrewModifierValue(crewId,3),BASE_COLOR,269,10,depth);
    NUMBER(statusMenuGetCrewModifierValue(crewId,6),BASE_COLOR,139,34,depth);
    NUMBER(statusMenuGetCrewModifierValue(crewId,4),BASE_COLOR,269,34,depth);
    END_TEXT();
}

/* NON_MATCHING: statusMenuDrawShipCrewStatPreview - comparison text coordinates retain signed-short narrowing and different snapshot registers */
void statusMenuDrawShipCrewStatPreview(Work *work)
{
    s32 crewLabelIndex=lbl_80307638.crewLabelIndex;
    statusMenuShipPanelStatsView *stats=lbl_80306F88.shipStats;
    Work *selectedLabel=lbl_80306F88.crewLabelTasks[crewLabelIndex]->unk24;
    s32 candidateCrewId=selectedLabel->config->selectedCrewId;
    s32 activeCrewId=statusMenuGetPrimaryCrewInPair(lbl_80307638.crewPairIndex);
    s16 previousStat4=stats->unk4,previousStat6=stats->unk6,previousStat8=stats->unk8,previousStat1A=stats->unk1A;
    s32 x,y;
    f32 depth,savedTextDepth;
    shipCrewClearActive(activeCrewId); shipCrewSetActive(candidateCrewId); statusMenuRecalcShipStats();
    x=(s32)work->transform.topX; y=(s32)work->transform.topY;
    depth=statusMenuShipStatDepthOffset+(statusMenuShipTextDepthOffset+work->sprites.depth);
    PANEL(); BEGIN_TEXT(depth);
    COMPARE_STAT(unk4,previousStat4,139,10); COMPARE_STAT(unk6,previousStat6,269,10);
    COMPARE_STAT(unk1A,previousStat1A,139,34); COMPARE_STAT(unk8,previousStat8,269,34);
    END_TEXT();
    shipCrewClearActive(candidateCrewId); shipCrewSetActive(activeCrewId); statusMenuRecalcShipStats();
}

/* NON_MATCHING: statusMenuDrawShipAccessoryModifiers - coordinate lifetimes and argument staging change saved-register packing */
void statusMenuDrawShipAccessoryModifiers(Work *work,s32 itemId)
{
    s32 x=(s32)work->transform.topX,y=(s32)work->transform.topY,value;
    value=itemId==-1?0:statusMenuGetItemEffect2(itemId); x=(s16)x; y=(s16)y; NUMBER(value,BASE_COLOR,51,34,statusMenuShipTextDepthOffset+work->sprites.depth);
    value=itemId==-1?0:statusMenuGetItemEffect3(itemId); NUMBER(value,BASE_COLOR,123,34,statusMenuShipTextDepthOffset+work->sprites.depth);
    value=itemId==-1?0:statusMenuGetItemEffect6(itemId); NUMBER(value,BASE_COLOR,195,34,statusMenuShipTextDepthOffset+work->sprites.depth);
    value=itemId==-1?0:statusMenuGetItemEffect4(itemId); NUMBER(value,BASE_COLOR,267,34,statusMenuShipTextDepthOffset+work->sprites.depth);
}

/* NON_MATCHING: statusMenuDrawShipAccessoryHeader - sprite/name pointers and narrowed coordinate temporaries use different registers */
void statusMenuDrawShipAccessoryHeader(Work *work,s32 itemId)
{
    s32 x=(s32)work->transform.topX,y=(s32)work->transform.topY;
    const u8 *name;
    f32 savedTextDepth;
    if(itemId!=-1) {
        Draw *draw=spriteImageArchiveGetImage(lbl_803470F0,66);
        DRAW_ICON(draw);
        name=(const u8 *)lbl_802D83EC[itemId-440].name;
    } else name=lbl_802EBB20;
    if(itemId-440<0 || itemId-440>=40) return;
    BEGIN_TEXT(statusMenuShipTextDepthOffset+work->sprites.depth);
    textQueueString((s16)((s16)x+50),(s16)((s16)y+6),name);
    END_TEXT();
    DRAW_AT(17,4,30,statusMenuShipTextDepthOffset+work->sprites.depth); DRAW_AT(19,76,30,statusMenuShipTextDepthOffset+work->sprites.depth);
    DRAW_AT(21,148,30,statusMenuShipTextDepthOffset+work->sprites.depth); DRAW_AT(22,220,30,statusMenuShipTextDepthOffset+work->sprites.depth);
}

#define ITEM_COLOR(field,comparison) do { \
    value=itemId==-1?0:DEF(itemId).field; baseline=DEF(equippedItemId).field; \
    if(value==baseline) color=BASE_COLOR; \
    else if(value comparison baseline) color=HIGH_COLOR; else color=LOW_COLOR; \
} while(0)
#define COMPARE_ITEM(dx,replaceNegative) do { \
    if(compareWithEquipped==1) { \
        if(color==BASE_COLOR) DASH(dx,34); \
        else NUMBER(value,color,dx,34,statusMenuShipTextDepthOffset+work->sprites.depth); \
    } else { \
        if((replaceNegative) && value==-1) value=999; \
        NUMBER(value,BASE_COLOR,dx,34,statusMenuShipTextDepthOffset+work->sprites.depth); \
    } \
} while(0)

/* NON_MATCHING: statusMenuDrawShipWeaponStats - comparison text coordinates retain signed-short narrowing and different attribute registers */
void statusMenuDrawShipWeaponStats(Work *work,s32 itemId)
{
    s32 x=(s32)work->transform.topX,y=(s32)work->transform.topY;
    statusMenuShipPanelShipView *ship=lbl_80306F88.ship;
    s32 compareWithEquipped=0,equippedItemId,value,baseline;
    u32 color;
    f32 savedTextDepth;
    switch(work->widgetIndex) { case 112: x+=12; break; case 113: compareWithEquipped=1; x+=12; break; case 116: break; }
    equippedItemId=ship->equipment.values[lbl_80307638.equipmentSlotIndex];
    BEGIN_TEXT(statusMenuShipTextDepthOffset+work->sprites.depth);
    ITEM_COLOR(baseEffect16,>); COMPARE_ITEM(51,0);
    ITEM_COLOR(baseEffect19,>); COMPARE_ITEM(123,1);
    ITEM_COLOR(unk19,<); COMPARE_ITEM(195,0);
    ITEM_COLOR(unk18,>); COMPARE_ITEM(267,0);
    END_TEXT();
}

/* NON_MATCHING: statusMenuDrawShipWeaponHeader - icon branches and typed definition/name addressing fold differently */
void statusMenuDrawShipWeaponHeader(Work *work,s32 itemId)
{
    s32 x=(s32)work->transform.topX,y=(s32)work->transform.topY;
    Draw *draw;
    const u8 *name;
    f32 savedTextDepth;
    switch(work->widgetIndex) { case 112: x+=12; break; case 113: x+=12; break; case 116: break; }
    if(itemId!=-1) {
        switch(DEF(itemId).iconKind) {
        case 0: draw=spriteImageArchiveGetImage(lbl_803470F0,61); break;
        case 1: draw=spriteImageArchiveGetImage(lbl_803470F0,62); break;
        case 2: draw=spriteImageArchiveGetImage(lbl_803470F0,63); break;
        case 3:
            if(itemId==431) draw=spriteImageArchiveGetImage(lbl_803470F0,100);
            else draw=spriteImageArchiveGetImage(lbl_803470F0,64);
            break;
        default: draw=0; name=lbl_802EBB20; break;
        }
    } else { draw=0; name=lbl_802EBB20; }
    if(draw!=0) {
        DRAW_ICON(draw);
        if(itemId-400<0 || itemId-400>=40) return;
        name=(const u8 *)DEF(itemId).name;
    }
    /* [V] A failed non-fallback icon lookup has no reference name assignment. */
    BEGIN_TEXT(statusMenuShipTextDepthOffset+work->sprites.depth);
    textQueueString((s16)((s16)x+50),(s16)((s16)y+6),name);
    END_TEXT();
    DRAW_AT(16,4,30,statusMenuShipTextDepthOffset+work->sprites.depth); DRAW_AT(20,76,30,statusMenuShipTextDepthOffset+work->sprites.depth);
    DRAW_AT(25,148,30,statusMenuShipTextDepthOffset+work->sprites.depth); DRAW_AT(60,220,30,statusMenuShipTextDepthOffset+work->sprites.depth);
}

/* NON_MATCHING: statusMenuDrawShipAccessoryStatPreview - snapshot/slot registers and comparison text coordinate narrowing differ */
void statusMenuDrawShipAccessoryStatPreview(Work *work)
{
    statusMenuShipPanelShipView *ship=lbl_80306F88.ship;
    statusMenuShipPanelStatsView *stats=lbl_80306F88.shipStats;
    s32 itemId=statusMenuGetSelectedShipEquipmentItem();
    s16 previousStat4=stats->unk4,previousStat6=stats->unk6,previousStat8=stats->unk8;
    s16 *accessorySlot=&ship->equipment.fields.accessories[lbl_80307638.equipmentSlotIndex];
    s16 originalItemId=*accessorySlot,previousStat1A=stats->unk1A;
    s32 x,y;
    f32 depth,savedTextDepth;
    if(itemId==originalItemId) *accessorySlot=-1;
    else *accessorySlot=itemId;
    statusMenuRecalcShipStats();
    x=(s32)work->transform.topX; y=(s32)work->transform.topY;
    depth=statusMenuShipStatDepthOffset+(statusMenuShipTextDepthOffset+work->sprites.depth);
    PANEL(); BEGIN_TEXT(depth);
    COMPARE_STAT(unk4,previousStat4,139,10); COMPARE_STAT(unk6,previousStat6,269,10);
    COMPARE_STAT(unk1A,previousStat1A,139,34); COMPARE_STAT(unk8,previousStat8,269,34);
    END_TEXT();
    ship->equipment.fields.accessories[lbl_80307638.equipmentSlotIndex]=originalItemId;
    statusMenuRecalcShipStats();
}

/* NON_MATCHING: statusMenuDrawShipStats - panel-coordinate and current-stat temporaries use different registers */
void statusMenuDrawShipStats(Work *work)
{
    s32 x=(s32)work->transform.topX,y=(s32)work->transform.topY;
    statusMenuShipPanelStatsView *stats=lbl_80306F88.shipStats;
    f32 depth=statusMenuShipStatDepthOffset+(statusMenuShipTextDepthOffset+work->sprites.depth);
    PANEL();
    NUMBER(stats->unk4,BASE_COLOR,139,10,depth); NUMBER(stats->unk6,BASE_COLOR,269,10,depth);
    NUMBER(stats->unk1A,BASE_COLOR,139,34,depth); NUMBER(stats->unk8,BASE_COLOR,269,34,depth);
}

/* NON_MATCHING: statusMenuDrawShipNameAndHp - work and x registers still differ after the permuter and three bounded manual trials */
void statusMenuDrawShipNameAndHp(Work *work)
{
    statusMenuShipPanelShipView *ship=lbl_80306F88.ship;
    long long x=(s32)work->transform.topX;
    s32 y=(s32)work->transform.topY;
    s16 textY;
    f32 savedTextDepth;
    BEGIN_TEXT(statusMenuShipTextDepthOffset+work->sprites.depth);
    textQueueString((s16)((s16)x+86),(s16)((s16)y+6),(const u8 *)ship->name);
    textY=(s16)((s16)y+30);
    textPrintf((s16)((s16)x+86),(s16)((s16)y+30),statusMenuShipHpLabel);
    textPrintf((s16)((s16)x+110),(s16)((s16)y+30),statusMenuShipHpNumberFormat,ship->currentHp);
    textPrintf((s16)((s16)x+182),textY,statusMenuShipHpSeparator);
    textPrintf((s16)((s16)x+194),(s16)((s16)y+30),statusMenuShipHpNumberFormat,shipGetCurrentMaxHp());
    END_TEXT();
}

__declspec(section ".sdata2") const f32 statusMenuShipStatDepthOffset=20.0f;
__declspec(section ".sdata2") const f32 statusMenuShipTextDepthOffset=10.0f;
__declspec(section ".sdata2") const u8 statusMenuShipUnchangedStatText[2]="-";
__declspec(section ".sdata2") const char statusMenuShipHpLabel[3]="Hp";
__declspec(section ".sdata2") const char statusMenuShipHpNumberFormat[4]="%6d";
__declspec(section ".sdata2") const char statusMenuShipHpSeparator[2]="/";

__declspec(section ".sdata2") const u16 lbl_8034B456=0;
