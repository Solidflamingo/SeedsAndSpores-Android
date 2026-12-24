// Exercise the actual buttons, gestures, board actions and combat in mobile preview.
if(FParse::Param(FCommandLine::Get(),TEXT("GardenSchoolCheck")))
{
    using Page=ASeedSporeDefenseController::EFront;
    static double Since=FPlatformTime::Seconds(),Last=Since;
    static int Steps=0,Swipes=0,LastShot=-1;
    const double Time=FPlatformTime::Seconds();
    if(Time-Last>55 || Steps>100 || Time-Since>245)
    {
        UE_LOG(LogTemp,Error,TEXT("School stalled: round %d rolls %d key %d reason %s"),M->GetCurrentWave(),M->GetRollsLeft(),PC->NextLesson(M).Key,*PC->SiteError);
        FPlatformMisc::RequestExit(false);
    }
    const bool Intro=PC->TourTime>=0;
    const bool TitlePage=PC->Front==Page::Title;
    if(!Intro && M->bSchool && PC->Front==Page::Playing && !M->InBuildPhase())M->CombatSpeed=4;
    const int Action=TitlePage?3017:PC->Front!=Page::Playing?0:Intro?97+PC->TourPage:
        GuideOpen?31:PC->PendingRecipe!=INDEX_NONE?184:PC->NextLesson(M).Key;
    if(Action && Time-Last>(TitlePage?2.6:Intro?.49:Action==96?1.85:.42))
    {
        const auto* Match=Buttons.FindByPredicate([&](const auto& B){return B.Value==Action && (Action!=31 || B.Key.GetSize().X<700);});
        if(Match && CommandAt(Match->Key.GetCenter())==Action)
        {
            const auto P=Match->Key.GetCenter();
            if(LastShot!=Steps && (Steps==0 || Steps==6 || Steps==8 || Steps==9 || Steps==10 || Steps==17 || Action==184 || Steps==19 || Action==2704 || Action==9 || Action==2703 || Action==96 || Steps==12 || Steps==20 || Steps==22))
            {
                LastShot=Steps;
                const FString Shot=FString::Printf(TEXT("School%d.png"),Steps);
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/Shot),true,false);
                Last=Time-(TitlePage?2.5:Intro?.39:Action==96?1.75:.32);
            }
            else
            {
                UE_LOG(LogTemp,Display,TEXT("School step %d action %d wave %d lives %d kept %s"),Steps,Action,M->GetCurrentWave(),M->GetLives(),M->CoachPlant.IsValid()?*M->CoachPlant->GetTowerId():TEXT("none"));
                if(Action==96)
                {
                    const int N=M->GetCurrentWave();
                    if(M->GetLives()!=25)UE_LOG(LogTemp,Error,TEXT("School lost lives before wave %d"),N+1);
                    static const TCHAR* const Expected[]={TEXT("h03U"),TEXT("h00T"),TEXT("h03X"),TEXT("h01O"),TEXT("h00R")};
                    if(N>4 || !M->CoachPlant.IsValid() || M->CoachPlant->GetTowerId()!=Expected[N])
                        UE_LOG(LogTemp,Error,TEXT("School unexpected plant on wave %d"),N+1);
                    if(N==4)for(int Row=0;Row<5;++Row)
                    {
                        const auto At=M->GetActiveRoute()[1]+FVector(1-Row%2,3+2*Row,0)*SeedSporeBoard::Cell;
                        if(!M->Ground.ContainsByPredicate([&](const FVector& Spot){return FVector::Dist2D(Spot,At)<10;}))
                            UE_LOG(LogTemp,Error,TEXT("School path skipped gap %d"),Row);
                    }
                }
                ++Steps;Last=Time;
                if(Action==2703)
                {
                    if(M->GetCurrentWave()!=5 || M->IsGameOver())UE_LOG(LogTemp,Error,TEXT("School defense failed"));
                    FPlatformMisc::RequestExit(false);
                }
                else if(PC->bTouchMode)
                {
                    const bool Swipe=Action==98 && Swipes<5;
                    const FVector A=Swipe?FVector(720,400,0):FVector(P,0);
                    PC->TouchStartAt(ETouchIndex::Touch1,A);
                    PC->TouchEndAt(ETouchIndex::Touch1,Swipe?A+FVector(Swipes++==1?410:-410,0,0):A);
                }
                else PC->ClickCommand(Action,P);
            }
        }
    }
}
