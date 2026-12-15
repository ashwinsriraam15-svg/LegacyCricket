#include "LiveGround.h"
#include "Engine/Engine.h"

using namespace Legacy::Cricket;

void ALiveGround::DrawCard(AGroundHUD& H,int Width,int Height)
{
    const float S=FMath::Min(Width/1440.f,Height/810.f);
    const float X=(Width-1440*S)/2,Y=(Height-810*S)/2;
    const FLinearColor Mint(.23f,1,.71f),Gold(1,.72f,.22f),Grey(.66f,.8f,.95f);
    auto Text=[&](float A,float B,const FString& Str,float Size,FLinearColor Colour=FLinearColor::White)
    { H.DrawText(Str,Colour,X+A*S,Y+B*S,GEngine->GetLargeFont(),Size*S); };
    H.DrawRect(FLinearColor(.003f,.012f,.035f,.97f),X+28*S,Y+26*S,1384*S,758*S);
    Text(60,43,TEXT("LEGACY    /    MATCH CENTRE"),1.65f,Mint);
    Text(1150,48,TEXT("TAB    Back to field"),1.25f,Grey);
    const auto& Teams=Book.Fixture().Teams;
    const auto& Match=Book.Match();
    for (int I=0; I<2; ++I)
    {
        const float L=60+I*680;
        auto& C=Book.Card(I);
        auto& A=I ? Match.Second() : Match.First();
        Text(L,94,UTF8_TO_TCHAR(Teams[I].Name.c_str()),1.82f);
        Text(L+326,94,FString::Printf(TEXT("%d / %d    (%d.%d)"),int(A.Total()),A.Wickets,A.Overs(),A.BallsInOver()),1.78f,Gold);
        Text(L,143,TEXT("BATTING"),1.14f,Grey);
        const TCHAR* Cols[]={TEXT("R"),TEXT("B"),TEXT("4"),TEXT("6"),TEXT("SR")};
        for (int J=0; J<5; ++J) Text(L+337+J*61,143,Cols[J],1.12f,Grey);
        int Row=0;
        const TCHAR* Labels[]={TEXT("not out"),TEXT("bowled"),TEXT("caught"),TEXT("lbw"),TEXT("stumped"),TEXT("run out"),TEXT("run out"),TEXT("hit wicket")};
        for (int Id:C.Order)
        {
            auto& P=C.Bat.at(Id);
            const float Top=169+Row++*24;
            Text(L,Top,UTF8_TO_TCHAR(Teams[I].Find(Id)->Name.c_str()),1.17f);
            Text(L+174,Top,P.Batted ? Labels[int(P.Out)] : TEXT("-"),1.08f,P.NotOut() ? Mint : Grey);
            const int Values[]={P.Runs,P.Balls,P.Fours,P.Sixes};
            for (int J=0; J<4; ++J) Text(L+337+J*61,Top,FString::FromInt(Values[J]),1.15f);
            Text(L+581,Top,FString::Printf(TEXT("%.1f"),P.Rate()),1.1f);
        }
        Text(L,444,FString::Printf(TEXT("EXTRAS   %d      Wd  %d      Nb  %d      B  %d      Lb  %d"),
            int(A.Total()-A.BatRuns),int(A.Wides),int(A.NoBalls),int(A.Byes),int(A.LegByes)),1.15f,Gold);
        Text(L,488,TEXT("BOWLING"),1.14f,Grey);
        const TCHAR* Head[]={TEXT("O"),TEXT("M"),TEXT("R"),TEXT("W"),TEXT("ECON")};
        for (int J=0; J<5; ++J) Text(L+265+J*79,488,Head[J],1.12f,Grey);
        Row=0;
        for (const auto& [Id,P]:C.Bowl)
        {
            const float Top=515+Row++*26;
            Text(L,Top,UTF8_TO_TCHAR(Teams[1-I].Find(Id)->Name.c_str()),1.15f);
            Text(L+265,Top,FString::Printf(TEXT("%d.%d"),P.Balls/6,P.Balls%6),1.15f);
            Text(L+344,Top,FString::FromInt(P.Maidens),1.15f);
            Text(L+423,Top,FString::FromInt(P.Runs),1.15f);
            Text(L+502,Top,FString::FromInt(P.Wickets),1.15f,Mint);
            Text(L+581,Top,FString::Printf(TEXT("%.2f"),P.Economy()),1.15f);
        }
    }
    FString Result=TEXT("IN PROGRESS");
    if (!Book.Live())
    {
        const bool Won=Match.Phase()==EPhase::Chased;
        Result=Match.Phase()==EPhase::Tie ? TEXT("TIED") : FString::Printf(TEXT("%s won by %d %s"),
            UTF8_TO_TCHAR(Teams[Won ? 1 : 0].Name.c_str()),Won ? 10-Match.Second().Wickets :
            int(Match.First().Total()-Match.Second().Total()),Won ? TEXT("wickets") : TEXT("runs"));
    }
    Text(60,716,Result,1.6f,Mint);
    Text(990,721,FString::Printf(TEXT("%d events     /     Seed %d"),int(Book.History().size()),Seed),1.22f,Grey);
}
