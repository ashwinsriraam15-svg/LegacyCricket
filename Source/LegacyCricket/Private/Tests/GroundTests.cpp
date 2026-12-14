#include "Spectator.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"

namespace Legacy::Cricket
{
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVenueTest, "LegacyCricket.Ground.Geometry",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FVenueTest::RunTest(const FString&)
{
    TestTrue(TEXT("Map saved"), FPackageName::DoesPackageExist(TEXT("/Game/Maps/L_CricketGround")));
    TestTrue(TEXT("Pitch"), FMath::IsNearlyEqual(FGroundSize::Length,2011.68) &&
        FMath::IsNearlyEqual(FGroundSize::Width,304.8));
    TestTrue(TEXT("Markings"), FMath::IsNearlyEqual(FGroundSize::Pop,121.92) &&
        FMath::IsNearlyEqual(FGroundSize::Return,132.08) && FMath::IsNearlyEqual(FGroundSize::Circle,2743.2));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBroadcastTest, "LegacyCricket.Ground.Presentation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBroadcastTest::RunTest(const FString&)
{
    FSpectator S(1);
    TestTrue(TEXT("Initial state"), S.Book.Valid() && S.Book.Live() && S.Book.History().empty());
    TestFalse(TEXT("Paused"), S.Advance(false));
    S.Toggle();
    TestTrue(TEXT("Play"), S.Advance(false));
    S.Toggle();
    TestFalse(TEXT("Pause"), S.Advance(false));
    TestTrue(TEXT("Step"), S.Advance(true) && !S.Running);
    S.Toggle();
    S.ChangeSpeed(99);
    TestEqual(TEXT("Speed cap"), S.Speed,4);
    int Count = 2;
    while (S.Book.Live() && Count < 4096)
    {
        S.Camera(S.View+1);
        const auto& Teams = S.Book.Fixture().Teams;
        const auto& Ids = S.Active;
        const int I = S.Book.Side();
        std::set<int> Unique(Ids.begin(),Ids.end());
        if (Unique.size()!=13 || Ids[0]!=S.Card().Order[S.Score().Striker-1] ||
            Ids[1]!=S.Card().Order[S.Score().Partner-1] || !S.Book.CanBowl(Ids[2]) ||
            Ids[3]!=Teams[1-I].Keeper || S.View != (Count-1)%7) return false;
        for (int J=0; J<13; ++J)
            if (!Teams[J<2 ? I : 1-I].Find(Ids[J])) return false;
        const auto Before = Ids;
        if (!S.Advance(false)) return false;
        const auto& E = S.Book.History().back();
        if (E.Striker!=Before[0] || E.Partner!=Before[1] || E.Decision.Bowler!=Before[2] ||
            E.After != (I ? S.Book.Match().Second() : S.Book.Match().First())) return false;
        ++Count;
    }
    FScorebook Reference(Fiction(1));
    FStatisticalAI AI(1);
    TestTrue(TEXT("Same as unattended run"),RunMatch(Reference,AI) && Reference.History()==S.Book.History()
        && Reference.Card(1)==S.Card() && !S.Running && !S.Book.Live());
    return true;
}
}
#endif
