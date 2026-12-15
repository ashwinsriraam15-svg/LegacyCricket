#pragma once
#include "FirstBall.h"
#include "LiveBall.h"
#include "LiveGround.generated.h"

UCLASS()
class ALiveGround : public ACricketGround
{
    GENERATED_BODY()
public:
    ALiveGround();
    bool StartLaboratory() override;
    void Tick(float Seconds) override;
    void DrawLabHUD(AGroundHUD& H,int Width,int Height) override;
    UPROPERTY() TArray<TObjectPtr<AActionRig>> Pool;
    UPROPERTY() TObjectPtr<ADeliveryBall> Orb;
private:
    Legacy::Cricket::FScorebook Book{Legacy::Cricket::LiveFixture(1)};
    Legacy::Cricket::Live::FLiveBall Play;
    Legacy::Cricket::Live::FLiveConfig Settings;
    bool Humans=false, DebugRig=false, Audit=false, Preview=false;
    int HumanCount=13;
    FString Output, Sync;
    double PoseCost=0;
    int PoseFrames=0;
    void CheckPose(int Base);
    bool Full=false, CardVisible=false, IncludeShot=false;
    int Overs=20, RecordIndex=0;
    FString Ledger;
    void DrawCard(AGroundHUD& H,int Width,int Height);
    bool Ready=false, Paused=false, One=false, Watching=false, Film=false, Profile=false, Restore=false;
    int Angle=0, FrameNumber=0, PendingBowler=0, PendingBatter=0, PreviousStage=-1;
    double Cursor=0, ResumeAt=0, Speed=1, StartTime=0, PreviousTime=0, DeadAt=0;
    FString Notice, Error;
    TArray<double> Times;
    uint64 InitialMemory=0;
    void BeginBall();
    void Present();
    void Control(int Key);
    void Measure(double Now);
};

UCLASS()
class AFullMatchGround : public ALiveGround
{
    GENERATED_BODY()
};

UCLASS()
class AHumanGround : public AFullMatchGround
{
    GENERATED_BODY()
};
