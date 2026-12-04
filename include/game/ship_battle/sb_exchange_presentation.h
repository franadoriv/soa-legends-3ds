#ifndef GAME_SHIP_BATTLE_SB_EXCHANGE_PRESENTATION_H
#define GAME_SHIP_BATTLE_SB_EXCHANGE_PRESENTATION_H

#include "game/ship_battle/sb_command_simulation.h"
#include "game/ship_battle/sb_scene.h"
#include "game/ship_battle/sb_ship_actors.h"

/* [V] Layouts, access widths and copy extents checked in 8015983C-8015C8F4.
 * [I] Original declarations and unnamed field meanings remain unknown. */
typedef struct sbExchangePhaseView {
    s32 phaseIndex,durationFrames,startFrame,firstCommandStartFrame,firstResultStartFrame,secondCommandStartFrame,secondResultStartFrame,initiativeRule,enemyShipId,enemyHitChance,enemyDamageScale,playerHitChance,playerDamageScale;
    u8 unk34[0x14]; s32 enemyCommandKind,enemyCommandMode,enemyCommandParameter,enemyCommandEnd;
} sbExchangePhaseView;
typedef struct sbActionNameBankSet {
    s32 enemyStatsIndices[4]; const char *magicActionNames[25],*statusActionNames[9],*focusActionNames[3];
} sbActionNameBankSet;
typedef struct sbItemActionNameMap { s8 magicItemActionKinds[20]; const char *fixedCommandNames[9]; } sbItemActionNameMap;
typedef struct sbWeaponNameView { char text[0x22]; } sbWeaponNameView;
typedef struct sbShipWeaponNamesView {
    u8 unk0[0x60]; sbWeaponNameView weaponNames[5]; u8 unk10A[2];
} sbShipWeaponNamesView;
typedef struct sbSpellNameView { char text[0x30]; } sbSpellNameView;
typedef struct sbActionNameView { char text[0x24]; } sbActionNameView;
typedef struct sbExchangeScriptStatusView {
    u8 unk0[0x109]; s8 actionPhase,specialWeaponPhase; u8 unk10B;
    s8 specialWeaponIndex,unk10D,unk10E,playerSpellId,enemySpellId,playerDamageHundreds,enemyDamageHundreds,statusActionId;
} sbExchangeScriptStatusView;
typedef struct sbExchangeDisplayFlagsView { u8 unk0[0x88]; u32 hudSuppressionFlags; u8 unk8C[0x5C]; u32 resultSkipFlags; } sbExchangeDisplayFlagsView;
typedef struct mldLinkedDrawWorkView mldLinkedDrawWorkView;
typedef s32 (*mldLinkedDrawCallback)(mldLinkedDrawWorkView *);
typedef struct mldLinkedDrawParentView {
    u32 unk0,unk4; mldLinkedDrawWorkView *actorWork; u8 unkC[0x254]; mldLinkedDrawCallback drawCallback;
} mldLinkedDrawParentView;
struct mldLinkedDrawWorkView {
    u8 unk0[0x17A]; u16 objectId; u8 unk17C[0x5C];
    mldLinkedDrawParentView *drawParent; u8 unk1DC[8]; sbShipActorControl *shipControl;
};
typedef struct sbRuleFileSceneKeyView { u32 unk0,sceneNumber; s8 sceneVariant; } sbRuleFileSceneKeyView;

#ifdef __MWERKS__
typedef char sbExchangePhaseViewSize[sizeof(sbExchangePhaseView)==0x58?1:-1];
typedef char sbActionNameBankSetSize[sizeof(sbActionNameBankSet)==0xA4?1:-1];
typedef char sbItemActionNameMapSize[sizeof(sbItemActionNameMap)==0x38?1:-1];
typedef char sbWeaponNameViewSize[sizeof(sbWeaponNameView)==0x22?1:-1];
typedef char sbShipWeaponNamesViewSize[sizeof(sbShipWeaponNamesView)==0x10C?1:-1];
typedef char mldLinkedDrawWorkViewSize[sizeof(mldLinkedDrawWorkView)==0x1E8?1:-1];
typedef char mldLinkedDrawParentViewSize[sizeof(mldLinkedDrawParentView)==0x264?1:-1];
#endif

void sbSetExchangeResultRows(s32,s32,sbCommandResultGroup *,s32);
s32 sbGetResultRowDisplayMode(s32,sbCommandResultGroup *,sbCommandResult *);
void centerStringInBuffer(s32,char *,char *);
const char *sbGetResultActionName(s32,sbCommandResult *);
void sbApplyTargetHpAndConditions(s32),sbApplyActingShipRecoveryAndBuffs(s32),sbRestoreActionSideStatusFlags(s32),sbHideAllShipStatusPanels(void),sbShowEnemyShipStatusPanels(void),sbUpdateExchangePresentation(void);
s32 sbGetMagicItemSpellId(u32),sbGetSpellActionKind(s32);
void sbBeginResultAnimations(sbShipActorControl *,sbCommandResultGroup *),sbBeginCommandAnimations(sbShipActorControl *,sbCommandResultGroup *);
void sbHandleExchangePhaseEvent(s32);
s32 sbStepExchangeTimeline(s32);
void sbPrepareExchangeResults(void);
s32 sbGetPhaseCommandMode(s32,s32),sbGetPhaseCommandKind(s32,s32);
void sbCopyScenePhasesToCommands(void),sbPrepareSceneCommands(void),sbFreeEnemyCommandRules(void),sbLoadEnemyCommandRules(void),sbFinalizeBattleResults(void),sbInitExchangeSimulation(void);
s32 mldDrawLinkedActorWithPoseOffset(mldLinkedDrawWorkView *),mldDrawAndStepLinkedActorSequenceMotion(mldLinkedDrawWorkView *),mldDrawAndStepLinkedActorMotion(mldLinkedDrawWorkView *),mldDrawLinkedActorMotion(mldLinkedDrawWorkView *),mldDrawAndStepLinkedActorSequence(mldLinkedDrawWorkView *),mldDrawLinkedActorStaticModel(mldLinkedDrawWorkView *);
void mldSetLinkedActorDrawMode(mldLinkedDrawWorkView *,s32);

#endif
