#include "game/battle/b_actor_motion_blend.h"

/* [V] The reference owns this short sentinel in its read-only pool. */
#pragma readonly_strings on

typedef motionBlendTrack Track;
typedef motionTransformSample Sample;
typedef motionBlendRotationKey Key;
typedef bActorRotationBlendState Actor;
typedef bActorRotationBlendWork Work;
typedef motionNodeChannels Channels;
typedef motionNodeChannels2 Channels2;
typedef motionNodeChannels3 Channels3;

extern s16 bitArrayOperate(s16, u32 *, s16);
extern void memFree(void *);
extern s32 memAllocFilled(void *, u32, u8);
extern void *memset(void *, s32, u32);
extern s32 strncmp(const char *, const char *, u32);

void bActorFreeMotionBlendRotationKeys(UnkTask *task)
{
    Work *work = task->unk24;
    s16 nodeCount;
    s32 channelCount;
    s16 nodeIndex;
    Actor *actor = work->actor;
    Channels2 *twoChannelNode;
    Channels3 *threeChannelNode;
    s16 flagWordIndex;
    s32 hasOwnedKeys = 0;
    s32 cappedNodeCount;
    for (flagWordIndex = 0; flagWordIndex < 15; flagWordIndex++) {
        if (actor->ownedRotationKeys[flagWordIndex] != 0) {
            hasOwnedKeys = 1;
            break;
        }
    }
    if (!hasOwnedKeys) {
        return;
    }
    cappedNodeCount = work->nodeCount <= 480 ? work->nodeCount : 480;
    channelCount = actor->adjustedTargetTrack.format & 15;
    switch (channelCount) {
    case 2: twoChannelNode = (Channels2 *)actor->adjustedTargetTrack.channels; break;
    case 3: threeChannelNode = (Channels3 *)actor->adjustedTargetTrack.channels; break;
    default: return;
    }
    nodeCount = cappedNodeCount;
    for (nodeIndex = 0; nodeIndex < nodeCount; nodeIndex++) {
        if (bitArrayOperate(nodeIndex, actor->ownedRotationKeys, 2)) {
            switch (channelCount) {
            case 2: memFree(twoChannelNode->keys[1]); break;
            case 3: memFree(threeChannelNode->keys[1]); break;
            }
        }
        switch (channelCount) {
        case 2: twoChannelNode++; break;
        case 3: threeChannelNode++; break;
        }
    }
    memFree(actor->adjustedTargetTrack.channels);
    for (nodeIndex = 0; nodeIndex < 15; nodeIndex++) {
        actor->ownedRotationKeys[nodeIndex] = 0;
    }
}

/* [V] Preserve the reference's external call from the endpoint builder. */
#pragma dont_inline on
void motionCopyTrackChannels(Track *source, Track *destination, s16 nodeCount)
{
    s32 channelCount = source->format & 15;
    s32 nodeIndex;
    Channels2 *destinationTwoChannelNodes;
    Channels2 *sourceTwoChannelNodes;
    Channels3 *destinationThreeChannelNodes;
    Channels3 *sourceThreeChannelNodes;
    *destination = *source;
    switch (channelCount) {
    case 2:
        memAllocFilled(&destination->channels, (u32)(s32)nodeCount * sizeof(Channels2), 0);
        destinationTwoChannelNodes = (Channels2 *)destination->channels;
        sourceTwoChannelNodes = (Channels2 *)source->channels;
        for (nodeIndex = 0; nodeIndex < nodeCount; nodeIndex++) {
            destinationTwoChannelNodes[nodeIndex] = sourceTwoChannelNodes[nodeIndex];
        }
        break;
    case 3:
        memAllocFilled(&destination->channels, (u32)(s32)nodeCount * sizeof(Channels3), 0);
        destinationThreeChannelNodes = (Channels3 *)destination->channels;
        sourceThreeChannelNodes = (Channels3 *)source->channels;
        for (nodeIndex = 0; nodeIndex < nodeCount; nodeIndex++) {
            destinationThreeChannelNodes[nodeIndex] = sourceThreeChannelNodes[nodeIndex];
        }
        break;
    }
}

#pragma dont_inline reset

/* NON_MATCHING: motionUnwrapRotationBlend - Phase NV roles and pure constant setup differ; corrected cursor/FP outputs, all ordered angle operations and complete callee consumers are verified. */
void motionUnwrapRotationBlend(UnkTask *task)
{
    Sample positionSample;
    Sample sourceRotation;
    Sample targetRotation;
    Sample scaleSample;
    Key *rotationKey;
    Actor *actor;
    Work *work;
    Channels2 *twoChannelNode;
    Channels3 *threeChannelNode;
    s32 nodeCount;
    s16 scanNodeCount;
    s16 rewriteNodeCount;
    s16 nodeIndex;
    s16 axisIndex;
    s16 adjustedNodeCount = 0;
    s32 channelCount;
    f32 sourceDegrees;
    f32 targetDegrees;
    f32 angleDifference;
    bActorFreeMotionBlendRotationKeys(task);
    work = task->unk24;
    actor = work->actor;
    nodeCount = work->nodeCount <= 480 ? work->nodeCount : 480;
    scanNodeCount = nodeCount;
    for (nodeIndex = 0; nodeIndex < scanNodeCount; nodeIndex++) {
        memset(&sourceRotation, 0, sizeof(sourceRotation));
        memset(&targetRotation, 0, sizeof(targetRotation));
        if ((u16)animSampleJointTransform(actor->modelNodes, actor->sourceTrack, &positionSample, &sourceRotation, &scaleSample, nodeIndex, actor->sourceFrame) &&
            (u16)animSampleJointTransform(actor->modelNodes, actor->targetTrack, &positionSample, &targetRotation, &scaleSample, nodeIndex, actor->targetFrame)) {
            s32 *sourceAngle = sourceRotation.angleComponents;
            s32 *targetAngle = targetRotation.angleComponents;
            s16 scanAxis;
            for (scanAxis = 0; scanAxis < 3; sourceAngle++, targetAngle++, scanAxis++) {
                sourceDegrees = 0.0054931640625f * (f32)*sourceAngle;
                targetDegrees = 0.0054931640625f * (f32)*targetAngle;
                angleDifference = sourceDegrees - targetDegrees;
                if (angleDifference <= -180.0f || angleDifference >= 180.0f) {
                    adjustedNodeCount++;
                    bitArrayOperate(nodeIndex, actor->ownedRotationKeys, 0);
                    break;
                }
            }
        }
    }
    if (adjustedNodeCount == 0) {
        return;
    }
    motionCopyTrackChannels(actor->targetTrack, &actor->adjustedTargetTrack, nodeIndex);
    channelCount = actor->adjustedTargetTrack.format & 15;
    switch (channelCount) {
    case 2: twoChannelNode = (Channels2 *)actor->adjustedTargetTrack.channels; break;
    case 3: threeChannelNode = (Channels3 *)actor->adjustedTargetTrack.channels; break;
    default: return;
    }
    rewriteNodeCount = nodeCount;
    for (nodeIndex = 0; nodeIndex < rewriteNodeCount; nodeIndex++) {
        memset(&sourceRotation, 0, sizeof(sourceRotation));
        memset(&targetRotation, 0, sizeof(targetRotation));
        if (bitArrayOperate(nodeIndex, actor->ownedRotationKeys, 2)) {
            memAllocFilled(&rotationKey, sizeof(Key), 0);
            if ((u16)animSampleJointTransform(actor->modelNodes, actor->sourceTrack, &positionSample, &sourceRotation, &scaleSample, nodeIndex, actor->sourceFrame) &&
                (u16)animSampleJointTransform(actor->modelNodes, actor->targetTrack, &positionSample, &targetRotation, &scaleSample, nodeIndex, actor->targetFrame)) {
                for (axisIndex = 0; axisIndex < 3; axisIndex++) {
                    f32 currentDegrees;
                    f32 nextDegrees;
                    f32 deltaDegrees;
                    currentDegrees = 0.0054931640625f * (f32)sourceRotation.angleComponents[axisIndex];
                    nextDegrees = 0.0054931640625f * (f32)targetRotation.angleComponents[axisIndex];
                    deltaDegrees = currentDegrees - nextDegrees;
                    if (deltaDegrees <= -180.0f || deltaDegrees >= 180.0f) {
                        if (currentDegrees < nextDegrees) {
                            nextDegrees -= 360.0f;
                        } else {
                            nextDegrees += 360.0f;
                        }
                        rotationKey->value.angleComponents[axisIndex] = (s32)(182.04445f * nextDegrees);
                    } else {
                        rotationKey->value.angleComponents[axisIndex] = targetRotation.angleComponents[axisIndex];
                    }
                }
            }
            switch (channelCount) {
            case 2:
                twoChannelNode->keys[1] = (motionKeyframe *)rotationKey;
                twoChannelNode->count[1] = 1;
                break;
            case 3:
                threeChannelNode->keys[1] = (motionKeyframe *)rotationKey;
                threeChannelNode->count[1] = 1;
                break;
            }
        }
        switch (channelCount) {
        case 2: twoChannelNode++; break;
        case 3: threeChannelNode++; break;
        }
    }
    actor->targetTrack = &actor->adjustedTargetTrack;
}

/* NON_MATCHING: animSampleJointTransform - NV roles and a coalesced mask move differ; concrete backend consumer closure, all pointer restoration/failure paths and read-only sentinel are verified. */
u32 animSampleJointTransform(void *unusedModel, Track *track, Sample *position,
    Sample *rotation, Sample *scale, s16 nodeIndex, f32 frame)
{
    Channels *nodeChannels;
    Channels *allNodeChannels;
    s32 channelCount = track->format & 15;
    s32 sampledChannels = track->flags & 7;
    s32 interpolationMode;
    s32 channelIndex;
    s32 isOffsetMarkerAbsent;
    if (channelCount == 1) {
        return 0;
    }
    if (channelCount == 2) {
        allNodeChannels = track->channels;
        nodeChannels = (Channels *)((u32)allNodeChannels + (u32)(s32)nodeIndex * sizeof(Channels2));
        if (nodeChannels == 0) {
            return 0;
        }
        isOffsetMarkerAbsent = strncmp((char *)nodeChannels, "POF0", 4) != 0;
        if (isOffsetMarkerAbsent == 0) {
            return 0;
        }
        track->channels = nodeChannels;
        channelIndex = 0;
        interpolationMode = (track->format >> 6) & 1;
        motionInitTrackReader(track, frame);
        if (track->flags & 1) {
            if (position != 0 && nodeChannels->two.keys[0] != 0) {
                motionSampleTranslation(&position->value, interpolationMode);
            } else {
                sampledChannels &= 0xFFFE;
            }
            channelIndex = 1;
        }
        if (sampledChannels & 2) {
            if (rotation != 0 && nodeChannels->two.keys[channelIndex] != 0) {
                motionSampleRotation(&rotation->value, interpolationMode);
            } else {
                sampledChannels &= 0xFFFD;
            }
            channelIndex++;
        }
        if (sampledChannels & 4) {
            if (scale != 0 && nodeChannels->two.keys[channelIndex] != 0) {
                motionSampleScale(&scale->value, interpolationMode);
            } else {
                sampledChannels &= 0xFFFB;
            }
        }
        track->channels = allNodeChannels;
    } else if (channelCount == 3) {
        allNodeChannels = track->channels;
        nodeChannels = (Channels *)((u32)allNodeChannels + (u32)(s32)nodeIndex * sizeof(Channels3));
        if (nodeChannels == 0) {
            return 0;
        }
        isOffsetMarkerAbsent = strncmp((char *)nodeChannels, "POF0", 4) != 0;
        if (isOffsetMarkerAbsent == 0) {
            return 0;
        }
        track->channels = nodeChannels;
        channelIndex = 0;
        interpolationMode = (track->format >> 6) & 1;
        motionInitTrackReader(track, frame);
        if (track->flags & 1) {
            if (position != 0 && nodeChannels->three.keys[0] != 0) {
                motionSampleTranslation(&position->value, interpolationMode);
            } else {
                sampledChannels &= 0xFFFE;
            }
            channelIndex = 1;
        }
        if (sampledChannels & 2) {
            if (rotation != 0 && nodeChannels->three.keys[channelIndex] != 0) {
                motionSampleRotation(&rotation->value, interpolationMode);
            } else {
                sampledChannels &= 0xFFFD;
            }
            channelIndex++;
        }
        if (sampledChannels & 4) {
            if (scale != 0 && nodeChannels->three.keys[channelIndex] != 0) {
                motionSampleScale(&scale->value, interpolationMode);
            } else {
                sampledChannels &= 0xFFFB;
            }
        }
        track->channels = allNodeChannels;
    } else {
        return 0;
    }
    return sampledChannels;
}
