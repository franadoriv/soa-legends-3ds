#include "game/field/fld_screen_transition.h"

extern s32 soundUpdateBattleEntryLoad(void);
extern s32 battleTransitionUpdate(s32 effectSelection);
extern void fogSetPendingEnabled(s8 value);
extern void drawStateInit(s32 mode, drawStateParams *state);
extern s32 drawStatePush(drawStateParams *state);
extern s32 drawStatePop(drawStateParams *state);
extern void fn_8028BB90(fldTransitionCamera *camera);
extern void cameraApplyView(fldTransitionCamera *camera);
extern s32 njPushMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern void njUnitMatrix(f32 (*matrix)[4]);
extern void njTranslate(f32 (*matrix)[4], f32 x, f32 y, f32 z);
extern void njScale(f32 (*matrix)[4], f32 x, f32 y, f32 z);
extern s32 fn_80299040(fldTransitionTextureList *textures);
extern void fn_80287B38(fldTransitionObject *object);
extern s32 njPopMatrixEx(void);
#ifdef PORT_GUEST
/* The screen's copy across the whole picture, as its pieces after it (port/host/ninja_fast.c, SOAL_NINJA_JOIN). */
extern void port_nj_join_begin(s32 screen);
extern void port_nj_join_flush(s32 end);
#endif

extern fldTransitionObject lbl_802F60B0;
extern fldTransitionCamera lbl_8030A318;
extern s32 lbl_80311AD4[11];
extern njScreenProjectionParams lbl_80345878;
extern s32 lbl_80346C50;
extern drawStateParams *lbl_803473F0;
extern s32 lbl_803473F8;
extern fldTransitionTextureList lbl_80347568;

drawStateParams fldScreenTransitionDrawState;
s32 lbl_80346C6C;
f32 lbl_80346C70[2];

s32 fldUpdateScreenTransition(s32 effectSelection)
{
    s32 result;
    /* Completion result, followed by the special-mode flag. */
    s32 soundStatus[2];
    s32 transitionComplete;

    switch (lbl_803473F8) {
    case 0:
        fn_8028BB90(&lbl_8030A318);
        drawStateInit(1, lbl_803473F0);
        lbl_803473F0->attributeOrMask |= 0x100;
        lbl_80346C70[0] = 1.0f;
        lbl_80346C6C = 0;
        lbl_803473F8 = 1;
        lbl_80346C50 = 0;
        /* fallthrough */
    case 1:
        drawStatePush(lbl_803473F0);
        cameraApplyView(&lbl_8030A318);
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        njUnitMatrix(0);
        njTranslate(0, 0.0f, 0.0f, -1.0f * lbl_80345878.projectionDistance);
        njScale(0, 0.9090909f, 1.0f, 1.0f);
        fn_80299040(&lbl_80347568);
#ifdef PORT_GUEST
        port_nj_join_begin(1);
#endif
        fn_80287B38(&lbl_802F60B0);
#ifdef PORT_GUEST
        port_nj_join_flush(1);
#endif
        njPopMatrixEx();
        drawStatePop(0);
        lbl_803473F8 = 2;
        break;
    case 2:
        transitionComplete = 0;
        soundStatus[1] = 0;
        result = lbl_80311AD4[6];
        if (result == 12 || result == 13) {
            soundStatus[1] = 1;
        }
        if (soundStatus[1] != 0) {
            soundStatus[0] = 1;
        } else {
            soundStatus[0] = soundUpdateBattleEntryLoad();
        }
        result = battleTransitionUpdate(effectSelection);
        if (soundStatus[0] != 0 && result != 0) {
            transitionComplete = 1;
        }
        return transitionComplete;
    }
    return 0;
}

/* [V] The caller at 80101D0C tests the forwarded result. The wrapper
 * preserves its signed effectSelection across fogSetPendingEnabled. */
s32 fldUpdateScreenTransitionWithoutFog(s32 effectSelection)
{
    fogSetPendingEnabled(0);
    return fldUpdateScreenTransition(effectSelection);
}

void fldInitScreenTransitionDrawState(void)
{
    lbl_803473F0 = &fldScreenTransitionDrawState;
}
