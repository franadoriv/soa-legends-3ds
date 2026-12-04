#ifndef GAME_MENU_MENU_PANEL_FRAMES_H
#define GAME_MENU_MENU_PANEL_FRAMES_H

#include "types.h"
#include "game/system/mll_and_crew_flags.h"
#include "game/model/mld_loader.h"

/* [V] Fields read by the display helpers in GEAE8P, including signed coordinates.
 * [I] Original declarations and the rest of the display record are unknown. */
typedef struct menuPanelDrawParams {
    f32 depth;
    s16 x;
    s16 y;
    f32 alpha;
    f32 brightness;
} menuPanelDrawParams;

typedef struct menuPanelSpriteImage {
    u8 unk0[0x14];
    f32 x;
    f32 y;
} menuPanelSpriteImage;

f32 statusMenuDrawDiscoveryDetailFrame(menuPanelDrawParams *);
f32 statusMenuDrawDiscoveryListFrame(menuPanelDrawParams *);
f32 statusMenuDrawJournalDetailFrame(menuPanelDrawParams *);
f32 statusMenuDrawJournalListFrame(menuPanelDrawParams *);
f32 scptDrawDiscoveryPanelFrame(menuPanelDrawParams *);
void scptReleaseDiscoveryPanelResources(void);
mllArchive *scptLoadDiscoveryPanelResources(void);
mllArchive *scptLoadDiscoveryPanelArchive(void);
f32 scptDrawTitleListFrame(f32, f32);
void scptReleaseTitleListResources(void);
void scptLoadTitleListResources(void);

extern void *scptDiscoveryPanelTileImages;
extern void *scptDiscoveryPanelQuadImages;
extern mllArchive *scptDiscoveryPanelArchive;
extern void *scptTitleListImages;
extern mllArchive *scptTitleListArchive;
extern mldContainer *scptTitleListTextureContainer;

#endif
