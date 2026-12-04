#include "game/status_menu/status_menu_widgets.h"
#include "game/system/game_state.h"

#pragma dont_inline on

typedef StatusMenuWidget Widget;
typedef StatusMenuAnimation Animation;
typedef StatusMenuSpriteLayout Init;
typedef StatusMenuSpriteView Sprite;
typedef StatusMenuState Menu;
typedef StatusMenuListQuery Result;
typedef StatusMenuLabelConfig Label;
typedef StatusMenuPairConfig Config8;
typedef StatusMenuDrawState Display;
extern const char statusMenuMinusSign[4];
extern const f32 statusMenuWideMinusOffset[2];

extern StatusMenuContext lbl_80306F88;
extern StatusMenuItemDetail lbl_803072E8[6];
extern Menu lbl_80307638[22];
extern StatusMenuDerivedStatsView lbl_8030B4D4;
extern StatusMenuGameModeView lbl_80310A1C;
extern StatusMenuItemIconView lbl_802D7E4C[];
extern u8 lbl_803467C8,lbl_803467C9;
extern void *lbl_803470E8,*lbl_803470EC,*lbl_803470F0,*lbl_803470F4;
extern UnkTask *lbl_8034710C;
extern s32 lbl_80347110,lbl_8034713C,lbl_80347140,lbl_803473EC,lbl_803475D8;
extern f32 lbl_80347118;
extern s16 lbl_8034711C,lbl_8034711E;
typedef struct StatusMenuRumblePattern { u8 unk0,unk1; s8 unk2; } Vibration;
extern Vibration lbl_80347134;

extern void *fn_801E1C7C(u32);
extern void memFree(void *);
extern Sprite *spriteImageArchiveGetImage(void *,s32);
extern void mapEnqueueDrawRequest(Sprite *,s32,f32,f32,f32);
extern void spriteDrawImageQuadsWithStateDefaultTexture(Sprite *,s32,s32,s32,f32,f32,f32,f32);
extern void spriteDrawImageQuadsDefaultTexture(Sprite *,s32,s32,s32,f32,f32,f32,f32);
extern void spriteDrawFieldImageTiles(Sprite *,s32,s32,f32,f32,f32,f32);
extern void spriteDrawFieldImageTilesWithState(Sprite *,s32,s32,f32,f32,f32,f32);
extern void drawStateInitDefault(Display *),drawStatePush(Display *),drawStatePop(s32),gfxApplyDrawState(void);
extern void animationFinishImmediately(Animation *),animationUpdate(Animation *),menuAnimUpdateEdgePoints(Animation *);
extern s32 menuAnimIsActive(Animation *);
extern s32 itemGetEffectValue(s32,s32),itemGetCategory(s32),itemGetEquipAvailability(s32,s32),characterHasLearnedSkill(CharacterRecord *,s32);
extern void *itemGetName(s32);
extern void menuBuildEquipmentItemList(Result *),menuBuildInventoryItemList(Result *),menuBuildLearnedSpellList(Result *),menuBuildSpecialAbilityList(Result *);
extern s32 padRumbleUpdate(s32,Vibration *),padRumbleStop(s32),mainGetPlayTimeSeconds(void);
extern f32 textGetPriority(void);
extern void textSetPriority(f32),textPushColor(void),textSetColor(u32),textPopColor(s32);
extern void *textQueueString(s32,s32,const char *);
extern void statusMenuDetailLabelTask(UnkTask *),statusMenuPartyMemberTask(UnkTask *),statusMenuActionLabelTask(UnkTask *);
extern void statusMenuCrewSelectionCursorTask(UnkTask *),statusMenuCrewAssignmentGridTask(UnkTask *),statusMenuEquipmentDetailTask(UnkTask *),statusMenuWeaponElementSelectorTask(UnkTask *);
extern void statusMenuListSelectionCursorTask(UnkTask *),statusMenuDisplayListTask(UnkTask *),statusMenuHelpTextTask(UnkTask *),statusMenuOptionTask(UnkTask *);
extern void statusMenuCharacterPanelTask(UnkTask *),statusMenuSelectionCursorTask(UnkTask *),statusMenuJournalPanelTask(UnkTask *),statusMenuShipPanelTask(UnkTask *),statusMenuVmPanelTask(UnkTask *);
extern void statusMenuInitDetailLabelSprites(Init *,s32),statusMenuInitPartyMemberSprites(Init *,s32,s32,f32),statusMenuInitPartyMemberConfig(void *,s32,f32);
extern void statusMenuInitActionLabelConfig(void *,s32,s32,f32),statusMenuInitActionLabelSprites(Init *,s32,f32);
extern void statusMenuInitCrewSelectionCursorSprites(Init *),statusMenuCopyCrewAssignmentGrid(void *,s32 *),statusMenuInitCrewAssignmentGridSprites(Init *);
extern void statusMenuInitEquipmentDetailConfig(void *,s32,s32,s32,f32),statusMenuInitEquipmentDetailSprites(Init *,f32),statusMenuInitEquipmentAvailabilitySprites(Init *);
extern void statusMenuInitWeaponElementSelector(void *,Menu *),statusMenuInitWeaponElementSelectorSprites(Init *),statusMenuInitListSelectionCursorSprites(Init *);
extern void statusMenuInitCategoryListSprites(void *,Init *,s32,f32),statusMenuInitAbilityCategoryOneSprites(void *,Init *,s32,f32);
extern void statusMenuInitAbilityCategoryZeroSprites(void *,Init *,s32,s32,f32),statusMenuInitPlainListPageSprites(void *,Init *,s32,f32);
extern void statusMenuInitListHeaderSprites(Init *,f32),statusMenuInitDisplayList(void *,s32,s32,s32,s32);
extern void statusMenuInitHelpTextSprites(Init *),statusMenuInitOptionConfig(void *,s32),statusMenuInitOptionSprites(Init *,s32);
extern void statusMenuInitCharacterDetailSprites(Widget *,s32,s32,f32),statusMenuInitPartyStatGridSprites(Widget *,s32,s32,f32),statusMenuInitCharacterComparisonSprites(Widget *,f32);
extern void statusMenuRefreshCharacterPanelConfig(void *,s32,s32,s32,s32),statusMenuInitSelectionCursorSprites(Init *);
extern void statusMenuSetPanelCrewId(void *,s32),statusMenuSetJournalPanelKind(void *,s32),statusMenuSetPanelEquipmentSlotWord(void *,s32),statusMenuInitJournalPanelSpriteGroups(Init *);
extern void statusMenuInitShipPanelConfig(void *,s32,s32),statusMenuInitShipDetailSprites(Init *,s32),statusMenuInitShipOverviewSprites(Init *);
extern void statusMenuDrawCardProgressGauge(Widget *),statusMenuInitCardProgressSprites(Init *),statusMenuInitVmPanelConfig(void *,s32),statusMenuInitVmPanelSprites(Init *,s32);
extern void statusMenuUpdatePartyOverview(void),statusMenuUpdateExtrasSelection(void),statusMenuUpdateCharacterActions(void),statusMenuUpdateShipEquipmentCategorySelection(void),statusMenuUpdateSpellList(void);
extern void statusMenuUpdateTargetSelection(void),statusMenuUpdateInventorySelection(void),statusMenuUpdateEquipmentSlotSelection(void),statusMenuUpdateEquipmentList(void),statusMenuUpdateAbilityUpgrade(void);
extern void statusMenuUpdateShipEquipmentSlotSelection(void),statusMenuUpdateShipEquipmentItemSelection(void),statusMenuUpdateCrewOverview(void),statusMenuUpdateCrewAssignment(void),statusMenuUpdateJournalCategorySelection(void);
extern void statusMenuUpdateJournalList(void),statusMenuUpdateJournalViewer(void),statusMenuUpdateOptions(void),wantedPosterViewerUpdate(void);

void (*statusMenuStateHandlers[21])(void)={
    statusMenuRequestClose,statusMenuUpdatePartyOverview,statusMenuUpdateExtrasSelection,statusMenuUpdateCharacterActions,statusMenuUpdateShipEquipmentCategorySelection,
    statusMenuUpdateSpellList,statusMenuUpdateTargetSelection,statusMenuUpdateInventorySelection,statusMenuUpdateEquipmentSlotSelection,statusMenuUpdateEquipmentList,
    statusMenuUpdateAbilityUpgrade,statusMenuUpdateShipEquipmentSlotSelection,statusMenuUpdateShipEquipmentItemSelection,statusMenuUpdateCrewOverview,statusMenuUpdateCrewAssignment,
    statusMenuUpdateJournalCategorySelection,statusMenuUpdateJournalList,statusMenuUpdateJournalViewer,statusMenuUpdateOptions,wantedPosterViewerUpdate,0
};

#define C lbl_80306F88
#define S lbl_80307638
#define W(index) ((Widget *)C.tasks[index]->unk24)
#define CURRENT (((StatusMenuParentWork *)lbl_8034710C->unk24)->unk0)
#define QUERY(result,scope) do { \
    switch((s8)(scope)) { \
    case 1: menuBuildLearnedSpellList(result); break; \
    case 0: menuBuildInventoryItemList(result); break; \
    case 3: menuBuildEquipmentItemList(result); break; \
    case 2: menuBuildSpecialAbilityList(result); break; \
    case 4: menuBuildEquipmentItemList(result); break; \
    } \
} while(0)

void statusMenuDrawAnimatedComparisonMarker(Widget *widget)
{
    Sprite *sprite=spriteImageArchiveGetImage(lbl_803470F0,94);
    sprite->unk14=83.0f+widget->unk8.unk24;
    sprite->unk18=widget->unk8.unk28-11.0f;
    mapEnqueueDrawRequest(sprite,0,-4000.0f,1.0f,1.0f);
    lbl_8034711E++;
    if(lbl_8034711E>=60) lbl_8034711E=0;
    lbl_8034711C=lbl_8034711E/4;
    if(lbl_8034711C<=12) {
        sprite=spriteImageArchiveGetImage(lbl_803470F0,95);
        sprite->unk14=83.0f+widget->unk8.unk24;
        sprite->unk18=(widget->unk8.unk28-11.0f)+(f32)lbl_8034711C;
        mapEnqueueDrawRequest(sprite,0,-3990.0f,1.0f,1.0f);
    }
    sprite=spriteImageArchiveGetImage(lbl_803470F0,96);
    sprite->unk14=83.0f+widget->unk8.unk24;
    sprite->unk18=widget->unk8.unk28-11.0f;
    mapEnqueueDrawRequest(sprite,0,-3980.0f,1.0f,1.0f);
}

s32 statusMenuGetItemEffect6(s32 id) { return (s16)id==-1 ? 0 : (s16)itemGetEffectValue((s16)id,6); }
s32 statusMenuGetItemEffect4(s32 id) { return (s16)id==-1 ? 0 : (s16)itemGetEffectValue((s16)id,4); }
s32 statusMenuGetItemEffect3(s32 id) { return (s16)id==-1 ? 0 : (s16)itemGetEffectValue((s16)id,3); }
s32 statusMenuGetItemEffect2(s32 id) { return (s16)id==-1 ? 0 : (s16)itemGetEffectValue((s16)id,2); }
s32 statusMenuGetShipEquipmentIconKind(s32 id)
{
    if(id>=400 && id<=439) return lbl_802D7E4C[id-400].unk12;
    if(id>=440 && id<=479) return -1;
    return -2;
}
void personTintSprite(s32 actor,Sprite *sprite)
{
    StatusMenuPlayerView *player=(StatusMenuPlayerView *)(&gameState);
    s32 selected=(s8)actor;
    CharacterRecord *person=&player->entries[selected];
    switch((s8)person->weaponElement) {
    case 0: sprite->unk4->unk14=0xFF20FF0A; break;
    case 1: sprite->unk4->unk14=0xFFFF4020; break;
    case 2: sprite->unk4->unk14=0xFFC800FF; break;
    case 3: sprite->unk4->unk14=0xFF0096FF; break;
    case 4: sprite->unk4->unk14=0xFFFFC800; break;
    case 5: sprite->unk4->unk14=0xFFDCDCDC; break;
    }
}
s8 countSetBits(u32 mask)
{
    s8 count=0; s32 i;
    for(i=0;i<32;i++) if(mask&(1U<<i)) count++;
    return count;
}
s32 fn_801953B0(void) { return 0; }
s32 statusMenuCanShowShipPanels(void)
{
    s32 mode=lbl_80310A1C.unk6;
    switch(mode) { case 0: case 1: case 2: case 3: case 4: case 12: return 0; }
    return gameState.party[0]==0;
}
void fn_8019540C(void) {}
/* NON_MATCHING: statusMenuRefreshEquipmentComparisonCache - result-stack layout and cached selection/menu register allocation differ */
void statusMenuRefreshEquipmentComparisonCache(void)
{
    Result result; Menu *menu; s32 selected;
    menu=CURRENT; selected=(s8)menu->unk4;
    result.unk0=gameState.party[S[1].unk4];
    result.unk4=S[8].unk4+1; result.unk8=menu->unk44;
    menuBuildEquipmentItemList(&result);
    statusMenuLoadItemDetailCache(3,result.unk10[selected].unk6,(s8)(S[8].unk4+1));
    statusMenuLoadItemDetailCache(4,result.unk10[selected].unk6,(s8)(S[8].unk4+1));
}
void statusMenuSetHelpText(s32 value) { ((Config8 *)W(96)->unkBC)->value=value; }
/* NON_MATCHING: statusMenuGetSelectedEntryEnabled - signed-byte result is exact; epilogue instruction scheduling differs */
s8 statusMenuGetSelectedEntryEnabled(Result *result)
{
    s8 flag; Menu *menu=CURRENT;
    statusMenuQueryCurrentActionList(result);
    flag=result->unk10[menu->unk4].unk0; return flag;
}
/* NON_MATCHING: statusMenuQueryCurrentActionList - scope/index live ranges and five-way query branch layout differ */
Menu *statusMenuQueryCurrentActionList(Result *result)
{
    Menu *menu; s32 scope,index;
    s8 actor=gameState.party[S[1].unk4];
    /* The caller selects 0..3; the reference has no default initialization. */
    switch(S[3].unk4) {
    case 0: index=7; scope=0; break;
    case 1: index=5; scope=1; break;
    case 2: index=10; scope=2; break;
    case 3: index=8; scope=3; break;
    }
    menu=&S[index]; result->unk0=actor; result->unk4=menu->unk14;
    result->unk8=menu->unk44; QUERY(result,scope);
    return menu;
}
#define WORK_FOR_SCAN(task) ((Widget *)(task)->unk24)
/* NON_MATCHING: statusMenuFinishAnimationsAndHideWidgets - two independent 157-task traversals use different cursor registers */
void statusMenuFinishAnimationsAndHideWidgets(void)
{
    s32 i; UnkTask *task; UnkTask **cursor=C.tasks;
    for(i=0;i<157;i++) if((task=cursor[i])!=0) animationFinishImmediately(&WORK_FOR_SCAN(task)->unk8);
    for(i=0;i<157;i++) if((task=cursor[i])!=0) WORK_FOR_SCAN(task)->unk0=0;
}
/* NON_MATCHING: statusMenuGetCharacterActionMask - 36-entry search flag and return selection lower differently */
s32 statusMenuGetCharacterActionMask(s32 actor)
{
    CharacterRecord *person=&gameState.characters[actor]; s32 i,found=0;
    for(i=0;i<36;i++) if(characterHasLearnedSkill(person,(s8)i)) { found=1; break; }
    if(found==1) return 15;
    return 13;
}
/* NON_MATCHING: actorHasAnyLearnedSkill - 36-entry search loop/early return register allocation differs */
s32 actorHasAnyLearnedSkill(s32 actor)
{
    CharacterRecord *person=&gameState.characters[actor]; s32 i;
    for(i=0;i<36;i++) if(characterHasLearnedSkill(person,(s8)i)) return 1;
    return 0;
}
void statusMenuSetComparisonCharacter(s32 value)
{
    ((StatusMenuCharacterConfigView *)W(104)->unkBC)->characterIndex=value;
    ((StatusMenuCharacterConfigView *)W(105)->unkBC)->characterIndex=value;
}
/* NON_MATCHING: statusMenuSetStatPanelCharacter - fifteen ordered config-byte writes retain different address temporaries */
void statusMenuSetStatPanelCharacter(s32 value)
{
#define CONFIG_BYTE(index) do { Widget *widget=W(index); StatusMenuCharacterConfigView *config=widget->unkBC; config->characterIndex=(u8)value; } while(0)
    CONFIG_BYTE(35); CONFIG_BYTE(36); CONFIG_BYTE(37); CONFIG_BYTE(38);
    CONFIG_BYTE(39); CONFIG_BYTE(40); CONFIG_BYTE(41); CONFIG_BYTE(42); CONFIG_BYTE(43);
    CONFIG_BYTE(44); CONFIG_BYTE(45); CONFIG_BYTE(46); CONFIG_BYTE(47); CONFIG_BYTE(48); CONFIG_BYTE(49);
#undef CONFIG_BYTE
}
void statusMenuFinishWidgetAnimations(void)
{
    s32 i; for(i=0;i<157;i++) if(C.tasks[i]) animationFinishImmediately(&W(i)->unk8);
}
s32 statusMenuHasActiveWidgetAnimation(void)
{
    s32 i; for(i=0;i<157;i++) if(C.tasks[i] && menuAnimIsActive(&W(i)->unk8)==1) return 1;
    return 0;
}
void statusMenuSetCurrentMenu(s32 index) { CURRENT=&S[index]; }
void statusMenuResetMenus(void)
{
    Menu *menu=S; s32 i;
    for(i=0;i<22;i++,menu++) {
        menu->unk0=0; menu->unk4=0; menu->unk8=0; menu->unkC=0; menu->unk10=0;
        menu->unk14=0; menu->unk18=0; menu->unk1C=0; menu->unk20=0;
        menu->unk34=0; menu->unk38=0; menu->unk3C=0; menu->unk40=0;
        menu->unk24=0; menu->unk28=0; menu->unk2C=0; menu->unk30=0;
        menu->unk44=0; menu->unk48=0; menu->unk4C=0; menu->unk50=0;
    }
}
void statusMenuSetControlFlags(Menu *menu,s32 flag0,s32 flag1,s32 flag2,s32 flag3,s32 flag4)
{
    if((s8)flag0==1) menu->unk0|=1; else menu->unk0&=~1;
    if((s8)flag1==1) menu->unk0|=2; else menu->unk0&=~2;
    if((s8)flag2==1) menu->unk0|=4; else menu->unk0&=~4;
    if((s8)flag3==1) menu->unk0|=8; else menu->unk0&=~8;
    if((s8)flag4==1) menu->unk0|=16; else menu->unk0&=~16;
}
void *fn_80195B34(void *value) { return value; }
/* NON_MATCHING: statusMenuLoadItemDetailCache - cache address reloads and actor-mask loop register liveness differ */
void statusMenuLoadItemDetailCache(s32 slot,s32 id,s32 category)
{
    s32 actor;
    lbl_803072E8[(s8)slot].equipmentCategory=category; lbl_803072E8[(s8)slot].itemCategory=itemGetCategory((s16)id);
    lbl_803072E8[(s8)slot].itemId=id; lbl_803072E8[(s8)slot].name=itemGetName((s16)id); lbl_803072E8[(s8)slot].equippableCharacters=0;
    for(actor=0;actor<6;actor++) if(itemGetEquipAvailability(actor,(s16)id)) lbl_803072E8[(s8)slot].equippableCharacters|=1U<<actor;
    lbl_803072E8[(s8)slot].effect16=(s16)itemGetEffectValue((s16)id,16);
    lbl_803072E8[(s8)slot].effect17=(s16)itemGetEffectValue((s16)id,17);
    lbl_803072E8[(s8)slot].effect1=(s16)itemGetEffectValue((s16)id,1);
    lbl_803072E8[(s8)slot].effect18=(s16)itemGetEffectValue((s16)id,18);
    lbl_803072E8[(s8)slot].effect19=(s16)itemGetEffectValue((s16)id,19);
    lbl_803072E8[(s8)slot].effect20=(s16)itemGetEffectValue((s16)id,20);
    lbl_803072E8[(s8)slot].effect4=(s16)itemGetEffectValue((s16)id,4);
}
s32 statusMenuGetListPageCount(s32 actor,s32 category,s32 scope,s32 page)
{
    Result result; s32 count=1; s32 selectedScope=(s8)scope;
    result.unk0=(s8)actor; result.unk4=(s8)category; result.unk8=page;
    QUERY(&result,selectedScope); if(result.unk4!=-1) count=result.unk9;
    return count;
}
/* NON_MATCHING: statusMenuCountListPageEntries - six contiguous row-label tests unroll with different temporaries */
s32 statusMenuCountListPageEntries(s32 actor,s32 category,s32 scope,s32 page)
{
    Result result; s32 count=0; StatusMenuListRow *row;
    result.unk0=(s8)actor; result.unk4=(s8)category; result.unk8=page;
    QUERY(&result,scope);
    if(result.unk4!=-1) { row=result.unk10; while(count<6) { if(!row->unk10) break; count++; row++; } }
    return count;
}
void statusMenuQueryListPage(Result *result,s32 actor,s32 category,s32 page,s32 scope)
{
    s32 selectedScope=(s8)scope;
    result->unk0=(s8)actor; result->unk4=category; result->unk8=page; QUERY(result,selectedScope);
}
void statusMenuUpdate(void)
{
    statusMenuDrawBackgroundAndCounters(); statusMenuStateHandlers[lbl_80347110]();
    if(lbl_8034713C) {
        padRumbleUpdate(lbl_80347140,&lbl_80347134);
        if(--lbl_8034713C<=0) padRumbleStop(lbl_80347140);
    }
}
void statusMenuRequestClose(void) { lbl_803473EC=1; }

/* Repeated lookups are intentional: the reference does not retain a sprite
 * across a lookup or draw call. */
#define LOOK(resource,id) spriteImageArchiveGetImage(resource,id)
#define DRAW(id,z,alpha) spriteDrawFieldImageTilesWithState(LOOK(lbl_803470EC,id),0,0,z,0.0f,1.0f,alpha)
#define SHADOW(id,alpha) do { \
    Sprite *sprite; \
    LOOK(lbl_803470EC,id)->unk4->unk14=0xFF201008; DRAW(id,-10199.85f,alpha); \
    LOOK(lbl_803470EC,id)->unk4->unk14=0xFFC8C8C8; \
    sprite=LOOK(lbl_803470EC,id); sprite->unk14+=1.0f; \
    sprite=LOOK(lbl_803470EC,id); sprite->unk18+=1.0f; \
    DRAW(id,-10199.8f,alpha); \
    sprite=LOOK(lbl_803470EC,id); sprite->unk14-=1.0f; \
    sprite=LOOK(lbl_803470EC,id); sprite->unk18-=1.0f; \
} while(0)
/* NON_MATCHING: statusMenuDrawBackgroundAndCounters - tile/draw loop scheduling and native literal placement differ */
void statusMenuDrawBackgroundAndCounters(void)
{
    s32 currency,playSeconds,playMinutes,x,y; s16 hours; s8 minuteWithinHour;
    Sprite *sprite; UnkTask *task; Menu *menu; f32 position;
    for(x=0;x<10;x++) for(y=0;y<8;y++) {
        position=(f32)(x*64); LOOK(lbl_803470E8,0)->unk14=position;
        position=(f32)(y*64); LOOK(lbl_803470E8,0)->unk18=position;
        spriteDrawImageQuadsWithStateDefaultTexture(LOOK(lbl_803470E8,0),0,0,0,-10500.0f,0.0f,1.0f,1.0f);
    }
    spriteDrawImageQuadsWithStateDefaultTexture(LOOK(lbl_803470F0,0),0,1,1,-10399.95f,0.0f,1.0f,1.0f);
    spriteDrawFieldImageTilesWithState(LOOK(lbl_803470EC,0),0,0,-10399.9f,0.0f,1.0f,1.0f);
    spriteDrawFieldImageTilesWithState(LOOK(lbl_803470EC,1),0,0,-10399.9f,0.0f,1.0f,1.0f);
    spriteDrawFieldImageTilesWithState(LOOK(lbl_803470EC,2),0,0,-10399.9f,0.0f,1.0f,1.0f);
    spriteDrawFieldImageTilesWithState(LOOK(lbl_803470EC,3),0,0,-10300.0f,0.0f,1.0f,1.0f);
    spriteDrawFieldImageTilesWithState(LOOK(lbl_803470F4,15),0,0,-10199.9f,0.0f,1.0f,1.0f);
    SHADOW(14,1.0f); SHADOW(17,1.0f);
    lbl_80347118=0.06666667f*(f32)(s8)lbl_803467C9+lbl_80347118;
    if(lbl_80347118<0.0f || 1.0f<lbl_80347118) {
        lbl_803467C9=-lbl_803467C9;
        lbl_80347118=0.06666667f*(f32)(s8)lbl_803467C9+lbl_80347118;
    }
    SHADOW(16,lbl_80347118);
    LOOK(lbl_803470EC,15)->unk4->unk14=0xFF201008;
    LOOK(lbl_803470EC,15)->unk4->unk48=0xFF201008;
    DRAW(15,-10199.85f,1.0f);
    LOOK(lbl_803470EC,15)->unk4->unk14=0xFFC8C8C8;
    LOOK(lbl_803470EC,15)->unk4->unk48=0xFFC8C8C8;
    sprite=LOOK(lbl_803470EC,15); sprite->unk14+=1.0f;
    sprite=LOOK(lbl_803470EC,15); sprite->unk18+=1.0f;
    DRAW(15,-10199.8f,1.0f);
    sprite=LOOK(lbl_803470EC,15); sprite->unk14-=1.0f;
    sprite=LOOK(lbl_803470EC,15); sprite->unk18-=1.0f;
    currency=gameState.money; playSeconds=mainGetPlayTimeSeconds();
    if(playSeconds>3599999) playSeconds=3599999;
    playMinutes=playSeconds/60; hours=playMinutes/60; minuteWithinHour=playMinutes%60;
    statusMenuDrawSignedNumber(currency,0xFF201008,1,531.0f,386.0f,-10199.85f);
    statusMenuDrawSignedNumber(currency,0xFFC8C8C8,1,530.0f,385.0f,-10199.8f);
    statusMenuDrawSignedNumber(minuteWithinHour,0xFF201008,1,439.0f,411.0f,-10199.85f);
    statusMenuDrawSignedNumber(minuteWithinHour,0xFFC8C8C8,1,438.0f,410.0f,-10199.8f);
    if(minuteWithinHour<10) {
        statusMenuDrawSignedNumber(0,0xFF201008,1,425.0f,411.0f,-10199.85f);
        statusMenuDrawSignedNumber(0,0xFFC8C8C8,1,424.0f,410.0f,-10199.8f);
    }
    statusMenuDrawSignedNumber(hours,0xFF201008,1,404.0f,411.0f,-10199.85f);
    statusMenuDrawSignedNumber(hours,0xFFC8C8C8,1,403.0f,410.0f,-10199.8f);
    statusMenuDrawSignedNumber(lbl_8030B4D4.unk2D0,0xFF201008,1,589.0f,411.0f,-10199.85f);
    statusMenuDrawSignedNumber(lbl_8030B4D4.unk2D0,0xFFC8C8C8,1,588.0f,410.0f,-10199.8f);
    CURRENT->unk74=CURRENT->unk74+(f32)(s8)lbl_803467C8/15.0f;
    task=lbl_8034710C; menu=((StatusMenuParentWork *)task->unk24)->unk0;
    if(menu->unk74<0.0f || 1.0f<menu->unk74) {
        lbl_803467C8=-lbl_803467C8;
        menu=((StatusMenuParentWork *)task->unk24)->unk0;
        menu->unk74=menu->unk74+(f32)(s8)lbl_803467C8/15.0f;
    }
    C.unk358=1.0f; C.unk354=1.0f; C.unk350=1.0f; C.unk34C=1.0f;
}

void statusMenuRequestWidgetShutdown(void)
{
    s32 i; for(i=0;i<157;i++) if(C.tasks[i]) C.tasks[i]->unk19[0]=100;
}
/* NON_MATCHING: statusMenuCreateWidgets - mode-gated factory sequence uses a different signed-mode branch layout */
void statusMenuCreateWidgets(void)
{
    s32 i,mode;
    for(i=0;i<157;i++) C.tasks[i]=0;
    statusMenuCreatePartyMemberWidgets(); statusMenuCreatePartyStatGrid(); fn_80198CF4(); fn_80198B80(); fn_80198E90();
    fn_80198A0C(); statusMenuCreateCharacterComparisonPanels(0); statusMenuCreateTextCountLabels(); statusMenuCreateCompanionDetailWidgets(); statusMenuCreateCharacterStatPanels(0);
    statusMenuCreateRankLabel(); statusMenuCreateEquippedItemDetails(0); statusMenuCreateEquipmentComparisonDetails(0); statusMenuCreateIconSelector();
    mode=lbl_80310A1C.unk6;
    if(mode!=12 && !(mode>=0 && mode<=4) && gameState.party[0]==0) { statusMenuCreateShipOverviewPanel(); fn_8019936C(); statusMenuCreateShipStatAndComparisonPanels(); statusMenuCreateShipEquipmentSlotPanels(); }
    statusMenuCreateInventoryListWidgets(0); statusMenuCreateScope1ListWidgets(0); statusMenuCreateScope2ListWidgets(0); statusMenuCreateEquipmentListWidgets(0);
    mode=lbl_80310A1C.unk6;
    if(mode!=12 && !(mode>=0 && mode<=4) && gameState.party[0]==0) statusMenuCreateScope4ListWidgets(0);
    statusMenuCreateSelectionCursor(97); statusMenuCreateSelectionCursor(98); statusMenuCreateSelectionCursor(100); statusMenuCreateSelectionCursor(99);
    statusMenuCreateSelectionCursor(101); statusMenuCreateSelectionCursor(102); statusMenuCreateSelectionCursor(103);
    statusMenuCreateCrewComparisonWidgets(); statusMenuCreateEmptyGridWidget(); fn_8019844C(); fn_80198118(); statusMenuCreateOptionWidgets(); statusMenuCreateHelpTextWidget();
}

#define WORK(task) ((Widget *)(task)->unk24)
#define MAKE(callback,size) do { \
    task=taskCreateAfterCurrent(lbl_8034710C,callback); \
    task->unk24=fn_801E1C7C(sizeof(Widget)); widget=WORK(task); \
    widget->unk0=0; widget->unkBC=fn_801E1C7C(size); \
} while(0)
/* These four factories reload the task work after the config allocation. */
#define MAKE_FRESH(callback,size) do { \
    task=taskCreateAfterCurrent(lbl_8034710C,callback); \
    task->unk24=fn_801E1C7C(sizeof(Widget)); WORK(task)->unk0=0; \
    config=fn_801E1C7C(size); WORK(task)->unkBC=config; \
} while(0)
/* This initializes only the members written by the original factories. */
#define INITIALIZE(w,x,y,flag,scale) do { \
    (w)->unk8.unkC=(x); (w)->unk8.unk10=(y); \
    (w)->unk8.unk4=(x); (w)->unk8.unk8=(y); \
    (w)->unk8.unk24=0.0f; (w)->unk8.unk28=0.0f; \
    (w)->unk8.unk2C=0.0f; (w)->unk8.unk30=0.0f; \
    (w)->unk8.unk14=0.0f; (w)->unk8.unk18=0.0f; \
    (w)->unk8.unk1C=0.0f; (w)->unk8.unk20=0.0f; \
    (w)->unk8.unk42=0; (w)->unk8.unk46=0; (w)->unk8.unk44=0; \
    (w)->unk8.unk40=(flag); (w)->unk8.unk34=(scale); \
    (w)->unk8.unk38=1.0f; (w)->unk8.unk3C=0; (w)->unk8.unk41=0; \
} while(0)
#define BIND(slot) do { context->tasks[slot]=task; WORK(task)->unk4=(slot); } while(0)
#define LABEL_INIT(selector,kind) do { \
    Label *label=widget->unkBC; label->primaryText=0; label->secondaryText=0; \
    label->primaryValue=0; label->secondaryValue=-1; label->labelSelector=(selector); label->labelKind=(kind); \
} while(0)
/* NON_MATCHING: statusMenuCreateRankLabel - kind-3 label allocation/root setup uses different live registers */
void statusMenuCreateRankLabel(void)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C;
    MAKE(statusMenuDetailLabelTask,0x1C); LABEL_INIT(0,3);
    statusMenuInitDetailLabelSprites(&widget->unk74,3);
    INITIALIZE(widget,0.0f,0.0f,0,1.0f); BIND(50);
}
/* NON_MATCHING: statusMenuCreateCompanionDetailWidgets - two widget/config allocations and captured second config schedule differently */
void statusMenuCreateCompanionDetailWidgets(void)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; void *config;
    MAKE(statusMenuDetailLabelTask,0x1C); LABEL_INIT(0,2);
    statusMenuInitDetailLabelSprites(&widget->unk74,2);
    INITIALIZE(widget,0.0f,0.0f,1,1.0f); BIND(149);
    MAKE(statusMenuEquipmentDetailTask,0xC); config=widget->unkBC;
    statusMenuInitEquipmentDetailSprites(&widget->unk74,1.0f);
    statusMenuLoadItemDetailCache(5,gameState.characters[0].weaponId,1);
    statusMenuInitEquipmentDetailConfig(config,0,5,1,0.8f);
    INITIALIZE(widget,0.0f,128.0f,1,1.0f); BIND(150);
}
/* NON_MATCHING: statusMenuCreateTextCountLabels - two kind-0 label tasks use indexed binding instead of original cursor liveness */
void statusMenuCreateTextCountLabels(void)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i;
    i=0; do {
        MAKE(statusMenuDetailLabelTask,0x1C); LABEL_INIT(i,0);
        statusMenuInitDetailLabelSprites(&widget->unk74,0);
        INITIALIZE(widget,0.0f,0.0f,1,1.0f); BIND(106+i);
    } while(++i<2);
}
/* NON_MATCHING: statusMenuCreateCharacterComparisonPanels - two B4 configs and signed actor/selector loop registers differ */
void statusMenuCreateCharacterComparisonPanels(s32 actor)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i;
    i=0; do {
        MAKE(statusMenuCharacterPanelTask,0xB4);
        statusMenuRefreshCharacterPanelConfig(widget->unkBC,(s8)actor,0,0,(s8)(i+2));
        statusMenuInitCharacterComparisonSprites(widget,0.0f);
        INITIALIZE(widget,0.0f,0.0f,0,1.0f); BIND(104+i);
    } while(++i<2);
}
/* NON_MATCHING: statusMenuCreateIconSelector - 400.0f pool reference remains after bounded search; externalizing its first use shifts later literal offsets */
void statusMenuCreateIconSelector(void)
{
    extern const f32 lbl_8034B4A0;
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; void *config;
    task=taskCreateAfterCurrent(lbl_8034710C,statusMenuWeaponElementSelectorTask);
    task->unk24=fn_801E1C7C(sizeof(Widget)); widget=WORK(task);
    widget->unk0=0; config=fn_801E1C7C(8); widget->unkBC=config;
    statusMenuInitWeaponElementSelector(config,CURRENT);
    statusMenuInitWeaponElementSelectorSprites(&widget->unk74);
    STATUS_MENU_WIDGETS_INITIALIZE_POOL(widget,lbl_8034B4A0,400.0f,0,1.0f,lbl_8034B4A0); BIND(95);
}
/* NON_MATCHING: statusMenuCreateHelpTextWidget - 256.0f pool offset differs; externalizing its first use shifts later literal offsets */
void statusMenuCreateHelpTextWidget(void)
{
    extern const f32 lbl_8034B4A0;
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C;
    MAKE(statusMenuHelpTextTask,8); statusMenuInitHelpTextSprites(&widget->unk74);
    STATUS_MENU_WIDGETS_INITIALIZE_POOL(widget,lbl_8034B4A0,256.0f,0,1.0f,lbl_8034B4A0); BIND(96);
    ((Config8 *)W(96)->unkBC)->value=0;
}
/* NON_MATCHING: statusMenuCreateCharacterStatPanels - three widget groups and skipped row slots use different loop/register layout */
void statusMenuCreateCharacterStatPanels(s32 actor)
{
    UnkTask *task; Widget *widget; s32 group,i,offset; f32 y;
    UnkTask **destination;
    for(group=0;group<3;group++) {
        destination=C.tasks; offset=0;
        for(i=0;i<6;i++,destination++,offset+=64) {
            switch(group) {
            case 0: if(i>=4) continue; break;
            case 1: if(i>=5) continue; break;
            }
            MAKE(statusMenuCharacterPanelTask,0xB4);
            statusMenuRefreshCharacterPanelConfig(widget->unkBC,actor,(s8)i,(s8)group,1);
            statusMenuInitCharacterDetailSprites(widget,(s8)group,(s8)i,1.0f);
            y=120.0f+(f32)offset;
            INITIALIZE(widget,320.0f,y,0,1.0f);
            switch(group) {
            case 0:
                if(i==3) {
                    widget->unk8.unkC=320.0f;
                    widget->unk8.unk10=120.0f+(f32)((i+2)*64);
                    widget->unk8.unk4=320.0f;
                    widget->unk8.unk8=120.0f+(f32)((i+2)*64);
                }
                destination[35]=task; WORK(task)->unk4=35+i; break;
            case 1:
                if(i==4) {
                    widget->unk8.unkC=320.0f;
                    widget->unk8.unk10=120.0f+(f32)((i+1)*64);
                    widget->unk8.unk4=320.0f;
                    widget->unk8.unk8=120.0f+(f32)((i+1)*64);
                }
                destination[39]=task; WORK(task)->unk4=39+i; break;
            case 2: destination[44]=task; WORK(task)->unk4=44+i; break;
            }
        }
    }
}
/* NON_MATCHING: statusMenuCreateEquipmentComparisonDetails - result query and two captured config/root branches schedule differently */
void statusMenuCreateEquipmentComparisonDetails(s32 actor)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i; Result result; void *config; Init *root;
    i=0; do {
        MAKE(statusMenuEquipmentDetailTask,0xC); config=widget->unkBC; root=&widget->unk74;
        result.unk0=(s8)actor; result.unk4=1; result.unk8=0; menuBuildEquipmentItemList(&result);
        if(i==0) {
            statusMenuInitEquipmentDetailSprites(root,1.0f);
            statusMenuLoadItemDetailCache(3,result.unk10[0].unk6,1);
            statusMenuInitEquipmentDetailConfig(config,0,3,1,1.0f);
        } else {
            statusMenuInitEquipmentAvailabilitySprites(root);
            statusMenuLoadItemDetailCache(4,result.unk10[0].unk6,1);
            statusMenuInitEquipmentDetailConfig(config,0,4,1,1.0f);
        }
        INITIALIZE(widget,0.0f,0.0f,0,1.0f); BIND(93+i);
    } while(++i<2);
}
/* NON_MATCHING: statusMenuCreateEquippedItemDetails - three equipment cases and captured config live ranges differ */
void statusMenuCreateEquippedItemDetails(s32 actor)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i; s16 equipped; void *config;
    CharacterRecord *person=&gameState.characters[(s8)actor];
    i=0; do {
        MAKE(statusMenuEquipmentDetailTask,0xC); config=widget->unkBC; statusMenuInitEquipmentDetailSprites(&widget->unk74,1.0f);
        switch(i) { case 0: equipped=person->weaponId; break; case 1: equipped=person->armorId; break; case 2: equipped=person->accessoryId; break; }
        statusMenuLoadItemDetailCache(3,equipped,(s8)(i+1));
        statusMenuInitEquipmentDetailConfig(config,(s8)i,3,(s8)(i+1),0.8f);
        INITIALIZE(widget,0.0f,128.0f+(f32)(i*88),1,1.0f); BIND(90+i);
    } while(++i<3);
}
/* NON_MATCHING: statusMenuCreateSelectionCursor - three callback choices retain different root/slot temporaries */
void statusMenuCreateSelectionCursor(s32 index)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s8 slot=index;
    if(slot==102) task=taskCreateAfterCurrent(lbl_8034710C,statusMenuCrewSelectionCursorTask);
    else if(slot==103) task=taskCreateAfterCurrent(lbl_8034710C,statusMenuSelectionCursorTask);
    else task=taskCreateAfterCurrent(lbl_8034710C,statusMenuListSelectionCursorTask); task->unk24=fn_801E1C7C(sizeof(Widget));
    widget=WORK(task); widget->unk0=0; widget->unkBC=0;
    if(slot==102) statusMenuInitCrewSelectionCursorSprites(&WORK(task)->unk74);
    else if(slot==103) statusMenuInitSelectionCursorSprites(&WORK(task)->unk74);
    else statusMenuInitListSelectionCursorSprites(&WORK(task)->unk74);
    INITIALIZE(widget,0.0f,0.0f,0,1.0f); BIND(slot);
}
/* NON_MATCHING: statusMenuCreateEquipmentListWidgets - seven scope-3 item rows use different slot cursor registers */
void statusMenuCreateEquipmentListWidgets(s32 actor)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i; void *config; Init *root;
    i=0; do {
        MAKE(statusMenuDisplayListTask,0x64); config=widget->unkBC;
        statusMenuInitDisplayList(config,actor,(s8)(i-1),3,0); root=&WORK(task)->unk74;
        if(i==0) statusMenuInitListHeaderSprites(root,0.0f);
        else statusMenuInitPlainListPageSprites(config,root,(s8)(i-1),-0.5f);
        INITIALIZE(widget,320.0f,200.0f,0,1.0f); BIND(65+i);
    } while(++i<7);
}
/* NON_MATCHING: statusMenuCreateScope2ListWidgets - scope-2 header/first-row/other-row setup has different live ranges */
void statusMenuCreateScope2ListWidgets(s32 actor)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i; void *config; Init *root;
    i=0; do {
        MAKE(statusMenuDisplayListTask,0x64); config=widget->unkBC;
        statusMenuInitDisplayList(config,(s8)actor,(s8)(i-1),2,0); root=&WORK(task)->unk74;
        if(i==0) statusMenuInitListHeaderSprites(root,0.0f);
        else if(i==1) statusMenuInitAbilityCategoryZeroSprites(config,root,(s8)actor,(s8)(i-1),-0.5f);
        else statusMenuInitAbilityCategoryOneSprites(config,root,(s8)(i-1),-0.5f);
        INITIALIZE(widget,320.0f,200.0f,0,1.0f); BIND(72+i);
    } while(++i<7);
}
/* NON_MATCHING: statusMenuCreateScope1ListWidgets - seven scope-1 item rows use different slot cursor registers */
void statusMenuCreateScope1ListWidgets(s32 actor)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i; void *config; Init *root;
    i=0; do {
        MAKE(statusMenuDisplayListTask,0x64); config=widget->unkBC;
        statusMenuInitDisplayList(config,actor,(s8)(i-1),1,0); root=&WORK(task)->unk74;
        if(i==0) statusMenuInitListHeaderSprites(root,0.0f);
        else statusMenuInitCategoryListSprites(config,root,(s8)(i-1),-0.5f);
        INITIALIZE(widget,320.0f,200.0f,0,1.0f); BIND(58+i);
    } while(++i<7);
}
/* NON_MATCHING: statusMenuCreateInventoryListWidgets - seven scope-0 item rows use different slot cursor registers */
void statusMenuCreateInventoryListWidgets(s32 actor)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i; void *config; Init *root;
    i=0; do {
        MAKE(statusMenuDisplayListTask,0x64); config=widget->unkBC;
        statusMenuInitDisplayList(config,actor,(s8)(i-1),0,0); root=&WORK(task)->unk74;
        if(i==0) statusMenuInitListHeaderSprites(root,0.0f);
        else statusMenuInitCategoryListSprites(config,root,(s8)(i-1),-0.5f);
        INITIALIZE(widget,320.0f,200.0f,0,1.0f); BIND(51+i);
    } while(++i<7);
}
/* NON_MATCHING: statusMenuCreateOptionWidgets - four selector configs retain different scale literal ordering */
void statusMenuCreateOptionWidgets(void)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i;
    i=0; do {
        MAKE(statusMenuOptionTask,4); statusMenuInitOptionConfig(widget->unkBC,(s8)i);
        statusMenuInitOptionSprites(&WORK(task)->unk74,(s8)i);
        INITIALIZE(widget,0.0f,264.0f,1,0.7f); BIND(145+i);
    } while(++i<4);
}

/* NON_MATCHING: fn_80198118 - sprite/aggregate/three-row factories use different loop live ranges */
void fn_80198118(void)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i,id,slot;
    i=0; do {
        switch(i) {
        case 0: id=14; slot=137; break;
        case 1: id=15; slot=138; break;
        case 2: id=16; slot=139; break;
        default: id=17; slot=140; break;
        }
        MAKE(statusMenuActionLabelTask,8); statusMenuInitActionLabelConfig(widget->unkBC,1,(s8)id,1.0f);
        statusMenuInitActionLabelSprites(&WORK(task)->unk74,(s8)id,1.0f);
        INITIALIZE(widget,0.0f,264.0f,1,0.7f); BIND(slot);
    } while(++i<4);
    MAKE(statusMenuProgressWidgetTask,8); statusMenuInitPairConfig(widget->unkBC,0,0);
    statusMenuInitCardProgressSprites(&WORK(task)->unk74);
    INITIALIZE(widget,0.0f,264.0f,0,1.0f); BIND(151);
    i=0; do {
        MAKE(statusMenuVmPanelTask,0xC); statusMenuInitVmPanelConfig(widget->unkBC,i);
        statusMenuInitVmPanelSprites(&WORK(task)->unk74,i);
        INITIALIZE(widget,0.0f,264.0f,0,1.0f); BIND(152+i);
    } while(++i<3);
}
/* NON_MATCHING: fn_8019844C - two sprite and four config factories retain different cursor registers */
void fn_8019844C(void)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i,id,slot; void *config;
    i=0; do {
        if(i==0) { id=12; slot=135; } else { id=13; slot=136; }
        MAKE(statusMenuActionLabelTask,8); statusMenuInitActionLabelConfig(widget->unkBC,1,(s8)id,1.0f);
        statusMenuInitActionLabelSprites(&WORK(task)->unk74,(s8)id,1.0f);
        INITIALIZE(widget,0.0f,264.0f,1,0.7f); BIND(slot);
    } while(++i<2);
    i=0; do {
        MAKE(statusMenuJournalPanelTask,0xC); config=widget->unkBC;
        statusMenuSetPanelEquipmentSlotWord(config,0); statusMenuSetJournalPanelKind(config,i); statusMenuSetPanelCrewId(config,0);
        statusMenuInitJournalPanelSpriteGroups(&WORK(task)->unk74);
        INITIALIZE(widget,0.0f,264.0f,1,0.7f); BIND(141+i);
    } while(++i<4);
}
/* NON_MATCHING: statusMenuCreateCrewComparisonWidgets - sprite pair and kind-1 label pair have different literal/live ranges */
void statusMenuCreateCrewComparisonWidgets(void)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i;
    i=0; do {
        MAKE(statusMenuShipPanelTask,0xC); statusMenuInitShipPanelConfig(widget->unkBC,(s8)(i+15),-1);
        statusMenuInitShipDetailSprites(&WORK(task)->unk74,i+15);
        INITIALIZE(widget,0.0f,0.0f,1,0.7f); BIND(131+i);
    } while(++i<2);
    i=0; do {
        MAKE(statusMenuDetailLabelTask,0x1C); LABEL_INIT(i,1);
        ((Label *)widget->unkBC)->crewIndex=i;
        statusMenuInitDetailLabelSprites(&widget->unk74,1);
        INITIALIZE(widget,0.0f,0.0f,1,0.7f); BIND(133+i);
    } while(++i<2);
}
/* NON_MATCHING: statusMenuCreateEmptyGridWidget - 22-word sentinel initialization and task binding schedule differently */
void statusMenuCreateEmptyGridWidget(void)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 values[22],i,*cursor;
    MAKE(statusMenuCrewAssignmentGridTask,0x64);
    cursor=values; i=11;
    do { cursor[0]=-1; cursor[1]=-1; cursor+=2; } while(--i);
    statusMenuCopyCrewAssignmentGrid(widget->unkBC,values); statusMenuInitCrewAssignmentGridSprites(&WORK(task)->unk74);
    INITIALIZE(widget,0.0f,0.0f,0,1.0f); BIND(130);
}
/* NON_MATCHING: fn_80198A0C - sprite-18/19 factory pair retains different loop registers */
void fn_80198A0C(void)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i,id,slot;
    i=0; do {
        if(i==0) { id=18; slot=155; } else { id=19; slot=156; }
        MAKE(statusMenuActionLabelTask,8); statusMenuInitActionLabelConfig(widget->unkBC,1,(s8)id,1.0f);
        statusMenuInitActionLabelSprites(&WORK(task)->unk74,(s8)id,1.0f);
        INITIALIZE(widget,0.0f,264.0f,1,0.7f); BIND(slot);
    } while(++i<2);
}
/* NON_MATCHING: fn_80198B80 - sprite-10/11 factory pair retains different slot registers */
void fn_80198B80(void)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i,id,slot;
    i=0; do {
        if(i==0) { id=10; slot=5; } else { id=11; slot=30; }
        MAKE(statusMenuActionLabelTask,8); statusMenuInitActionLabelConfig(widget->unkBC,1,(s8)id,1.0f);
        statusMenuInitActionLabelSprites(&WORK(task)->unk74,(s8)id,1.0f);
        INITIALIZE(widget,0.0f,264.0f,1,0.7f); BIND(slot);
    } while(++i<2);
}
/* NON_MATCHING: fn_80198CF4 - four actor/sprite rows use different conversion and slot registers */
void fn_80198CF4(void)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i;
    i=0; do {
        MAKE(statusMenuActionLabelTask,8); statusMenuInitActionLabelConfig(widget->unkBC,(s8)(i+1),(s8)(i+6),1.0f);
        statusMenuInitActionLabelSprites(&WORK(task)->unk74,(s8)(i+6),1.0f);
        INITIALIZE(widget,0.0f,200.0f+(f32)(i*64),1,0.7f); BIND(26+i);
    } while(++i<4);
}
/* NON_MATCHING: fn_80198E90 - four sprite rows use different conversion and slot registers */
void fn_80198E90(void)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i;
    i=0; do {
        MAKE(statusMenuActionLabelTask,8); statusMenuInitActionLabelConfig(widget->unkBC,(s8)(i+1),(s8)i,1.0f);
        statusMenuInitActionLabelSprites(&WORK(task)->unk74,(s8)i,1.0f);
        INITIALIZE(widget,0.0f,200.0f+(f32)(i*64),1,0.7f); BIND(31+i);
    } while(++i<4);
}
/* NON_MATCHING: statusMenuCreatePartyStatGrid - roster-by-five nested task grid has different cursor/live ranges */
void statusMenuCreatePartyStatGrid(void)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 row,column; u8 actor;
    for(row=0;row<C.partyCount;row++) {
        actor=gameState.party[row];
        for(column=0;column<5;column++) {
            MAKE(statusMenuCharacterPanelTask,0xB4);
            statusMenuRefreshCharacterPanelConfig(widget->unkBC,actor,(s8)row,(s8)column,0);
            statusMenuInitPartyStatGridSprites(widget,(s8)row,(s8)column,1.0f);
            INITIALIZE(widget,320.0f,(f32)(row*64),0,1.0f); BIND(6+row*5+column);
        }
    }
}
/* NON_MATCHING: statusMenuCreateScope4ListWidgets - seven scope-4 rows retain different loop/register allocation */
void statusMenuCreateScope4ListWidgets(s32 unused)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i; void *config; Init *root;
    i=0; do {
        MAKE(statusMenuDisplayListTask,0x64); config=widget->unkBC;
        statusMenuInitDisplayList(config,(s8)i,(s8)(i-1),4,0); root=&WORK(task)->unk74;
        if(i==0) statusMenuInitListHeaderSprites(root,0.0f);
        else statusMenuInitPlainListPageSprites(config,root,(s8)(i-1),-0.5f);
        INITIALIZE(widget,320.0f,200.0f,0,1.0f); BIND(79+i);
    } while(++i<7);
}
/* NON_MATCHING: fn_8019936C - two actor/sprite rows use different conversion and slot registers */
void fn_8019936C(void)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; s32 i;
    i=0; do {
        MAKE(statusMenuActionLabelTask,8); statusMenuInitActionLabelConfig(widget->unkBC,(s8)(i+1),(s8)(i+4),1.0f);
        statusMenuInitActionLabelSprites(&WORK(task)->unk74,(s8)(i+4),1.0f);
        INITIALIZE(widget,0.0f,200.0f+(f32)(i*64),1,0.7f); BIND(120+i);
    } while(++i<2);
}
/* NON_MATCHING: statusMenuCreateShipEquipmentSlotPanels - INITIALIZE's zero literal pool offset differs; instructions and registers match */
void statusMenuCreateShipEquipmentSlotPanels(void)
{
    extern const f32 lbl_8034B508; /* 256.0f in the original pool. */
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; void *config; s32 i;
    i=0; do {
        MAKE_FRESH(statusMenuShipPanelTask,0xC);
        statusMenuInitShipPanelConfig(config,5,(s8)i); statusMenuInitShipDetailSprites(&WORK(task)->unk74,5);
        widget=WORK(task); INITIALIZE(widget,0.0f,lbl_8034B508,1,0.7f); BIND(122+i);
    } while(++i<8);
}
void statusMenuCreateShipStatAndComparisonPanels(void)
{
    extern const f32 lbl_8034B4A0,lbl_8034B508;
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; void *config; Init *root; s32 i;
    i=0; do {
        MAKE_FRESH(statusMenuShipPanelTask,0xC); root=&WORK(task)->unk74;
        switch(i) {
        case 0: case 2: statusMenuInitShipPanelConfig(config,1,-1); statusMenuInitShipDetailSprites(root,3); break;
        case 1: case 3: statusMenuInitShipPanelConfig(config,2,-1); statusMenuInitShipDetailSprites(root,4); break;
        case 4: case 5: statusMenuInitShipPanelConfig(config,7,-1); statusMenuInitShipDetailSprites(root,7); break;
        case 6: case 7: statusMenuInitShipPanelConfig(config,8,-1); statusMenuInitShipDetailSprites(root,8); break;
        case 8: statusMenuInitShipPanelConfig(config,9,-1); statusMenuInitShipDetailSprites(root,9); break;
        case 9: statusMenuInitShipPanelConfig(config,10,-1); statusMenuInitShipDetailSprites(root,10); break;
        case 10: statusMenuInitShipPanelConfig(config,13,-1); statusMenuInitShipDetailSprites(root,13); break;
        case 11: statusMenuInitShipPanelConfig(config,14,-1); statusMenuInitShipDetailSprites(root,14); break;
        }
        widget=WORK(task);
        STATUS_MENU_WIDGETS_INITIALIZE_POOL(widget,lbl_8034B4A0,lbl_8034B508,0,1.0f,lbl_8034B4A0); BIND(108+i);
    } while(++i<12);
}
void statusMenuCreateShipOverviewPanel(void)
{
    extern const f32 lbl_8034B4A0,lbl_8034B508;
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; void *config;
    MAKE_FRESH(statusMenuShipPanelTask,0xC); statusMenuInitShipPanelConfig(config,0,-1);
    statusMenuInitShipOverviewSprites(&WORK(task)->unk74);
    widget=WORK(task);
    STATUS_MENU_WIDGETS_INITIALIZE_POOL(widget,lbl_8034B4A0,lbl_8034B508,1,0.7f,lbl_8034B4A0); BIND(4);
}
/* NON_MATCHING: statusMenuCreatePartyMemberWidgets - unsigned roster byte and reloaded task work use different loop registers */
void statusMenuCreatePartyMemberWidgets(void)
{
    Widget *widget; UnkTask *task; StatusMenuContext *context=&C; void *config; s32 i; u8 actor;
    for(i=0;i<C.partyCount;i++) {
        actor=gameState.party[i]; MAKE_FRESH(statusMenuPartyMemberTask,0x20);
        statusMenuInitPartyMemberConfig(config,actor,1.0f);
        statusMenuInitPartyMemberSprites(&WORK(task)->unk74,actor,(s8)i,1.0f);
        widget=WORK(task); INITIALIZE(widget,0.0f,(f32)(i*64),1,0.7f); BIND(i);
    }
}
/* NON_MATCHING: statusMenuBindPlayerAndShipContext - four context pointer/count stores use different address scheduling */
void statusMenuBindPlayerAndShipContext(void)
{
    StatusMenuDerivedStatsView *battle=&lbl_8030B4D4;
    GameState *player=&gameState; StatusMenuContext *context=&C;
    context->partyCount=battle->partyCount; context->party=player->party;
    context->ship=(u8 *)&player->ship; context->shipStats=battle->shipStats;
}
void statusMenuSetWidgetOpacity(Animation *animation,f32 value) { animation->unk34=value; }
void statusMenuSetWidgetFadeEnabled(Animation *animation,s32 value) { animation->unk40=value; }
void statusMenuSetWidgetPosition(Animation *animation,f32 x,f32 y) { animation->unk4=x; animation->unk8=y; }
void statusMenuSetWidgetTargetPosition(Animation *animation,f32 x,f32 y) { animation->unkC=x; animation->unk10=y; }

/* NON_MATCHING: statusMenuDrawWidgetFrame - typed root traversal and fused depth expressions schedule differently */
void statusMenuDrawWidgetFrame(Widget *widget)
{
    Init *root=&widget->unk74; Animation *animation=&widget->unk8;
    Display display; s32 i; f32 opacity=animation->unk34;
    drawStateInitDefault(&display); display.attributeOrMask|=root->unkC;
    if(root->unk8==1) { display.sourceBlend=8; display.destinationBlend=10; }
    drawStatePush(&display);
    if(root->unk44) {
        root->unk44->unk14=animation->unk2C;
        root->unk44->unk18=animation->unk30;
        spriteDrawImageQuadsDefaultTexture(root->unk44,root->unkC,root->unk8,1,
            root->unk0-0.05f,root->unk4,opacity,root->unk18+root->unk1C);
    }
    for(i=0;i<root->unk34;i++) {
        root->unk2C[i]->unk14=animation->unk24+root->unk30[i].x;
        root->unk2C[i]->unk18=animation->unk28+root->unk30[i].y;
        spriteDrawImageQuadsDefaultTexture(root->unk2C[i],root->unkC,root->unk8,0,
            10.0f*(f32)i+root->unk0,root->unk4,opacity,root->unk18+root->unk1C);
    }
    for(i=0;i<root->unk28;i++) {
        root->unk20[i]->unk14=animation->unk24+root->unk24[i].x;
        root->unk20[i]->unk18=animation->unk28+root->unk24[i].y;
        spriteDrawImageQuadsDefaultTexture(root->unk20[i],root->unkC,root->unk8,1,
            10.0f*(f32)i+(10.0f*(f32)root->unk34+root->unk0),
            root->unk4,opacity,root->unk18+root->unk1C);
    }
    for(i=0;i<root->unk40;i++) {
        root->unk38[i]->unk14=animation->unk24+root->unk3C[i].x;
        root->unk38[i]->unk18=animation->unk28+root->unk3C[i].y;
        spriteDrawFieldImageTiles(root->unk38[i],root->unkC,root->unk8,
            10.0f*(f32)i+(10.0f*(f32)(root->unk34+root->unk28)+root->unk0),
            root->unk4,opacity,root->unk18+root->unk1C);
    }
    drawStatePop(0); gfxApplyDrawState();
}
void statusMenuUpdateWidgetAnimation(Animation *animation) { animationUpdate(animation); }
void widgetFreeBuffers(Widget *widget)
{
    if(widget->unkBC) memFree(widget->unkBC);
    if(widget->unk74.unk28>0) {
        widget->unk74.unk28=0; memFree(widget->unk74.unk20); memFree(widget->unk74.unk24);
    }
    if(widget->unk74.unk34>0) {
        widget->unk74.unk34=0; memFree(widget->unk74.unk2C); memFree(widget->unk74.unk30);
    }
    if(widget->unk74.unk40>0) {
        widget->unk74.unk40=0; memFree(widget->unk74.unk38); memFree(widget->unk74.unk3C);
    }
}
Sprite *spriteSetSlotInGroup(Init *root,s32 index,Sprite *sprite,s32 x,s32 y,s32 group)
{
    switch((s8)group) {
    case 0:
        root->unk20[(s8)index]=sprite;
        root->unk24[(s8)index].x=(f32)(s16)x; root->unk24[(s8)index].y=(f32)(s16)y;
        break;
    case 1:
        root->unk2C[(s8)index]=sprite;
        root->unk30[(s8)index].x=(f32)(s16)x; root->unk30[(s8)index].y=(f32)(s16)y;
        break;
    case 2:
        root->unk38[(s8)index]=sprite;
        root->unk3C[(s8)index].x=(f32)(s16)x; root->unk3C[(s8)index].y=(f32)(s16)y;
        break;
    }
    return sprite;
}
/* NON_MATCHING: initAllocSpriteGroupArrays - three signed-byte counts and six allocations have different live ranges */
void initAllocSpriteGroupArrays(Init *root,s32 group0Count,s32 group2Count,s32 group1Count)
{
    s32 count0=(s8)group0Count,count1=(s8)group1Count,count2=(s8)group2Count;
    root->unk28=count0;
    if(count0>0) { root->unk20=fn_801E1C7C(count0*sizeof(Sprite *)); root->unk24=fn_801E1C7C(count0*sizeof(StatusMenuSpritePosition)); }
    root->unk34=count1;
    if(count1>0) { root->unk2C=fn_801E1C7C(count1*sizeof(Sprite *)); root->unk30=fn_801E1C7C(count1*sizeof(StatusMenuSpritePosition)); }
    root->unk40=count2;
    if(count2>0) { root->unk38=fn_801E1C7C(count2*sizeof(Sprite *)); root->unk3C=fn_801E1C7C(count2*sizeof(StatusMenuSpritePosition)); }
}
/* slw ignores bits above bit 5 and yields zero when bit 5 is set. */
#define BIT(index) (((u32)(index)&32)?0U:1U<<((u32)(index)&31))
/* NON_MATCHING: menuFindNextEnabledItem - explicit defined PPC shift-count normalization and wrap-scan layout differ */
s32 menuFindNextEnabledItem(u32 mask,s32 step,s32 start,s32 unused,s32 limit)
{
    s32 next,i; u32 bit;
    next=start+step;
    bit=BIT(next);
    if(mask&bit) return next;
    if(step>0) {
        i=start; while(i<limit) {
            next=start+step*(i-start+1); bit=BIT(next); if((mask&bit)!=0) return next;
            i++;
        }
        for(i=0;i<start;i++) if(mask&BIT(i*step)) return i;
    } else {
        i=start; while(i>0) {
            next=start+step*(start-i+1); bit=BIT(next); if((mask&bit)!=0) return next;
            i--;
        }
        for(i=limit;i>start;i--) if(mask&BIT(i)) return i;
    }
    return start;
}

/* NON_MATCHING: statusMenuDrawSignedNumber - decimal temporaries, merged tens branch and unused first draw argument differ */
void statusMenuDrawSignedNumber(s32 value,u32 color,s32 kind,f32 x,f32 y,f32 depth)
{
    Display display; s32 magnitude=value,digit7,digit6,digit5,digit4,digit3,digit2,digit1,digit0;
    s32 suppressLeadingZeros=1; s8 leftmostDigitPlace=-1; f32 savedTextPriority;
    drawStateInitDefault(&display); drawStatePush(&display);
    if(value<0) magnitude=(s32)(0U-(u32)value);
    magnitude=magnitude-(magnitude/1000000000)*1000000000;
    magnitude=magnitude-(magnitude/100000000)*100000000;
    digit7=magnitude/10000000; magnitude%=10000000;
    digit6=magnitude/1000000; magnitude%=1000000;
    digit5=magnitude/100000; magnitude%=100000;
    digit4=magnitude/10000; magnitude%=10000;
    digit3=magnitude/1000; magnitude%=1000;
    digit2=magnitude/100; magnitude%=100;
    digit1=magnitude/10; digit0=magnitude%10;
    if(digit7>0) { suppressLeadingZeros=0; drawDigitSprite(0,digit7,7,color,kind,x,y,depth); leftmostDigitPlace=7; }
#define DIGIT(digit,place) do { \
    if((digit)>0) { \
        suppressLeadingZeros=0; drawDigitSprite(0,digit,place,color,kind,x,y,depth); if(leftmostDigitPlace==-1) leftmostDigitPlace=place; \
    } else if(suppressLeadingZeros!=1) { \
        drawDigitSprite(0,digit,place,color,kind,x,y,depth); if(leftmostDigitPlace==-1) leftmostDigitPlace=place; \
    } \
} while(0)
    DIGIT(digit6,6); DIGIT(digit5,5); DIGIT(digit4,4); DIGIT(digit3,3); DIGIT(digit2,2);
#undef DIGIT
    if(digit1>0 || suppressLeadingZeros!=1) {
        drawDigitSprite(0,digit1,1,color,kind,x,y,depth); if(leftmostDigitPlace==-1) leftmostDigitPlace=1;
    }
    drawDigitSprite(0,digit0,0,color,kind,x,y,depth); if(leftmostDigitPlace==-1) leftmostDigitPlace=0;
    if(value<0) {
        savedTextPriority=textGetPriority(); textSetPriority(depth); textPushColor(); textSetColor(color);
        switch((s8)kind) {
        case 0: textQueueString((s32)(x+(f32)((s8)(leftmostDigitPlace+1)*-12)),(s32)(y-4.0f),statusMenuMinusSign); break;
        case 1: textQueueString((s32)(statusMenuWideMinusOffset[0]+(x+(f32)((s8)(leftmostDigitPlace+1)*-14))),(s32)(y-4.0f),statusMenuMinusSign); break;
        }
        textPopColor(1); textSetPriority(savedTextPriority);
    }
    drawStatePop(0); gfxApplyDrawState();
}
/* NON_MATCHING: drawDigitSprite - place register allocation differs after bounded permuter search and three manual probes; switch paths reviewed against the reference */
void drawDigitSprite(void *unused,s32 digit,s32 place,u32 color,s32 kind,f32 x,f32 y,f32 depth)
{
    extern const f32 lbl_8034B4A0;
    u32 previous; Sprite *sprite; s32 offset;
    switch((s8)kind) {
    case 0:
        sprite=statusMenuGetNarrowDigitSprite((s16)digit); offset=(s8)place*-12; sprite->unk14=x+(f32)offset;
        break;
    case 1:
        sprite=statusMenuGetWideDigitSprite((s16)digit); offset=(s8)place*-14; sprite->unk14=x+(f32)offset;
        break;
    default:
        sprite=statusMenuGetNarrowDigitSprite((s16)digit); offset=(s8)place*-12; sprite->unk14=x+(f32)offset;
        break;
    }
    sprite->unk18=y; previous=sprite->unk4->unk14; sprite->unk4->unk14=color;
    spriteDrawFieldImageTiles(sprite,0,0,depth,lbl_8034B4A0,1.0f,1.0f); sprite->unk4->unk14=previous;
}
Sprite *statusMenuGetWideDigitSprite(s32 digit)
{
    switch((s16)digit) {
    case 0: return LOOK(lbl_803470EC,4);
    case 1: return LOOK(lbl_803470EC,5);
    case 2: return LOOK(lbl_803470EC,6);
    case 3: return LOOK(lbl_803470EC,7);
    case 4: return LOOK(lbl_803470EC,8);
    case 5: return LOOK(lbl_803470EC,9);
    case 6: return LOOK(lbl_803470EC,10);
    case 7: return LOOK(lbl_803470EC,11);
    case 8: return LOOK(lbl_803470EC,12);
    case 9: return LOOK(lbl_803470EC,13);
    case -1: return LOOK(lbl_803470EC,4);
    default: return LOOK(lbl_803470EC,4);
    }
}
Sprite *statusMenuGetNarrowDigitSprite(s32 digit)
{
    switch((s16)digit) {
    case 0: return LOOK(lbl_803470F4,5);
    case 1: return LOOK(lbl_803470F4,6);
    case 2: return LOOK(lbl_803470F4,7);
    case 3: return LOOK(lbl_803470F4,8);
    case 4: return LOOK(lbl_803470F4,9);
    case 5: return LOOK(lbl_803470F4,10);
    case 6: return LOOK(lbl_803470F4,11);
    case 7: return LOOK(lbl_803470F4,12);
    case 8: return LOOK(lbl_803470F4,13);
    case 9: return LOOK(lbl_803470F4,14);
    case -1: return LOOK(lbl_803470F4,5);
    default: return LOOK(lbl_803470F4,5);
    }
}
void statusMenuInitPairConfig(Config8 *config,s32 mode,s32 value) { config->mode=mode; config->value=value; }
void statusMenuProgressWidgetTask(UnkTask *task)
{
    Animation *animation=&WORK(task)->unk8;
    if(lbl_803475D8) task->unk19[0]=255;
    switch(task->unk19[0]) {
    case 0: case 254: task->unk19[0]=1;
    case 1:
        statusMenuUpdateWidgetAnimation(animation); menuAnimUpdateEdgePoints(animation);
        if(WORK(task)->unk0==1) { statusMenuDrawWidgetFrame(WORK(task)); statusMenuDrawCardProgressGauge(WORK(task)); }
        break;
    case 100: task->unk19[0]=255; break;
    case 255: widgetFreeBuffers(WORK(task)); task->unk18|=0x40; break;
    }
}

const char statusMenuMinusSign[4]="-";
const f32 statusMenuWideMinusOffset[2]={2.0f,0.0f};

#pragma dont_inline reset
