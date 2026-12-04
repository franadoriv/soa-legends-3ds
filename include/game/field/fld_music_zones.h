#ifndef GAME_FIELD_FLD_MUSIC_ZONES_H
#define GAME_FIELD_FLD_MUSIC_ZONES_H

#include "types.h"

/* [V] Array extents and field offsets follow the two loops' loads and
 * four-byte advances in GEAE8P. [I] Names describe their observed use. */
typedef struct fldMusicZoneTable {
    f32 threeZoneCenterX[3];
    f32 threeZoneCenterZ[3];
    f32 threeZoneOuterX[3];
    f32 threeZoneOuterZ[3];
    f32 threeZoneInnerX[3];
    f32 threeZoneInnerZ[3];
    f32 sixZoneCenterX[6];
    f32 sixZoneCenterZ[6];
    f32 sixZoneOuterX[6];
    f32 sixZoneOuterZ[6];
    f32 sixZoneInnerX[6];
    f32 sixZoneInnerZ[6];
} fldMusicZoneTable;

typedef struct fldMusicPosition {
    f32 x, y, z;
} fldMusicPosition;

typedef struct fldMusicPlayerView {
    u8 pad0[0x38];
    fldMusicPosition position;
} fldMusicPlayerView;

typedef struct fldMusicGameStateView {
    u8 pad0[0x88];
    u32 flags;
} fldMusicGameStateView;

extern fldMusicZoneTable lbl_802E0E18;
extern fldMusicGameStateView lbl_80310B3C;
extern fldMusicPlayerView *lbl_80347450;

/* [V] sndGetBank2MusicSequence returns the stream handle or 0xFFFFFFFF;
 * sndSeqSetMidiCtrl forwards all four arguments and returns a success flag. */
u32 sndGetBank2MusicSequence(void);
s32 sndSeqSetMidiCtrl(u32 handle, u8 channel, u32 parameter, s32 value);

/* [V] fldEfcontrol calls this callback family at 8009CB38 without setting
 * arguments and overwrites r3 at 8009CB3C before reading a result. */
void fldUpdateMusicVolumesNoop(void);
void fldUpdateSixZoneMusicVolumes(void);
void fldUpdateThreeZoneMusicVolumes(void);

#endif
