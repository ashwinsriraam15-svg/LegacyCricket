#include "CricketGround.h"

#include "Components/InputComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "TimerManager.h"
#include <algorithm>

using namespace Legacy::Cricket;

AGroundMode::AGroundMode()
{
    DefaultPawnClass = nullptr;
    HUDClass = AGroundHUD::StaticClass();
}

void ACricketGround::BeginPlay()
{
    Super::BeginPlay();
    auto* PC = GetWorld()->GetFirstPlayerController();
    if (!PC) return;
    PC->bAutoManageActiveCameraTarget = false;
    Lens = GetWorld()->SpawnActor<ACameraActor>();
    Lens->GetCameraComponent()->bConstrainAspectRatio = false;
    PC->SetViewTarget(Lens);
    BuildVenue();
    if (StartLaboratory()) return;
    Seed = FMath::RandRange(1,100000);
    const bool Inspect = FParse::Param(FCommandLine::Get(),TEXT("GroundCheck"));
    if (Inspect) Seed = 0;
    Session = MakeUnique<FSpectator>(Seed+1);
    BuildPlayers();
    Restart();
    EnableInput(PC);
    InputComponent->BindKey(EKeys::SpaceBar,IE_Pressed,this,&ACricketGround::Toggle);
    InputComponent->BindKey(EKeys::Right,IE_Pressed,this,&ACricketGround::Step);
    InputComponent->BindKey(EKeys::Up,IE_Pressed,this,&ACricketGround::Faster);
    InputComponent->BindKey(EKeys::Down,IE_Pressed,this,&ACricketGround::Slower);
    InputComponent->BindKey(EKeys::C,IE_Pressed,this,&ACricketGround::Cycle);
    InputComponent->BindKey(EKeys::R,IE_Pressed,this,&ACricketGround::Restart);
    const FKey Keys[] = {EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven};
    for (int I=0; I<7; ++I)
    {
        FInputKeyBinding Binding(FInputChord(Keys[I]),IE_Pressed);
        Binding.KeyDelegate.GetDelegateForManualSet().BindWeakLambda(this,[this,I](){ SwitchView(I); });
        InputComponent->KeyBindings.Add(MoveTemp(Binding));
    }
    if (Inspect) GetWorldTimerManager().SetTimer(Inspection,this,&ACricketGround::CheckScene,4.f,true,10.f);
}

void ACricketGround::Restart()
{
    Session = MakeUnique<FSpectator>(++Seed);
    Refresh();
    Toggle();
}

void ACricketGround::Schedule()
{
    GetWorldTimerManager().ClearTimer(Clock);
    if (Session->Running)
        GetWorldTimerManager().SetTimer(Clock,this,&ACricketGround::Pulse,FSpectator::Periods[Session->Speed],true);
}

void ACricketGround::Pulse()
{
    if (Session->Advance(false)) Refresh();
    if (!Session->Running) Schedule();
}
void ACricketGround::Step() { if (Session->Advance(true)) Refresh(); Schedule(); }
void ACricketGround::Toggle() { Session->Toggle(); Schedule(); }
void ACricketGround::Faster() { Session->ChangeSpeed(1); Schedule(); }
void ACricketGround::Slower() { Session->ChangeSpeed(-1); Schedule(); }
void ACricketGround::Cycle() { SwitchView(Session->View+1); }

static FVector Position(int Slot,bool Left)
{
    const FVector Spots[] = {{868,0,2},{-858,203,2},{-1580,0,1},{1440,0,1},
        {1550,-335,1},{980,-2260,1},{-770,-2250,1},{-4450,-3040,1},{-2000,940,1},
        {-560,2200,1},{1060,2340,1},{2190,1200,1},{4420,2980,1}};
    FVector P = Spots[Slot];
    if (Left) P.Y *= -1;
    return P;
}

void ACricketGround::Refresh()
{
    const auto& IDs = Session->Active;
    const auto& T = Session->Book.Fixture().Teams[Session->Book.Side()];
    const bool Left = T.Find(IDs[0])->LeftHanded;
    const FRotator Ends(0,Session->Direction == 1 ? 0 : 180,0);
    for (ACricketFigure* P : Players)
    {
        const auto Found = std::find(IDs.begin(),IDs.end(),P->PlayerId);
        const int Slot = Found == IDs.end() ? -1 : static_cast<int>(Found-IDs.begin());
        P->AssignRole(Slot);
        if (Slot < 0) continue;
        const auto Spot = Position(Slot,Left);
        double Facing = Slot == 0 ? (Left ? -150 : 150) : Slot == 1 ? 0 :
            Slot == 2 ? 0 : (FVector(868,0,0)-Spot).Rotation().Yaw;
        P->SetActorLocationAndRotation(Ends.RotateVector(Spot),FRotator(0,Facing+Ends.Yaw,0));
    }
    SwitchView(Session->View);
}

void ACricketGround::SwitchView(int Index)
{
    Session->Camera(Index);
    struct FAngle { FVector From, At; float Fov; };
    const FAngle Shots[] = {
        {{-4340,270,925},{-690,0,20},41}, {{4160,-275,930},{720,0,20},43},
        {{-10250,-9800,10250},{-850,-780,0},66}, {{0,-3200,460},{0,0,70},63},
        {{440,-345,164},{868,0,64},52}, {{-1100,320,166},{-1580,0,64},50},
        {{-1250,4500,7980},{-90,800,0},89}};
    auto Shot = Shots[Session->View];
    if (Session->Direction < 0)
    {
        Shot.From *= FVector(-1,-1,1);
        Shot.At *= FVector(-1,-1,1);
    }
    Lens->SetActorLocationAndRotation(Shot.From,(Shot.At-Shot.From).Rotation());
    Lens->GetCameraComponent()->SetFieldOfView(Shot.Fov);
}

// Opt-in local smoke inspection only. Capture real rendered frames including the HUD.
void ACricketGround::CheckScene()
{
    if (Capture == 0)
    {
        if (Session->Running) Toggle();
        Step();
    }
    if (Capture < 9)
    {
        const int Views[] = {0,2,4,1,3,5,6,0,0};
        if (Capture == 7)
        {
            while (Session->Book.Live() && Session->Book.Match().Second().LegalBalls < 12)
                if (!Session->Advance(true)) break;
            Refresh();
        }
        if (Capture == 8)
        {
            while (Session->Book.Live()) if (!Session->Advance(true)) break;
            Refresh();
        }
        SwitchView(Views[Capture]);
        const FString File = FString::Printf(TEXT("GroundView%d.png"),Capture<7 ? Session->View+1 : Capture+1);
        FTimerHandle Delay;
        GetWorldTimerManager().SetTimer(Delay,FTimerDelegate::CreateWeakLambda(this,[File]()
            { FScreenshotRequest::RequestScreenshot(File,true,false); }),1.8f,false);
        ++Capture;
        return;
    }
    int Seen = 0;
    for (ACricketFigure* P : Players) Seen += !P->IsHidden();
    UE_LOG(LogTemp,Display,TEXT("GROUND_CHECK roster=%d active=%d views=7 frames=%d events=%d finished=%d"),
        Players.Num(),Seen,Capture,static_cast<int>(Session->Book.History().size()),!Session->Book.Live());
    GetWorldTimerManager().ClearTimer(Inspection);
    FPlatformMisc::RequestExit(false);
}
