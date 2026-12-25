// The guided intro uses the same planting, keeping, pathfinding and combat
// as a regular roll. Hold the finished board until the player presses Next.
void ASeedSporeDefenseController::FrameFirstRoll(ASeedSporeDefenseGameMode* Mode,ASeedSporeDefensePawn* Keeper,float Dt)
{
    const double Unit=SeedSporeBoard::Cell;
    const auto Middle=SeedSporeBoard::Snap(Mode->GetActiveRoute()[1]+FVector(-1,4,0)*Unit);
    int32 W=0,H=0;
    GetViewportSize(W,H);
    const double Aspect=double(W)/FMath::Max(H,1);
    const double Back=TourPage==DefenceTour?(ReducedMotion?1.:FMath::SmoothStep(.0,1.4,double(TourTime))):0.;
    const double Width=Unit*FMath::Lerp(FMath::Max(8.6,4.35*Aspect),FMath::Max(10.,6.65*Aspect),Back);
    Keeper->Zoom(Width/Keeper->GetViewWidth());
    Keeper->LookAtPoint(Middle+FVector(.63*Back,.31-.64*Back,0)*Unit-FVector(0,.042*Width,0));

    if(TourPage==PlantTour)
    {
        const int Index=5-Mode->GetRollsLeft();
        const auto Plot=Middle+FVector(Index-2,0,0)*Unit;
        auto Stand=Plot+FVector(-.12,-.97,0)*Unit;
        Stand.Z=TourKeeper.Z;
        if(Index<5)
        {
            if(Index==0 && !TourDug)Keeper->SetActorLocation(Stand);
            const float PlantAt=.85f+Index*.78f;
            if(TourTime<PlantAt-.23f)Keeper->MoveTo(Stand);
            else if(!TourDug)
            {
                Keeper->StopPlanting();
                Keeper->FacePlant(Plot);
                Keeper->PlantSeed();
                TourDug=true;
            }
            if(TourTime>=PlantAt)
            {
                if(Mode->TryPlaceTower({},Plot))TourDug=false;
                else {UE_LOG(LogTemp,Warning,TEXT("First roll demo could not plant at %s"),*Plot.ToString()); AdvanceIntro();return;}
            }
        }
        else
        {
            const auto Aside=Middle+FVector(3.69,-.95,0)*Unit;
            if(FVector::Dist2D(Keeper->GetActorLocation(),Aside)>8.)Keeper->MoveTo(Aside);
            else Keeper->FacePlant(Middle+FVector(Unit,0,0));
            if(TourTime>=5.76f && Mode->Draft.IsValidIndex(3))Mode->Keep(Mode->Draft[3].Get());
        }
    }
    Keeper->MoveKeeper(Dt);
}

void ASeedSporeDefenseController::AdvanceIntro()
{
    auto* Rules=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    auto* Keeper=Cast<ASeedSporeDefensePawn>(GetPawn());
    if(!Rules || !Keeper)return;
    if(TourPage==WelcomeTour)
    {
        Rules->LeaveWelcome();
        TourKeeper=Keeper->GetActorLocation();
        Keeper->StopPlanting();
        TourDug=false;
    }
    else if(TourPage==PlantTour && Rules->WaveReady)
    {
        Rules->DemonstrateDefence();
        if(!Rules->ExhibitionWave)TourPage=DefenceTour;
    }
    else if(TourPage==PlantTour)TourPage=DefenceTour;
    if(TourPage==DefenceTour)
    {
        Rules->LeaveWelcome();
        Keeper->StopPlanting();
        Keeper->SetActorLocation(TourKeeper);
        Keeper->FacePlant(Rules->GetActiveRoute()[1]);
        SeedRewardAt=-10.;
    }
    ++TourPage;
    TourTime=0;
    TourFade=-1.f;
    if(TourPage==1 && Rules->bSchool)MazeSlide=2;
}
