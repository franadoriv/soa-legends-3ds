#include "game/effect/eff_particle_draw.h"
#include "game/effect/eff_screen_edges.h"

extern s32 effGetTextureFrameId(effParticleDrawTextureFrame *, s32, s32);
extern void effMatrixToAnglesZYX(void *, effParticleDrawAngles *);
extern void effCopyCameraAnglesMasked(effParticleDrawRecord *, effParticleDrawAngles *, u8);
extern effParticleDrawTextureFrame *effGetParameterWord(effParticleDrawWork *, u32);
extern void spriteDrawBillboard(effParticleDrawSprite *, effParticleDrawVector *, s32,
                       effParticleDrawVector *, u32, s32);
extern void setBlendModeFactors(effParticleDrawBlendState *, s32, u8 *);
extern void effDrawModelAndAdvanceMotion(effParticleDrawWork *, s32, u32);
extern void njProjectScreen(void *, effParticleDrawVector *, effParticleDrawScreenPoint *);
extern s32 njPushMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern void njUnitMatrix(void *);
extern void njRotateEx(effParticleDrawAngles *, s32);
extern s32 njPopMatrixEx(void);
extern f64 __fabs(f64);

extern s32 lbl_80347530;
extern f32 lbl_80348DE0, lbl_80348DE4, lbl_80348DE8, lbl_80348DEC;
extern f32 lbl_80348DF0, lbl_80348DF4, lbl_80348DF8;
extern f64 lbl_80348E00, lbl_80348E08;

/* Use the external conversion biases, which belong to the shared math pool.
 * [V] The big-endian target stores these words before its lfd/fsubs.
 * The subtraction is exact in double for every u32 (and the byte product),
 * so the explicit f32 rounding preserves the original single subtraction. */
typedef union effParticleDrawConversion {
    f64 value;
    struct { u32 high, low; } words;
} effParticleDrawConversion;

/* NON_MATCHING: effDrawParticleAndAdvanceMotion - pass 1: external bias conversions emit fsub/frsp instead of fsubs; stack layout and register allocation differ. All rendering calls and floating branch forms were checked against the full assembly. */
void effDrawParticleAndAdvanceMotion(effParticleDrawWork *work, effParticleDrawWork *parent,
                 effParticleDrawRecord *particle)
{
    effParticleDrawSprite quad;
    effParticleDrawVector savedPosition;
    effParticleDrawAngles savedAngles;
    effParticleDrawScreenPoint screen;
    u8 blendAlpha;
    effParticleDrawConversion conversion;
    effParticleDrawParameters *parameters;
    effParticleDrawTextureFrame *textureFrames;
    effParticleDrawBlendState *drawState;
    s32 textureFrameCount;
    s32 savedDrawMode;
    u32 textureCount;
    u32 frameCount;
    f32 cullRadius;
    f32 lowerScreenBound;
    f32 motionSpeed;
    f32 motionFrame;
    u8 motionEndState;

    parameters = work->resource->parameters;
    textureFrameCount = work->textureFrameCount;
    textureFrames = effGetParameterWord(parent, 0x31);
    work->motionFrame = particle->motionFrame;
    if (work->sprite != 0) {
        if (work->texture != 0) {
            drawState = work->drawState;
            blendAlpha = 0;
            quad.width = particle->scale.x;
            quad.height = particle->scale.y;
            quad.scrollV = 0;
            quad.scrollU = 0;
            if (textureFrames != 0) {
                quad.textureFrame = effGetTextureFrameId(textureFrames, particle->textureFrameIndex, textureFrameCount);
            } else {
                quad.textureFrame = 0;
            }
            conversion.words.high = 0x43300000;
            conversion.words.low = particle->alpha;
            /* [V] The only direct caller, 800A5FB4, first sets alphaOffset with
             * effColorByteToSignedFloat(u8): (byte - 255) * (1/255), hence [-1,0].
             * This conversion is bounded by [0,255], including rounding. */
            quad.color.a = (s32)((f32)(conversion.value - lbl_80348E00) *
                                   (lbl_80348DE0 + work->alphaOffset));
            quad.texture = work->texture;
            if (work->colored != 0) {
                quad.colored = 1;
                quad.color.r = work->red;
                quad.color.g = work->green;
                quad.color.b = work->blue;
            } else {
                quad.colored = 0;
            }
            setBlendModeFactors(drawState, parameters->blendMode, &blendAlpha);
            conversion.words.high = 0x43300000;
            conversion.words.low = (quad.color.a * blendAlpha) ^ 0x80000000;
            /* Both factors are bytes; the external divisor is 255. */
            quad.color.a = (s32)((f32)(conversion.value - lbl_80348E08) / lbl_80348DE4);
            if ((u32)parameters->blendMode == 3) {
                quad.premultiply = 1;
            } else {
                quad.premultiply = 0;
            }
            cullRadius = work->cullRadius;
            njProjectScreen(0, &particle->position, &screen);
            screen.x = effScreenPlace(screen.x);
            if (screen.x < lbl_80348DE8 + cullRadius) {
                lowerScreenBound = -cullRadius;
                if (screen.x > lowerScreenBound && screen.y < lbl_80348DEC + cullRadius && screen.y > lowerScreenBound) {
                    spriteDrawBillboard(&quad, &particle->position, particle->rotation.z, &work->scale, 0, 0);
                }
            }
            if (work->motion != 0) {
                work->motionFrame = work->motionFrame + work->motionSpeed;
                if (lbl_80348DF0 > work->motionSpeed) {
                    if (lbl_80348DF0 > work->motionFrame) {
                        work->motionEnded = 1;
                        conversion.words.high = 0x43300000;
                        conversion.words.low = work->motion->frameCount;
                        work->motionFrame = (f32)(conversion.value - lbl_80348E00) - lbl_80348DE0;
                    }
                } else {
                    conversion.words.high = 0x43300000;
                    conversion.words.low = work->motion->frameCount;
                    if (work->motionFrame > (f32)(conversion.value - lbl_80348E00) - lbl_80348DE0) {
                        work->motionEnded = 1;
                        work->motionFrame = lbl_80348DF0;
                    }
                }
            }
        }
    } else {
        savedPosition = work->position;
        savedAngles = work->rotation;
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        njUnitMatrix(0);
        if (parameters->faceCamera != 0) {
            effCopyCameraAnglesMasked(particle, &work->rotation, 3);
            work->rotation.z = particle->rotation.z;
            njRotateEx(&work->rotation, 1);
        } else {
            njRotateEx(&work->worldRotation, 0);
            njRotateEx(&particle->rotation, 0);
        }
        effMatrixToAnglesZYX(0, &work->rotation);
        njPopMatrixEx();
        work->position = particle->position;
        work->scale = particle->scale;
        conversion.words.high = 0x43300000;
        conversion.words.low = particle->alpha;
        work->alphaOffset = lbl_80348DF4 * ((lbl_80348DE0 + work->alphaOffset) *
                                    (f32)(conversion.value - lbl_80348E00)) - lbl_80348DE0;
        savedDrawMode = lbl_80347530;
        lbl_80347530 = 1;
        cullRadius = work->cullRadius;
        njProjectScreen(0, &work->position, &screen);
        screen.x = effScreenPlace(screen.x);
        if (screen.x < lbl_80348DE8 + cullRadius) {
            lowerScreenBound = -cullRadius;
            if (screen.x > lowerScreenBound && screen.y < lbl_80348DEC + cullRadius && screen.y > lowerScreenBound) {
                if (work->texture != 0) {
                    textureCount = work->texture->count;
                } else {
                    textureCount = 0;
                }
                if (textureFrames != 0) {
                    effDrawModelAndAdvanceMotion(work, effGetTextureFrameId(textureFrames, particle->textureFrameIndex, textureFrameCount), textureCount);
                } else {
                    effDrawModelAndAdvanceMotion(work, 0, textureCount);
                }
            }
        }
        lbl_80347530 = savedDrawMode;
        if (parameters->loopMotion == 0 && work->motion != 0) {
            motionEndState = work->motionEndState;
            if (motionEndState != 3) {
                if (motionEndState == 1) {
                    work->motionFrame = lbl_80348DF0;
                } else if (motionEndState == 2) {
                    conversion.words.high = 0x43300000;
                    conversion.words.low = work->motion->frameCount;
                    work->motionFrame = (f32)(conversion.value - lbl_80348E00) - lbl_80348DE0;
                }
                motionSpeed = work->motionSpeed;
                if (lbl_80348DF0 < motionSpeed) {
                    frameCount = work->motion->frameCount;
                    motionFrame = work->motionFrame;
                    conversion.words.high = 0x43300000;
                    conversion.words.low = frameCount;
                    /* cror(eq,gt,eq) accepts ordered >= only. */
                    if (motionFrame >= (f32)(conversion.value - lbl_80348E00) - lbl_80348DF8) {
                        work->motionSpeed = lbl_80348DF0;
                        work->motionEndState = 3;
                    } else {
                        conversion.words.high = 0x43300000;
                        conversion.words.low = frameCount;
                        if (motionFrame + motionSpeed > (f32)(conversion.value - lbl_80348E00) - lbl_80348DE0) {
                            work->motionEndState = 2;
                        }
                    }
                } else {
                    motionFrame = work->motionFrame;
                    /* The bare bge skips this body for unordered inputs. */
                    if (motionFrame < __fabs(motionSpeed)) {
                        if (lbl_80348DF0 != motionFrame) {
                            work->motionEndState = 1;
                        } else {
                            work->motionSpeed = lbl_80348DF0;
                            work->motionEndState = 3;
                        }
                    } else if (motionFrame + motionSpeed < lbl_80348DF0) {
                        work->motionEndState = 1;
                    }
                }
            }
        }
        work->position = savedPosition;
        work->rotation = savedAngles;
    }
    particle->motionFrame = work->motionFrame;
}
