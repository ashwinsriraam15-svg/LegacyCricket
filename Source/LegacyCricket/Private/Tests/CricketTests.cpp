#include "MatchServices.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

namespace Legacy::Cricket
{
using C = ECall;
using W = EDismissal;
constexpr auto Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStrikeTest, "LegacyCricket.Scoring.Strike", Flags)
bool FStrikeTest::RunTest(const FString&)
{
    FMatch Match;
    const auto& S = Match.First();
    for (int Runs : {0, 1, 2, 4, 6})
    {
        TestTrue(TEXT("Accepted"), Match.Apply({C::Legal, Runs}));
    }
    TestTrue(TEXT("0.5"), S.Overs() == 0 && S.BallsInOver() == 5 && S.Striker == 2);
    Match.Apply({C::Wide});
    Match.Apply({C::NoBall, 4});
    TestTrue(TEXT("Penalties keep ends"), S.Striker == 2 && S.LegalBalls == 5);
    Match.Apply({C::Wide, 1});
    TestEqual(TEXT("Running on wide"), S.Striker, 1);
    Match.Apply({C::NoBall, 1});
    TestEqual(TEXT("Single off no-ball"), S.Striker, 2);
    Match.Apply({C::Legal, 3});
    TestTrue(TEXT("Odd sixth ball cancels end change"), S.Striker == 2 && S.Partner == 1);
    TestTrue(TEXT("1.0"), S.Overs() == 1 && S.BallsInOver() == 0);
    TestTrue(TEXT("Breakdown"), S.BatRuns == 21 && S.Wides == 3 && S.NoBalls == 2 && S.Total() == 26);
    for (int I = 0; I < 6; ++I) Match.Apply({});
    TestTrue(TEXT("Maiden swaps ends"), S.Overs() == 2 && S.Striker == 1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDismissalTest, "LegacyCricket.Scoring.Wickets", Flags)
bool FDismissalTest::RunTest(const FString&)
{
    FMatch Match;
    const auto& S = Match.First();
    Match.Apply({C::Wide, 0, W::Stumped});
    TestTrue(TEXT("Wide stumping"), S.Striker == 3 && S.Wides == 1 && !S.LegalBalls);
    Match.Apply({C::NoBall, 1, W::RunOutPartner});
    TestTrue(TEXT("Partner out"), S.Striker == 4 && S.Partner == 3 && S.Total() == 3);
    Match.Apply({C::Legal, 0, W::RunOutStriker});
    TestTrue(TEXT("Striker out"), S.Striker == 5 && S.Partner == 3);
    for (int I = 0; I < 5; ++I) Match.Apply({C::Legal, 0, W::Caught});
    TestTrue(TEXT("Catch at over end"), S.Striker == 3 && S.Partner == 10);
    Match.Apply({C::Legal, 0, W::LBW});
    Match.Apply({C::Legal, 0, W::Bowled});
    TestTrue(TEXT("All out"), S.Wickets == 10 && S.Striker == 0 && Match.Phase() == EPhase::Chase);
    TestTrue(TEXT("Fresh openers"), Match.Second().Striker == 1 && Match.Second().Partner == 2);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInvalidTest, "LegacyCricket.Scoring.Rejection", Flags)
bool FInvalidTest::RunTest(const FString&)
{
    FMatch Match;
    TestFalse(TEXT("Zero overs"), FMatch(0).Apply({}));
    const FDelivery Invalid[] = {{C::Legal,-1}, {C::NoBall,0,W::Caught}, {C::Wide,0,W::Bowled},
        {C::NoBall,0,W::Stumped}, {C::Legal,1,W::LBW}, {static_cast<C>(99)}, {C::Legal,0,static_cast<W>(99)}};
    for (auto Ball : Invalid) TestFalse(TEXT("Rejected"), Match.Apply(Ball));
    const auto& S = Match.First();
    TestTrue(TEXT("Atomic"), !S.Total() && !S.LegalBalls && !S.Wickets && S.Striker == 1 && S.Partner == 2);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FResultTest, "LegacyCricket.Scoring.Results", Flags)
bool FResultTest::RunTest(const FString&)
{
    FMatch Base(1);
    Base.Apply({C::Legal, 4});
    for (int I = 0; I < 5; ++I) Base.Apply({});
    TestTrue(TEXT("Over limit"), Base.Phase() == EPhase::Chase);
    FMatch Defence = Base;
    FMatch Tie = Base;
    Tie.Apply({C::Legal, 4});
    FMatch Penalty = Tie;
    Penalty.Apply({C::NoBall, 6});
    TestTrue(TEXT("Penalty wins immediately"), Penalty.Second().Total() == 5 && Penalty.Phase() == EPhase::Chased);
    for (int I = 0; I < 5; ++I) Tie.Apply({});
    TestTrue(TEXT("Level at close"), Tie.Phase() == EPhase::Tie);
    for (int I = 0; I < 6; ++I) Defence.Apply({});
    TestTrue(TEXT("Defended"), Defence.Phase() == EPhase::Defended);
    TestFalse(TEXT("Impossible run-out"), Base.Apply({C::Legal, 5, W::RunOutStriker}));
    Base.Apply({C::Legal, 6});
    TestTrue(TEXT("Winning boundary"), Base.Phase() == EPhase::Chased && Base.Second().Total() == 6);
    TestFalse(TEXT("Closed"), Base.Apply({C::Wide}));
    TestTrue(TEXT("Frozen"), Base.Second().Total() == 6 && Base.Second().LegalBalls == 1);
    return true;
}
}
#endif
