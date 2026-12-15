#include "PhysicalDelivery.h"
#include "DemoFixture.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/PackageName.h"
#include "HAL/PlatformMemory.h"
#include <sstream>

#if WITH_DEV_AUTOMATION_TESTS
namespace Legacy::Cricket::Physical
{
constexpr auto PhysicsFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMechanicsTest,"LegacyCricket.Physics.Mechanics",PhysicsFlags)
bool FMechanicsTest::RunTest(const FString&)
{
    FBallSpec S;
    TestTrue(TEXT("Regulation ball"),S.Kg>=.1559 && S.Kg<=.163 && 2*PI*S.Radius>22.4 && 2*PI*S.Radius<22.9);
    TestTrue(TEXT("Velocity conversion"),std::abs(CmSec(144)-4000)<1.e-6 && Kmh(1000)==36);
    FBallState Ball;
    Ball.P = Vec(0,0,200);
    Ball.V = Vec(3000,0,0);
    auto Air = Ball;
    Air.Fly(S,.2);
    TestTrue(TEXT("Drag"),Air.V.X<Ball.V.X);
    S.Drag = 0;
    for (int I=0; I<240; ++I) Ball.Fly(S,Dt);
    TestTrue(TEXT("Analytic free fall"),Ball.P.Equals(Vec(1500,0,77.375),1.e-5));
    auto Firm = Ball;
    Firm.Ground(S,FSurface::Firm());
    Ball.Ground(S,FSurface::Soft());
    TestTrue(TEXT("Surface response"),Firm.V.Z>Ball.V.Z && Ball.V.Z>0 && Firm.V.X>Ball.V.X);
    TestTrue(TEXT("Swept post"),FDeliveryLab::HitsWicket({980,0,42},{1040,0,42},S.Radius));
    TestFalse(TEXT("Outside off"),FDeliveryLab::HitsWicket({980,22,42},{1040,22,42},S.Radius));
    FBatPose Bat;
    Bat.Grip = Vec(845,0,92);
    Ball.P = Vec(873,0,33);
    Ball.V = Vec(3400,0,0);
    TestTrue(TEXT("Swept blade"),FDeliveryLab::Strike(Ball,{812,0,33},Bat,Bat,S,EResponse::Block) && Ball.V.X<0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FResponseTest,"LegacyCricket.Physics.ControlledTrial",PhysicsFlags)
bool FResponseTest::RunTest(const FString&)
{
    TestTrue(TEXT("Separate map"),FPackageName::DoesPackageExist(TEXT("/Game/Maps/L_FirstBall")));
    const auto Fixture = Fiction(1);
    auto P = FPlan::From(*Fixture.Teams[1].Find(209),*Fixture.Teams[0].Find(101),4);
    P.Pitch = FSurface::Soft();
    FDeliveryLab Lab;
    Lab.Reset(P);
    Lab.Advance(Lab.ReleaseAt());
    TestTrue(TEXT("Grip alignment"),Lab.Now().Hand==Lab.Now().Ball.P && Lab.Now().Stage==EStage::Release);
    Lab.Advance(.08);
    TestTrue(TEXT("Reaction delay"),Lab.Now().Response==EResponse::Waiting);
    while (!Lab.Done()) Lab.Advance(.01);
    TestTrue(TEXT("Stopped block"),Lab.Now().Hit && Lab.Now().Result==EResult::Dot &&
        Lab.Now().Ball.Rolling && Lab.Now().Ball.V.Size()<.01);
    FScorebook Score(Fixture);
    TestTrue(TEXT("Exactly one legal dot"),Lab.Commit(Score) && !Lab.Commit(Score) &&
        Score.Match().First().LegalBalls==1 && Score.Match().First().Total()==0);
    const double SoftExit=Lab.Now().BounceSpeed;
    P.Pitch = FSurface::Firm();
    Lab.Reset(P);
    while (!Lab.Done()) Lab.Advance(.01);
    TestTrue(TEXT("Same intent, firmer surface"),Lab.Now().BounceSpeed>SoftExit);
    P.Bowling.Left = !P.Bowling.Left;
    P.Intent.Speed = 144;
    P.Intent.ErrorScale = 0;
    Lab.Reset(P);
    Lab.Advance(Lab.ReleaseAt());
    TestTrue(TEXT("Mirrored release and speed"),Lab.Now().Ball.P.Y>0 &&
        FMath::Abs(Lab.Now().Ball.V.Size()-4000)<.0001);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrialTest,"LegacyCricket.Physics.Batch120",PhysicsFlags)
bool FTrialTest::RunTest(const FString&)
{
    const auto Setup = Fiction(1);
    FDeliveryLab Lab, Other;
    std::ostringstream Report;
    Report << "trial,preset,kmh,length_cm,post_kmh,flight_s,response,hit,stumps,outcome,entries,steps\n";
    int Hits=0, Bowled=0, Dots=0, Misses=0;
    double Start = 0;
    uint64 Before = 0;
    for (int I=1; I<=120; ++I)
    {
        auto P = FPlan::From(*Setup.Teams[1].Find(209),*Setup.Teams[0].Find(101),I);
        if (I%3==1) P.Pitch = FSurface::Soft();
        if (I%3==2) P.Pitch = FSurface::Firm();
        if (I==11) { Before = FPlatformMemory::GetStats().UsedPhysical; Start=FPlatformTime::Seconds(); }
        Lab.Reset(P);
        Other.Reset(P);
        FScorebook Card(Setup);
        TestFalse(TEXT("No early scoring"),Lab.Commit(Card));
        while (!Lab.Done()) Lab.Advance(1./30);
        while (!Other.Done()) Other.Advance(1./60);
        const auto& F = Lab.Now();
        const auto& L = Lab.At(Lab.ReleaseAt());
        if (!F.Bounced || F.Ball.P.ContainsNaN() || F.Time>16 || L.Stage!=EStage::Release ||
            !L.Hand.Equals(L.Ball.P,.001) || !L.Ball.V.Equals(Lab.ReleaseVelocity(),.001) ||
            F.Time!=Other.Now().Time || F.Ball.P!=Other.Now().Ball.P || F.Result!=Other.Now().Result ||
            F.ContactAge!=Other.Now().ContactAge || F.BounceX!=Other.Now().BounceX || Lab.Capacity()>8000)
        {
            AddError(FString::Printf(TEXT("Trial %d invalid, bounce %d release %d"),I,F.Bounced,int(L.Stage)));
            return false;
        }
        Other.Reset(P);
        while (!Other.Done()) Other.Advance(1./144);
        if (Other.Now().Ball.P!=F.Ball.P || Other.Now().Time!=F.Time ||
            Other.Now().Result!=F.Result || Other.Now().BounceX!=F.BounceX ||
            Other.Now().ContactAge!=F.ContactAge || F.Result==EResult::Timeout)
        {
            AddError(FString::Printf(TEXT("Trial %d timeout or 144 Hz mismatch"),I));
            return false;
        }
        const bool Scorable = F.Result==EResult::Bowled || F.Result==EResult::Dot;
        if (Lab.Commit(Card)!=Scorable || Lab.Commit(Card) || Card.History().size()!=size_t(Scorable) ||
            Card.Match().First().Wickets!=int(F.Stumps)) return false;
        const auto Saved = Card.History();
        for (double T=0; T<F.Time; T+=.04) if (Lab.At(T).Time>T+Dt) return false;
        if (Saved!=Card.History() || Lab.Commit(Card)) return false;
        Hits += F.Hit;
        Bowled += F.Stumps;
        Dots += F.Result==EResult::Dot;
        Misses += F.Miss;
        Report << I << ',' << I%3 << ',' << Kmh(L.Ball.V.Size()) << ',' << End-F.BounceX << ','
            << F.BounceSpeed << ',' << F.Flight << ',' << int(F.Response) << ',' << F.Hit << ',' << F.Stumps
            << ',' << int(F.Result) << ',' << Card.History().size() << ',' << int(F.Time/Dt+.5) << '\n';
    }
    const double Elapsed = FPlatformTime::Seconds()-Start;
    const uint64 After = FPlatformMemory::GetStats().UsedPhysical;
    AddInfo(FString::Printf(TEXT("LAB_BATCH hits=%d bowled=%d dots=%d misses=%d last110_ms=%.3f rssBefore=%llu rssAfter=%llu capacity=%d"),
        Hits,Bowled,Dots,Misses,Elapsed*1000,Before,After,int(Lab.Capacity())));
    TestTrue(TEXT("Both contacts and misses"),Hits>0 && Misses>0 && Bowled>0);
    return FFileHelper::SaveStringToFile(UTF8_TO_TCHAR(Report.str().c_str()),
        *(FPaths::ProjectSavedDir()/TEXT("FirstBall/Batch.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
}
#endif
