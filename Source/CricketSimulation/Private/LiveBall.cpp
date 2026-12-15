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
    if (!Going)
    {
        if (GroundBat && Wait>0)
            for (int I=0; I<2; ++I)
                X[I]+=std::clamp(-Destination(I)*920.-X[I],-Seconds*320,Seconds*320);
        return false;
    }
    bool Both=true;
    for (int I=0; I<2; ++I)
    {
        const double Gap = Destination(I)*922-X[I];
        const double Want = std::copysign(std::min(Pace[I],sqrt(1600*std::abs(Gap))),Gap);
        Velocity[I] += std::clamp(Want-Velocity[I],-800*Seconds,800*Seconds);
        X[I] += Velocity[I]*Seconds;
        Both &= GroundBat ? Safe(I,Destination(I)) : X[I]*Destination(I)>=Crease+3;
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
    if (Safe(0,Sign) || Safe(1,Sign)) return -1;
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

bool FLiveBall::LegBefore(ECall Call,bool FreeHit,double PitchY,double ImpactY,
    bool Left,bool Played,bool ProjectedHit,bool BatFirst)
{
    const int Side=Left ? -1 : 1;
    return Eligible(Call,FreeHit,W::LBW) && !BatFirst && ProjectedHit &&
        PitchY*Side<=11.43 && ImpactY*Side<=11.43 && (!Played || ImpactY*Side>=-11.43);
}

bool FLiveBall::Eligible(ECall Call,bool FreeHit,W Out)
{
    if (Out==W::None || Out==W::RunOutStriker || Out==W::RunOutPartner) return true;
    if (Call==ECall::NoBall || FreeHit) return false;
    return Call==ECall::Legal || Out==W::Stumped || Out==W::HitWicket;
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

bool FLiveBall::LegalField(const std::array<Vec,11>& Places,bool Left,bool Powerplay)
{
    int Leg=0, Behind=0, Outside=0;
    for (int J=0; J<11; ++J)
    {
        auto P=Places[J];
        if (P.ContainsNaN()) return false;
        if (P.Y*(Left ? -1 : 1)>0)
        {
            ++Leg;
            if (J!=1 && P.X+32>=Crease) ++Behind;
        }
        if (J<2) continue;
        if (std::abs(P.X)<End+32 && std::abs(P.Y)<185) return false;
        Outside+=std::hypot(std::max(0.,std::abs(P.X)-End),P.Y)>2743.2;
    }
    return Leg<=5 && Behind<=2 && Outside<=(Powerplay ? 2 : 5);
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
    Code=Setup.Code;
    const auto& C=Book.Card(Inning);
    const auto& S=Inning ? Book.Match().Second() : Book.Match().First();
    const auto& Attack=Setup.Teams[1-Inning];
    const auto& Bat=Setup.Teams[Inning];
    Batters[0]=C.Order[S.Striker-1]; Batters[1]=C.Order[S.Partner-1];
    Sequence=int(Book.History().size());
    MatchId=Setup.MatchId;
    const unsigned Key=Setup.Seed*997u+Sequence+1;
    NoiseState=Key*2654435761u;
    const auto& Opener=*Bat.Find(Batters[0]);
    const int Remaining=Book.Match().BallLimit()-S.LegalBalls;
    const bool Early=S.LegalBalls<Setup.Overs*1.8;
    const bool Late=Remaining<=Setup.Overs*1.5;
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
            double Value=P.Accuracy+P.Pace*.3-C.Bowl.at(Id).Balls*.6+Noise()*7;
            if (Config.Full)
            {
                const bool Spin=P.Style==EStyle::Spin;
                const auto& Figures=C.Bowl.at(Id);
                const double Economy=6.*Figures.Runs/std::max(6,Figures.Balls);
                Value+=(Spin ? 80-Opener.VsSpin : 80-Opener.VsPace)*.4+
                    (Early ? (Spin ? -16 : P.Pace*.16) : Late ? P.Accuracy*.24 : Spin ? 18 : 0)
                    +Figures.Wickets*3-Economy*.85;
            }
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
    F.Pair.GroundBat=Ground.Full;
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
    // Sequence the draws explicitly. Operand evaluation order is not portable.
    const double LineDraw=Noise();
    const double WidthDraw=Noise();
    const double LengthDraw=Noise();
    const double DepthDraw=Noise();
    Plan.Intent.Line=LineDraw*48 + WidthDraw*(100-B.Accuracy)*1.25;
    Plan.Intent.Length=std::clamp(490+LengthDraw*250+DepthDraw*100,240.,840.);
    Plan.Intent.ErrorScale=1.3;
    if (Config.Full)
    {
        const bool Spin=B.Style==EStyle::Spin;
        const bool Medium=Spin || B.Pace<72;
        const double Load=C.Bowl.at(Bowler).Balls*(120.-B.Stamina)/1200.;
        const bool Defend=Config.Defensive || Late || (!Early && Inning && Book.RequiredRate()>9);
        D.FieldPlan=Defend ? 1 : 0;
        if (C.FreeHit && !Book.History().empty() && Book.History().back().Striker==Batters[0])
        {
            D.FieldPlan=Book.History().back().Decision.FieldPlan;
            if (Config.Position>=0) return false;
        }
        if (!D.Promote && S.Wickets<8 && (Late || (Inning && Book.RequiredRate()>10)))
        {
            int Best=-1;
            for (int J=S.Wickets+2; J<11; ++J)
            {
                const auto& P=*Bat.Find(C.Order[J]);
                const int Value=P.Power+P.Timing+(Spin ? P.VsSpin : P.VsPace);
                if (Value>Best) { Best=Value; D.Promote=P.Id; }
            }
        }
        Plan.MatchPlay=true;
        Plan.SpinBowling=Spin;
        Plan.Matchup=Spin ? Striker.VsSpin : Striker.VsPace;
        Plan.Focus=(Striker.Confidence+Striker.Concentration)/2;
        Plan.Pressure+=Late ? 18 : Early ? 10 : 1;
        Plan.Pressure+=.17*(Plan.Focus-60)-S.Wickets*1.45;
        Plan.Intent=Physical::FIntent::Pace(Medium);
        auto& I=Plan.Intent;
        I.Speed=(Spin ? 75+.20*B.Spin : Medium ? 96+.35*B.Pace : 108+.34*B.Pace)-Load*4;
        I.Height=211+B.Id%13+Noise()*4;
        if (Spin) { I.RunUp=505; I.Omega=Vec(B.LeftArm ? -85 : 85,-62,24); }
        D.Plan=Late && Noise()>-.4 ? EDeliveryPlan::Yorker :
            Spin || Noise()>.45 ? EDeliveryPlan::Variation : EDeliveryPlan::Stock;
        const double Side=Striker.LeftHanded ? -1 : 1;
        const double Corridor=Noise();
        I.Line=-Side*(D.FieldPlan ? 38 : D.Plan==EDeliveryPlan::Variation ? 23 : 8)
            +Noise()*28+Corridor*(100-B.Accuracy)*1.34;
        I.Length=std::clamp((D.Plan==EDeliveryPlan::Yorker ? 275. :
            D.Plan==EDeliveryPlan::Variation ? 580. : 470.)+Noise()*190,220.,820.);
        I.ErrorScale=1+Load*.55;
        Plan.Pitch.Friction+=Spin ? .04 : 0;
        Plan.FootError=Noise()*(100-B.Accuracy)*.56+Load*4;
    }
    // Front heel is 64 cm behind the hip at release. Positive error moves it forward.
    if (!Config.Full) Plan.FootError=Noise()*(100-B.Accuracy)*.80;
    if (-842-64+Plan.FootError>=-Crease) D.Ball.Call=ECall::NoBall;

    std::array<int,11> Ids{Bowler,Attack.Keeper};
    int N=2;
    for (int Id : Attack.Order) if (Id!=Bowler && Id!=Attack.Keeper) Ids[N++]=Id;
    Vec Places[]={{-842,-59,0},FKeeper::Start(Plan.Intent.Medium,Config.StandUpToMedium),{1530,-275,0},
        {560,-2110,0},{-1040,-1700,0},{-2390,-590,0},{-2310,910,0},
        {-280,2190,0},{1420,2050,0},{-5350,-2540,0},{-5150,2820,0}};
    if (Config.Full)
    {
        Places[0].Y=Plan.Bowling.Left ? 59 : -59;
        if (Plan.SpinBowling) Places[1]=FKeeper::Start(true,true);
        if (!Early)
        {
            Places[3]=Vec(30,-5720,0);
            Places[7]=Vec(-400,5630,0);
            if (D.FieldPlan) Places[4]=Vec(-3950,-4170,0);
        }
        if (D.FieldPlan) Places[2]=Vec(2140,-1470,0);
    }
    std::array<Vec,11> Layout;
    for (int J=0; J<11; ++J)
    {
        auto& A=Field[J];
        A=FAgent{};
        const auto& P=*Attack.Find(Ids[J]);
        A.Id=P.Id;
        A.Home=Places[J];
        if (J>=2 && Striker.LeftHanded) A.Home.Y*=-1;
        if (J==Config.Position) A.Home=Flat(Config.Placement);
        Layout[J]=A.Home;
        A.P=A.Goal=A.Home;
        A.Skill=(J==1 ? P.Keeping : P.Fielding)*.01;
        A.Hands=(J==1 ? P.Keeping : P.Catching)*.01;
        A.Speed=460+P.Running*2+A.Skill*125;
        A.Delay=(J==1 ? .115 : .25)-.09*A.Skill;
        A.Arm=(P.Power+P.Fielding)/200.;
        A.Accuracy=(P.Accuracy+P.Fielding)/200.;
        A.Facing=(Vec(850,0,0)-A.P).GetSafeNormal();
    }
    if (Config.Full)
    {
        if (!LegalField(Layout,Striker.LeftHanded,Early)) return false;
        double Open=0;
        for (int J=2; J<11; ++J) Open+=Layout[J].Y/Layout[J].Size2D();
        Plan.GapYaw=std::clamp(Open*.13,-.19,.19);
    }
    Lab.Reset(Plan);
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
    if (Touch.Miss && D.Ball.Call==ECall::Legal && (std::abs(F.Ball.P.Y)>88 ||
        (Config.Full && (F.Ball.P.Y*(Striker.LeftHanded ? -1 : 1)>48 || F.Ball.P.Z>185))))
        D.Ball.Call=ECall::Wide;
    if (Touch.Miss && D.Shot==EShotPlan::Attack)
        F.Pair.X[0]=916-std::max(0.,Touch.Foot-14)*(Ground.Full ? 3.45 : 4.2);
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
            if (J==Backup) A.Goal+=Velocity.GetSafeNormal()*(Ground.Full ? 580 : 360);
            if (Ground.Full && J==Lead && !Thrown && Velocity.Size()>800)
            {
                // Run to a reachable point ahead of the ball, using current velocity only.
                for (double H=.15; H<3.; H+=.15)
                {
                    const Vec Meet=Point+Velocity*H*std::max(.5,1-110*H/Velocity.Size());
                    if (Range(A.P,Meet)<A.Speed*H) { A.Goal=Meet; break; }
                }
            }
            const double R=std::hypot(A.Goal.X/Ground.Straight,A.Goal.Y/Ground.Square);
            const double Limit=Ground.Full ? .996 : .985;
            if (R>Limit) A.Goal*=Limit/R;
        }
    }
    if ((Outcome.Pad && Contact().Response==EResponse::Leave) || Age<.31 || F.Pair.Wait>0 || F.Pair.Declined || F.Pair.Runs>=4) return;
    if (!F.Pair.Going && F.Held<0 && !Thrown && Age-LastCall>.19)
    {
        LastCall=Age;
        const double BatTime=(Ground.Full ? 1660. : 1770.)/std::min(F.Pair.Pace[0],F.Pair.Pace[1])+.52;
        const double Flight=std::min(Range(Point,Vec(End,0,0)),Range(Point,Vec(-End,0,0)))/
            (1740+1280*Field[Lead].Arm)+(1-Field[Lead].Accuracy)*.24;
        const double Margin=First+Flight+(Ground.Full ? .78 : .36)-BatTime;
        const bool InAir=F.Air && F.Ball.P.Z>190;
        const double Caution=Ground.Full && F.Pair.Runs>0 ? .78 : 0;
        const bool Safe=Margin>.32-1.05*Risk+Caution && (!InAir || First>1.35);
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
    const double Flight=std::max(.16,Distance/(1740+1280*A.Arm))*(Ground.Full ? 1+.000021*Distance : 1);
    const double Spread=(Ground.Full ? .84 : 1)*(1-A.Accuracy)*(.014*Distance+8);
    const double Vertical=Noise();
    Vec Delta=Aim-F.Ball.P+Vec(0,Noise()*Spread,Vertical*Spread);
    Delta.Z+=.5*981*Flight*Flight;
    F.Ball.V=Delta/Flight;
    F.Ball.Rolling=false;
    F.Ball.Spin=Vec(0,25,3);
    F.Play=EPlay::Return;
    Outcome.AtRelease=Pair.Runs;
    Outcome.Crossed=Pair.Going && Pair.Crossed();
    Outcome.ThrowTime=Contact().Time+Age;
    Outcome.ThrowId=A.Id;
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
        const bool Stump=Keeper && !F.Throws && !F.Pair.Runs && !F.Pair.Declined && !F.Pair.Going && F.Pair.X[0]<Crease &&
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
        if (!F.Pair.Going && (Keeper || Close || F.Held==0 || (Ground.Full && Range(A.P,Post)<950))) { Finish(); return; }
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
            Outcome.Misfield=true;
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
            const double Decel=(Ground.Full ? 151 : 110)+90*Plan.Pitch.Grass+70*Plan.Pitch.Moisture;
            B.V=B.V.GetSafeNormal()*std::max(0.,B.V.Size()-Physical::Dt*Decel);
            B.P+=B.V*Physical::Dt;
        }
        else B.Fly(Plan.Spec,Physical::Dt);

        if (!F.Throws && !Contact().Hit && Old.X<951 && B.P.X>=951 &&
            std::abs(B.P.Y-(Plan.Batting.Left ? -1 : 1)*(Ground.Full ? 19. : 28.))<10 && B.P.Z<62)
        {
            if (Ground.Full && Contact().Bounced && !F.Grounded)
            {
                // Only a known first pitch, first pad impact and unobstructed short projection.
                double T=Contact().Time;
                while (T>0 && Lab.At(T).Bounced) T-=Physical::Dt;
                auto Projection=B;
                bool Hit=false;
                for (int K=0; K<60 && Projection.P.X<End+6; ++K)
                {
                    const auto From=Projection.P;
                    Projection.Fly(Plan.Spec,Physical::Dt);
                    if (Projection.P.Z<Physical::Surface+Plan.Spec.Radius) break;
                    if (Physical::FDeliveryLab::HitsWicket(From,Projection.P,Plan.Spec.Radius)) { Hit=true; break; }
                }
                if (LegBefore(D.Ball.Call,Outcome.FreeHit,Lab.At(T).Ball.P.Y,B.P.Y,Plan.Batting.Left,
                    Contact().Response!=EResponse::Leave,Hit,false))
                {
                    Outcome.Pad=true;
                    D.Ball.Wicket=W::LBW;
                    Finish();
                    return;
                }
            }
            if (Contact().Response==EResponse::Leave)
            {
                // No attempted stroke or evasive action. No runs to the batters on a settled pad stop.
                if (!Ground.Full) { Finish(EReason::Unsupported); return; }
                Outcome.Pad=true;
                if (D.Ball.Call==ECall::Wide) D.Ball.Call=ECall::Legal;
                B.V=Vec(-.1*B.V.X,0,50);
                continue;
            }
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
        const int Allowance=Boundary(B,Ground.Straight,Ground.Square,Contact().Hit,F.Grounded);
        if (Allowance)
        {
            Outcome.BoundaryTime=Contact().Time+Age-(3-Sub)*Physical::Dt;
            Outcome.AtRope=F.Pair.Runs;
            D.Boundary=true;
            if (F.Throws)
            {
                if (Code==ECode::Original) { D.Boundary=false; Finish(EReason::OverthrowBoundary); return; }
                D.Overthrow=true;
                D.CompletedAtThrow=Outcome.AtRelease;
                D.CrossAtThrow=Outcome.Crossed;
                D.Ball.Runs=FLiveBall::Award(true,4,D.CompletedAtThrow,D.CrossAtThrow);
            }
            else D.Ball.Runs=FLiveBall::Award(false,Allowance,F.Pair.Runs,F.Pair.Going && F.Pair.Crossed());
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

