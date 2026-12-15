#pragma once

#include "PhysicalDelivery.h"
#include <algorithm>

namespace Legacy::Cricket::Live
{
using Physical::Vec;
using Physical::FBallState;
using Physical::FSample;
constexpr double FrameStep = 1./120;
constexpr double Crease = 1005.84-121.92;
enum class EPlay { Delivery, Chase, Gather, Return, Control, Dead, Review };
enum class EReason { None, Timeout, OverthrowBoundary, Illegal, Unsupported, Invalid };

struct FAgent
{
    Vec P{}, V{}, Home{}, Goal{}, Facing{1,0,0};
    int Id = 0;
    double Speed = 650, Delay = .2, Skill = .5, Hands = .5, Arm = .5, Accuracy = .5;
    double Retry = 0;
    CRICKETSIMULATION_API void Move(double Seconds);
    CRICKETSIMULATION_API bool Reach(const FBallState& Ball,double Age,bool Catch,bool& Secure) const;
};

struct FPair
{
    double X[2]{916,-924}, Velocity[2]{}, Pace[2]{680,680};
    int Runs = 0;
    double Wait = 0;
    bool GroundBat=false;
    double Reach(int I,int Sign) const
    {
        if (!GroundBat || !Going || Destination(I)!=Sign || Velocity[I]*Sign<=0) return 0;
        return 55*std::clamp((Sign*X[I]-680.)/135.,0.,1.);
    }
    bool Safe(int I,int Sign) const { return X[I]*Sign+Reach(I,Sign)>Crease; }
    bool Going = false, Back = false, Declined = false;
    int Destination(int Index) const { return ((Index+Runs)%2 ? 1 : -1)*(Back ? -1 : 1); }
    bool Crossed() const { return (Runs%2 ? X[0]>X[1] : X[0]<X[1]); }
    CRICKETSIMULATION_API bool Tick(double Seconds);
    CRICKETSIMULATION_API int Exposed(int Sign) const;
};

struct FFieldFrame
{
    FBallState Ball;
    FPair Pair;
    std::array<Vec,11> Position{}, Direction{};
    double Time = 0;
    int Primary = -1, Backup = -1, Held = -1, Target = 0, Throws = 0;
    EPlay Play = EPlay::Delivery;
    bool Air = false, Grounded = false, Celebrate = false;
};

struct FLiveConfig
{
    double Straight = 7350, Square = 6750;
    int Bowler = 0, Promote = 0, Position = -1;
    Vec Placement{};
    int Surface = 0;
    bool Full=false, Defensive=false;
    bool StandUpToMedium = false;
};

struct FOutcome
{
    FDecision Decision{};
    int Attempts = 0, Drops = 0, Missed = 0, Pickups = 0, Throws = 0, KeeperTakes = 0, Overthrows = 0;
    bool FreeHit = false, Pad = false, StumpAttempt = false, Direct = false;
    double ThrowTime=0, BoundaryTime=0;
    int AtRelease=0, AtRope=0, ThrowId=0;
    bool Crossed=false, Misfield=false;
    EReason Review = EReason::None;
};

struct FKeeper
{
    static Vec Start(bool Medium,bool Up=false) { return Vec(Medium ? (Up ? 1155 : 1480) : 1960,0,0); }
    static bool CanStump(ECall Call,bool FreeHit,bool Running,bool Behind)
    { return !Running && Behind && !FreeHit && Call!=ECall::NoBall; }
};

class CRICKETSIMULATION_API FLiveBall
{
public:
    // Generate a bounded physical recording. Publication to the scorebook is a separate one-shot step.
    bool Prepare(const FScorebook& Book,const FLiveConfig& Config = {});
    bool Commit(FScorebook& Book);
    const FFieldFrame& At(double Time) const;
    const FFieldFrame& Last() const { return Tape.back(); }
    const Physical::FDeliveryLab& Delivery() const { return Lab; }
    const FSample& Contact() const { return Lab.Now(); }
    const FOutcome& Result() const { return Outcome; }
    const FAgent& Agent(int I) const { return Field[I]; }
    int Batter(int I) const { return Batters[I]; }
    int Innings() const { return Inning; }
    double Duration() const { return Last().Time; }
    bool Posted() const { return Published; }
    static bool LegalField(const std::array<Vec,11>& Places,bool Left,bool Powerplay);
    static int Award(bool Throw,int Allowance,int Runs,bool Crossed)
    { return Throw ? Allowance+Runs+int(Crossed) : std::max(Allowance,Runs+int(Crossed)); }
    static int Boundary(const FBallState& Ball,double Rx,double Ry,bool Bat,bool Grounded);
    static bool LegBefore(ECall Call,bool FreeHit,double PitchY,double ImpactY,
        bool Left,bool Played,bool ProjectedHit,bool BatFirst);
    static bool Eligible(ECall Call,bool FreeHit,EDismissal W);
    static bool BreakEnd(FDecision& Decision,const FPair& Runners,int Sign,int Fielder);
private:
    Physical::FDeliveryLab Lab;
    std::vector<FFieldFrame> Tape;
    std::array<FAgent,11> Field;
    FLiveConfig Ground;
    ECode Code=ECode::Original;
    FOutcome Outcome;
    FFieldFrame F;
    int Batters[2]{}, Inning=0, Sequence=0, MatchId=0, Needed=0, Thrower=-1;
    double Age=0, Hold=0, Risk=0, ThrowAge=0, LastCall=0;
    bool Published=false, Possession=false, Released=false;
    unsigned NoiseState=0;
    void Snapshot();
    void Resolve();
    void Finish(EReason Why=EReason::None);
    void Think();
    void Collect();
    void Launch();
    void ChaseBall();
    void ReturnPlayers();
    double Noise();
};
}
