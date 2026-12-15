#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Camera/CameraActor.h"
#include "Spectator.h"
#include "CricketGround.generated.h"

class UInstancedStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class AGroundMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AGroundMode();
};

UCLASS()
class AGroundHUD : public AHUD
{
    GENERATED_BODY()
public:
    void DrawHUD() override;
    TWeakObjectPtr<class ACricketGround> Ground;
};

UCLASS()
class ACricketFigure : public AActor
{
    GENERATED_BODY()
public:
    ACricketFigure();
    int PlayerId = 0;
    FString PlayerName;
    bool LeftHand = false, LeftArm = false;
    UPROPERTY() TObjectPtr<USceneComponent> BatGrip;
    UPROPERTY() TObjectPtr<USceneComponent> BallGrip;
    UPROPERTY() TObjectPtr<USceneComponent> Pads;
    UPROPERTY() TObjectPtr<UTextRenderComponent> Number;
    void AssignRole(int Slot);
};

UCLASS()
class ACricketGround : public AActor
{
    GENERATED_BODY()
public:
    ACricketGround();
    UPROPERTY(EditAnywhere, Category="Venue", meta=(ClampMin="5900",ClampMax="8200"))
    float StraightRadius = 7350;
    UPROPERTY(EditAnywhere, Category="Venue", meta=(ClampMin="5900",ClampMax="8200"))
    float SquareRadius = 6750;
    UPROPERTY(EditAnywhere, Category="Venue")
    bool Floodlights = false;
    UPROPERTY(EditAnywhere, Category="Venue")
    bool DetailedSeats = true;
    UPROPERTY(EditAnywhere, Category="Venue", meta=(ClampMin="0.8",ClampMax="1.25"))
    float SurfaceBrightness = 1;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> WicketAnchors;
    UPROPERTY() TArray<TObjectPtr<ACricketFigure>> Players;
    UPROPERTY() TObjectPtr<ACameraActor> Lens;
    TUniquePtr<Legacy::Cricket::FSpectator> Session;
    void BeginPlay() override;
    void SwitchView(int Index);
    void Toggle();
    void Step();
    void Restart();
    void Faster();
    void Slower();
    void Cycle();
    void Pulse();
    void Refresh();
    void Schedule();
    void BuildVenue();
    virtual bool StartLaboratory() { return false; }
    virtual void DrawLabHUD(AGroundHUD& Overlay, int Width, int Height);
    void BuildPlayers();
    void CheckScene();
    int Seed = 0;
    FTimerHandle Clock, Inspection;
    int Capture = 0;
};
