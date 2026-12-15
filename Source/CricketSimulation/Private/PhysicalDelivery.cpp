#include "PhysicalDelivery.h"
#include <algorithm>
#include <cmath>

namespace Legacy::Cricket::Physical
{
static double Unit(double V) { return std::clamp(V,0.,1.); }
static double Ease(double V) { V = Unit(V); return V*V*(3-2*V); }

void FBallState::Fly(const FBallSpec& S,double Seconds)
{
    // Drag in SI. Conversion from squared cm/s back to cm/s^2 contributes .01.
    const double R = S.Radius*.01;
    const double K = .5*1.225*S.Drag*PI*R*R*.01/S.Kg;
    const Vec Acc = Vec(0,0,-S.Gravity) - V*(K*V.Size());
    P += (V + Acc*(.5*Seconds))*Seconds;
    V += Acc*Seconds;
    const double W = Spin.Size();
    if (W > .0001) Seam = FQuat(Spin/W,W*Seconds).RotateVector(Seam);
}

void FBallState::Ground(const FBallSpec& S,const FSurface& Pitch)
{
    P.Z = Surface + S.Radius;
    const double Rebound = Unit(Pitch.Restitution*(.70+.38*Pitch.Hardness-.15*Pitch.Moisture));
    const double Normal = std::max(0.,-V.Z);
    const Vec Arm(0,0,-S.Radius);
    Vec Slip = V + Vec::CrossProduct(Spin,Arm);
    Slip.Z = 0;
    // Solid sphere inertia 2mr²/5 limits the impulse that removes slip.
    const double Limit = Pitch.Friction*(1+Pitch.Grass*.3)*(1+Rebound)*Normal;
    const Vec Delta = -Slip.GetSafeNormal()*std::min(Slip.Size()/3.5,Limit);
    V += Delta;
    Spin += Vec::CrossProduct(Arm,Delta)*(2.5/(S.Radius*S.Radius));
    V.Z = Rebound*Normal;
    Rolling = V.Z < 42;
    if (Rolling) V.Z = 0;
}

bool FDeliveryLab::HitsWicket(Vec A,Vec B,double Radius)
{
    const Vec D = B-A;
    for (int J : {-1,0,1})
    {
        const Vec Base(End,J*9.5,2);
        const double T = Unit(Vec::DotProduct(Base-A,Vec(D.X,D.Y,0))/std::max(.000001,D.SizeSquared2D()));
        const auto Q = A+D*T;
        if (Q.Z <= 73.12+Radius && Q.Z >= 2-Radius &&
            (Q-Base).SizeSquared2D() <= (Radius+1.93)*(Radius+1.93)) return true;
    }
    return false;
}

bool FDeliveryLab::Strike(FBallState& B,Vec Old,const FBatPose& Before,const FBatPose& Bat,
    const FBallSpec& Spec,EResponse Shot,EContact* Edge,bool Left,double Transfer)
{
    if (Shot == EResponse::Waiting || Shot == EResponse::Leave) return false;
    // Relative sweep against the moving blade in bat coordinates.
    const Vec A = Before.Rotation().UnrotateVector(Old-Before.Blade());
    const Vec D = Bat.Rotation().UnrotateVector(B.P-Bat.Blade()) - A;
    const Vec Half = Vec(3,5.4,31)+Vec(Spec.Radius);
    double Enter = 0, Exit = 1;
    Vec Normal(-1,0,0);
    for (int J=0; J<3; ++J)
    {
        if (std::abs(D[J]) < 1.e-8)
        {
            if (std::abs(A[J])>Half[J]) return false;
            continue;
        }
        const double T1 = (-Half[J]-A[J])/D[J], T2 = (Half[J]-A[J])/D[J];
        if (std::min(T1,T2)>Enter)
        {
            Enter = std::min(T1,T2);
            Normal = Vec::ZeroVector;
            Normal[J] = T1<T2 ? -1 : 1;
        }
        Exit = std::min(Exit,std::max(T1,T2));
        if (Enter>Exit) return false;
    }
    const Vec Local = A+D*Enter;
    const Vec SurfaceV = (Bat.Blade()-Before.Blade()+Bat.Rotation().RotateVector(Local)
        - Before.Rotation().RotateVector(Local))/Dt;
    if (Edge)
    {
        *Edge = std::abs(Local.Z)>28 ? EContact::Top :
            std::abs(Local.Y)>5.4 ? ((Local.Y>0)!=Left ? EContact::Inside : EContact::Outside) :
            std::abs(Local.Z)>18 ? EContact::Mistimed : EContact::Middle;
        // Rounded shoulder and edges redirect the impulse according to impact location.
        if (std::abs(Normal.X)>.9)
        {
            Normal.Y = std::copysign(std::max(0.,std::abs(Local.Y)-5.4)/Spec.Radius,Local.Y);
            Normal.Z = std::copysign(std::max(0.,std::abs(Local.Z)-28.)/Spec.Radius,Local.Z);
            Normal.Normalize();
        }
    }
    const Vec N = Bat.Rotation().RotateVector(Normal);
    const double Approach = Vec::DotProduct(B.V-SurfaceV,N);
    if (Approach>=0) return false;
    const double Rest = (Shot==EResponse::Block ? .12 : .56)*(1-.4*Unit(std::abs(Local.Z)/31));
    B.V -= N*((1+Rest*Transfer)*Approach);
    if (Transfer<1)
    {
        // Compliant grip absorbs energy along the face, especially on checked strokes.
        const Vec Tangent=B.V-N*Vec::DotProduct(B.V,N);
        B.V-=Tangent*((1-Transfer)*.37);
    }
    B.P = Old+(B.P-Old)*Enter+B.V*((1-Enter)*Dt);
    B.Rolling = false;
    return true;
}

FPlan FPlan::From(const FProfile& Bowler,const FProfile& Batter,unsigned Trial)
{
    FPlan P;
    P.Intent = FIntent::Pace(Trial%2==0);
    P.Intent.Line = (static_cast<int>(Trial%5)-2)*8.;
    P.Intent.Length = 330 + (Trial*97u)%410;
    P.Intent.Height = 217 + Bowler.Id%8;
    P.Intent.Speed += (Bowler.Pace-70)*.18;
    P.Bowling = {Bowler.Id,236.+Bowler.Stamina*.3,0,.75,.34,Bowler.LeftArm};
    P.Batting = {Batter.Id,0,8.+Batter.Running*.11,.45+Batter.Power*.006,.37,Batter.LeftHanded};
    P.Accuracy = Bowler.Accuracy;
    P.Technique = Batter.Technique;
    P.Timing = Batter.Timing;
    P.Aggression = Batter.Aggression;
    P.Power = Batter.Power;
    P.Seed = Trial;
    return P;
}

double FDeliveryLab::Noise()
{
    Rng = Rng*1664525u+1013904223u;
    return double(Rng)/2147483648.-1;
}

void FDeliveryLab::Reset(const FPlan& Input)
{
    Config = Input;
    auto& I = Config.Intent;
    I.RunUp = std::clamp(I.RunUp,400.,2200.);
    I.Speed = std::clamp(I.Speed,80.,160.);
    I.Length = std::clamp(I.Length,180.,1050.);
    I.Height = std::clamp(I.Height,202.,235.);
    Config.Spec.Radius = std::clamp(Config.Spec.Radius,2.,5.);
    Config.Spec.Kg = std::clamp(Config.Spec.Kg,.09,.25);
    Rng = Input.Seed*2654435761u;
    Posted = false;
    Accumulator = Aim = SwingAt = 0;
    Release = std::round((.5+I.RunUp/(I.Medium ? 455. : 525.))/Dt)*Dt;
    Finish = Release+10;
    const double Error = I.ErrorScale*(1.16-.009*Config.Accuracy);
    const double Speed = CmSec(I.Speed + Noise()*Error*8);
    const double Distance = End+824-I.Length + Noise()*Error*125;
    const double OriginY = Config.Bowling.Left ? 36. : -36.;
    const double TargetY = I.Line+Noise()*Error*22;
    const double Time = Distance/Speed*1.05;
    const double Rise = Surface+Config.Spec.Radius-I.Height+.5*Config.Spec.Gravity*Time*Time;
    Initial = Vec(Distance,(TargetY-OriginY)*Distance/(End+824),Rise).GetSafeNormal()*Speed;
    DecisionAt = .105 + (100-Config.Technique)*.0011;
    Offset = Face = Swing = 0;
    if (Config.MatchPlay) DecisionAt+=(130-Config.Focus-Config.Matchup)*.00045;
    if (Config.LiveField) DecisionAt += .035 + Noise()*.025;
    Tape.clear();
    Tape.reserve(8000);
    Tape.emplace_back();
    Pose(Tape.back());
}

void FDeliveryLab::Pose(FSample& F)
{
    const auto& I = Config.Intent;
    const double Age = F.Time-Release;
    F.Age = Age;
    const double Progress = Unit((F.Time-.5)/(Release-.5));
    const double Side = Config.Bowling.Left ? -1. : 1.;
    const double Run = I.RunUp*(.48*Progress+.52*Progress*Progress);
    const double Follow = Unit(Age/.78);
    const double Return = Ease((Age-1.2)/2.6);
    const double StepPhase = (Run-I.RunUp+Follow*270)*2*PI/Config.Bowling.Stride;
    const double Lift = Ease((Age+.22)/.16)*(1-Ease((Age+.06)/.15));
    F.Bowler = Vec(-842-I.RunUp+Run+270*(2*Follow-Follow*Follow)
        -Return*(I.RunUp+270),-59*Side,2+(I.Height-212)*Lift+std::abs(sin(StepPhase))*4*(1-Return));
    // Accelerate through release, then decelerate the same extended arm.
    const double Load = Unit((Age+.38)/.38);
    const double Sweep = Unit(Age/Config.Bowling.Follow);
    const double ArmPhase = Age<0 ? -3.85+4.10*Load*Load : .25+3.1*(2*Sweep-Sweep*Sweep);
    const double Blend = Ease((Age+.52)/.16)*(1-Ease((Age-.32)/.26));
    const Vec Carry(23+29*sin(StepPhase),26*Side,103+12*cos(StepPhase));
    const Vec Raised(72*sin(ArmPhase),23*Side,140+72*cos(ArmPhase));
    F.Hand = F.Bowler + Carry*(1-Blend)+Raised*Blend;
    if (std::abs(Age)<Dt*.5) F.Hand = Vec(-824,-36*Side,I.Height+Surface);
    if (Age<=0)
    {
        F.Ball.P = F.Hand;
        F.Ball.Seam = I.Seam.GetSafeNormal();
        F.Stage = F.Time<.5 ? EStage::Ready : Age<-.38 ? EStage::Running : EStage::Stride;
    }
    if (Age>=1.2 && Age<3.8 && F.Result==EResult::Live) F.Stage = EStage::Return;
}

void FDeliveryLab::Respond(FSample& F)
{
    if (F.Age>=DecisionAt && F.Response==EResponse::Waiting)
    {
        const auto& B = F.Ball;
        // Observe one noisy sample after reaction delay. No access to bounce or future frames.
        const double Error = 1.25-.01*Config.Technique;
        Aim = B.P.Y + B.V.Y*(845-B.P.X)/B.V.X + Noise()*Error*22;
        const double Fall = (B.V.Z+sqrt(B.V.Z*B.V.Z+1962*std::max(0.,B.P.Z-5)))/981;
        const double Estimate = End-B.P.X-Fall*B.V.X + Noise()*Error*140;
        SwingAt = F.Age + (845-B.P.X)/B.V.X*1.055 + Noise()*(.065-.00053*Config.Timing);
        F.Response = std::abs(Aim)>24 ? EResponse::Leave :
            Estimate<360+Config.Aggression*2 ? EResponse::Drive : EResponse::Block;
        if (Config.LiveField)
        {
            // Estimate from one observed position and velocity, never from the later tape.
            const double Speed = Kmh(B.V.Size());
            const double ReadFactor=Config.MatchPlay ? std::clamp(1.33-.004*(Config.Focus+Config.Matchup),.62,1.28) : 1.;
            const double Uncertainty = ReadFactor*(.30+(100-Config.Technique)*.012)*Speed/120;
            const double Intent = Config.Aggression+Config.Pressure;
            const double Side = Config.Batting.Left ? -1 : 1;
            const double Read = Aim*Side;
            if (std::abs(Aim)>48+Intent*.19) F.Response = EResponse::Leave;
            else if (Estimate>380+Intent*3.1 || Speed>145) F.Response = EResponse::Block;
            else if (Intent+Noise()*22>78 && Estimate<510) F.Response = EResponse::Loft;
            else if (Read<-12) F.Response = EResponse::Cover;
            else if (Read>12) F.Response = EResponse::OnDrive;
            else F.Response = EResponse::Drive;
            Offset = Noise()*Uncertainty*(Config.MatchPlay ? 8 : 12);
            Aim = std::clamp(Aim,-40.,40.) + Offset;
            SwingAt += Noise()*(.012+.00045*(100-Config.Timing))*Speed/120*(Config.MatchPlay ? .62 : 1);
            Face = Noise()*.16*Uncertainty + Side*(F.Response==EResponse::Cover ? .42 :
                F.Response==EResponse::OnDrive ? -.35 : 0.);
            Swing = Noise()*Uncertainty*.13;
            if (Config.MatchPlay)
            {
                // Correct part of the initial lateral estimate with the observed current line.
                Aim+=(B.P.Y+B.V.Y*(845-B.P.X)/B.V.X-Aim)*(.0045*Config.Matchup+.32);
                if (Config.SpinBowling)
                {
                    // Anticipate turn from the visible bowling arm, subject to reading skill.
                    Aim+=(Config.Bowling.Left ? 1 : -1)*Config.Matchup*.115;
                    SwingAt+=.032;
                }
                Face+=Config.GapYaw*Config.Technique*.01;
                if (Intent<70 && Estimate>360 && Estimate<590 && std::abs(Read)<31)
                    F.Response=EResponse::Drive;
                if (F.Response==EResponse::Block && std::abs(Aim)<24)
                    Face+=Side*.22;
            }
        }
    }
    if (Config.MatchPlay && F.Bounced && F.Response!=EResponse::Leave && !Tape.empty())
    {
        // A delayed second observation, with a bounded correction to the committed stroke.
        const size_t Lag=size_t((.115-.00055*Config.Focus)/Dt);
        if (Tape.size()>Lag)
        {
            const auto& Seen=Tape[Tape.size()-Lag];
            if (Seen.Bounced && Seen.Ball.V.X>400)
            {
                const double Travel=(845-Seen.Ball.P.X)/Seen.Ball.V.X;
                const double Track=Seen.Ball.P.Y+Seen.Ball.V.Y*Travel;
                const double MaxShift=Dt*(120+1.9*Config.Matchup);
                Aim+=std::clamp(Track-Aim,-MaxShift,MaxShift);
                Aim=std::clamp(Aim,-53.,53.);
                if (F.Age<SwingAt-.035)
                    SwingAt+=std::clamp(Seen.Age+Travel-SwingAt,-Dt*.35,Dt*.35);
            }
        }
    }
    const bool Drive = F.Response==EResponse::Drive || F.Response>=EResponse::Cover;
    const bool Shot = Drive || F.Response==EResponse::Block;
    const double Move = Shot ? Ease((F.Age-DecisionAt)/.16) : 0;
    F.Foot = Move*Config.Batting.Trigger*(Drive ? 1.4 : .65);
    const double T = F.Age-SwingAt;
    const double Lift = Config.Batting.Lift*Ease((F.Age+.45)/.36);
    const double Angle = Drive ? -Lift + (Lift+1.18)*Ease((T+.096)/.19) :
        -Lift*(1-Ease((T+.18)/.15)) + .055*Ease((T+.09)/.12);
    const double Sign = Config.Batting.Left ? -1 : 1;
    F.Bat.Grip = Vec(870-24*Move,Sign*9*(1-Move)+Aim*Move,
        101 + Lift*9 - Move*15 + (Drive ? 28*Ease(T/Config.Batting.Follow) : 0));
    F.Bat.Angle = Shot ? Angle : -Lift;
    if (Config.LiveField && Shot)
    {
        F.Foot += Move*Offset*.5;
        F.Bat.Grip.X += Offset*Move*.5;
        F.Bat.Grip.Z += Move*Offset*.55;
        F.Bat.Face = Face*Move;
        if (Config.MatchPlay)
        {
            // Lower the toe for low bounce and against spin, staying above the pitch.
            const double Dip=Config.SpinBowling ? 12 : 7;
            F.Bat.Grip.Z-=Dip*Move*(1-Ease(T/.16));
        }
        if (Drive)
        {
            const double Arc=Config.MatchPlay ?
                (F.Response==EResponse::Loft ? 1.08 : .60)+.004*Config.Power+.002*Config.Pressure :
                (.72+.006*Config.Power);
            F.Bat.Angle = -Lift + (Lift+1.18)*Ease((T*Arc+.096)/.19)
                + Move*(Swing+(F.Response==EResponse::Loft ? .28 : -.12));
        }
        if (Config.MatchPlay)
        {
            if (Drive && F.Response!=EResponse::Loft)
                F.Bat.Angle-=(F.Response==EResponse::Drive ? .24 : .16)*Move;
            F.Bat.Grip.Z=std::max(F.Bat.Grip.Z,Surface+85*cos(F.Bat.Angle)+3*std::abs(sin(F.Bat.Angle)));
        }
    }
    if (F.Response==EResponse::Leave)
    {
        const double Away = Ease((F.Age-DecisionAt)/.18);
        F.Bat.Grip += Vec(0,Sign*30,38)*Away;
        F.Bat.Angle -= Away*.85;
    }
    if (F.Result!=EResult::Live)
    {
        const double Recover = Ease((F.Age-1.05)/.8);
        F.Bat.Grip += (Vec(870,Sign*9,101)-F.Bat.Grip)*Recover;
        F.Bat.Angle *= 1-Recover;
        F.Foot *= 1-Recover;
    }
}

FSample FDeliveryLab::FollowThrough(double Seconds) const
{
    auto F=Now();
    if (Seconds<=F.Time || F.Response==EResponse::Waiting) return At(Seconds);
    F.Age+=Seconds-F.Time;
    F.Time=Seconds;
    FDeliveryLab PoseOnly;
    PoseOnly.Config=Config;
    PoseOnly.DecisionAt=DecisionAt;
    PoseOnly.SwingAt=SwingAt;
    PoseOnly.Aim=Aim;
    PoseOnly.Swing=Swing;
    PoseOnly.Face=Face;
    PoseOnly.Offset=Offset;
    PoseOnly.Respond(F);
    return F;
}

void FDeliveryLab::Travel(FSample& F,const FSample& Prev)
{
    auto& B = F.Ball;
    const auto& S = Config.Spec;
    const auto& Pitch = Config.Pitch;
    const Vec Old = B.P;
    if (B.Rolling)
    {
        const double Speed = B.V.Size();
        const double Next = std::max(0.,Speed-Dt*S.Gravity*(.055+.30*Pitch.Friction+.12*Pitch.Grass));
        B.P += B.V.GetSafeNormal()*(.5*(Speed+Next)*Dt);
        B.V = B.V.GetSafeNormal()*Next;
        B.Spin = Vec(-B.V.Y,B.V.X,0)/S.Radius;
        if (Next>0) B.Seam = FQuat(B.Spin.GetSafeNormal(),B.Spin.Size()*Dt).RotateVector(B.Seam);
        F.Stage = EStage::Rolling;
    }
    else
    {
        B.Fly(S,Dt);
        const double Floor = Surface+S.Radius;
        if (B.P.Z<=Floor && B.V.Z<0)
        {
            const double Fraction = Unit((Old.Z-Floor)/std::max(.000001,Old.Z-B.P.Z));
            B = Prev.Ball;
            B.Fly(S,Fraction*Dt);
            B.Ground(S,Pitch);
            if (!F.Bounced)
            {
                F.Bounced = true;
                F.BounceX = B.P.X;
                F.BounceSpeed = Kmh(B.V.Size());
                F.Stage = EStage::Bounce;
            }
            if (!B.Rolling) B.Fly(S,(1-Fraction)*Dt);
        }
    }
    if (!F.Hit && !F.Miss && B.P.X>700)
    {
        F.Stage = EStage::Attempt;
        EContact Edge = EContact::None;
        if (Strike(B,Old,Prev.Bat,F.Bat,S,F.Response,Config.LiveField ? &Edge : nullptr,Config.Batting.Left,
            Config.MatchPlay ? (F.Response==EResponse::Loft ? 1. : .78) : 1))
        {
            F.Edge = Edge;
            F.Hit = true;
            F.ContactAge = F.Age;
            F.Stage = EStage::Contact;
        }
        else if (B.P.X>935) { F.Miss = true; F.Stage = EStage::Passed; }
    }
    if (!F.Flight && (F.Hit || F.Miss)) F.Flight = F.Age;
    if (HitsWicket(Old,B.P,S.Radius))
    {
        F.Stumps = true;
        F.Result = EResult::Bowled;
        B.V = Vec::ZeroVector;
    }
    else if (B.P.X>1110 || B.P.X < -975 || std::abs(B.P.Y)>152)
        F.Result = EResult::NeedsFielding;
    else if (B.Rolling && B.V.Size()<.01)
        F.Result = F.Hit ? EResult::Dot : EResult::Unsupported;
    else if (F.Age>8) F.Result = EResult::Timeout;
    if (F.Result!=EResult::Live) Finish = Release+std::max(3.85,F.Age+.65);
}

void FDeliveryLab::Step()
{
    const auto& Prev = Tape.back();
    FSample F = Prev;
    F.Time = Tape.size()*Dt;
    Pose(F);
    if (std::abs(F.Age)<Dt*.5)
    {
        F.Ball.P = F.Hand;
        F.Ball.V = Initial;
        F.Ball.Spin = Config.Intent.Omega;
        F.Stage = EStage::Release;
    }
    else if (F.Age>0 && F.Result==EResult::Live)
    {
        if (F.Stage==EStage::Release) F.Stage = EStage::Flight;
        Respond(F);
        Travel(F,Prev);
    }
    else if (F.Result!=EResult::Live)
    {
        F.Stage = F.Age>=1.2 && F.Age<3.8 ? EStage::Return : EStage::Complete;
    }
    if (F.Age<=0 || Prev.Result!=EResult::Live) Respond(F);
    Tape.push_back(F);
}

void FDeliveryLab::Advance(double Seconds)
{
    Accumulator += std::max(0.,Seconds);
    while (Accumulator+1.e-10>=Dt && !Done())
    {
        Step();
        Accumulator -= Dt;
    }
}

const FSample& FDeliveryLab::At(double Seconds) const
{
    return Tape[static_cast<size_t>(std::clamp(Seconds/Dt+.5,0.,double(Tape.size()-1)))];
}

bool FDeliveryLab::Commit(FScorebook& Destination)
{
    const auto R = Now().Result;
    if (Posted || (R!=EResult::Bowled && R!=EResult::Dot) || !Destination.Live() ||
        !Destination.History().empty() || Destination.Card(0).Order[0]!=Config.Batting.Player) return false;
    FDecision D{};
    D.Bowler = Config.Bowling.Player;
    D.Shot = Now().Response==EResponse::Drive ? EShotPlan::Attack : EShotPlan::Protect;
    if (R==EResult::Bowled) D.Ball.Wicket = EDismissal::Bowled;
    Posted = Destination.Record(D);
    return Posted;
}
}
