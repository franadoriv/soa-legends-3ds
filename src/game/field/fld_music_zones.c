#include "game/field/fld_music_zones.h"

/* [V] The complete function is a bare return, and its callback caller ignores
 * the return register. This is the inactive callback, not a missing body. */
void fldUpdateMusicVolumesNoop(void)
{
    return;
}

/* [V] Inspection of the external table's original floats finds only positive,
 * finite inner radii, with inner <= outer <= 2 * inner for both groups.
 * No other assembly references the table. Consequently each division has a
 * nonzero divisor, and the gain is in [0,1] or NaN, even for infinite positions:
 * an infinite distance wraps to -infinity and takes the full-gain branch.
 * A NaN is handled before the integer cast, retaining fctiwz's 0x80000000
 * result without an undefined C conversion. Both NaN cases are specified in
 * PowerPC Programming Environments, Appendix D.4.2, PDF pages 761-762:
 * https://www.nxp.com/docs/en/user-guide/MPCFPE.pdf
 * Float branch negations below deliberately include unordered comparisons. */

/* NON_MATCHING: fldUpdateSixZoneMusicVolumes - pass 1: Two pointer/loop and minimum-expression forms leave scheduling/register differences and explicit NaN conversion branches; all six updates and table bounds reviewed. */
void fldUpdateSixZoneMusicVolumes(void)
{
    f32 *innerX;
    f32 *outerZ;
    f32 *outerX;
    f32 *centerZ;
    f32 *centerX;
    f32 *innerZ;
    f32 wrapX;
    f32 wrapZ;
    f32 zRadius;
    f32 xRamp;
    f32 xRadius;
    f32 otherZRadius;
    f32 gain;
    f32 zRamp;
    f32 distanceX;
    f32 distanceZ;
    s32 zoneIndex;
    s32 midiVolume;
    u32 sequenceHandle;
    fldMusicZoneTable *musicZones;

    musicZones = &lbl_802E0E18;
    sequenceHandle = sndGetBank2MusicSequence();
    if (sequenceHandle != (u32)-1 && !(lbl_80310B3C.flags & 0x40000)) {
        centerX = musicZones->sixZoneCenterX;
        centerZ = musicZones->sixZoneCenterZ;
        outerX = musicZones->sixZoneOuterX;
        outerZ = musicZones->sixZoneOuterZ;
        innerX = musicZones->sixZoneInnerX;
        innerZ = musicZones->sixZoneInnerZ;
        for (zoneIndex = 0; zoneIndex < 6; zoneIndex++) {
            distanceX = lbl_80347450->position.x - *centerX;
            if (distanceX < 0.0f) {
                distanceX = -distanceX;
            }
            distanceZ = lbl_80347450->position.z - *centerZ;
            if (distanceZ < 0.0f) {
                distanceZ = -distanceZ;
            }
            wrapX = 16800.0f - distanceX;
            if (distanceX < wrapX) {
                /* Keep distanceX; the else includes unordered comparisons. */
            } else {
                distanceX = wrapX;
            }
            wrapZ = 14400.0f - distanceZ;
            if (distanceZ < wrapZ) {
                /* Keep distanceZ; the else includes unordered comparisons. */
            } else {
                distanceZ = wrapZ;
            }
            if (distanceX > *outerX || distanceZ > *outerZ) {
                gain = 0.0f;
            } else {
                xRadius = *innerX;
                if (distanceX < xRadius) {
                    zRadius = *innerZ;
                    if (distanceZ < zRadius) {
                        gain = 1.0f;
                    } else {
                        gain = 1.0f - ((distanceZ - zRadius) / zRadius);
                    }
                } else {
                    otherZRadius = *innerZ;
                    if (distanceZ < otherZRadius) {
                        gain = 1.0f - ((distanceX - xRadius) / xRadius);
                    } else {
                        xRamp = (distanceX - xRadius) / xRadius;
                        zRamp = (distanceZ - otherZRadius) / otherZRadius;
                        if (xRamp > zRamp) {
                            zRamp = xRamp;
                        }
                        gain = 1.0f - zRamp;
                    }
                }
            }
            gain = 127.0f * gain;
            if (gain == gain) {
                midiVolume = (s32)gain;
            } else {
                midiVolume = -2147483647 - 1;
            }
            sndSeqSetMidiCtrl(sequenceHandle, (u8)(zoneIndex + 10), 7, midiVolume);
            centerZ++;
            outerX++;
            outerZ++;
            innerX++;
            innerZ++;
            centerX++;
        }
    }
}

/* NON_MATCHING: fldUpdateThreeZoneMusicVolumes - pass 1: Two pointer/loop and minimum-expression forms leave scheduling/register differences and explicit NaN conversion branches; all four updates and table bounds reviewed. */
void fldUpdateThreeZoneMusicVolumes(void)
{
    f32 *innerZ;
    f32 *innerX;
    f32 *outerZ;
    f32 *outerX;
    f32 *centerZ;
    f32 *centerX;
    f32 wrapX;
    f32 wrapZ;
    f32 zRadius;
    f32 xRamp;
    f32 xRadius;
    f32 otherZRadius;
    f32 gain;
    f32 zRamp;
    f32 distanceX;
    f32 distanceZ;
    s32 midiVolume;
    s32 zoneIndex;
    u32 sequenceHandle;
    fldMusicZoneTable *musicZones;

    musicZones = &lbl_802E0E18;
    sequenceHandle = sndGetBank2MusicSequence();
    if (sequenceHandle != (u32)-1 && !(lbl_80310B3C.flags & 0x40000)) {
        centerX = musicZones->threeZoneCenterX;
        centerZ = musicZones->threeZoneCenterZ;
        outerX = musicZones->threeZoneOuterX;
        outerZ = musicZones->threeZoneOuterZ;
        innerX = musicZones->threeZoneInnerX;
        innerZ = musicZones->threeZoneInnerZ;
        for (zoneIndex = 0; zoneIndex < 3; zoneIndex++) {
            distanceX = lbl_80347450->position.x - *centerX;
            if (distanceX < 0.0f) {
                distanceX = -distanceX;
            }
            distanceZ = lbl_80347450->position.z - *centerZ;
            if (distanceZ < 0.0f) {
                distanceZ = -distanceZ;
            }
            wrapX = 16800.0f - distanceX;
            if (distanceX < wrapX) {
                /* Keep distanceX; the else includes unordered comparisons. */
            } else {
                distanceX = wrapX;
            }
            wrapZ = 14400.0f - distanceZ;
            if (distanceZ < wrapZ) {
                /* Keep distanceZ; the else includes unordered comparisons. */
            } else {
                distanceZ = wrapZ;
            }
            if (distanceX > *outerX || distanceZ > *outerZ) {
                gain = 0.0f;
            } else {
                xRadius = *innerX;
                if (distanceX < xRadius) {
                    zRadius = *innerZ;
                    if (distanceZ < zRadius) {
                        gain = 1.0f;
                    } else {
                        gain = 1.0f - ((distanceZ - zRadius) / zRadius);
                    }
                } else {
                    otherZRadius = *innerZ;
                    if (distanceZ < otherZRadius) {
                        gain = 1.0f - ((distanceX - xRadius) / xRadius);
                    } else {
                        xRamp = (distanceX - xRadius) / xRadius;
                        zRamp = (distanceZ - otherZRadius) / otherZRadius;
                        if (xRamp > zRamp) {
                            zRamp = xRamp;
                        }
                        gain = 1.0f - zRamp;
                    }
                }
            }
            gain = 127.0f * gain;
            if (gain == gain) {
                midiVolume = (s32)gain;
            } else {
                midiVolume = -2147483647 - 1;
            }
            sndSeqSetMidiCtrl(sequenceHandle, (u8)(zoneIndex + 12), 7, midiVolume);
            if (zoneIndex == 2) {
                sndSeqSetMidiCtrl(sequenceHandle, (u8)(zoneIndex + 15), 7, midiVolume);
            }
            centerZ++;
            outerX++;
            outerZ++;
            innerX++;
            innerZ++;
            centerX++;
        }
    }
}
