#include "game/ship_battle/sb_camera_motion.h"

typedef sbCameraMotion State;
typedef sbCameraMotionVector Vec;
typedef sbCameraMotionAngles Angles;

extern void *memset(void *,s32,u32),*memcpy(void *,const void *,u32);
extern void njPushMatrixEx(void),njPopMatrixEx(void),fn_80286EE8(void),fn_8028B498(void);
extern void njUnitMatrix(void *);
extern void njRotateZXY(void *,s32,s32,s32),njTranslate(void *,f32,f32,f32);
extern void njCalcPoint(void *,Vec *,Vec *),sbVectorToFacingAngles(Angles *,Vec *);

#define CURRENT(motion,index) ((motion)->parameters.values[index])
#define DELTA(motion,index) ((motion)->parameterDeltas.values[index])
#define WRAP(out,currentValue) do { (out)=(currentValue)&0xFFFF; if((out)>=32768) (out)=-(65536-(out)); } while(0)

#pragma dont_inline on

void sbUpdateCameraMotion(State *motion,s32 advanceParameters)
{
    sbComputeCameraMotionPose(motion);
    if (advanceParameters!=0) {
        CURRENT(motion,0)+=DELTA(motion,0); CURRENT(motion,1)+=DELTA(motion,1);
        CURRENT(motion,2)+=DELTA(motion,2); CURRENT(motion,3)+=DELTA(motion,3);
        CURRENT(motion,4)+=DELTA(motion,4); CURRENT(motion,5)+=DELTA(motion,5);
        CURRENT(motion,6)+=DELTA(motion,6); CURRENT(motion,7)+=DELTA(motion,7);
        CURRENT(motion,8)=(f32)((f64)CURRENT(motion,8)*((1.0+(f64)DELTA(motion,8))-1.0));
        CURRENT(motion,9)+=DELTA(motion,9); CURRENT(motion,10)+=DELTA(motion,10);
        CURRENT(motion,11)=(f32)((f64)CURRENT(motion,11)*((1.0+(f64)DELTA(motion,11))-1.0));
        sbClampCameraMotionParameters(motion,0);
    }
}
void sbResetCameraMotionHistory(State *motion) { motion->historyValid=0; }
void sbBindCameraMotionInputs(State *motion,Vec *sourcePosition,Angles *sourceAngles,Vec *auxiliaryOffset,Vec *subjectOffset,Vec *opposingPosition)
{
    motion->sourceAngles=sourceAngles; motion->sourcePosition=sourcePosition;
    motion->auxiliaryOffset=auxiliaryOffset; motion->subjectOffset=subjectOffset; motion->opposingPosition=opposingPosition;
}
void sbClampCameraMotionParameters(State *motion,s32 clampDeltasAndMode)
{
    s32 parameterIndex;
    f32 *currentValue,*lowerLimit,*upperLimit;
    for(parameterIndex=0,currentValue=motion->parameters.values,lowerLimit=motion->parameterLowerLimits.values,upperLimit=motion->parameterUpperLimits.values;parameterIndex<12;parameterIndex++,currentValue++,lowerLimit++,upperLimit++) {
        *currentValue=*currentValue>*lowerLimit ? *currentValue : *lowerLimit;
        *currentValue=*currentValue<*upperLimit ? *currentValue : *upperLimit;
    }
    if(clampDeltasAndMode!=0) {
        for(parameterIndex=0,currentValue=motion->parameterDeltas.values,lowerLimit=motion->deltaLowerLimits.values,upperLimit=motion->deltaUpperLimits.values;parameterIndex<12;parameterIndex++,currentValue++,lowerLimit++,upperLimit++) {
            *currentValue=*currentValue>*lowerLimit ? *currentValue : *lowerLimit;
            *currentValue=*currentValue<*upperLimit ? *currentValue : *upperLimit;
        }
        if(motion->rotationMode>=2) motion->rotationMode=0;
        if(motion->rotationMode<0) motion->rotationMode=1;
    }
}
void sbRestoreCameraMotionParameters(State *motion) { memcpy(&motion->parameters,&motion->savedParameters,sizeof(motion->savedParameters)); }
void sbSaveCameraMotionParameters(State *motion) { memcpy(&motion->savedParameters,&motion->parameters,sizeof(motion->savedParameters)); }
