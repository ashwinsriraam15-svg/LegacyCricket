#pragma once

#include "CoreTypes.h"
#include <cstdint>

namespace Legacy::Cricket
{
enum class ECall { Legal, Wide, NoBall };
enum class EDismissal { None, Bowled, Caught, LBW, Stumped, RunOutStriker, RunOutPartner };
enum class EPhase { FirstInnings, Chase, Defended, Chased, Tie };

// Resolved outcome. Runs excludes the automatic extra and is charged to
// the bat except on wides. Run-out identities refer to pre-ball positions.
struct FDelivery
{
    ECall Call = ECall::Legal;
    int Runs = 0;
    EDismissal Wicket = EDismissal::None;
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

    std::int64_t Total() const { return BatRuns + Wides + NoBalls; }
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
