#include "LiveBall.h"
#include "DemoFixture.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformMemory.h"
#include <sstream>

#if WITH_DEV_AUTOMATION_TESTS
namespace Legacy::Cricket::Live
{
constexpr auto Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFieldTests,"LegacyCricket.Live.Field",Flags)
bool FFieldTests::RunTest(const FString&)
{
    FAgent A;
    A.Goal=Vec(2000,0,0);
    A.Move(.1);
    TestTrue(TEXT("Acceleration"),A.P.X>0 && A.P.X<20 && A.V.Size()<A.Speed);
    FBallState B;
    B.P=Vec(35,0,114);
    B.V=Vec(-1750,0,0);
    bool Secure=false;
    TestFalse(TEXT("Reaction delay"),A.Reach(B,.01,true,Secure));
    TestTrue(TEXT("Catch in reach"),A.Reach(B,.4,true,Secure) && Secure);
    B.P.Z=400;
    TestFalse(TEXT("Above hands"),A.Reach(B,.4,true,Secure));
    B.P.Z=190;
    B.V.X=-4200;
    A.Hands=.1;
    TestTrue(TEXT("Dropped high ball"),A.Reach(B,.5,true,Secure) && !Secure);
    B.P=Vec(7500,0,50);
    TestFalse(TEXT("Unreachable"),A.Reach(B,2,true,Secure));
    TestEqual(TEXT("Air over rope"),FLiveBall::Boundary(B,7300,6800,true,false),0);
    B.P.Z=4;
    TestEqual(TEXT("Six"),FLiveBall::Boundary(B,7300,6800,true,false),6);
    TestEqual(TEXT("Four"),FLiveBall::Boundary(B,7300,6800,true,true),4);
    TestEqual(TEXT("Byes"),FLiveBall::Boundary(B,7300,6800,false,false),4);
    TestTrue(TEXT("Keeper depth"),FKeeper::Start(true).X<FKeeper::Start(false).X);
    FAgent Keeper;
    Keeper.P=FKeeper::Start(true);
    Keeper.Facing=Vec(-1,0,0);
    Keeper.Skill=.8;
    B.P=Keeper.P+Vec(-44,0,83);
    B.V=Vec(2310,0,0);
    TestTrue(TEXT("Keeper gloves"),Keeper.Reach(B,.32,false,Secure) && Secure);
    Keeper.Skill=.15;
    B.V.X=4600;
    TestTrue(TEXT("Fumbled take"),Keeper.Reach(B,.32,false,Secure) && !Secure);
    TestFalse(TEXT("Stumping while attempting run"),FKeeper::CanStump(ECall::Legal,false,true,true));
    TestFalse(TEXT("Stumping free hit"),FKeeper::CanStump(ECall::Legal,true,false,true));
    TestTrue(TEXT("Wide stumping"),FKeeper::CanStump(ECall::Wide,false,false,true));
    TestFalse(TEXT("No ball stumping"),FKeeper::CanStump(ECall::NoBall,false,false,true));
    TestFalse(TEXT("No catch free hit"),FLiveBall::Eligible(ECall::Legal,true,EDismissal::Caught));
    TestFalse(TEXT("Wide not bowled"),FLiveBall::Eligible(ECall::Wide,false,EDismissal::Bowled));
    FPair Pair;
    Pair.Going=true;
    for (int I=0; I<230; ++I) Pair.Tick(FrameStep);
    TestTrue(TEXT("Running together"),Pair.X[0]<0 && Pair.X[1]>0 && !Pair.Runs);
    FDecision D{};
    TestTrue(TEXT("Crossed run out"),FLiveBall::BreakEnd(D,Pair,1,202) &&
        D.Ball.Wicket==EDismissal::RunOutPartner && D.Ball.Crossed);
    for (int I=0; I<190; ++I) Pair.Tick(FrameStep);
    TestTrue(TEXT("Single completed"),Pair.Runs==1 && !Pair.Going && !FLiveBall::BreakEnd(D,Pair,1,202));
    Pair.Going=true;
    Pair.Back=true;
    Pair.Tick(FrameStep);
    TestTrue(TEXT("Refusal"),Pair.Declined && Pair.Runs==1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLiveStumping,"LegacyCricket.Live.Stumping",Flags)
bool FLiveStumping::RunTest(const FString&)
{
    FLiveConfig Config;
    Config.StandUpToMedium=true;
    FLiveBall Play;
    for (int Seed=1; Seed<=255; Seed+=2)
    {
        FScorebook Book(LiveFixture(Seed));
        if (!Play.Prepare(Book,Config)) return false;
        const auto& D=Play.Result().Decision;
        if (D.Ball.Wicket!=EDismissal::Stumped) continue;
        double T=0;
        while (T<Play.Duration() && Play.At(T).Play!=EPlay::Dead) T+=FrameStep;
        const auto& F=Play.At(T);
        TestTrue(TEXT("Controlled break"),F.Held==1 && F.Target==1 &&
            F.Ball.P.Z<74 && (F.Ball.P-Vec(Physical::End,0,0)).Size2D()<6);
        TestTrue(TEXT("Exposed without a run"),F.Pair.X[0]<Crease && !F.Pair.Going);
        TestTrue(TEXT("Eligible keeper dismissal"),D.Fielder==202 && D.Ball.Call!=ECall::NoBall &&
            Play.Commit(Book) && Book.Match().First().Wickets==1);
        AddInfo(FString::Printf(TEXT("STANDING_UP seed=%d"),Seed));
        return true;
    }
    AddError(TEXT("No physical stumping in the close keeper sweep"));
    return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLiveOver,"LegacyCricket.Live.Over",Flags)
bool FLiveOver::RunTest(const FString&)
{
    FScorebook Book(LiveFixture(19));
    FLiveBall Play;
    FLiveConfig Config;
    Config.Position=4;
    Config.Placement=Vec(8000,0,0);
    TestFalse(TEXT("Reject beyond rope"),Play.Prepare(Book,Config));
    Config.Placement=Vec(-3450,-3050,0);
    Config.Promote=105;
    Config.Bowler=209;
    if (!Play.Prepare(Book,Config)) return false;
    TestEqual(TEXT("Manager field"),Play.At(0).Position[4],Config.Placement);
    TestEqual(TEXT("Registered keeper"),Play.Agent(1).Id,202);
    TestEqual(TEXT("Selected bowler"),Play.Agent(0).Id,209);
    TestTrue(TEXT("Publish manager choice"),Play.Commit(Book) && Book.Card(0).Order[2]==105);
    Config.Bowler=208;
    TestFalse(TEXT("No mid-over change"),Play.Prepare(Book,Config));
    TestFalse(TEXT("Invalid preparation clears recording"),Play.Commit(Book));
    Book=FScorebook(LiveFixture(19));
    int FirstBowler=0;
    bool Gather=false, Flight=false, Single=false, Keeper=false;
    for (int I=0; I<20 && Book.Match().First().LegalBalls<12; ++I)
    {
        const auto Prior=Book.Match().First();
        if (!Play.Prepare(Book)) return false;
        if (!I) FirstBowler=Play.Agent(0).Id;
        if (Prior.LegalBalls>=6 && FirstBowler==Play.Agent(0).Id) return false;
        for (int K=1; K<int(Play.Duration()*120); ++K)
        {
            const auto& F=Play.At(K*FrameStep);
            const auto& Last=Play.At((K-1)*FrameStep);
            for (int J=1; J<11; ++J)
                if ((F.Position[J]-Last.Position[J]).Size()>Play.Agent(J).Speed*FrameStep+.001)
                    { AddError(TEXT("Fielder discontinuity")); return false; }
            if (F.Play==EPlay::Gather && F.Held>=0)
            {
                Gather |= F.Held>=2;
                Keeper |= F.Held==1;
                if (Last.Held<0 && (F.Position[F.Held]-F.Ball.P).Size2D()>80) return false;
            }
            if (F.Play==EPlay::Return && Last.Play==EPlay::Return)
            {
                const double Travel=(F.Ball.P-Last.Ball.P).Size();
                if (Travel>40 || !F.Target || F.Held>=0) return false;
                Flight |= Travel>5 && F.Ball.V.Z<Last.Ball.V.Z;
            }
        }
        if (Book.Match().First()!=Prior || !Play.Commit(Book)) return false;
        const auto& D=Play.Result().Decision;
        if (D.Ball.Runs==1 && D.Ball.Wicket==EDismissal::None && Book.Match().First().BallsInOver()!=0)
            Single |= Book.Match().First().Striker==Prior.Partner;
    }
    TestTrue(TEXT("Two physical overs"),Book.Match().First().LegalBalls==12);
    TestTrue(TEXT("Interception and keeper control"),Gather && Keeper);
    TestTrue(TEXT("Throw flight"),Flight);
    TestTrue(TEXT("Single rotates strike"),Single);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLiveBatch,"LegacyCricket.Live.Batch",Flags)
bool FLiveBatch::RunTest(const FString&)
{
    std::ostringstream Csv;
    Csv << "seed,ball,innings,preset,batter,bowler,kmh,medium,shot,edge,hit,attempts,drops,missed,pickups,keeper,throws,overthrows,direct,stumpAttempt,call,credit,runs,boundary,wicket,review,seconds,score,legal\n";
    FLiveBall Play;
    int Trials=0, Reviews=0, Matches=0, Throws=0, Takes=0;
    int Catches=0, Drops=0, RunOuts=0, Stumped=0;
    uint64 Memory=0;
    double Start=FPlatformTime::Seconds();
    for (int Seed=1; Seed<=24; ++Seed)
    {
        auto Setup=LiveFixture(Seed);
        FScorebook Book(Setup);
        FLiveConfig Config;
        Config.Surface=(Seed-1)%3;
        for (int N=0; Book.Live() && N<60; ++N)
        {
            if (!Play.Prepare(Book,Config)) { AddError(TEXT("No legal setup")); return false; }
            const auto& R=Play.Result();
            const auto& D=R.Decision;
            const auto& T=Play.Contact();
            const auto Size=Book.History().size();
            if (Trials==30) Memory=FPlatformMemory::GetStats().UsedPhysical;
            ++Trials;
            Takes+=R.KeeperTakes;
            Throws+=R.Throws;
            const bool Ok=Play.Commit(Book);
            if (Ok!=(R.Review==EReason::None) || Play.Commit(Book) ||
                Book.History().size()!=Size+size_t(Ok))
            {
                AddError(FString::Printf(TEXT("Bad commit seed=%d ball=%d"),Seed,N));
                return false;
            }
            const auto& S=Play.Innings() ? Book.Match().Second() : Book.Match().First();
            Csv << Seed << ',' << N+1 << ',' << Play.Innings()+1 << ',' << Config.Surface << ',' << Play.Batter(0)
                << ',' << D.Bowler << ',' << Physical::Kmh(Play.Delivery().ReleaseVelocity().Size()) << ','
                << Play.Delivery().Plan().Intent.Medium << ',' << int(T.Response) << ',' << int(T.Edge) << ',' << T.Hit << ',' << R.Attempts << ',' << R.Drops
                << ',' << R.Missed << ',' << R.Pickups << ',' << R.KeeperTakes << ',' << R.Throws << ','
                << R.Overthrows << ',' << R.Direct << ',' << R.StumpAttempt << ',' << int(D.Ball.Call)
                << ',' << int(D.Ball.Credit) << ',' << D.Ball.Runs << ',' << D.Boundary << ',' << int(D.Ball.Wicket)
                << ',' << int(R.Review) << ',' << Play.Duration() << ',' << S.Total() << ',' << S.LegalBalls << '\n';
            if (!Ok) { ++Reviews; break; }
            Catches+=D.Ball.Wicket==EDismissal::Caught;
            Drops+=R.Drops;
            RunOuts+=R.Direct;
            Stumped+=D.Ball.Wicket==EDismissal::Stumped;
            if (!FLiveBall::Eligible(D.Ball.Call,R.FreeHit,D.Ball.Wicket) ||
                (D.Ball.Wicket==EDismissal::Caught && (!T.Hit || R.Attempts<=R.Drops)) ||
                (D.Ball.Wicket==EDismissal::Stumped && (!R.KeeperTakes || !R.StumpAttempt)) ||
                (R.Direct && !R.Throws)) return false;
            const auto Snapshot=Book.History().back();
            for (double Tm=0; Tm<Play.Duration(); Tm+=.05)
                if (Play.At(Tm).Ball.P.ContainsNaN()) return false;
            if (Snapshot!=Book.History().back() || Snapshot.Striker!=Play.Batter(0) ||
                Snapshot.Partner!=Play.Batter(1) || Snapshot.After!=S || Snapshot.Decision!=D) return false;
        }
        if (Book.Live() && Play.Result().Review==EReason::None) return false;
        FScorebook Copy(Setup);
        if (!Copy.Replay(Book.History()) || Copy.Card(0)!=Book.Card(0) || Copy.Card(1)!=Book.Card(1)) return false;
        Matches+=!Book.Live();
    }
    AddInfo(FString::Printf(TEXT("LIVE_BATCH attempts=%d reviews=%d matches=%d throws=%d takes=%d rss0=%llu rss1=%llu seconds=%.3f"),
        Trials,Reviews,Matches,Throws,Takes,Memory,FPlatformMemory::GetStats().UsedPhysical,FPlatformTime::Seconds()-Start));
    TestTrue(TEXT("Controlled catches and drops"),Catches>0 && Drops>0);
    TestTrue(TEXT("Direct run outs"),RunOuts>0);
    AddInfo(FString::Printf(TEXT("Stumpings %d"),Stumped));
    TestTrue(TEXT("Multi-over batch"),Trials>=300 && Matches>0 && Throws>0 && Takes>0);
    return FFileHelper::SaveStringToFile(UTF8_TO_TCHAR(Csv.str().c_str()),
        *(FPaths::ProjectSavedDir()/TEXT("LiveBall/Batch.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
}
#endif
