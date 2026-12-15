#include "CricketMatch.h"

#include <limits>
#include <utility>

namespace Legacy::Cricket
{
static bool IsSupported(FDelivery Ball)
{
    if (Ball.Runs < 0 || (Ball.Call != ECall::Legal && Ball.Call != ECall::Wide && Ball.Call != ECall::NoBall))
    {
        return false;
    }
    if (Ball.Credit != ECredit::Bat && (Ball.Call == ECall::Wide || Ball.Runs == 0 ||
        (Ball.Credit != ECredit::Bye && Ball.Credit != ECredit::LegBye))) return false;
    if (Ball.Crossed && Ball.Wicket != EDismissal::RunOutStriker &&
        Ball.Wicket != EDismissal::RunOutPartner) return false;
    switch (Ball.Wicket)
    {
    case EDismissal::None:
    case EDismissal::RunOutStriker:
    case EDismissal::RunOutPartner:
        return true;
    case EDismissal::HitWicket:
    case EDismissal::Stumped:
        return Ball.Call != ECall::NoBall && Ball.Runs == 0;
    case EDismissal::Bowled:
    case EDismissal::Caught:
    case EDismissal::LBW:
        return Ball.Call == ECall::Legal && Ball.Runs == 0;
    default:
        return false;
    }
}

FMatch::FMatch(std::uint16_t OversPerSide)
    : Limit(6 * static_cast<int>(OversPerSide))
{
}

bool FMatch::Apply(FDelivery Ball)
{
    const bool Chasing = Stage == EPhase::Chase;
    if (!Limit || (!Chasing && Stage != EPhase::FirstInnings) || !IsSupported(Ball))
    {
        return false;
    }

    FInnings& Score = Chasing ? Reply : Opening;
    const int Extra = Ball.Call == ECall::Legal ? 0 : 1;
    // The automatic penalty can end the match before any subsequent play.
    if (Chasing && Extra && Score.Total() == Opening.Total())
    {
        Ball = {Ball.Call};
    }
    const std::int64_t Added = static_cast<std::int64_t>(Ball.Runs) + Extra;
    if (Score.Total() > std::numeric_limits<std::int64_t>::max() - Added ||
        (Chasing && Ball.Wicket != EDismissal::None && Score.Total() + Added > Opening.Total()))
    {
        return false;
    }

    if (Ball.Call == ECall::Wide)
    {
        Score.Wides += Added;
    }
    else
    {
        if (Ball.Credit == ECredit::Bye) Score.Byes += Ball.Runs;
        else if (Ball.Credit == ECredit::LegBye) Score.LegByes += Ball.Runs;
        else Score.BatRuns += Ball.Runs;
        Score.NoBalls += Extra;
    }

    if (Ball.Wicket != EDismissal::None)
    {
        ++Score.Wickets;
        int& Out = Ball.Wicket == EDismissal::RunOutPartner ? Score.Partner : Score.Striker;
        Out = Score.Wickets == 10 ? 0 : Score.Wickets + 2;
    }
    if ((Ball.Runs % 2 != 0) != Ball.Crossed)
    {
        std::swap(Score.Striker, Score.Partner);
    }
    if (Ball.Call == ECall::Legal && ++Score.LegalBalls % 6 == 0)
    {
        std::swap(Score.Striker, Score.Partner);
    }

    if (Chasing && Score.Total() > Opening.Total())
    {
        Stage = EPhase::Chased;
    }
    else if (Score.Wickets == 10 || Score.LegalBalls == Limit)
    {
        if (!Chasing)
        {
            Stage = EPhase::Chase;
        }
        else
        {
            Stage = Score.Total() == Opening.Total() ? EPhase::Tie : EPhase::Defended;
        }
    }
    return true;
}
}
