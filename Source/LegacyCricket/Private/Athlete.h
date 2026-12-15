#pragma once
#include "FirstBall.h"
#include "Athlete.generated.h"

enum class ECricketMotion { Idle, Run, Gather, Release, Follow, Guard, Stroke, Chase, Take, Throw, Ground, Celebrate, Reset };

struct FSignatureMotion
{
    float Stance=0, Trigger=0, Lift=0, Follow=0, Stride=0, Rhythm=1, RunUp=0, ReleaseHeight=0, ReleaseAngle=0;
    FName Footwork, Action, Celebration, Idle, BatPosition;
    bool LeftBat=false, LeftArm=false;
};

struct FPlayerAppearanceProfile
{
    int Id=0, Number=0;
    float HeightScale=1, Build=1, FaceWidth=1;
    FLinearColor Skin, Hair, Team, Trousers;
    FName Hairstyle, Beard, Equipment;
    FSignatureMotion Motion;
    static FPlayerAppearanceProfile For(int Id);
};

UCLASS()
class AAthlete : public AActionRig
{
    GENERATED_BODY()
public:
    UPROPERTY() TObjectPtr<class UPoseableMeshComponent> Body;
    UPROPERTY() TMap<FName,TObjectPtr<class UMaterialInstanceDynamic>> Colours;
    FPlayerAppearanceProfile Look;
    ECricketMotion State=ECricketMotion::Idle;
    bool Setup(int Slot);
    void Dress(int Id);
    void ApplyMotion(const FPlayerMotion& M) override;
    FVector Pivot(FName Joint) const;
    FQuat BindRotation(FName Joint) const { return Bind[JointIds.FindChecked(Joint)].GetRotation(); }
    bool Debug=false, Distant=false;
    double LastTime=-1;
    static int Detail(double Distance,bool Active) { return Active || Distance<1450 ? 1 : 2; }
private:
    TArray<FTransform> Bind, WorldPose;
    TMap<FName,int> JointIds;
};

