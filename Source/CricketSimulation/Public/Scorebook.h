#pragma once

#include "CricketMatch.h"
#include <array>
#include <map>
#include <string>
#include <vector>

namespace Legacy::Cricket
{
enum class ERole { Batter, Keeper, AllRounder, Bowler };
enum class EStyle { None, Pace, Spin };
enum class EPitch { Balanced, Seam, Turning };
enum class EShotPlan { Protect, Rotate, Attack };
enum class EDeliveryPlan { Stock, Variation, Yorker };

struct FProfile
{
    int Id = 0; // Permanent key. Zero means absent.
    std::string Name;
    ERole Primary = ERole::Batter, Secondary = ERole::Batter;
    bool LeftHanded = false;
    bool LeftArm = false;
    EStyle Style = EStyle::None;
    int Technique = 50, Timing = 50, Power = 50, VsPace = 50, VsSpin = 50, Aggression = 50;
    int Accuracy = 50, Pace = 50, Spin = 50, Variations = 50;
    int Fielding = 50, Catching = 50, Keeping = 0, Running = 50;
    int Stamina = 50, Concentration = 50, Intelligence = 50, Captaincy = 50;
    int Confidence = 50, Form = 50;
};

struct FTeam
{
    int Id = 0;
    std::string Name;
    std::vector<FProfile> Squad;
    std::vector<int> Order, Options;
    int Captain = 0, Keeper = 0;
    CRICKETSIMULATION_API const FProfile* Find(int Player) const;
};

enum class ECode { Original=1, October2026=2 };
struct FFixture
{
    static constexpr int RulesVersion = 1;
    static constexpr int ModelVersion = 1;
    ECode Code = ECode::Original;
    bool FreeHits = true;
    int TossWinner = 0;
    int MatchId = 0;
    unsigned Seed = 1;
    EPitch Pitch = EPitch::Balanced;
    int Overs = 20, Quota = 4;
    std::array<FTeam, 2> Teams;
    CRICKETSIMULATION_API bool Valid() const;
};

struct FBatting
{
    int Runs = 0, Balls = 0, Fours = 0, Sixes = 0;
    bool Batted = false;
    EDismissal Out = EDismissal::None;
    int WicketBowler = 0, Fielder = 0;
    bool NotOut() const { return Batted && Out == EDismissal::None; }
    double Rate() const { return Balls ? 100.0 * Runs / Balls : 0; }
    bool operator==(const FBatting&) const = default;
};

struct FBowling
{
    int Balls = 0, Maidens = 0, Runs = 0, Wickets = 0, Wides = 0, NoBalls = 0;
    double Economy() const { return Balls ? 6.0 * Runs / Balls : 0; }
    bool operator==(const FBowling&) const = default;
};

struct FStand
{
    int A, B, Runs = 0, LegalBalls = 0;
    bool operator==(const FStand&) const = default;
};
struct FFall
{
    int Player, Total, LegalBalls, Sequence;
    bool operator==(const FFall&) const = default;
};

struct FCard
{
    std::vector<int> Order;
    std::map<int, FBatting> Bat;
    std::map<int, FBowling> Bowl;
    std::vector<FStand> Stands;
    std::vector<FFall> Falls;
    int Current = 0, Previous = 0, OverRuns = 0;
    bool FreeHit = false;
    bool operator==(const FCard&) const = default;
};

struct FDecision
{
    int Bowler = 0;
    FDelivery Ball;
    int Fielder = 0;
    int Promote = 0; // Move unused batter to front before this attempt
    bool Boundary = false;
    EShotPlan Shot = EShotPlan::Rotate;
    EDeliveryPlan Plan = EDeliveryPlan::Stock;
    int Risk = 0;
    // A throw to the wicket carries the running entitlement at release.
    bool Overthrow = false, CrossAtThrow = false;
    int CompletedAtThrow = 0;
    int FieldPlan = 0;
    bool operator==(const FDecision&) const = default;
};

struct FBallEvent
{
    int MatchId, Innings, Sequence, BallNumber, Striker, Partner;
    bool FreeHit;
    FDecision Decision;
    int Bat, Wides, NoBalls, Byes, LegByes, Out;
    FInnings After;
    EPhase Phase;
    int Version = FFixture::RulesVersion;
    bool operator==(const FBallEvent&) const = default;
};

class CRICKETSIMULATION_API FScorebook
{
public:
    explicit FScorebook(const FFixture& Setup);
    bool Valid() const { return Ready; }
    bool Live() const { return Ready && (State.Phase() == EPhase::FirstInnings || State.Phase() == EPhase::Chase); }
    int Side() const { return State.Phase() == EPhase::FirstInnings ? 0 : 1; }
    const FFixture& Fixture() const { return Rules; }
    const FMatch& Match() const { return State; }
    const FCard& Card(int Index) const { return Cards[Index]; }
    const std::vector<FBallEvent>& History() const { return Events; }
    int Target() const { return Side() ? static_cast<int>(State.First().Total()) + 1 : 0; }
    double CurrentRate() const;
    double RequiredRate() const;
    bool CanBowl(int Id) const;
    bool Record(FDecision Decision);
    bool Replay(const std::vector<FBallEvent>& Log);
private:
    FFixture Rules;
    bool Ready;
    FMatch State;
    std::array<FCard, 2> Cards;
    std::vector<FBallEvent> Events;
};

struct IOutcomeSource
{
    virtual ~IOutcomeSource() = default;
    virtual FDecision Next(const FScorebook&) = 0;
};

class CRICKETSIMULATION_API FStatisticalAI final : public IOutcomeSource
{
public:
    explicit FStatisticalAI(unsigned Seed) : Random(Seed) {}
    FDecision Next(const FScorebook&) override;
private:
    unsigned Random;
    int Draw(int Range);
};

CRICKETSIMULATION_API bool RunMatch(FScorebook& Book, IOutcomeSource& Source);
}
