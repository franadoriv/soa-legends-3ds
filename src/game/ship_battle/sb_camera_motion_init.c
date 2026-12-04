#include "game/ship_battle/sb_camera_motion_init.h"

typedef sbCameraMotion sbCameraMotionState;
extern void *memset(void *,s32,u32);

#define CURRENT(state,index) ((state)->parameters.values[index])
#define DELTA(state,index) ((state)->parameterDeltas.values[index])

void sbInitCameraMotion(sbCameraMotionState *motion)
{
    memset(motion,0,sizeof(*motion));
    motion->rotationMode=0;
    CURRENT(motion,0)=lbl_8034A834; CURRENT(motion,1)=lbl_8034A834; CURRENT(motion,2)=lbl_8034A834; CURRENT(motion,3)=lbl_8034A834;
    CURRENT(motion,4)=lbl_8034A834; CURRENT(motion,5)=lbl_8034A834; CURRENT(motion,6)=-30.0f; CURRENT(motion,7)=lbl_8034A834;
    CURRENT(motion,8)=lbl_8034A830; CURRENT(motion,9)=lbl_8034A834; CURRENT(motion,10)=lbl_8034A834; CURRENT(motion,11)=60.0f;
    DELTA(motion,0)=lbl_8034A834; DELTA(motion,1)=lbl_8034A834; DELTA(motion,2)=lbl_8034A834; DELTA(motion,3)=lbl_8034A834;
    DELTA(motion,4)=lbl_8034A834; DELTA(motion,5)=lbl_8034A834; DELTA(motion,6)=lbl_8034A834; DELTA(motion,7)=lbl_8034A834;
    DELTA(motion,8)=1.0f; DELTA(motion,9)=lbl_8034A834; DELTA(motion,10)=lbl_8034A834; DELTA(motion,11)=1.0f;
    motion->parameterLowerLimits.values[0]=-1000.0f; motion->parameterUpperLimits.values[0]=1000.0f;
    motion->parameterLowerLimits.values[1]=-1000.0f; motion->parameterUpperLimits.values[1]=1000.0f;
    motion->parameterLowerLimits.values[2]=-1000.0f; motion->parameterUpperLimits.values[2]=1000.0f;
    motion->parameterLowerLimits.values[3]=-1000.0f; motion->parameterUpperLimits.values[3]=1000.0f;
    motion->parameterLowerLimits.values[4]=lbl_8034A834; motion->parameterUpperLimits.values[4]=lbl_8034A830;
    motion->parameterLowerLimits.values[5]=lbl_8034A834; motion->parameterUpperLimits.values[5]=lbl_8034A830;
    motion->parameterLowerLimits.values[6]=-85.0f; motion->parameterUpperLimits.values[6]=85.0f;
    motion->parameterLowerLimits.values[7]=-3600.0f; motion->parameterUpperLimits.values[7]=3600.0f;
    motion->parameterLowerLimits.values[8]=20.0f; motion->parameterUpperLimits.values[8]=8000.0f;
    motion->parameterLowerLimits.values[9]=lbl_8034A834; motion->parameterUpperLimits.values[9]=lbl_8034A830;
    motion->parameterLowerLimits.values[10]=-1000.0f; motion->parameterUpperLimits.values[10]=1000.0f;
    motion->parameterLowerLimits.values[11]=2.0f; motion->parameterUpperLimits.values[11]=lbl_8034A830;
    motion->deltaLowerLimits.values[0]=-10.0f; motion->deltaUpperLimits.values[0]=10.0f;
    motion->deltaLowerLimits.values[1]=-10.0f; motion->deltaUpperLimits.values[1]=10.0f;
    motion->deltaLowerLimits.values[2]=-10.0f; motion->deltaUpperLimits.values[2]=10.0f;
    motion->deltaLowerLimits.values[3]=-10.0f; motion->deltaUpperLimits.values[3]=10.0f;
    motion->deltaLowerLimits.values[4]=-50.0f; motion->deltaUpperLimits.values[4]=50.0f;
    motion->deltaLowerLimits.values[5]=-50.0f; motion->deltaUpperLimits.values[5]=50.0f;
    motion->deltaLowerLimits.values[6]=-2.0f; motion->deltaUpperLimits.values[6]=2.0f;
    motion->deltaLowerLimits.values[7]=-4.0f; motion->deltaUpperLimits.values[7]=4.0f;
    motion->deltaLowerLimits.values[8]=0.91f; motion->deltaUpperLimits.values[8]=1.1f;
    motion->deltaLowerLimits.values[9]=-50.0f; motion->deltaUpperLimits.values[9]=50.0f;
    motion->deltaLowerLimits.values[10]=-4.0f; motion->deltaUpperLimits.values[10]=4.0f;
    motion->deltaLowerLimits.values[11]=0.91f; motion->deltaUpperLimits.values[11]=1.1f;
}
