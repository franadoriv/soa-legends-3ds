#include "game/save/treasure_save_menu.h"

extern s32 lbl_803475D8,lbl_80347508,lbl_803473C4;
extern u32 lbl_80310B3C[];
extern UnkTaskCallback lbl_802EBD30[];
extern s32 fldEnvUpdateActorVisibility(fldTreasureWork *),scptTskUpdateActor(fldTreasureWork *);
extern BOOL fldActorLoadTextures(fldTreasureWork *);
extern s32 scptTskInit(UnkTask *);
extern void actorSetMotionByIndex(u32,fldTreasureWork *,f32);
extern void actorDrawMotion(fldTreasureWork *),actorDrawStaticModel(fldTreasureWork *);
extern void scptTskReleaseActor(fldTreasureWork *),fldActorReleaseTaskResources(UnkTask *);
extern void memdrvReleaseResources(void),saveMenuReleaseSpriteResources(void),texReleaseScreenCapture(void),menuEndDrawing(void);
extern void saveMenuFreeLocationMap(UnkTask *),saveMenuDestroyWidgets(UnkTask *);

static inline BOOL reverseMotion(fldTreasureWork *actor)
{
    fldTreasureModelData *modelData=actor->modelData;
    BOOL isOpened=0;
    if (modelData!=0 && modelData->modelInfo!=0 && modelData->modelInfo->kind>=9) {
        s32 treasureIndex=modelData->modelInfo->treasureIndex;
        if (treasureIndex<0x180) {
            u32 openedFlagBit=(u32)treasureIndex+0x800U;
            if ((lbl_80310B3C[(openedFlagBit>>5)&0x7FFFFFF] & (1U<<(openedFlagBit&31)))!=0) isOpened=1;
        }
    }
    return isOpened;
}

/* NON_MATCHING: treasure - pass 1: inlined flag predicate and initialState dispatch allocate different registers. */
void treasure(UnkTask *task)
{
    fldTreasureWork *actor=task->unk24;
    u8 initialState;
    fldEnvUpdateActorVisibility(actor);
    switch (task->unk19[0]) {
    case 0: case 254:
        initialState=1;
        if (reverseMotion(actor)) { actorSetMotionByIndex(0,actor,-1.0f); initialState=3; }
        else actorSetMotionByIndex(0,actor,1.0f);
        actor->motionSpeed=0.0f;
        fldActorLoadTextures(actor);
        if (actor->motion==0) initialState=5;
        task->unk19[0]=initialState;
        scptTskInit(task);
        break;
    case 1:
        if (scptTskUpdateActor(actor)==0) {
            if (reverseMotion(actor)) {
                actorSetMotionByIndex(0,actor,-1.0f); actor->motionSpeed=0.0f; task->unk19[0]=3;
            }
            actorDrawMotion(actor);
        }
        break;
    case 3:
        if (scptTskUpdateActor(actor)==0) {
            if (!reverseMotion(actor)) { actor->motionFrame=0.0f; actor->motionSpeed=0.0f; task->unk19[0]=1; }
            actorDrawMotion(actor);
        }
        break;
    case 5:
        actorDrawStaticModel(actor); actor->flags+=0x100U; break;
    default:
        scptTskReleaseActor(actor); fldActorReleaseTaskResources(task); break;
    }
}

void saveMenuUpdate(UnkTask *task)
{
    if (lbl_803475D8!=0) task->unk19[0]=31;
    lbl_802EBD30[task->unk19[0]](task);
}

void saveMenuReleaseResources(UnkTask *task)
{
    saveMenuLifecycleWork *menu;
    memdrvReleaseResources(); saveMenuReleaseSpriteResources();
    menu=task->unk24;
    if (menu->operation==1) {
        if (menu->entryMode==0) texReleaseScreenCapture();
        menu=task->unk24;
        if (menu->loadResult==1) { lbl_803473C4=menu->loadResult; lbl_80310B3C[0x84/4]&=0x7FFFFFFFU; }
        else lbl_803473C4=2;
    } else { saveMenuFreeLocationMap(task); lbl_803473C4=1; menuEndDrawing(); }
    task->unk18|=0x40;
}

void saveMenuDestroyChildren(UnkTask *task)
{
    if (lbl_80347508==0) {
        saveMenuLifecycleWork *menu=task->unk24;
        if (menu->backgroundTask!=0) { menu->backgroundTask->unk18|=0x40; ((saveMenuLifecycleWork *)task->unk24)->backgroundTask=0; }
        saveMenuDestroyWidgets(task); task->unk19[0]=32;
    }
}
