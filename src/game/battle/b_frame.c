/* UNIT_STATUS: Matching */
#include "game/battle/b_frame.h"
#include "game/battle/b_stage_scenery.h"
#include "game/battle/b_presentation.h"
#include "game/battle/b_actor_target_status.h"
#include "game/battle/b_get_mot_mat.h"

extern bFrameContextView lbl_8030A10C;
extern s32 lbl_8034733C;
extern void bLightInitRenderDefaults(void), bSceneControlInit(void), cameraInitDefaults(void);
extern void memFree(void *);

void bInitSceneryAndLighting(void)
{
    bStageLoadScenery();
    bLightInitRenderDefaults();
}

void bUpdateFrame(void)
{
    bCallbackNode *node;
    if (lbl_8030A10C.flags & 0x800) lbl_8030A10C.flags &= ~0x800;
    lbl_8030A10C.flags &= ~0x200;
    switch (lbl_8034733C) {
    case 3: bActorRefreshAllTargetStatusFlags(); break;
    case 2: bActorClearAbsentStatusIcons(); break;
    }
    bCameraUpdateActiveView();
    taskUpdateAll();
    node = lbl_8030A10C.postTaskCallbacks;
    while (node != 0) {
        node->callback(node->userData);
        node = node->next;
    }
    node = lbl_8030A10C.postTaskCallbacks;
    while (node != 0) {
        bCallbackNode *released = node;
        node = node->next;
        memFree(released);
    }
    lbl_8030A10C.postTaskCallbacks = 0;
    bFlushDrawCallbacks();
}

void bInitSceneRendering(void)
{
    cameraInitDefaults();
    bCameraCreateDefault();
    bSceneControlInit();
    bInitGetMotMat();
}
