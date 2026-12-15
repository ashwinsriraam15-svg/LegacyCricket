#include "LiveGround.h"
#include "Engine/SkeletalMesh.h"
#include "Athlete.h"
#include "Components/PoseableMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

using namespace Legacy::Cricket;
using namespace Legacy::Cricket::Live;

ALiveGround::ALiveGround()
{
    PrimaryActorTick.bCanEverTick=true;
}

bool ALiveGround::StartLaboratory()
{
    Full=IsA<AFullMatchGround>();
    Humans=IsA<AHumanGround>() || (Full && FParse::Param(FCommandLine::Get(),TEXT("Humans")));
    Output=Full ? TEXT("FullMatch") : TEXT("LiveBall");
    if (Humans)
    {
        Output=TEXT("Human");
        FString Tag;
        if (FParse::Value(FCommandLine::Get(),TEXT("HumanRun="),Tag) && !Tag.IsEmpty() &&
            FPaths::MakeValidFileName(Tag)==Tag && !Tag.Contains(TEXT("."))) Output/=Tag;
        if (FParse::Param(FCommandLine::Get(),TEXT("FullProfile")))
            FParse::Value(FCommandLine::Get(),TEXT("HumanCount="),HumanCount);
        if (HumanCount!=1 && HumanCount!=2) HumanCount=13;
        Preview=FParse::Param(FCommandLine::Get(),TEXT("HumanPreview"));
        Audit=FParse::Param(FCommandLine::Get(),TEXT("HumanAudit"));
        Sync=TEXT("event,slot,time,checkpoint,error_cm,offset_ms\n");
    }
    Orb=GetWorld()->SpawnActor<ADeliveryBall>();
    Orb->BuildShell();
    for (int J=0; J<26; ++J)
    {
        if (Humans)
        {
            auto* Player=GetWorld()->SpawnActor<AAthlete>();
            if (!Player || !Player->Setup(J%13))
            {
                Error=TEXT("Missing cricket rig / check Content/Athletes");
                UE_LOG(LogTemp,Error,TEXT("%s"),*Error);
                return true;
            }
            Pool.Add(Player);
            continue;
        }
        auto* Rig=GetWorld()->SpawnActor<AActionRig>();
        Rig->Build(J%13>=11,J+1,J>=13);
        Pool.Add(Rig);
    }
    EnableInput(GetWorld()->GetFirstPlayerController());
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,
        EKeys::C,EKeys::SpaceBar,EKeys::Right,EKeys::V,EKeys::R,EKeys::Up,EKeys::Down,EKeys::B,EKeys::M,EKeys::F,EKeys::Tab,EKeys::G};
    for (int I=0; I<UE_ARRAY_COUNT(Keys); ++I)
    {
        FInputKeyBinding Binding(FInputChord(Keys[I]),IE_Pressed);
        Binding.KeyDelegate.GetDelegateForManualSet().BindWeakLambda(this,[this,I](){Control(I);});
        if (Humans || I!=18) InputComponent->KeyBindings.Add(MoveTemp(Binding));
    }
    Film=FParse::Param(FCommandLine::Get(),Full ? TEXT("FullFilm") : TEXT("LiveFilm"));
    Profile=FParse::Param(FCommandLine::Get(),Full ? TEXT("FullProfile") : TEXT("LiveProfile"));
    IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/Output/TEXT("Frames")),true);
    auto& Post=Lens->GetCameraComponent()->PostProcessSettings;
    Post.bOverride_MotionBlurAmount=true;
    Post.MotionBlurAmount=0;
    Post.bOverride_AutoExposureBias=true;
    Post.AutoExposureBias=-.45f;
    Seed=Full ? 1 : 19;
    if (Full)
    {
        FParse::Value(FCommandLine::Get(),TEXT("MatchOvers="),Overs);
        Overs=FMath::Clamp(Overs,1,20);
        int Actors=0,Components=0;
        for (TActorIterator<AActor> It(GetWorld()); It; ++It)
        {
            ++Actors;
            Components+=It->GetComponents().Num();
        }
        UE_LOG(LogTemp,Display,TEXT("FULL_POOL actors=%d components=%d rigs=%d"),Actors,Components,Pool.Num());
    }
    FParse::Value(FCommandLine::Get(),TEXT("LiveSeed="),Seed);
    Seed=FMath::Clamp(Seed,1,100000);
    StartTime=FPlatformTime::Seconds();
    Control(11);
    return true;
}

void ALiveGround::Control(int Key)
{
    if (Key==11)
    {
        Watching=One=Paused=false;
        PendingBatter=PendingBowler=0;
        Error.Empty();
        Notice.Empty();
        Settings={};
        Settings.Straight=StraightRadius;
        Settings.Square=SquareRadius;
        Settings.Surface=(Seed-1)%3;
        Settings.Full=Full;
        CardVisible=false;
        Ledger=TEXT("event,innings,striker,partner,bowler,call,runs,wicket,out,total,wickets,balls\n");
        Book=FScorebook(Full ? FullFixture(Seed,Overs) : LiveFixture(Seed));
        BeginBall();
        return;
    }
    if (!Ready) return;
    if (Humans && Key==18) { DebugRig=!DebugRig; Present(); return; }
    if (Key==17) { CardVisible=!CardVisible; return; }
    if (Key<8) { Angle=Key==7 ? (Angle+1)%7 : Key; Present(); }
    if (!Error.IsEmpty() && (Key==8 || Key==9)) return;
    if (Key==8) { Paused=!Paused; One=false; }
    if (Key==9 && !Watching) { One=true; Paused=false; }
    if (Key==10)
    {
        CardVisible=false;
        if (!Watching) { ResumeAt=Cursor; Restore=Paused; Cursor=0; Watching=true; Paused=false; }
        else { Cursor=ResumeAt; Watching=false; Paused=Restore; }
        Present();
    }
    if (Key==12 || Key==13) Speed=FMath::Clamp(Speed*(Key==12 ? 2 : .5),.25,Full ? 32. : 4.);
    if (Key<14 || Watching || !Book.Live()) return;
    const int Side=Book.Side();
    const auto& Card=Book.Card(Side);
    const auto& Options=Book.Fixture().Teams[1-Side].Options;
    auto CycleId=[](int& Id,auto First,auto Last)
    {
        auto It=std::find(First,Last,Id);
        if (It==Last) It=First; else ++It;
        Id=It==Last ? 0 : *It;
    };
    if (Key==14) CycleId(PendingBowler,Options.begin(),Options.end());
    if (Key==15)
    {
        const auto& S=Side ? Book.Match().Second() : Book.Match().First();
        CycleId(PendingBatter,Card.Order.begin()+S.Wickets+2,Card.Order.end());
    }
    if (Key==16)
    {
        if (Full)
        {
            Settings.Defensive=!Settings.Defensive;
            Notice=Settings.Defensive ? TEXT("Protect depth / next legal setup") : TEXT("Captain controls field");
            return;
        }
        Settings.Position=Settings.Position<0 ? 4 : -1;
        Settings.Placement=Vec(-3450,-3050,0);
    }
    Notice=FString::Printf(TEXT("Queued   B %d   M %d   %s"),PendingBowler,PendingBatter,
        Settings.Position<0 ? TEXT("Stock") : TEXT("Deep cover"));
}

void ALiveGround::BeginBall()
{
    const int Side=Book.Side();
    Settings.Bowler=Settings.Promote=0;
    if (PendingBowler && !Book.Card(Side).Current)
    {
        if (Book.CanBowl(PendingBowler)) Settings.Bowler=PendingBowler;
        Notice=Settings.Bowler ? TEXT("Bowler selected") : TEXT("Ineligible bowler / captain selects");
        PendingBowler=0;
    }
    if (PendingBatter)
    {
        auto& C=Book.Card(Side);
        const int Next=2+(Side ? Book.Match().Second() : Book.Match().First()).Wickets;
        if (std::find(C.Order.begin()+Next,C.Order.end(),PendingBatter)!=C.Order.end()) Settings.Promote=PendingBatter;
        Notice=Settings.Promote ? TEXT("Order changed") : TEXT("Batter unavailable");
        PendingBatter=0;
    }
    Ready=Play.Prepare(Book,Settings);
    if (!Ready) { Error=TEXT("Invalid setup / R to reset"); Paused=true; return; }
    RecordIndex=int(Book.History().size())+1;
    IncludeShot=!Full || RecordIndex<=2;
    if (Full && Film)
    {
        // Select highlights only after simulation, never inject a delivery decision.
        const auto& D=Play.Result().Decision;
        const auto& Prior=Book.History();
        const bool Transition=!Prior.empty() && Prior.back().Innings!=Side+1;
        const bool Change=!Prior.empty() && Prior.back().Decision.Bowler!=D.Bowler && !Transition;
        auto Seen=[&](auto Test){return std::any_of(Prior.begin(),Prior.end(),Test);};
        IncludeShot|=Transition || (Change && !Seen([&](const auto& E){return E.Decision.Bowler!=Prior.front().Decision.Bowler;})) ||
            (D.Ball.Wicket!=EDismissal::None && !Seen([](const auto& E){return E.Out!=0;})) ||
            (D.Boundary && !Seen([](const auto& E){return E.Decision.Boundary;})) ||
            (D.Ball.Runs==1 && Play.Result().Throws && !Seen([](const auto& E){return E.Decision.Ball.Runs==1;}));
        if (Humans && !Audit) IncludeShot=RecordIndex<=2 || RecordIndex==4 || RecordIndex==8 || RecordIndex==28 || Transition;
        if (IncludeShot) UE_LOG(LogTemp,Display,TEXT("FULL_CLIP event=%d frame=%d bowler=%d side=%d"),RecordIndex,FrameNumber,D.Bowler,Side);
    }
    for (int I=0; I<26; ++I)
    {
        Pool[I]->SetActorHiddenInGame(I/13!=Book.Fixture().Teams[Side].Id-1);
        if (I/13!=Book.Fixture().Teams[Side].Id-1) continue;
        const int J=I%13;
        if (Humans)
        {
            const bool Visible=HumanCount>=13 || J==0 || (HumanCount==2 && J==11);
            Pool[I]->SetActorHiddenInGame(!Visible);
            CastChecked<AAthlete>(Pool[I])->LastTime=-1;
        }
        Pool[I]->Badge->SetText(FText::AsNumber((J<11 ? Play.Agent(J).Id : Play.Batter(J-11))%100));
    }
    Cursor=DeadAt=0;
    PreviousStage=-1;
    while (DeadAt<Play.Duration() && Play.At(DeadAt).Play<EPlay::Dead) DeadAt+=FrameStep;
    Present();
}

void ALiveGround::Measure(double Now)
{
    if (Now-StartTime<5) return;
    if (PreviousTime==0) InitialMemory=FPlatformMemory::GetStats().UsedPhysical;
    else if (Capture==0) Times.Add(1000*(Now-PreviousTime));
    PreviousTime=Now;
    if (Now-StartTime<(Humans && HumanCount<13 ? 18 : Full ? 75 : 45) && !Paused) return;
    if (!Capture)
    {
        UE_LOG(LogTemp,Display,TEXT("LIVE_PROFILE frames=%d entries=%d rss0=%llu rss1=%llu"),Times.Num(),
            int(Book.History().size()),InitialMemory,FPlatformMemory::GetStats().UsedPhysical);
        if (Humans) UE_LOG(LogTemp,Display,TEXT("POSE_US %.3f"),PoseCost*1.e6/FMath::Max(1,PoseFrames));
        FString Rows=TEXT("ms\n");
        for (double T : Times) Rows+=FString::Printf(TEXT("%.5f\n"),T);
        FFileHelper::SaveStringToFile(Rows,*(FPaths::ProjectSavedDir()/Output/TEXT("Times.csv")));
        FScreenshotRequest::RequestScreenshot(Humans ? *FString::Printf(TEXT("HumanProfile%d.png"),HumanCount) : Full ? TEXT("FullProfile.png") : TEXT("LiveProfile.png"),true,false);
        ++Capture;
    }
    else if (!FScreenshotRequest::IsScreenshotRequested()) FPlatformMisc::RequestExit(false);
}

void ALiveGround::Tick(float Seconds)
{
    Super::Tick(Seconds);
    const double Now=FPlatformTime::Seconds();
    if (Profile) Measure(Now);
    if (Film && (Now-StartTime<3 || FScreenshotRequest::IsScreenshotRequested())) return;
    if (Film && (Paused || (!Full && Book.Match().First().LegalBalls>=6 && Cursor>=DeadAt+1.35)))
    {
        if (Full)
        {
            FFileHelper::SaveStringToFile(Ledger,*(FPaths::ProjectSavedDir()/Output/TEXT("Rendered.csv")));
            if (Humans) FFileHelper::SaveStringToFile(Sync,*(FPaths::ProjectSavedDir()/Output/TEXT("Sync.csv")));
            UE_LOG(LogTemp,Display,TEXT("FULL_END events=%d phase=%d"),int(Book.History().size()),int(Book.Match().Phase()));
        }
        UE_LOG(LogTemp,Display,TEXT("LIVE_FILM frames=%d entries=%d"),FrameNumber,int(Book.History().size()));
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (!Ready || Paused) return;
    if (Watching)
    {
        Cursor+=Seconds*.35*Speed;
        if (Cursor>=ResumeAt) { Cursor=ResumeAt; Watching=false; Paused=Restore; }
    }
    else if (Cursor>=Play.Duration())
    {
        if (!Book.Live())
        {
            if (Full && Film && !Audit && PreviousStage++<int(EPlay::Dead)+48)
            {
                CardVisible=true;
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/
                    FString::Printf(TEXT("%s/Frames/Ball%04d.png"),*Output,FrameNumber++)),true,false);
                return;
            }
            Paused=true; One=false; CardVisible=Full; return;
        }
        BeginBall();
        if (!Ready) return;
    }
    else
    {
        const double Since=Cursor-Play.Contact().Time;
        const bool Reset=Cursor>DeadAt+1.4;
        const double Age=Cursor-Play.Delivery().ReleaseAt();
        double Step=Seconds*(Reset ? 5 : 1)*(Profile ? 3 : Speed);
        if (Film)
        {
            if (!Humans) Step=Reset ? .5 : Since<-.85 ? .115 : Since<.22 ? .022 : .081;
            else if (Audit) Step=Reset ? .65 : Since<-.2 ? .26 : .15;
            else if (Preview) Step=.19;
            else if (Reset) Step=.45;
            else if (Age<-.52) Step=RecordIndex==1 ? 1./24 : .088;
            else if (Age<.15 || (Since>-.14 && Since<.17)) Step=.010;
            else Step=Since>.52 ? .065 : 1./24;
        }
        const double OldCursor=Cursor;
        Cursor=Film && !IncludeShot && !Audit ? Play.Duration() : FMath::Min(Play.Duration(),Cursor+Step);
        if (Humans && Film && (Audit || IncludeShot))
        {
            for (double Mark : {Play.Delivery().ReleaseAt()-.085,Play.Delivery().ReleaseAt(),Play.Contact().Time,Play.Result().ThrowTime})
                if (OldCursor<Mark && Cursor>=Mark-1.e-8) Cursor=Mark;
            if (Audit)
            {
                const auto& Old=Play.At(OldCursor-FrameStep*.5+1.e-8);
                for (double T=Old.Time+FrameStep; T<Cursor-1.e-8; T+=FrameStep)
                {
                    const auto& New=Play.At(T);
                    if (Old.Held!=New.Held || New.Pair.GroundBat!=Old.Pair.GroundBat || Old.Play!=New.Play ||
                        New.Pair.Runs!=Old.Pair.Runs || New.Celebrate!=Old.Celebrate)
                    { Cursor=T; break; }
                }
            }
        }
        if (Film && IncludeShot && Since<0 && Cursor>Play.Contact().Time) Cursor=Play.Contact().Time;
        if ((Cursor>=Play.Duration() || Cursor>=DeadAt-1.e-6) && !Play.Posted())
        {
            if (!Play.Commit(Book))
            {
                const TCHAR* Why[]={TEXT("Score rejected"),TEXT("Timeout"),TEXT("Overthrow boundary"),
                    TEXT("Illegal dismissal"),TEXT("Unsupported contact"),TEXT("Invalid state")};
                Error=FString::Printf(TEXT("REVIEW  /  %s  /  unscored"),Why[int(Play.Result().Review)]);
                Paused=true;
            }
            else
            {
                UE_LOG(LogTemp,Display,TEXT("LIVE_POST frame=%d event=%d runs=%d wicket=%d"),FrameNumber,
                    int(Book.History().size()),Book.History().back().Decision.Ball.Runs,int(Book.History().back().Decision.Ball.Wicket));
                if (Full)
                {
                    const auto& E=Book.History().back();
                    const auto& D=E.Decision;
                    Ledger+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n"),E.Sequence,E.Innings,
                        E.Striker,E.Partner,D.Bowler,int(D.Ball.Call),D.Ball.Runs,int(D.Ball.Wicket),E.Out,
                        int(E.After.Total()),E.After.Wickets,E.After.LegalBalls);
                    if (!Book.Live() && Film) { IncludeShot=true; PreviousStage=int(EPlay::Dead); }
                }
                if (One) { Paused=true; One=false; }
            }
        }
    }
    Present();
    if (Film && IncludeShot && !Audit)
    {
        const auto& F=Play.At(Humans ? Cursor-FrameStep*.5+1.e-8 : Cursor);
        if (int(F.Play)!=PreviousStage)
        {
            PreviousStage=int(F.Play);
            UE_LOG(LogTemp,Display,TEXT("LIVE_STAGE frame=%d stage=%d runner=%d"),FrameNumber,PreviousStage,int(F.Pair.Going));
        }
        if (Humans)
        {
            UE_LOG(LogTemp,Display,TEXT("HUMAN_FRAME %d event=%d age=%.5f since=%.5f held=%d running=%d shot=%d"),FrameNumber,RecordIndex,
                Cursor-Play.Delivery().ReleaseAt(),Cursor-Play.Contact().Time,F.Held,int(F.Pair.Going),int(Play.Contact().Response));
            if (Preview && FrameNumber>=46) Paused=true;
        }
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/
            FString::Printf(TEXT("%s/Frames/Ball%04d.png"),*Output,FrameNumber++)),true,false);
    }
}

void ALiveGround::Present()
{
    const auto& F=Play.At(Humans ? Cursor-FrameStep*.5+1.e-8 : Cursor);
    const auto& Before=Play.At(Cursor-.05);
    const auto& Lab=Play.Delivery();
    const auto S=Lab.FollowThrough(Cursor);
    const Vec Ball=Humans && Cursor<=Play.Contact().Time ? S.Ball.P : std::abs(Cursor-Play.Contact().Time)<.00001 ? Play.Contact().Ball.P : F.Ball.P;
    const double After=Cursor-Play.Contact().Time;
    const int Base=(Book.Fixture().Teams[Play.Innings()].Id-1)*13;
    Orb->SetActorLocationAndRotation(Ball,FRotationMatrix::MakeFromZ(F.Ball.Seam).Rotator());
    const double PoseStart=Humans ? FPlatformTime::Seconds() : 0;
    if (Humans)
    {
        for (int I=0; I<13; ++I)
        {
            auto* A=CastChecked<AAthlete>(Pool[Base+I]);
            const int L=AAthlete::Detail((Lens->GetActorLocation()-A->GetActorLocation()).Size(),
                HumanCount<13 || I<=1 || I>=11 || I==F.Held || I==F.Primary || I==F.Backup);
            A->Debug=DebugRig;
            if (A->Body->GetForcedLOD()!=L) A->Body->SetForcedLOD(L);
            A->Distant=L==2;
        }
    }
    // Read only prior samples for fielding follow-through. Handle secondary throws too.
    int Thrower=-1;
    double ThrowAge=-1;
    Vec ThrowOrigin(0);
    if (Humans && F.Throws>0 && Play.At(Cursor-.32).Throws!=F.Throws)
    {
        for (int K=0; K<42; ++K)
        {
            const double T=F.Time-K*FrameStep;
            const auto& Prior=Play.At(T-FrameStep);
            if (Prior.Throws<F.Throws)
            {
                Thrower=Prior.Held; ThrowOrigin=Play.At(T).Ball.P; ThrowAge=F.Time-T;
                break;
            }
        }
    }
    for (int I=0; I<11; ++I)
    {
        if (Humans && Pool[Base+I]->IsHidden()) continue;
        AActionRig* Rig=Pool[Base+I];
        const Vec Diff=F.Position[I]-Before.Position[I];
        Rig->ApplyMotion({Lab.Plan(),S,F,F.Position[I],Diff.Size()>14 ? Diff : F.Direction[I],
            Diff.Size()*20,Cursor,Lab.ReleaseAt(),0.,Play.Agent(I).Id,I,I==0 && After<0,F.Celebrate && Cursor<DeadAt+.9,After,I==Thrower ? ThrowAge : -1.,ThrowOrigin,F.Held==I && Play.At(Cursor-.13).Held!=I});
    }
    for (int I=0; I<2; ++I)
    {
        if (Humans && Pool[Base+11+I]->IsHidden()) continue;
        const double V=F.Pair.Velocity[I],X=F.Pair.X[I];
        const int Side=Lab.Plan().Batting.Left ? -1 : 1;
        Pool[Base+11+I]->ApplyMotion({Lab.Plan(),S,F,Vec(X,(I ? -91 : 47)*Side,0),Vec(V ? V : -X,0,0),
            std::abs(V),Cursor,Lab.ReleaseAt(),F.Pair.Reach(I,F.Pair.Destination(I)),Play.Batter(I),11+I,!I && After<.23,false,After});
    }
    for (int I=0; I<2; ++I)
        WicketAnchors[I]->SetRelativeRotation(FRotator(F.Celebrate && F.Target==(I ? 1 : -1) &&
            Play.Result().Decision.Ball.Wicket!=EDismissal::Caught ? -37 : 0,0,0));

    Vec Eye,Look;
    float Fov=45;
    int View=Angle;
    const int Lead=F.Held>=0 ? F.Held : F.Primary;
    if (!View)
    {
        if (After<-.19) View=0;
        else if (After<.18) View=1;
        else if (F.Celebrate) View=5;
        else if (F.Pair.Going && F.Play==EPlay::Return && std::abs(F.Pair.X[0])<460) View=3;
        else if (F.Play==EPlay::Return) View=6;
        else if (Ball.Size2D()>5650) View=4;
        else if (F.Pair.Going && std::abs(F.Pair.X[0])<480 && F.Held<0) View=3;
        else View=2;
    }
    switch (View)
    {
        case 0:
        {
            const double Track=FMath::SmoothStep(-1.65,-.1,S.Age);
            Eye=Vec(-3870,385,614);
            Look=Vec(-1670+1840*Track,0,76);
            Fov=39-10*Track;
            break;
        }
        case 1:
            Look=Angle ? Ball+Vec(0,0,25) : Vec(882,0,77);
            Eye=Look+Vec(-365,-525,127);
            Fov=50;
            break;
        case 2:
        {
            const Vec Focus=Lead<0 ? Ball : F.Position[Lead]+Vec(0,0,90);
            const double D=FMath::Clamp((Focus-Ball).Size(),0.,2700.);
            Look=Ball+(Focus-Ball).GetClampedToMaxSize(2700.)*.23+Vec(0,0,28);
            Eye=Look+Vec(-450,-695,370)*(1+D/800);
            Fov=53;
            break;
        }
        case 3: Eye=Vec(-330,2460,946); Look=Vec(0,0,61); Fov=52; break;
        case 4:
        {
            const Vec Out=Ball.GetSafeNormal2D();
            Look=Ball+Vec(0,0,40);
            Eye=Look-Out*1240+Vec(-Out.Y*690,Out.X*690,650);
            break;
        }
        case 5:
            Look=F.Target ? Vec(F.Target*1006,0,77) : Ball;
            Eye=Look+Vec(-291,658,157);
            break;
        default:
            Look=Ball*.86+Vec(F.Target*1006,0,50)*.14;
            Eye=Look+Vec(-360,1010,558)*(1+(Look-Ball).Size()/380);
            break;
    }
    if (Humans)
    {
        PoseCost+=FPlatformTime::Seconds()-PoseStart; ++PoseFrames;
        if ((Film && (Audit || IncludeShot)) || DebugRig) CheckPose(Base);
        const Vec Bow=S.Bowler, Strike(890,Lab.Plan().Batting.Left ? -34 : 34,0);
        int Mode=Angle;
        if (Film && !Audit)
        {
            if (Preview) Mode=FrameNumber%7;
            else if (S.Age<-.5) Mode=RecordIndex==1 ? (S.Time<1 ? 6 : 1) : RecordIndex==4 ? 3 : 0;
            else if (S.Age<.17) Mode=2;
            else if (After>.10 && Play.Contact().Miss) Mode=7;
            else if (After<.44) Mode=RecordIndex==2 ? 4 : 3;
            else if (F.Held>1 || (F.Primary>=0 && (Ball-F.Position[F.Primary]).Size()<570 && F.Primary!=1)) Mode=5;
            else if (F.Held==1 || (Ball-F.Position[1]).Size()<230) Mode=7;
            else Mode=F.Pair.Going && (F.Play==EPlay::Return || FMath::Abs(F.Pair.X[0])<480) ? 8 : 0;
        }
        if (Mode==1 || Mode==2 || Mode==6)
        {
            Look=Mode==6 ? CastChecked<AAthlete>(Pool[Base])->Pivot("Head")+Vec(0,0,15) : Bow+Vec(0,0,83);
            Eye=Look+(Mode==6 ? Vec(140,-50,1) : Mode==2 ? Vec(0,-610,18) : Vec(510,-215,44));
            Fov=Mode==6 ? 39 : 55;
        }
        if (Mode==3 || Mode==4)
        {
            const double Hand=Lab.Plan().Batting.Left ? -1 : 1;
            Look=Mode==3 ? Strike+Vec(-15,0,75) : S.Bat.Grip+Vec(0,0,-24);
            Eye=Look+(Mode==3 ? Vec(-343,-391*Hand,39) : Vec(-87,-224*Hand,22));
            Fov=Mode==3 ? 53 : 54;
        }
        if (Mode==5 || Mode==7)
        {
            Look=F.Position[Mode==7 ? 1 : FMath::Max(0,Lead)]+Vec(0,0,78);
            Eye=Look+Vec(-405,302,82); Fov=54;
        }
        if (Mode==8) { Look=Vec(F.Pair.X[0],0,84); Eye=Look+Vec(-90,-792,132); Fov=52; }
    }
    Lens->SetActorLocationAndRotation(Eye,(Look-Eye).Rotation());
    Lens->GetCameraComponent()->SetFieldOfView(Fov);
}

void ALiveGround::DrawLabHUD(AGroundHUD& H,int Width,int Height)
{
    if (CardVisible) { DrawCard(H,Width,Height); return; }
    const float Scale=FMath::Min(Width/1440.f,Height/790.f);
    const float X=(Width-1440*Scale)*.5f,Y=Height/Scale-128;
    const FLinearColor Navy(.004f,.012f,.034f,.97f), Mint(.24f,1,.69f), Grey(.6f,.78f,.94f),Gold(1,.68f,.16f);
    auto Box=[&](float A,float B,float W,float D,FLinearColor Color)
        { H.DrawRect(Color,X+A*Scale,B*Scale,W*Scale,D*Scale); };
    auto Text=[&](float A,float B,const FString& Str,float Size,FLinearColor Color=FLinearColor::White)
        { H.DrawText(Str,Color,X+A*Scale,B*Scale,GEngine->GetLargeFont(),Size*Scale); };
    if (!Ready) { Text(42,42,Error,1.5f,Gold); return; }
    const int Side=Play.Innings();
    const auto& Score=Side ? Book.Match().Second() : Book.Match().First();
    const auto& T=Book.Fixture().Teams;
    const auto& F=Play.At(Humans ? Cursor-FrameStep*.5+1.e-8 : Cursor);
    const auto& S=Play.Delivery().At(Cursor);
    if (Humans && DebugRig)
        Text(415,35,FString::Printf(TEXT("RIG    %.1f ms from release   /   %.1f ms from contact"),(Cursor-Play.Delivery().ReleaseAt())*1000,(Cursor-Play.Contact().Time)*1000),1.1f,Gold);
    if (F.Held<0 && S.Age>=0 && (Lens->GetActorLocation()-F.Ball.P).Size()>1150 &&
        F.Play!=EPlay::Dead && Angle!=3)
    {
        const FVector Mark=H.Project(F.Ball.P);
        if (Mark.Z>0 && Mark.Y<Y*Scale && Mark.Y>76*Scale)
        {
            for (int I=0; I<16; ++I)
            {
                const double A=I*PI/8,B=(I+1)*PI/8;
                H.DrawLine(Mark.X+9*Scale*cos(A),Mark.Y+9*Scale*sin(A),
                    Mark.X+9*Scale*cos(B),Mark.Y+9*Scale*sin(B),FLinearColor(1,1,1,.84f),1.5f*Scale);
            }
        }
    }
    const TCHAR* Stage[]={TEXT("Delivery"),TEXT("In play"),TEXT("Gather"),TEXT("Throw"),TEXT("Control"),TEXT("Dead ball"),TEXT("Review")};
    const TCHAR* Shot[]={TEXT("Reading"),TEXT("Block"),TEXT("Drive"),TEXT("Leave"),TEXT("Cover drive"),TEXT("On-drive"),TEXT("Loft")};
    if (Full)
    {
        const auto& D=Play.Result().Decision;
        Box(34,78,369,34,Navy);
        Text(52,82,FString::Printf(TEXT("Toss  %s   /   %s"),Book.Fixture().TossWinner==1 ? TEXT("Kites") : TEXT("Owls"),
            D.FieldPlan ? TEXT("Protect depth") : TEXT("Attacking field")),1.16f,Grey);
    }
    const TCHAR* Wicket[]={TEXT(""),TEXT("BOWLED"),TEXT("CAUGHT"),TEXT("LBW"),TEXT("STUMPED"),TEXT("RUN OUT"),TEXT("RUN OUT"),TEXT("HIT WICKET")};
    Box(34,26,369,50,Navy);
    Box(34,26,6,50,Mint);
    Text(54,36,Full ? TEXT("LEGACY    /    T20") : TEXT("LEGACY    /    LIVE BALL"),1.47f);
    Text(311,37,Humans && Film ? FString(TEXT("RIG")) : FString::Printf(TEXT("CAM %d"),Angle+1),1.25f,Mint);
    Box(1050,26,356,50,Navy);
    Text(1068,36,Humans && Film ? FString(Stage[int(F.Play)]) : Watching ? TEXT("REPLAY") : Paused ? TEXT("PAUSED") :
        FString::Printf(TEXT("%.2gx   /   %s"),Profile ? 3. : Speed,Stage[int(F.Play)]),1.35f,Mint);
    Text(1270,37,S.Age<0 ? TEXT("RUN UP") : FString::Printf(TEXT("%.0f km/h"),Physical::Kmh(Play.Delivery().ReleaseVelocity().Size())),1.22f);
    if (Humans && Film && !Audit && Cursor<DeadAt) return;
    Box(34,Y,1372,108,Navy);
    Box(34,Y,1372,3,Mint);
    Box(34,Y+3,287,66,T[Side].Id==2 ? FLinearColor(.61f,.019f,.07f) : FLinearColor(.015f,.14f,.58f));
    Text(50,Y+8,T[Side].Id==2 ? TEXT("EMBER OWLS") : TEXT("HARBOUR KITES"),1.43f);
    Text(50,Y+37,FString::Printf(TEXT("INN  %d    /    %d.%d  OV"),Side+1,Score.Overs(),Score.BallsInOver()),1.29f);
    Text(214,Y+16,FString::Printf(TEXT("%d/%d"),int(Score.Total()),Score.Wickets),1.9f);
    Text(345,Y+8,FString::Printf(TEXT("%s   to   %s"),UTF8_TO_TCHAR(T[1-Side].Find(Play.Agent(0).Id)->Name.c_str()),
        UTF8_TO_TCHAR(T[Side].Find(Play.Batter(0))->Name.c_str())),1.39f);
    Text(345,Y+38,FString::Printf(TEXT("%s    /    %s"),Shot[int(S.Response)],Cursor<Play.Contact().Time ?
        TEXT("Tracking") : S.Hit ? TEXT("Contact") : TEXT("Passed")),1.16f,Grey);
    Text(694,Y+9,Side ? FString::Printf(TEXT("Target   %d"),int(Book.Match().First().Total()+1)) :
        FString::Printf(TEXT("%d overs per side"),Book.Fixture().Overs),1.29f);
    Text(694,Y+39,Play.Result().FreeHit ? TEXT("FREE HIT") : FString::Printf(TEXT("Event   %d"),int(Book.History().size())),1.15f,Gold);
    FString Status=F.Pair.Going ? (F.Pair.Back ? TEXT("Back!") : TEXT("Running")) : Stage[int(F.Play)];
    if (Play.Posted() && F.Play==EPlay::Dead)
    {
        const auto& D=Book.History().back().Decision;
        Status=D.Ball.Wicket!=EDismissal::None ? Wicket[int(D.Ball.Wicket)] :
            D.Overthrow ? FString::Printf(TEXT("%d   OVERTHROW"),D.Ball.Runs) : D.Boundary ? (D.Ball.Runs==6 ? TEXT("SIX") : TEXT("FOUR")) :
            D.Ball.Runs ? FString::FromInt(D.Ball.Runs)+TEXT(" run(s)") : D.Ball.Call==ECall::Legal ? TEXT("Dot ball") : TEXT("");
        if (D.Ball.Call!=ECall::Legal) Status+=D.Ball.Call==ECall::Wide ? TEXT("  + Wide") : TEXT("  + No ball");
        if (D.Ball.Credit!=ECredit::Bat) Status+=D.Ball.Credit==ECredit::Bye ? TEXT("  Bye") : TEXT("  Leg bye");
        if (!Book.Live()) Status+=Book.Match().Phase()==EPhase::Tie ? TEXT("   /   Tie") :
            T[Book.Match().Phase()==EPhase::Defended ? 0 : 1].Id==1 ? TEXT("   /   Kites win") : TEXT("   /   Owls win");
    }
    Text(913,Y+7,Error.IsEmpty() ? Status : Error,1.43f,Gold);
    Text(913,Y+39,Notice.IsEmpty() ? FString::Printf(TEXT("Lead  %02d     Backup  %02d     Runs made  %d"),
        F.Primary<0 ? 0 : Play.Agent(F.Primary).Id%100,F.Backup<0 ? 0 : Play.Agent(F.Backup).Id%100,F.Pair.Runs) : Notice,1.16f,Grey);
    Text(52,Y+76,Humans ? TEXT("SPACE  Pause    RIGHT  Ball    1-7  View    G  Rig    V  Replay    UP / DOWN  Speed    R  Reset    B  Bowler    M  Order    F  Field    TAB  Card") : TEXT("SPACE   Pause     RIGHT   One ball     C / 1-7   View     V   Replay     UP / DOWN   Speed     R   Restart        B   Bowler     M   Order     F   Field     TAB   Card"),1.10f,Grey);
}

void ALiveGround::CheckPose(int Base)
{
    const auto& F=Play.At(Humans ? Cursor-FrameStep*.5+1.e-8 : Cursor);
    const auto& Prev=Play.At(F.Time-FrameStep);
    const auto S=Play.Delivery().FollowThrough(Cursor);
    auto Rig=[&](int I){return CastChecked<AAthlete>(Pool[Base+I]);};
    auto Record=[&](int I,const TCHAR* Name,double Delta,double Stamp)
    {
        if (Film) Sync+=FString::Printf(TEXT("%d,%d,%.6f,%s,%.4f,%.4f\n"),RecordIndex,I,Cursor,Name,Delta,1000*(Cursor-Stamp));
    };
    if (DebugRig) DrawDebugSphere(GetWorld(),F.Ball.P,3.59f,14,FColor::Yellow);
    const double Release=Play.Delivery().ReleaseAt();
    if (Cursor==Release)
        Record(0,TEXT("release"),(Rig(0)->Pivot(Play.Delivery().Plan().Bowling.Left ? "PalmL":"PalmR")-Orb->GetActorLocation()).Size(),S.Time);
    if (Cursor==Release-.085)
        Record(0,TEXT("plant"),FMath::Abs(Rig(0)->Pivot(Play.Delivery().Plan().Bowling.Left ? "ShoeR":"ShoeL").Z-8),Release-.085);
    if (Cursor==Play.Contact().Time)
    {
        auto* A=Rig(11);
        const auto Axis=S.Bat.Rotation().GetAxisZ();
        const FTransform Bone=A->Body->GetBoneTransformByName("Willow",EBoneSpaces::WorldSpace);
        const auto R=A->BindRotation("Willow");
        Record(11,S.Hit ? TEXT("contact") : TEXT("miss"),(Bone.GetLocation()-(Bone.GetRotation()*R.Inverse()*FQuat(Vec::UpVector,PI)).GetAxisZ()*54-S.Bat.Blade()).Size(),Play.Contact().Time);
        for (int J : {-1,1})
            Record(11,TEXT("grip"),(A->Pivot(J>0 ? "PalmR":"PalmL")-S.Bat.Grip+Axis*(6+J*(Play.Delivery().Plan().Batting.Left ? -5.6 : 5.6))).Size(),S.Time);
    }
    auto Hand=[&](int I)
    {
        return ((Rig(I)->Pivot("PalmL")+Rig(I)->Pivot("PalmR"))*.5-F.Ball.P).Size();
    };
    if (F.Held>=0 && Prev.Held!=F.Held)
        Record(F.Held,F.Held==1 ? TEXT("keeper") : F.Air ? TEXT("catch_attempt") : TEXT("pickup"),Hand(F.Held),F.Time);
    if (F.Throws>Prev.Throws && Prev.Held>=0 && FMath::Abs(Cursor-F.Time)<1.e-7)
        Record(Prev.Held,TEXT("throw"),(Rig(Prev.Held)->Pivot("PalmR")-F.Ball.P).Size(),F.Time);
    if (F.Celebrate && !Prev.Celebrate && F.Held>=0 && Play.Result().Decision.Ball.Wicket==EDismissal::Caught)
        Record(F.Held,TEXT("caught"),Hand(F.Held),F.Time);
    for (int I=0; I<2; ++I)
    {
        const int End=F.Pair.Destination(I);
        const double Reach=F.Pair.Reach(I,End);
        if (Reach>0 && (I || Cursor>Play.Contact().Time+.23))
        {
            auto* A=Rig(11+I);
            const auto B=A->Body->GetBoneTransformByName("Willow",EBoneSpaces::WorldSpace);
            const auto Tip=B.GetLocation()-(B.GetRotation()*A->BindRotation("Willow").Inverse()*FQuat(Vec::UpVector,PI)).GetAxisZ()*85;
            Record(11+I,TEXT("ground"),(Tip-Vec(F.Pair.X[I]+Reach*End,Tip.Y,2)).Size(),F.Time);
        }
    }
}
