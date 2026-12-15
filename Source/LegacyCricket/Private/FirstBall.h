#pragma once

#include "CricketGround.h"
#include "Components/ActorComponent.h"
#include "PhysicalDelivery.h"
#include "PlayerMotion.h"
#include "FirstBall.generated.h"

UCLASS()
class UBallFlightComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    Legacy::Cricket::Physical::FDeliveryLab Lab;
    UPROPERTY(EditAnywhere,Category="Ball") float RadiusCm = 3.59f;
    UPROPERTY(EditAnywhere,Category="Ball") float MassKg = .158f;
};

UCLASS()
class ADeliveryBall : public AActor
{
    GENERATED_BODY()
public:
    ADeliveryBall();
    UPROPERTY(VisibleAnywhere) TObjectPtr<UBallFlightComponent> Flight;
    void BuildShell();
};

// Articulated proxy rig. World samples drive a fixed pool of segment transforms.
UCLASS()
class AActionRig : public AActor, public IPlayerMotionSink
{
    GENERATED_BODY()
public:
    AActionRig();
    void ApplyMotion(const FPlayerMotion& Frame) override;
    UPROPERTY() TObjectPtr<USceneComponent> Torso;
    UPROPERTY() TObjectPtr<USceneComponent> Blade;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Joints;
    UPROPERTY() TObjectPtr<UTextRenderComponent> Badge;
    void Build(bool Batter,int Number,bool Swap=false);
    void FieldPose(FVector P,FVector Direction,double Pace,double Time,FVector Ball,bool Holding,bool Cheer);
    void Animate(const Legacy::Cricket::Physical::FSample& Frame,
        const Legacy::Cricket::Physical::FPlan& Plan,bool Batter);
};

UCLASS()
class AFirstBallGround : public ACricketGround
{
    GENERATED_BODY()
public:
    AFirstBallGround();
    UPROPERTY(EditAnywhere,Category="Delivery") float SpeedKmh = 0;
    UPROPERTY(EditAnywhere,Category="Delivery") float RunUpMetres = 0;
    UPROPERTY(EditAnywhere,Category="Delivery") float ReleaseHeightCm = 0;
    UPROPERTY(EditAnywhere,Category="Delivery") float LineOffsetCm = 0;
    UPROPERTY(EditAnywhere,Category="Delivery") float LengthMetres = 0;
    UPROPERTY(EditAnywhere,Category="Delivery") float AccuracySpread = 1;
    UPROPERTY(EditAnywhere,Category="Delivery") bool MirrorArm = false;
    UPROPERTY(EditAnywhere,Category="Surface") float Hardness = .76f;
    UPROPERTY(EditAnywhere,Category="Surface") float Restitution = .62f;
    UPROPERTY(EditAnywhere,Category="Surface") float Friction = .29f;
    UPROPERTY(EditAnywhere,Category="Surface") float Grass = .2f;
    UPROPERTY(EditAnywhere,Category="Surface") float Moisture = .1f;
    UPROPERTY(EditAnywhere,Category="Ball") float BallRadiusCm = 3.59f;
    UPROPERTY(EditAnywhere,Category="Ball") float BallMassKg = .158f;
    UPROPERTY() TObjectPtr<ADeliveryBall> Orb;
    UPROPERTY() TObjectPtr<AActionRig> Runner;
    UPROPERTY() TObjectPtr<AActionRig> Striker;
    Legacy::Cricket::FScorebook TrialBook{Legacy::Cricket::Fiction(1)};
    Legacy::Cricket::Physical::FDeliveryLab& Lab() const { return Orb->Flight->Lab; }
    const Legacy::Cricket::Physical::FSample& Frame() const;
    bool StartLaboratory() override;
    void Tick(float DeltaSeconds) override;
    void BeginTrial();
    void Present();
    void PauseLab();
    void Single();
    void ResetLab();
    void Replay();
    void PitchPreset();
    void CameraNext();
    void SpeedUp();
    void SlowDown();
    void CaptureFrame();
    bool Paused = false, One = false, Watching = false, Film = false, Profile = false;
    int Trial = 0, Preset = 0, CameraIndex = 0, FilmFrame = 0;
    double Cursor = 0, Rate = .25, Warm = 0, ClockSeconds = 0;
};
