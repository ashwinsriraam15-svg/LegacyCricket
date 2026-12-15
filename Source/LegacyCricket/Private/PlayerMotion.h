#pragma once
#include "LiveBall.h"

// Immutable, frame-local input. A skeletal adapter can bind its own shape, sockets and IK.
struct FPlayerMotion
{
    const Legacy::Cricket::Physical::FPlan& Plan;
    const Legacy::Cricket::Physical::FSample& Sample;
    const Legacy::Cricket::Live::FFieldFrame& Field;
    FVector Feet, Facing;
    double Speed, Time, ReleaseTime, Extension;
    int Player, Slot;
    bool DeliveryPose, Celebrate;
    double SinceContact=-1, SinceThrow=-1;
    FVector ThrowOrigin=FVector::ZeroVector;
    bool Securing=false;
};

struct FPlayerBinding
{
    FName Stance, BatSocket, BallSocket, LeftFoot, RightFoot;
    FVector Proportions{1.,1.,1.};
    int Player=0;
};

struct IPlayerMotionSink
{
    virtual ~IPlayerMotionSink()=default;
    virtual void ApplyMotion(const FPlayerMotion& Frame)=0;
};
