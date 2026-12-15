#include "Athlete.h"
#include "DemoFixture.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/SkeletalMesh.h"
#include "Components/PoseableMeshComponent.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace Legacy::Cricket::Live
{
constexpr auto RigFlags=EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanKit,"LegacyCricket.Human.Kit",RigFlags)
bool FHumanKit::RunTest(const FString&)
{
    USkeleton* Shared=nullptr;
    for (const TCHAR* Name : {TEXT("SK_Field"),TEXT("SK_Bat"),TEXT("SK_Keeper")})
    {
        auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/Athletes/%s.%s"),Name,Name));
        if (!Mesh || !Mesh->GetSkeleton()) return false;
        if (!Shared) Shared=Mesh->GetSkeleton();
        TestTrue(TEXT("Common bind rig"),Shared==Mesh->GetSkeleton());
        TestTrue(TEXT("Reduced geometry available"),Mesh->GetLODNum()>=2);
        for (FName N : {FName("Root"),FName("PalmR"),FName("PalmL"),FName("ShoeR"),FName("Head"),FName("Willow")})
            TestTrue(TEXT("Required joint"),Mesh->GetRefSkeleton().FindBoneIndex(N)>=0);
        if (auto* Data=Mesh->GetResourceForRendering())
        {
            for (int I=0; I<Data->LODRenderData.Num(); ++I)
            {
                int Total=0;
                for (const auto& Section : Data->LODRenderData[I].RenderSections) Total+=Section.NumTriangles;
                AddInfo(FString::Printf(TEXT("%s LOD%d triangles=%d bones=%d"),Name,I,Total,Mesh->GetRefSkeleton().GetNum()));
            }
        }
    }
    TestTrue(TEXT("Field distance scheduling"),AAthlete::Detail(3200,false)==2 && AAthlete::Detail(3200,true)==1);
    TestTrue(TEXT("Different team kits"),FPlayerAppearanceProfile::For(101).Team!=FPlayerAppearanceProfile::For(201).Team);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanSync,"LegacyCricket.Human.Motion",RigFlags)
bool FHumanSync::RunTest(const FString&)
{
    auto* World=GEngine->GetCurrentPlayWorld();
    for (const auto& Context : GEngine->GetWorldContexts())
        if (!World && Context.WorldType==EWorldType::Editor) World=Context.World();
    if (!World) return false;
    FScorebook Book(FullFixture(1));
    FLiveConfig Config;
    Config.Full=true;
    FLiveBall Play;
    if (!Play.Prepare(Book,Config)) return false;
    auto* A=World->SpawnActor<AAthlete>();
    if (!A || !A->Setup(11)) { if (A) A->Destroy(); return false; }
    const auto& Lab=Play.Delivery();
    const int Sign=Lab.Plan().Batting.Left ? -1 : 1;
    const double T=Play.Contact().Time;
    auto Sample=[&](double Time,bool Bat)
    {
        const auto S=Lab.FollowThrough(Time);
        A->ApplyMotion({Lab.Plan(),S,Play.At(Time),Bat ? Vec(916,47*Sign,0) : S.Bowler,
            Vec(1,0,0),0.,Time,Lab.ReleaseAt(),0.,Bat ? Play.Batter(0) : Play.Agent(0).Id,Bat ? 11 : 0,true,false});
    };
    double MaxLeg=0;
    for (int Tick=-36; Tick<=36; ++Tick)
    {
        Sample(Lab.ReleaseAt()+Tick/120.,false);
        for (bool Right : {false,true})
        {
            const FVector Hip=A->Pivot(Right ? "ThighR" : "ThighL");
            const FVector Knee=A->Pivot(Right ? "ShinR" : "ShinL");
            const FVector Foot=A->Pivot(Right ? "ShoeR" : "ShoeL");
            MaxLeg=FMath::Max(MaxLeg,((Foot-Knee).Size()+(Knee-Hip).Size())/A->Look.HeightScale);
        }
    }
    AddInfo(FString::Printf(TEXT("Max height-normalized leg length %.3f cm"),MaxLeg));
    TestTrue(TEXT("Bound leg length through landing and release"),MaxLeg<88.1);
    Sample(Lab.ReleaseAt()-.085,false);
    TestTrue(TEXT("Plant"),FMath::Abs(A->Pivot(Lab.Plan().Bowling.Left ? "ShoeR":"ShoeL").Z-8)<.1);
    Sample(Lab.ReleaseAt(),false);
    const auto ReleaseHand=A->Pivot(Lab.Plan().Bowling.Left ? "PalmL":"PalmR");
    TestTrue(TEXT("Release state"),A->State==ECricketMotion::Release);
    TestTrue(TEXT("Hand at release"),ReleaseHand.Equals(Lab.At(Lab.ReleaseAt()).Ball.P,.2));
    Sample(T,true);
    const auto& Bat=Play.Contact().Bat;
    TestTrue(TEXT("Grip anchor"),A->Pivot("Willow").Equals(Bat.Grip,.1));
    TestTrue(TEXT("Hands straddle grip"),A->Pivot("PalmL").Equals(Bat.Grip+Bat.Rotation().GetAxisZ()*(Sign*5.6-6),.1) &&
        A->Pivot("PalmR").Equals(Bat.Grip-Bat.Rotation().GetAxisZ()*(Sign*5.6+6),.1));
    TestTrue(TEXT("Playback read-only"),Book.History().empty());
    TestTrue(TEXT("One publication"),Play.Commit(Book) && !Play.Commit(Book));
    A->Dress(204);
    for (int Hz : {30,60,144})
    {
        Sample(T-1./Hz,true); Sample(T,true);
        TestTrue(TEXT("Revisit contact"),A->Pivot("Willow").Equals(Bat.Grip,.1));
    }
    TestTrue(TEXT("Replay isolated"),Book.History().size()==1);
    A->Destroy();
    return true;
}
}
#endif

