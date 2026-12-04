#include "game/model/nj_motion_shape_draw.h"

/* UNIT_STATUS: Matching */

typedef njDrawNode drawNode;
typedef njSkeletalAnimationInput skeletalAnimationInput;
typedef njShapeAnimationInput shapeAnimationInput;
typedef njModelDrawCallback modelDrawCallback;

extern s32 fn_8028AB48(drawNode *);
extern s32 fn_80287C14(drawNode *);
extern s32 fn_802873BC(drawNode *);
extern s32 fn_802890A4(drawNode *);
extern u32 fn_802A9B94(drawNode *, skeletalAnimationInput *, shapeAnimationInput *, modelDrawCallback, f32);
extern u32 fn_802A9338(drawNode *, skeletalAnimationInput *, shapeAnimationInput *, modelDrawCallback, f32);

u32 njDrawMotionShapeLinksMode4(drawNode *object, skeletalAnimationInput *motionLink, shapeAnimationInput *shapeMotionLink, f32 blendRate)
{
    return fn_802A9B94(object, motionLink, shapeMotionLink, fn_8028AB48, blendRate);
}

u32 njDrawMotionShapeMode4(drawNode *object, skeletalAnimationInput *skeletalMotion, shapeAnimationInput *shapeMotion, f32 frame)
{
    return fn_802A9338(object, skeletalMotion, shapeMotion, fn_8028AB48, frame);
}

u32 njDrawMotionShapeLinksMode2(drawNode *object, skeletalAnimationInput *motionLink, shapeAnimationInput *shapeMotionLink, f32 blendRate)
{
    return fn_802A9B94(object, motionLink, shapeMotionLink, fn_80287C14, blendRate);
}

u32 njDrawMotionShapeMode2(drawNode *object, skeletalAnimationInput *skeletalMotion, shapeAnimationInput *shapeMotion, f32 frame)
{
    return fn_802A9338(object, skeletalMotion, shapeMotion, fn_80287C14, frame);
}

u32 njDrawMotionShapeLinksMode0(drawNode *object, skeletalAnimationInput *motionLink, shapeAnimationInput *shapeMotionLink, f32 blendRate)
{
    return fn_802A9B94(object, motionLink, shapeMotionLink, fn_802873BC, blendRate);
}

u32 njDrawMotionShapeMode0(drawNode *object, skeletalAnimationInput *skeletalMotion, shapeAnimationInput *shapeMotion, f32 frame)
{
    return fn_802A9338(object, skeletalMotion, shapeMotion, fn_802873BC, frame);
}

u32 njDrawMotionShapeLinksMode1(drawNode *object, skeletalAnimationInput *motionLink, shapeAnimationInput *shapeMotionLink, f32 blendRate)
{
    return fn_802A9B94(object, motionLink, shapeMotionLink, fn_802890A4, blendRate);
}

u32 njDrawMotionShapeMode1(drawNode *object, skeletalAnimationInput *skeletalMotion, shapeAnimationInput *shapeMotion, f32 frame)
{
    return fn_802A9338(object, skeletalMotion, shapeMotion, fn_802890A4, frame);
}
