#include "game/battle/b_command_menu_lifecycle.h"

/* UNIT_STATUS: Matching */

extern UnkTask *lbl_803472FC;
extern UnkTask *lbl_80347300;
extern UnkTask *lbl_80347304;
extern UnkTask *lbl_80347308;
extern UnkTask *lbl_8034730C;
extern UnkTask *lbl_80347310;
extern UnkTask *lbl_80347314;
extern UnkTask *lbl_80347318;
extern UnkTask *lbl_803475A8;

void bCommandMenuTask(UnkTask *task);

void bRequestCloseCommandMenuTask(UnkTask *task)
{
    if (task != 0) {
        task->unk19[0] = 7;
    }
}

void bRequestCloseAllCommandMenus(void)
{
    if (lbl_80347318 != 0) {
        lbl_80347318->unk19[0] = 7;
    }
    if (lbl_80347314 != 0) {
        lbl_80347314->unk19[0] = 7;
    }
    if (lbl_80347310 != 0) {
        lbl_80347310->unk19[0] = 7;
    }
    if (lbl_8034730C != 0) {
        lbl_8034730C->unk19[0] = 7;
    }
    if (lbl_80347308 != 0) {
        lbl_80347308->unk19[0] = 7;
    }
    if (lbl_80347304 != 0) {
        lbl_80347304->unk19[0] = 7;
    }
    if (lbl_80347300 != 0) {
        lbl_80347300->unk19[0] = 7;
    }
    if (lbl_803472FC != 0) {
        lbl_803472FC->unk19[0] = 7;
    }
}

void bCreateCommandMenu(void)
{
    UnkTask *task;

    task = taskCreateAfterCurrent(lbl_803475A8, bCommandMenuTask);
    lbl_80347318 = task;
    if (task == 0) {
        for (;;) {
        }
    }
    lbl_80347314 = 0;
    lbl_80347308 = 0;
    lbl_80347304 = 0;
    lbl_803472FC = 0;
    lbl_80347310 = 0;
    lbl_8034730C = 0;
    lbl_80347300 = 0;
}
