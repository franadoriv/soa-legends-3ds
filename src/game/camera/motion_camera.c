#include "game/camera/motion_camera.h"

/* ORIGINAL_BUG: motionSampleCameraAtFrame - low-nibble modes outside 1..5 leave keyTables and keyCounts unassigned before selected channels consume them; the frame-count division is unguarded. */
/* NON_MATCHING: motionSampleCameraAtFrame - two forms tried; initial keyTables/keyCounts coalesce into loop cursors and the channelIndex/enabledChannelCount registers are exchanged. */
u16 motionSampleCameraAtFrame(motionTrack *track, motionKeyValue *eye,
               motionVector *target, u32 *channel7Value, u32 *channel8Value, f32 frame)
{
    motionKeyframe **keyTables;
    u32 *keyCounts;
    u16 format = track->format;
    s32 channelLayout = format & 0xF;
    u32 interpolationMode;
    s32 enabledChannelCount;
    s32 channelIndex;

    if (channelLayout == 1) {
        keyTables = track->channels->one.keys;
        keyCounts = track->channels->one.count;
    } else if (channelLayout == 2) {
        keyTables = track->channels->two.keys;
        keyCounts = track->channels->two.count;
    } else if (channelLayout == 3) {
        keyTables = track->channels->three.keys;
        keyCounts = track->channels->three.count;
    } else if (channelLayout == 4) {
        keyTables = track->channels->four.keys;
        keyCounts = track->channels->four.count;
    } else if (channelLayout == 5) {
        motionNodeChannels5 *channelBlock = (motionNodeChannels5 *)track->channels;
        keyTables = channelBlock->keys;
        keyCounts = channelBlock->keyCounts;
    }
    interpolationMode = (format >> 6) & 1;
    motionInitTrackReader(track, frame);
    enabledChannelCount = 0;
    for (channelIndex = 0; channelIndex < 12; channelIndex++) {
        if (track->flags & (1 << channelIndex)) {
            switch (channelIndex) {
            case 0:
                motionSampleTranslation(eye, interpolationMode);
                break;
            case 6: {
                motionVector *targetKeyValue = &(*keyTables)[(s32)(frame * ((f32)*keyCounts / (f32)track->duration))].value.vector;
                target->x = targetKeyValue->x;
                target->y = targetKeyValue->y;
                target->z = targetKeyValue->z;
                break;
            }
            case 7:
                *channel7Value = ((motionWordKeyframe *)*keyTables)[(s32)(frame * ((f32)*keyCounts / (f32)track->duration))].value;
                break;
            case 8:
                *channel8Value = ((motionWordKeyframe *)*keyTables)[(s32)(frame * ((f32)*keyCounts / (f32)track->duration))].value;
                break;
            }
            keyTables++;
            keyCounts++;
            enabledChannelCount++;
        }
    }
    return enabledChannelCount;
}
