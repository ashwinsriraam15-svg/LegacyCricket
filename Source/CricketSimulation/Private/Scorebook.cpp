#include "Scorebook.h"
#include <algorithm>
#include <set>

namespace Legacy::Cricket
{
const FProfile* FTeam::Find(int Player) const
{
    for (const auto& P : Squad) if (P.Id == Player) return &P;
    return nullptr;
}

bool FFixture::Valid() const
{
    if ((Code!=ECode::Original && Code!=ECode::October2026) || MatchId <= 0 || Teams[0].Id == Teams[1].Id || Overs < 1 || Overs > 20 ||
        Quota < 1 || Quota > 4 || Pitch < EPitch::Balanced || Pitch > EPitch::Turning) return false;
    std::set<int> Registered;
    for (const auto& T : Teams)
    {
        if (T.Id <= 0 || T.Name.empty() || T.Order.size() != 11) return false;
        for (const auto& P : T.Squad)
        {
            if (P.Id <= 0 || !Registered.insert(P.Id).second || P.Name.empty() ||
                P.Primary < ERole::Batter || P.Primary > ERole::Bowler ||
                P.Secondary < ERole::Batter || P.Secondary > ERole::Bowler ||
                P.Style < EStyle::None || P.Style > EStyle::Spin) return false;
            for (int V : {P.Technique,P.Timing,P.Power,P.VsPace,P.VsSpin,P.Aggression,P.Accuracy,
                P.Pace,P.Spin,P.Variations,P.Fielding,P.Catching,P.Keeping,P.Running,P.Stamina,
                P.Concentration,P.Intelligence,P.Captaincy,P.Confidence,P.Form})
                if (V < 0 || V > 100) return false;
        }
        std::set<int> XI, Options;
        for (int Id : T.Order) if (!T.Find(Id) || !XI.insert(Id).second) return false;
        if (!XI.count(T.Captain) || !XI.count(T.Keeper) || !T.Find(T.Keeper)->Keeping) return false;
        for (int Id : T.Options)
            if (!XI.count(Id) || !Options.insert(Id).second || Id == T.Keeper ||
                T.Find(Id)->Style == EStyle::None) return false;
        if (static_cast<int>(Options.size()) * std::min(Quota, (Overs + 1) / 2) < Overs) return false;
    }
    return true;
}

FScorebook::FScorebook(const FFixture& Setup)
    : Rules(Setup), Ready(Setup.Valid()), State(Ready ? static_cast<std::uint16_t>(Setup.Overs) : 0)
{
    if (!Ready) return;
    for (int I = 0; I < 2; ++I)
    {
        auto& C = Cards[I];
        C.Order = Rules.Teams[I].Order;
        for (int Id : C.Order) C.Bat.emplace(Id, FBatting{});
        for (int Id : Rules.Teams[1-I].Options) C.Bowl.emplace(Id, FBowling{});
    }
}

double FScorebook::CurrentRate() const
{
    const auto& S = Side() ? State.Second() : State.First();
    return S.LegalBalls ? 6.0 * S.Total() / S.LegalBalls : 0;
}

double FScorebook::RequiredRate() const
{
    return Live() && Side() ? 6.0 * (Target() - State.Second().Total()) /
        (State.BallLimit() - State.Second().LegalBalls) : 0;
}

bool FScorebook::CanBowl(int Id) const
{
    if (!Live()) return false;
    const auto& C = Cards[Side()];
    if (C.Current) return Id == C.Current;
    if (Id == C.Previous || !C.Bowl.count(Id) || C.Bowl.at(Id).Balls >= Rules.Quota * 6) return false;

    // Reserve enough alternating slots to finish, even with a tight quota.
    const int Left = Rules.Overs - (Side() ? State.Second() : State.First()).Overs() - 1;
    int Capacity = 0;
    for (const auto& [Option, Figures] : C.Bowl)
    {
        const int Remaining = Rules.Quota - Figures.Balls / 6 - (Option == Id);
        Capacity += std::min(Remaining, (Left + (Option != Id)) / 2);
    }
    return Capacity >= Left;
}

bool FScorebook::Record(FDecision D)
{
    if (!CanBowl(D.Bowler) || Events.size() >= 4096 || D.Risk < 0 || D.Risk > 100 ||
        D.Shot < EShotPlan::Protect || D.Shot > EShotPlan::Attack ||
        D.Plan < EDeliveryPlan::Stock || D.Plan > EDeliveryPlan::Yorker) return false;
    const int I = Side();
    auto& C = Cards[I];
    const auto& Field = Rules.Teams[1-I];
    const FInnings Before = I ? State.Second() : State.First();
    const int A = C.Order[Before.Striker-1], B = C.Order[Before.Partner-1];
    auto Next = C.Order.begin() + Before.Wickets + 2;
    auto Pick = std::find(Next, C.Order.end(), D.Promote);
    if (D.Promote && Pick == C.Order.end()) return false;

    auto& Ball = D.Ball;
    const bool Legal = Ball.Call == ECall::Legal;
    const int Penalty = !Legal;
    if (D.Overthrow)
    {
        if (Rules.Code!=ECode::October2026 || !D.Boundary || D.CompletedAtThrow<0 ||
            D.CompletedAtThrow>4 || Ball.Runs!=4+D.CompletedAtThrow+int(D.CrossAtThrow) ||
            Ball.Wicket!=EDismissal::None) return false;
    }
    else if (D.CompletedAtThrow || D.CrossAtThrow) return false;
    if (Ball.Runs < 0 || (!D.Overthrow && Ball.Runs > 6) || Ball.Call < ECall::Legal || Ball.Call > ECall::NoBall ||
        Ball.Credit < ECredit::Bat || Ball.Credit > ECredit::LegBye ||
        Ball.Wicket < EDismissal::None || Ball.Wicket > EDismissal::HitWicket) return false;
    if (D.Boundary && !D.Overthrow && (Ball.Wicket != EDismissal::None || (Ball.Runs != 4 &&
        !(Ball.Runs == 6 && Ball.Credit == ECredit::Bat && Ball.Call != ECall::Wide)))) return false;
    if (I && Penalty && Before.Total() == State.First().Total())
    {
        Ball = {Ball.Call};
        D.Fielder = 0;
        D.Boundary = D.Overthrow = D.CrossAtThrow = false;
        D.CompletedAtThrow=0;
    }
    if (I && !D.Boundary && Before.Total() + Ball.Runs + Penalty > Target()) return false;

    const auto W = Ball.Wicket;
    const bool Out = W != EDismissal::None;
    const bool RunOut = W == EDismissal::RunOutStriker || W == EDismissal::RunOutPartner;
    if (C.FreeHit && Out && !RunOut) return false;
    if (RunOut || W == EDismissal::Caught || W == EDismissal::Stumped)
    {
        if (std::find(Field.Order.begin(), Field.Order.end(), D.Fielder) == Field.Order.end() ||
            (W == EDismissal::Stumped && D.Fielder != Field.Keeper)) return false;
    }
    else if (D.Fielder) return false;

    if (!State.Apply(Ball)) return false;
    const auto& S = I ? State.Second() : State.First();
    const int Runs = static_cast<int>(S.BatRuns - Before.BatRuns);
    const int Wide = static_cast<int>(S.Wides - Before.Wides);
    const int NB = static_cast<int>(S.NoBalls - Before.NoBalls);
    const int Bye = static_cast<int>(S.Byes - Before.Byes);
    const int Leg = static_cast<int>(S.LegByes - Before.LegByes);
    const int Dismissed = Out ? (W == EDismissal::RunOutPartner ? B : A) : 0;
    const int Seq = static_cast<int>(Events.size()) + 1;
    Events.push_back({Rules.MatchId,I+1,Seq,Before.LegalBalls+1,A,B,C.FreeHit,D,
        Runs,Wide,NB,Bye,Leg,Dismissed,S,State.Phase(),int(Rules.Code)});

    if (D.Promote) std::rotate(Next, Pick, Pick+1);
    if (C.Stands.empty()) C.Stands.push_back({A,B});
    auto& Stand = C.Stands.back();
    Stand.Runs += Runs + Wide + NB + Bye + Leg;
    Stand.LegalBalls += Legal;
    auto& Batter = C.Bat.at(A);
    Batter.Batted = C.Bat.at(B).Batted = true;
    Batter.Runs += Runs;
    Batter.Balls += !Wide;
    Batter.Fours += D.Boundary && !D.Overthrow && Runs == 4;
    Batter.Sixes += D.Boundary && !D.Overthrow && Runs == 6;

    auto& Bowler = C.Bowl.at(D.Bowler);
    Bowler.Balls += Legal;
    Bowler.Wides += Wide;
    Bowler.NoBalls += NB;
    Bowler.Runs += Runs + Wide + NB;
    C.OverRuns += Runs + Wide + NB;
    C.Current = D.Bowler;
    C.FreeHit = Rules.FreeHits && (NB || (C.FreeHit && !Legal));
    if (Legal && !S.BallsInOver())
    {
        Bowler.Maidens += C.OverRuns == 0;
        C.Previous = D.Bowler;
        C.Current = C.OverRuns = 0;
    }
    if (Out)
    {
        auto& Victim = C.Bat.at(Dismissed);
        Victim.Out = W;
        Victim.Fielder = D.Fielder;
        if (!RunOut)
        {
            Victim.WicketBowler = D.Bowler;
            ++Bowler.Wickets;
        }
        C.Falls.push_back({Dismissed,static_cast<int>(S.Total()),S.LegalBalls,Seq});
        if (Live() && Side() == I)
        {
            C.Stands.push_back({C.Order[S.Striker-1],C.Order[S.Partner-1]});
            C.Bat.at(C.Order[S.Wickets+1]).Batted = true;
        }
    }
    return true;
}

bool FScorebook::Replay(const std::vector<FBallEvent>& Log)
{
    FScorebook Copy(Rules);
    if (!Copy.Valid()) return false;
    for (const auto& E : Log)
        if (!Copy.Record(E.Decision) || Copy.Events.back() != E) return false;
    *this = std::move(Copy);
    return true;
}
}
