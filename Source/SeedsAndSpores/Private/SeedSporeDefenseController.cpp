#include "SeedSporeDefenseController.h"
#if PLATFORM_ANDROID
#include "Android/AndroidPlatformFramePacer.h"
#endif
#include "HAL/IConsoleManager.h"
#include "SeedSporeDataSubsystem.h"
#include "Dom/JsonObject.h"
#if PLATFORM_ANDROID
#include "Android/AndroidWindow.h"
#endif

#include "Components/InputComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "SeedSporeBoard.h"
#include "SeedSporeGrades.h"
#include "SeedSporeAudioSubsystem.h"
#include "SeedSporeDefenseHUD.h"
#include "UnrealClient.h"
#include "ImageUtils.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "SceneView.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/App.h"
#include "SeedSporeDefensePawn.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "SeedSporeDefenseActors.h"
#include "SeedSporeDefenseGameMode.h"

namespace
{
    FVector EdgeDirection(FVector2D Mouse,int32 Width,int32 Height)
    {
        if(Width<=0 || Height<=0 || Mouse.X<0 || Mouse.Y<0 || Mouse.X>=Width || Mouse.Y>=Height)
            return FVector::ZeroVector;
        const double Margin=FMath::Clamp(Height*.02,14.,32.);
        auto Pressure=[Margin](double Distance){return FMath::Clamp((Margin-Distance)/(Margin*.7),0.,1.);};
        return FVector(Pressure(Width-1-Mouse.X)-Pressure(Mouse.X),
                       Pressure(Height-1-Mouse.Y)-Pressure(Mouse.Y),0);
    }
}

ASeedSporeDefenseController::ASeedSporeDefenseController()
{
    PrimaryActorTick.bCanEverTick = true;
}

#include "SeedSporeRunBook.inl"
#include "SeedSporeScenes.inl"
#include "SeedSporeFront.inl"
#if PLATFORM_ANDROID || PLATFORM_IOS || WITH_EDITOR
static constexpr int32 GroveMobileFPS=60;
#endif
void ASeedSporeDefenseController::BeginPlay()
{
    Super::BeginPlay();
#if PLATFORM_ANDROID || WITH_EDITOR
#if PLATFORM_ANDROID
    // Keep one cadence through the menu, first planting and combat. Prefer
    // Android's display-synchronised pacer and only use a CPU cap as fallback.
    const bool Paced=FPlatformRHIFramePacer::IsEnabled() &&
        FPlatformRHIFramePacer::SupportsFramePace(GroveMobileFPS) &&
        FPlatformRHIFramePacer::SetFramePace(GroveMobileFPS)==GroveMobileFPS;
    const bool NeedCap=!Paced;
#else
    const bool NeedCap=FParse::Param(FCommandLine::Get(),TEXT("GardenBudgetCheck"));
#endif
    if(NeedCap)
    {
        if(auto* Cap=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
            Cap->Set(float(GroveMobileFPS),ECVF_SetByCode);
    }
#endif
    if (!IsLocalController())
    {
        return;
    }
#if WITH_EDITOR
    bAppleLayout |= FParse::Param(FCommandLine::Get(),TEXT("GardenApplePhone")) ||
        FParse::Param(FCommandLine::Get(),TEXT("GardenApplePad"));
#endif
    bTouchMode=PLATFORM_ANDROID || bAppleLayout || FParse::Param(FCommandLine::Get(),TEXT("GardenTouch"));
    bShowMouseCursor = !(PLATFORM_ANDROID || bAppleLayout);
    FInputModeGameAndUI InputMode;
    InputMode.SetHideCursorDuringCapture(false);
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
    SetInputMode(InputMode);
    GConfig->GetBool(TEXT("Garden"),TEXT("ShowPathArrows"),ShowPathArrows,GGameUserSettingsIni);
    GConfig->GetBool(TEXT("Garden"),TEXT("ReducedMotion"),ReducedMotion,GGameUserSettingsIni);
    bool ShowTitle=true;
#if !UE_BUILD_SHIPPING
    for(auto Flag:{TEXT("GardenCheck"),TEXT("GardenAudit"),TEXT("GardenCast"),TEXT("GardenFilm")})
        if(FParse::Param(FCommandLine::Get(),Flag)) ShowTitle=false;
#endif
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenSchoolCheck")))ShowTitle=true;
#endif
    if(ShowTitle)
    {
        Front=EFront::Title;
        bool Seen=false;
        GConfig->GetBool(TEXT("Garden"),TEXT("TutorialCompleted"),Seen,GGameUserSettingsIni);
        InviteTutorial=!Seen || FParse::Param(FCommandLine::Get(),TEXT("GardenSchoolCheck"));
        MenuChanged=MenuEpoch=0;
        UGameplayStatics::SetGamePaused(this,true);
    }

    PlacementMarker = GetWorld()->SpawnActor<AStaticMeshActor>();
    if (PlacementMarker == nullptr)
    {
        UE_LOG(LogTemp, Warning, TEXT("Could not create the botanical placement marker."));
        return;
    }

    const FString MarkerMeshPath = SeedSporeBoard::MarkerPath;
    if (UStaticMesh* MarkerMesh = LoadObject<UStaticMesh>(nullptr, *MarkerMeshPath))
    {
        UStaticMeshComponent* MarkerComponent = PlacementMarker->GetStaticMeshComponent();
        MarkerComponent->SetMobility(EComponentMobility::Movable);
        MarkerComponent->SetStaticMesh(MarkerMesh);
        MarkerComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        SeedSporeBoard::Fit(MarkerComponent, SeedSporeBoard::PreviewWidth);
        MarkerComponent->SetCastShadow(false);
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("Botanical placement marker mesh is not available at %s."), *MarkerMeshPath);
        PlacementMarker->Destroy();
        PlacementMarker = nullptr;
        return;
    }

    PlacementMarker->SetActorHiddenInGame(true);
}

#if PLATFORM_ANDROID || PLATFORM_IOS || WITH_EDITOR
void ASeedSporeDefenseController::PaceMobile()
{
    int32 Width=0,Height=0;
    GetViewportSize(Width,Height);
    if(Width<=0 || Height<=0)return;
    const double Now=FPlatformTime::Seconds();
    const double Elapsed=Now-LastPaceTime;
    LastPaceTime=Now;
    auto SetScale=[this](int32 Percent)
    {
        static auto* Scale=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
        if(Scale && ScenePercent!=Percent)
        {
            Scale->Set(float(Percent),ECVF_SetByCode);
            ScenePercent=Percent;
            UE_LOG(LogTemp,Display,TEXT("Grove scene %dx%d at %d%%, target %d"),PaceSize.X,PaceSize.Y,Percent,GroveMobileFPS);
        }
        StableWindows=SlowWindows=0;
    };
    if(PaceSize!=FIntPoint(Width,Height))
    {
        PaceSize=FIntPoint(Width,Height);
        // Only the 3D scene is upscaled. Canvas and input use the native viewport.
        const double Pixels=double(Width)*Height;
        auto Budget=[Pixels](double Count,int32 Floor,int32 Ceiling)
        {
            return FMath::Clamp(FMath::RoundToInt32(100.*FMath::Sqrt(Count/Pixels)),Floor,Ceiling);
        };
        const bool LargeCanvas=Pixels>=2400000. && double(Width)/Height<1.9;
        MaxScenePercent=Budget(2200000.,44,100);
        MinScenePercent=Budget(1250000.,40,78);
        SetScale(LargeCanvas || Pixels>=4500000. ? Budget(1850000.,MinScenePercent,MaxScenePercent) : MaxScenePercent);
        WindowFrames=LateFrames=0;
        WindowSeconds=0;
        return;
    }
    // Count slow frames too. Skip discontinuities when returning from the background.
    if(Elapsed<=0. || Elapsed>.5)
    {
        WindowFrames=LateFrames=StableWindows=SlowWindows=0;
        WindowSeconds=0;
        return;
    }
    ++WindowFrames;
    if(Elapsed>1.55/GroveMobileFPS)++LateFrames;
    WindowSeconds+=Elapsed;
    if(WindowSeconds<1.)return;
    const double Delivered=WindowFrames/WindowSeconds;
    const bool Uneven=LateFrames*12>WindowFrames;
    WindowFrames=LateFrames=0;
    WindowSeconds=0;
    SlowWindows=(Delivered<GroveMobileFPS*.92 || Uneven)?SlowWindows+1:0;
    StableWindows=(!Uneven && Delivered>=GroveMobileFPS*.975)?StableWindows+1:0;
    if(SlowWindows>=2)
    {
        if(ScenePercent>MinScenePercent)
            SetScale(FMath::Max(MinScenePercent,ScenePercent-(Delivered<GroveMobileFPS*.72?9:5)));
        else SlowWindows=0;
    }
    else if(StableWindows>=15 && ScenePercent<MaxScenePercent)
        SetScale(FMath::Min(MaxScenePercent,ScenePercent+3));
}
#endif

#include "SeedSporeFirstRoll.inl"

void ASeedSporeDefenseController::FrameExhibition(ASeedSporeDefenseGameMode* Mode,ASeedSporeDefensePawn* Camera,float Time,bool Welcome)
{
    if(!Mode->ExhibitionWave)
    {
        WatchingManually=false;
        Mode->StartExhibition(Welcome);
    }
    if(Camera->GetViewWidth()!=SeedSporeBoard::MaxViewWidth)
        Camera->Zoom(SeedSporeBoard::MaxViewWidth/Camera->GetViewWidth());
    if(WatchingManually && !Welcome)return;
    const double T=ReducedMotion?0.:Time*.29;
    const FVector Centre=Welcome?FVector(-2.+5.*sin(T),6.4+3.6*sin(T*1.35),0):
        FVector(-1.5+2.5*sin(T),6.2+1.45*sin(T*.82),0);
    Camera->LookAtPoint(Mode->GetActiveRoute()[1]+Centre*SeedSporeBoard::Cell);
}

void ASeedSporeDefenseController::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(Front!=EFront::Playing) return;
    auto* Mode = GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    auto* KeeperPawn = Cast<ASeedSporeDefensePawn>(GetPawn());
    if (!IsLocalController() || !Mode || !KeeperPawn)
    {
        return;
    }
#if PLATFORM_ANDROID || PLATFORM_IOS
    PaceMobile();
#elif WITH_EDITOR
    static const bool PreviewBudget=FParse::Param(FCommandLine::Get(),TEXT("GardenBudgetCheck"));
    if(PreviewBudget)PaceMobile();
#endif
    if ((KeeperPawn != FocusedPawn.Get() || FocusedRoute != Mode->GetActiveRoutePlayer()) &&
        Mode->GetActiveRoute().Num() >= 2)
    {
        CenterLane();
    }
    if(TourTime>=0)
    {
        if(TourFade>=0.f)
        {
            TourFade+=FMath::Min(DeltaSeconds,.075f);
            if(TourFade>=.32f)AdvanceIntro();
        }
        if(TourTime==0)
        {
            if(TourPage==(Mode->bSchool?int(WelcomeTour):int(PlantTour)))
            {
                TourReturn=KeeperPawn->GetFocus();
                TourWidth=KeeperPawn->GetViewWidth();
            }
            if(TourPage==PlantTour)
            {
                TourKeeper=KeeperPawn->GetActorLocation();
                KeeperPawn->StopPlanting();
                TourDug=false;
                Mode->TeachingRoll=1;
            }
        }
        TourTime+=FMath::Min(DeltaSeconds,.075f);
        if(TourPage==WelcomeTour)
        {
            FrameExhibition(Mode,KeeperPawn,TourTime,true);
        }
        else if(TourPage<=GroveTour)FrameFirstRoll(Mode,KeeperPawn,DeltaSeconds);
        else
        {
            KeeperPawn->Zoom(TourWidth/KeeperPawn->GetViewWidth());
            KeeperPawn->LookAtPoint(TourReturn);
            if(!FParse::Param(FCommandLine::Get(),TEXT("GardenCheck")))
            {
                GConfig->SetBool(TEXT("Garden"),TEXT("QuickGuideComplete"),true,GGameUserSettingsIni);
                GConfig->Flush(false,GGameUserSettingsIni);
            }
            TourTime=-1;
            EnableInput(this);
            PlantPromptAt=FPlatformTime::Seconds();
            if(!Mode->bSchool)Stage(EScene::Arrival);
            else if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("GroveStart"));
        }
        return;
    }

#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("GardenCheck")) && !FParse::Param(FCommandLine::Get(),TEXT("GardenSchoolCheck")) && !UGameplayStatics::IsGamePaused(this))
    {
        CheckGarden(DeltaSeconds);
#if WITH_EDITOR
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenStrideStudy")))return;
#endif
    }
#endif
    if(Fusing())
    {
        PlayFusion(Mode,KeeperPawn,DeltaSeconds);
        return;
    }
    if(!Recorded && !Mode->bSchool && Mode->IsGameOver() && Mode->GetCurrentWave()>0)
    {
        LogRun(Mode);
        Stage(Mode->HasWon()?EScene::Results:EScene::Defeat);
    }
    if(Scene!=EScene::None && Scene!=EScene::Inspect)
    {
        AnimateScene(DeltaSeconds);
        return;
    }
    if(MenuReturnFade>=0.f)
    {
        const float Previous=MenuReturnFade;
        MenuReturnFade+=FMath::Min(DeltaSeconds,.075f);
        if(Previous<.68f && MenuReturnFade>=.68f)
            UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/Maps/SeedSporeArena")));
        return;
    }
    if(Mode->bSchool && SchoolRecapDone && Mode->GetCurrentWave()==6 && !Mode->IsGameOver() && (Mode->InBuildPhase() || Mode->ExhibitionWave))
    {
        if(FinaleTime<0 && !FParse::Param(FCommandLine::Get(),TEXT("GardenSchoolCheck")))
        {
            GConfig->SetBool(TEXT("Garden"),TEXT("TutorialCompleted"),true,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }
        FinaleTime=FMath::Max(0.f,FinaleTime)+FMath::Min(DeltaSeconds,.075f);
        if(FinaleTime>=1.f)FrameExhibition(Mode,KeeperPawn,FinaleTime-1.f,false);
        return;
    }
    if(Mode->bSchool && Mode->InBuildPhase() && Mode->WaveReady && !SchoolCardDone &&
        Mode->GetCurrentWave()==0 && Mode->CoachPlant.IsValid())
    {
        SelectedWorldTower=Mode->CoachPlant;
        if(SchoolClosing)
        {
            SchoolCardAge=ReducedMotion?0.f:FMath::Max(0.f,SchoolCardAge-DeltaSeconds/.58f);
            SchoolCardDone=SchoolCardAge<=0.f;
        }
        else SchoolCardAge=ReducedMotion?1.f:FMath::Min(1.f,SchoolCardAge+DeltaSeconds/.90f);
    }
    // Only ManualCameraMoved can start the fade. Resume an unfinished hint
    // in the next fight if the last bug dies while the player is reading it.
    if(Mode->bSchool && Mode->GetCurrentWave()>=1 && !Mode->InBuildPhase() &&
       Mode->IntroLeft<=0 && !Mode->IsGameOver() && !GetWorld()->IsPaused() &&
       CameraHintFade<CameraHintSeconds && !Mode->ExhibitionWave)
    {
        CameraHintAge=FMath::Max(0.f,CameraHintAge)+DeltaSeconds;
        if(CameraHintFade>=0.f)CameraHintFade=FMath::Min(CameraHintSeconds,CameraHintFade+DeltaSeconds);
    }
    if(CameraHintAge>=0.f && Mode->InBuildPhase())
    {
        // The player explored during combat. Resume following the next planting lesson
        // so a target cannot be left behind the Shop button or outside the viewport.
        CameraHintAge=-1.f;
        LessonManual=false;
    }
    if(FocusTime>=0 || ReturnTime>=0)UpdateSeedCamera(KeeperPawn,DeltaSeconds);
    else if(Mode->bSchool)FrameLesson(Mode,KeeperPawn,DeltaSeconds);
    if (!Mode->InBuildPhase()){Orders.Reset();bBuilding=false;MineOpen=false;SwapOpen=false;}
    if(!SelectedWorldTower.IsValid() || Mode->InBuildPhase()) bTargeting=false;
    if(!Mode->GetRollsLeft()) bBuilding=false;
    if(bTouchMode && !bBuilding && Orders.Num()) ResetPlan();
    if(!SelectedWorldTower.IsValid()) RecipePage=0;
    FVector2D Mouse(-1,-1);
    auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD());
    const bool HasCursor=PointerAt(Mouse);
    const bool OnBoard=HasCursor && (!Panel || Panel->CommandAt(Mouse)==0);
    if (!IsInputKeyDown(EKeys::LeftMouseButton)) bSteer=false;
    if(!RockOrder.IsValid() || Mode->IsGameOver())
    {
        TrimTime=0;
        RockOrder.Reset();
    }
    else
    {
        const FVector Site=RockOrder->GetActorLocation();
        const FVector Gap=Site-KeeperPawn->GetActorLocation();
        const double Reach=SeedSporeBoard::Cell*.99;
        if(TrimTime<=0 && Gap.Size2D()>Reach+8)KeeperPawn->MoveTo(Site-Gap.GetSafeNormal2D()*Reach);
        else
        {
            KeeperPawn->StopPlanting();
            KeeperPawn->FacePlant(Site);
            const float Previous=TrimTime;
            TrimTime+=DeltaSeconds;
            for(int CutIndex=0;CutIndex<4;++CutIndex)
            {
                const float At=.135f+CutIndex*.135f;
                if(Previous<At && TrimTime>=At)
                    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
                        Audio->GardenSound(*FString::Printf(TEXT("Snip%d"),CutIndex));
            }
            if(TrimTime>=.70f)
            {
                RockOrder.Reset();TrimTime=0;
                Mode->RemoveRock(Site);
            }
        }
    }
    if (Orders.Num())
    {
        const auto Site=Orders[0];
        const auto Gap=Site-KeeperPawn->GetActorLocation();
        if(!bTouchMode && PlantTime==0)
        {
            const auto Away=Gap.GetSafeNormal2D(1.,FVector::ForwardVector);
            PlantStand=Mode->GardenBounds.ExpandBy(-82).GetClosestPointTo(Site-Away*(SeedSporeBoard::BuilderWidth*.77));
        }
        if (FVector::Dist2D(PlantStand,KeeperPawn->GetActorLocation())<8)
        {
            {
                if(PlantTime==0) KeeperPawn->FacePlant(Site);
                const float Before=PlantTime;
                PlantTime+=DeltaSeconds;
                if(Before==0){OddsChangedAt=-100.;KeeperPawn->StartPour(Site);}
            }
            if(PlantTime>=PlantDuration)
            {
                if(Mode->TryPlaceTower(FString(),Site))
                {
                    {SproutAt=GetWorld()->GetTimeSeconds();SproutSite=Site;}
                    const bool FirstRare=Mode->bSchool && Mode->GetCurrentWave()==5 && Mode->GetRollsLeft()==4;
                    if(Mode->GetRollsLeft()==0 || FirstRare)
                    {
                        const FVector Here=KeeperPawn->GetActorLocation();
                        FVector Best=Here;
                        double Score=-1.e9;
                        // Reserve the whole silhouette, from the soil to each
                        // crown. A hedge is a softer constraint than a plant.
                        constexpr double Step=SeedSporeBoard::Cell;
                        const double Slope=1./FMath::Tan(FMath::DegreesToRadians(SeedSporeBoard::CameraDownAngle));
                        struct FObstacle { FVector P; double Rise, Radius; };
                        TArray<FObstacle,TInlineAllocator<64>> Nearby;
                        for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
                            if(FVector::DistSquared2D(Here,It->GetActorLocation())<FMath::Square(6.*Step))
                                Nearby.Add({It->GetActorLocation(),It->CrownHeight()*Slope,FMath::Max(.5*Step,.52*It->CrownWidth())});
                        const auto Bounds=Mode->GardenBounds.ExpandBy(-Step*.4);
                        for(double Reach:{1.25,1.62,2.,2.5,3.})for(int I=0;I<20;++I)
                        {
                            const FVector P=Here+FRotator(0,I*18,0).Vector()*(Step*Reach);
                            const auto SiteGrid=SeedSporeBoard::Snap(P)/Step;
                            if(!Bounds.IsInsideXY(P) || Mode->Rim.Contains(FIntPoint(FMath::RoundToInt32(SiteGrid.X),FMath::RoundToInt32(SiteGrid.Y))))continue;
                            const double ScreenSide=(P-Site).RotateAngleAxis(-KeeperPawn->OrbitYaw,FVector::UpVector).X;
                            if(FirstRare && (ScreenSide<1.4*Step || ScreenSide>2.9*Step))continue;
                            const double HatY=-SeedSporeBoard::BuilderWidth*1.24*Slope;
                            double Clearance=Step;
                            for(const auto& Plant:Nearby)
                            {
                                const FVector Relative=(Plant.P-P).RotateAngleAxis(-KeeperPawn->OrbitYaw,FVector::UpVector);
                                const double DX=Relative.X;
                                const double DY=FMath::Max(0.,FMath::Max(HatY-Relative.Y,Relative.Y-Plant.Rise));
                                Clearance=FMath::Min(Clearance,FMath::Sqrt(DX*DX+DY*DY)-Plant.Radius-.55*SeedSporeBoard::BuilderWidth);
                            }
                            const bool OnHedge=Mode->Rocks.ContainsByPredicate([&](const auto& Rock){
                                return Rock.IsValid() && FVector::DistSquared2D(P,Rock->GetActorLocation())<FMath::Square(.85*Step);
                            });
                            const double Value=Clearance-Step*(.30*Reach+(OnHedge?1.5:0.)+(Clearance<0?8.:0.));
                            if(Value>Score){Best=P;Score=Value;}
                        }
                        KeeperPawn->MoveTo(Best);
                    }
                }
                else
                {
                    BadSite=Site;
                    SiteError=Mode->GetLastActionMessage();
                    SiteErrorUntil=GetWorld()->GetTimeSeconds()+1.8;
                    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("BlockedPlot"));
                }
                PlantTime=0;
                Orders.RemoveAt(0);
                if(!Orders.IsEmpty())FramePlanting(&Orders[0]);
                if(!Mode->GetRollsLeft())
                {
                    CancelOrders();
                    int Choice=4;
                    bool OneRoll=false;
                    {
                        FString Result;
                        for(int Count:{4,2})
                        {
                            const int Candidate=Mode->Draft.IndexOfByPredicate([&](const auto& Seed){return Mode->CanMerge(Seed.Get(),Count,Result);});
                            if(Candidate!=INDEX_NONE){Choice=Candidate;break;}
                        }
                        for(int Index=0;Index<Mode->Draft.Num();++Index)
                        {
                            const auto Matches=Mode->MatchingRecipes(Mode->Draft[Index].Get());
                            if(Matches.IsEmpty()) continue;
                            Choice=Index;
                            OneRoll=true;
                            break;
                        }
                        RecipePage=0;
                    }
                    if(Mode->bSchool)
                    {
                        if(OneRoll || Mode->GetCurrentWave()==4)LessonManual=false;
                    }
                    else
                    {
                        SelectTowerSlot(Choice);
                        if(OneRoll && FocusTime>=0.f)
                            ReturnWidth=FMath::Max(FromWidth,FMath::Min(FromWidth*1.14f,float(SeedSporeBoard::Cell*24)));
                    }
                }
            }
        }
        else KeeperPawn->MoveTo(PlantStand);
    }
    {
        const float Right = (IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right)) ? 1.f : 0.f;
        const float Left = (IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Left)) ? 1.f : 0.f;
        const float Down = (IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::Down)) ? 1.f : 0.f;
        const float Up = (IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::Up)) ? 1.f : 0.f;
        FVector Pan(Right-Left,Down-Up,0);
        int32 Width=0,Height=0;
        GetViewportSize(Width,Height);
        if(!bTouchMode && HasCursor && FApp::HasFocus() && !FParse::Param(FCommandLine::Get(),TEXT("GardenCheck")))
            Pan+=EdgeDirection(Mouse,Width,Height);
        // Scrolling only moves the view. Walking, selection and pending orders are independent.
        if(!InventoryOpen && !ShopOpen && (!Panel || !Panel->GuideOpen) && !Pan.IsNearlyZero())
        {
            CancelCameraEase();
            const FVector Prior=KeeperPawn->GetFocus();
            KeeperPawn->PanCamera(Pan,DeltaSeconds);
            if(Mode->bSchool && !Prior.Equals(KeeperPawn->GetFocus()))ManualCameraMoved();
        }
        if(!Mode->IsGameOver())KeeperPawn->MoveKeeper(DeltaSeconds);
        if(TrimTime>0 && RockOrder.IsValid())KeeperPawn->TrimHedge(TrimTime);
        const float Jolt=ReducedMotion?1.f:FMath::Clamp(float(FPlatformTime::Seconds()-LeakAt)/.17f,0.f,1.f);
        if(Jolt<1 || !KeeperPawn->ShakeOffset.IsZero())
        {
            KeeperPawn->ShakeOffset=FVector(5*FMath::Cos(17*Jolt),3*FMath::Sin(22*Jolt),0)*(1-Jolt);
            KeeperPawn->LookAtPoint(KeeperPawn->GetFocus());
        }
    }

    FVector Cursor;
    if(!SelectedWorldTower.IsValid()) bRelocating=false;
    bHasPreview=(!Panel || !Panel->Visiting) && (!bTouchMode || bRelocating) && OnBoard && (bRelocating || (bBuilding && Orders.Num()<Mode->GetRollsLeft() && Mode->InBuildPhase())) && GetCursorGround(Cursor);
    if (bHasPreview)
    {
        PreviewLocation = SeedSporeBoard::Snap(Cursor);
        if(bRelocating) Mode->MovePlant(SelectedWorldTower.Get(),PreviewLocation,PreviewProblem,false);
        else Mode->CanPlaceTower(FString(), PreviewLocation, PreviewProblem,Orders);
        if(Orders.Contains(PreviewLocation)) PreviewProblem=TEXT("Site already queued");
    }
    if (IsValid(PlacementMarker))
    {
        const bool bVisible = bHasPreview && PreviewProblem.IsEmpty();
        PlacementMarker->SetActorHiddenInGame(!bVisible);
        if (bVisible)
        {
            PlacementMarker->SetActorLocation(PreviewLocation + FVector(0, 0, 8));
        }
    }
}

#include "SeedSporeSchool.inl"
#include "SeedSporeTouch.inl"

bool ASeedSporeDefenseController::GetCursorGround(FVector& Point) const
{
    FVector2D Screen;
    return PointerAt(Screen) && ScreenGround(Screen,Point);
}

bool ASeedSporeDefenseController::ScreenGround(FVector2D Screen,FVector& Point) const
{
    // Intersect the perspective ray with the soil, retaining fractional touch coordinates.
    // UE's integer-pixel deprojection can cross the seam when two cells share a tap.
    const auto* ViewOwner=GetLocalPlayer();
    FSceneViewProjectionData Projection;
    if(!ViewOwner || !ViewOwner->ViewportClient || !ViewOwner->ViewportClient->Viewport ||
        !ViewOwner->GetProjectionData(ViewOwner->ViewportClient->Viewport,Projection))return false;
    const FIntRect View=Projection.GetConstrainedViewRect();
    if(View.Width()<=0 || View.Height()<=0)return false;
    const FVector4 Clip(2.*(Screen.X-View.Min.X)/View.Width()-1.,1.-2.*(Screen.Y-View.Min.Y)/View.Height(),1.,1.);
    const auto Near=Projection.ComputeViewProjectionMatrix().Inverse().TransformFVector4(Clip);
    if(FMath::IsNearlyZero(Near.W))return false;
    const auto Origin=Projection.ViewOrigin;
    const FVector Ray=FVector(Near)/Near.W-Origin;
    if(Ray.Z>=-UE_SMALL_NUMBER)return false;
    Point=Origin+Ray*((SeedSporeBoard::SoilZ-Origin.Z)/Ray.Z);
    return !Point.ContainsNaN();
}

void ASeedSporeDefenseController::CenterLane()
{
    auto* KeeperPawn = Cast<ASeedSporeDefensePawn>(GetPawn());
    auto* Mode = GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if (KeeperPawn && Mode && !Mode->GetActiveRoute().IsEmpty())
    {
        CancelOrders();
        SelectedRock.Reset();SelectedWorldTower.Reset();bTargeting=false;
        KeeperPawn->FocusRoute(Mode->GetActiveRoute());
        if(bTouchMode)
        {
            
            bAutoManageActiveCameraTarget=false;
            KeeperPawn->UseMapCamera(this);
        }
        FocusedPawn = KeeperPawn;
        FocusedRoute = Mode->GetActiveRoutePlayer();
    }
}

void ASeedSporeDefenseController::CenterOnKeeper()
{
    if(auto* Keeper=Cast<ASeedSporeDefensePawn>(GetPawn()))
        Keeper->LookAtPoint(Keeper->GetActorLocation());
}

void ASeedSporeDefenseController::ManualCameraMoved()
{
    LessonManual=true;
    if(CameraHintAge>=0.f && CameraHintFade<0.f)CameraHintFade=0.f;
}

void ASeedSporeDefenseController::ZoomIn()
{
    if(InventoryOpen){RecipeOffset=FMath::Clamp(RecipeOffset-75.f,0.f,RecipeLimit);return;}
    if (auto* KeeperPawn = Cast<ASeedSporeDefensePawn>(GetPawn()))
    {
        CancelCameraEase();
        const float Before=KeeperPawn->GetViewWidth();
        KeeperPawn->Zoom(0.8f);
        if(Before!=KeeperPawn->GetViewWidth())ManualCameraMoved();
    }
}

void ASeedSporeDefenseController::ZoomOut()
{
    if(InventoryOpen){RecipeOffset=FMath::Clamp(RecipeOffset+75.f,0.f,RecipeLimit);return;}
    if (auto* KeeperPawn = Cast<ASeedSporeDefensePawn>(GetPawn()))
    {
        CancelCameraEase();
        const float Before=KeeperPawn->GetViewWidth();
        KeeperPawn->Zoom(1.25f);
        if(Before!=KeeperPawn->GetViewWidth())ManualCameraMoved();
    }
}

void ASeedSporeDefenseController::RestartRun()
{
    if(Scene==EScene::Results){Stage(EScene::Retry);return;}
    if(Scene!=EScene::None)return;
    if (auto* Mode = GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
    {
        if (Mode->IsGameOver())
        {
            if(!Mode->bSchool && !Recorded && Mode->GetCurrentWave()>0)LogRun(Mode);
            Recorded=false;
            CancelCameraEase();
            SelectedEnemy.Reset();SelectedRock.Reset();
            Mode->RestartGrove();
            ResetPins();
            SelectedWorldTower.Reset();
            UpgradeBranch=0;
            CenterLane();
            if(!Mode->bSchool)Stage(EScene::Arrival);
        }
    }
}

void ASeedSporeDefenseController::SetupInputComponent()
{
    Super::SetupInputComponent();
    if (InputComponent == nullptr)
    {
        return;
    }

    InputComponent->BindKey(EKeys::Escape,IE_Pressed,this,&ASeedSporeDefenseController::MenuBack).bExecuteWhenPaused=true;
    InputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &ASeedSporeDefenseController::ZoomIn);
    InputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &ASeedSporeDefenseController::ZoomOut);
    InputComponent->BindKey(EKeys::K,IE_Pressed,this,&ASeedSporeDefenseController::ToggleInventory);
    InputComponent->BindKey(EKeys::Home, IE_Pressed, this, &ASeedSporeDefenseController::CenterOnKeeper);
    InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ASeedSporeDefenseController::RestartRun);
    InputComponent->BindKey(EKeys::B, IE_Pressed, this, &ASeedSporeDefenseController::BuildHere);
    InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ASeedSporeDefenseController::SelectFirstTowerSlot);
    InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ASeedSporeDefenseController::SelectSecondTowerSlot);
    InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ASeedSporeDefenseController::ThirdPlant);
    InputComponent->BindKey(EKeys::Four, IE_Pressed, this, &ASeedSporeDefenseController::FourthPlant);
    InputComponent->BindKey(EKeys::Five, IE_Pressed, this, &ASeedSporeDefenseController::FifthPlant);
    InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ASeedSporeDefenseController::CycleTowerSelection);
#if PLATFORM_ANDROID
    InputComponent->BindKey(EKeys::Android_Back,IE_Pressed,this,&ASeedSporeDefenseController::MenuBack).bExecuteWhenPaused=true;
#elif !PLATFORM_IOS
    InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ASeedSporeDefenseController::PlaceSelectedTower).bExecuteWhenPaused=true;
    InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ASeedSporeDefenseController::SelectTowerUnderCursor).bExecuteWhenPaused=true;
#endif
    InputComponent->BindKey(EKeys::X, IE_Pressed, this, &ASeedSporeDefenseController::RollTower);
    InputComponent->BindKey(EKeys::G, IE_Pressed, this, &ASeedSporeDefenseController::UpgradeQuality);
    InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ASeedSporeDefenseController::UpgradeExtraChance);
    InputComponent->BindKey(EKeys::M, IE_Pressed, this, &ASeedSporeDefenseController::MergePair);
    InputComponent->BindKey(EKeys::F, IE_Pressed, this, &ASeedSporeDefenseController::MergeFour);
    InputComponent->BindKey(EKeys::U, IE_Pressed, this, &ASeedSporeDefenseController::UpgradeSelectedTower);
    InputComponent->BindKey(EKeys::I, IE_Pressed, this, &ASeedSporeDefenseController::UpgradeSelectedTowerSecondPath);
    InputComponent->BindKey(EKeys::C, IE_Pressed, this, &ASeedSporeDefenseController::RequestCombine);
    InputComponent->BindKey(EKeys::LeftBracket, IE_Pressed, this, &ASeedSporeDefenseController::CycleRecipeBackward);
    InputComponent->BindKey(EKeys::RightBracket, IE_Pressed, this, &ASeedSporeDefenseController::CycleRecipeForward);


    InputComponent->BindKey(EKeys::T, IE_Pressed, this, &ASeedSporeDefenseController::CycleRoute);
    InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ASeedSporeDefenseController::StartNextWave);
}

bool ASeedSporeDefenseController::CallSeed(ASeedSporeTower* Plant,bool Merge)
{
    auto* Game=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if(!Plant || !Game || !Game->GetReferenceData())return false;
    const auto* Row=Game->GetReferenceData()->FindTowerRecord(Plant->GetTowerId());
    FString Family,Grade;
    if(!Row || !Row->TryGetStringField(TEXT("family"),Family) || Family.IsEmpty())return false;
    Row->TryGetStringField(TEXT("grade"),Grade);
    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
        Audio->SeedChirp(Family,SeedSporeGrades::Keys.IndexOfByKey(Grade),Merge);
    return true;
}

void ASeedSporeDefenseController::SelectTowerSlot(int32 Slot)
{
    if(auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
        if(Mode->Draft.IsValidIndex(Slot)) {ViewedRecipe=INDEX_NONE;SelectedEnemy.Reset();SelectedRock.Reset();bRelocating=bTargeting=false;SelectedWorldTower=Mode->Draft[Slot]; CallSeed(SelectedWorldTower.Get()); FocusSeed(); UpgradeBranch=0; MineOpen=false; SwapOpen=false;}
}

void ASeedSporeDefenseController::SelectFirstTowerSlot()
{
    SelectTowerSlot(0);
}

void ASeedSporeDefenseController::SelectSecondTowerSlot()
{
    SelectTowerSlot(1);
}

void ASeedSporeDefenseController::CycleTowerSelection()
{
    if(auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
        if(Mode->Draft.Num()) SelectTowerSlot((Mode->Draft.IndexOfByKey(SelectedWorldTower)+1)%Mode->Draft.Num());
}

void ASeedSporeDefenseController::RollTower()
{
    FVector P;
    if(auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
    {
        if(SelectedRock.IsValid()) OrderRock(SelectedRock->GetActorLocation());
        else if(GetCursorGround(P)) OrderRock(SeedSporeBoard::Snap(P));
    }
}

void ASeedSporeDefenseController::UpgradeQuality()
{
    ClickCommand(2,FVector2D::ZeroVector);
}

void ASeedSporeDefenseController::UpgradeExtraChance()
{
    if (ASeedSporeDefenseGameMode* GameMode = GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
    {
        GameMode->UpgradeExtraChance();
    }
}

void ASeedSporeDefenseController::CelebrateTower(ASeedSporeTower* Tower,bool Special,const TArray<ASeedSporeTower*>& Ingredients)
{
    RewardAt=FPlatformTime::Seconds();
    RewardSite=Tower->GetActorLocation();
    RewardId=Tower->GetTowerId();
    RewardName=Tower->GetBotanicalDisplayName();
    if(Tower->GetKills()>0) RewardName+=FString::Printf(TEXT("    Lv %d"),Tower->PlantLevel());
    SpecialBloom=Special;
    FiveSeedBloom=Special && GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>()->Draft.Contains(Tower);
    BloomSources.Reset();
    for(auto* Ingredient:Ingredients)
        if(IsValid(Ingredient) && Ingredient!=Tower)BloomSources.Add(Ingredient->GetActorLocation());
}

void ASeedSporeDefenseController::MergePair()
{
    if (ASeedSporeDefenseGameMode* GameMode = GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
    {
        if (SelectedWorldTower.IsValid())
        {
            if(BeginFusion(GameMode,2))return;
            if (GameMode->TryMergePlacedTowers(SelectedWorldTower.Get(), 2))
            {
                UpgradeBranch = 0;
            }
        }

    }
}

void ASeedSporeDefenseController::MergeFour()
{
    if (ASeedSporeDefenseGameMode* GameMode = GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
    {
        if (SelectedWorldTower.IsValid())
        {
            if(BeginFusion(GameMode,4))return;
            if (GameMode->TryMergePlacedTowers(SelectedWorldTower.Get(), 4))
            {
                UpgradeBranch = 0;
            }
        }

    }
}

void ASeedSporeDefenseController::PreviewUpgrade(int32 Choice)
{
    auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if(!Mode || !SelectedWorldTower.IsValid() || PendingRecipe!=INDEX_NONE ||
       InventoryOpen || ShopOpen || Mode->Draft.Contains(SelectedWorldTower.Get()))return;
    const auto Targets=Mode->GetUpgradeTargets(SelectedWorldTower->GetTowerId());
    if(!Targets.IsValidIndex(Choice))return;
    PendingPlant=SelectedWorldTower;
    UpgradeSource=SelectedWorldTower->GetTowerId();
    PendingUpgrade=Targets[Choice];
    bRelocating=bTargeting=bBuilding=false;
    FeedbackUntil=0;
}

void ASeedSporeDefenseController::ApplyUpgrade(int32 Choice)
{
    if (auto* Mode = GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
    {
        if (SelectedWorldTower.IsValid())
        {
            if(BeginFusion(Mode,0,Choice))return;
            if (Mode->TryUpgradePlacedTower(SelectedWorldTower.Get(), Choice))
            {
                UpgradeBranch = 0;
                FeedbackUntil=0;
            }
            else
            {
                Feedback=Mode->GetLastActionMessage();
                FeedbackUntil=GetWorld()->GetTimeSeconds()+2.2;
            }
        }
    }
}

void ASeedSporeDefenseController::UpgradeSelectedTower()
{
    PreviewUpgrade(0);
}

void ASeedSporeDefenseController::UpgradeSelectedTowerSecondPath()
{
    PreviewUpgrade(1);
}

void ASeedSporeDefenseController::RequestCombine()
{
    ClickCommand(9,FVector2D::ZeroVector);
}

void ASeedSporeDefenseController::CraftSelectedRecipe()
{
    if (ASeedSporeDefenseGameMode* GameMode = GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
    {
        if(ViewedRecipe!=INDEX_NONE && SelectedWorldTower.IsValid())
        {
            if(!GameMode->MatchingRecipes(SelectedWorldTower.Get()).Contains(ViewedRecipe)) return;
            while(GameMode->GetCurrentRecipeIndex()!=ViewedRecipe) GameMode->SelectNextRecipe(1);
        }
        GameMode->Combine(SelectedWorldTower.Get());
        ViewedRecipe=INDEX_NONE;
    }
}

void ASeedSporeDefenseController::CycleRecipeForward()
{
    if (ASeedSporeDefenseGameMode* GameMode = GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
    {
        GameMode->SelectNextRecipe(1);
    }
}

void ASeedSporeDefenseController::CycleRecipeBackward()
{
    if (ASeedSporeDefenseGameMode* GameMode = GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
    {
        GameMode->SelectNextRecipe(-1);
    }
}

void ASeedSporeDefenseController::CycleMode()
{
    if (ASeedSporeDefenseGameMode* GameMode = GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
    {
        const FString PreviousMode=GameMode->GetModeName();
        GameMode->CycleMode();
        if(PreviousMode!=GameMode->GetModeName())CenterLane();
    }
}

void ASeedSporeDefenseController::CycleDifficulty()
{
    if (ASeedSporeDefenseGameMode* GameMode = GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
    {
        GameMode->CycleDifficulty();
    }
}

void ASeedSporeDefenseController::CycleRoute()
{
    if (ASeedSporeDefenseGameMode* GameMode = GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
    {
        GameMode->CycleRoute();
    }
}

void ASeedSporeDefenseController::StartNextWave()
{
    if (ASeedSporeDefenseGameMode* GameMode = GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
    {
        if(GameMode->WaveReady)
        {
            if(Front==EFront::Playing && !InventoryOpen && !ShopOpen && !GetWorld()->IsPaused())GameMode->BeginDefense();
            return;
        }
        auto* Kept=SelectedWorldTower.Get();
        GameMode->Keep(Kept);
        if(GameMode->WaveReady)CallSeed(Kept);
    }
}

void ASeedSporeDefenseController::CancelOrders()
{
    ResetPlan();
    Orders.Reset();
    bBuilding=false;
    bRemove=false;
}

ASeedSporeCreep* ASeedSporeDefenseController::EnemyAt(FVector2D Mouse) const
{
    ASeedSporeCreep* Hit=nullptr;
    double Best=1.;
    for(TActorIterator<ASeedSporeCreep> It(GetWorld());It;++It)
    {
        FVector2D P,Q;
        const FVector Center=It->DisplayPoint()+FVector(0,0,40*SeedSporeBoard::PestScale);
        if(!It->IsAlive() || !ProjectWorldLocationToScreen(Center,P,true) ||
            !ProjectWorldLocationToScreen(Center+FVector(SeedSporeBoard::CreepWidth*.55,0,0),Q,true)) continue;
        const double Score=(P-Mouse).Size()/FMath::Max(12.,(Q-P).Size());
        if(Score<Best){Best=Score;Hit=*It;}
    }
    return Hit;
}

bool ASeedSporeDefenseController::OrderAttack()
{
    FVector2D Mouse;
    auto* Tower=SelectedWorldTower.Get();
    if(!Tower || !PointerAt(Mouse)) return false;
    if(auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD());Panel && Panel->CommandAt(Mouse)!=0) return false;
    auto* Mark=EnemyAt(Mouse);
    if(!Mark) return false;
    const bool Accepted=Tower->FocusEnemy(Mark);
    Feedback=Accepted?TEXT("Marked target takes priority when in range."):TEXT("This defense cannot attack that enemy.");
    FeedbackUntil=GetWorld()->GetTimeSeconds()+2;
    bTargeting=!Accepted;
    return true;
}

void ASeedSporeDefenseController::SelectTowerUnderCursor()
{
    if(!PendingUpgrade.IsEmpty()){PendingUpgrade.Reset();return;}
    if(PendingRecipe!=INDEX_NONE){PendingRecipe=INDEX_NONE;return;}
    if(Front!=EFront::Playing){MenuBack();return;}
    bSteer=false;
    if(auto* HUDPanel=Cast<ASeedSporeDefenseHUD>(GetHUD()); HUDPanel && HUDPanel->GuideOpen)
    { ClickCommand(31,FVector2D::ZeroVector);return; }
    if(ShopOpen){ShopOpen=false;return;}
    if(InventoryOpen){InventoryOpen=false;return;}
    if(bTargeting || bRelocating){bTargeting=bRelocating=false;return;}
    FVector2D Mouse;
    if(auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD());Panel && PointerAt(Mouse) && Panel->CommandAt(Mouse)!=0)
    {
        return;
    }
    if(OrderAttack()) return;
    SelectedEnemy.Reset();
    if(MineOpen||SwapOpen){MineOpen=false;SwapOpen=false;return;}
    if(bBuilding || bRemove || Orders.Num()){CancelOrders();return;}
    SelectedWorldTower.Reset();SelectedRock.Reset();
    FVector P;
    if(auto* Keeper=Cast<ASeedSporeDefensePawn>(GetPawn()))
        if(GetCursorGround(P) && !PickOccupiedTile(SeedSporeBoard::Snap(P)))Keeper->RunTo(P);
}

void ASeedSporeDefenseController::BuildHere()
{
    auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if(!Mode || !Mode->InBuildPhase() || Mode->GetRollsLeft()==0) return;
    const bool FromTower=SelectedWorldTower.IsValid();
    SelectedWorldTower.Reset();SelectedRock.Reset();bTargeting=false;
    MineOpen=false;SwapOpen=false;
    bRelocating=false;
    SelectedEnemy.Reset();
    if(bTouchMode){ResetPlan();InventoryOpen=false;RecipePage=0;}
    bBuilding=FromTower || !bBuilding;
    bRemove=false;
    bSteer=false;
}

void ASeedSporeDefenseController::ToggleInventory()
{
    InventoryOpen=!InventoryOpen;
    PinsAtOpen=PinnedRecipes;PreviewRecipe=INDEX_NONE;
    InventoryPage=-1;GoalPage=0;GardenInspect=false;RecipeOffset=RecipeLimit=0;
    bSteer=false;
}

void ASeedSporeDefenseController::ClickCommand(int32 Key,FVector2D Mouse)
{
    if(auto* RoomHUD=Cast<ASeedSporeDefenseHUD>(GetHUD()); RoomHUD && RoomHUD->LobbyKey(Key))return;
    if(Fusing())return;
    const bool InspectGarden=Scene==EScene::Inspect && (Key==64 || (InventoryOpen &&
        (Key==65 || Key==66 || (Key>=80 && Key<=95) || (Key>=200 && Key<1000))));
    if(Scene!=EScene::None && !InspectGarden)
    {
        if(Scene==EScene::Inspect && Key==3000)
        {
            SelectedWorldTower.Reset();SelectedRock.Reset();
            Stage(EScene::Results); SceneAge=1;
        }
        else if(Scene==EScene::Results)
        {
            if(Key==20)RestartRun();
            else if(Key==3030)UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/Maps/SeedSporeArena")));
            else if(Key==3031)Stage(EScene::Inspect);
        }
        return;
    }
    if(Key>0 && !Mouse.IsNearlyZero()){ClickAt=FPlatformTime::Seconds();MenuPoint=Mouse;}
    if(TourTime>=0)
    {
        if(TourPage<3 && Key==97+TourPage)
        {
            if(TourFade>=0.f || (TourPage==PlantTour && TourTime<6.55f) || (TourPage==DefenceTour && TourTime<3.5f))return;
            if(!ReducedMotion)TourFade=0.f;
            else AdvanceIntro();
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("Tap"));
        }
        return;
    }
    if(Front==EFront::Title)
    {
        if(auto* Guide=Cast<ASeedSporeDefenseHUD>(GetHUD());Guide && (Guide->GuideOpen || Key==3025))
        {
            if(Key==3017){Guide->GuideCommand(31);FrontCommand(3017);return;}
            if(Key<=0 || (Guide->GuideOpen && Key>=3000))return;
            Guide->GuideCommand(Key==3025?31:Key);
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("Tap"));
            return;
        }
    }
    if(auto* H=Cast<ASeedSporeDefenseHUD>(GetHUD()); H && H->LocalRoom)
    {
        if(H->Visiting && Key!=2980)return;
    }

    if(Key==2980 && Front==EFront::Playing)
    {
        if(auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD()))Panel->RaceRoster=!Panel->RaceRoster;
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("Tap"));
        return;
    }
    if(Key>=3000 || Front!=EFront::Playing){
        if(Key>=3000 && Key<3020){ClickAt=FPlatformTime::Seconds();MenuPoint=Mouse;}
        FrontCommand(Key);return;
    }
    auto* Keeper=Cast<ASeedSporeDefensePawn>(GetPawn());
    if(!Keeper) return;
    if(auto* Game=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();Game && Game->bSchool && HandleLesson(Game,Key))return;
    if(Key==2720)
    {
        if(auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD()))
        {
            SawCavern=true;
            Panel->GuideCommand(36);
            Panel->FromCavern=true;
            UGameplayStatics::SetGamePaused(this,true);
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("LeafJournal"));
        }
        return;
    }
    if(Key!=30)LowerSeed.Reset();
    if(Key==197 || Key==198 || (Key>=2040 && Key<=2043) || (Key>=2050 && Key<=2056))
    {
        if(auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD()))
        {
            Panel->MatchupOpen=Key==197 && SelectedWorldTower.IsValid();
            Panel->BuffOpen=Key>=2040 && Key<=2043 && SelectedWorldTower.IsValid()?Key:0;
            Panel->InspectEffect(Key);
        }
        if(auto* Sound=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Sound->GardenSound(TEXT("Tap"));
        return;
    }
    if(Key==5||Key==4) {MineOpen=false;SwapOpen=false;}
    if(Key>0 && Key!=96 && (Key<10 || Key>14))
    {
        const bool Journal=Key==64 || Key==31 || Key==36 || Key==39 || Key==58 || Key==65 || Key==66 || Key==75 || Key==76;
        const bool Preview=(InventoryOpen && Key>=80 && Key<=95 && GoalPage!=Key) || Key==17 || (Key>=2100 && Key<2110);
        const bool Inspect=Key==72 || (InventoryOpen && Key>=200 && Key<1000);
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
            Audio->GardenSound(Journal?TEXT("LeafJournal"):Preview?TEXT("RecipeBud"):Inspect?TEXT("Choose"):Key==9 && SelectedWorldTower.IsValid() && ViewedRecipe!=INDEX_NONE?TEXT("Ready"):TEXT("Tap"));
    }
    auto* Rules=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if(!Rules)return;
    using Step=ASeedSporeDefenseGameMode::ECoach;
    auto& Lesson=Rules->Coach;
    if(Key==176 && Lesson==Step::Farewell){Rules->FinishCoach();return;}
    if(Key==171 && Lesson==Step::PickPlant)
    {
        SelectedWorldTower=Rules->CoachPlant;FocusSeed();
        SelectedRock.Reset();SelectedEnemy.Reset();TouchDetails.Reset();
        Lesson=Step::Stats;
        return;
    }
    if(Key==172 && Lesson==Step::Stats){Lesson=Step::Off;return;}
    if(Lesson==Step::Speed && (Key==60 || Key==173))
    {
        if(Key==60)Rules->CycleSpeed();
        SelectedWorldTower.Reset();SelectedRock.Reset();SelectedEnemy.Reset();
        Rules->CoachHedge.Reset();
        double Best=DBL_MAX;
        for(auto R:Rules->Rocks)if(R.IsValid())
        {
            const double Dist=FVector::DistSquared2D(R->GetActorLocation(),Keeper->GetFocus());
            if(Dist<Best){Best=Dist;Rules->CoachHedge=R;}
        }
        if(Rules->CoachHedge.IsValid())Lesson=Step::PickHedge;
        else Lesson=Step::Farewell;
        return;
    }
    if(Key==174 && Lesson==Step::PickHedge)
    {
        SelectedRock=Rules->CoachHedge;
        Lesson=Step::Remove;
        return;
    }
    if(Lesson==Step::Remove && (Key==175 || Key==61))
    {
        Lesson=Step::Farewell;
        if(Key==175){SelectedRock.Reset();return;}
    }
    if(!PendingUpgrade.IsEmpty())
    {
        if(Key==185 || !PendingPlant.IsValid() || PendingPlant.Get()!=SelectedWorldTower.Get() ||
           PendingPlant->GetTowerId()!=UpgradeSource || Rules->Draft.Contains(PendingPlant.Get()))
        {
            PendingUpgrade.Reset();
            return;
        }
        const auto Options=Rules->GetUpgradeTargets(UpgradeSource);
        if(Options.IsValidIndex(Key-2100))PendingUpgrade=Options[Key-2100];
        if(Key==184 && Rules->GetGold()>=Rules->GetUpgradeCost(UpgradeSource,PendingUpgrade))
        {
            const int Index=Options.IndexOfByKey(PendingUpgrade);
            PendingUpgrade.Reset();
            if(Index!=INDEX_NONE)ApplyUpgrade(Index);
        }
        return;
    }
    if(PendingRecipe!=INDEX_NONE)
    {
        if(Key==185){PendingRecipe=INDEX_NONE;return;}
        if(Key!=184)return;
        ViewedRecipe=PendingRecipe;
        PendingRecipe=INDEX_NONE;
        if(!PendingPlant.IsValid() || PendingPlant!=SelectedWorldTower ||
           !Rules->MatchingRecipes(PendingPlant.Get()).Contains(ViewedRecipe))return;
        Key=9;
    }
    else if(Key==9 && SelectedWorldTower.IsValid() && !Rules->Draft.Contains(SelectedWorldTower.Get()))
    {
        if(Rules->MatchingRecipes(SelectedWorldTower.Get()).Contains(ViewedRecipe))
        {
            PendingPlant=SelectedWorldTower;
            PendingRecipe=ViewedRecipe;
        }
        return;
    }
    if(InventoryOpen && Key==187 && PreviewRecipe>=0)
    {
        if(!PinnedRecipes.RemoveSingle(PreviewRecipe) && PinnedRecipes.Num()<MaxPins)
            PinnedRecipes.Add(PreviewRecipe);
        return;
    }
    if(InventoryOpen && Key>=2200 && RecipeSites.IsValidIndex(Key-2200))
    {
        auto* Site=RecipeSites[Key-2200].Get();
        if(!Site || Rules->Draft.Contains(Site))return;
        const auto Matches=Rules->MatchingRecipes(Site);
        const int Index=Matches.IndexOfByKey(SiteRecipe);
        if(Index==INDEX_NONE)return;
        InventoryOpen=false;
        SelectedRock.Reset();SelectedEnemy.Reset();TouchDetails.Reset();
        bSteer=bBuilding=bRelocating=bTargeting=bRemove=false;
        SelectedWorldTower=Site;
        RecipePage=Index;
        ViewedRecipe=SiteRecipe;
        FocusSeed();
        return;
    }
    if(Key==96)
    {
        if(Rules->CanBeginDefense() && !InventoryOpen && !ShopOpen && !GetWorld()->IsPaused())
        {
            InventoryOpen=false;
            Rules->BeginDefense();
        }
        return;
    }
    if(!bTouchMode && ((Key>=10 && Key<=14) || (Key>=200 && Key<1000))) RecipePage=0;
    if(!bTouchMode && Key>0){FlashCommand=Key;FlashUntil=FPlatformTime::Seconds()+.16;}
    if(bTouchMode || Key==2 || Key==25 || Key==78 || Key==75 || ShopOpen || (Key>=80 && Key<=95) || Key==66 || Key==72 || Key>=1000)
    {
        if(Key==77){bRelocating=bTargeting=SwapOpen=false;FeedbackUntil=0;return;}
        if((Key==75 || Key==78) && !Rules->IsGameOver())
        {
            BoostPanel=Key==78 && Rules->GetQualityLevel()==8;
            InventoryOpen=false;
            
            ShopOpen=!ShopOpen;
            SignTappedAt=Key==75 && ShopOpen?FPlatformTime::Seconds():-100.;
            ShopNoteUntil=0;
            return;
        }
        if(ShopOpen || Key==2 || Key==25)
        {
            if(Key==76)
            {
                ShopOpen=false;
                BoostPanel=false;
                return;
            }
            const int Gold=Rules->GetGold();
            if(Key==2) Rules->UpgradeGemQuality();
            else if(Key==3) Rules->UpgradeExtraChance();
            else if(Key==25)
            {
                if(Gold<10 || Rules->GetLives()>=50)return;
                Rules->BuyLife();
            }
            else if(Key==29) Rules->ArmChance();
            else if(Key==27 || Key==28){Rules->CycleChance(Key==27?-1:1);ShopNoteUntil=0;return;}
            else return;
            ShopSuccess=Gold>Rules->GetGold();
            if(Key==2 && ShopSuccess)OddsChangedAt=FPlatformTime::Seconds();
            // Only show a failed boost purchase inline inside its open panel.
            ShopNoteUntil=0;
            if(BoostPanel && ShopOpen && !ShopSuccess && (Key==3 || Key==29))
            {
                ShopNote=Rules->GetLastActionMessage();
                ShopNoteUntil=GetWorld()->GetTimeSeconds()+2.4;
            }
            if(ShopSuccess) if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->GardenSound(Key==2?TEXT("GardenFlourish"):Key==3 || Key==29?TEXT("SeedPouch"):TEXT("Purse"));
            return;
        }
        if(Key>=10 && Key<=14) ResetPlan();
        if(InventoryOpen && Key>=80 && Key<=95){GoalPage=GoalPage==Key?0:Key;return;}
        if(Key==66) GoalPage=0;
        if(Key==72){RecipePage=RecipePage+1;TouchHintUntil=0;return;}
        if(Key==4)
        {
            CancelOrders();
            SelectedWorldTower.Reset();SelectedRock.Reset();SelectedEnemy.Reset();
            bRelocating=bTargeting=SwapOpen=InventoryOpen=false;
            bRemove=true;
            return;
        }
        if(Key==64 || Key==5 || (Key>=200 && Key<1000) || (Key>=10 && Key<=14)) RecipePage=0;
        TouchHintUntil=0;
        if(Key==68)
        {
            if(TouchDetails==SelectedWorldTower) TouchDetails.Reset();
            else TouchDetails=SelectedWorldTower;
            return;
        }
        TouchDetails.Reset();
        if(Key>=1000)
        {
            const int Index=Key-1000;
            if(IngredientLabels.IsValidIndex(Index))
            {
                HintTower=SelectedWorldTower;
                TouchHint=IngredientLabels[Index];
                TouchHintUntil=GetWorld()->GetTimeSeconds()+4;
            }
            return;
        }
    }
    if(Key==67){TouchCancel();return;}
    if(Key==64){ToggleInventory();return;}
    if(InventoryOpen && (Key==65 || Key==66)){GoalPage=0;InventoryPage=FMath::Max(0,InventoryPage+(Key==65?-1:1));return;}
    if((Key>=160 && Key<=170) || (Key>=180 && Key<=183) || (Key>=190 && Key<=196))
    {
        if(auto* Guide=Cast<ASeedSporeDefenseHUD>(GetHUD());Guide && Guide->GuideOpen)Guide->GuideCommand(Key);
        return;
    }
    if(Key>=100 && Key<200)
    {
        ViewedRecipe=Key-100;
        return;
    }
    if(Key>=200)
    {
        const int Index=Key-200;
        if(InventorySlots.IsValidIndex(Index) && InventorySlots[Index].IsValid())
        {
            SelectedRock.Reset();SelectedEnemy.Reset();
            SelectedWorldTower=InventorySlots[Index];
            GardenInspect=true;RecipeOffset=0;
            GoalPage=0;
            // Inspect in place. Keep the same Garden page and any active planting order.
            TouchDetails.Reset();
            ViewedRecipe=INDEX_NONE; UpgradeBranch=0;
            bSteer=bTargeting=bRelocating=SwapOpen=MineOpen=bBuilding=bRemove=false;
        }
        return;
    }
    if(Key>0 && Key!=60) SelectedEnemy.Reset();
    if(Key==63){ SiteErrorUntil=0;bRelocating=!bRelocating; bTargeting=SwapOpen=bBuilding=bRemove=false; FeedbackUntil=0;return; }
    if(Key!=60 && Key>0) bRelocating=false;
    if(Key==60){Rules->CycleSpeed();return;}
    if(Key==61)
    {
        if(SelectedRock.IsValid())OrderRock(SelectedRock->GetActorLocation());
        SelectedRock.Reset();
        return;
    }
    if(Key==62 && SelectedWorldTower.IsValid())
    {
        if(SelectedWorldTower->FocusedEnemy()) SelectedWorldTower->FocusEnemy(nullptr);
        else bTargeting=!bTargeting;
        FeedbackUntil=0;
        return;
    }
    if(Key==30)
    {
        auto* Pick=SelectedWorldTower.Get();
        const int Price=Rules->DowngradePrice(Pick);
        if(!Price || Price>Rules->GetGold())return;
        const double Time=FPlatformTime::Seconds();
        if(LowerSeed.Get()!=Pick || Time>=LowerUntil)
        {
            LowerSeed=Pick;LowerUntil=Time+3.5;
            return;
        }
        LowerSeed.Reset();
        if(Rules->DowngradeSeed(Pick))
        {
            TouchDetails.Reset();
            RecipePage=0;ViewedRecipe=INDEX_NONE;FeedbackUntil=0;
            FlourishWorld=Pick->GetActorLocation();
            FlourishAt=GetWorld()->GetTimeSeconds();
            MergeOrigins.Reset();
        }
        return;
    }
    if(Key==5 || Key==4 || Key==9 || Key==17) {SelectedRock.Reset();bTargeting=false;FeedbackUntil=0;}
    if(Key>=31)
    {
        if(auto* HUDPanel=Cast<ASeedSporeDefenseHUD>(GetHUD()))
        {
            HUDPanel->GuideCommand(Key);
            if(Key==31 || Key==36)
            {
                bSteer=false;
                UGameplayStatics::SetGamePaused(this,HUDPanel->GuideOpen);
            }
        }
        return;
    }
    if(Key>=10 && Key<=14)
    {
        bBuilding=false;
        SelectTowerSlot(Key-10);
        if(Rules->bSchool && Rules->GetCurrentWave()==4 && Key==10)CancelCameraEase();
        TouchDetails=SelectedWorldTower;
        return;
    }
    const bool Reward=SelectedWorldTower.IsValid() && (Key==6 || Key==7 || Key==8 || Key==9 || Key==17);
    auto BeforeTower=SelectedWorldTower;
    const FString OldId=Reward?BeforeTower->GetTowerId():FString();
    const bool WasChoosing=Reward && Rules->InBuildPhase();
    if(Reward && Key==9 && BeginFusion(Rules,0))return;
    switch(Key)
    {
        case 1: BuildHere();break;
        case 3: UpgradeExtraChance();break;
        case 4: bBuilding=false;bRemove=true;break;
        case 5: SelectedWorldTower.Reset();if(!bTouchMode) Keeper->LookAtPoint(Keeper->GetActorLocation());bBuilding=false;bRemove=false;break;
        case 6: if(!Rules->WaveReady)StartNextWave();break;
        case 7: MergePair();break;
        case 8: MergeFour();break;
        case 9: CraftSelectedRecipe();break;
        case 15: CycleRecipeBackward();break;
        case 16: CycleRecipeForward();break;
        case 17:
            UpgradeSelectedTower();
            break;
        case 20: RestartRun();break;
        case 25: Rules->BuyLife();break;
        case 26: MineOpen=!MineOpen; bBuilding=false;break;
        case 27: Rules->CycleChance(-1);break;
        case 28: Rules->CycleChance(1);break;
        case 29: Rules->ArmChance();if(Rules->ChanceUsed()) MineOpen=false;break;
        case 21: CycleMode();break;
        case 22: CycleDifficulty();break;
        case 23: CycleRoute();break;
        default:break;
    }
    if(Reward && BeforeTower.IsValid() && ((WasChoosing && !Rules->InBuildPhase()) || OldId!=BeforeTower->GetTowerId()))
    {
        FlourishWorld=BeforeTower->GetActorLocation();
        FlourishAt=GetWorld()->GetTimeSeconds();
        RecipePage=0;
        TouchDetails.Reset();
        MergeOrigins.Reset();
    }
}

void ASeedSporeDefenseController::PlaceSelectedTower()
{
    bSteer=false;
    FVector2D Mouse;
    if(!PointerAt(Mouse)) return;
    if(auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD()))
    {
        const int32 Key=Panel->CommandAt(Mouse);
        if(Key!=0){ ClickCommand(Key,Mouse);return; }
        if(Front!=EFront::Playing || InventoryOpen)return;
    }
    auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    auto* Keeper=Cast<ASeedSporeDefensePawn>(GetPawn());
    FVector Cursor;
    if(Scene!=EScene::None && Scene!=EScene::Inspect)return;
    if(!Mode || !Keeper || !GetCursorGround(Cursor)) return;
    if(auto* H=Cast<ASeedSporeDefenseHUD>(GetHUD());H && H->Visiting)
    {
        H->VisitorGoal=Mode->GardenBounds.GetClosestPointTo(Cursor);
        return;
    }

    if(Mode->IsGameOver())
    {
        if(Mode->bSchool)return;
        SelectedEnemy.Reset();
        PickDefense(Mouse);
        if(!SelectedWorldTower.IsValid() && !SelectedRock.IsValid())SelectedEnemy=EnemyAt(Mouse);
        return;
    }
    if(bTouchMode)
    {
        if(ShopOpen){ShopOpen=false;return;}
        TapAt=GetWorld()->GetTimeSeconds();
        TapWorld=Cursor;
        TouchDetails.Reset();TouchHintUntil=0;RecipePage=0;InventoryOpen=false;
    }
    if(bRelocating)
    {
        SiteErrorUntil=0;
        if(!Orders.Contains(SeedSporeBoard::Snap(Cursor)) && Mode->MovePlant(SelectedWorldTower.Get(),Cursor,PreviewProblem,true))
        {
            bRelocating=false;
            FeedbackUntil=0;
        }
        else
        {
            BadSite=SeedSporeBoard::Snap(Cursor);
            SiteError=PreviewProblem.IsEmpty()?FString(TEXT("Choose a free tile.")):PreviewProblem;
            SiteErrorUntil=GetWorld()->GetTimeSeconds()+1.8;
            FeedbackUntil=0;
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("BlockedPlot"));
            return;
        }
        return;
    }
    if(bTargeting && SelectedWorldTower.IsValid()) {OrderAttack();return;}
    bTargeting=false;FeedbackUntil=0;
    if(SwapOpen){Mode->Swap(SelectedWorldTower.Get(),Cursor);SwapOpen=false;return;}
    MineOpen=false;
    if(bRemove)
    {
        if(bTouchMode) OrderRock(Cursor);
        else {OrderRock(SeedSporeBoard::Snap(Cursor));bRemove=false;}
        return;
    }
    if(bBuilding)
    {
        FVector Site=SeedSporeBoard::Snap(Cursor);
        if(Orders.IsEmpty() && PickOccupiedTile(Site))
        {
            bBuilding=false;SelectedEnemy.Reset();
            UpgradeBranch=0;ViewedRecipe=INDEX_NONE;RecipePage=0;
            if(!CallSeed(SelectedWorldTower.Get()))
                if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("Choose"));
            return;
        }
        if(bTouchMode)
        {
            MarkSite(Site);return;
        }
        if(Orders.Num()<Mode->GetRollsLeft() && Mode->CanPlaceTower(FString(),Site,PreviewProblem,Orders))
        {
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->GardenSound(TEXT("Tap"));
            if(Orders.IsEmpty())FramePlanting(&Site);
            SiteErrorUntil=0;
            Orders.AddUnique(Site);
            TapAt=GetWorld()->GetTimeSeconds();TapWorld=Site;
        }
        else if(!PreviewProblem.IsEmpty())
        {
            BadSite=Site;
            SiteError=PreviewProblem;
            SiteErrorUntil=GetWorld()->GetTimeSeconds()+1.8;
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("BlockedPlot"));
        }
        return;
    }
    SelectedEnemy.Reset();
    RecipePage=0;
    PickDefense(Mouse);
    if(!SelectedWorldTower.IsValid() && !SelectedRock.IsValid())
    {
        SelectedEnemy=EnemyAt(Mouse);
        if(SelectedEnemy.IsValid()){return;}
    }
    if(SelectedWorldTower.IsValid() || SelectedRock.IsValid())
    {
        if(!CallSeed(SelectedWorldTower.Get()))
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->GardenSound(TEXT("Choose"));
        return;
    }
    if(Orders.IsEmpty() && !RockOrder.IsValid())Keeper->RunTo(Cursor);
}

bool ASeedSporeDefenseController::PickOccupiedTile(FVector Tile)
{
    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
        if(SeedSporeBoard::Snap(It->GetActorLocation())==Tile)
        {
            SelectedRock.Reset();SelectedWorldTower=*It;FocusSeed();
            return true;
        }
    if(const auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
        for(auto R:Mode->Rocks)if(R.IsValid() && SeedSporeBoard::Snap(R->GetActorLocation())==Tile)
        {
            SelectedRock=R;SelectedWorldTower.Reset();
            return true;
        }
    return false;
}

void ASeedSporeDefenseController::PickDefense(FVector2D Mouse)
{
    SelectedWorldTower.Reset();
    SelectedRock.Reset();
    UpgradeBranch=0;
    ViewedRecipe=INDEX_NONE;
    // Resolve the grid before testing crowns. An overhanging leaf should
    // never steal a tap on a neighbour's bed, even at the corners.
    FVector GroundPoint;
    if(ScreenGround(Mouse,GroundPoint) && PickOccupiedTile(SeedSporeBoard::Snap(GroundPoint)))return;
    double Best=73;
    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
    {
        const FVector Foot=It->GetActorLocation();
        // Project the actual crown height along the camera ray so zoom and size
        // changes do not leave a dead area above a tall plant.
        FVector2D Lower,Upper,Across;
        if(!ProjectWorldLocationToScreen(Foot,Lower,true) ||
           !ProjectWorldLocationToScreen(Foot+FVector(0,0,It->CrownHeight()*.82),Upper,true) ||
           !ProjectWorldLocationToScreen(Foot+FVector(64,0,0),Across,true))continue;
        const FVector2D Axis=Upper-Lower;
        const double T=FMath::Clamp(FVector2D::DotProduct(Mouse-Lower,Axis)/FMath::Max(.001,Axis.SizeSquared()),0.,1.);
        const double PerCm=FVector2D::Distance(Lower,Across)/64.;
        const double Radius=FMath::Lerp(57.,FMath::Max(57.,double(It->CrownWidth())*.51),T);
        const double Dist=FVector2D::Distance(Mouse,Lower+Axis*T)/FMath::Max(.001,PerCm*Radius);
        const double Score=Dist*58+FMath::Abs(T-.64)*14;
        if(Dist<=1.06 && Score<Best){SelectedWorldTower=*It;Best=Score;}
    }
    FocusSeed();
}

#if !UE_BUILD_SHIPPING
#include "SeedSporeCapture.inl"
// Opt in standalone visual check. No editor assets or player saves are changed.
void ASeedSporeDefenseController::CheckGarden(float DeltaSeconds)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenHistoryCheck")))return;
    auto* M=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if(!M || M->GetActiveRoute().IsEmpty()) return;
    CaptureTime+=DeltaSeconds;
#if WITH_EDITOR
#include "SeedSporeSanctuaryPreview.inl"
#include "SeedSporeKeeperCheck.inl"
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenNetworkCheck")))
    {
        static int RecipeNo=0;
        static bool Started=false;
        static const TCHAR* const Pairs[][3]={{TEXT("n000"),TEXT("n002"),TEXT("n003")},
            {TEXT("n009"),TEXT("n008"),TEXT("n00A")},{TEXT("n00C"),TEXT("n00E"),TEXT("n00F")},
            {TEXT("n001"),TEXT("n004"),TEXT("n005")}};
        if(RecipeNo>=UE_ARRAY_COUNT(Pairs) || CaptureTime<.68f)return;
        if(Fusing())
        {
            if(RecipeNo==0 && FusionTime>1.57f && FusionTime<1.70f)
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide/SporeLink.png")),true,false);
            if(RecipeNo==0 && RevealTime>1.05f && RevealTime<1.14f)
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide/SporeResult.png")),true,false);
            return;
        }
        if(Started)
        {
            if(ReturnTime>=0)return;
            if(!SelectedWorldTower.IsValid() || SelectedWorldTower->GetTowerId()!=Pairs[RecipeNo][2] ||
                FMath::Abs(CastChecked<ASeedSporeDefensePawn>(GetPawn())->GetViewWidth()-ReturnWidth)>2.f)
                {UE_LOG(LogTemp,Error,TEXT("Spore network result or camera failed"));}
            else UE_LOG(LogTemp,Display,TEXT("Verified spore network %s"),Pairs[RecipeNo][2]);
            Started=false;
            if(++RecipeNo==UE_ARRAY_COUNT(Pairs)){FPlatformMisc::RequestExit(false);return;}
        }
        for(int I=0;I<2;++I)
        {
            const auto At=SeedSporeBoard::Snap(M->GetActiveRoute()[1]+FVector(3+I*5,2+2*RecipeNo,0)*SeedSporeBoard::Cell);
            auto* Plant=GetWorld()->SpawnActor<ASeedSporeTower>(At,FRotator::ZeroRotator);
            if(!Plant || !M->SetReviewPlant(Plant,Pairs[RecipeNo][I])){UE_LOG(LogTemp,Error,TEXT("Spore setup"));FPlatformMisc::RequestExit(false);return;}
            if(!I)SelectedWorldTower=Plant;
        }
        auto Matches=M->MatchingRecipes(SelectedWorldTower.Get());
        ViewedRecipe=Matches.IsEmpty()?INDEX_NONE:Matches[0];
        Started=BeginFusion(M,0);
        if(!Started || !FusionNetwork){UE_LOG(LogTemp,Error,TEXT("Spore network missing"));FPlatformMisc::RequestExit(false);}
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenPlantCameraCheck")))
    {
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        static int Phase=0;
        static double Since=0;
        const double U=SeedSporeBoard::Cell;
        const auto Site=GroveLesson::Site(M,1,2);
        if(CaptureTime>85 || M->IsGameOver())
        {
            UE_LOG(LogTemp,Error,TEXT("Plant camera check stopped at %d"),Phase);
            FPlatformMisc::RequestExit(false);
        }
        else if(!Phase && CaptureTime>.8)
        {
            M->QuickGuide=false;
            for(int I=0;I<5;++I)M->TryPlaceTower({},GroveLesson::Site(M,0,I));
            if(M->Draft.Num()!=5){UE_LOG(LogTemp,Error,TEXT("No test roll"));FPlatformMisc::RequestExit(false);return;}
            M->Keep(M->Draft[3].Get());
            M->BeginDefense();
            M->CombatSpeed=8;
            Phase=1;
        }
        else if(Phase==1 && !M->InBuildPhase() && CaptureTime>2.7)
        {
            Cam->LookAtPoint(Cam->GetActorLocation()+FVector(6,3,0)*U);
            Phase=2;
        }
        else if(Phase==2 && M->InBuildPhase() && ReturnTime<0)
        {
            const double Width=Cam->GetViewWidth()/U;
            if(Width<17.95 || Width>21.0 || FVector::Dist2D(Cam->GetFocus()+FVector(0,.042*Cam->GetViewWidth()+.48*U,0),Cam->GetActorLocation())>10)
                UE_LOG(LogTemp,Error,TEXT("Wave end missed gardener, width %.2f"),Width);
            UE_LOG(LogTemp,Display,TEXT("Wave-end planting width %.2f tiles"),Width);
            bBuilding=true;
            MarkSite(Site);
            Phase=3;
        }
        else if(Phase==3 && !Orders.IsEmpty() && PlantTime>0.f)
        {
            static bool Captured=false;
            if(!Captured)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide/VineOrder.png")),true,false);
            Captured=true;
        }
        else if(Phase==3 && Orders.IsEmpty() && ReturnTime<0)
        {
            if(M->GetRollsLeft()!=4 || FVector::Dist2D(Cam->GetFocus()+FVector(0,.042*Cam->GetViewWidth()+.16*U,0),Site)>10)
                UE_LOG(LogTemp,Error,TEXT("Camera missed first planting"));
            MarkSite(GroveLesson::Site(M,1,0));
            Since=CaptureTime;
            Phase=4;
        }
        else if(Phase==4 && CaptureTime-Since>.10)
        {
            ZoomIn();
            Since=CaptureTime;
            Phase=5;
        }
        else if(Phase==5 && Orders.IsEmpty() && CaptureTime-Since>1.)
        {
            if(M->GetRollsLeft()!=3 || ReturnTime>=0 || FVector::Dist2D(Cam->GetFocus(),GroveLesson::Site(M,1,0))<U)
                UE_LOG(LogTemp,Error,TEXT("Manual zoom did not interrupt follow"));
            UE_LOG(LogTemp,Display,TEXT("Verified normal planting camera and manual override"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
#endif
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenPan")))
    {
        auto* PawnView=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        const auto Here=PawnView->GetActorLocation();
        const auto Start=PawnView->GetFocus();
        ClickCommand(1,FVector2D::ZeroVector);
        const FVector RightEdge=EdgeDirection({1919,540},1920,1080);
        for(int I=0;I<50;++I) PawnView->PanCamera(RightEdge,.016f);
        const auto Scrolled=PawnView->GetFocus();
        const bool Independent=Scrolled.X>Start.X+500 && Here==PawnView->GetActorLocation() && bBuilding;
        PawnView->MoveTo(Here+FVector(0,640,0));
        for(int I=0;I<60;++I) PawnView->MoveKeeper(.016f);
        const bool Stayed=Scrolled==PawnView->GetFocus() && FVector::Dist2D(Here,PawnView->GetActorLocation())>400;
        CenterOnKeeper();
        const bool Centered=FVector::Dist2D(PawnView->GetFocus(),PawnView->GetActorLocation())<.1 && bBuilding;
        const bool Edges=RightEdge.X>0 && EdgeDirection({0,540},1920,1080).X<0 &&
            EdgeDirection({960,0},1920,1080).Y<0 && EdgeDirection({960,1079},1920,1080).Y>0 &&
            EdgeDirection({960,540},1920,1080).IsZero();
        UE_LOG(LogTemp,Display,TEXT("GardenCheck camera edges=%d independent=%d stayed=%d centered=%d"),Edges,Independent,Stayed,Centered);
        FPlatformMisc::RequestExit(false);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenMix")))
    {
        if(CaptureStage==0 && !GardenVideo::Mix) GardenVideo::Record(GetWorld(),99);
        if(CaptureStage==72 && CaptureTime>.3f)
        {
            GardenVideo::Finish(GetWorld());
            FPlatformMisc::RequestExit(false);
            return;
        }
    }
    const bool Film=FParse::Param(FCommandLine::Get(),TEXT("GardenFilm"));
    auto Shot=[&](const TCHAR* Name)
    {
        FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/(FString(Name)+TEXT(".png")));
        if(!Film)FScreenshotRequest::RequestScreenshot(File,true,false);
        UE_LOG(LogTemp,Display,TEXT("GardenCheck %s draft=%d rocks=%d path=%d wave=%d active=%d lives=%d gold=%d"),Name,M->Draft.Num(),M->Rocks.Num(),M->Ground.Num(),M->GetCurrentWave(),M->GetActiveCreepCount(),M->GetLives(),M->GetGold());
        CaptureTime=0;
        ++CaptureStage;
    };
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenRollCheck")))
    {
        if(CaptureTime<(CaptureStage==1?2.5f:.85f))return;
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        if(!CaptureStage)
        {
            const auto Base=SeedSporeBoard::Snap(M->GetActiveRoute()[0]);
            const TCHAR* Choices[]={TEXT("h00H"),TEXT("h009"),TEXT("h005"),TEXT("h004"),TEXT("h00C")};
            for(int I=0;I<5;++I)
            {
                if(!M->TryPlaceTower({},Base+FVector(10+I,6,0)*SeedSporeBoard::Cell) ||
                    !M->SetReviewPlant(M->Draft.Last().Get(),Choices[I]))
                {UE_LOG(LogTemp,Error,TEXT("Marker check site %d failed"),I);FPlatformMisc::RequestExit(false);return;}
            }
            SelectedWorldTower.Reset();
            CancelCameraEase();
            Cam->Zoom(11.*SeedSporeBoard::Cell/Cam->GetViewWidth());
            Cam->LookAtPoint(Base+FVector(12,5,0)*SeedSporeBoard::Cell);
            CaptureStage=1; CaptureTime=0;
        }
        else if(CaptureStage==1)Shot(TEXT("RollHints"));
        else if(CaptureStage==2)
        {
            SelectTowerSlot(0);
            CaptureStage=3;CaptureTime=0;
        }
        else if(CaptureStage==3)Shot(TEXT("RollArrow"));
        else if(CaptureStage==4)
        {
            M->SetReviewPlant(M->Draft[4].Get(),TEXT("h00H"));
            SelectedWorldTower.Reset();
            Cam->Zoom(1.36f);
            Cam->LookAtPoint(M->Draft[2]->GetActorLocation()-FVector(0,SeedSporeBoard::Cell,0));
            CaptureStage=5;CaptureTime=0;
        }
        else if(CaptureStage==5)Shot(TEXT("RollPair"));
        else if(CaptureStage==6)
        {
            const TCHAR* Combo[]={TEXT("h008"),TEXT("h03T"),TEXT("h005"),TEXT("h003"),TEXT("h002")};
            for(int I=0;I<5;++I)M->SetReviewPlant(M->Draft[I].Get(),Combo[I]);
            ++CaptureStage;CaptureTime=0;
        }
        else if(CaptureStage==7 && CaptureTime>2.6f)Shot(TEXT("RollSpecial"));
        else if(CaptureStage==7)return;
        else if(CaptureStage==8)
        {
            M->Draft.Reset();
            ++CaptureStage;CaptureTime=0;
        }
        else if(CaptureStage==9)Shot(TEXT("RollKept"));
        else FPlatformMisc::RequestExit(false);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenGraduation")))
    {
        const bool Welcome=FParse::Param(FCommandLine::Get(),TEXT("GardenWelcome"));
        static FDelegateHandle Listener;
        static TUniquePtr<FArchive> File;
        static int Count=0;
        if(!CaptureStage && CaptureTime>.8f)
        {
            M->PreviewMaze();
            CaptureStage=1;CaptureTime=0;
        }
        if(CaptureStage)
        {
            auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
            const double Phase=2.*PI*Count/240.;
            Cam->Zoom((Welcome?SeedSporeBoard::MaxViewWidth:40.5*SeedSporeBoard::Cell)/Cam->GetViewWidth());
            const FVector Centre=Welcome?FVector(10.8-4.75*cos(Phase),11.+2.2*sin(Phase),0):FVector(4.5,4.75,0);
            Cam->LookAtPoint(M->GetActiveRoute()[1]+Centre*SeedSporeBoard::Cell);
        }
        if(CaptureStage==1 && CaptureTime>1.3f)
        {
            UE_LOG(LogTemp,Display,TEXT("FilmStart %.6f"),GetWorld()->GetTimeSeconds());
            File.Reset(IFileManager::Get().CreateFileWriter(*(FPaths::ProjectSavedDir()/(Welcome?TEXT("Welcome.frames"):TEXT("Graduation.frames")))));
            Listener=UGameViewportClient::OnScreenshotCaptured().AddLambda([](int32 W,int32 H,const TArray<FColor>& Pixels){
                TArray64<uint8> JPG;
                if(W!=1024 || H!=576 || !FImageUtils::CompressImage(JPG,TEXT("jpg"),FImageView(Pixels.GetData(),W,H),73))
                {UE_LOG(LogTemp,Error,TEXT("Invalid graduation frame %d %d"),W,H);FPlatformMisc::RequestExit(false);return;}
                int32 Size=JPG.Num();
                *File << Size;File->Serialize(JPG.GetData(),Size);
                ++Count;
            });
            CaptureStage=2;
        }
        if(Count>=240)
        {
            UGameViewportClient::OnScreenshotCaptured().Remove(Listener);
            File.Reset();
            UE_LOG(LogTemp,Display,TEXT("Graduation frames=%d time=%.2fs"),Count,CaptureTime);
            FPlatformMisc::RequestExit(false);
        }
        else if(CaptureStage==2)FScreenshotRequest::RequestScreenshot(false);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenScaleReview")))
    {
        // Six seed grades across, followed by plants in upgrade order and walkable spores.
        if(CaptureStage==0 && CaptureTime>.7f)
        {
            auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
            const FVector Corner=SeedSporeBoard::Snap(M->GetActiveRoute()[0])+FVector(10,5,0)*SeedSporeBoard::Cell;
            Cam->Zoom(14.f*SeedSporeBoard::Cell/Cam->GetViewWidth());
            Cam->LookAtPoint(Corner+FVector(5.5,2.85,0)*SeedSporeBoard::Cell);
            GetHUD()->bShowHUD=false;
            auto* Data=M->GetReferenceData();
            auto Ids=Data->GetTowerIds();
            static const TMap<FString,int32> Stages={
#include "SeedSporeBloomTiers.inl"
            };
            auto Order=[&](const FString& Id)
            {
                const auto* Row=Data->FindTowerRecord(Id);
                const auto Family=Row->GetStringField(TEXT("family"));
                if(!Family.IsEmpty())return FString::Printf(TEXT("0%s%d"),*Family,SeedSporeGrades::Keys.IndexOfByKey(Row->GetStringField(TEXT("grade"))));
                return FString::Printf(TEXT("%d%02d%s"),Data->IsSporeRecord(*Row)?2:1,Stages.FindRef(Id),*Id);
            };
            Ids.Sort([&](const FString& A,const FString& B){return Order(A)<Order(B);});
            for(int I=0;I<Ids.Num();++I)
            {
                const int Index=I+(I>=107?1:0);
                const auto At=Corner+FVector(Index%12,(Index/12)*(FParse::Param(FCommandLine::Get(),TEXT("GardenCatalogue"))?1.80:1.),0)*SeedSporeBoard::Cell;
                auto* Plant=GetWorld()->SpawnActor<ASeedSporeTower>(At,FRotator::ZeroRotator);
                if(!Plant || !M->SetReviewPlant(Plant,Ids[I])){UE_LOG(LogTemp,Error,TEXT("Missing crown %s"),*Ids[I]);}
                else UE_LOG(LogTemp,Display,TEXT("GroveFit %d %s %.3f %.3f"),Index,*Ids[I],Plant->CrownWidth()/SeedSporeBoard::Cell,Plant->CrownHeight()/SeedSporeBoard::Cell);
            }
            CaptureTime=0;
            CaptureStage=1;
        }
        else if(CaptureStage==1 && CaptureTime>1.5f)Shot(TEXT("GrowthTop"));
        else if(CaptureStage==2 && CaptureTime>.4f)
        {
            auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
            Cam->LookAtPoint(Cam->GetFocus()+FVector(0,FParse::Param(FCommandLine::Get(),TEXT("GardenCatalogue"))?9.:3.6,0)*SeedSporeBoard::Cell);
            CaptureTime=0;
            CaptureStage=3;
        }
        else if(CaptureStage==3 && CaptureTime>.55f)Shot(TEXT("GrowthBottom"));
        else if(CaptureStage==4 && CaptureTime>.45f)FPlatformMisc::RequestExit(false);
        return;
    }
    // Inspect every recipe's reveal without playing through a full match for each one.
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenWaterCheck")))
    {
        static int AfterGold=0;
        static FString Target;
        if(CaptureStage==0)
        {
            const auto Site=SeedSporeBoard::Snap(M->GetActiveRoute()[0])+FVector(10,6,0)*SeedSporeBoard::Cell;
            auto* Plant=GetWorld()->SpawnActor<ASeedSporeTower>(Site,FRotator::ZeroRotator);
            const FString Id=TEXT("h02U");
            if(!Plant || !M->SetReviewPlant(Plant,Id) || M->GetUpgradeTargets(Id).IsEmpty())
            {UE_LOG(LogTemp,Error,TEXT("Upgrade test bed missing"));FPlatformMisc::RequestExit(false);return;}
            M->AwardCombatGold(8000);
            Target=M->GetUpgradeTargets(Id)[0];
            AfterGold=M->GetGold()-M->GetUpgradeCost(Id,Target);
            SelectedWorldTower=Plant;
            ClickCommand(17,{});
            ClickCommand(184,{});
            if(!Fusing()){UE_LOG(LogTemp,Error,TEXT("No upgrade show"));FPlatformMisc::RequestExit(false);}
            ++CaptureStage;
        }
        else if(Fusing())
        {
            const float Marks[]={1.37f,2.32f,2.98f};
            if(CaptureStage<=3 && FusionTime>=Marks[CaptureStage-1])
            {
                const auto File=FString::Printf(TEXT("Water%d.png"),CaptureStage++);
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/File),true,false);
            }
        }
        else if(ReturnTime<0)
        {
            if(CaptureStage!=4 || M->GetGold()!=AfterGold || !SelectedWorldTower.IsValid() || SelectedWorldTower->GetTowerId()!=Target)
                {UE_LOG(LogTemp,Error,TEXT("Upgrade verification failed"));}
            else UE_LOG(LogTemp,Display,TEXT("Water reveal verified %s gold=%d"),*Target,AfterGold);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenFlourishCheck")))
    {
        auto* Data=M->GetReferenceData();
        if(CaptureTime<.55f)return;
        if(CaptureStage>=Data->GetRecipeCount())
        {
            UE_LOG(LogTemp,Display,TEXT("Checked %d recipe reveals"),CaptureStage);
            FPlatformMisc::RequestExit(false);
            return;
        }
        if(!Fusing())
        {
            auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
            const auto Site=SeedSporeBoard::Snap(M->GetActiveRoute()[0])+FVector(10,6,0)*SeedSporeBoard::Cell;
            auto* Plant=GetWorld()->SpawnActor<ASeedSporeTower>(Site,FRotator::ZeroRotator);
            const auto Id=Data->GetRecipeRecord(CaptureStage)->GetStringField(TEXT("id"));
            if(!Plant || !M->SetReviewPlant(Plant,Id) || !SeedFusion::Signature(Id))
            {
                UE_LOG(LogTemp,Error,TEXT("No reveal for %s"),*Id);
                FPlatformMisc::RequestExit(false);
                return;
            }
            static const TMap<FString,int32> Stages={
#include "SeedSporeBloomTiers.inl"
            };
            PrepareFusionMeshes(Cam);
            SeedFusion::BindSignature(FusionMeshes,Id);
            RewardName=Plant->GetBotanicalDisplayName();
            RewardSite=Site;KeeperHome=Cam->GetActorLocation();
            FusionStrength=Stages.FindRef(Id);FusionRecipe=CaptureStage;
            FusionPower=FMath::Clamp(FusionStrength+1,1,5);
            FusionStyle=int(SeedFusion::Signature(Id)->Kind);
            FusionSeeds.Add(Plant);FusionTime=5;RevealTime=.68f;
            ReturnWidth=Cam->GetViewWidth();
        }
        else if(RevealTime>1.56f)
        {
            auto* Plant=FusionSeeds[0].Get();
            for(int I=SeedFusion::MainFX;I<=SeedFusion::AccentFX;++I)
                if(!FusionMeshes[I]->IsVisible() || !FusionMeshes[I]->GetInstanceCount())
                    UE_LOG(LogTemp,Error,TEXT("Empty reveal batch %s %d"),*Plant->GetTowerId(),I);
            const FString File=FString::Printf(TEXT("Reveal_%s.png"),*Plant->GetTowerId());
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/File),true,false);
            ++CaptureStage;
            CaptureTime=-.55f;
            Plant->SetLifeSpan(1.04f);
        }
        return;
    }
    int32 FuseCount=0;
    if(FParse::Value(FCommandLine::Get(),TEXT("GardenFuseCount="),FuseCount) && (FuseCount==2 || FuseCount==4))
    {
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        static FString Expected;
        const bool MossCheck=FParse::Param(FCommandLine::Get(),TEXT("GardenMossCheck"));
        const bool AncientCheck=FParse::Param(FCommandLine::Get(),TEXT("GardenAncientCheck"));
        if(Fusing())
        {
            if(AncientCheck && MergeShow!=EMergeShow::Ancient)
                UE_LOG(LogTemp,Error,TEXT("Missing Ancient variant"));
            if(AncientCheck || MossCheck)
            {
                static int Pose=0;
                const float Moments[]={.76f,1.06f,4.29f,6.14f};
                if(Pose<UE_ARRAY_COUNT(Moments) && FusionTime>(MossCheck?(1.35f+.19f*Pose):Moments[Pose]))
                {
                    const FString File=FString::Printf(TEXT("%s%d.png"),MossCheck?TEXT("WatermossKick"):TEXT("AncientCast"),Pose++);
                    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/File),true,false);
                }
            }
            return;
        }
        if(CaptureTime<.62f)return;
        const FVector Base=SeedSporeBoard::Snap(M->GetActiveRoute()[0]);
        if(CaptureStage==0)
        {
            for(int I=0;I<5;++I)
            {
                if(!M->TryPlaceTower({},Base+FVector(10+I,6,0)*SeedSporeBoard::Cell))
                {UE_LOG(LogTemp,Error,TEXT("Fusion site unavailable"));FPlatformMisc::RequestExit(false);return;}
                M->SetReviewPlant(M->Draft.Last().Get(),I<FuseCount?(AncientCheck?TEXT("h03V"):MossCheck?TEXT("h03R"):TEXT("h000")):TEXT("h005"));
            }
            SelectTowerSlot(1);
            CaptureTime=0;CaptureStage=1;
        }
        else if(CaptureStage==1)
        {
            if(!M->CanMerge(SelectedWorldTower.Get(),FuseCount,Expected) ||
               FVector::Dist2D(Cam->GetFocus(),CameraTo)>1.)
                UE_LOG(LogTemp,Error,TEXT("Failed to focus merge choice"));
            ClickCommand(FuseCount==2?7:8,{});
            if(!Fusing())UE_LOG(LogTemp,Error,TEXT("Did not start fusion"));
            CaptureTime=0;CaptureStage=2;
        }
        else if(ReturnTime<0)
        {
            if(!M->WaveReady || !SelectedWorldTower.IsValid() || SelectedWorldTower->GetTowerId()!=Expected ||
               !M->Draft.IsEmpty() || FMath::Abs(Cam->GetViewWidth()-ReturnWidth)>1.)
                {UE_LOG(LogTemp,Error,TEXT("Fusion failed to settle"));}
            else UE_LOG(LogTemp,Display,TEXT("Fusion verified count=%d product=%s"),FuseCount,*Expected);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenPickReview")))
    {
        const FVector Gate=SeedSporeBoard::Snap(M->GetActiveRoute()[0]);
        auto Stage=[&](int N){CaptureStage=N;CaptureTime=0;};
        if(CaptureTime<.43f)return;
        if(CaptureStage==0){ClickCommand(64,{});Stage(1);}
        else if(CaptureStage==1){ClickCommand(80,{});Stage(2);}
        else if(CaptureStage==2){ClickCommand(187,{});Stage(3);}
        else if(CaptureStage==3)Shot(TEXT("PinRecipe"));
        else if(CaptureStage==4)
        {
            ClickCommand(64,{});
            TArray<FString> Parts;
            if(FirstPin()>=0)M->GetReferenceData()->GetRecipeRecord(FirstPin())->TryGetStringArrayField(TEXT("required"),Parts);
            const FString Grade=FParse::Param(FCommandLine::Get(),TEXT("GardenMythicPair"))?TEXT("h03V"):TEXT("h03U");
            for(int I=0;I<5;++I)
            {
                if(!M->TryPlaceTower({},Gate+FVector(15+I,5,0)*SeedSporeBoard::Cell))
                {UE_LOG(LogTemp,Error,TEXT("Test site unavailable"));FPlatformMisc::RequestExit(false);return;}
                M->SetReviewPlant(M->Draft.Last().Get(),I<2?Grade:I==2 && Parts.Num()?Parts[0]:I==3?FString(TEXT("h005")):FString(TEXT("h000")));
            }
            SelectTowerSlot(2);Stage(5);
        }
        else if(CaptureStage==5)Shot(TEXT("PinRoll"));
        else if(CaptureStage==6){ClickCommand(10,{});Stage(7);}
        else if(CaptureStage==7)Shot(TEXT("PinPair"));
        else if(CaptureStage==8){ClickCommand(7,{});Stage(9);}
        else if(CaptureStage==9 && !Fusing())
        {
            UE_LOG(LogTemp,Display,TEXT("Review pin=%d fused=%d rank=%d ready=%d"),FirstPin(),SeedFused,SeedRewardRank,M->WaveReady);
            Shot(SeedRewardRank==5?TEXT("AncientReward"):TEXT("MythicReward"));
        }
        else if(CaptureStage==10 && CaptureTime>1.6f)FPlatformMisc::RequestExit(false);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenTransplantReview")))
    {
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        const auto Gate=SeedSporeBoard::Snap(M->GetActiveRoute()[0]);
        auto At=[&](int X,int Y){return Gate+FVector(X+13,Y+3,0)*SeedSporeBoard::Cell;};
        if(CaptureStage==0 && CaptureTime>1.)
        {
            Cam->Zoom(1630.f/Cam->GetViewWidth());Cam->LookAtPoint(At(5,2));
            M->AwardCombatGold(100);
            for(const auto& Site:{At(3,2),At(7,2)})
            {
                auto* Plant=GetWorld()->SpawnActor<ASeedSporeTower>(Site,FRotator::ZeroRotator);
                M->SetReviewPlant(Plant,Site==At(3,2)?TEXT("h03V"):TEXT("h000"));
                if(Site==At(3,2))SelectedWorldTower=Plant;
            }
            M->RefreshPath();CaptureStage=1;CaptureTime=0;
        }
        else if(CaptureStage==1 && CaptureTime>1.4f)Shot(TEXT("MythicBefore"));
        else if(CaptureStage==2 && CaptureTime>.32f)
        {
            FString Why;
            auto* Plant=SelectedWorldTower.Get();
            const float Width=Plant->CrownWidth();
            const bool Ok=M->MovePlant(Plant,At(6,2),Why,true);
            UE_LOG(LogTemp,Display,TEXT("Transplant check moved=%d tier=%d width=%.1f %s"),Ok,Plant->GrowthTier(),Width,*Why);
            CaptureTime=0;CaptureStage=3;
        }
        else if(CaptureStage==3 && CaptureTime>.17f)Shot(TEXT("MythicLift"));
        else if(CaptureStage==4 && CaptureTime>.52f)Shot(TEXT("MythicLand"));
        else if(CaptureStage==5 && CaptureTime>.83f)
        {
            UE_LOG(LogTemp,Display,TEXT("Transplant check settled width=%.1f"),SelectedWorldTower->CrownWidth());
            Shot(TEXT("MythicAfter"));
        }
        else if(CaptureStage==6 && CaptureTime>.4f)FPlatformMisc::RequestExit(false);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenChartCheck")))
    {
        if(CaptureTime<.65f)return;
        if(CaptureStage==0){ClickCommand(31,{});CaptureStage=1;CaptureTime=0;}
        else if(CaptureStage==1)Shot(TEXT("ChartOnOpen"));
        else if(CaptureStage==2){ClickCommand(34,{});CaptureStage=3;CaptureTime=0;}
        else if(CaptureStage==3)Shot(TEXT("AfterChart"));
        else if(CaptureStage==4){ClickCommand(31,{});CaptureStage=5;CaptureTime=0;}
        else if(CaptureStage==5){ClickCommand(31,{});CaptureStage=6;CaptureTime=0;}
        else if(CaptureStage==6)Shot(TEXT("ChartOnReopen"));
        else FPlatformMisc::RequestExit(false);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenHutReview")))
    {
        const auto At=SeedSporeBoard::Snap(M->GetActiveRoute()[1]);
        if(CaptureStage==0)
        {
            auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
            Cam->LookAtPoint(At);
            Cam->Zoom(2750.f/Cam->GetViewWidth());
            M->WaveReady=true;
            M->BeginDefense();
            M->CombatSpeed=4;
            CaptureStage=1;CaptureTime=0;
        }
        if(CaptureTime>20.f){UE_LOG(LogTemp,Error,TEXT("Hut test timed out stage %d"),CaptureStage);FPlatformMisc::RequestExit(false);return;}
        for(TActorIterator<ASeedSporeCreep> It(GetWorld());It;++It)
        {
            if(!It->IsAlive())continue;
            const double D=FVector::Dist2D(It->GetActorLocation(),At)/SeedSporeBoard::Cell;
            if(D>2.)continue;
            if(FParse::Param(FCommandLine::Get(),TEXT("GardenEnemyReview")))SelectedEnemy=*It;
            if(CaptureStage==1){M->CombatSpeed=1;Shot(TEXT("HutApproach"));}
            else if(CaptureStage==2 && D<.69)Shot(TEXT("HutEnter"));
            else if(CaptureStage==3 && M->HutPulses.Contains(1) && It->InsideHut())Shot(TEXT("HutInside"));
            else if(CaptureStage==4 && D>.70 && !It->InsideHut())Shot(TEXT("HutExit"));
            break;
        }
        if(CaptureStage==5 && CaptureTime>.6f)FPlatformMisc::RequestExit(false);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenCornerReview")))
    {
        if(!CaptureStage && CaptureTime>.75f)
        {
            const auto Start=SeedSporeBoard::Snap(M->GetActiveRoute()[0]);
            for(int X=1;X<=13;++X)
            {
                auto Site=Start+FVector(X,2+FMath::Abs(X-7)/2,0)*SeedSporeBoard::Cell;
                auto* Plant=GetWorld()->SpawnActor<ASeedSporeTower>(Site,FRotator::ZeroRotator);
                M->MakeRock(Plant);
            }
            M->RefreshPath();
            auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
            Cam->LookAtPoint(Start+FVector(7,4,0)*SeedSporeBoard::Cell);
            Cam->Zoom(1270.f/Cam->GetViewWidth());
            CaptureStage=1;CaptureTime=0;
        }
        if(CaptureStage==1 && CaptureTime>.75f)Shot(TEXT("CornerTest"));
        if(CaptureStage==2 && CaptureTime>.45f)
        {
            auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
            Cam->Zoom(2170.f/Cam->GetViewWidth());
            CaptureStage=3;CaptureTime=0;
        }
        if(CaptureStage==3 && CaptureTime>.5f)Shot(TEXT("CornerWide"));
        if(CaptureStage==4 && CaptureTime>.5f)FPlatformMisc::RequestExit(false);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenMusicRotation")))
    {
        if(CaptureTime<2.45f)return;
        if(CaptureStage>=14){FPlatformMisc::RequestExit(false);return;}
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->SetBossMusic(CaptureStage%2==0);
        ++CaptureStage;CaptureTime=0;
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenStatusCheck")))
    {
        if(CaptureTime<.42f)return;
        if(!CaptureStage)
        {
            auto* Plant=M->PreviewMaze();
            auto* Bug=GetWorld()->SpawnActor<ASeedSporeCreep>(M->GetActiveRoute()[0],FRotator::ZeroRotator);
            Bug->InitializeCreep(*M->GetReferenceData()->GetWaveRecord(0)->GetObjectField(TEXT("standard")),M->Ground);
            Bug->Slow(.7f,2,Plant);Bug->Slow(0,1,Plant);Bug->ReduceArmor(3,4,false,Plant);
            Bug->ApplyPoison(Plant,6,4,true);Bug->ApplyPoison(Plant,6,4,true);
            Bug->RecordArea(Plant,TEXT("Burn"),10);Bug->RecordArea(Plant,TEXT("Splash"),15);
            SelectedEnemy=Bug;CaptureStage=1;CaptureTime=0;
        }
        else if(CaptureStage==1)Shot(TEXT("EnemyEffects"));
        else if(CaptureStage==2){ClickCommand(2052,{});CaptureStage=3;CaptureTime=0;}
        else if(CaptureStage==3)Shot(TEXT("EnemyPoison"));
        else if(CaptureStage==4){ClickCommand(198,{});ClickCommand(2055,{});CaptureStage=5;CaptureTime=0;}
        else if(CaptureStage==5)Shot(TEXT("EnemySplash"));
        else FPlatformMisc::RequestExit(false);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenBuffCheck")))
    {
        if(CaptureTime<.55f)return;
        if(!CaptureStage)
        {
            SelectedWorldTower=M->PreviewMaze();
            for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
                if(It->CombatStats().SpeedSource){SelectedWorldTower=*It;if(It->CombatStats().DamageSource)break;}
            if(SelectedWorldTower.IsValid())SelectedWorldTower->InheritKills(32);
            CaptureStage=1;CaptureTime=0;
        }
        else if(CaptureStage==1)Shot(TEXT("BuffRow"));
        else if(CaptureStage==2){ClickCommand(2042,{});CaptureStage=3;CaptureTime=0;}
        else if(CaptureStage==3)Shot(TEXT("BuffSource"));
        else FPlatformMisc::RequestExit(false);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenTileReview")))
    {
        if(CaptureTime<1.4f)return;
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        const FVector Base=SeedSporeBoard::Snap(M->GetActiveRoute()[1])+FVector(8,6,0)*SeedSporeBoard::Cell;
        if(CaptureStage==0)
        {
            Cam->Zoom(1550/Cam->GetViewWidth());
            Cam->LookAtPoint(Base+FVector(.5,.4,0)*SeedSporeBoard::Cell);
            M->PreviewCast(Base,40);++CaptureStage;CaptureTime=0;
        }
        else if(CaptureStage==1)Shot(TEXT("TileCrops"));
        else if(CaptureStage==2){M->PreviewCast(Base,41);++CaptureStage;CaptureTime=0;}
        else if(CaptureStage==3)Shot(TEXT("TileSpore"));
        else if(CaptureStage==4)
        {
            M->PreviewCast(Base,42);
            for(int I=0;I<5;++I)
            {
                M->TryPlaceTower({},Base+FVector(I-2,0,0)*SeedSporeBoard::Cell);
                if(M->Draft.IsValidIndex(I))M->SetReviewPlant(M->Draft[I].Get(),I<2?TEXT("h007"):TEXT("h003"));
            }
            ClickCommand(10,{});++CaptureStage;CaptureTime=0;
        }
        else if(CaptureStage==5)Shot(TEXT("TileLower"));
        else if(CaptureStage==6){ClickCommand(30,{});++CaptureStage;CaptureTime=0;}
        else if(CaptureStage==7)Shot(TEXT("TileConfirm"));
        else if(CaptureStage==8){ClickCommand(30,{});++CaptureStage;CaptureTime=0;}
        else if(CaptureStage==9)Shot(TEXT("TileChanged"));
        else if(CaptureStage==10){ClickCommand(75,{});++CaptureStage;CaptureTime=0;}
        else if(CaptureStage==11)Shot(TEXT("FirstShop"));
        else if(CaptureStage==12){ClickCommand(76,{});ClickCommand(31,{});++CaptureStage;CaptureTime=0;}
        else if(CaptureStage==13)Shot(TEXT("FirstGuide"));
        else FPlatformMisc::RequestExit(false);
        return;
    }
#if WITH_EDITOR
    // Re-bake the tutorial backgrounds with the actual board, legality checks and pathfinder.
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenMazePlate")))
    {
        if(CaptureTime<1.35f)return;
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        const auto End=M->GetActiveRoute()[3];
        const double Unit=SeedSporeBoard::Cell;
        if(CaptureStage==0){
            Cam->Zoom(13.*Unit/Cam->GetViewWidth());
            Cam->LookAtPoint(End-FVector(5.5*Unit,0,0));
            ++CaptureStage;CaptureTime=0;
        }
        else if(CaptureStage==1)Shot(TEXT("MazeOpen"));
        else if(CaptureStage==2 || CaptureStage==4)
        {
            const bool Second=CaptureStage==4;
            for(int I=0;I<5;++I)
            {
                const FVector At=End+Unit*FVector(Second?-4:-7,I-(Second?0:4),0);
                FString Issue;
                if(!M->CanPlaceTower({},At,Issue)){UE_LOG(LogTemp,Error,TEXT("Lesson placement %s"),*Issue);continue;}
                auto* Demo=GetWorld()->SpawnActor<ASeedSporeTower>(At,FRotator::ZeroRotator);
                if(I==2)M->SetReviewPlant(Demo,Second?TEXT("h000"):TEXT("h005"));
                else M->MakeRock(Demo);
            }
            M->RefreshPath();
            ++CaptureStage;CaptureTime=0;
        }
        else if(CaptureStage==3 || CaptureStage==5)
        {
            bool Drawing=false;
            for(auto Point:M->Ground)
            {
                const auto Offset=(Point-End)/Unit;
                if(Offset.X<-11 && Offset.X>-13 && FMath::Abs(Offset.Y)<.1)Drawing=true;
                if(!Drawing)continue;
                FVector2D Px;
                ProjectWorldLocationToScreen(Point,Px,true);
                UE_LOG(LogTemp,Display,TEXT("DemoMark %d %.1f %.1f"),CaptureStage,Px.X,Px.Y);
                if(Offset.Size2D()<.1)break;
            }
            Shot(CaptureStage==3?TEXT("MazeFirst"):TEXT("MazeBoth"));
        }
        else FPlatformMisc::RequestExit(false);
        return;
    }
#endif
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenMapReview")))
    {
        if(CaptureTime<(CaptureStage==9?1.6f:.55f))return;
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        const auto& Path=M->GetActiveRoute();
        auto View=[&](FVector Center,float Width){
            Cam->Zoom(Width/Cam->GetViewWidth());Cam->LookAtPoint(Center);
            ++CaptureStage;CaptureTime=0;
        };
        switch(CaptureStage)
        {
            case 0: View((Path[1]+Path[3])*.5,SeedSporeBoard::MaxViewWidth);break;
            case 1: Shot(TEXT("ClassicCourt"));break;
            case 2: ClickCommand(1,{});View(M->HutCenter(1),3350);break;
            case 3: Shot(TEXT("ClassicGrid"));break;
            case 4:
                ClickCommand(1,{});
                M->TryPlaceTower({},Path[1]+FVector(2,4,0)*SeedSporeBoard::Cell);
                if(!M->Draft.IsEmpty()){M->SetReviewPlant(M->Draft[0].Get(),TEXT("h000"));ClickCommand(10,{});}
                View(Path[1]+FVector(1,4,0)*SeedSporeBoard::Cell,2400);break;
            case 5: Shot(TEXT("ClassicCard"));break;
            case 6: ClickCommand(197,{});++CaptureStage;CaptureTime=0;break;
            case 7: Shot(TEXT("ClassicChart"));break;
            case 8:
                ClickCommand(198,{});
                if(!M->Draft.IsEmpty())M->Draft[0]->Destroy();
                M->Draft.Reset();SelectedWorldTower.Reset();TouchDetails.Reset();
                M->PreviewMaze();
                View(Path[1]+FVector(6,3,0)*SeedSporeBoard::Cell,5550);break;
            case 9:Shot(TEXT("CourtMaze"));break;
            case 10:View(Path[1]+FVector(4,3,0)*SeedSporeBoard::Cell,2020);break;
            case 11:Shot(TEXT("CourtClose"));break;
            case 12:View(M->HutCenter(1),1320);break;
            case 13:Shot(TEXT("CourtGate"));break;
            case 14:View(M->HutCenter(2),1220);break;
            case 15:Shot(TEXT("CourtTeal"));break;
            case 16:View(M->HutCenter(4),1220);break;
            case 17:Shot(TEXT("CourtIris"));break;
            case 18:View(M->HutCenter(5),1220);break;
            case 19:Shot(TEXT("CourtLeaf"));break;
            case 20:ClickCommand(64,{});++CaptureStage;CaptureTime=0;break;
            case 21:Shot(TEXT("CourtGarden"));break;
            case 22:ClickCommand(64,{});ClickCommand(75,{});++CaptureStage;CaptureTime=0;break;
            case 23:Shot(TEXT("CourtShop"));break;
            case 24:ClickCommand(76,{});View(Path[0],2060);break;
            case 25:Shot(TEXT("SpawnCavern"));break;
            case 26:View(M->HutCenter(6),1220);break;
            case 27:Shot(TEXT("CourtGold"));break;
            default:FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenMatchupCheck")))
    {
        if(CaptureTime<.55f)return;
        if(!CaptureStage)
        {
            M->PreviewMaze();
            for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
                if(!It->CombatStats().Type.IsEmpty()){SelectedWorldTower=*It;if(It->CombatStats().Type==TEXT("Pierce"))break;}
            CaptureStage=1;CaptureTime=0;
        }
        else if(CaptureStage==1){ClickCommand(197,{});CaptureStage=2;CaptureTime=0;}
        else if(CaptureStage==2)Shot(TEXT("PlantMatchups"));
        else if(CaptureStage==3){ClickCommand(CastChecked<ASeedSporeDefenseHUD>(GetHUD())->CommandAt(FVector2D(12,12)),{});CaptureStage=4;CaptureTime=0;}
        else if(CaptureStage==4)Shot(TEXT("PlantAfterDismiss"));
        else FPlatformMisc::RequestExit(false);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenPace")))
    {
        if(!CaptureStage && CaptureTime>1.f)
        {
            SelectedWorldTower=M->PreviewMaze();
            auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
            Cam->LookAtPoint(M->GetActiveRoute()[1]+FVector(7,2,0)*SeedSporeBoard::Cell);
            Cam->Zoom(1.35f);
#if WITH_EDITOR
            if(FParse::Param(FCommandLine::Get(),TEXT("GardenCrowd")))
            {
                SelectedWorldTower.Reset();
                Cam->LookAtPoint(M->GetActiveRoute()[1]+FVector(-1,1,0)*SeedSporeBoard::Cell);
                Cam->Zoom(3750./Cam->GetViewWidth());
            }
#endif
            CaptureStage=1;CaptureTime=0;
        }
        if(CaptureStage==1 && CaptureTime>1.5f)
        {
            ClickCommand(96,{});
            CaptureStage=2;CaptureTime=0;
        }
#if WITH_EDITOR
        if(CaptureStage==2 && FParse::Param(FCommandLine::Get(),TEXT("GardenShots")))
        {
            static int Still=0;
            if(CaptureTime>3.8f+.43f*Still)
            {
                const float Elapsed=CaptureTime;
                Shot(*FString::Printf(TEXT("Crowd%02d"),Still++));
                CaptureStage=2;
                CaptureTime=Elapsed;
                if(Still>=14)FPlatformMisc::RequestExit(false);
            }
            return;
        }
#endif
        if(CaptureStage==2 && CaptureTime>3.5f)
        {
            static TArray<double> Times;
            static double Last=0;
            const double Now=FPlatformTime::Seconds();
            if(Last>0)Times.Add((Now-Last)*1000.);
            Last=Now;
            if(CaptureTime>=11.5f && Times.Num()>1)
            {
                Times.Sort();
                double Total=0;
                for(double Ms:Times)Total+=Ms;
                UE_LOG(LogTemp,Display,TEXT("GardenPace wave=%d frames=%d fps=%.2f median=%.2f p95=%.2f p99=%.2f"),
                    M->GetCurrentWave(),Times.Num(),Times.Num()*1000./Total,Times[Times.Num()/2],Times[Times.Num()*95/100],Times[Times.Num()*99/100]);
                FPlatformMisc::RequestExit(false);
            }
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenEdgeReview")))
    {
        if(CaptureTime<.55f)return;
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        constexpr const TCHAR* Views[]={TEXT("EdgeNW"),TEXT("EdgeNE"),TEXT("EdgeSW"),TEXT("EdgeSE"),TEXT("EdgeWest"),TEXT("EdgeEast"),TEXT("EdgeNorth"),TEXT("EdgeSouth")};
        int Index=CaptureStage/2;
        if(Index>=UE_ARRAY_COUNT(Views)){FPlatformMisc::RequestExit(false);return;}
        if(CaptureStage%2){Shot(Views[Index]);return;}
        const auto& Bounds=M->SceneryBounds;
        FVector P=Bounds.GetCenter();
        if(Index<6)P.X=Index%2?Bounds.Max.X:Bounds.Min.X;
        if(Index<4 || Index>=6)P.Y=Index==2 || Index==3 || Index==7?Bounds.Max.Y:Bounds.Min.Y;
        Cam->Zoom(SeedSporeBoard::MaxViewWidth/Cam->GetViewWidth());
        Cam->LookAtPoint(P);
        ++CaptureStage;CaptureTime=0;
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenVillageReview")))
    {
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        const FVector Gate=SeedSporeBoard::Snap(M->GetActiveRoute()[0]);
        auto FrameVillage=[&](int NextStage,FVector P){
            Cam->Zoom(SeedSporeBoard::MaxViewWidth/Cam->GetViewWidth());
            Cam->LookAtPoint(P);
            CaptureStage=NextStage;CaptureTime=0;
        };
        if(CaptureTime<.53f)return;
        switch(CaptureStage)
        {
            case 0: Shot(TEXT("VillageStart"));break;
            case 1: FrameVillage(2,Gate+FVector(7.4,-1.55,0)*SeedSporeBoard::Cell);break;
            case 2: Shot(TEXT("VillageHut"));break;
            case 3: FrameVillage(4,Gate+FVector(22,3,0)*SeedSporeBoard::Cell);break;
            case 4: Shot(TEXT("VillageMill"));break;
            case 5: FrameVillage(6,M->HeartBase);break;
            case 6: Shot(TEXT("VillageTree"));break;
            case 7: FrameVillage(8,Gate+FVector(13,6.4,0)*SeedSporeBoard::Cell);break;
            case 8: Shot(TEXT("VillageMeadow"));break;
            case 9: FrameVillage(10,Gate+FVector(1,9,0)*SeedSporeBoard::Cell);break;
            case 10: Shot(TEXT("VillagePond"));break;
            case 11: ClickCommand(36,{});CaptureStage=12;CaptureTime=0;break;
            case 12: Shot(TEXT("VillageWaves"));break;
            case 13: ClickCommand(193,{});CaptureStage=14;CaptureTime=0;break;
            case 14: Shot(TEXT("VillageFlyer"));break;
            case 15: ClickCommand(58,{});ClickCommand(58,{});CaptureStage=16;CaptureTime=0;break;
            case 16: ClickCommand(192,{});CaptureStage=17;CaptureTime=0;break;
            case 17: Shot(TEXT("VillageBoss"));break;
            case 18:
                ClickCommand(31,{});
                Cam->Zoom(928/Cam->GetViewWidth());
                Cam->LookAtPoint(M->GetActiveRoute()[1]+FVector(-.96,.97,0)*SeedSporeBoard::Cell);
                CaptureStage=19;CaptureTime=0;break;
            case 19: Shot(TEXT("VillageStones"));break;
            case 20: FrameVillage(21,(M->GetActiveRoute()[6]+M->HeartBase)*.5);break;
            case 21: Shot(TEXT("VillageFinish"));break;
            default: FPlatformMisc::RequestExit(false);break;
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenDense")))
    {
        const bool AudioTest=FParse::Param(FCommandLine::Get(),TEXT("GardenMixDense"));
        auto Stage=[&](int Next){CaptureStage=Next;CaptureTime=0;};
        auto Snap=[&](const TCHAR* Name){Shot(*FString::Printf(TEXT("Dense%s%s"),bTouchMode?TEXT("Phone"):TEXT("PC"),Name));};
        if(CaptureStage==0 && CaptureTime>.9f)
        {
            SelectedWorldTower=M->PreviewMaze();
            auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
            Cam->LookAtPoint(M->GetActiveRoute()[1]+FVector(7,2,0)*SeedSporeBoard::Cell);
            Cam->Zoom(1.35f);
            Stage(1);
        }
        else if(CaptureStage==1 && CaptureTime>1.5f)Snap(TEXT("Map"));
        else if(CaptureStage==2 && CaptureTime>.3f){ClickCommand(64,{});Stage(3);}
        else if(CaptureStage==3 && CaptureTime>.45f)
        {
            UE_LOG(LogTemp,Display,TEXT("Dense inventory=%d scroll=%.1f"),InventorySlots.Num(),RecipeLimit);
            Snap(TEXT("Garden"));
        }
        else if(CaptureStage==4 && CaptureTime>.3f){ClickCommand(80,{});Stage(5);}
        else if(CaptureStage==5 && CaptureTime>.4f)Snap(TEXT("Recipe"));
        else if(CaptureStage==6 && CaptureTime>.3f){ClickCommand(2200,{});Stage(26);}
        else if(CaptureStage==26 && CaptureTime>.36f)Snap(TEXT("Locate"));
        else if(CaptureStage==27 && CaptureTime>.35f)
        {
            if(InventoryOpen || ViewedRecipe==INDEX_NONE)UE_LOG(LogTemp,Error,TEXT("Dense recipe locator failed"));
            if(!InventoryOpen)ClickCommand(64,{});
            Stage(28);
        }
        else if(CaptureStage==28 && CaptureTime>.4f){ClickCommand(66,{});RecipeOffset=RecipeLimit;Stage(7);}
        else if(CaptureStage==7 && CaptureTime>.4f)Snap(TEXT("End"));
        else if(CaptureStage==8 && CaptureTime>.3f){ClickCommand(64,{});ClickCommand(75,{});Stage(9);}
        else if(CaptureStage==9 && CaptureTime>.4f)Snap(TEXT("Shop"));
        else if(CaptureStage==10 && CaptureTime>.3f)
        {
            ClickCommand(76,{});
            CastChecked<ASeedSporeDefensePawn>(GetPawn())->LookAtPoint(M->GetActiveRoute()[1]+FVector(7,2,0)*SeedSporeBoard::Cell);
            if(AudioTest){GardenVideo::Record(GetWorld(),98);UGameViewportClient::OnScreenshotCaptured().Remove(GardenVideo::Listener);}
            Stage(11);
        }
        else if(CaptureStage==11 && CaptureTime>1.6f){ClickCommand(96,{});Stage(12);}
        else if(CaptureStage==12 && CaptureTime>1.f)Snap(TEXT("Intro"));
        else if(CaptureStage==13 && CaptureTime>4.8f)Snap(TEXT("Battle"));
        else if(CaptureStage==14 && CaptureTime>4.5f)Snap(TEXT("Volley"));
        else if(CaptureStage==15 && CaptureTime>.5f)
        {
            if(AudioTest)GardenVideo::Finish(GetWorld());
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenBoostCheck")))
    {
        if(CaptureStage==0 && CaptureTime>1.f)
        {
            M->AwardCombatGold(3000);
            for(int K=0;K<8;++K)M->UpgradeGemQuality();
            ClickCommand(75,{});
            CaptureStage=1;CaptureTime=0;
        }
        else if(CaptureStage==1 && CaptureTime>.6f)Shot(TEXT("ShopEight"));
        else if(CaptureStage==2 && CaptureTime>.35f){ClickCommand(76,{});ClickCommand(78,{});CaptureStage=3;CaptureTime=0;}
        else if(CaptureStage==3 && CaptureTime>.55f)Shot(TEXT("BoostEight"));
        else if(CaptureStage==4 && CaptureTime>.35f)
        {
            ClickCommand(76,{});
            ClickCommand(1,{});
            CaptureStage=5;CaptureTime=0;
        }
        else if(CaptureStage==5 && CaptureTime>.55f)Shot(TEXT("SeedSlots"));
        else if(CaptureStage==6 && CaptureTime>.4f) FPlatformMisc::RequestExit(false);
        return;
    }
    if(M->WaveReady && FParse::Param(FCommandLine::Get(),TEXT("GardenWaveBook")))
    {
        if(CaptureStage==5 && CaptureTime>.3f){ClickCommand(36,{});CaptureStage=6;CaptureTime=0;}
        else if(CaptureStage==6 && CaptureTime>.35f)Shot(TEXT("WaveBook"));
        else if(CaptureStage==7 && CaptureTime>.35f){ClickCommand(58,{});CaptureStage=8;CaptureTime=0;}
        else if(CaptureStage==8 && CaptureTime>.35f)Shot(TEXT("WaveBook2"));
        else if(CaptureStage==9 && CaptureTime>.3f) FPlatformMisc::RequestExit(false);
        return;
    }
    if(CaptureStage==187 && CaptureTime>.68f){Shot(TEXT("GardenFusion"));return;}
    if(CaptureStage==188 && CaptureTime>.45f){FPlatformMisc::RequestExit(false);return;}
    if(CaptureStage==187 || CaptureStage==188)return;
    if(M->WaveReady && FParse::Param(FCommandLine::Get(),TEXT("GardenMoveCheck")))
    {
        if(CaptureStage==5 && CaptureTime>1.9f)
        {
            UGameplayStatics::SetGlobalTimeDilation(this,1.f);
            M->AwardCombatGold(30);
            FString Why;
            for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
                if(!It->IsHidden() && M->MovePlant(*It,It->GetActorLocation()+FVector(3,3,0)*SeedSporeBoard::Cell,Why,true))break;
            CaptureTime=0;CaptureStage=6;
        }
        else if(CaptureStage==6 && CaptureTime>.09f)Shot(TEXT("RootUp"));
        else if(CaptureStage==7 && CaptureTime>.42f)Shot(TEXT("RootDown"));
        else if(CaptureStage==8 && CaptureTime>.5f)FPlatformMisc::RequestExit(false);
        return;
    }
    if(M->WaveReady && FParse::Param(FCommandLine::Get(),TEXT("GardenUpgradeCheck")))
    {
        if(CaptureStage==5 && CaptureTime>.64f)
        {
            UGameplayStatics::SetGlobalTimeDilation(this,1.f);
            M->AwardCombatGold(100);
            for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
                if(!It->IsHidden() && !M->GetUpgradeTargets(It->GetTowerId()).IsEmpty())
                {
                    SelectedWorldTower=*It;
                    It->InheritKills(26);
                    CastChecked<ASeedSporeDefensePawn>(GetPawn())->LookAtPoint(It->GetActorLocation());
                    ClickCommand(17,{});
                    break;
                }
            CaptureTime=0;CaptureStage=196;
        }
        else if(CaptureStage==196 && CaptureTime>.32f)Shot(TEXT("UpgradePreview"));
        else if(CaptureStage==197 && CaptureTime>.32f){ClickCommand(185,{});ClickCommand(17,{});CaptureStage=198;CaptureTime=0;}
        else if(CaptureStage==198 && CaptureTime>.25f){ClickCommand(184,{});CaptureTime=0;CaptureStage=6;}
        else if(CaptureStage==6 && CaptureTime>.28f)Shot(TEXT("UpgradePop"));
        else if(CaptureStage==7 && CaptureTime>1.32f){ClickCommand(64,{});CaptureStage=8;CaptureTime=0;}
        else if(CaptureStage==8 && CaptureTime>.46f)Shot(TEXT("GardenTiles"));
        else if(CaptureStage==9 && CaptureTime>.3f)FPlatformMisc::RequestExit(false);
        return;
    }
    if(M->WaveReady && FParse::Param(FCommandLine::Get(),TEXT("GardenReadyCheck")))
    {
        if(!bRelocating)
        {
            for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)if(!It->IsHidden())
            {
                SelectedWorldTower=*It;
                CastChecked<ASeedSporeDefensePawn>(GetPawn())->LookAtPoint(It->GetActorLocation());
                ClickCommand(63,{});
                CaptureTime=0;
                break;
            }
        }
        else if(CaptureStage==5 && CaptureTime>.75f) Shot(bTouchMode?TEXT("WavePhone"):TEXT("WaveDesktop"));
        else if(CaptureStage==6 && CaptureTime>.3f) FPlatformMisc::RequestExit(false);
        return;
    }
    if(M->WaveReady && !M->QuickGuide)ClickCommand(96,{});
#include "SeedSporeTouchCheck.inl"
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenBookCheck")))
    {
        if(CaptureTime<.48f)return;
        if(CaptureStage==0){ClickCommand(31,{});CaptureStage=1;CaptureTime=0;return;}
        if(CaptureStage==17){FPlatformMisc::RequestExit(false);return;}
        static int OpenedPage=0;
        if(OpenedPage!=CaptureStage)
        {
            ClickCommand(CaptureStage==16?180:CaptureStage==15?34:CaptureStage>=12?33+CaptureStage-12:159+CaptureStage,{});
            OpenedPage=CaptureStage;
            CaptureTime=0;
            return;
        }
        Shot(*FString::Printf(TEXT("Book%d"),CaptureStage));
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenRun")))
    {
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        const auto Entrance=SeedSporeBoard::Snap(M->GetActiveRoute()[0]);
        auto Frame=[&](int X,int Y){return Entrance+FVector(X,Y,0)*SeedSporeBoard::Cell;};
        auto Stage=[&](int Next){CaptureStage=Next;CaptureTime=0;};
        const int Completed=M->GetCurrentWave();
        const bool Review=FParse::Param(FCommandLine::Get(),TEXT("GardenReview"));
        const bool FxTest=FParse::Param(FCommandLine::Get(),TEXT("GardenEffects"));
        const int LastWave=FParse::Param(FCommandLine::Get(),TEXT("GardenIntroCheck"))?2:FxTest?3:Review?10:8;
        const bool Upcoming=!Review && (Completed==4 || Completed==7);
        auto ReviewShot=[&](const TCHAR* Label)
        {
            if(Review) FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/FString::Printf(TEXT("%s%d.png"),Label,Completed)),true,false);
        };
        if(FxTest && (CaptureStage==5 || CaptureStage==51) && M->GetActiveCreepCount()>0)
        {
            static int Last=-1;
            const int Sample=FMath::FloorToInt(GetWorld()->GetTimeSeconds()*3);
            if(Sample!=Last && CaptureTime<4.5f)
            {
                Last=Sample;
                ReviewShot(*FString::Printf(TEXT("Effect%03d_"),Sample));
            }
        }
        if(CaptureTime>140 || (CaptureStage==2 && CaptureTime>30))
        {
            UE_LOG(LogTemp,Error,TEXT("GardenRun blocked stage=%d wave=%d rolls=%d"),CaptureStage,Completed,M->GetRollsLeft());
            GardenVideo::Finish(GetWorld());
            FPlatformMisc::RequestExit(false);
            return;
        }
        if(CaptureStage==69 && CaptureTime>1.7f) Shot(bTouchMode?TEXT("MazePhone"):TEXT("MazeDesktop"));
        else if(CaptureStage==70 && CaptureTime>.35f)
        {
            ClickCommand(1,FVector2D::ZeroVector);
            Stage(71);
        }
        else if(CaptureStage==71 && CaptureTime>.5f) Shot(bTouchMode?TEXT("WallPhone"):TEXT("WallDesktop"));
        else if(CaptureStage==72 && CaptureTime>.35f)
        {
            if(!FParse::Param(FCommandLine::Get(),TEXT("GardenWallViews"))){FPlatformMisc::RequestExit(false);return;}
            auto AddWall=[&](int X,int Y)
            {
                FString Why;
                if(!M->CanPlaceTower({},Frame(X,Y),Why)) return;
                if(auto* Plant=GetWorld()->SpawnActor<ASeedSporeTower>(Frame(X,Y),FRotator::ZeroRotator)) M->MakeRock(Plant);
            };
            for(int X=1;X<=4;++X)AddWall(X,2);
            for(int Y=-1;Y<=4;++Y)AddWall(8,Y);
            Cam->MoveTo(Frame(4,0));
            Cam->Zoom(2020.f/Cam->GetViewWidth());
            Cam->LookAtPoint(Frame(5,1));
            M->RefreshPath();
            Stage(73);
        }
        else if(CaptureStage==73 && CaptureTime>1.5f) Shot(TEXT("HedgeWide"));
        else if(CaptureStage==74 && CaptureTime>.3f)
        {
            Cam->Zoom(.61f);
            Cam->LookAtPoint(Frame(7,1));
            Stage(75);
        }
        else if(CaptureStage==75 && CaptureTime>.5f) Shot(TEXT("HedgeLane"));
        else if(CaptureStage==76 && CaptureTime>.3f)
        {
            Cam->LookAtPoint(Frame(4,2));
            Stage(77);
        }
        else if(CaptureStage==77 && CaptureTime>.5f) Shot(TEXT("HedgeRow"));
        else if(CaptureStage==78 && CaptureTime>.3f)
        {
            for(int Y=1;Y<=5;++Y)
            {
                FString Why;
                if(M->CanPlaceTower({},Frame(10,Y),Why))
                    if(auto* Plant=GetWorld()->SpawnActor<ASeedSporeTower>(Frame(10,Y),FRotator::ZeroRotator)) M->MakeRock(Plant);
            }
            Cam->Zoom(2020.f/Cam->GetViewWidth());
            Cam->LookAtPoint(Frame(7,2));
            M->RefreshPath();
            Stage(79);
        }
        else if(CaptureStage==79 && CaptureTime>.6f) Shot(TEXT("HedgeMaze"));
        else if(CaptureStage==80 && CaptureTime>.3f)
        {
            ClickCommand(1,FVector2D::ZeroVector);
            Cam->LookAtPoint(Frame(7,2));
            Cam->Zoom(14.f*SeedSporeBoard::Cell/Cam->GetViewWidth());
            Stage(81);
        }
        else if(CaptureStage==81 && CaptureTime>.5f) Shot(TEXT("HedgeGrid"));
        else if(CaptureStage==82 && CaptureTime>.35f) FPlatformMisc::RequestExit(false);
        else if(CaptureStage==0 && CaptureTime>1.f)
        {
            Cam->Zoom(.87f);
            Stage(1);
        }
        else if(CaptureStage==1 && M->InBuildPhase() && M->GetRollsLeft()==5 && Completed<LastWave)
        {
            UGameplayStatics::SetGlobalTimeDilation(this,FxTest?1.5f:Review?4.f:Upcoming?1.f:2.5f);
            for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
            {
                if((It->GetTowerId()==TEXT("h01A") || It->GetTowerId()==TEXT("h03X")) && M->GetGold()>=25 && Completed>=5)
                    M->TryUpgradePlacedTower(*It,0);
            }
            const FIntPoint Sites[8][5]={
                {{7,-1},{4,-2},{4,-1},{4,0},{4,1}},
                {{8,1},{8,2},{8,3},{8,4},{8,5}},
                {{7,3},{4,2},{4,-3},{5,-3},{6,-3}},
                {{9,-2},{7,-3},{8,-3},{9,-3},{10,-3}},
                {{5,3},{8,0},{8,-1},{7,5},{6,5}},
                {{11,0},{11,-1},{11,-2},{11,-3},{11,1}},
                {{10,3},{11,2},{11,3},{10,5},{9,5}},
                {{6,-2},{3,-3},{2,-3},{1,-3},{0,-3}}};
            ClickCommand(1,FVector2D::ZeroVector);
            if(Completed==1 && FParse::Param(FCommandLine::Get(),TEXT("GardenHedgeCheck")))
            {
                Cam->MoveTo(Frame(8,2));
                Cam->LookAtPoint(Frame(5,1));
                Cam->Zoom(.55f);
                Stage(69);
                return;
            }
            if(FxTest && Completed==0) Orders.Add(Frame(2,0));
            if(Completed==0 && FParse::Param(FCommandLine::Get(),TEXT("GardenHedgeCheck")))
            {
                // One open lane immediately above a hedge wall, then a forced turn.
                for(FIntPoint Site:{FIntPoint(4,2),FIntPoint(5,2),FIntPoint(6,2),FIntPoint(7,2),FIntPoint(7,1)})
                    Orders.Add(Frame(Site.X,Site.Y));
            }
            if(Completed<8)
                for(auto Site:Sites[Completed])
                {
                    FString Why;
                    if(Orders.Num()<5 && (!Review || M->CanPlaceTower({},Frame(Site.X,Site.Y),Why,Orders))) Orders.Add(Frame(Site.X,Site.Y));
                }
            if(Review)
                for(int Col=12;Col<19 && Orders.Num()<5;++Col)
                    for(int Row=-2;Row<6 && Orders.Num()<5;++Row)
                    {
                        FString Why;
                        if(M->CanPlaceTower({},Frame(Col,Row),Why,Orders)) Orders.Add(Frame(Col,Row));
                    }
            ReviewShot(TEXT("Ready"));
            if(bTouchMode)PlantStand=GetPawn()->GetActorLocation();
            Stage(2);
        }
        else if(Review && CaptureStage==2 && Orders.IsEmpty() && M->GetRollsLeft())
        {
            FString Why;
            for(int Col=3;Col<20 && Orders.IsEmpty();++Col)
                for(int Row=1;Row<10 && Orders.IsEmpty();++Row)
                    if(M->CanPlaceTower({},Frame(Col,Row),Why)) Orders.Add(Frame(Col,Row));
        }
        else if(CaptureStage==2 && M->GetRollsLeft()==0)
        {
            SelectTowerSlot(0);
            Cam->MoveTo(Frame(5,1));
            if(FParse::Param(FCommandLine::Get(),TEXT("GardenWallViews")))
            {
                Cam->LookAtPoint(Frame(5,1));
                Cam->Zoom(1180.f/Cam->GetViewWidth());
            }
            Stage(3);
        }
        else if(CaptureStage==3 && CaptureTime>(Upcoming || FParse::Param(FCommandLine::Get(),TEXT("GardenWallViews"))?2.0f:.2f))
        {
            if(Upcoming)
            {
                Cam->LookAtPoint(Frame(5,1));
                GardenVideo::Record(GetWorld(),Completed+1);
            }
            ReviewShot(TEXT("Roll"));
            Stage(4);
        }
        else if(CaptureStage==4 && CaptureTime>(Upcoming?1.25f:.15f))
        {
            if(FParse::Param(FCommandLine::Get(),TEXT("GardenFusionCheck")))
            {
                for(auto Plant:M->Draft)if(Plant.IsValid())Plant->InheritKills(8);
                M->Draft.Reset();
                M->WaveReady=true;
                UGameplayStatics::SetGlobalTimeDilation(this,1.f);
                CraftSelectedRecipe();
                Stage(187);
                return;
            }
            const int Choice[]={9,9,6,7,7,7,6,7};
            ClickCommand(FxTest?6:Review && Completed>=2?(Completed==4?7:6):Choice[Completed],FVector2D::ZeroVector);
            if(!Review)SelectedWorldTower.Reset();
            UE_LOG(LogTemp,Display,TEXT("GardenRun wave=%d rocks=%d lives=%d gold=%d"),M->GetCurrentWave(),M->Rocks.Num(),M->GetLives(),M->GetGold());
            Stage(5);
        }
        else if(Review && CaptureStage==5 && CaptureTime>3.f && !M->InBuildPhase())
        {
            ReviewShot(TEXT("Fight"));
            Stage(51);
        }
        else if((CaptureStage==5 || CaptureStage==51) && ((!M->WaveReady && M->InBuildPhase()) || M->IsGameOver()))
        {
            UE_LOG(LogTemp,Display,TEXT("GardenRun ended wave=%d active=%d lives=%d"),Completed,M->GetActiveCreepCount(),M->GetLives());
            Stage(6);
        }
        else if(CaptureStage==6 && CaptureTime>1.1f)
        {
            GardenVideo::Finish(GetWorld());
            if(Completed>=LastWave || M->IsGameOver()) FPlatformMisc::RequestExit(false);
            Stage(1);
        }
        GardenVideo::Grab();
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenMovie")))
    {
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        const auto Entrance=SeedSporeBoard::Snap(M->GetActiveRoute()[0]);
        auto Frame=[&](int X,int Y){return Entrance+FVector(X,Y,0)*SeedSporeBoard::Cell;};
        GardenVideo::Grab();
        if(CaptureStage==0 && CaptureTime>.9f)
        {
            UGameplayStatics::SetGlobalTimeDilation(this,2.5f);
            CaptureStage=1;CaptureTime=0;
        }
        else if(CaptureStage==1 && M->InBuildPhase() && M->GetRollsLeft()==5)
        {
            const int Wave=M->GetCurrentWave();
            if(Wave==2)UGameplayStatics::SetGlobalTimeDilation(this,1.f);
            const FIntPoint Sites[]={{4,-2},{6,-1},{4,-1},{4,0},{4,1},
                {8,0},{8,1},{8,2},{8,3},{8,4},
                {6,3},{7,4},{6,4},{5,4},{4,-3}};
            ClickCommand(1,FVector2D::ZeroVector);
            for(int I=0;I<5;I++)
            {
                auto Site=Sites[Wave*5+I];
                Orders.Add(Frame(Site.X,Site.Y));
            }
            CaptureStage=2;CaptureTime=0;
        }
        else if(CaptureStage==2 && M->GetRollsLeft()==0)
        {
            SelectTowerSlot(M->GetCurrentWave()==0?1:0);
            if(M->GetCurrentWave()==2)
            {
                Cam->Zoom(.82f);
                Cam->MoveTo(Frame(3,3));
                CaptureStage=6;CaptureTime=0;
                return;
            }
            CaptureStage=3;CaptureTime=0;
        }
        else if(CaptureStage==6 && CaptureTime>1.0f)
        {
            Cam->LookAtPoint(Frame(5,1));
            GardenVideo::Record(GetWorld());
            CaptureStage=3;CaptureTime=0;
        }
        else if(CaptureStage==3 && CaptureTime>(M->GetCurrentWave()==2?1.6f:.4f))
        {
            ClickCommand(M->GetCurrentWave()==0?9:7,FVector2D::ZeroVector);
            UE_LOG(LogTemp,Display,TEXT("GardenMovie wave=%d rocks=%d lives=%d"),M->GetCurrentWave(),M->Rocks.Num(),M->GetLives());
            SelectedWorldTower.Reset();
            Cam->MoveTo(Frame(3,3));
            CaptureStage=M->GetCurrentWave()>=3?4:1;CaptureTime=0;
        }
        else if(CaptureStage==4)
        {
            // Follow the lead creep through the first bend.
            const float Ease=FMath::SmoothStep(2.f,10.f,CaptureTime);
            Cam->LookAtPoint(Entrance+FVector(640-85*Ease,128+33*Ease,0));
            if(M->InBuildPhase() || M->IsGameOver() || CaptureTime>65)
            {
                UE_LOG(LogTemp,Display,TEXT("GardenMovie third wave ended active=%d lives=%d"),M->GetActiveCreepCount(),M->GetLives());
                CaptureStage=5;CaptureTime=0;
            }
        }
        else if(CaptureStage==5 && CaptureTime>1.1f)
        {
            GardenVideo::Finish(GetWorld());
            ++CaptureStage;
            FPlatformMisc::RequestExit(false);
        }
        else if(CaptureStage<4 && CaptureTime>120)
        {
            UE_LOG(LogTemp,Error,TEXT("GardenMovie blocked stage=%d"),CaptureStage);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenMaze")))
    {
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        if(Film && CaptureStage>0)GardenVideo::Grab();
        const auto Start=SeedSporeBoard::Snap(M->GetActiveRoute()[0]);
        if(CaptureStage==0 && CaptureTime>1.5)
        {
            SelectedWorldTower=M->PreviewMaze();
            if(Film)GardenVideo::Record(GetWorld());
            Cam->MoveTo(Start+FVector(5*128,4*128,0));
            Cam->LookAtPoint(Start+FVector(920,270,0));
            Cam->Zoom(1.12f);
            CaptureStage=1;CaptureTime=0;
        }
        else if(CaptureStage==1 && CaptureTime>2.5)Shot(TEXT("MazeSelected"));
        else if(CaptureStage==2 && CaptureTime>.4)
        {
            SelectedWorldTower.Reset();
            ++CaptureStage;CaptureTime=0;
        }
        else if(CaptureStage==3 && CaptureTime>4.2)Shot(TEXT("MazeWide"));
        else if(CaptureStage==4 && CaptureTime>2.8)Shot(TEXT("MazeVolley"));
        else if(CaptureStage==5 && CaptureTime>.4)
        {
            Cam->LookAtPoint(Start+FVector(826,360,0));
            Cam->Zoom(.76f);
            ++CaptureStage;CaptureTime=0;
        }
        else if(CaptureStage==6 && CaptureTime>1.9)Shot(TEXT("MazeClose"));
        else if(CaptureStage==7 && CaptureTime>1.4)Shot(TEXT("MazeFire"));
        else if(CaptureStage==8 && CaptureTime>1.7)Shot(TEXT("MazeTurn"));
        else if(CaptureStage==9 && CaptureTime>.4)
        {
            Cam->Zoom(1.4f);
            Cam->LookAtPoint(Start+FVector(1060,300,0));
            ++CaptureStage;CaptureTime=0;
        }
        else if(CaptureStage==10 && CaptureTime>1.2)Shot(TEXT("MazeOverview"));
        else if(CaptureStage==11 && CaptureTime>.4)
        {
            if(Film)GardenVideo::Finish(GetWorld());
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(CaptureStage==0 && FParse::Param(FCommandLine::Get(),TEXT("GardenLineup")))
    {
        CaptureStage=17;
        ClickCommand(31,FVector2D::ZeroVector);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenLessonCheck")))
    {
        if(CaptureStage==0 && !M->QuickGuide)
        {
            M->QuickGuide=true;
            TourPage=PlantTour; TourTime=0;
            DisableInput(this);
            return;
        }
        if(CaptureStage==21 && CaptureTime>.23f && !TouchDetails.IsValid())
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide/InspectTip.png")),true,false);
            CaptureStage=22;
            return;
        }
        if(CaptureStage==22)
        {
            if(CaptureTime>.68f){ClickCommand(10,{});CaptureStage=21;CaptureTime=0;}
            return;
        }
        if(CaptureStage==4 && CaptureTime>.25f && CaptureTime<.4f)
        {
            static bool CapturedPlant=false;
            if(!CapturedPlant)
            {
                CapturedPlant=true;
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide/SelectedPlant.png")),true,false);
            }
        }
        if(CaptureStage==5 && CaptureTime>.37f && GoalPage==0)
        {
            ClickCommand(80,{});
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide/RecipeInspect.png")),true,false);
        }
        if(CaptureStage>=4 && CaptureStage<=11 && CaptureTime>.65f)
        {
            if(CaptureStage==4)
            {
                if(!M->WaitingForGarden){StartNextWave();CaptureTime=0;return;}
                if(M->Coach==ASeedSporeDefenseGameMode::ECoach::PickPlant){ClickCommand(171,{});CaptureTime=0;return;}
                ClickCommand(172,{});ClickCommand(64,{});
            }
            if(CaptureStage==5 && CaptureTime<1.2f)
            {
                if(GoalPage==0)ClickCommand(80,{});
                return;
            }
            if(CaptureStage==5){StartNextWave();ClickCommand(64,{});}
            if(CaptureStage==6){StartNextWave();ClickCommand(75,{});}
            if(CaptureStage==7){StartNextWave();ClickCommand(76,{});}
            UE_LOG(LogTemp,Display,TEXT("Lesson stage=%d waiting=%d garden=%d shop=%d viewed=%d"),CaptureStage,M->WaitingForGarden,InventoryOpen,ShopOpen,M->ViewedTips);
            if(CaptureStage==8)
            {
                if(M->CanBeginDefense()) UE_LOG(LogTemp,Error,TEXT("Wave available before Field guide"));
                ClickCommand(31,{});
            }
            if(CaptureStage==9)
            {
                ClickCommand(31,{});
                CaptureStage=10;CaptureTime=0;
                return;
            }
            if(CaptureStage==10)
            {
                Shot(TEXT("StartSpotlight"));
                return;
            }
            if(CaptureStage==11)
            {
                ClickCommand(96,{});
                UE_LOG(LogTemp,Display,TEXT("Lesson launch wave=%d viewed=%d intro=%d"),M->GetCurrentWave(),M->ViewedTips,int(M->QuickGuide));
                CaptureStage=12;CaptureTime=0;return;
            }
            Shot(*FString::Printf(TEXT("Lesson%d"),CaptureStage));
            return;
        }
        if(CaptureStage==12)
        {
            if(!M->InBuildPhase()){M->CombatSpeed=4;return;}
            if(CaptureTime>.5)Shot(TEXT("LessonSpeed"));
            return;
        }
        if(CaptureStage>=13 && CaptureStage<=16)
        {
            if(CaptureTime<.75)return;
            if(CaptureStage==13){ClickCommand(60,{});Shot(TEXT("LessonHedge"));}
            else if(CaptureStage==14){ClickCommand(174,{});Shot(TEXT("LessonRemove"));}
            else
            {
                if(CaptureStage==15){ClickCommand(175,{});Shot(TEXT("LessonFarewell"));return;}
                ClickCommand(176,{});
                UE_LOG(LogTemp,Display,TEXT("Lesson completed coach=%d hedges=%d rolls=%d"),int(M->Coach),M->Rocks.Num(),M->GetRollsLeft());
                FPlatformMisc::RequestExit(false);
            }
            return;
        }
        if(CaptureStage>=4 && CaptureStage<=11)return;
    }
    if(CaptureStage==0 && CaptureTime>3) Shot(TEXT("Opening"));
    else if(CaptureStage==1 && CaptureTime>.5)
    {
        ClickCommand(1,FVector2D::ZeroVector);
        const auto& Lane=M->GetActiveRoute();
        const auto P=SeedSporeBoard::Snap(Lane[1]+(Lane[2]-Lane[1])*.33);
        for(auto Offset:{FVector(-2,3,0),FVector(-1,3,0),FVector(0,3,0),FVector(1,3,0),FVector(3,2,0)})
            Orders.Add(SeedSporeBoard::Snap(P+Offset*SeedSporeBoard::Cell));
        if(bTouchMode) PlantStand=GetPawn()->GetActorLocation();
        ++CaptureStage;CaptureTime=0;
    }
    else if(CaptureStage==2 && ((!M->GetRollsLeft() && CaptureTime>4) || CaptureTime>11))
    {
        FString Product;
        for(int32 I=0;I<M->Draft.Num();++I)
            if(M->CanMerge(M->Draft[I].Get(),2,Product)){SelectTowerSlot(I);break;}
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenRecipe"))) SelectTowerSlot(1);
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenTipCheck"))) M->QuickGuide=true;
        CaptureTime=0; CaptureStage=21;
    }
    else if(CaptureStage==21 && CaptureTime>.7f)
    {
        CaptureStage=2;
        Shot(TEXT("Draft"));
    }
    else if(FParse::Param(FCommandLine::Get(),TEXT("GardenConfirm")) && CaptureStage>=3 && CaptureStage<20)
    {
        if(CaptureTime<=.55f)return;
        if(CaptureStage==3){M->Draft.Reset();++CaptureStage;CaptureTime=0;}
        else if(CaptureStage==4)Shot(TEXT("Placed"));
        else if(CaptureStage==5){ClickCommand(9,{});++CaptureStage;CaptureTime=0;}
        else if(CaptureStage==6)Shot(TEXT("Preview"));
        else if(CaptureStage==7)
        {
            ClickCommand(185,{});
            const auto Old=SelectedWorldTower->GetTowerId();
            ClickCommand(9,{});
            ClickCommand(184,{});
            UE_LOG(LogTemp,Display,TEXT("GardenConfirm before=%s after=%s"),*Old,*SelectedWorldTower->GetTowerId());
            ++CaptureStage;CaptureTime=0;
        }
        else if(CaptureStage==8)Shot(TEXT("Result"));
        else FPlatformMisc::RequestExit(false);
    }
    else if(CaptureStage==3 && CaptureTime>.65f)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenTipCheck"))){FPlatformMisc::RequestExit(false);return;}
        FString Product;
        bool Pair=M->CanMerge(SelectedWorldTower.Get(),2,Product);
        ClickCommand(FParse::Param(FCommandLine::Get(),TEXT("GardenRecipe"))?9:(Pair?7:6),FVector2D::ZeroVector);
        UE_LOG(LogTemp,Display,TEXT("GardenCheck pair=%d target=%s kept=%s"),Pair,*Product,SelectedWorldTower.IsValid()?*SelectedWorldTower->GetTowerId():TEXT("None"));
        CaptureTime=0;++CaptureStage;
    }
    else if(CaptureStage==4 && CaptureTime>.8 && ((SelectedWorldTower.IsValid() && SelectedWorldTower->GetBeamTime()>.2f)||CaptureTime>5)) Shot(TEXT("Defense"));
    else if(CaptureStage==5 && CaptureTime>4)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenInventory"))) InventoryOpen=true;
        Shot(TEXT("Combat"));
        CaptureStage=70;
    }
    else if(CaptureStage==710 && CaptureTime>.6f) FPlatformMisc::RequestExit(false);
    else if(CaptureStage==70 && CaptureTime>.6f)
    {
        InventoryOpen=false;
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenShopCheck")))
        {
            ClickCommand(75,FVector2D::ZeroVector);
            Shot(TEXT("WaveShop"));
            CaptureStage=710;
            return;
        }
        if(M->Rocks.Num() && M->Rocks[0].IsValid())
        {
            FVector2D At;
            ProjectWorldLocationToScreen(M->Rocks[0]->GetActorLocation()+FVector(0,0,35),At,true);
            PickDefense(At);
        }
        ClickCommand(60,FVector2D::ZeroVector);
        CaptureStage=71;CaptureTime=0;
    }
    else if(CaptureStage==71 && CaptureTime>.45f)
    {
        Shot(TEXT("Rock"));
    }
    else if(CaptureStage==72 && CaptureTime>.5f)
    {
        ClickCommand(61,FVector2D::ZeroVector);
        ClickCommand(60,FVector2D::ZeroVector);
        UE_LOG(LogTemp,Display,TEXT("GardenCheck clear=%d speed=%d"),M->Rocks.Num(),M->CombatSpeed);
        CaptureStage=6;CaptureTime=0;
    }
    else if(CaptureStage==6 && (M->InBuildPhase() || CaptureTime>77))
    {
        ClickCommand(2,FVector2D::ZeroVector);
        UE_LOG(LogTemp,Display,TEXT("GardenCheck second draft rolls=%d quality=%d"),M->GetRollsLeft(),M->GetQualityLevel());
        Shot(TEXT("Intermission"));
    }
    else if(CaptureStage==7 && CaptureTime>1)
    {
        ClickCommand(31,FVector2D::ZeroVector);
        ClickCommand(34,FVector2D::ZeroVector);
        ++CaptureStage;CaptureTime=0;
    }
    else if(CaptureStage==8 && CaptureTime>.7f) Shot(TEXT("FieldGuide"));
    else if(CaptureStage==9 && CaptureTime>.35f)
    {
        ClickCommand(32,FVector2D::ZeroVector);
        ClickCommand(43,FVector2D::ZeroVector);
        ++CaptureStage;CaptureTime=0;
    }
    else if(CaptureStage==10 && CaptureTime>.65f) Shot(TEXT("Seeds"));
    else if(CaptureStage==11 && CaptureTime>.3f)
    {
        ClickCommand(35,FVector2D::ZeroVector);
        ClickCommand(41,FVector2D::ZeroVector);
        ++CaptureStage;CaptureTime=0;
    }
    else if(CaptureStage==12 && CaptureTime>.65f) Shot(TEXT("Spores"));
    else if(CaptureStage==13 && CaptureTime>.4f)
    {
        ClickCommand(33,FVector2D::ZeroVector);
        ClickCommand(56,FVector2D::ZeroVector);
        CaptureTime=0;++CaptureStage;
    }
    else if(CaptureStage==14 && CaptureTime>.5f) Shot(TEXT("SeedTowers"));
    else if(CaptureStage==15 && CaptureTime>.4f)
    {
        ClickCommand(34,FVector2D::ZeroVector);
        ClickCommand(38,FVector2D::ZeroVector);
        CaptureTime=0;++CaptureStage;
    }
    else if(CaptureStage==16 && CaptureTime>.5f) Shot(TEXT("Upgrades"));
    else if(CaptureStage==17 && CaptureTime>.3f)
    {
        ClickCommand(31,FVector2D::ZeroVector);
        SelectedWorldTower.Reset();
        auto Center=SeedSporeBoard::Snap(M->GetActiveRoute()[0])+FVector(1190,2810,0);
        M->PreviewCast(Center);
        auto* CameraPawn=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        CameraPawn->SetActorLocation(Center);
        CameraPawn->SetActorHiddenInGame(true);
        CameraPawn->Zoom(1.06f);
        CameraPawn->LookAtPoint(Center);
        CaptureTime=0;++CaptureStage;
    }
    else if(CaptureStage==18 && CaptureTime>.26f) Shot(TEXT("Sprouting"));
    else if(CaptureStage==19 && CaptureTime>1.45f) Shot(TEXT("Lineup"));
    else if(CaptureStage==20 && CaptureTime>.4f)
    {
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        Cam->Zoom(1.08f);
        M->PreviewCast(M->CastCenter,0);
        CaptureStage=22;CaptureTime=0;
    }
    else if(CaptureStage==22 && CaptureTime>1.45f) Shot(TEXT("GrowthA"));
    else if(CaptureStage==23 && CaptureTime>.38f)
    {
        M->PreviewCast(M->CastCenter,1);
        ++CaptureStage;CaptureTime=0;
    }
    else if(CaptureStage==24 && CaptureTime>1.45f)Shot(TEXT("GrowthB"));
    else if(CaptureStage==25 && CaptureTime>.38f)
    {
        M->PreviewCast(M->CastCenter,2);
        ++CaptureStage;CaptureTime=0;
    }
    else if(CaptureStage==26 && CaptureTime>1.5f)Shot(TEXT("Hybrids"));
    else if(CaptureStage==27 && CaptureTime>.38f)
    {
        M->PreviewCast(M->CastCenter,3);
        ++CaptureStage;CaptureTime=0;
    }
    else if(CaptureStage==28 && CaptureTime>1.5f)Shot(TEXT("SporeCast"));
    else if((CaptureStage==29 || CaptureStage==31 || CaptureStage==33 || CaptureStage==35) && CaptureTime>.4f)
    {
        M->PreviewCast(M->CastCenter,4+(CaptureStage-29)/2);
        ++CaptureStage;CaptureTime=0;
    }
    else if(CaptureStage==30 && CaptureTime>1.5f) Shot(TEXT("Evolution"));
    else if(CaptureStage==32 && CaptureTime>1.5f) Shot(TEXT("EvolutionB"));
    else if(CaptureStage==34 && CaptureTime>1.5f) Shot(TEXT("Orchard"));
    else if(CaptureStage==36 && CaptureTime>1.5f) Shot(TEXT("Elders"));
    else if(CaptureStage==37 && CaptureTime>.4f)
    {
        CastChecked<ASeedSporeDefensePawn>(GetPawn())->Zoom(.79f);
        M->PreviewCast(M->CastCenter,8);
        ++CaptureStage;CaptureTime=0;
    }
    else if(CaptureStage==38 && CaptureTime>1.6f) Shot(TEXT("Bloodroot"));
    else if(CaptureStage==39 && CaptureTime>.4f) FPlatformMisc::RequestExit(false);
}
#endif
