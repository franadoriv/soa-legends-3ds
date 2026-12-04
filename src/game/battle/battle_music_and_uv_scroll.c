#include "game/battle/battle_music_and_uv_scroll.h"
#include "game/memory.h"

extern battleMusicRosterSnapshot lbl_80309DCC;
extern battleMusicActorHpView *lbl_80309DE4[12];
extern bStageUvScrollStageView lbl_80309E5C;
extern s32 lbl_803472E8;
extern UnkTask *lbl_8034736C;
extern UnkTask *lbl_803475A8;

extern battleMusicEnemyHpView *battleGetEnemyTemplate(u8);
extern s32 battleIsSlotActive(s8);
extern s32 partyHpMeetsThresholds(void);
extern void sndStopHandle(u32);
extern s32 sndQueueMusicSequences(s32, s32, s32, s32, ...);
extern UnkTaskCallback bGetActorTaskCallback(s16);
extern s32 memAllocFilled(void **, u32, u8);

/* [V] The private snapshot covers twelve signed halfwords at 80302BD8. */
static battleMusicRosterSnapshot battleMusicInitialActorIds;

/* NON_MATCHING: battleDynamicMusicTask - pass 1: Snapshot-copy width, ratio-loop register allocation and branch layout differ after two source-shape attempts; all paths and variadic arguments reviewed against the full assembly. */
void battleDynamicMusicTask(UnkTask *task)
{
    s32 partyMaximumHp, partyCurrentHp;
    s32 maximumHp, currentHp;
    s32 enemyCurrentHp, enemyInitialMaximumHp;
    battleMusicActorHpView **actorCursor;
    s32 actorSlot;
    s16 enemyTemplateId;
    s16 *initialIdCursor;
    battleMusicActorHpView *actor;

    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        task->unk24 = fn_801E1C7C(4);
        battleMusicInitialActorIds = lbl_80309DCC;
        /* fallthrough */
    case 1:
        if (partyHpMeetsThresholds() != 0) {
            task->unk19[0] = 2;
            return;
        }
        task->unk19[0] = 3;
        return;
    case 3:
        actorCursor = lbl_80309DE4;
        partyMaximumHp = 0;
        partyCurrentHp = 0;
        for (actorSlot = 0; actorSlot < 4; actorSlot++) {
            actor = *actorCursor;
            if (actor != 0) {
                maximumHp = actor->maximumHp;
                currentHp = actor->currentHp;
                if ((f32)currentHp / (f32)maximumHp < 0.25f) return;
                partyMaximumHp += maximumHp;
                partyCurrentHp += currentHp;
            }
            actorCursor++;
        }
        if ((f32)partyCurrentHp / (f32)partyMaximumHp < 0.75) return;
        enemyInitialMaximumHp = 1;
        enemyCurrentHp = 0;
        initialIdCursor = &battleMusicInitialActorIds.actorIds[4];
        actorCursor = &lbl_80309DE4[4];
        for (actorSlot = 4; actorSlot <= 11; actorSlot++, actorCursor++, initialIdCursor++) {
            enemyTemplateId = *initialIdCursor;
            if (enemyTemplateId != -1 && enemyTemplateId >= 0x80) {
                enemyInitialMaximumHp += battleGetEnemyTemplate((u8)enemyTemplateId)->maximumHp;
                if (battleIsSlotActive((s8)actorSlot) != 0) enemyCurrentHp += (*actorCursor)->currentHp;
            }
        }
        /* The inverted >= keeps the unordered (NaN) path of cror/beq. */
        if (!((f32)enemyCurrentHp / (f32)enemyInitialMaximumHp >= 0.3)) {
            task->unk19[0] = 4;
            if (lbl_803472E8 == 1) {
                *(s32 *)task->unk24 = sndQueueMusicSequences(0, 5, 4, 14, 4, 8, 4, 9, 4, 10, 4, 11);
                return;
            }
            *(s32 *)task->unk24 = sndQueueMusicSequences(0, 3, 4, 11, 4, 6, 4, 7);
            return;
        }
        task->unk19[0] = 2;
        if (lbl_803472E8 != 1) {
            *(s32 *)task->unk24 = sndQueueMusicSequences(0, 5, 4, 10, 4, 0, 4, 1, 4, 2, 4, 3);
        }
        return;
    case 4:
        partyMaximumHp = 0;
        actorCursor = lbl_80309DE4;
        partyCurrentHp = 0;
        for (actorSlot = 0; actorSlot < 4; actorSlot++) {
            actor = *actorCursor;
            if (actor != 0) {
                maximumHp = actor->maximumHp;
                currentHp = actor->currentHp;
                if ((f32)currentHp / (f32)maximumHp < 0.25f) goto state4_low;
                partyMaximumHp += maximumHp;
                partyCurrentHp += currentHp;
            }
            actorCursor++;
        }
        if ((f32)partyCurrentHp / (f32)partyMaximumHp < 0.4) goto state4_low;
        enemyInitialMaximumHp = 1;
        enemyCurrentHp = 0;
        initialIdCursor = &battleMusicInitialActorIds.actorIds[4];
        actorCursor = &lbl_80309DE4[4];
        for (actorSlot = 4; actorSlot <= 11; actorSlot++, actorCursor++, initialIdCursor++) {
            enemyTemplateId = *initialIdCursor;
            if (enemyTemplateId != -1 && enemyTemplateId >= 0x80) {
                enemyInitialMaximumHp += battleGetEnemyTemplate((u8)enemyTemplateId)->maximumHp;
                if (battleIsSlotActive((s8)actorSlot) != 0) enemyCurrentHp += (*actorCursor)->currentHp;
            }
        }
        if ((f32)enemyCurrentHp / (f32)enemyInitialMaximumHp >= 0.5) goto state4_high;
        return;
state4_low:
        task->unk19[0] = 3;
        if (lbl_803472E8 == 1) {
            *(s32 *)task->unk24 = sndQueueMusicSequences(0, 9, 4, 13, 4, 0, 4, 1, 4, 2, 4, 3,
                                            4, 4, 4, 5, 4, 6, 4, 7);
            return;
        }
        *(s32 *)task->unk24 = sndQueueMusicSequences(0, 3, 4, 8, 4, 4, 4, 5);
        return;
state4_high:
        task->unk19[0] = 2;
        if (lbl_803472E8 == 1) {
            *(s32 *)task->unk24 = sndQueueMusicSequences(0, 9, 4, 13, 4, 0, 4, 1, 4, 2, 4, 3,
                                            4, 4, 4, 5, 4, 6, 4, 7);
            return;
        }
        *(s32 *)task->unk24 = sndQueueMusicSequences(0, 5, 4, 9, 4, 0, 4, 1, 4, 2, 4, 3);
        return;
    default:
        partyMaximumHp = 0;
        actorCursor = lbl_80309DE4;
        partyCurrentHp = 0;
        for (actorSlot = 0; actorSlot < 4; actorSlot++) {
            actor = *actorCursor;
            if (actor != 0) {
                maximumHp = actor->maximumHp;
                currentHp = actor->currentHp;
                if ((f32)currentHp / (f32)maximumHp < 0.25f) goto default_low;
                partyMaximumHp += maximumHp;
                partyCurrentHp += currentHp;
            }
            actorCursor++;
        }
        if ((f32)partyCurrentHp / (f32)partyMaximumHp < 0.4) goto default_low;
        enemyInitialMaximumHp = 1;
        enemyCurrentHp = 0;
        initialIdCursor = &battleMusicInitialActorIds.actorIds[4];
        actorCursor = &lbl_80309DE4[4];
        for (actorSlot = 4; actorSlot <= 11; actorSlot++, actorCursor++, initialIdCursor++) {
            enemyTemplateId = *initialIdCursor;
            if (enemyTemplateId != -1 && enemyTemplateId >= 0x80) {
                enemyInitialMaximumHp += battleGetEnemyTemplate((u8)enemyTemplateId)->maximumHp;
                if (battleIsSlotActive((s8)actorSlot) != 0) enemyCurrentHp += (*actorCursor)->currentHp;
            }
        }
        if ((f32)enemyCurrentHp / (f32)enemyInitialMaximumHp < 0.5) goto default_other_low;
        return;
default_low:
        task->unk19[0] = 3;
        if (lbl_803472E8 != 1) {
            *(s32 *)task->unk24 = sndQueueMusicSequences(0, 3, 4, 12, 4, 4, 4, 5);
        }
        return;
default_other_low:
        task->unk19[0] = 4;
        if (lbl_803472E8 == 1) {
            *(s32 *)task->unk24 = sndQueueMusicSequences(0, 5, 4, 14, 4, 8, 4, 9, 4, 10, 4, 11);
            return;
        }
        *(s32 *)task->unk24 = sndQueueMusicSequences(0, 3, 4, 13, 4, 6, 4, 7);
        return;
    case 255:
        sndStopHandle(1);
        task->unk18 |= 0x40;
        lbl_8034736C = 0;
        break;
    }
}

void battleStaticMusicTask(UnkTask *task)
{
    switch (task->unk19[0]) {
    case 0:
        task->unk24 = fn_801E1C7C(4);
        task->unk19[0] = 1;
        /* fallthrough */
    case 1:
        task->unk19[0] = 2;
        return;
    case 255:
        sndStopHandle(1);
        task->unk18 |= 0x40;
        lbl_8034736C = 0;
        return;
    }
}

/* NON_MATCHING: bStageCreateNodeUvScrollTask - pass 1: Record-base indexed load and index multiply schedule differently after direct-expression and explicit-index attempts; signed bounds, both strides and allocated work fields reviewed. */
void bStageCreateNodeUvScrollTask(bStageUvScrollCommand *command)
{
    UnkTask *task;
    bStageUvScrollWork *work;
    bStageUvScrollRequest *parameters;
    s32 modelIndex;
    u32 nodeIndex;

    parameters = command->parameters;
    if (parameters->modelIndex < lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelCount) {
        task = taskCreateAfterCurrent(lbl_803475A8, bGetActorTaskCallback(5));
        memAllocFilled(&task->unk24, 0x58, 0);
        modelIndex = parameters->modelIndex;
        nodeIndex = (u16)parameters->nodeIndex;
        work = task->unk24;
        work->node = bFindModelNodeByPreorderIndex(lbl_80309E5C.groups[lbl_80309E5C.groupIndex].models[modelIndex].node,
                               nodeIndex);
        memAllocFilled((void **)&work->scrollState, 8, 0);
        work->scrollState->scrollU = parameters->scrollU;
        work->scrollState->scrollV = parameters->scrollV;
    }
}
