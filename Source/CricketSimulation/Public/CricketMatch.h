#pragma once

#include "CoreTypes.h"
#include <cstdint>

namespace Legacy::Cricket
{
enum class ECall { Legal, Wide, NoBall };
enum class EDismissal { None, Bowled, Caught, LBW, Stumped, RunOutStriker, RunOutPartner, HitWicket };
enum class EPhase { FirstInnings, Chase, Defended, Chased, Tie };

enum class ECredit { Bat, Bye, LegBye };
// Runs excludes the automatic extra. Wides override default Bat credit.
// Run-out identities refer to pre-ball positions.
struct FDelivery
{
    ECall Call = ECall::Legal;
    int Runs = 0;
    EDismissal Wicket = EDismissal::None;
    ECredit Credit = ECredit::Bat;
    bool Crossed = false; // Additional crossing on an unfinished run-out attempt
    bool operator==(const FDelivery&) const = default;
};

struct FInnings
{
    std::int64_t BatRuns = 0;
    std::int64_t Wides = 0;
    std::int64_t NoBalls = 0;
    int LegalBalls = 0;
    int Wickets = 0;
    int Striker = 1;
    int Partner = 2;

    std::int64_t Byes = 0, LegByes = 0;
    bool operator==(const FInnings&) const = default;
    std::int64_t Total() const { return BatRuns + Wides + NoBalls + Byes + LegByes; }
    int Overs() const { return LegalBalls / 6; }
    int BallsInOver() const { return LegalBalls % 6; }
};

class CRICKETSIMULATION_API FMatch
{
public:
    explicit FMatch(std::uint16_t OversPerSide = 20);
    // Returns false without mutation for unsupported or terminal input.
    bool Apply(FDelivery Ball);
    EPhase Phase() const { return Stage; }
    const FInnings& First() const { return Opening; }
    const FInnings& Second() const { return Reply; }
    int BallLimit() const { return Limit; }

private:
    int Limit;
    EPhase Stage = EPhase::FirstInnings;
    FInnings Opening;
    FInnings Reply;
};
}
