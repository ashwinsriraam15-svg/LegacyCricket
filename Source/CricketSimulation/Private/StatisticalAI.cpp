#include "Scorebook.h"
#include <algorithm>

namespace Legacy::Cricket
{
int FStatisticalAI::Draw(int Range)
{
    // Fixed-width integer stream, including seed zero.
    Random = Random * 1664525u + 1013904223u;
    return static_cast<int>((static_cast<std::uint64_t>(Random) * Range) >> 32);
}

static int Skill(const FProfile& P, EPitch Pitch)
{
    const bool Spin = P.Style == EStyle::Spin;
    const bool Suited = Pitch == (Spin ? EPitch::Turning : EPitch::Seam);
    return (P.Accuracy + (Spin ? P.Spin : P.Pace) + P.Variations) / 3 + 9 * Suited;
}

FDecision FStatisticalAI::Next(const FScorebook& Book)
{
    FDecision D{};
    if (!Book.Live()) return D;
    const int I = Book.Side();
    const auto& Setup = Book.Fixture();
    const auto& Field = Setup.Teams[1-I];
    const auto& S = I ? Book.Match().Second() : Book.Match().First();
    const auto& Card = Book.Card(I);
    const auto& Bat = *Setup.Teams[I].Find(Card.Order[S.Striker-1]);
    const int Left = Book.Match().BallLimit() - S.LegalBalls;
    const bool Death = Left <= 24;
    const bool Early = S.LegalBalls < 36 && !Death;
    int Best = -1000;
    for (int Id : Field.Options)
    {
        if (!Book.CanBowl(Id)) continue;
        const auto& P = *Field.Find(Id);
        const int Fatigue = Card.Bowl.at(Id).Balls * (100-P.Stamina) / 80;
        const int Value = Skill(P,Setup.Pitch) - Fatigue + 6 * (Early && P.Style == EStyle::Pace)
            + (Death ? P.Variations / 8 : 0) + Draw(26 - Field.Find(Field.Captain)->Captaincy / 5);
        if (Value > Best) { Best = Value; D.Bowler = Id; }
    }
    if (!D.Bowler) return D;
    const auto& Bowl = *Field.Find(D.Bowler);
    const int Pressure = I ? std::clamp(static_cast<int>(Book.RequiredRate()*4)-32,-20,30) : 0;
    const int Urgency = Death ? 22 + (24-Left)/2 : (Early ? 5 : -4);
    D.Risk = std::clamp(Bat.Aggression + Urgency + Pressure - (Death ? 1 : 3)*S.Wickets
        + 30*Card.FreeHit, 5, 100);
    D.Shot = D.Risk > 67 ? EShotPlan::Attack : D.Risk < 40 ? EShotPlan::Protect : EShotPlan::Rotate;
    D.Plan = Death && Bowl.Style == EStyle::Pace ? EDeliveryPlan::Yorker :
        Draw(150) < Bowl.Variations ? EDeliveryPlan::Variation : EDeliveryPlan::Stock;
    const int Ability = (Bat.Technique + Bat.Timing + Bat.Concentration + Bat.Form + Bat.Confidence +
        (Bowl.Style == EStyle::Spin ? Bat.VsSpin : Bat.VsPace)) / 6;
    const int Edge = Ability - Skill(Bowl,Setup.Pitch) - (D.Plan == EDeliveryPlan::Stock ? 0 : 3);
    auto& Ball = D.Ball;
    const int Control = Draw(10000);
    if (Control < 560 - 5*Bowl.Accuracy)
    {
        Ball.Call = ECall::Wide;
        Ball.Runs = Draw(30) == 0 ? 1 : 0;
    }
    else
    {
        if (Control < 760 - 7*Bowl.Accuracy) Ball.Call = ECall::NoBall;
        const int Danger = std::clamp(90 + 5*D.Risk - 4*Edge, 80, 1100);
        const int Chance = Draw(10000);
        if (Chance < 95 - Bat.Running/2)
        {
            Ball.Wicket = Draw(2) ? EDismissal::RunOutStriker : EDismissal::RunOutPartner;
            D.Fielder = Field.Order[Draw(11)];
        }
        else if (!Card.FreeHit && Ball.Call == ECall::Legal && Chance < Danger)
        {
            const int Kind = Draw(100);
            if (Kind < 60)
            {
                D.Fielder = Field.Order[Draw(11)];
                Ball.Wicket = EDismissal::Caught;
            }
            else if (Kind < 67 && Bowl.Style == EStyle::Spin)
            {
                Ball.Wicket = EDismissal::Stumped;
                D.Fielder = Field.Keeper;
            }
            else Ball.Wicket = Kind < 83 ? EDismissal::Bowled : EDismissal::LBW;
        }
        else
        {
            const int Roll = Draw(1000);
            const int Six = std::clamp(D.Risk + Bat.Power/2 + Edge/2 - 43, 4, 185);
            const int Four = std::clamp(56 + D.Risk + Edge, 25, 210);
            if (Roll < Six + Four)
            {
                Ball.Runs = Roll < Six ? 6 : 4;
                D.Boundary = true;
            }
            else if (Roll < Six + Four + 20)
            {
                Ball.Runs = 1;
                Ball.Credit = Draw(4) ? ECredit::LegBye : ECredit::Bye;
            }
            else if (Roll < Six + Four + 100) Ball.Runs = Draw(12) ? 2 : 3;
            else if (Roll < 620 + Edge/2) Ball.Runs = 1;
        }
    }
    if (I && !D.Boundary)
    {
        const int Need = Book.Target() - static_cast<int>(S.Total()) - (Ball.Call != ECall::Legal);
        Ball.Runs = std::min(Need, Ball.Runs);
        if (!Ball.Runs) Ball.Credit = ECredit::Bat;
    }
    return D;
}

bool RunMatch(FScorebook& Book, IOutcomeSource& Source)
{
    while (Book.Live()) if (!Book.Record(Source.Next(Book))) return false;
    return Book.Valid();
}
}
