#include "FirstBall.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

using namespace Legacy::Cricket;
namespace Phys = Legacy::Cricket::Physical;
using Phys::FPlan;
using Phys::FSample;
using Phys::FSurface;
using Phys::EResult;
using Phys::Vec;
using Phys::Kmh;

AFirstBallGround::AFirstBallGround()
{
    PrimaryActorTick.bCanEverTick = true;
}

bool AFirstBallGround::StartLaboratory()
{
    auto* PC = GetWorld()->GetFirstPlayerController();
    Orb = GetWorld()->SpawnActor<ADeliveryBall>();
    Orb->Flight->RadiusCm = FMath::Clamp(BallRadiusCm,2.f,5.f);
    Orb->Flight->MassKg = FMath::Clamp(BallMassKg,.09f,.25f);
    Orb->BuildShell();
    Runner = GetWorld()->SpawnActor<AActionRig>();
    Striker = GetWorld()->SpawnActor<AActionRig>();
    Runner->Build(false,209);
    Striker->Build(true,101);
    EnableInput(PC);
    InputComponent->BindKey(EKeys::SpaceBar,IE_Pressed,this,&AFirstBallGround::PauseLab);
    InputComponent->BindKey(EKeys::Right,IE_Pressed,this,&AFirstBallGround::Single);
    InputComponent->BindKey(EKeys::R,IE_Pressed,this,&AFirstBallGround::ResetLab);
    InputComponent->BindKey(EKeys::V,IE_Pressed,this,&AFirstBallGround::Replay);
    InputComponent->BindKey(EKeys::P,IE_Pressed,this,&AFirstBallGround::PitchPreset);
    InputComponent->BindKey(EKeys::C,IE_Pressed,this,&AFirstBallGround::CameraNext);
    InputComponent->BindKey(EKeys::Up,IE_Pressed,this,&AFirstBallGround::SpeedUp);
    InputComponent->BindKey(EKeys::Down,IE_Pressed,this,&AFirstBallGround::SlowDown);
    const FKey Keys[] = {EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
    for (int I=0; I<4; ++I)
    {
        FInputKeyBinding Binding(FInputChord(Keys[I]),IE_Pressed);
        Binding.KeyDelegate.GetDelegateForManualSet().BindWeakLambda(this,[this,I](){CameraIndex=I; Present();});
        InputComponent->KeyBindings.Add(MoveTemp(Binding));
    }
    Film = FParse::Param(FCommandLine::Get(),TEXT("BallFilm"));
    Profile = FParse::Param(FCommandLine::Get(),TEXT("BallProfile"));
    if (Film) IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("FirstBall/Frames")),true);
    auto& Post = Lens->GetCameraComponent()->PostProcessSettings;
    Post.bOverride_MotionBlurAmount = true;
    Post.MotionBlurAmount = 0;
    BeginTrial();
    return true;
}

void AFirstBallGround::BeginTrial()
{
    ++Trial;
    auto Fixture = Fiction(1);
    Fixture.MatchId = 400000+Trial;
    Fixture.Seed = Trial;
    TrialBook = FScorebook(Fixture);
    const auto& Teams = TrialBook.Fixture().Teams;
    auto Plan = FPlan::From(*Teams[1].Find(209),*Teams[0].Find(101),Trial);
    Plan.Bowling.Left ^= MirrorArm;
    if (SpeedKmh>0) Plan.Intent.Speed = SpeedKmh;
    if (RunUpMetres>0) Plan.Intent.RunUp = RunUpMetres*100;
    if (ReleaseHeightCm>0) Plan.Intent.Height = ReleaseHeightCm;
    Plan.Intent.Line += FMath::Clamp(LineOffsetCm,-60.f,60.f);
    if (LengthMetres>0) Plan.Intent.Length = LengthMetres*100;
    Plan.Intent.ErrorScale = FMath::Clamp(AccuracySpread,0.f,2.f);
    Plan.Spec.Radius = Orb->Flight->RadiusCm;
    Plan.Spec.Kg = Orb->Flight->MassKg;
    Plan.Pitch = Preset==1 ? FSurface::Soft() : Preset==2 ? FSurface::Firm() :
        FSurface{FMath::Clamp(Hardness,0.f,1.f),FMath::Clamp(Restitution,0.f,1.f),
            FMath::Clamp(Friction,0.f,1.f),FMath::Clamp(Grass,0.f,1.f),FMath::Clamp(Moisture,0.f,1.f)};
    Lab().Reset(Plan);
    Watching = false;
    Paused = false;
    Present();
}

const FSample& AFirstBallGround::Frame() const
{
    return Watching ? Lab().At(Cursor) : Lab().Now();
}

void AFirstBallGround::PauseLab() { Paused=!Paused; One=false; }
void AFirstBallGround::Single()
{
    One = true;
    Watching = Paused = false;
    if (Lab().Done()) BeginTrial();
}
void AFirstBallGround::ResetLab() { Trial=0; One=false; BeginTrial(); }
void AFirstBallGround::PitchPreset() { Preset=(Preset+1)%3; --Trial; BeginTrial(); }
void AFirstBallGround::Replay()
{
    if (Watching) { Watching=false; Paused=false; }
    else if (Lab().Now().Age>0)
    {
        Watching = true;
        Paused = false;
        Cursor = Lab().ReleaseAt()-.42;
    }
}
void AFirstBallGround::CameraNext() { CameraIndex=(CameraIndex+1)%4; Present(); }
void AFirstBallGround::SpeedUp() { Rate=FMath::Min(1.,Rate*2); }
void AFirstBallGround::SlowDown() { Rate=FMath::Max(.0625,Rate*.5); }

void AFirstBallGround::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Orb) return;
    ClockSeconds += DeltaSeconds;
    if (Profile)
    {
        if (ClockSeconds>10 && !Capture)
        {
            FScreenshotRequest::RequestScreenshot(TEXT("BallProfile.png"),true,false);
            ++Capture;
        }
        if (ClockSeconds>23)
        {
            UE_LOG(LogTemp,Display,TEXT("BALL_PROFILE trial=%d result=%d samples=%d"),Trial,int(Frame().Result),int(Lab().Capacity()));
            FPlatformMisc::RequestExit(false);
        }
    }
    if (Film)
    {
        if (FScreenshotRequest::IsScreenshotRequested() || ClockSeconds<4) return;
        if (Watching && Cursor>Lab().ReleaseAt()+1.12)
        {
            UE_LOG(LogTemp,Display,TEXT("BALL_FILM frames=%d outcome=%d entries=%d hit=%d bounce=%f"),
                FilmFrame,int(Lab().Now().Result),int(TrialBook.History().size()),Lab().Now().Hit,Lab().Now().BounceX);
            FPlatformMisc::RequestExit(false);
            return;
        }
        if (!Watching && Lab().Done()) { Replay(); CameraIndex=3; }
        DeltaSeconds = 1.f/30;
    }
    if (Paused) return;
    if (Watching)
    {
        Cursor += Rate*DeltaSeconds;
        if (Cursor>=Lab().Now().Time) { Watching=false; Paused=true; }
    }
    else if (Lab().Done())
    {
        if (One) Paused=true;
        else BeginTrial();
    }
    else
    {
        Lab().Advance(DeltaSeconds);
        if (Lab().Now().Result!=EResult::Live && !Lab().Recorded()) Lab().Commit(TrialBook);
    }
    Present();
    if (Film) CaptureFrame();
}

void AFirstBallGround::CaptureFrame()
{
    const auto File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/
        FString::Printf(TEXT("FirstBall/Frames/Ball%04d.png"),FilmFrame++));
    FScreenshotRequest::RequestScreenshot(File,true,false);
}

void AFirstBallGround::Present()
{
    const auto& F = Frame();
    Runner->Animate(F,Lab().Plan(),false);
    Striker->Animate(F,Lab().Plan(),true);
    Orb->SetActorLocationAndRotation(F.Ball.P,FRotationMatrix::MakeFromZ(F.Ball.Seam).Rotator());
    Orb->SetActorHiddenInGame(F.Result==EResult::NeedsFielding);
    WicketAnchors[1]->SetRelativeRotation(FRotator(F.Stumps ? -37 : 0,0,0));
    Vec Eye, Look;
    float Fov = 40;
    if (CameraIndex==0)
    {
        Eye = Vec(-3870,385,614);
        const double Track = FMath::SmoothStep(-1.65,-.1,F.Age)*(1-FMath::SmoothStep(1.6,3.6,F.Age));
        Look = Vec(-1670+1840*Track,0,76);
        Fov = 39-10*Track;
    }
    else if (CameraIndex==1)
    {
        const double X = FMath::Min(-670.,F.Bowler.X);
        Eye = Vec(X-250,-720,156);
        Look = Vec(X,0,79);
        Fov = 47;
    }
    else if (CameraIndex==2)
    {
        Eye = Vec(437,-440,164);
        Look = Vec(882,0,60);
        Fov = 52;
    }
    else
    {
        const Vec Focus = F.Ball.P;
        const double NearBat = FMath::SmoothStep(220.,820.,Focus.X);
        Eye = Focus + Vec(-186,-390-110*NearBat,122+NearBat*29);
        Look = Focus + Vec(38,0,-8+NearBat*55);
        Fov = 54;
    }
    Lens->SetActorLocationAndRotation(Eye,(Look-Eye).Rotation());
    Lens->GetCameraComponent()->SetFieldOfView(Fov);
}
