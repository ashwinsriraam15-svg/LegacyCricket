#include "Athlete.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "DrawDebugHelpers.h"

using Legacy::Cricket::Physical::FBatPose;
using namespace Legacy::Cricket::Live;

FPlayerAppearanceProfile FPlayerAppearanceProfile::For(int Id)
{
    FPlayerAppearanceProfile P;
    P.Id=Id; P.Number=Id%100;
    P.HeightScale=.98f+.01f*(Id%5);
    P.Build=.97f+.03f*(Id%4);
    P.FaceWidth=.96f+.035f*(Id%3);
    P.Team=Id<200 ? FLinearColor(.008f,.16f,.65f) : FLinearColor(.67f,.016f,.043f);
    P.Trousers=Id<200 ? FLinearColor(.009f,.026f,.105f) : FLinearColor(.072f,.009f,.033f);
    P.Skin=FMath::Lerp(FLinearColor(.19f,.067f,.032f),FLinearColor(.71f,.362f,.205f),(Id*7%11)/10.f);
    P.Hair=Id%3 ? FLinearColor(.011f,.006f,.004f) : FLinearColor(.066f,.028f,.009f);
    P.Motion.Rhythm=.97f+.02f*(Id%4);
    P.Motion.Stance=Id%4;
    return P;
}

bool AAthlete::Setup(int Slot)
{
    const TCHAR* Path=Slot>=11 ? TEXT("/Game/Athletes/SK_Bat.SK_Bat") :
        Slot==1 ? TEXT("/Game/Athletes/SK_Keeper.SK_Keeper") : TEXT("/Game/Athletes/SK_Field.SK_Field");
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,Path);
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Athletes/M_Kit.M_Kit"));
    if (!Mesh || !Mat) return false;
    Body=NewObject<UPoseableMeshComponent>(this);
    Body->SetupAttachment(GetRootComponent());
    Body->SetSkinnedAssetAndUpdate(Mesh);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetBoundsScale(2.f);
    Body->SetCastShadow(true);
    Body->RegisterComponent();
    const auto& Ref=Mesh->GetRefSkeleton();
    Bind=Ref.GetRefBonePose();
    for (int I=0; I<Bind.Num(); ++I)
    {
        if (I) Bind[I]*=Bind[Ref.GetParentIndex(I)];
        JointIds.Add(Ref.GetBoneName(I),I);
    }
    WorldPose=Bind;
    if (!JointIds.Contains("ArmR") || !JointIds.Contains("Head") || (Slot>=11 && !JointIds.Contains("Willow"))) return false;
    if (Slot==0 || Slot==11 || Slot==1)
        UE_LOG(LogTemp,Display,TEXT("ATHLETE %s bones=%d ArmR=%s head=%s lods=%d"),Path,Bind.Num(),
            *Bind[JointIds["ArmR"]].GetTranslation().ToString(),*Bind[JointIds["Head"]].GetTranslation().ToString(),Mesh->GetLODNum());
    const TMap<FName,FLinearColor> Swatch={
        {"Gold",{1,.56f,.07f}},{"White",{.84f,.87f,.87f}},{"Metal",{.29f,.33f,.39f}},{"Maple",{.86f,.59f,.32f}},
        {"Shade",{.073f,.013f,.011f}},{"Dark",{.006f,.008f,.013f}},{"Lip",{.28f,.075f,.059f}}};
    for (int I=0; I<Mesh->GetMaterials().Num(); ++I)
    {
        const FName Key=Mesh->GetMaterials()[I].MaterialSlotName;
        auto* M=Body->CreateDynamicMaterialInstance(I,Mat);
        Colours.Add(Key,M);
        M->SetVectorParameterValue("Tint",Swatch.FindRef(Key));
        M->SetScalarParameterValue("Rough",Key=="Metal" ? .29f : Key=="Skin" ? .48f : .72f);
        if (Key=="Metal") M->SetScalarParameterValue("Metal",.82f);
    }
    Badge=NewObject<UTextRenderComponent>(this);
    Badge->SetupAttachment(Body,"Chest");
    Badge->SetHorizontalAlignment(EHTA_Center);
    Badge->SetVerticalAlignment(EVRTA_TextCenter);
    Badge->SetWorldSize(16);
    Badge->RegisterComponent();
    return true;
}

void AAthlete::Dress(int Id)
{
    if (Look.Id==Id) return;
    Look=FPlayerAppearanceProfile::For(Id);
    Badge->SetText(FText::AsNumber(Look.Number));
    for (auto& Pair : Colours)
    {
        const FName Key=Pair.Key;
        if (Key=="Team" || Key=="Skin" || Key=="Navy" || Key=="Hair")
            Pair.Value->SetVectorParameterValue("Tint",Key=="Team" ? Look.Team : Key=="Navy" ? Look.Trousers :
                Key=="Skin" ? Look.Skin : Look.Hair);
    }
}

FVector AAthlete::Pivot(FName Joint) const
{
    return Body->GetBoneTransformByName(Joint,EBoneSpaces::WorldSpace).GetLocation();
}

namespace
{
Vec Bend(Vec Start,Vec End,Vec Pole,double Length)
{
    const Vec D=End-Start;
    const Vec Axis=D.GetSafeNormal();
    return (Start+End)*.5+(Pole-Axis*(Axis|Pole)).GetSafeNormal()*sqrt(FMath::Max(0.,Length*Length-.25*D.SizeSquared()));
}
FQuat Segment(FQuat Basis,Vec Delta)
{
    return FQuat::FindBetweenNormals(Basis.RotateVector(Vec(0,0,-1)),Delta.GetSafeNormal())*Basis;
}
}

void AAthlete::ApplyMotion(const FPlayerMotion& M)
{
    Dress(M.Player);
    if (Distant && M.Time>=LastTime && M.Time-LastTime<.033 && !Debug) return;
    LastTime=M.Time;
    const auto& S=M.Sample;
    const auto& F=M.Field;
    const bool Bowl=M.Slot==0 && M.DeliveryPose, Bat=M.Slot>=11, Keep=M.Slot==1;
    const bool Hit=Bat && M.DeliveryPose, Held=F.Held==M.Slot;
    const double Side=(Bat ? M.Plan.Batting.Left : M.Plan.Bowling.Left) ? -1. : 1.;
    const double Age=S.Age;
    const double Stride=Bowl ? M.Plan.Bowling.Stride : 280.;
    const double Run=Hit ? 0. : Bowl ? FMath::SmoothStep(.48,1.15,M.Time) : FMath::Clamp(M.Speed/610.,0.,1.);
    const double Phase=Bowl ? (S.Bowler.X+842)*2*PI/Stride : M.Time*13.4*Look.Motion.Rhythm;
    const double Wind=Bowl ? FMath::SmoothStep(-.53,-.2,Age)*(1-FMath::SmoothStep(.18,.5,Age)) : 0;
    const double Step=Hit ? S.Foot : 0;
    const double D=(F.Ball.P-M.Feet).Size2D();
    const double Reach=Bat || Bowl || (M.Celebrate && !Held) ? 0 : Held ? 1 : 1-FMath::SmoothStep(60.,195.,D);
    const double Low=Reach*FMath::Clamp((112-F.Ball.P.Z)/110,0.,1.);
    const double Squat=Keep && !M.Celebrate ? (1-Run)*(1-Reach)*.56 : 0;
    const double Dip=FMath::Max(Low,Squat);
    const bool Throw=M.SinceThrow>=0 && M.SinceThrow<.32;
    const double H=Look.HeightScale;
    const Vec P=Bowl ? Vec(S.Bowler.X,S.Bowler.Y,0) : M.Feet;
    SetActorLocation(P);
    const double Recovery=M.Slot==11 && M.SinceContact>=0 ? FMath::SmoothStep(.12,.48,M.SinceContact) : 0.;
    const double Face=Bowl ? 0. : Hit ? -Side*(101+Step*1.4) :
        M.Slot==11 && Recovery<1 ? -Side*FMath::Lerp(130.,180.,Recovery) : M.Facing.Rotation().Yaw;
    const FQuat R=FRotator(0,Face,0).Quaternion();
    const auto Local=[&](Vec A){return P+R.RotateVector(A);};
    const double Lean=Hit ? 12+Step*.85 : 4+Run*10+41*Dip+Wind*5;
    const double BodyYaw=Face+(Bowl ? Side*Wind*(40-72*FMath::SmoothStep(-.15,.15,Age)) :
        Hit ? -Side*(7+Step*.64) : 9*Run*cos(Phase));
    const FQuat Upper=FRotator(-Lean,BodyYaw,0).Quaternion();
    const double HipZ=95*H-Run*(8+3*cos(Phase*2))-51*Dip-(Hit ? 6+.45*Step : 0)+
        (Bowl ? Wind*5+S.Bowler.Z-2 : 0)-(M.Extension>0 ? 9 : 0);
    Vec Hip=Local(Vec(-8*Dip,0,HipZ));
    if (Bowl)
    {
        // Absorb the landing with the pelvis before extending through release.
        const double Load=FMath::SmoothStep(-.28,-.095,Age)*(1.-FMath::SmoothStep(-.085,.04,Age));
        Hip.Z=FMath::Min(Hip.Z,8+84*H-10*Load);
    }
    if (Hit) Hip+=Vec(-21-Step*.78,-Side*(8+Look.Motion.Stance),0);
    // The tape stores a possession target above the fielder centre. Shift the
    // torso behind it to keep the ball clear of the face during transfer.
    if (Held || Throw)
    {
        const double Shift=Held ? FMath::SmoothStep(42.,132.,F.Ball.P.Z) : 1-FMath::SmoothStep(0.,.32,M.SinceThrow);
        Hip-=R.GetAxisX()*Shift*24;
    }
    // A collector bends from the hips before reaching beyond arm length.
    // Both shoes stay at their own targets. Limit the pelvis adjustment for
    // extreme reaches and leave any unsolved residual visible in the audit.
    if (Reach>0 && !Throw)
    {
        const Vec Centre=Hip+Upper.RotateVector(Vec(0,0,51*H));
        const Vec Delta=F.Ball.P-Centre;
        const Vec Span=Upper.GetAxisY()*20*Look.Build-R.GetAxisY()*(Keep ? 6. : 4.);
        const double Need=FMath::Max((Delta+Span).Size(),(Delta-Span).Size())-79.;
        const double Shift=FMath::Clamp(Need*1.12,0.,29.)*Reach;
        Hip+=Delta.GetSafeNormal()*Shift;
        Hip.Z=FMath::Clamp(Hip.Z,P.Z+26.,P.Z+106.);
    }
    const Vec Spine=Hip+Upper.RotateVector(Vec(0,0,16*H));
    const Vec Neck=Spine+Upper.RotateVector(Vec(0,0,44*H));
    const FQuat Head=FRotator(-5-12*Dip-(Hit ? 12 : 0),Hit ? -Side*(161+Step*.9) : Face,0).Quaternion();
    const Vec U(0,0,1);
    auto Pose=[&](FName Id,Vec Pos,FQuat Q,Vec Scale=Vec(1))
    {
        const int I=JointIds.FindChecked(Id);
        WorldPose[I]=FTransform(Q*FQuat(Vec::UpVector,PI)*Bind[I].GetRotation(),Pos-P,Scale);
    };
    Pose("Pelvis",Hip,R);
    Pose("Chest",Spine,Upper,Vec(1,Look.Build,H));
    Pose("Head",Neck,Head,Vec(1,Look.FaceWidth,1));
    FBatPose Willow=S.Bat;
    FQuat BQ=Willow.Rotation();
    if (Bat)
    {
        if (!Hit)
        {
            Willow.Grip=Local(Vec(28,26,M.Extension ? 2+sqrt(85*85-FMath::Square(M.Extension-28)) : 94));
            BQ=FRotationMatrix::MakeFromZX(Willow.Grip-Local(Vec(M.Extension ? M.Extension : -15,26,M.Extension ? 2 : 20)),R.GetAxisX()).ToQuat();
        }
        if (!Hit && M.Slot==11 && Recovery<1 && !M.Extension)
        {
            const double Mix=FMath::SmoothStep(.23,.48,M.SinceContact);
            Willow.Grip=FMath::Lerp(S.Bat.Grip,Willow.Grip,Mix);
            BQ=FQuat::Slerp(S.Bat.Rotation(),BQ,Mix);
        }
        Pose("Willow",Willow.Grip,BQ);
        if (Debug) DrawDebugBox(GetWorld(),Willow.Grip-BQ.GetAxisZ()*54,Vec(3,5.4,31),BQ,FColor::Green);
    }
    State=Hit ? (Step>0 ? ECricketMotion::Stroke : ECricketMotion::Guard) :
        Bowl ? (Age>.04 ? ECricketMotion::Follow : Age>=-.05 ? ECricketMotion::Release :
        Age>-.45 ? ECricketMotion::Gather : Run>0 ? ECricketMotion::Run : ECricketMotion::Idle) :
        Throw ? ECricketMotion::Throw : M.Celebrate ? ECricketMotion::Celebrate : M.Extension>0 ? ECricketMotion::Ground :
        Held || Reach>.5 ? ECricketMotion::Take : F.Play==EPlay::Dead ? ECricketMotion::Reset :
        Run>.1 ? ECricketMotion::Chase : ECricketMotion::Idle;
    for (int J=0; J<2; ++J)
    {
        const double Sign=J ? 1. : -1.;
        const double Swing=Sign*cos(Phase)*Run;
        const Vec Thigh=Hip+R.GetAxisY()*Sign*10;
        Vec Foot=Local(Vec(42*Swing,Sign*(12+10*Dip),8+Run*32*FMath::Max(0.,Sign*sin(Phase))));
        if (Hit) Foot=Hip+Vec(Sign*Side*(22+Step*.65),-Sign*Side*5,8-Hip.Z);
        if (Bowl)
        {
            const double Land=FMath::SmoothStep(-.25,-.085,Age)*(1-FMath::SmoothStep(.065,.28,Age));
            const double Front=Side*Sign<0 ? 1 : -1;
            const Vec Target=Front>0 ? Vec(-824,P.Y+Sign*11,8) :
                Local(Vec(-46,Sign*12,10+41*FMath::SmoothStep(-.12,.11,Age)));
            Foot=FMath::Lerp(Foot,Target,Land);
            // A world-space landing target can be farther away than the actual
            // leg during the gather. Preserve shoe height and bound horizontal reach.
            const double MaxLength=87*H;
            const double Limit=sqrt(FMath::Max(0.,MaxLength*MaxLength-FMath::Square(Thigh.Z-Foot.Z)));
            const Vec Span=(Foot-Thigh).GetClampedToMaxSize2D(Limit);
            Foot.X=Thigh.X+Span.X;
            Foot.Y=Thigh.Y+Span.Y;
        }
        const FQuat Boot=Hit ? FRotator(0,Face-Side*(Sign*Side<0 ? 34 : -4),0).Quaternion() : R;
        const Vec Knee=Bend(Thigh,Foot,Boot.GetAxisX()+R.GetAxisY()*Sign*.28,44*H);
        const Vec Shoulder=Spine+Upper.RotateVector(Vec(0,Sign*20*Look.Build,35*H));
        Vec Hand=Local(Vec(11-29*Swing,Sign*26,83+Run*21-12*Swing-41*Dip+1.3*sin(M.Time*3)));
        FQuat Palm=R;
        if (Hit || (Bat && J))
        {
            Hand=Willow.Grip+BQ.GetAxisZ()*(Hit ? -6-Sign*Side*5.6 : 0);
            Palm=BQ*FQuat(U,Face*PI/180.);
        }
        else if (Bowl && Sign==Side) Hand=S.Hand;
        else if (Bowl)
        {
            const double Arc=FMath::SmoothStep(-.33,.04,Age);
            Hand=FMath::Lerp(Hand,Local(Vec(31,Sign*19,201-104*Arc)),Wind);
        }
        else if (Throw)
        {
            const double Mix=FMath::SmoothStep(0.,.32,M.SinceThrow);
            if (J) Hand=FMath::Lerp(M.ThrowOrigin,Local(Vec(31,-14,95)),Mix)+R.GetAxisX()*sin(Mix*PI)*26;
        }
        else if (M.Celebrate && !Held) Hand=Local(Vec(11,40*Sign,204));
        else if (!Bat)
        {
            const Vec Ready=Local(Vec(40,Sign*11,44));
            Hand=FMath::Lerp(Hand,Ready,Squat*1.7);
            const double Spread=Held && !M.Securing && !Keep && !F.Celebrate ? (J ? 0. : -19.) : Sign*(Keep ? 6 : 4);
            const Vec Aim=F.Ball.P+R.GetAxisY()*Spread;
            Hand=FMath::Lerp(Hand,Shoulder+(Aim-Shoulder).GetClampedToMaxSize(81.),Reach);
        }
        const Vec Pole=Upper.RotateVector(Vec(-1,.34*Sign,Hit ? .48 : -.75));
        const Vec Elbow=Bend(Shoulder,Hand,Pole,34.7*H);
        if (!Hit && !(Bat && J)) Palm=Segment(R,Hand-Elbow);
        auto Limb=[&](FName Id,Vec A,Vec B,FQuat Base,double Size)
        {
            const FQuat Q=Segment(Base,B-A);
            // Scale along the bind bone's long (local Y) axis.
            Pose(Id,A,Q,Vec(1,(B-A).Size()/Size,1));
            if (Debug) DrawDebugLine(GetWorld(),A,B,FColor::Cyan,false,-1,0,1.3f);
        };
        Limb(J ? "ThighR":"ThighL",Thigh,Knee,R,44);
        Limb(J ? "ShinR":"ShinL",Knee,Foot,R,43);
        Pose(J ? "ShoeR":"ShoeL",Foot,Boot);
        Limb(J ? "ArmR":"ArmL",Shoulder,Elbow,Upper,32);
        Limb(J ? "ForeR":"ForeL",Elbow,Hand,Upper,34);
        Pose(J ? "PalmR":"PalmL",Hand,Palm);
        if (Debug) DrawDebugSphere(GetWorld(),Hand,4,10,FColor::Orange);
    }
    const auto& Ref=Body->GetSkinnedAsset()->GetRefSkeleton();
    for (int I=1; I<Bind.Num(); ++I)
        Body->BoneSpaceTransforms[I]=WorldPose[I].GetRelativeTransform(WorldPose[Ref.GetParentIndex(I)]);
    Body->MarkRefreshTransformDirty();
    Body->RefreshBoneTransforms();
    Badge->SetWorldLocationAndRotation(Spine+Upper.RotateVector(Vec(-13.8,0,21)),Upper*FQuat(U,PI));
}

