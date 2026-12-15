#include "LiveBall.h"
#include <algorithm>
#include <cmath>

namespace Legacy::Cricket::Live
{
using Physical::End;
using Physical::EResponse;
using W = EDismissal;
static Vec Flat(Vec V) { V.Z=0; return V; }
static double Range(Vec A, Vec B) { return (A-B).Size2D(); }
static double Clamp(double X) { return std::clamp(X,0.,1.); }

void FAgent::Move(double Seconds)
{
    const Vec D = Flat(Goal-P);
    const double Accel = 560+Skill*260;
    const Vec Desired = D.GetSafeNormal()*std::min(Speed,sqrt(2*Accel*D.Size()));
    V += (Desired-V).GetClampedToMaxSize(Accel*Seconds);
    P += V*Seconds;
    Retry = std::max(0.,Retry-Seconds);
}

bool FAgent::Reach(const FBallState& Ball,double Age,bool Catch,bool& Secure) const
{
    Secure=false;
    const Vec D = Ball.P-P;
    const double RangeCm = D.Size2D(), BallSpeed = Ball.V.Size();
    if (Age<Delay || Retry>0 || Ball.P.Z>199+Hands*35 || Ball.P.Z<0) return false;
    const double FacingScore = Vec::DotProduct(D.GetSafeNormal2D(),Facing);
    const double Radius = 53+23*Skill-std::max(0.,Ball.P.Z-165)*.36;
    if (RangeCm>Radius || (FacingScore<-.25 && RangeCm>26)) return false;
    // Hands need time to close. Fast, high or oblique reaches are harder to control.
    const double Challenge = BallSpeed/5200.+std::max(0.,Ball.P.Z-125)/220.+
        RangeCm/285.+(1-FacingScore)*.12+V.Size()/3500.;
    Secure = Challenge < (Catch ? .56+.83*Hands : .81+.75*Skill);
    return true;
}

bool FPair::Tick(double Seconds)
{
    Wait = std::max(0.,Wait-Seconds);
    if (!Going) return false;
    bool Both=true;
    for (int I=0; I<2; ++I)
    {
        const double Gap = Destination(I)*922-X[I];
        const double Want = std::copysign(std::min(Pace[I],sqrt(1600*std::abs(Gap))),Gap);
        Velocity[I] += std::clamp(Want-Velocity[I],-800*Seconds,800*Seconds);
        X[I] += Velocity[I]*Seconds;
        Both &= X[I]*Destination(I)>=Crease+3;
    }
    if (!Both) return false;
    const bool Count = !Back;
    if (Count) ++Runs;
    else Declined=true;
    Back=Going=false;
    Wait=.43;
    Velocity[0]=Velocity[1]=0;
    return Count;
}

int FPair::Exposed(int Sign) const
{
    // With both runners in transit the crossed pair owns opposite grounds.
    if (std::max(X[0]*Sign,X[1]*Sign)>=Crease) return -1;
    return X[0]*Sign>X[1]*Sign ? 0 : 1;
}

bool FLiveBall::BreakEnd(FDecision& D,const FPair& Pair,int Sign,int Fielder)
{
    const int Victim=Pair.Exposed(Sign);
    if (!Pair.Going || Victim<0) return false;
    D.Ball.Wicket=Victim ? W::RunOutPartner : W::RunOutStriker;
    D.Ball.Runs=Pair.Runs;
    D.Ball.Crossed=Pair.Crossed();
    D.Fielder=Fielder;
    return true;
}

bool FLiveBall::Eligible(ECall Call,bool FreeHit,W Out)
{
    if (Out==W::None || Out==W::RunOutStriker || Out==W::RunOutPartner) return true;
    if (Call==ECall::NoBall || FreeHit) return false;
    return Call==ECall::Legal || Out==W::Stumped;
}

int FLiveBall::Boundary(const FBallState& Ball,double Rx,double Ry,bool Bat,bool Grounded)
{
    const double X=Ball.P.X/Rx,Y=Ball.P.Y/Ry;
    if (X*X+Y*Y<1) return 0;
    // Outside in the air remains live until grounded beyond the rope.
    if (Ball.P.Z>Physical::Surface+3.6 && !Ball.Rolling) return 0;
    return Bat && !Grounded ? 6 : 4;
}

double FLiveBall::Noise()
{
    NoiseState = NoiseState*1664525u+1013904223u;
    return NoiseState/2147483648.-1;
}

const FFieldFrame& FLiveBall::At(double Time) const
{
    return Tape[static_cast<size_t>(std::clamp(Time/FrameStep+.5,0.,double(Tape.size()-1)))];
}

void FLiveBall::Snapshot()
{
    F.Time=Tape.size()*FrameStep;
    for (int J=0; J<11; ++J)
    {
        F.Position[J]=Field[J].P;
        F.Direction[J]=Field[J].Facing;
    }
    Tape.push_back(F);
}

bool FLiveBall::Prepare(const FScorebook& Book,const FLiveConfig& Config)
{
    Tape.clear();
    if (!Book.Live() || !std::isfinite(Config.Straight) || !std::isfinite(Config.Square) ||
        Config.Surface<0 || Config.Surface>2 || Config.Straight<5500 || Config.Square<5500 ||
        Config.Position>=11 || (Config.Position>=0 && (Config.Position<2 ||
        Config.Placement.ContainsNaN() || Config.Placement.Size2D()>=std::min(Config.Square,Config.Straight)-100))) return false;
    Inning=Book.Side();
    const auto& Setup=Book.Fixture();
    const auto& C=Book.Card(Inning);
    const auto& S=Inning ? Book.Match().Second() : Book.Match().First();
    const auto& Attack=Setup.Teams[1-Inning];
    const auto& Bat=Setup.Teams[Inning];
    Batters[0]=C.Order[S.Striker-1]; Batters[1]=C.Order[S.Partner-1];
    Sequence=int(Book.History().size());
    MatchId=Setup.MatchId;
    const unsigned Key=Setup.Seed*997u+Sequence+1;
    NoiseState=Key*2654435761u;
    int Bowler=Config.Bowler;
    if (Bowler && !Book.CanBowl(Bowler)) return false;
    if (Config.Promote && std::find(C.Order.begin()+S.Wickets+2,C.Order.end(),Config.Promote)==C.Order.end()) return false;
    if (!Bowler)
    {
        double Best=-1.e6;
        for (int Id : Attack.Options)
        {
            if (!Book.CanBowl(Id)) continue;
            const auto& P=*Attack.Find(Id);
            const double Value=P.Accuracy+P.Pace*.3-C.Bowl.at(Id).Balls*.6+Noise()*7;
            if (Value>Best) { Best=Value; Bowler=Id; }
        }
    }
    if (!Bowler) return false;
    Ground=Config;
    Tape.clear();
    Tape.reserve(4800);
    F={}; Outcome={}; Published=Possession=Released=false;
    Thrower=-1;
    Age=Hold=ThrowAge=LastCall=0;
    Outcome.FreeHit=C.FreeHit;
    auto& D=Outcome.Decision;
    D.Bowler=Bowler;
    D.Promote=Config.Promote;
    const auto& Striker=*Bat.Find(Batters[0]);
    const auto& Partner=*Bat.Find(Batters[1]);
    const auto& B=*Attack.Find(Bowler);
    const double Pressure=Inning ? std::clamp((Book.RequiredRate()-7)*3,-15.,24.) :
        (Book.Match().BallLimit()-S.LegalBalls<=12 ? 11 : 0);
    Risk=Clamp((Striker.Aggression+Partner.Intelligence+Pressure-S.Wickets*3)/160.);
    F.Pair.Pace[0]=470+Striker.Running*3.5;
    F.Pair.Pace[1]=470+Partner.Running*3.5;
    auto Plan=Physical::FPlan::From(B,Striker,Key);
    Plan.LiveField=true;
    Plan.Pressure=Pressure+(C.FreeHit ? 22 : 0);
    Plan.Pitch=Config.Surface==1 ? Physical::FSurface::Soft() :
        Config.Surface==2 ? Physical::FSurface::Firm() : Physical::FSurface{};
    Plan.Intent.Line=Noise()*48 + Noise()*(100-B.Accuracy)*1.25;
    Plan.Intent.Length=std::clamp(490+Noise()*250+Noise()*100,240.,840.);
    Plan.Intent.ErrorScale=1.3;
    // Front heel is 64 cm behind the hip at release. Positive error moves it forward.
    Plan.FootError=Noise()*(100-B.Accuracy)*.80;
    if (-842-64+Plan.FootError>=-Crease) D.Ball.Call=ECall::NoBall;
    Lab.Reset(Plan);
    std::array<int,11> Ids{Bowler,Attack.Keeper};
    int N=2;
    for (int Id : Attack.Order) if (Id!=Bowler && Id!=Attack.Keeper) Ids[N++]=Id;
    const Vec Places[]={{-842,-59,0},FKeeper::Start(Plan.Intent.Medium,Config.StandUpToMedium),{1530,-275,0},
        {560,-2110,0},{-1040,-1700,0},{-2390,-590,0},{-2310,910,0},
        {-280,2190,0},{1420,2050,0},{-5350,-2540,0},{-5150,2820,0}};
    for (int J=0; J<11; ++J)
    {
        auto& A=Field[J];
        A=FAgent{};
        const auto& P=*Attack.Find(Ids[J]);
        A.Id=P.Id;
        A.Home=Places[J];
        if (J>=2 && Striker.LeftHanded) A.Home.Y*=-1;
        if (J==Config.Position) A.Home=Flat(Config.Placement);
        A.P=A.Goal=A.Home;
        A.Skill=(J==1 ? P.Keeping : P.Fielding)*.01;
        A.Hands=(J==1 ? P.Keeping : P.Catching)*.01;
        A.Speed=460+P.Running*2+A.Skill*125;
        A.Delay=(J==1 ? .115 : .25)-.09*A.Skill;
        A.Arm=(P.Power+P.Fielding)/200.;
        A.Accuracy=(P.Accuracy+P.Fielding)/200.;
        A.Facing=(Vec(850,0,0)-A.P).GetSafeNormal();
    }
    while (!Lab.Now().Hit && !Lab.Now().Miss && Lab.Now().Result==Physical::EResult::Live)
        Lab.Advance(Physical::Dt);
    const auto& Touch=Contact();
    for (double T=0; T<Touch.Time-FrameStep*.5; T+=FrameStep)
    {
        const auto& Sample=Lab.At(T);
        F.Ball=Sample.Ball;
        Field[0].P=Flat(Sample.Bowler);
        if (Sample.Age>.12)
        {
            auto& Keeper=Field[1];
            Keeper.Goal.Y=std::clamp(Sample.Ball.P.Y+Sample.Ball.V.Y*.15,-120.,120.);
            Keeper.Move(FrameStep);
        }
        Snapshot();
    }
    F.Ball=Touch.Ball;
    Field[0].P=Flat(Touch.Bowler);
    Field[0].Home=Vec(-842-Plan.Intent.RunUp,Plan.Bowling.Left ? 59 : -59,0);
    D.Shot=Touch.Response>=EResponse::Cover || Touch.Response==EResponse::Drive ?
        EShotPlan::Attack : EShotPlan::Protect;
    D.Risk=int(Risk*100);
    F.Air=Touch.Hit;
    F.Play=EPlay::Chase;
    if (Touch.Miss && D.Ball.Call==ECall::Legal && std::abs(F.Ball.P.Y)>88)
        D.Ball.Call=ECall::Wide;
    if (Touch.Miss && D.Shot==EShotPlan::Attack)
        F.Pair.X[0]=916-std::max(0.,Touch.Foot-14)*4.2;
    Needed=Inning ? Book.Target()-int(S.Total())-(D.Ball.Call!=ECall::Legal) : 10000;
    if (!Touch.Miss && !Touch.Hit) Finish(EReason::Unsupported);
    else if (Needed<=0) Finish();
    else Resolve();
    Snapshot();
    if (Outcome.Review==EReason::None) ReturnPlayers();
    return true;
}

void FLiveBall::Think()
{
    const Vec Point=Flat(F.Ball.P);
    const Vec Velocity=Flat(F.Ball.V);
    const bool Thrown=F.Throws>0;
    double First=1.e9,Second=1.e9;
    int Lead=-1,Backup=-1;
    for (int J=0; J<11; ++J)
    {
        auto& A=Field[J];
        if (F.Held==J) continue;
        const int Sign=J==0 ? -1 : 1;
        const Vec Post(Sign*End,0,0);
        A.Goal=J<2 ? Post+Vec(40*Sign,38,0) : A.Home;
        if (Thrown && J<2 && Sign==F.Target) A.Goal=Post+Velocity.GetSafeNormal()*59;
        if (J==Thrower && ThrowAge<.4) continue;
        // Re-evaluate a short horizon from the observed state at 15 Hz.
        const double Horizon=std::clamp(Range(A.P,Point)/(A.Speed+Velocity.Size()),.045,1.25);
        Vec Future=Point+Velocity*Horizon;
        if (F.Ball.Rolling) Future=Point+Velocity*Horizon*std::max(.25,1-88*Horizon/std::max(1.,Velocity.Size()));
        const double ETA=Range(A.P,Future)/A.Speed+A.Delay+(A.Retry>0 ? .7 : 0);
        if (ETA<First) { Second=First; Backup=Lead; First=ETA; Lead=J; }
        else if (ETA<Second) { Second=ETA; Backup=J; }
    }
    F.Primary=Lead; F.Backup=Backup;
    if (F.Held<0)
    {
        for (int J : {Lead,Backup})
        {
            if (J<0) continue;
            auto& A=Field[J];
            if (Thrown && J<2 && F.Target==(J ? 1 : -1) && Vec::DotProduct(Point-Vec(F.Target*End,0,0),Velocity)<0) continue;
            double T=std::clamp(Range(A.P,Point)/(A.Speed+Velocity.Size()),0.,1.15);
            if (F.Ball.Rolling) T*=std::max(.2,1.-95*T/std::max(1.,Velocity.Size()));
            A.Goal=Point+Velocity*T;
            if (J==Backup) A.Goal+=Velocity.GetSafeNormal()*360;
            const double R=std::hypot(A.Goal.X/Ground.Straight,A.Goal.Y/Ground.Square);
            if (R>.985) A.Goal*=.985/R;
        }
    }
    if (Age<.31 || F.Pair.Wait>0 || F.Pair.Declined || F.Pair.Runs>=4) return;
    if (!F.Pair.Going && F.Held<0 && !Thrown && Age-LastCall>.19)
    {
        LastCall=Age;
        const double BatTime=1770/std::min(F.Pair.Pace[0],F.Pair.Pace[1])+.52;
        const double Flight=std::min(Range(Point,Vec(End,0,0)),Range(Point,Vec(-End,0,0)))/
            (1740+1280*Field[Lead].Arm)+(1-Field[Lead].Accuracy)*.24;
        const double Margin=First+Flight+.36-BatTime;
        const bool InAir=F.Air && F.Ball.P.Z>190;
        const bool Safe=Margin>.32-1.05*Risk && (!InAir || First>1.35);
        if (Safe && Range(Point,Vec(900,0,0))>480)
        {
            F.Pair.Going=true;
            F.Pair.Back=false;
        }
    }
    if (F.Pair.Going && !F.Pair.Back && !F.Pair.Crossed() && !Thrown &&
        (F.Held>=0 || First<.35) && std::abs(F.Pair.X[0])>500)
        F.Pair.Back=true;
}

void FLiveBall::Finish(EReason Why)
{
    auto& D=Outcome.Decision;
    Outcome.Review=Why;
    if (!D.Boundary && D.Ball.Wicket!=W::Caught) D.Ball.Runs=F.Pair.Runs;
    if (!Contact().Hit && D.Ball.Runs && D.Ball.Call!=ECall::Wide)
        D.Ball.Credit=Outcome.Pad ? ECredit::LegBye : ECredit::Bye;
    if (!Eligible(D.Ball.Call,Outcome.FreeHit,D.Ball.Wicket)) Outcome.Review=EReason::Illegal;
    F.Play=Outcome.Review==EReason::None ? EPlay::Dead : EPlay::Review;
    F.Celebrate=D.Ball.Wicket!=W::None && F.Play==EPlay::Dead;
}

void FLiveBall::Launch()
{
    auto& A=Field[F.Held];
    const auto& Pair=F.Pair;
    const double TimeA=std::abs(Pair.X[0]-Pair.Destination(0)*Crease)/Pair.Pace[0];
    const double TimeB=std::abs(Pair.X[1]-Pair.Destination(1)*Crease)/Pair.Pace[1];
    F.Target=Pair.Going ? Pair.Destination(TimeA>TimeB ? 0 : 1) : (A.P.X>0 ? 1 : -1);
    const Vec Aim(F.Target*End,0,44);
    const double Distance=Range(F.Ball.P,Aim);
    const double Flight=std::max(.16,Distance/(1740+1280*A.Arm));
    const double Spread=(1-A.Accuracy)*(.014*Distance+8);
    Vec Delta=Aim-F.Ball.P+Vec(0,Noise()*Spread,Noise()*Spread);
    Delta.Z+=.5*981*Flight*Flight;
    F.Ball.V=Delta/Flight;
    F.Ball.Rolling=false;
    F.Ball.Spin=Vec(0,25,3);
    F.Play=EPlay::Return;
    Thrower=F.Held;
    F.Held=-1;
    F.Throws=++Outcome.Throws;
    Hold=ThrowAge=0;
    F.Air=Possession=false;
}

void FLiveBall::Collect()
{
    auto& D=Outcome.Decision;
    if (F.Held>=0)
    {
        auto& A=Field[F.Held];
        Hold+=FrameStep;
        const int Sign=A.P.X>=0 ? 1 : -1;
        const Vec Post(Sign*End,0,0);
        const bool Keeper=F.Held==1;
        const bool Close=Range(A.P,Post)<94;
        const bool Stump=Keeper && !F.Throws && !F.Pair.Going && F.Pair.X[0]<Crease &&
            FKeeper::CanStump(D.Ball.Call,Outcome.FreeHit,false,A.P.X>End-100);
        const bool Break=Stump || (F.Pair.Going && F.Pair.Exposed(Sign)>=0);
        if (Break && Range(A.P,Post)<1100)
        {
            A.Goal=Post+Vec(Sign*34,20,0);
            Outcome.StumpAttempt |= Stump;
        }
        else A.Goal=A.P;
        const double Lift=Clamp(Hold/.24);
        const Vec Hand=A.P+Vec(0,0,62+Lift*86);
        const Vec Goal=Close && Break ? Post+Vec(0,0,60) : Hand;
        F.Ball.P+=(Goal-F.Ball.P).GetClampedToMaxSize(FrameStep*980);
        F.Ball.V=Vec::ZeroVector;
        if (Hold<.13) return;
        if (!Possession)
        {
            Possession=true;
            if (F.Air && Eligible(D.Ball.Call,Outcome.FreeHit,W::Caught))
            {
                D.Fielder=A.Id;
                D.Ball.Wicket=W::Caught;
                Finish();
                return;
            }
            F.Air=false;
            F.Play=EPlay::Control;
        }
        if (Close && Break && Range(F.Ball.P,Post)<6 && F.Ball.P.Z<74)
        {
            F.Target=Sign;
            if (Stump) { D.Ball.Wicket=W::Stumped; D.Fielder=A.Id; Finish(); }
            else if (BreakEnd(D,F.Pair,Sign,A.Id)) Finish();
            return;
        }
        if (Hold<.28+(1-A.Skill)*.2) return;
        if (Break && Range(A.P,Post)<1100) return;
        if (F.Pair.Going && F.Throws>=2) return;
        if (F.Throws>0 && (!F.Pair.Going || Close)) { if (!F.Pair.Going) Finish(); return; }
        if (!F.Pair.Going && (Keeper || Close || F.Held==0)) { Finish(); return; }
        Launch();
        return;
    }

    for (int J=0; J<11; ++J)
    {
        if (J==Thrower && ThrowAge<.42) continue;
        auto& A=Field[J];
        bool Secure=false;
        if (std::hypot(A.P.X/Ground.Straight,A.P.Y/Ground.Square)>=1) continue;
        if (!A.Reach(F.Ball,Age,F.Air,Secure)) continue;
        if (F.Air && Eligible(D.Ball.Call,Outcome.FreeHit,W::Caught)) ++Outcome.Attempts;
        if (!Secure)
        {
            if (F.Air && Eligible(D.Ball.Call,Outcome.FreeHit,W::Caught)) ++Outcome.Drops;
            else ++Outcome.Missed;
            A.Retry=.35;
            // A real deflection off the unsuccessful reach. Still catchable before grounding.
            F.Ball.V*=.51;
            F.Ball.V.Y+=Noise()*350;
            F.Ball.V.Z=std::abs(F.Ball.V.Z)*.35;
            F.Ball.Rolling=false;
            continue;
        }
        if (J==1) ++Outcome.KeeperTakes;
        ++Outcome.Pickups;
        F.Held=J;
        F.Play=EPlay::Gather;
        Hold=0;
        Possession=false;
        A.Goal=A.P;
        F.Ball.V=Vec::ZeroVector;
        return;
    }
}

void FLiveBall::ChaseBall()
{
    auto& B=F.Ball;
    auto& D=Outcome.Decision;
    const auto& Plan=Lab.Plan();
    for (int Sub=0; Sub<4; ++Sub)
    {
        const Vec Old=B.P;
        if (B.Rolling)
        {
            const double Decel=110+90*Plan.Pitch.Grass+70*Plan.Pitch.Moisture;
            B.V=B.V.GetSafeNormal()*std::max(0.,B.V.Size()-Physical::Dt*Decel);
            B.P+=B.V*Physical::Dt;
        }
        else B.Fly(Plan.Spec,Physical::Dt);

        if (!F.Throws && !Contact().Hit && Old.X<951 && B.P.X>=951 &&
            std::abs(B.P.Y-(Plan.Batting.Left ? -28 : 28))<10 && B.P.Z<62)
        {
            if (Contact().Response==EResponse::Leave) { Finish(EReason::Unsupported); return; }
            Outcome.Pad=true;
            B.V=Vec(-.18*B.V.X,B.P.Y*15,110);
        }
        if (!Released && !F.Throws && !Outcome.Pad && Physical::FDeliveryLab::HitsWicket(Old,B.P,Plan.Spec.Radius))
        {
            if (Eligible(D.Ball.Call,Outcome.FreeHit,W::Bowled))
            {
                D.Ball.Wicket=W::Bowled;
                F.Target=1;
                Finish();
                return;
            }
            Released=true;
            B.V*=.4;
        }
        if (F.Throws && Physical::FDeliveryLab::HitsWicket(
            Vec(Old.X*F.Target,Old.Y,Old.Z),Vec(B.P.X*F.Target,B.P.Y,B.P.Z),Plan.Spec.Radius)
            && BreakEnd(D,F.Pair,F.Target,Field[Thrower].Id))
        {
            Outcome.Direct=true;
            Finish();
            return;
        }
        if (F.Throws && (Old.X*F.Target<=End+120 && B.P.X*F.Target>End+120)) ++Outcome.Overthrows;
        const int Award=Boundary(B,Ground.Straight,Ground.Square,Contact().Hit,F.Grounded);
        if (Award)
        {
            if (F.Throws) { Finish(EReason::OverthrowBoundary); return; }
            D.Boundary=true;
            D.Ball.Runs=Award;
            Finish();
            return;
        }
        if (B.P.Z<=Physical::Surface+Plan.Spec.Radius && B.V.Z<0)
        {
            auto Turf=Plan.Pitch;
            if (std::abs(B.P.Y)>152 || std::abs(B.P.X)>1300)
            {
                Turf.Restitution=.46;
                Turf.Friction=.31;
            }
            B.Ground(Plan.Spec,Turf);
            F.Grounded=true;
            F.Air=false;
        }
    }
}

void FLiveBall::Resolve()
{
    for (int Tick=0; Tick<120*24; ++Tick)
    {
        Age+=FrameStep;
        ThrowAge+=FrameStep;
        if (Tick%8==0) Think();
        for (auto& A : Field)
        {
            if (Age<A.Delay) continue;
            if (F.Held<0)
            {
                const Vec Look=Flat(F.Ball.P-A.P).GetSafeNormal();
                A.Facing=(A.Facing*.85+Look*.15).GetSafeNormal();
            }
            A.Move(FrameStep);
        }
        if (F.Pair.Tick(FrameStep) && F.Pair.Runs>=Needed) { Finish(); return; }
        if (F.Pair.Runs==0 && !F.Pair.Going && F.Pair.X[0]<916 && Age>.52+std::max(0.,Contact().Foot-18.)*.105)
            F.Pair.X[0]=std::min(916.,F.Pair.X[0]+FrameStep*190);
        if (F.Held<0) ChaseBall();
        if (F.Play==EPlay::Dead || F.Play==EPlay::Review) return;
        if (F.Ball.P.ContainsNaN() || F.Ball.V.ContainsNaN()) { Finish(EReason::Invalid); return; }
        Collect();
        if (F.Play==EPlay::Dead || F.Play==EPlay::Review) return;
        Snapshot();
    }
    Finish(EReason::Timeout);
}

void FLiveBall::ReturnPlayers()
{
    for (int Tick=0; Tick<120*18; ++Tick)
    {
        bool Home=true;
        if (Tick>75)
        {
            F.Pair.Going=false;
            for (int I=0; I<2; ++I)
            {
                const double Gap=(I ? -924 : 916)*(F.Pair.Runs%2 ? -1 : 1)-F.Pair.X[I];
                F.Pair.Velocity[I]=std::clamp(Gap*5,-550.,550.);
                F.Pair.X[I]+=F.Pair.Velocity[I]*FrameStep;
                Home &= std::abs(Gap)<3;
            }
        }
        for (int I=0; I<11; ++I)
        {
            auto& A=Field[I];
            A.Goal=A.Home;
            if (Tick>75)
            {
                A.Move(FrameStep);
                if (F.Held==I) F.Ball.P+=(A.P+Vec(0,0,110)-F.Ball.P).GetClampedToMaxSize(FrameStep*900);
            }
            Home &= Range(A.P,A.Home)<10;
        }
        Snapshot();
        if (Tick>96 && Home) break;
    }
}

bool FLiveBall::Commit(FScorebook& Book)
{
    if (Published || Tape.empty() || Outcome.Review!=EReason::None || F.Play!=EPlay::Dead ||
        !Book.Live() || Book.Fixture().MatchId!=MatchId || Book.Side()!=Inning ||
        int(Book.History().size())!=Sequence) return false;
    Published=Book.Record(Outcome.Decision);
    return Published;
}
}

