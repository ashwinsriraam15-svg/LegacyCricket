#include "CricketGround.h"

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

void ACricketFigure::AssignRole(int Slot)
{
    SetActorHiddenInGame(Slot < 0);
    BatGrip->SetVisibility(Slot == 0 || Slot == 1,true);
    BallGrip->SetVisibility(Slot == 2,true);
    Pads->SetVisibility(Slot == 0 || Slot == 1 || Slot == 3,true);
}
