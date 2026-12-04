#include "game/status_menu/status_menu_journal_panel.h"
#include "game/graphics/text_font.h"

typedef statusMenuJournalPanelWork Work;
typedef statusMenuJournalSpriteLayout Init;
typedef statusMenuPanelConfigView Config;
typedef statusMenuJournalPageView Root;

extern void *lbl_803470F4;
extern s32 lbl_803475D8;
extern UnkTask *lbl_8034710C;
extern statusMenuJournalTextEntry lbl_802EBA00[],lbl_802EE040[];
extern statusMenuDiscoveryDefinitionView lbl_802ED258[];
extern menuPanelSpriteImage *spriteImageArchiveGetImage(void *,s32);
extern void initAllocSpriteGroupArrays(Init *,s32,s32,s32);
extern void statusMenuUpdateWidgetAnimation(statusMenuJournalPanelTransform *),menuAnimUpdateEdgePoints(statusMenuJournalPanelTransform *);
extern void widgetFreeBuffers(Work *);
extern statusMenuJournalResourceWorkView *taskGetWorkById(u16);
extern void fn_80299040(void *);
extern void drawTextureRect(s16,s16,s16,s16,void *,s32,f32,f32);
extern s32 statusMenuGetJournalKind(void),statusMenuGetSelectedJournalIndex(void),statusMenuFindDiscoveryIndexByJournalOrder(s32);
extern s32 statusMenuGetJournalRowCount(void),statusMenuIsJournalEntryUnlocked(s32,s32,s32);

/* [V] Short unavailable-entry literal, not narrative content. */
const char statusMenuJournalLockedEntryText[24]="\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48";
/* [V] Narrative payloads remain external disc resources: no game text is kept in source.
 * Only their complete, ordered pointer table is expressed in source. */
extern const char lbl_802E9958[],lbl_802E9A54[],lbl_802E9B38[],lbl_802E9C28[];
extern const char lbl_802E9D20[],lbl_802E9E28[],lbl_802E9F20[],lbl_802EA01C[];
extern const char lbl_802EA110[],lbl_802EA1FC[],lbl_802EA300[],lbl_802EA3EC[];
extern const char lbl_802EA4D8[],lbl_802EA5D8[],lbl_802EA6D4[],lbl_802EA7D0[];
extern const char lbl_802EA8C8[],lbl_802EA9C4[],lbl_802EAAB8[],lbl_802EABA8[];
extern const char lbl_802EAC9C[],lbl_802EAD9C[],lbl_802EAE90[],lbl_802EAF88[];
const char *statusMenuJournalDescriptions[24]={
    lbl_802E9958,lbl_802E9A54,lbl_802E9B38,lbl_802E9C28,
    lbl_802E9D20,lbl_802E9E28,lbl_802E9F20,lbl_802EA01C,
    lbl_802EA110,lbl_802EA1FC,lbl_802EA300,lbl_802EA3EC,
    lbl_802EA4D8,lbl_802EA5D8,lbl_802EA6D4,lbl_802EA7D0,
    lbl_802EA8C8,lbl_802EA9C4,lbl_802EAAB8,lbl_802EABA8,
    lbl_802EAC9C,lbl_802EAD9C,lbl_802EAE90,lbl_802EAF88
};

#pragma dont_inline on

void statusMenuInitSelectionCursorSprites(Init *sprites)
{
    menuPanelSpriteImage *cursorImage;
    sprites->depth=-3940.0f; sprites->angle=0.0f;
    sprites->unk10=1.0f; sprites->unk14=1.0f; sprites->alpha=1.0f; sprites->alphaOffset=0.0f;
    sprites->blendMode=1; sprites->drawFlags=0;
    cursorImage=spriteImageArchiveGetImage(lbl_803470F4,74);
    initAllocSpriteGroupArrays(sprites,0,1,0);
    sprites->group2Images[0]=cursorImage;
    sprites->group2Offsets[0].x=-24.0f; sprites->group2Offsets[0].y=0.0f;
    sprites->lowerEdgeImage=0;
}
void statusMenuSetPanelCrewId(Config *config,s32 value) { config->crewId=value; }
void statusMenuSetJournalPanelKind(Config *config,s32 value) { config->panelKind=value; }
void statusMenuSetPanelEquipmentSlotWord(Config *config,s32 value) { config->equipmentSlot.word=value; }

void statusMenuJournalPanelTask(UnkTask *task)
{
    Work *work=task->unk24;
    statusMenuJournalPanelTransform *transform=&work->transform;
    f32 depth;
    if (lbl_803475D8!=0) task->unk19[0]=255;
    switch(task->unk19[0]) {
    case 0: case 254: task->unk19[0]=1;
    case 1:
        statusMenuUpdateWidgetAnimation(transform); menuAnimUpdateEdgePoints(transform);
        if (((Work *)task->unk24)->visible==1) {
            depth=statusMenuDrawJournalPanelFrame(task->unk24); statusMenuDrawJournalPanelContents(task->unk24,depth);
        }
        break;
    case 100: task->unk19[0]=255; break;
    case 255: widgetFreeBuffers(task->unk24); task->unk18|=0x40; break;
    }
}

#define DRAW_IMAGE() do { \
    resource=taskGetWorkById(29999); \
    if (resource!=0) { \
        texture=resource->imageContainer->image->texture; fn_80299040(texture); \
        drawTextureRect((s16)((s16)x+20),(s16)((s16)y+28), \
            (s16)((s16)x+276),(s16)((s16)y+284),texture,0,1.0f,depth); \
    } \
} while(0)

/* NON_MATCHING: statusMenuDrawJournalPanelContents - title, text and narrowed row temporaries retain different register lifetimes */
void statusMenuDrawJournalPanelContents(Work *work,f32 depth)
{
    const char *title,*text;
    s32 x=(s32)work->transform.topX,y=(s32)work->transform.topY;
    Config *config=work->config;
    statusMenuJournalResourceWorkView *resource;
    void *texture;
    f32 savedTextPriority=textGetPriority();
    textSetPriority(depth); textPushColor(); textSetColor(0xFF201008);
    switch(config->panelKind) {
    case 0: statusMenuDrawJournalListPage(x,y,depth); break;
    case 1:
        DRAW_IMAGE();
        switch(statusMenuGetJournalKind()) {
        case 0:
            title=lbl_802EBA00[statusMenuGetSelectedJournalIndex()].text;
            text=statusMenuJournalDescriptions[statusMenuGetSelectedJournalIndex()];
            break;
        case 1:
            title=lbl_802ED258[statusMenuFindDiscoveryIndexByJournalOrder(statusMenuGetSelectedJournalIndex())].title;
            text=lbl_802EE040[statusMenuFindDiscoveryIndexByJournalOrder(statusMenuGetSelectedJournalIndex())].text;
            break;
        }
        textQueueString((s16)((s16)x+330),(s16)((s16)y+16),(const u8 *)title);
        textQueueString((s16)((s16)x+295),(s16)((s16)y+49),(const u8 *)text);
        break;
    case 2: statusMenuDrawDiscoveryListPage(x,y,depth); break;
    case 3:
        DRAW_IMAGE();
        switch(statusMenuGetJournalKind()) {
        case 0:
            text=lbl_802EBA00[statusMenuGetSelectedJournalIndex()].text;
            title=statusMenuJournalDescriptions[statusMenuGetSelectedJournalIndex()];
            break;
        case 1:
            text=lbl_802ED258[statusMenuFindDiscoveryIndexByJournalOrder(statusMenuGetSelectedJournalIndex())].title;
            title=lbl_802EE040[statusMenuFindDiscoveryIndexByJournalOrder(statusMenuGetSelectedJournalIndex())].text;
            break;
        }
        textQueueString((s16)((s16)x+330),(s16)((s16)y+16),(const u8 *)text);
        textQueueString((s16)((s16)x+295),(s16)((s16)y+49),(const u8 *)title);
        break;
    }
    textPopColor(1); textSetPriority(savedTextPriority);
}

const char statusMenuJournalPageNumberFormat[4]="%d",statusMenuJournalPageSeparator[4]="/",statusMenuDiscoveryPageCountText[4]="6",statusMenuJournalPageCountText[4]="2";

/* NON_MATCHING: statusMenuDrawDiscoveryListPage - row, column, root and coordinate bases retain different register allocation */
void statusMenuDrawDiscoveryListPage(s32 x,s32 y,f32 depth)
{
    Root *root=((statusMenuJournalParentWorkView *)lbl_8034710C->unk24)->menu;
    s32 page=root->column/2,row,column,index,screenX,screenY;
    f32 savedTextPriority=textGetPriority();
    textSetPriority(depth);
    for(row=0;row<statusMenuGetJournalRowCount();row++) {
        for(column=0;column<2;column++) {
            screenX=(s16)((s16)x+32+column*248);
            screenY=(s16)((s16)y+8+row*24);
            if (root->column==10 && column==1) continue;
            if (statusMenuIsJournalEntryUnlocked(page*2+column,row,statusMenuGetJournalRowCount())!=0) {
                index=statusMenuFindDiscoveryIndexByJournalOrder(row+(page*2+column)*statusMenuGetJournalRowCount());
                textPrintf(screenX,screenY,lbl_802ED258[index].title);
            } else {
                textSetColor(0x40201008);
                textPrintf(screenX,screenY,statusMenuJournalLockedEntryText);
                textSetColor(0xFF201008);
            }
        }
    }
    screenX=(s16)((s16)x+476); screenY=(s16)((s16)y-24);
    textPrintf(screenX,screenY,statusMenuJournalPageNumberFormat,page+1);
    textQueueString((s16)(screenX+12),screenY,(const u8 *)statusMenuJournalPageSeparator);
    textPrintf((s16)(screenX+24),screenY,statusMenuDiscoveryPageCountText);
    textPopColor(1); textSetPriority(savedTextPriority);
}

/* NON_MATCHING: statusMenuDrawJournalListPage - signed page predicate and narrowed grid coordinates use different register and branch forms */
void statusMenuDrawJournalListPage(s32 x,s32 y,f32 depth)
{
    s32 firstColumn=((statusMenuJournalParentWorkView *)lbl_8034710C->unk24)->menu->column>=2 ? 2 : 0;
    s16 screenX,screenY;
    s32 row,column,index;
    f32 savedTextPriority=textGetPriority();
    textSetPriority(depth);
    for(row=0;row<statusMenuGetJournalRowCount();row++) {
        for(column=0;column<2;column++) {
            screenX=(s16)((s16)x+32+column*248);
            screenY=(s16)((s16)y+32+row*24);
            if (statusMenuIsJournalEntryUnlocked(column+firstColumn,row,statusMenuGetJournalRowCount())!=0) {
                index=row+(column+firstColumn)*statusMenuGetJournalRowCount();
                textPrintf(screenX,screenY,lbl_802EBA00[index].text);
            } else {
                textSetColor(0x40201008);
                textPrintf(screenX,screenY,statusMenuJournalLockedEntryText);
                textSetColor(0xFF201008);
            }
        }
    }
    screenX=(s16)((s16)x+476); screenY=(s16)((s16)y-24);
    textPrintf(screenX,screenY,statusMenuJournalPageNumberFormat,firstColumn/2+1);
    textQueueString((s16)(screenX+12),screenY,(const u8 *)statusMenuJournalPageSeparator);
    textPrintf((s16)(screenX+24),screenY,statusMenuJournalPageCountText);
    textPopColor(1); textSetPriority(savedTextPriority);
}

f32 statusMenuDrawJournalPanelFrame(Work *work)
{
    menuPanelDrawParams draw;
    s32 x=(s32)work->transform.topX,y=(s32)work->transform.topY;
    Config *config=work->config;
    /* [V] Unsupported kinds have no return assignment in the reference. */
    f32 depth;
    draw.depth=-4090.0f;
    draw.x=x; draw.y=y;
    draw.alpha=1.0f; draw.brightness=1.0f;
    switch(config->panelKind) {
    case 0: depth=statusMenuDrawJournalListFrame(&draw); break;
    case 1: depth=statusMenuDrawJournalDetailFrame(&draw); break;
    case 2: depth=statusMenuDrawDiscoveryListFrame(&draw); break;
    case 3: depth=statusMenuDrawDiscoveryDetailFrame(&draw); break;
    }
    return depth;
}
void statusMenuInitJournalPanelSpriteGroups(Init *sprites) { initAllocSpriteGroupArrays(sprites,0,0,0); }
void statusMenuInitShipPanelConfig(Config *config,s32 panelKind,s32 equipmentSlot)
{
    config->panelKind=(s8)panelKind; config->equipmentSlot.bytes[0]=equipmentSlot;
}
