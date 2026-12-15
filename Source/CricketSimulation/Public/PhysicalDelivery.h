#pragma once

#include "Scorebook.h"
#include "Math/Vector.h"
#include "Math/Quat.h"

namespace Legacy::Cricket::Physical
{
using Vec = FVector3d;
constexpr double Dt = 1.0/480;
constexpr double Surface = 1.5, End = 1005.84;
constexpr double Kmh(double Speed) { return Speed*.036; }
constexpr double CmSec(double Speed) { return Speed/.036; }

enum class EResponse { Waiting, Block, Drive, Leave, Cover, OnDrive, Loft };
enum class EContact { None, Middle, Mistimed, Inside, Outside, Top };
enum class EResult { Live, Bowled, Dot, NeedsFielding, Unsupported, Timeout };
enum class EStage { Ready, Running, Stride, Release, Flight, Bounce, Attempt, Contact, Passed, Rolling, Complete, Return };

struct FSurface
{
    double Hardness = .76, Restitution = .62, Friction = .29, Grass = .2, Moisture = .1;
    static FSurface Soft() { return {.32,.47,.43,.48,.58}; }
    static FSurface Firm() { return {.95,.73,.19,.09,.03}; }
};

struct FBallSpec
{
    double Radius = 3.59, Kg = .158, Gravity = 981, Drag = .47;
};

struct FActionProfile
{
    int Player = 0;
    double Stride = 255, Trigger = 14, Lift = .76, Follow = .32;
    bool Left = false;
};

struct FIntent
{
    double Speed = 135, Line = 0, Length = 520, Height = 220, RunUp = 1350;
    double ErrorScale = 1;
    Vec Omega{0,-51,5}, Seam{0,1,0};
    bool Medium = false;
    static FIntent Pace(bool MediumPace)
    {
        FIntent I;
        I.Medium = MediumPace;
        if (MediumPace) { I.Speed = 112; I.RunUp = 980; I.Omega.Y = -35; }
        return I;
    }
};

struct FBallState
{
    Vec P{}, V{}, Spin{}, Seam{0,1,0};
    bool Rolling = false;
    CRICKETSIMULATION_API void Fly(const FBallSpec& Spec,double Seconds);
    CRICKETSIMULATION_API void Ground(const FBallSpec& Spec,const FSurface& Pitch);
};

struct FBatPose
{
    Vec Grip{};
    double Angle = 0, Face = 0;
    FQuat Rotation() const { return FQuat(Vec(0,0,1),Face)*FQuat(Vec(0,1,0),Angle); }
    Vec Blade() const { return Grip + Rotation().RotateVector(Vec(0,0,-54)); }
};

struct FSample
{
    double Time = 0, Age = 0, Foot = 0;
    FBallState Ball;
    FBatPose Bat;
    Vec Bowler{}, Hand{};
    EStage Stage = EStage::Ready;
    EResponse Response = EResponse::Waiting;
    EContact Edge = EContact::None;
    EResult Result = EResult::Live;
    double BounceX = 0, BounceSpeed = 0, ContactAge = 0, Flight = 0;
    bool Bounced = false, Hit = false, Stumps = false, Miss = false;
};

struct FPlan
{
    FIntent Intent;
    FBallSpec Spec;
    FSurface Pitch;
    FActionProfile Bowling, Batting;
    int Accuracy = 70, Technique = 70, Timing = 70, Aggression = 55;
    unsigned Seed = 1;
    bool LiveField = false, MatchPlay = false, SpinBowling = false;
    int Matchup=50, Focus=50;
    double GapYaw=0;
    double Pressure = 0, FootError = 0;
    int Power = 50;
    CRICKETSIMULATION_API static FPlan From(const FProfile& Bowler,const FProfile& Batter,unsigned Trial);
};

class CRICKETSIMULATION_API FDeliveryLab
{
public:
    void Reset(const FPlan& Input);
    void Advance(double Seconds);
    const FSample& Now() const { return Tape.back(); }
    const FSample& At(double Seconds) const;
    const FPlan& Plan() const { return Config; }
    FSample FollowThrough(double Seconds) const;
    bool Done() const { return Now().Time >= Finish; }
    bool Commit(FScorebook& Destination);
    bool Recorded() const { return Posted; }
    size_t Capacity() const { return Tape.capacity(); }
    double ReleaseAt() const { return Release; }
    Vec ReleaseVelocity() const { return Initial; }
    static bool HitsWicket(Vec A,Vec B,double Radius);
    static bool Strike(FBallState& Ball,Vec Old,const FBatPose& Before,const FBatPose& Bat,
        const FBallSpec& Spec,EResponse Shot,EContact* Edge = nullptr,bool Left = false,double Transfer=1);
private:
    FPlan Config;
    std::vector<FSample> Tape;
    double Accumulator = 0, Release = 0, Finish = 0, DecisionAt = 0, SwingAt = 0, Aim = 0;
    Vec Initial{};
    unsigned Rng = 0;
    double Offset = 0, Face = 0, Swing = 0;
    bool Posted = false;
    double Noise();
    void Step();
    void Pose(FSample& F);
    void Respond(FSample& F);
    void Travel(FSample& F,const FSample& Prev);
};
}
