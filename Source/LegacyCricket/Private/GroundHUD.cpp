#include "CricketGround.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"

using namespace Legacy::Cricket;

void AGroundHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Ground.IsValid())
    {
        TActorIterator<ACricketGround> It(GetWorld());
        if (It) Ground = *It;
    }
    if (!Canvas || !Ground.IsValid()) return;
    if (!Ground->Session)
    {
        Ground->DrawLabHUD(*this,Canvas->SizeX,Canvas->SizeY);
        return;
    }
    const auto& S = *Ground->Session;
    const auto& B = S.Book;
    const auto& K = S.Card();
    const auto& Score = S.Score();
    const auto& Team = B.Fixture().Teams[B.Side()];
    const auto& Opp = B.Fixture().Teams[1-B.Side()];
    const auto& Bowler = K.Bowl.at(S.Active[2]);
    const float Scale = FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/780.f);
    const float X = (Canvas->SizeX-1440*Scale)/2, Y = Canvas->SizeY-Scale*163;
    const FLinearColor Ink(.005f,.013f,.037f,.97f), Panel(.014f,.039f,.078f,.97f), Mint(.21f,1,.7f), Sub(.62f,.76f,.88f);
    const FLinearColor Accent = Team.Id == 1 ? FLinearColor(.015f,.15f,.63f) : FLinearColor(.62f,.018f,.064f);
    auto Box = [&](float A,float H,float W,float D,FLinearColor Color)
    { DrawRect(Color,X+A*Scale,Y+H*Scale,W*Scale,D*Scale); };
    auto Text = [&](float A,float H,const FString& Str,float Size,FLinearColor Color = FLinearColor::White)
    { DrawText(Str,Color,X+A*Scale,Y+H*Scale,GEngine->GetLargeFont(),Size*Scale*1.34f); };
    auto Name = [](const FTeam& T,int Id) {return FString(UTF8_TO_TCHAR(T.Find(Id)->Name.c_str()));};
    const TCHAR* Views[] = {TEXT("END ON"),TEXT("REVERSE"),TEXT("STADIUM"),TEXT("SQUARE"),
        TEXT("BATTER"),TEXT("BOWLER"),TEXT("FIELD")};
    const float Top = -Y/Scale+26;
    Box(36,Top,292,39,Ink);
    Box(36,Top,5,39,Mint);
    Text(52,Top+7,TEXT("LEGACY   /   T20"),1.04f);
    Text(240,Top+8,B.Live() ? (S.Running ? TEXT("LIVE") : TEXT("PAUSED")) : TEXT("FINAL"),.91f,Mint);
    Box(1110,Top,294,39,Ink);
    Text(1126,Top+7,FString::Printf(TEXT("CAM %d   %s"),S.View+1,Views[S.View]),.98f);
    Text(1324,Top+8,FString::Printf(TEXT("%.2gs"),FSpectator::Periods[S.Speed]),.92f,Mint);

    Box(36,0,1368,118,Ink);
    Box(36,0,298,82,Accent);
    Box(334,0,322,82,Panel);
    Text(54,5,FString(UTF8_TO_TCHAR(Team.Name.c_str())).ToUpper(),1.02f);
    Text(54,30,FString::Printf(TEXT("%d/%d"),int(Score.Total()),Score.Wickets),1.85f);
    Text(222,46,FString::Printf(TEXT("%d.%d OV"),Score.Overs(),Score.BallsInOver()),1.03f);
    for (int J=0; J<2; ++J)
    {
        const int Id = S.Active[J];
        const auto& A = K.Bat.at(Id);
        Text(350,10+34*J,Name(Team,Id)+(J==0 && B.Live() ? TEXT(" *") : TEXT("")),1.03f);
        Text(555,10+34*J,FString::Printf(TEXT("%d (%d)"),A.Runs,A.Balls),1.03f,Mint);
    }
    Text(676,10,Name(Opp,S.Active[2]),1.03f);
    Text(676,44,FString::Printf(TEXT("%d-%d   (%d.%d)"),Bowler.Wickets,Bowler.Runs,
        Bowler.Balls/6,Bowler.Balls%6),1.01f,Sub);
    Text(919,10,FString::Printf(TEXT("CRR   %.2f"),B.CurrentRate()),.99f);
    Text(919,44,B.Side() && B.Live() ? FString::Printf(TEXT("RRR   %.2f"),B.RequiredRate()) :
        FString::Printf(TEXT("INN   %d / 2"),B.Side()+1),.96f,Sub);
    Text(1094,6,TEXT("LAST SIX   /   ATTEMPTS"),.85f,Sub);
    const auto& Log = B.History();
    for (int J=0; J<6 && J<static_cast<int>(Log.size()); ++J)
    {
        const auto& E = Log[Log.size()-1-J];
        if (E.Innings != B.Side()+1) break;
        FString Token = FString::FromInt(E.Bat);
        if (E.Wides) Token = FString::Printf(TEXT("%dw"),E.Wides);
        if (E.NoBalls) Token = FString::Printf(TEXT("%dn"),E.NoBalls+E.Bat+E.Byes+E.LegByes);
        else if (E.Byes || E.LegByes) Token = FString::Printf(TEXT("%d%s"),E.Byes+E.LegByes,E.Byes ? TEXT("b") : TEXT("lb"));
        if (E.Out) Token = TEXT("W");
        Box(1341-J*49,36,42,33,E.Out ? FLinearColor(.8f,.02f,.08f) : E.Bat>=4 ? Accent : Panel);
        Text(1351-J*49,40,Token,.88f);
    }
    FString Status = FString::Printf(TEXT("INNINGS %d    /    %s v %s"),B.Side()+1,
        UTF8_TO_TCHAR(Team.Name.c_str()),UTF8_TO_TCHAR(Opp.Name.c_str()));
    if (B.Side()) Status += FString::Printf(TEXT("     TARGET  %d"),B.Target());
    if (!B.Live())
    {
        const bool Won = B.Match().Phase()==EPhase::Chased;
        const int Margin = Won ? 10-Score.Wickets : B.Target()-1-int(Score.Total());
        Status = B.Match().Phase()==EPhase::Tie ? TEXT("MATCH TIED") :
            FString::Printf(TEXT("%s won by %d %s"),UTF8_TO_TCHAR((Won ? Team : Opp).Name.c_str()),
                Margin,Won ? (Margin==1 ? TEXT("wicket") : TEXT("wickets")) : (Margin==1 ? TEXT("run") : TEXT("runs")));
    }
    else if (K.FreeHit) Status += TEXT("     FREE HIT");
    if (!Log.empty() && Log.back().Out)
    {
        const auto& E = Log.back();
        Status += TEXT("     OUT  ") + Name(B.Fixture().Teams[E.Innings-1],E.Out);
    }
    Text(54,87,Status,.93f,Mint);
    Text(1068,87,TEXT("STATISTICAL SIMULATION"),.84f,Sub);
    Box(36,119,1368,32,Panel);
    Text(54,122,TEXT("SPACE   Play / pause        RIGHT   Step        UP / DOWN   Speed        C or 1-7   Camera        R   New match"),.92f);
}
