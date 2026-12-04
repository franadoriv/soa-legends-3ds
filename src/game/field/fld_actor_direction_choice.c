#include "game/field/fld_actor_direction_choice.h"

extern s32 rand(void);
#ifdef __MWERKS__
#define fabs __fabs
#else
extern f64 fabs(f64);
#endif
extern u32 __cvt_fp2unsigned(f64);
extern const f32 lbl_8034C05C;

const f32 fldActorAdjacentOctantProbability = 0.9f;

/* ORIGINAL_BUG: fldActorPickBiasedOctant - when the first random fraction is not below 0.9, candidateOctants remains unwritten but the next random selection can read and return one of its bytes. */
/* NON_MATCHING: fldActorPickBiasedOctant - two forms tried; candidate stores use an incrementing pointer, selection registers differ, and shared conversion constants are emitted locally. */
u32 fldActorPickBiasedOctant(fldActorUtilWork *actor, u8 preferredOctant)
{
    u8 octants[8];
    u8 candidateOctants[8];
    fldUtilAngles3 recordAngles;
    u32 selectedOctant = 8;
    u8 candidateCount;
    s32 octantIndex;
    u32 octantDistance, randomIndex;
    u32 candidateWriteCount;
    u8 *sourceOctant;
    BOOL hasRecord;

    if (actor != 0 && actor->record != 0 && preferredOctant < 8) {
        octants[0] = 0;
        sourceOctant = octants;
        octants[1] = 1;
        octants[2] = 2;
        octants[3] = 3;
        octants[4] = 4;
        octants[5] = 5;
        octants[6] = 6;
        octants[7] = 7;
        candidateCount = 8;
        if (lbl_8034C05C * (f32)rand() < fldActorAdjacentOctantProbability) {
            if (octants != 0 && candidateOctants != 0) {
                candidateWriteCount = 0;
                for (octantIndex = 0; octantIndex < 8; octantIndex++, sourceOctant++) {
                    octantDistance = __cvt_fp2unsigned((f32)fabs((f32)((s32)*sourceOctant - preferredOctant))) & 7;
                    if (octantDistance > 4) octantDistance = 8 - octantDistance;
                    if (octantDistance <= 1) candidateOctants[candidateWriteCount++] = *sourceOctant;
                }
            }
            candidateCount = candidateWriteCount;
        }
        selectedOctant = 8;
        if (candidateOctants != 0) {
            randomIndex = __cvt_fp2unsigned((f32)(candidateCount + 1) * (lbl_8034C05C * (f32)rand()));
            if (randomIndex < candidateCount) selectedOctant = candidateOctants[randomIndex];
            else selectedOctant = 8;
        }
        if ((u8)selectedOctant != 8) {
            hasRecord = 0;
            if (actor != 0 && actor->record != 0) {
                fldActorGetRecordAngles(actor, &recordAngles);
                hasRecord = 1;
                recordAngles.y = (u32)recordAngles.y + ((u32)(u8)selectedOctant << 13);
            }
            if (hasRecord == 0) selectedOctant = 8;
        }
    }
    return selectedOctant;
}
