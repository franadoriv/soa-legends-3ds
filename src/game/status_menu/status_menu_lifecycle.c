#include "game/status_menu/status_menu_lifecycle.h"
#include "game/system/game_state.h"
#ifdef PORT_GUEST
#include "port_first_person.h"
#endif

#pragma dont_inline on

typedef statusMenuEquipmentContextView Context;
typedef WshopPlayerView Player;
typedef WshopCharacterView Person;
typedef WshopShipView Ship;
typedef effFadeWipeRenderState RenderState;
typedef worldMapImageArchiveView Descriptor;

const char statusMenuArchivePath[]="/field/HrsBin_Status.mll";
u32 statusMenuSoundHandles[28];
mllArchive *statusMenuArchive;
UnkTask *statusMenuContentTaskHandle;
fioLoadHandle *statusMenuArchiveLoadHandle;
u32 statusMenuInitialLoadHandleStorage[2];

extern Context lbl_80306F88;
extern StatusMenuGameFlagsView lbl_80310B3C;
extern StatusMenuScenePartView lbl_80310A1C;
extern UnkTask *lbl_8034710C,*lbl_80347114;
extern s32 lbl_80347110,lbl_80347154;
extern s32 lbl_803473EC,lbl_80347508,lbl_803473E8,lbl_803473E4,lbl_803473E0;
extern s32 lbl_80347130,lbl_8034712C,lbl_8034713C,lbl_80347128,lbl_80347564;
extern s32 lbl_803475D8;
extern u32 lbl_8034714C[2];
extern Descriptor *lbl_803470E8,*lbl_803470EC,*lbl_803470F0,*lbl_803470F4;
extern mldContainer *lbl_80347618;

extern void statusMenuWidgetParentTask(UnkTask *);
extern void *fn_801E1C7C(u32);
extern void memFree(void *),spriteImageArchiveReleaseCache(Descriptor *),spriteImageArchiveInitFromBuffer(Descriptor *,void *);
extern void statusMenuSetCurrentMenu(s32),statusMenuBindPlayerAndShipContext(void),statusMenuResetMenus(void),statusMenuCreateWidgets(void);
extern void statusMenuUpdate(void),statusMenuRequestWidgetShutdown(void);
extern s32 statusMenuCanShowShipPanels(void);
extern void statusMenuRecalcShipStats(void),statusMenuInitSoundOptionFromSystem(void),statusMenuRefreshOptionSelections(void),statusMenuApplySoundOption(void);
extern void fadeStartOut(f32),fadeStartIn(f32);
extern s8 cameraGetActiveMode(void);
extern s32 mapGetRumbleControllerPort(void),padRumbleStop(s32);
extern void sndScaleAllSequenceVolumes(s32),sndStopHandle(u32),sndApplyStoredSeqVolumes(void);
extern void cameraSaveRenderCamera(void),cameraRequestHoldCurrentPose(void),cameraRestoreRenderCamera(void);
extern void statusMenuCreateModelSlotTask(void),statusMenuRequestModelSlotTaskStop(void),mainPausePlayTime(void),mainResumePlayTime(void);
extern void mldLoadFieldSprite00(void),mldReleaseFieldSprite00(void),gfxApplyDrawState(void),drawStatePop(s32);
extern void drawStateInitDefault(RenderState *);
extern s32 drawStatePush(RenderState *);
extern void texLoadTexList(mldFileTextureList *),texListRelease(mldFileTextureList *,s32);
extern void *fioTakeLoadedData(fioLoadHandle *),*fn_801E1584(void *,u32);
extern void *memCopy(void *,const void *,u32),*memset(void *,s32,u32);

#define BUTTONS (lbl_80311A60[lbl_80347154]->unk8)
#define SHIP_MODE ((lbl_80310A1C.scenePart==12 || (lbl_80310A1C.scenePart>=0 && lbl_80310A1C.scenePart<=4)) && gameState.party[0]==0)

/* NON_MATCHING: statusMenuContentTask - child-chain null test adds a pointer move */
void statusMenuContentTask(UnkTask *task)
{
    Person *character;
    s32 characterIndex;
    u32 state;
    if(lbl_803475D8!=0) task->unk19[0]=255;
    state=task->unk19[0];
    switch(state) {
    case 0: case 254:
        lbl_8034710C=taskCreateAfterParent(lbl_80347114,statusMenuWidgetParentTask);
        lbl_8034710C->unk24=fn_801E1C7C(4);
        task->unk19[0]=1;
        character=(Person *)(gameState.characters);
        for(characterIndex=0;characterIndex<6;characterIndex++,character++) if(character->currentMP>character->maximumMP) character->currentMP=character->maximumMP;
        break;
    case 1:
        lbl_80347110=1; statusMenuSetCurrentMenu(1); statusMenuBindPlayerAndShipContext(); statusMenuResetMenus();
        statusMenuCreateWidgets(); wshopResetButtonRepeat(); task->unk19[0]=2; break;
    case 2: statusMenuUpdate(); break;
    case 3:
        statusMenuRequestWidgetShutdown();
        if(lbl_8034710C!=0) {
            UnkTask *childTask=lbl_8034710C;
            for(;;) {
                childTask->unk19[0]=255;
                childTask=childTask->unk4;
                if(childTask==lbl_80347598) break;
            }
        }
        task->unk19[0]=255; break;
    case 255: task->unk18|=0x40; break;
    }
}

void statusMenuControllerTask(UnkTask *task)
{
    RenderState renderState;
    s32 soundIndex,rumbleResult;
    switch(task->unk19[0]) {
    case 0: case 254:
        statusMenuContentTaskHandle=0; task->unk19[0]=1; lbl_80347154=0; break;
    case 1:
        if(lbl_803473EC==1) break;
        if(lbl_80310B3C.flags84&0x80000000U) break;
        if((s8)cameraGetActiveMode()==12
#ifdef PORT_GUEST
           && !portFirstPersonWalks()
#endif
           ) break;
        if(lbl_80347508==1) break;
        if(lbl_803473E8!=1) break;
        if(!(BUTTONS&0x400)) break;
        fadeStartOut(3.0f); lbl_80347130=0; lbl_8034712C=0;
        rumbleResult=mapGetRumbleControllerPort();
        if(rumbleResult!=-1) {
            u32 controllerPort=rumbleResult;
            do { rumbleResult=padRumbleStop(controllerPort); } while(rumbleResult!=0 && rumbleResult!=-2);
        }
        sndScaleAllSequenceVolumes(-31);
        /* The final owned word is deliberately outside this 27-entry reset. */
        for(soundIndex=0;soundIndex<27;soundIndex++) statusMenuSoundHandles[soundIndex]=0;
        lbl_8034714C[0]=0; lbl_8034714C[1]=0;
        cameraSaveRenderCamera(); cameraRequestHoldCurrentPose();
        if(SHIP_MODE) statusMenuRemoveShipEquipmentFromInventory();
        taskSetPriorityLimit(task->unk14); lbl_803473E4=1; lbl_8034713C=0; statusMenuCreateModelSlotTask();
        statusMenuArchiveLoadHandle=mllRequestLoad(statusMenuArchivePath); mainPausePlayTime();
        if(statusMenuCanShowShipPanels()!=0) statusMenuRecalcShipStats();
        task->unk19[0]=3; break;
    case 3:
        if(lbl_80347508!=1 && mllIsLoadDone(statusMenuArchiveLoadHandle)==1) {
            fadeStartIn(3.0f); statusMenuInitLoadedAssets(); mldLoadFieldSprite00();
            statusMenuContentTaskHandle=taskCreateAfterParent(task,statusMenuContentTask);
            statusMenuContentTaskHandle->unk24=fn_801E1C7C(4);
            *(Context **)statusMenuContentTaskHandle->unk24=&lbl_80306F88;
            memset(&lbl_80306F88,0,sizeof(Context));
            lbl_80306F88.unk34C=1.0f; lbl_80306F88.unk350=1.0f;
            lbl_80306F88.unk354=1.0f; lbl_80306F88.pageArrowAlpha=1.0f;
            lbl_80347128=0; padRumbleStop(0); statusMenuInitSoundOptionFromSystem(); statusMenuRefreshOptionSelections();
            lbl_80347564=0; drawStateInitDefault(&renderState); drawStatePush(&renderState);
            task->unk19[0]=4;
        }
        cameraRequestHoldCurrentPose(); break;
    case 4:
        if(lbl_80347508!=1) task->unk19[0]=5;
        cameraRequestHoldCurrentPose(); break;
    case 5:
        if((lbl_803473EC==1 || (BUTTONS&0x400)) && lbl_803473E0==1) {
            fadeStartOut(3.0f); task->unk19[0]=6;
        }
        cameraRequestHoldCurrentPose(); break;
    case 6:
        if(lbl_80347508!=1) {
            statusMenuContentTaskHandle->unk19[0]=3; statusMenuContentTaskHandle=0;
            fadeStartIn(3.0f); task->unk19[0]=7;
            cameraRestoreRenderCamera(); cameraRequestHoldCurrentPose(); break;
        }
        cameraRequestHoldCurrentPose(); break;
    case 7:
        taskSetPriorityLimit(0x7FFFFFFF);
        for(soundIndex=0;soundIndex<27;soundIndex++) if(statusMenuSoundHandles[soundIndex]!=0) { sndStopHandle(statusMenuSoundHandles[soundIndex]); statusMenuSoundHandles[soundIndex]=0; }
        for(soundIndex=0;soundIndex<2;soundIndex++) if(lbl_8034714C[soundIndex]!=0) { sndStopHandle(lbl_8034714C[soundIndex]); lbl_8034714C[soundIndex]=0; }
        sndApplyStoredSeqVolumes(); lbl_803473EC=0; lbl_803473E4=0;
        mldReleaseFieldSprite00(); statusMenuReleaseAssets();
        if(SHIP_MODE) statusMenuAddShipEquipmentToInventory();
        mainResumePlayTime(); padRumbleStop(0); statusMenuApplySoundOption(); drawStatePop(0);
        gfxApplyDrawState(); statusMenuRequestModelSlotTaskStop(); task->unk19[0]=1; break;
    case 255:
        if(statusMenuContentTaskHandle!=0) taskRequestDestroy(statusMenuContentTaskHandle);
        task->unk18|=0x40; break;
    }
}

#define FREE_DESCRIPTOR(name) do { if(name!=0) { spriteImageArchiveReleaseCache(name); memFree(name); name=0; } } while(0)

void statusMenuReleaseAssets(void)
{
    FREE_DESCRIPTOR(lbl_803470E8);
    FREE_DESCRIPTOR(lbl_803470EC);
    FREE_DESCRIPTOR(lbl_803470F0);
    FREE_DESCRIPTOR(lbl_803470F4);
    if(lbl_80347618!=0) {
        texListRelease(lbl_80347618->records->textures,1);
        memFree(lbl_80347618); lbl_80347618=0;
    }
    if(statusMenuArchive!=0) { memFree(statusMenuArchive); statusMenuArchive=0; }
}

#define LOAD_DESCRIPTOR(name,index) do { \
    name=fn_801E1C7C(sizeof(Descriptor)); \
    spriteImageArchiveInitFromBuffer(name,mllGetEntryData(statusMenuArchive,index)); \
} while(0)

void statusMenuInitLoadedAssets(void)
{
    u32 archiveSize;
    mldContainer *textureModel;
    u32 modelSize;
    void *modelData;
    statusMenuArchive=fioTakeLoadedData(statusMenuArchiveLoadHandle);
    modelSize=mllGetEntrySize(statusMenuArchive,4);
    archiveSize=mllCalcTotalSize(statusMenuArchive);
    textureModel=fn_801E1C7C(modelSize);
    modelData=mllGetEntryData(statusMenuArchive,4);
    memCopy(textureModel,modelData,modelSize);
    statusMenuArchive=fn_801E1584(statusMenuArchive,archiveSize-modelSize);
    lbl_80347618=mldLoadTexturesAndRelocate(textureModel);
    texLoadTexList(lbl_80347618->records->textures);
    lbl_803470E8=fn_801E1C7C(sizeof(Descriptor));
    {
        void *spriteData=mllGetEntryData(statusMenuArchive,0);
        spriteImageArchiveInitFromBuffer(lbl_803470E8,spriteData);
    }
    LOAD_DESCRIPTOR(lbl_803470EC,1);
    LOAD_DESCRIPTOR(lbl_803470F0,2);
    LOAD_DESCRIPTOR(lbl_803470F4,3);
}

void statusMenuDestroyControllerTask(void)
{
    taskRequestDestroy(lbl_80347114); lbl_80347114=0;
}

void statusMenuCreateControllerTask(void)
{
    lbl_80347114=taskCreateAfterParent(lbl_8034759C,statusMenuControllerTask);
    lbl_80347114->unk24=fn_801E1C7C(4);
    lbl_803473E8=1; lbl_803473E0=1; lbl_803473E4=0;
    /* The initial handle points to the owned, initially zero two-word record. */
    statusMenuArchiveLoadHandle=(fioLoadHandle *)statusMenuInitialLoadHandleStorage;
}

void statusMenuRemoveShipEquipmentFromInventory(void)
{
    Ship *ship=(Ship *)(&gameState.ship);
    s32 slot;
    for(slot=0;slot<5;slot++) if(ship->cannons[slot]!=-1) itemRemoveFromInventory(ship->cannons[slot],1);
    for(slot=0;slot<3;slot++) if(ship->accessories[slot]!=-1) itemRemoveFromInventory(ship->accessories[slot],1);
}

void statusMenuAddShipEquipmentToInventory(void)
{
    Ship *ship=(Ship *)(&gameState.ship);
    s32 slot;
    for(slot=0;slot<5;slot++) if(ship->cannons[slot]!=-1) itemAddToInventory(ship->cannons[slot],1);
    for(slot=0;slot<3;slot++) if(ship->accessories[slot]!=-1) itemAddToInventory(ship->accessories[slot],1);
}

u32 statusMenuPlaySound(s32 soundIndex)
{
    statusMenuSoundHandles[soundIndex]=wshopPlaySound((s16)soundIndex);
    return statusMenuSoundHandles[soundIndex];
}

#pragma dont_inline reset

