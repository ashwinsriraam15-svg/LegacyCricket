#pragma once
#include "Scorebook.h"

namespace Legacy::Cricket
{
inline FFixture Fiction(unsigned Seed = 1)
{
    FFixture F;
    F.MatchId = 2000 + Seed;
    F.Seed = Seed;
    F.Pitch = static_cast<EPitch>(Seed % 3);
    const char* Names[] = {"Ari Vale","Remy Pine","Dev Crest","Kit Alder","Leo Gale","Kai Moss",
        "Ray Flint","Tavi Lake","Miro Dell","Sam Briar","Asa Dune","Ivo Reed",
        "Jem Ash","Teo Ford","Lex Snow","Ravi Wren","Nico Bay","Zev Thorn",
        "Rian Bell","Cal Finch","Rio Oaks","Jai Clay","Eli Cove","Finn Day"};
    for (int I = 0; I < 2; ++I)
    {
        auto& T = F.Teams[I];
        T.Id = I+1;
        T.Name = I ? "Ember Owls" : "Harbour Kites";
        T.Keeper = 100*T.Id + 2;
        T.Captain = 100*T.Id + 4;
        for (int N = 1; N <= 12; ++N)
        {
            FProfile P;
            P.Id = 100*T.Id + N;
            P.Name = Names[12*I+N-1];
            P.Primary = N == 2 ? ERole::Keeper : N < 6 ? ERole::Batter :
                N < 8 ? ERole::AllRounder : ERole::Bowler;
            P.Secondary = N < 6 ? ERole::Batter : ERole::AllRounder;
            P.LeftHanded = N%3 == I;
            P.LeftArm = (N+I)%4 == 0;
            P.Keeping = N == 2 ? 84 : 0;
            P.Captaincy = N == 4 ? 82 : 40;
            P.Technique = P.Timing = 90-4*N+I;
            P.VsSpin = 83-3*N;
            P.VsPace = 88-4*N;
            P.Power = 54+(N*7+I)%32;
            P.Aggression = 49+(N*11+I*7)%30;
            P.Running = 72-N;
            P.Stamina = 70+N;
            if (N >= 6)
            {
                P.Style = (N+I)%3 == 0 ? EStyle::Spin : EStyle::Pace;
                P.Accuracy = 52+2*N;
                P.Pace = P.Spin = 60+N;
                P.Variations = 48+2*N;
                if (N <= 11) T.Options.push_back(P.Id);
            }
            T.Squad.push_back(P);
            if (N <= 11) T.Order.push_back(P.Id);
        }
    }
    return F;
}

inline FFixture LiveFixture(int Seed)
{
    auto Setup=Fiction(Seed);
    Setup.Code=ECode::October2026;
    Setup.Overs=3;
    Setup.Quota=1;
    for (auto& Team : Setup.Teams) for (auto& P : Team.Squad)
    {
        P.Catching=32+(P.Id*17+Seed)%61;
        P.Fielding=37+(P.Id*19+Seed)%56;
    }
    return Setup;
}

inline FFixture FullFixture(int Seed,int Overs=20)
{
    auto Setup=LiveFixture(Seed);
    Setup.Overs=Overs;
    Setup.Quota=(Overs+4)/5;
    // Select one of two pace options from the twelve, then toss before ordering innings.
    unsigned State=unsigned(Seed)*2654435761U;
    for (auto& Team : Setup.Teams)
    {
        for (auto& P : Team.Squad)
        {
            P.Concentration=48+(P.Id*7+Seed)%43;
            P.Confidence=46+(P.Id*11+Seed)%40;
            P.Pace=55+(P.Id*13+Seed)%39;
            P.Accuracy=54+(P.Id*7+Seed)%37;
        }
        auto& Reserve=Team.Squad[11];
        if (Reserve.Accuracy+Reserve.Pace>Team.Squad[10].Accuracy+Team.Squad[10].Pace)
            Team.Order.back()=Team.Options.back()=Reserve.Id;
    }
    Setup.TossWinner=1+int(State>>31);
    const bool BatFirst=(State & 0x10000)!=0;
    if ((Setup.TossWinner==2)==BatFirst) std::swap(Setup.Teams[0],Setup.Teams[1]);
    return Setup;
}
}
