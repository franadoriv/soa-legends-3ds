#ifndef GAME_FIELD_FLD_PAUSE_MENU_H
#define GAME_FIELD_FLD_PAUSE_MENU_H

#include "game/task.h"

/* [V] Field widths, three paired positions and the 0x44 allocation checked
 * in 800D7B28-800D8584. [I] Original declarations remain unknown. */
typedef struct fldPauseMenuOffset { f32 x, y; } fldPauseMenuOffset;
typedef struct fldPauseMenuWork {
    s16 selectionIndex, enabledOptionCount;
    s32 chosenOption;
    f32 alpha;
    s16 optionEnabled[3];
    u8 unk12[2];
    fldPauseMenuOffset panelOffsets[3], shadowOffsets[3];
} fldPauseMenuWork;

#ifdef __MWERKS__
typedef char fldPauseMenuWorkSize[sizeof(fldPauseMenuWork) == 0x44 ? 1 : -1];
#endif

void fldPauseMenuDraw(fldPauseMenuWork *work);
void fldPauseMenuAnimateSelection(fldPauseMenuWork *work);
s32 fldPauseMenuUpdateInput(fldPauseMenuWork *work);
void fldPauseMenuInit(fldPauseMenuWork *work);
void fldPauseMenuCaptureBackground(void);
void fldPauseMenuUpdateTask(UnkTask *task);
BOOL fldPauseMenuTryOpen(s32 openMapDirectly);

#endif
