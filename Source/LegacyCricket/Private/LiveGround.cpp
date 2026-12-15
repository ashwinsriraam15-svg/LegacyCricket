#include "LiveGround.h"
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
    Orb=GetWorld()->SpawnActor<ADeliveryBall>();
    Orb->BuildShell();
    for (int J=0; J<26; ++J)
    {
        auto* Rig=GetWorld()->SpawnActor<AActionRig>();
        Rig->Build(J%13>=11,J+1,J>=13);
        Pool.Add(Rig);
    }
    EnableInput(GetWorld()->GetFirstPlayerController());
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,
        EKeys::C,EKeys::SpaceBar,EKeys::Right,EKeys::V,EKeys::R,EKeys::Up,EKeys::Down,EKeys::B,EKeys::M,EKeys::F,EKeys::Tab};
    for (int I=0; I<UE_ARRAY_COUNT(Keys); ++I)
    {
        FInputKeyBinding Binding(FInputChord(Keys[I]),IE_Pressed);
        Binding.KeyDelegate.GetDelegateForManualSet().BindWeakLambda(this,[this,I](){Control(I);});
        InputComponent->KeyBindings.Add(MoveTemp(Binding));
    }
    Film=FParse::Param(FCommandLine::Get(),Full ? TEXT("FullFilm") : TEXT("LiveFilm"));
    Profile=FParse::Param(FCommandLine::Get(),Full ? TEXT("FullProfile") : TEXT("LiveProfile"));
    IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/(Full ? TEXT("FullMatch/Frames") : TEXT("LiveBall/Frames"))),true);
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
        if (IncludeShot) UE_LOG(LogTemp,Display,TEXT("FULL_CLIP event=%d frame=%d bowler=%d side=%d"),RecordIndex,FrameNumber,D.Bowler,Side);
    }
    for (int I=0; I<26; ++I)
    {
        Pool[I]->SetActorHiddenInGame(I/13!=Book.Fixture().Teams[Side].Id-1);
        if (I/13!=Book.Fixture().Teams[Side].Id-1) continue;
        const int J=I%13;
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
    if (Now-StartTime<(Full ? 75 : 45) && !Paused) return;
    if (!Capture)
    {
        UE_LOG(LogTemp,Display,TEXT("LIVE_PROFILE frames=%d entries=%d rss0=%llu rss1=%llu"),Times.Num(),
            int(Book.History().size()),InitialMemory,FPlatformMemory::GetStats().UsedPhysical);
        FString Rows=TEXT("ms\n");
        for (double T : Times) Rows+=FString::Printf(TEXT("%.5f\n"),T);
        FFileHelper::SaveStringToFile(Rows,*(FPaths::ProjectSavedDir()/(Full ? TEXT("FullMatch/Times.csv") : TEXT("LiveBall/Times.csv"))));
        FScreenshotRequest::RequestScreenshot(Full ? TEXT("FullProfile.png") : TEXT("LiveProfile.png"),true,false);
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
            FFileHelper::SaveStringToFile(Ledger,*(FPaths::ProjectSavedDir()/TEXT("FullMatch/Rendered.csv")));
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
            if (Full && Film && PreviousStage++<int(EPlay::Dead)+48)
            {
                CardVisible=true;
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/
                    FString::Printf(TEXT("FullMatch/Frames/Ball%04d.png"),FrameNumber++)),true,false);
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
        const double Step=Film ? (Reset ? .5 : Since<-.85 ? .115 : Since<.22 ? .022 : .081) :
            Seconds*(Reset ? 5 : 1)*(Profile ? 3 : Speed);
        Cursor=Film && !IncludeShot ? Play.Duration() : FMath::Min(Play.Duration(),Cursor+Step);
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
    if (Film && IncludeShot)
    {
        const auto& F=Play.At(Cursor);
        if (int(F.Play)!=PreviousStage)
        {
            PreviousStage=int(F.Play);
            UE_LOG(LogTemp,Display,TEXT("LIVE_STAGE frame=%d stage=%d runner=%d"),FrameNumber,PreviousStage,int(F.Pair.Going));
        }
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/
            FString::Printf(TEXT("%s/Frames/Ball%04d.png"),Full ? TEXT("FullMatch") : TEXT("LiveBall"),FrameNumber++)),true,false);
    }
}

void ALiveGround::Present()
{
    const auto& F=Play.At(Cursor);
    const auto& Before=Play.At(Cursor-.05);
    const auto& Lab=Play.Delivery();
    const auto S=Lab.FollowThrough(Cursor);
    const Vec Ball=std::abs(Cursor-Play.Contact().Time)<.00001 ? Play.Contact().Ball.P : F.Ball.P;
    const double After=Cursor-Play.Contact().Time;
    const int Base=(Book.Fixture().Teams[Play.Innings()].Id-1)*13;
    Orb->SetActorLocationAndRotation(Ball,FRotationMatrix::MakeFromZ(F.Ball.Seam).Rotator());
    for (int I=0; I<11; ++I)
    {
        AActionRig* Rig=Pool[Base+I];
        const Vec Diff=F.Position[I]-Before.Position[I];
        Rig->ApplyMotion({Lab.Plan(),S,F,F.Position[I],Diff.Size()>14 ? Diff : F.Direction[I],
            Diff.Size()*20,Cursor,Lab.ReleaseAt(),0.,Play.Agent(I).Id,I,I==0 && After<0,F.Celebrate && Cursor<DeadAt+.9});
    }
    for (int I=0; I<2; ++I)
    {
        const double V=F.Pair.Velocity[I],X=F.Pair.X[I];
        const int Side=Lab.Plan().Batting.Left ? -1 : 1;
        Pool[Base+11+I]->ApplyMotion({Lab.Plan(),S,F,Vec(X,(I ? -91 : 47)*Side,0),Vec(V ? V : -X,0,0),
            std::abs(V),Cursor,Lab.ReleaseAt(),F.Pair.Reach(I,F.Pair.Destination(I)),Play.Batter(I),11+I,!I && After<.23,false});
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
    const auto& F=Play.At(Cursor);
    const auto& S=Play.Delivery().At(Cursor);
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
    Text(311,37,FString::Printf(TEXT("CAM %d"),Angle+1),1.25f,Mint);
    Box(1050,26,356,50,Navy);
    Text(1068,36,Watching ? TEXT("REPLAY") : Paused ? TEXT("PAUSED") :
        FString::Printf(TEXT("%.2gx   /   %s"),Profile ? 3. : Speed,Stage[int(F.Play)]),1.35f,Mint);
    Text(1270,37,S.Age<0 ? TEXT("RUN UP") : FString::Printf(TEXT("%.0f km/h"),Physical::Kmh(Play.Delivery().ReleaseVelocity().Size())),1.22f);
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
    Text(52,Y+76,TEXT("SPACE   Pause     RIGHT   One ball     C / 1-7   View     V   Replay     UP / DOWN   Speed     R   Restart        B   Bowler     M   Order     F   Field     TAB   Card"),1.10f,Grey);
}
