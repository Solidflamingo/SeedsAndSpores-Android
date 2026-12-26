// The guided intro uses the same planting, keeping, pathfinding and combat
// as a regular roll. Hold the finished board until the player presses Next.
void ASeedSporeDefenseController::FrameFirstRoll(ASeedSporeDefenseGameMode* Mode,ASeedSporeDefensePawn* Keeper,float Dt)
{
    const double Unit=SeedSporeBoard::Cell;
    int32 W=0,H=0;
    GetViewportSize(W,H);
    const double Aspect=double(W)/FMath::Max(H,1);
    if(TourPage==GroveTour)
    {
        Keeper->Zoom(Unit*FMath::Max(12.,9.95*Aspect)/Keeper->GetViewWidth());
        Keeper->LookAtPoint(Mode->HeartBase+FVector(0.,-.4,0)*Unit-FVector(0,.042*Keeper->GetViewWidth(),0));
        return;
    }
    const bool More=TourPage>=SecondRollTour;
    const auto Crossing=SeedSporeBoard::Snap(Mode->SidewinderCrossing());
    const auto Middle=Crossing+(More?FVector(2,1,0):FVector(-2,-1,0))*Unit;
    const double Back=(TourPage==DefenceTour || TourPage==MazeTour)?(ReducedMotion?1.:FMath::SmoothStep(.0,1.4,double(TourTime))):0.;
    const double Width=Unit*(More?FMath::Lerp(FMath::Max(11.,6.4*Aspect),FMath::Max(12.,7.85*Aspect),Back):
        FMath::Lerp(FMath::Max(8.6,4.35*Aspect),FMath::Max(11.,7.25*Aspect),Back));
    Keeper->Zoom(Width/Keeper->GetViewWidth());
    const FVector Focus=More?Crossing+FVector(1.-Back,.88-.88*Back,0)*Unit:Middle+FVector(1.4*Back,.31-.55*Back,0)*Unit;
    Keeper->LookAtPoint(Focus-FVector(0,.042*Width,0));

    if(TourPage==PlantTour || TourPage==SecondRollTour)
    {
        const int Index=5-Mode->GetRollsLeft();
        const auto Plot=Middle+FVector(Index-2,0,0)*Unit;
        auto Stand=Plot+FVector(-.12,-.97,0)*Unit;
        Stand.Z=TourKeeper.Z;
        if(Index<5)
        {
            if(Index==0 && !TourDug)Keeper->SetActorLocation(Stand);
            const float PlantAt=(1.13f+Index*1.12f)/1.11f;
            if(TourTime<PlantAt-PlantDuration)Keeper->MoveTo(Stand);
            else if(!TourDug)
            {
                Keeper->StopPlanting();
                Keeper->FacePlant(Plot);
                Keeper->StartPour(Plot);
                TourDug=true;
            }
            if(TourTime>=PlantAt)
            {
                if(Mode->TryPlaceTower({},Plot))TourDug=false;
                else {UE_LOG(LogTemp,Warning,TEXT("First roll demo could not plant at %s"),*Plot.ToString()); TourPage=GroveTour; AdvanceIntro();return;}
            }
        }
        else
        {
            const auto Aside=Middle+FVector(3.34,-.95,0)*Unit;
            const int Pick=More?0:3;
            if(FVector::Dist2D(Keeper->GetActorLocation(),Aside)>8.)Keeper->MoveTo(Aside);
            else Keeper->FacePlant(Middle+FVector((Pick-2)*Unit,0,0));
            if(TourTime>=6.85f/1.11f && Mode->Draft.IsValidIndex(Pick))Mode->Keep(Mode->Draft[Pick].Get());
        }
    }
    Keeper->MoveKeeper(Dt);
}

void ASeedSporeDefenseController::AdvanceIntro()
{
    auto* Rules=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    auto* Keeper=Cast<ASeedSporeDefensePawn>(GetPawn());
    if(!Rules || !Keeper)return;
    if(TourPage==WelcomeTour)Rules->LeaveWelcome();
    else if(TourPage==PlantTour || TourPage==SecondRollTour)
    {
        Rules->DemonstrateDefence();
        if(!Rules->ExhibitionWave)TourPage=GroveTour;
    }
    else if(TourPage==DefenceTour)
    {
        Rules->NextTeachingRoll();
        TourDug=false;
    }
    else if(TourPage==MazeTour)Rules->DemonstrateGrove();
    if(TourPage==GroveTour)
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
}
