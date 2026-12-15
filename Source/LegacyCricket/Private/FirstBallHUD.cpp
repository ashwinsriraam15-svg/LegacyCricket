#include "FirstBall.h"
#include "Engine/Engine.h"

namespace Phys = Legacy::Cricket::Physical;
using Phys::FPlan;
using Phys::FSample;
using Phys::FSurface;
using Phys::EResult;
using Phys::Vec;
using Phys::Kmh;

void ACricketGround::DrawLabHUD(AGroundHUD& H,int Width,int Height)
{
    auto* L = Cast<AFirstBallGround>(this);
    if (!L || !L->Orb) return;
    const auto& F = L->Frame();
    const auto& Plan = L->Lab().Plan();
    const auto& I = Plan.Intent;
    const float Scale = FMath::Min(Width/1440.f,Height/790.f);
    const float X = (Width-1440*Scale)*.5f;
    const float Y = Height/Scale;
    const FLinearColor Navy(.005f,.015f,.04f,.96f), Green(.22f,1,.68f), Grey(.6f,.76f,.91f), Gold(1,.66f,.14f);
    auto Box = [&](float A,float B,float W,float D,FLinearColor Color)
        { H.DrawRect(Color,X+A*Scale,B*Scale,W*Scale,D*Scale); };
    auto Text = [&](float A,float B,const FString& Str,float Size,FLinearColor Color = FLinearColor::White)
        { H.DrawText(Str,Color,X+A*Scale,B*Scale,GEngine->GetLargeFont(),Size*Scale); };
    const TCHAR* Shots[] = {TEXT("Reading"),TEXT("Block"),TEXT("Straight drive"),TEXT("Leave")};
    const TCHAR* Surfaces[] = {TEXT("Standard"),TEXT("Soft"),TEXT("Firm")};
    const TCHAR* Angles[] = {TEXT("END ON"),TEXT("RUN UP"),TEXT("STRIKER"),TEXT("BALL")};
    const TCHAR* Results[] = {TEXT("In play"),TEXT("Bowled"),TEXT("Dot / settled"),
        TEXT("Fielding needed"),TEXT("Review needed"),TEXT("Time limit")};
    const TCHAR* Stages[] = {TEXT("Ready"),TEXT("Run-up"),TEXT("Stride"),TEXT("Release"),TEXT("Flight"),
        TEXT("Bounce"),TEXT("Response"),TEXT("Contact"),TEXT("Passed"),TEXT("Rolling"),TEXT("Complete"),TEXT("Return")};
    Box(32,24,456,52,Navy);
    Box(32,24,6,52,Green);
    Text(52,35,TEXT("LEGACY    /    FIRST BALL"),1.53f);
    Text(330,36,FString::Printf(TEXT("TRIAL  %03d"),L->Trial),1.34f,Green);
    Box(1020,24,388,52,Navy);
    Text(1036,36,FString::Printf(TEXT("%d   %s"),L->CameraIndex+1,Angles[L->CameraIndex]),1.3f);
    Text(1210,36,L->Paused ? TEXT("PAUSED") : L->Watching ?
        FString::Printf(TEXT("REPLAY %.3gx"),L->Rate) : Stages[int(F.Stage)],1.3f,L->Watching ? Gold : Green);
    const float Row = Y-158;
    Box(32,Row,1376,137,Navy);
    Box(32,Row,1376,3,Green);
    const auto Item = [&](float A,const TCHAR* Label,const FString& Value)
    {
        Text(A,Row+10,Label,1.08f,Grey);
        Text(A,Row+34,Value,1.40f);
    };
    const bool Released = F.Age>=0;
    Item(49,TEXT("LINE  /  LENGTH"),FString::Printf(TEXT("%+.0f cm  /  %.2f m"),I.Line,I.Length/100));
    Item(269,TEXT("RELEASE  /  HEIGHT"),Released ?
        FString::Printf(TEXT("%.1f km/h  /  %.2f m"),Kmh(L->Lab().ReleaseVelocity().Size()),I.Height/100) : TEXT("--"));
    Item(530,TEXT("FLIGHT"),Released ? FString::Printf(TEXT("%.3f s"),F.Flight ? F.Flight : F.Age) : TEXT("--"));
    Item(660,TEXT("BOUNCE  /  EXIT SPEED"),F.Bounced ?
        FString::Printf(TEXT("%.2f m  /  %.1f km/h"),(Phys::End-F.BounceX)/100,F.BounceSpeed) : TEXT("--"));
    Item(925,TEXT("BAT  /  STUMPS"),FString::Printf(TEXT("%s  /  %s"),F.Hit ? TEXT("Contact") :
        F.Miss ? TEXT("Miss") : TEXT("--"),F.Stumps ? TEXT("Hit") : TEXT("--")));
    Item(1157,TEXT("OUTCOME"),Results[int(F.Result)]);
    const auto& T = L->TrialBook.Fixture().Teams;
    Text(49,Row+67,FString::Printf(TEXT("%s   %s %s    to    %s   /   %s     |     %s surface"),
        UTF8_TO_TCHAR(T[1].Find(Plan.Bowling.Player)->Name.c_str()),Plan.Bowling.Left ? TEXT("L") : TEXT("R"),
        I.Medium ? TEXT("medium") : TEXT("fast"),UTF8_TO_TCHAR(T[0].Find(Plan.Batting.Player)->Name.c_str()),
        Shots[int(F.Response)],Surfaces[L->Preset]),1.27f,Green);
    Text(1040,Row+67,L->Watching ? TEXT("REPLAY   /   READ ONLY") :
        L->Lab().Recorded() ? TEXT("SCOREBOOK   /   1 ENTRY") : TEXT("SCOREBOOK   /   NO ENTRY"),1.20f,Gold);
    Text(49,Row+103,TEXT("SPACE   Play / pause      RIGHT   Single      C or 1-4   Camera      V   Replay      UP / DOWN   Replay speed      P   Pitch      R   Restart"),1.18f);
}
