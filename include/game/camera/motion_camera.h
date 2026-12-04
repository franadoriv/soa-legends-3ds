#ifndef GAME_CAMERA_MOTION_CAMERA_H
#define GAME_CAMERA_MOTION_CAMERA_H

#include "game/model/motion_keyframe_reader.h"

/* [V] Mode 5 places five key pointers before five unsigned key counts.
 * Channels 7/8 select eight-byte keys and copy their payload as a word. */
typedef struct motionNodeChannels5 {
    motionKeyframe *keys[5];
    u32 keyCounts[5];
} motionNodeChannels5;

typedef struct motionWordKeyframe {
    u32 frame, value;
} motionWordKeyframe;

u16 motionSampleCameraAtFrame(motionTrack *, motionKeyValue *,
               motionVector *, u32 *, u32 *, f32);

#endif
