#include "FirstBall.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"

using namespace Legacy::Cricket;

namespace
{
template<class T>
T* Part(USceneComponent* Parent, FVector P = FVector::ZeroVector)
{
    T* Result = NewObject<T>(Parent->GetOwner());
    Result->SetupAttachment(Parent);
    Result->SetRelativeLocation(P);
    Result->RegisterComponent();
    return Result;
}

using V = FVector;
constexpr uint32 White = 0xF7F8EE, Navy = 0x12253F, Steel = 0x637A89, Gold = 0xFFB735;
constexpr uint32 Blue = 0x0763CE, Red = 0xD83952;
FLinearColor Paint(uint32 C)
{
    return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255));
}

// Engine basic shapes are 100 cm across. Group identical mesh/material pairs per movable parent.
struct FParts
{
    USceneComponent* Root;
    TMap<uint32,UInstancedStaticMeshComponent*> Groups;
    explicit FParts(USceneComponent* Parent) : Root(Parent) {}
    void Add(V P, V Size, uint32 C, FRotator Rotation = FRotator::ZeroRotator, int Shape = 0)
    {
        auto& Mesh = Groups.FindOrAdd(C | (Shape<<24));
        if (!Mesh)
        {
            const TCHAR* Paths[] = {TEXT("/Engine/BasicShapes/Cube.Cube"), TEXT("/Engine/BasicShapes/Sphere.Sphere"),
                TEXT("/Engine/BasicShapes/Cylinder.Cylinder")};
            Mesh = Part<UInstancedStaticMeshComponent>(Root);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Paths[Shape]));
            auto* Mat = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")),Mesh);
            Mat->SetVectorParameterValue(TEXT("Color"),Paint(C));
            Mesh->SetMaterial(0,Mat);
            Mesh->SetCastShadow(Size.Z > 6);
        }
        Mesh->AddInstance(FTransform(Rotation,P,Size/100.));
    }
    void Oval(V P,V Size,uint32 C) { Add(P,Size,C,FRotator::ZeroRotator,1); }
    void Link(V A,V B,double Diameter,uint32 C)
    {
        Add((A+B)/2,V(Diameter,Diameter,(A-B).Size()+.2),C,FRotationMatrix::MakeFromZ(B-A).Rotator(),2);
    }
    UTextRenderComponent* Label(V P,double Yaw,const FString& Text,float Height)
    {
        auto* L = Part<UTextRenderComponent>(Root,P);
        L->SetHorizontalAlignment(EHTA_Center);
        L->SetVerticalAlignment(EVRTA_TextCenter);
        L->SetRelativeRotation(FRotator(0,Yaw,0));
        L->SetWorldSize(Height);
        L->SetText(FText::FromString(Text));
        L->SetCastShadow(false);
        return L;
    }
};
}

ACricketGround::ACricketGround()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Oval")));
}

void ACricketGround::BuildVenue()
{
    using G = FGroundSize;
    auto* Root = GetRootComponent();
    FParts M(Root);
    const double End = G::Length/2;
    const double Outer = FMath::Max(StraightRadius, SquareRadius)+2100;
    M.Add(V(0,0,-70),V(150000,150000,80),0x365D44);
    FRandomStream Park(317);
    for (int I=0; I<360; ++I)
    {
        const double A = 2*PI*I/360, R = Outer+Park.FRandRange(250,3800);
        const double H = Park.FRandRange(430,990);
        M.Oval(V(R*cos(A),R*sin(A),H*.35),V(H*.95,H*.95,H),I%3 ? 0x285B40 : 0x47764A);
    }
    for (int I=-22; I<22; ++I)
        M.Add(V((I+.5)*500,0,-20),V(500,Outer*2,40),I%2 ? 0x46894A : 0x539649);
    // A central square, two practice strips and the prepared match strip.
    M.Add(V(0,0,.3),V(2960,1410,.55),0x869C47);
    for (int Sign : {-1,1})
        M.Add(V(0,Sign*405,.7),V(2690,G::Width,.4),0xAEAC68);
    const uint32 Sand = SurfaceBrightness < .95 ? 0xAD814B : SurfaceBrightness > 1.05 ? 0xDABB86 : 0xC69D60;
    M.Add(V(0,0,1),V(G::Length,G::Width,1),Sand);
    FRandomStream Noise(413);
    for (int S : {-1,1})
    {
        M.Add(V(S*(End+143),0,1),V(286,G::Width,1),Sand);
        for (int N=0; N<160; ++N)
        {
            const double X = Noise.FRandRange(-198,149), Y = Noise.FRandRange(-96,96);
            M.Add(V(S*(End+X),Y,1.55),V(Noise.FRandRange(3,24),Noise.FRandRange(2,6),.09),
                N%3 ? 0xC49D64 : 0xE5C78B,FRotator(0,Noise.FRandRange(-25,25),0));
        }
        M.Add(V(S*(End-2),0,1.8),V(4,G::Return*2,.4),White);
        M.Add(V(S*(End-G::Pop-2),0,1.8),V(4,365.76,.4),White);
        for (int Side : {-1,1})
            M.Add(V(S*End,Side*(G::Return+2),1.8),V(2*G::Pop,4,.4),White);
        auto* Anchor = Part<USceneComponent>(Root,V(S*End,0,2));
        WicketAnchors.Add(Anchor);
        FParts Wood(Anchor);
        for (int Post : {-1,0,1})
        {
            Wood.Link(V(0,Post*9.5,0),V(0,Post*9.5,71.12),3.86,0xFFE4A5);
            Wood.Link(V(0,Post*9.5,27),V(0,Post*9.5,46),4,Blue);
        }
        for (int Side : {-1,1})
            Wood.Link(V(0,0,72),V(0,Side*10.8,72),2.4,White);
        // Semicircles centred on each middle stump, joined by two straight lines.
        for (int J=0; J<36; ++J)
        {
            const double T = PI*(J+.5)/36-PI/2;
            M.Add(V(S*(End+G::Circle*cos(T)),G::Circle*sin(T),.9),V(9,74,1),White,FRotator(0,S*T*180/PI,0));
        }
        for (int J=-4; J<=4; ++J) M.Add(V(J*222,S*G::Circle,.9),V(74,9,1),White);
        M.Add(V(S*(StraightRadius+330),0,385),V(34,1460,770),Navy);
        for (int J=-6; J<=6; ++J)
            M.Add(V(S*(StraightRadius+310),J*108,395),V(10,104,716),0x20344C);
    }

    for (int I=0; I<96; ++I)
    {
        const double T = I*2*PI/96;
        const V Axis(cos(T),sin(T),0), Tangent(-sin(T),cos(T),0);
        const V Edge(Axis.X*StraightRadius,Axis.Y*SquareRadius,0);
        const FRotator Yaw(0,T*180/PI,0);
        const auto Point = [&](double D,double Y,double Z){return Edge + Axis*D + Tangent*Y + V(0,0,Z);};
        const double Span = 2*PI/96*FMath::Max(SquareRadius,StraightRadius);
        const double U = (I+1)*2*PI/96;
        M.Link(Edge+V(0,0,6),V(StraightRadius*cos(U),SquareRadius*sin(U),6),12,White);
        M.Add(Point(145,0,56),V(22,Span+5,112),I%2 ? Blue : Navy,Yaw);
        if (I%2 == 0)
            M.Label(Point(131,0,57),Yaw.Yaw+180,I%4 ? TEXT("AERO  XI") : TEXT("LEGACY"),69);
        if (I>=21 && I<=27)
        {
            // Pavilion, glazed lounge, canopy and a recessed players' tunnel.
            M.Add(Point(1070,0,510),V(1050,Span+60,1020),0xE2D5B5,Yaw);
            M.Add(Point(525,0,660),V(68,Span,350),0x35617B,Yaw);
            M.Add(Point(797,0,975),V(1190,Span+40,70),White,Yaw);
            M.Add(Point(435,0,480),V(370,Span+40,62),Navy,Yaw);
            if (I==24)
            {
                M.Add(Point(535,0,193),V(36,398,386),0x101B2A,Yaw);
                M.Add(Point(265,0,3),V(525,390,6),0x374B60,Yaw);
                M.Label(Point(244,0,687),Yaw.Yaw+180,TEXT("HARBOUR  PAVILION"),110);
            }
            continue;
        }
        for (int Row=0; Row<14; ++Row)
        {
            const double D = 490+Row*85, H = 110+Row*47;
            M.Add(Point(D,0,H/2),V(92,Span+130,H),0x607382,Yaw);
            if (DetailedSeats)
                for (int J=-4; J<=4; ++J)
                {
                    if (J==4 && I%3==0) continue;
                    M.Add(Point(D+23,J*(Span+Row*5)/9,H+30),V(34,42,53),
                        Row==6 || Row==7 ? White : (I/4+Row/8)%2 ? 0x1679AE : 0x154774,Yaw);
                }
        }
        M.Add(Point(1670,0,470),V(54,Span+150,940),Navy,Yaw);
        if (I%12<10)
        {
            M.Add(Point(1430,0,1140),V(1080,Span+140,51),White,Yaw);
            M.Add(Point(885,0,1100),V(26,Span+130,65),Blue,Yaw);
            M.Add(Point(1570,0,930),V(35,35,470),Steel,Yaw);
        }
        if (I%24==12)
        {
            M.Link(Point(1320,0,0),Point(1320,0,2730),62,Steel);
            M.Add(Point(1320,0,2760),V(95,840,390),Navy,Yaw);
            for (int A=-4; A<=4; ++A) for (int B=-1; B<=1; ++B)
                M.Add(Point(1260,A*88,2760+B*106),V(36,76,88),White,Yaw);
            if (Floodlights)
            {
                auto* Lamp = Part<USpotLightComponent>(Root,Point(1150,0,2730));
                Lamp->SetRelativeRotation((-Lamp->GetRelativeLocation()).Rotation());
                Lamp->SetAttenuationRadius(17500);
                Lamp->SetIntensity(3000000);
                Lamp->SetOuterConeAngle(62);
                Lamp->SetCastShadows(false);
            }
        }
    }
    auto* Sun = Part<UDirectionalLightComponent>(Root);
    Sun->SetRelativeRotation(FRotator(-39,42,0));
    Sun->SetAtmosphereSunLight(true);
    Sun->SetForwardShadingPriority(1);
    Sun->SetIntensity(Floodlights ? 1.f : 9.f);
    Sun->SetSpecularScale(.24f);
    Sun->SetDynamicShadowDistanceMovableLight(15000);
    // Keep kits readable on reverse angles without a second shadow pass.
    auto* Fill = Part<UDirectionalLightComponent>(Root);
    Fill->SetAtmosphereSunLight(false);
    Fill->SetRelativeRotation(FRotator(-22,222,0));
    Fill->SetCastShadows(false);
    Fill->SetSpecularScale(0.f);
    Fill->SetIntensity(Floodlights ? .65f : 3.4f);
    Part<USkyAtmosphereComponent>(Root);
    auto* Sky = Part<USkyLightComponent>(Root,V(0,0,1800));
    Sky->SetIntensity(1.4f);
    Sky->RecaptureSky();
}

ACricketFigure::ACricketFigure()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Player")));
}
void ACricketGround::BuildPlayers()
{
    for (const auto& Team : Session->Book.Fixture().Teams)
    for (int Id : Team.Order)
    {
        auto* P = GetWorld()->SpawnActor<ACricketFigure>();
        Players.Add(P);
        const auto& Bio = *Team.Find(Id);
        P->PlayerId = Id;
        P->PlayerName = UTF8_TO_TCHAR(Bio.Name.c_str());
        P->LeftHand = Bio.LeftHanded;
        P->LeftArm = Bio.LeftArm;
        auto* Root = P->GetRootComponent();
        const uint32 Kit = Team.Id == 1 ? Blue : Red;
        const uint32 Trim = Team.Id == 1 ? Gold : White;
        const uint32 Skin = Id%3 == 1 ? 0x935438 : Id%3 == 2 ? 0xC18152 : 0x764333;
        FParts M(Root);
        M.Oval(V(0,0,95),V(31,41,32),Navy);
        M.Oval(V(1,0,122),V(32,45,68),Kit);
        M.Oval(V(1,0,144),V(32,53,26),Kit);
        M.Link(V(1,0,151),V(1,0,157),21,Trim);
        M.Link(V(1,0,101),V(1,0,105),33,Kit);
        M.Link(V(1,0,148),V(1,0,165),16,Skin);
        M.Oval(V(3,0,169),V(25,23,30),Skin);
        M.Oval(V(1,0,178),V(29,28,19),Kit);
        M.Oval(V(13,0,175),V(25,29,3),Kit);
        P->Number = M.Label(V(-17,0,130),180,FString::FromInt(Id%100),18);
        P->Pads = Part<USceneComponent>(Root);
        FParts Guard(P->Pads);
        for (int S : {-1,1})
        {
            M.Link(V(0,S*11,92),V(6,S*16,53),19,Navy);
            M.Oval(V(6,S*16,53),V(18,18,19),Navy);
            M.Link(V(6,S*16,53),V(-3,S*21,12),14,Navy);
            M.Oval(V(3,S*21,7),V(31,15,13),White);
            M.Link(V(0,S*22,146),V(0,S*30,123),16,Kit);
            M.Link(V(0,S*30,126),V(0,S*30,121),16.3,Trim);
            M.Link(V(0,S*30,121),V(19,S*22,99),11,Skin);
            M.Oval(V(19,S*22,99),V(12,11,15),Skin);
            M.Oval(V(14,S*5,170),V(2,3,2),Navy);
            Guard.Link(V(6,S*21,14),V(15,S*16,59),17,White);
            Guard.Oval(V(19,S*22,99),V(17,15,20),White);
        }
        P->BatGrip = Part<USceneComponent>(Root,V(19,P->LeftHand ? -22 : 22,99));
        FParts Bat(P->BatGrip);
        Bat.Link(V(0,0,5),V(0,0,-25),3.5,Navy);
        Bat.Add(V(0,0,-54),V(6,10.8,62),0xF5D190);
        Bat.Add(V(0,0,-42),V(6.3,11,17),Blue);
        P->BallGrip = Part<USceneComponent>(Root,V(24,P->LeftArm ? -22 : 22,98));
        FParts(P->BallGrip).Oval(V::ZeroVector,V(7.2),White);
    }
}

void AActionRig::ApplyMotion(const FPlayerMotion& M)
{
    if (M.DeliveryPose) { Animate(M.Sample,M.Plan,M.Slot==11); return; }
    FieldPose(M.Feet,M.Facing,M.Speed,M.Time,M.Field.Ball.P,M.Field.Held==M.Slot,M.Celebrate);
    if (Blade && M.Extension>0)
    {
        const double Sign=M.Facing.X>0 ? 1 : -1;
        const V Tip=M.Feet+V(Sign*M.Extension,29*Sign,2);
        const V Grip=Blade->GetComponentLocation();
        const V Axis=Grip-Tip;
        Blade->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(Axis).ToQuat(),Grip,V(1,1,Axis.Size()/85)));
    }
    else if (Blade) Blade->SetWorldScale3D(V(1));
}

void ACricketFigure::AssignRole(int Slot)
{
    SetActorHiddenInGame(Slot < 0);
    BatGrip->SetVisibility(Slot == 0 || Slot == 1,true);
    BallGrip->SetVisibility(Slot == 2,true);
    Pads->SetVisibility(Slot == 0 || Slot == 1 || Slot == 3,true);
}

// Physical laboratory figures use the same material palette as the statistical XIs.
ADeliveryBall::ADeliveryBall()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Centre")));
    Flight = CreateDefaultSubobject<UBallFlightComponent>(TEXT("Flight"));
}

void ADeliveryBall::BuildShell()
{
    FParts Shell(GetRootComponent());
    const double Diameter = Flight->RadiusCm*2;
    Shell.Oval(V(0),V(Diameter),0xBF1435);
    Shell.Add(V(0),V(Diameter+.05,Diameter+.05,.24),White,FRotator::ZeroRotator,2);
}

AActionRig::AActionRig()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Rig")));
}

void AActionRig::Build(bool Batter,int Id,bool Swap)
{
    const uint32 Kit = Batter!=Swap ? Blue : Red, Trim = Batter!=Swap ? Gold : White, Skin = 0xAB6941;
    Torso = Part<USceneComponent>(GetRootComponent());
    FParts M(Torso);
    M.Oval(V(0,0,94),V(34,40,29),Navy);
    M.Oval(V(1,0,121),V(33,45,66),Kit);
    M.Oval(V(1,0,143),V(32,54,25),Kit);
    M.Link(V(1,0,149),V(1,0,161),17,Skin);
    M.Link(V(1,0,150),V(1,0,154),21,Trim);
    M.Oval(V(4,0,168),V(24,23,30),Skin);
    M.Oval(V(2,0,177),V(30,29,20),Kit);
    M.Oval(V(14,0,174),V(25,29,3),Kit);
    Badge=M.Label(V(-16,0,129),180,FString::FromInt(Id%100),18);
    for (int S : {-1,1})
    {
        M.Oval(V(15,S*4,169),V(2,3,2),Navy);
        if (Batter)
        {
            M.Link(V(6,S*13,174),V(17,S*11,158),1.4,Navy);
            M.Link(V(17,S*11,158),V(18,0,158),1.2,Navy);
            M.Link(V(14,S*12,164),V(19,0,164),1.2,Navy);
        }
        // Upper arm, forearm, hand, thigh, shin and shoe.
        for (int J=0; J<6; ++J)
        {
            auto* Joint = Part<USceneComponent>(GetRootComponent());
            Joints.Add(Joint);
            FParts Bone(Joint);
            if (J==0) { Bone.Oval(V(0),V(16,16,42),Kit); Bone.Link(V(0,0,8),V(0,0,12),15,Trim); }
            if (J==1) Bone.Oval(V(0),V(12,12,42),Skin);
            if (J==2) Bone.Oval(V(0),Batter ? V(16,15,18) : V(10,10,14),Batter ? White : Skin);
            if (J==3) Bone.Oval(V(0),V(21,21,59),Navy);
            if (J==4)
            {
                Bone.Oval(V(0),V(15,15,57),Navy);
                if (Batter) Bone.Oval(V(7,0,-2),V(16,19,56),White);
            }
            if (J==5) Bone.Oval(V(6,0,0),V(30,15,13),White);
        }
    }
    if (Batter)
    {
        Blade = Part<USceneComponent>(GetRootComponent());
        FParts Bat(Blade);
        Bat.Link(V(0,0,9),V(0,0,-26),3.6,Navy);
        Bat.Add(V(0,0,-54),V(6,10.8,62),0xF8D59B);
        Bat.Add(V(0,0,-40),V(6.2,11,19),Blue);
        Bat.Add(V(0,0,-53),V(6.2,11,3),Gold);
    }
}

void AActionRig::Animate(const Physical::FSample& F,const Physical::FPlan& Plan,bool Batter)
{
    const double Side = (Batter ? Plan.Batting.Left : Plan.Bowling.Left) ? -1 : 1;
    const double Return = FMath::SmoothStep(1.2,1.55,F.Age)*(1-FMath::SmoothStep(3.45,3.8,F.Age));
    const double Wind = FMath::SmoothStep(-.56,-.25,F.Age)*(1-FMath::SmoothStep(.22,.63,F.Age));
    const double Travel = F.Bowler.X+842;
    const double Phase = Travel*2*PI/Plan.Bowling.Stride;
    const double Motion = FMath::SmoothStep(.5,.78,F.Time)*(1-FMath::SmoothStep(.55,.82,F.Age)+Return);
    const double Trigger = FMath::SmoothStep(-.32,-.12,F.Age);
    const double Stroke = FMath::SmoothStep(.12,.47,F.Age);
    const FRotator Facing(0,Batter ? Side*(113+22*Stroke) : Return*180,0);
    const V Origin = Batter ? V(899-F.Foot*.9,Side*27,1-5*Trigger) : F.Bowler;
    const auto World = [&](V Local){return Origin+Facing.RotateVector(Local);};
    Torso->SetWorldLocationAndRotation(Origin,Facing);
    if (Batter) Blade->SetWorldLocationAndRotation(F.Bat.Grip,F.Bat.Rotation());
    for (int I=0; I<2; ++I)
    {
        const int J=I*6;
        const double S = I ? 1. : -1.;
        const double Cycle = S*cos(Phase)*Motion;
        const auto Bone = [&](int Index,V A,V B,double Rest)
        {
            const V D = B-A;
            Joints[J+Index]->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(D).ToQuat(),
                (A+B)*.5,V(1,1,D.Size()/Rest)));
        };
        const V Shoulder = World(V(0,S*21,143));
        V Hand;
        if (Batter) Hand = F.Bat.Grip + F.Bat.Rotation().RotateVector(V(0,0,7*S*Side));
        else if (S==Side && !Return)
        {
            // F.Hand is the ball centre inside the fingertips, ahead of the palm.
            Hand = F.Hand - V(5.8,0,2.6);
        }
        else Hand = World(V(23-Cycle*36,S*26,109+20*Motion+Wind*(35-64*FMath::SmoothStep(-.22,.12,F.Age))));
        const double Bend = Batter ? 1 : (S==Side ? 1-Wind : 1.);
        const V Elbow = (Shoulder+Hand)*.5+Facing.RotateVector(V(-13,S*9,-10)*Bend);
        Bone(0,Shoulder,Elbow,33);
        Bone(1,Elbow,Hand,33);
        Joints[J+2]->SetWorldLocationAndRotation(Hand,Facing);
        const V Hip = World(V(0,S*11,92));
        V Foot = Batter ? V(907-S*Side*(25+F.Foot),Side*27-S*10,8+5*sin(PI*Stroke)) :
            World(V(Cycle*39-Wind*64,S*14,0));
        if (Plan.LiveField && !Batter && S==Side)
            Foot.X=FMath::Lerp(Foot.X,-906+Plan.FootError,FMath::Max(0.,1-std::abs(F.Age)*9));
        if (!Batter) Foot.Z = 8+std::max(0.,S*sin(Phase))*Motion*34;
        const V Knee = (Hip+Foot)*.5+Facing.RotateVector(V(9+(.6*std::max(0.,Foot.Z-8)),0,0));
        Bone(3,Hip,Knee,44);
        Bone(4,Foot,Knee,44);
        Joints[J+5]->SetWorldLocationAndRotation(Foot,Facing);
    }
}

void AActionRig::FieldPose(V P,V Direction,double Pace,double Time,V Ball,bool Holding,bool Cheer)
{
    Direction.Z=0;
    const FRotator R=Direction.Rotation();
    const double Run=FMath::Min(1.,Pace/620);
    const double Near=Blade ? 0. : FMath::SmoothStep(0.,125.,215-(Ball-P).Size2D());
    const double Crouch=Near*FMath::Clamp(112-Ball.Z,0.,64.);
    const auto World=[&](V L){return P+R.RotateVector(L);};
    Torso->SetWorldLocationAndRotation(World(V(Crouch*.38,0,-Crouch)),R);
    for (int I=0; I<2; ++I)
    {
        const int J=I*6;
        const double S=I ? 1. : -1.;
        const double Phase=Time*13.5;
        const double Step=S*Run*cos(Phase);
        const auto Bone=[&](int Index,V A,V B,double Rest)
        {
            const V D=B-A;
            Joints[J+Index]->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(D).ToQuat(),
                (A+B)*.5,V(1,1,D.Size()/Rest)));
        };
        const V Hip=World(V(Crouch*.38,S*11,92-Crouch));
        const V Foot=World(V(43*Step,14*S,8+Run*std::max(0.,S*sin(Phase))*36));
        const V Knee=(Hip+Foot)*.5+R.RotateVector(V(10+.5*Crouch+.45*(Foot.Z-8),0,0));
        Bone(3,Hip,Knee,44);
        Bone(4,Foot,Knee,44);
        Joints[J+5]->SetWorldLocationAndRotation(Foot,R);
        const V Shoulder=World(V(Crouch*.38,21*S,143-Crouch));
        V Hand=World(V(16-39*Step,29*S,90+Run*24-Crouch));
        if (Cheer && !Holding) Hand=World(V(6,43*S,202));
        else if (Near>0)
        {
            const V Goal=Ball+R.RotateVector(V(-3,7*S,0));
            Hand=FMath::Lerp(Hand,Shoulder+(Goal-Shoulder).GetClampedToMaxSize(80.),Holding ? 1. : Near);
        }
        const V Elbow=(Shoulder+Hand)*.5+R.RotateVector(V(-15,S*10,-7));
        Bone(0,Shoulder,Elbow,33);
        Bone(1,Elbow,Hand,33);
        Joints[J+2]->SetWorldLocationAndRotation(Hand,R);
        if (Blade && I) Blade->SetWorldLocationAndRotation(Hand,R.Quaternion()*FQuat(V(0,1,0),.25+Run*.72));
    }
}
