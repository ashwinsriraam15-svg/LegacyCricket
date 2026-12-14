#include "DemoFixture.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace Legacy::Cricket::Validation
{
constexpr auto Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
using C = ECall;
using W = EDismissal;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSelectionTest, "LegacyCricket.Scoring.Selection", Flags)
bool FSelectionTest::RunTest(const FString&)
{
    auto F = Fiction();
    TestTrue(TEXT("Registered"), F.Valid());
    auto& T = F.Teams[0];
    T.Order[0] = 102;
    TestFalse(TEXT("Duplicate"), F.Valid());
    T.Order[0] = 101;
    T.Keeper = 103;
    TestFalse(TEXT("Keeper"), F.Valid());
    T.Keeper = 102;
    T.Captain = 112;
    TestFalse(TEXT("Reserve captain"), F.Valid());
    T.Captain = 104;
    T.Options.resize(4);
    TestFalse(TEXT("Insufficient capacity"), F.Valid());
    F = Fiction();
    F.Teams[1].Squad.back().Id = 101;
    TestFalse(TEXT("Identity collision"), F.Valid());
    F = Fiction();
    F.Overs = 3;
    F.Quota = 1;
    FScorebook B(F);
    TestFalse(TEXT("Unselected"), B.CanBowl(212));
    TestTrue(TEXT("Wide starts over"), B.Record({206,{C::Wide}}));
    TestFalse(TEXT("No mid-over switch"), B.Record({207,{}}));
    for (int N = 0; N < 6; ++N) B.Record({206,{C::Legal,1,W::None,ECredit::Bye}});
    TestFalse(TEXT("Consecutive overs"), B.CanBowl(206));
    for (int N = 0; N < 6; ++N) B.Record({207,{C::Legal,1,W::None,ECredit::LegBye}});
    TestTrue(TEXT("Byes maiden"), B.Card(0).Bowl.at(206).Maidens == 0 && B.Card(0).Bowl.at(207).Maidens == 1);
    TestFalse(TEXT("Quota"), B.CanBowl(206));
    TestTrue(TEXT("Fresh option"), B.CanBowl(208));
    F = Fiction();
    F.Overs = 5;
    F.Quota = 2;
    F.Teams[1].Options.resize(3);
    FScorebook Tight(F);
    for (int Id : {206,207,206})
        for (int N = 0; N < 6; ++N) TestTrue(TEXT("Tight schedule"), Tight.Record({Id,{}}));
    TestTrue(TEXT("Two options remain"), Tight.CanBowl(207) && Tight.CanBowl(208));
    for (int N = 0; N < 6; ++N) Tight.Record({208,{}});
    TestFalse(TEXT("No consecutive overs with spare quota"), Tight.CanBowl(208));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCardTest, "LegacyCricket.Scoring.Cards", Flags)
bool FCardTest::RunTest(const FString&)
{
    FScorebook B(Fiction());
    TestFalse(TEXT("Active batsman"), B.Record({206,{},0,101}));
    TestTrue(TEXT("No ball plus byes"), B.Record({206,{C::NoBall,2,W::None,ECredit::Bye}}));
    B.Record({206,{C::Wide,1}});
    TestFalse(TEXT("Free hit survives wide"), B.Record({206,{C::Legal,0,W::Bowled}}));
    B.Record({206,{C::Legal,4},0,0,true});
    B.Record({206,{C::Legal,1,W::None,ECredit::LegBye}});
    B.Record({206,{C::Legal,6},0,0,true});
    B.Record({206,{C::Legal,0,W::Caught},201,105});
    B.Record({206,{C::Legal,1,W::RunOutPartner,ECredit::Bat,true},202});
    B.Record({206,{}});
    const auto& S = B.Match().First();
    const auto& K = B.Card(0);
    TestTrue(TEXT("Team"), S.Total() == 17 && S.Wickets == 2 && S.Byes == 2 && S.LegByes == 1 &&
        S.Wides == 2 && S.NoBalls == 1 && B.CurrentRate() == 17);
    const auto& A = K.Bat.at(101);
    TestTrue(TEXT("Caught"), A.Runs == 6 && A.Balls == 3 && A.Sixes == 1 && A.Rate() == 200 &&
        A.WicketBowler == 206 && A.Fielder == 201 && !A.NotOut());
    const auto& P = K.Bat.at(102);
    TestTrue(TEXT("Partner"), P.Fours == 1 && P.Balls == 2 && P.WicketBowler == 0 && P.Out == W::RunOutPartner);
    TestTrue(TEXT("Promotion and crossing"), K.Order[2] == 105 && K.Bat.at(105).NotOut() &&
        K.Bat.at(105).Balls == 2 && K.Order[S.Striker-1] == 103);
    const auto& R = K.Bowl.at(206);
    TestTrue(TEXT("Bowler"), R.Balls == 6 && R.Runs == 14 && R.Economy() == 14 && R.Wickets == 1 &&
        R.Wides == 2 && R.NoBalls == 1);
    TestTrue(TEXT("Partnerships"), K.Stands.size() == 3 && K.Stands[0].Runs == 16 &&
        K.Stands[1].Runs == 1 && K.Falls.size() == 2 && K.Falls[1].Total == 17);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEndingTest, "LegacyCricket.Scoring.Endings", Flags)
bool FEndingTest::RunTest(const FString&)
{
    auto F = Fiction();
    F.Overs = 2;
    FScorebook B(F);
    for (int N = 0; N < 10; ++N) B.Record({N < 6 ? 206 : 207,{C::Legal,0,W::Bowled}});
    TestTrue(TEXT("Ten down"), B.Target() == 1 && B.RequiredRate() == 0.5 && B.Card(0).Falls.size() == 10);
    FScorebook Level = B;
    FScorebook Chase = B;
    TestTrue(TEXT("Winning boundary"), Chase.Record({106,{C::Legal,4},0,0,true}) &&
        Chase.Match().Phase() == EPhase::Chased && Chase.Card(1).Bat.at(201).Fours == 1 &&
        Chase.Match().Second().Total() == 4);
    for (int N = 0; N < 12; ++N) Level.Record({N < 6 ? 106 : 107,{}});
    TestTrue(TEXT("Tie"), Level.Match().Phase() == EPhase::Tie);
    TestFalse(TEXT("Excess running"), B.Record({106,{C::Legal,2}}));
    B.Record({106,{C::NoBall,6},0,0,true});
    TestTrue(TEXT("Winning penalty"), B.Match().Phase() == EPhase::Chased && B.Match().Second().Total() == 1 &&
        B.Card(1).Bat.at(201).Runs == 0 && B.History().back().Decision.Ball.Runs == 0);
    TestFalse(TEXT("Frozen"), B.Record({106,{}}));
    FScorebook Copy(F);
    TestTrue(TEXT("Replay"), Copy.Replay(B.History()) && Copy.Card(0) == B.Card(0) && Copy.Card(1) == B.Card(1));
    auto Bad = B.History();
    Bad.back().After.Wides++;
    TestFalse(TEXT("Reject corrupt snapshot"), Copy.Replay(Bad));
    TestTrue(TEXT("Preserve previous book"), Copy.History() == B.History());
    return true;
}

static std::string Overs(int Balls)
{
    return std::to_string(Balls/6) + "." + std::to_string(Balls%6);
}

static std::string Dismissal(const FBatting& A, const FTeam& Field)
{
    if (!A.Batted) return "did not bat";
    if (A.NotOut()) return "not out";
    const auto Name = [&](int Id) { return Field.Find(Id)->Name; };
    if (!A.WicketBowler) return "run out (" + Name(A.Fielder) + ")";
    std::string Prefix;
    if (A.Out == W::Caught) Prefix = "c " + Name(A.Fielder) + " ";
    if (A.Out == W::Stumped) Prefix = "st " + Name(A.Fielder) + " ";
    if (A.Out == W::LBW) Prefix = "lbw ";
    return Prefix + "b " + Name(A.WicketBowler);
}

static std::string Result(const FScorebook& B)
{
    const auto& M = B.Match();
    const auto& T = B.Fixture().Teams;
    if (M.Phase() == EPhase::Tie) return "Tie";
    const bool Chased = M.Phase() == EPhase::Chased;
    const auto Margin = Chased ? 10-M.Second().Wickets : M.First().Total()-M.Second().Total();
    return T[Chased ? 1 : 0].Name + " won by " + std::to_string(Margin)
        + (Chased ? " wicket" : " run") + (Margin == 1 ? "" : "s");
}

static std::string Report(const FScorebook& B)
{
    std::ostringstream O;
    O << std::fixed << std::setprecision(2);
    const auto& F = B.Fixture();
    O << "# " << F.Teams[0].Name << " v " << F.Teams[1].Name << "\n\n**" << Result(B)
      << "**\n\nFictional T20 simulation | Match " << F.MatchId << " | Seed " << F.Seed
      << " | " << B.History().size() << " attempts | Target " << B.Target()
      << "\n\nAll players and ratings are invented for testing.\n";
    for (int I = 0; I < 2; ++I)
    {
        const auto& Team = F.Teams[I];
        const auto& Field = F.Teams[1-I];
        const auto& K = B.Card(I);
        const auto& S = I ? B.Match().Second() : B.Match().First();
        O << "\n## " << Team.Name << "  " << S.Total() << "/" << S.Wickets << " (" << Overs(S.LegalBalls)
          << " overs)\n\nPlaying XI in batting order. C denotes captain and WK denotes keeper.\n\n"
          << "| Batter | Dismissal | R | B | 4s | 6s | SR |\n|---|---|---:|---:|---:|---:|---:|\n";
        for (int Id : K.Order)
        {
            const auto& A = K.Bat.at(Id);
            O << "| " << Team.Find(Id)->Name << (Id == Team.Captain ? " (C)" : "") << (Id == Team.Keeper ? " (WK)" : "")
              << " | " << Dismissal(A,Field) << " | ";
            if (!A.Batted) O << "- | - | - | - | -";
            else
            {
                O << A.Runs << " | " << A.Balls << " | " << A.Fours << " | " << A.Sixes << " | ";
                if (A.Balls) O << A.Rate(); else O << "-";
            }
            O << " |\n";
        }
        O << "\n**Extras** " << S.Total()-S.BatRuns << " (b " << S.Byes << ", lb " << S.LegByes
          << ", wd " << S.Wides << ", nb " << S.NoBalls << ")\n\n**Fall of wickets** ";
        int Count = 0;
        for (const auto& Fall : K.Falls)
        {
            if (Count) O << ", ";
            O << ++Count << "-" << Fall.Total << " (" << Team.Find(Fall.Player)->Name << ", "
              << Overs(Fall.LegalBalls) << ")";
        }
        if (!Count) O << "None";
        O << "\n\n| Partnership | Runs | Legal balls |\n|---|---:|---:|\n";
        for (const auto& Stand : K.Stands)
            O << "| " << Team.Find(Stand.A)->Name << " & " << Team.Find(Stand.B)->Name
              << " | " << Stand.Runs << " | " << Stand.LegalBalls << " |\n";
        O << "\n\n### " << Field.Name << " bowling\n\n| Bowler | O | M | R | W | Econ | Wd | NB |\n"
          << "|---|---:|---:|---:|---:|---:|---:|---:|\n";
        for (const auto& [Id,R] : K.Bowl)
        {
            if (!R.Balls && !R.Runs) continue;
            O << "| " << Field.Find(Id)->Name << " | " << Overs(R.Balls) << " | " << R.Maidens
              << " | " << R.Runs << " | " << R.Wickets << " | ";
            if (R.Balls) O << R.Economy(); else O << "-";
            O << " | " << R.Wides << " | " << R.NoBalls << " |\n";
        }
        O << "\n### Selected deliveries\n\n";
        for (const auto& E : B.History())
        {
            if (E.Innings != I+1 || (E.BallNumber > 2 && !E.Out && !E.FreeHit &&
                E.After.LegalBalls != S.LegalBalls && !E.Wides && !E.NoBalls)) continue;
            O << "- #" << E.Sequence << " at " << (E.BallNumber-1)/6 << "." << (E.BallNumber-1)%6+1 << "  "
              << Field.Find(E.Decision.Bowler)->Name << " to " << Team.Find(E.Striker)->Name
              << (E.FreeHit ? " (free hit)" : "") << ", " << E.Bat << " off bat";
            if (E.Wides) O << ", wd " << E.Wides;
            if (E.NoBalls) O << ", nb";
            if (E.Byes) O << ", b " << E.Byes;
            if (E.LegByes) O << ", lb " << E.LegByes;
            if (E.Out) O << ", " << Team.Find(E.Out)->Name << " " << Dismissal(K.Bat.at(E.Out),Field);
            O << " (" << E.After.Total() << "/" << E.After.Wickets << ")\n";
        }
    }
    return O.str();
}

static bool Audit(const FScorebook& B, int I)
{
    const auto& K = B.Card(I);
    const auto& S = I ? B.Match().Second() : B.Match().First();
    const auto& F = B.Fixture();
    int Runs = 0, Balls = 0, Outs = 0, Credited = 0, Faced = 0, Wides = 0, NB = 0;
    int Last = 0, Current = 0;
    std::map<int,int> Used;
    for (const auto& E : B.History())
    {
        if (E.Innings != I+1) continue;
        const int Id = E.Decision.Bowler;
        if (!Current) Current = Id;
        if (Id == Last || Current != Id || !K.Bowl.count(Id) || E.Striker == E.Partner ||
            !K.Bat.count(E.Striker) || !K.Bat.count(E.Partner) || E.BallNumber != Balls+1) return false;
        Runs += E.Bat + E.Wides + E.NoBalls + E.Byes + E.LegByes;
        Outs += E.Out != 0;
        Wides += E.Wides;
        NB += E.NoBalls;
        Faced += !E.Wides;
        if (!E.Wides && !E.NoBalls)
        {
            if (++Used[Id] > F.Quota*6) return false;
            if (++Balls%6 == 0) { Last = Id; Current = 0; }
        }
        if (E.After.Total() != Runs || E.After.Wickets != Outs || E.After.LegalBalls != Balls) return false;
    }
    if (Runs != S.Total() || Outs != S.Wickets || Balls != S.LegalBalls || Balls > B.Match().BallLimit() ||
        Wides != S.Wides || NB != S.NoBalls || static_cast<int>(K.Falls.size()) != Outs ||
        (Balls < B.Match().BallLimit() && Outs < 10 && !(I && S.Total() >= B.Target()))) return false;
    for (const auto& [Id,A] : K.Bat)
    {
        if (A.Runs < A.Fours*4 + A.Sixes*6) return false;
        Runs -= A.Runs;
        Faced -= A.Balls;
        Outs -= A.Out != W::None;
        Credited += A.WicketBowler != 0;
    }
    if (Outs || Faced || Runs != S.Total()-S.BatRuns) return false;
    Runs = static_cast<int>(S.Total()-S.Byes-S.LegByes);
    for (const auto& [Id,R] : K.Bowl)
    {
        if (R.Balls != Used[Id] || R.Maidens*6 > R.Balls) return false;
        Runs -= R.Runs;
        Wides -= R.Wides;
        NB -= R.NoBalls;
        Credited -= R.Wickets;
    }
    if (Runs || Wides || NB || Credited) return false;
    for (const auto& Stand : K.Stands) { Runs += Stand.Runs; Balls -= Stand.LegalBalls; }
    return Runs == S.Total() && !Balls;
}

static bool Save(const TCHAR* File, const std::string& Data)
{
    const FString Path = FPaths::ProjectSavedDir() / TEXT("Scorebook") / File;
    return FFileHelper::SaveStringToFile(UTF8_TO_TCHAR(Data.c_str()), *Path,
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBatchTest, "LegacyCricket.Scoring.Autonomous100", Flags)
bool FBatchTest::RunTest(const FString&)
{
    std::ostringstream Csv;
    Csv << "seed,pitch,first,innings,runs,wickets,balls,wides,noballs,byes,legbyes,attempts,result\n";
    for (unsigned Seed = 1; Seed <= 100; ++Seed)
    {
        auto F = Fiction(Seed);
        if (!(Seed%2)) std::swap(F.Teams[0],F.Teams[1]);
        FScorebook B(F), Replay(F), Again(F);
        FStatisticalAI AI(F.Seed), Repeat(F.Seed);
        if (!RunMatch(B,AI) || B.Live() || !Audit(B,0) || !Audit(B,1) ||
            !Replay.Replay(B.History()) || Replay.Card(0) != B.Card(0) || Replay.Card(1) != B.Card(1) ||
            !RunMatch(Again,Repeat) || Again.History() != B.History())
        {
            AddError(FString::Printf(TEXT("Failed completion, audit or replay at seed %u"),Seed));
            return false;
        }
        for (int I = 0; I < 2; ++I)
        {
            const auto& S = I ? B.Match().Second() : B.Match().First();
            const auto Attempts = std::count_if(B.History().begin(),B.History().end(),
                [I](const auto& E){ return E.Innings == I+1; });
            Csv << Seed << "," << static_cast<int>(F.Pitch) << "," << F.Teams[0].Name << "," << I+1
                << "," << S.Total() << "," << S.Wickets << "," << S.LegalBalls << "," << S.Wides
                << "," << S.NoBalls << "," << S.Byes << "," << S.LegByes << "," << Attempts << ","
                << Result(B) << "\n";
        }
        if (Seed == 1) TestTrue(TEXT("Sample saved"), Save(TEXT("Sample.md"),Report(B)));
    }
    TestTrue(TEXT("Batch saved"), Save(TEXT("Batch.csv"),Csv.str()));
    return true;
}
}
#endif
