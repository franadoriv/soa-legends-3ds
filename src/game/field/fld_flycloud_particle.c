#include "game/field/fld_flycloud_particle.h"
#include "game/field/fld_utilities.h"

extern fldEffectActorView *lbl_80347450;
extern f32 lbl_80347560, lbl_80346788, lbl_8034678C;
__declspec(section ".sdata2") extern const f32 lbl_80349468;
__declspec(section ".sdata2") extern const f32 fldFlycloudParticleFarClipPool[2];
extern void njCalcPoint(void *, fldEffectVector3 *, fldEffectVector3 *);
extern void njClipZ(f32, f32);
extern void fn_80296EEC(s32, s32, s32);

/* ORIGINAL_BUG: fldFlycloudParticleTask - external fade parameters allow a zero divisor or INT_MIN / -1 in the fade divisions before the color stores. */
/* NON_MATCHING: fldFlycloudParticleTask - two source forms retain different floating load scheduling and fade parameter register allocation. */
void fldFlycloudParticleTask(UnkTask *task)
{
    fldEffectVector3 transformed;
    fldFlycloudParticle *particle = task->unk24;
    f32 movement;
    s32 age, fadeIn, fadeOutStart, amplitude, alpha;
    u32 color;

    if (task->unk8->unk18 & 0x40) {
        task->unk18 |= 0x40;
        return;
    }
    if (lbl_80347450 != 0) {
        switch (task->unk19[0]) {
        case 0:
            particle->position.x += particle->velocity.x;
            particle->position.y += particle->velocity.y;
            particle->position.z += particle->velocity.z;
            njCalcPoint(0, &particle->position, &transformed);
            task->unk20 = 0.00390625f * transformed.z + -16.0f;
            if (task->unk20 > -16.0f) task->unk20 = -16.0f;
            movement = lbl_80347450->position.x - lbl_80347450->oldPosition.x;
            if (movement > 8400.0f) {
                particle->position.x += 16800.0f;
            } else if (movement < -8400.0f) {
                particle->position.x -= 16800.0f;
            }
            movement = lbl_80347450->position.z - lbl_80347450->oldPosition.z;
            if (movement > 7200.0f) {
                particle->position.z += 14400.0f;
            } else if (movement < -7200.0f) {
                particle->position.z -= 14400.0f;
            }
            lbl_80346788 = lbl_80347560;
            lbl_8034678C = fldFlycloudParticleFarClipPool[0];
            njClipZ(lbl_80347560, fldFlycloudParticleFarClipPool[0]);
            fn_80296EEC(1, 3, 0);
            /* [V] The quad begins at the particle's texture field (+4);
             * its complete layout agrees with gfxDrawTransformedQuad's accesses. */
            gfxDrawTransformedQuad(0, (gfxQuad *)&particle->texture);
            fn_80296EEC(1, 3, 1);
            age = particle->age;
            fadeIn = particle->fadeInFrames;
            if (age < fadeIn) {
                alpha = (s32)((u32)particle->peakAlpha * (u32)age) / fadeIn;
            } else {
                fadeOutStart = particle->fadeOutStartFrame;
                if (age > fadeOutStart) {
                    amplitude = particle->peakAlpha;
                    alpha = (s32)((u32)(
                        (s32)((0U - (u32)amplitude) * ((u32)age - (u32)fadeOutStart)) /
                        (s32)((u32)particle->lifetimeFrames - (u32)fadeOutStart)) + (u32)amplitude);
                } else {
                    alpha = particle->peakAlpha;
                }
            }
            color = ((u32)alpha << 24) | 0xFFFFFF;
            particle->colorData[0] = color;
            particle->colorData[1] = color;
            particle->colorData[2] = color;
            particle->colorData[3] = color;
            particle->age = (s32)((u32)particle->age + 1U);
            if (particle->age >= particle->lifetimeFrames) {
                task->unk19[0] = 0xFF;
                task->unk20 = lbl_80349468;
                return;
            }
            break;
        case 0xFF:
            *particle->ownerCount = (s32)((u32)*particle->ownerCount - 1U);
            task->unk18 |= 0x40;
            break;
        }
    }
}

/* [V] The final pool object occupies eight bytes, including its zero word. */
__declspec(section ".sdata2") const f32 fldFlycloudParticleFarClipPool[2] = { -1200.0f, 0.0f };
