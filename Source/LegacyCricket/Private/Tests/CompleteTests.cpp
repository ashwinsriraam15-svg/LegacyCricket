#include "LiveBall.h"
#include "DemoFixture.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include <sstream>

#if WITH_DEV_AUTOMATION_TESTS
namespace Legacy::Cricket::Live
{
constexpr auto CompleteFlags=EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
static bool Export(const TCHAR* Name,const std::ostringstream& Body)
{
    return FFileHelper::SaveStringToFile(UTF8_TO_TCHAR(Body.str().c_str()),
        *(FPaths::ProjectSavedDir()/TEXT("FullMatch")/Name),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOriginalCases,"LegacyCricket.Complete.Original",CompleteFlags)
bool FOriginalCases::RunTest(const FString&)
{
    const int Cases[][2]={{2,19},{5,2},{7,32},{10,1},{11,2},{13,33},{14,21},{15,28},{17,4},{20,3},{22,11}};
    std::ostringstream Csv;
    Csv<<"seed,ball,thrower,release_s,completed,crossed,boundary_s,atRope,award,bat,byes,legbyes,wides,nb\n";
    for (auto& Case:Cases)
    {
        auto Setup=LiveFixture(Case[0]);
        Setup.Code=ECode::Original;
        FScorebook Old(Setup);
        Setup.Code=ECode::October2026;
        FScorebook Book(Setup);
        FLiveConfig C;
        C.Surface=(Case[0]-1)%3;
        FLiveBall A,B;
        for (int I=1; I<=Case[1]; ++I)
        {
            if (!A.Prepare(Old,C) || !B.Prepare(Book,C) || !B.Commit(Book) || B.Commit(Book)) return false;
            if (I<Case[1])
            {
                if (!A.Commit(Old) || A.Result().Decision!=B.Result().Decision)
                { AddError(FString::Printf(TEXT("Drift seed=%d ball=%d"),Case[0],I)); return false; }
                continue;
            }
            const auto& R=B.Result();
            const auto& E=Book.History().back();
            AddInfo(FString::Printf(TEXT("CASE seed=%d old=%d new=%d throw=%d time=%.3f"),Case[0],int(A.Result().Review),int(R.Review),R.Throws,R.BoundaryTime));
            if (A.Result().Review!=EReason::OverthrowBoundary || A.Commit(Old) ||
                A.Result().BoundaryTime!=R.BoundaryTime || R.ThrowTime>=R.BoundaryTime ||
                !E.Decision.Overthrow || E.Decision.Ball.Runs!=4+R.AtRelease+int(R.Crossed)) return false;
            Csv<<Case[0]<<','<<I<<','<<R.ThrowId<<','<<R.ThrowTime<<','<<R.AtRelease<<','<<R.Crossed
                <<','<<R.BoundaryTime<<','<<R.AtRope<<','<<E.Decision.Ball.Runs<<','<<E.Bat<<','<<E.Byes
                <<','<<E.LegByes<<','<<E.Wides<<','<<E.NoBalls<<'\n';
        }
    }
    return Export(TEXT("OriginalCases.csv"),Csv);
}
static bool Reconcile(const FScorebook& Book,int I)
{
    const auto& S=I ? Book.Match().Second() : Book.Match().First();
    const auto& Card=Book.Card(I);
    int Bat=0,Out=0,Bowling=0,Balls=0,Wickets=0,Runs=0,Legal=0,RO=0;
    for (const auto& [Id,P] : Card.Bat)
    {
        Bat+=P.Runs;
        Out+=P.Out!=EDismissal::None;
        RO+=P.Out==EDismissal::RunOutStriker || P.Out==EDismissal::RunOutPartner;
    }
    for (const auto& [Id,P] : Card.Bowl)
    {
        if (P.Balls>24) return false;
        Bowling+=P.Runs; Balls+=P.Balls; Wickets+=P.Wickets;
    }
    for (const auto& Stand : Card.Stands) { Runs+=Stand.Runs; Legal+=Stand.LegalBalls; }
    return Bat==S.BatRuns && Bowling==Bat+S.Wides+S.NoBalls && Out==S.Wickets &&
        Wickets+RO==Out && Balls==S.LegalBalls && Legal==Balls && Runs==S.Total() &&
        int(Card.Falls.size())==Out && Balls<=120;
}

static void Scorecard(std::ostringstream& Out,const FScorebook& Book)
{
    const auto& T=Book.Fixture().Teams;
    Out<<"# Physical T20 • seed "<<Book.Fixture().Seed<<"\n\nToss won by "
       <<(T[0].Id==Book.Fixture().TossWinner ? T[0].Name+" (bat)" : T[1].Name+" (field)")<<".\n";
    for (int I=0; I<2; ++I)
    {
        const auto& S=I ? Book.Match().Second() : Book.Match().First();
        const auto& C=Book.Card(I);
        Out<<"\n## "<<T[I].Name<<"  "<<S.Total()<<"/"<<S.Wickets<<"  ("<<S.Overs()<<"."<<S.BallsInOver()<<")\n\n"
            <<"|Batter|Dismissal|R|B|4|6|SR|\n|---|---|---:|---:|---:|---:|---:|\n";
        for (int Id : C.Order)
        {
            auto& P=C.Bat.at(Id);
            const char* Labels[]={"not out","bowled","caught","lbw","stumped","run out","run out","hit wicket"};
            Out<<"|"<<T[I].Find(Id)->Name<<"|"<<(P.Batted ? Labels[int(P.Out)] : "did not bat");
            if (P.Fielder) Out<<" "<<T[1-I].Find(P.Fielder)->Name;
            if (P.WicketBowler) Out<<" b "<<T[1-I].Find(P.WicketBowler)->Name;
            Out<<"|"<<P.Runs<<"|"<<P.Balls<<"|"<<P.Fours<<"|"<<P.Sixes<<"|"<<P.Rate()<<"|\n";
        }
        Out<<"\nExtras "<<S.Total()-S.BatRuns<<" (wd "<<S.Wides<<", nb "<<S.NoBalls<<", b "<<S.Byes<<", lb "<<S.LegByes<<")\n\n"
           <<"|Bowler|O|M|R|W|Wd|Nb|Econ|\n|---|---:|---:|---:|---:|---:|---:|---:|\n";
        for (const auto& [Id,P] : C.Bowl)
            Out<<"|"<<T[1-I].Find(Id)->Name<<"|"<<P.Balls/6<<"."<<P.Balls%6<<"|"<<P.Maidens<<"|"<<P.Runs<<"|"
                <<P.Wickets<<"|"<<P.Wides<<"|"<<P.NoBalls<<"|"<<P.Economy()<<"|\n";
        Out<<"\n### Fall of wickets\n\n";
        int N=0;
        for (auto& W : C.Falls) Out<<"- "<<W.Total<<"/"<<++N<<" "<<T[I].Find(W.Player)->Name<<" at "
            <<W.LegalBalls/6<<"."<<W.LegalBalls%6<<" (event "<<W.Sequence<<")\n";
        Out<<"\n### Partnerships\n\n";
        for (auto& P : C.Stands) Out<<"- "<<T[I].Find(P.A)->Name<<" and "<<T[I].Find(P.B)->Name<<" — "
            <<P.Runs<<" from "<<P.LegalBalls<<" balls\n";
    }
    auto& M=Book.Match();
    Out<<"\n## Result\n\n";
    if (M.Phase()==EPhase::Chased) Out<<T[1].Name<<" won by "<<10-M.Second().Wickets<<" wickets.";
    else if (M.Phase()==EPhase::Defended) Out<<T[0].Name<<" won by "<<M.First().Total()-M.Second().Total()<<" runs.";
    else Out<<"Tie under the league rules.";
    Out<<"\n";
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFullBatch,"LegacyCricket.Complete.T20",CompleteFlags)
bool FFullBatch::RunTest(const FString&)
{
    std::ostringstream Csv,Summary;
    Csv<<"seed,event,innings,phase,striker,partner,bowler,ability,batter,type,kmh,line,length,plan,field,promote,shot,edge,hit,legal,call,free,bat,extra,wd,nb,b,lb,boundary,wicket,out,fielder,total,wickets,balls,throws,release,completed,crossed,rope,overthrow,misfield,attempts,drops,keeper,version,reason\n";
    Summary<<"seed,toss,first,score1,w1,balls1,score2,w2,balls2,result,events,review\n";
    int Count=0,Failures=0;
    FLiveBall Play;
    const double Start=FPlatformTime::Seconds();
    for (int Seed=1; Seed<=100; ++Seed)
    {
        auto Setup=FullFixture(Seed);
        FScorebook Book(Setup);
        FLiveConfig Config;
        Config.Full=true;
        Config.Surface=(Seed-1)%3;
        int Review=0;
        while (Book.Live() && Book.History().size()<400)
        {
            const int I=Book.Side();
            const auto Before=I ? Book.Match().Second() : Book.Match().First();
            const auto& Card=Book.Card(I);
            const int Striker=Card.Order[Before.Striker-1], Partner=Card.Order[Before.Partner-1];
            const auto N=Book.History().size();
            if (!Play.Prepare(Book,Config)) { Review=10; break; }
            const auto& R=Play.Result();
            const auto& D=R.Decision;
            const auto& P=Play.Delivery().Plan();
            const auto& T=Play.Contact();
            if (!Book.CanBowl(D.Bowler) || !Play.Commit(Book)) { Review=20+int(R.Review);
                AddInfo(FString::Printf(TEXT("REJECT call=%d runs=%d wicket=%d fielder=%d promo=%d credit=%d free=%d"),int(D.Ball.Call),D.Ball.Runs,int(D.Ball.Wicket),D.Fielder,D.Promote,int(D.Ball.Credit),int(R.FreeHit)));
                const auto& F=Play.Last();
                AddInfo(FString::Printf(TEXT("STOP seed=%d held=%d lead=%d throws=%d running=%d ball=%s leadPos=%s"),
                    Seed,F.Held,F.Primary,F.Throws,int(F.Pair.Going),*F.Ball.P.ToString(),*F.Position[std::max(0,F.Primary)].ToString()));
                break; }
            if (Play.Commit(Book) || Book.History().size()!=N+1) { Review=30; break; }
            const auto E=Book.History().back();
            const auto& A=E.After;
            if (E.Striker!=Striker || E.Partner!=Partner || E.Decision!=D ||
                A.Total()!=Before.Total()+E.Bat+E.Wides+E.NoBalls+E.Byes+E.LegByes ||
                A.LegalBalls!=Before.LegalBalls+int(D.Ball.Call==ECall::Legal) ||
                !Reconcile(Book,I) || Play.At(Play.Duration()*.4).Ball.P.ContainsNaN() ||
                E!=Book.History().back()) { Review=40; break; }
            const int Stage=Before.LegalBalls<36 ? 0 : Before.LegalBalls<90 ? 1 : 2;
            Csv<<Seed<<','<<N+1<<','<<I+1<<','<<Stage<<','<<Striker<<','<<Partner<<','<<D.Bowler<<','
               <<P.Technique/10*10<<','<<Striker<<','<<(P.SpinBowling ? "spin" : P.Intent.Medium ? "medium" : "fast")
               <<','<<Physical::Kmh(Play.Delivery().ReleaseVelocity().Size())<<','<<P.Intent.Line<<','<<P.Intent.Length
               <<','<<int(D.Plan)<<','<<D.FieldPlan<<','<<D.Promote<<','<<int(T.Response)<<','<<int(T.Edge)<<','<<T.Hit
               <<','<<(D.Ball.Call==ECall::Legal)<<','<<int(D.Ball.Call)<<','<<E.FreeHit<<','<<E.Bat<<','
               <<E.Wides+E.NoBalls+E.Byes+E.LegByes<<','<<E.Wides<<','<<E.NoBalls<<','<<E.Byes<<','<<E.LegByes
               <<','<<(D.Boundary && !D.Overthrow && E.Bat>0)<<','<<int(D.Ball.Wicket)<<','<<E.Out<<','<<D.Fielder
               <<','<<A.Total()<<','<<A.Wickets<<','<<A.LegalBalls<<','<<R.Throws<<','<<R.ThrowTime<<','<<R.AtRelease
               <<','<<R.Crossed<<','<<R.BoundaryTime<<','<<D.Overthrow<<','<<R.Misfield<<','<<R.Attempts<<','<<R.Drops
               <<','<<R.KeeperTakes<<','<<E.Version<<','<<(D.FieldPlan ? "protect depth" : Stage==0 ? "attack powerplay" : "close singles")<<'\n';
            ++Count;
        }
        FScorebook Copy(Setup);
        if (!Copy.Replay(Book.History()) || Copy.Card(0)!=Book.Card(0) || Copy.Card(1)!=Book.Card(1) ||
            Copy.Match().Phase()!=Book.Match().Phase()) Review=50;
        if (Review || Book.Live() || !Book.Valid())
        {
            ++Failures;
            AddError(FString::Printf(TEXT("seed=%d event=%d review=%d"),Seed,int(Book.History().size())+1,Review));
        }
        const auto& A=Book.Match().First();
        const auto& B=Book.Match().Second();
        Summary<<Seed<<','<<Setup.TossWinner<<','<<Setup.Teams[0].Id<<','<<A.Total()<<','<<A.Wickets<<','<<A.LegalBalls
            <<','<<B.Total()<<','<<B.Wickets<<','<<B.LegalBalls<<','<<int(Book.Match().Phase())<<','<<Book.History().size()<<','<<Review<<'\n';
        if (Seed==1 && !Review)
        {
            std::ostringstream Card;
            Scorecard(Card,Book);
            if (!Export(TEXT("Scorecard.md"),Card) || !Export(TEXT("Match01.csv"),Csv)) return false;
        }
        if (Seed==5 || Seed==10 || Seed==100)
            AddInfo(FString::Printf(TEXT("FULL_BATCH seeds=%d events=%d failures=%d seconds=%.3f"),
                Seed,Count,Failures,FPlatformTime::Seconds()-Start));
    }
    return Export(TEXT("Events.csv"),Csv) && Export(TEXT("Summary.csv"),Summary) && !Failures;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchLaws,"LegacyCricket.Complete.Laws",CompleteFlags)
bool FMatchLaws::RunTest(const FString&)
{
    TestEqual(TEXT("Stopped shot misfield"),FLiveBall::Award(false,4,2,true),4);
    TestEqual(TEXT("Overthrow before crossing"),FLiveBall::Award(true,4,1,false),5);
    TestEqual(TEXT("Overthrow after crossing"),FLiveBall::Award(true,4,1,true),6);
    auto Fixture=FullFixture(1);
    const int Id=Fixture.Teams[1].Options.front();
    FScorebook Book(Fixture);
    FDecision D{};
    D.Bowler=Id;
    D.Ball.Runs=5;
    D.Overthrow=D.Boundary=D.CrossAtThrow=true;
    TestTrue(TEXT("Odd overthrow changes ends"),Book.Record(D) && Book.Match().First().Striker==2);
    D.Ball.Runs=6;
    TestFalse(TEXT("Inconsistent release evidence"),Book.Record(D));
    D.CompletedAtThrow=1;
    TestTrue(TEXT("No six to batter"),Book.Record(D) && Book.Card(0).Bat.at(Book.Card(0).Order[1]).Sixes==0);
    D.Ball.Credit=ECredit::Bye;
    TestTrue(TEXT("Byes stay off bowler"),Book.Record(D) && Book.Match().First().Byes==6 && Book.Card(0).Bowl.at(Id).Runs==11);
    D={};
    D.Bowler=Id;
    D.Ball.Call=ECall::NoBall;
    if (!Book.Record(D)) return false;
    D.Ball.Call=ECall::Wide;
    if (!Book.Record(D) || !Book.Card(0).FreeHit) return false;
    D.Ball.Call=ECall::Legal;
    D.Ball.Wicket=EDismissal::Bowled;
    TestFalse(TEXT("Free hit dismissal rejected"),Book.Record(D));
    TestTrue(TEXT("LBW in line"),FLiveBall::LegBefore(ECall::Legal,false,2,4,false,true,true,false));
    TestFalse(TEXT("Outside leg"),FLiveBall::LegBefore(ECall::Legal,false,21,4,false,true,true,false));
    TestFalse(TEXT("Bat before pad"),FLiveBall::LegBefore(ECall::Legal,false,0,2,false,true,true,true));
    TestFalse(TEXT("LBW no ball"),FLiveBall::LegBefore(ECall::NoBall,false,0,2,false,true,true,false));
    TestFalse(TEXT("Hit wicket free hit"),FLiveBall::Eligible(ECall::Legal,true,EDismissal::HitWicket));
    FPair Pair;
    Pair.GroundBat=Pair.Going=true;
    Pair.X[0]=100;
    Pair.X[1]=Crease;
    TestFalse(TEXT("On line is short"),Pair.Safe(1,1));
    Pair.X[1]=Crease-54;
    Pair.Velocity[1]=360;
    TestTrue(TEXT("Bat beats wicket"),Pair.Safe(1,1) && !FLiveBall::BreakEnd(D,Pair,1,Id));
    Pair.X[0]=100;
    Pair.X[1]=Crease-56;
    TestTrue(TEXT("Short by one centimetre"),FLiveBall::BreakEnd(D,Pair,1,Id) && D.Ball.Crossed);
    Pair.X[0]=-Crease;
    Pair.X[1]=Crease;
    Pair.Tick(.01);
    TestTrue(TEXT("Run and turn"),Pair.Runs==1 && Pair.Wait>0 && Pair.Destination(0)==1);
    FLiveConfig Config;
    Config.Full=true;
    FLiveBall Play;
    FScorebook Fresh(Fixture);
    if (!Play.Prepare(Fresh,Config)) return false;
    auto Positions=Play.At(0).Position;
    Positions[4]=Vec(-3750,-3520,0);
    TestFalse(TEXT("Third outside circle"),FLiveBall::LegalField(Positions,false,true));
    Config.Position=4;
    Config.Placement=Positions[4];
    TestFalse(TEXT("Reject illegal instruction"),Play.Prepare(Fresh,Config));
    TestTrue(TEXT("Dead recording cannot publish"),!Play.Commit(Fresh) && Fresh.History().empty());
    Config.Position=-1;
    Config.Bowler=Id;
    Config.Promote=Fixture.Teams[0].Order[5];
    if (!Play.Prepare(Fresh,Config) || !Play.Commit(Fresh)) return false;
    TestTrue(TEXT("Requested opening bowler and promotion"),Fresh.Card(0).Order[2]==Config.Promote &&
        Fresh.History().back().Decision.Bowler==Id);
    Fixture.FreeHits=false;
    FScorebook Custom(Fixture);
    D={}; D.Bowler=Id; D.Ball.Call=ECall::NoBall;
    TestTrue(TEXT("Configurable league"),Custom.Record(D) && !Custom.Card(0).FreeHit);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeshProbe,"LegacyCricket.Complete.Skeletal",CompleteFlags)
bool FMeshProbe::RunTest(const FString&)
{
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Engine/EditorMeshes/SkeletalMesh/DefaultSkeletalMesh.DefaultSkeletalMesh"));
    if (!Mesh) { AddError(TEXT("Local sample unavailable")); return false; }
    auto* Component=NewObject<USkeletalMeshComponent>();
    Component->SetSkeletalMeshAsset(Mesh);
    const int Bones=Component->GetNumBones();
    AddInfo(FString::Printf(TEXT("MESH_PROBE bones=%d root=%s"),Bones,*Component->GetBoneName(0).ToString()));
    return Bones>0 && Component->GetSkeletalMeshAsset()==Mesh;
}
}
#endif
