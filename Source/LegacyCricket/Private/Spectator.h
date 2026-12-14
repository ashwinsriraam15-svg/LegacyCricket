#pragma once

#include "DemoFixture.h"
#include "Math/UnrealMathUtility.h"
#include <set>

namespace Legacy::Cricket
{
struct FGroundSize
{
    static constexpr double Length = 22 * 91.44;
    static constexpr double Width = 10 * 30.48;
    static constexpr double Pop = 4 * 30.48;
    static constexpr double Return = 52 * 2.54;
    static constexpr double Circle = 30 * 91.44;
};

struct FSpectator
{
    FScorebook Book;
    FStatisticalAI AI;
    FDecision Pending;
    std::array<int,13> Active{};
    bool Running = false;
    int View = 0, Speed = 1, Direction = 1;
    static constexpr float Periods[] = {5.f,2.5f,1.f,.25f,.08f};

    explicit FSpectator(unsigned Seed) : Book(Fiction(Seed)), AI(Seed) { Prepare(); }

    const FInnings& Score() const { return Book.Side() ? Book.Match().Second() : Book.Match().First(); }
    const FCard& Card() const { return Book.Card(Book.Side()); }
    void Camera(int Index) { View = (Index+7)%7; }
    void Toggle() { Running = Book.Live() && !Running; }
    void ChangeSpeed(int Amount) { Speed = FMath::Clamp(Speed+Amount,0,4); }

    // Select once per attempt. Pausing, changing views or drawing the HUD never draws RNG.
    void Prepare()
    {
        if (!Book.Live()) { Running = false; return; }
        Pending = AI.Next(Book);
        const auto& Field = Book.Fixture().Teams[1-Book.Side()];
        Active[0] = Card().Order[Score().Striker-1];
        Active[1] = Card().Order[Score().Partner-1];
        Active[2] = Pending.Bowler;
        Active[3] = Field.Keeper;
        int Index = 4;
        for (int Id : Field.Order)
            if (Id != Active[2] && Id != Active[3] && Index < 13) Active[Index++] = Id;
        Direction = Score().Overs()%2 ? -1 : 1;
    }

    bool Advance(bool Manual)
    {
        if (!Manual && !Running) return false;
        if (Manual) Running = false;
        if (!Book.Live() || !Book.Record(Pending)) { Running = false; return false; }
        Prepare();
        return true;
    }
};
}
