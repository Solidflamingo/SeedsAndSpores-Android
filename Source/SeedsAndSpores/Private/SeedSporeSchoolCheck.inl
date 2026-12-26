// Exercise the actual buttons, gestures, board actions and combat in mobile preview.
if(FParse::Param(FCommandLine::Get(),TEXT("GardenSchoolCheck")))
{
    using Page=ASeedSporeDefenseController::EFront;
    static double Since=FPlatformTime::Seconds(),Last=Since;
    static int Steps=0,LastShot=-1;
    const double Time=FPlatformTime::Seconds();
    if(Time-Last>95 || Steps>140 || Time-Since>395)
    {
        UE_LOG(LogTemp,Error,TEXT("School stalled: round %d rolls %d key %d reason %s"),M->GetCurrentWave(),M->GetRollsLeft(),PC->NextLesson(M).Key,*PC->SiteError);
        FPlatformMisc::RequestExit(false);
    }
    const bool Intro=PC->TourTime>=0;
    if(PC->TrimTime>0)
    {
        static int Stroke=0;
        if(Stroke<4 && PC->TrimTime>=.16f+Stroke*.135f)
        {
            const FString Name=FString::Printf(TEXT("Trim%d.png"),Stroke++);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/Name),true,false);
        }
    }
    const bool TitlePage=PC->Front==Page::Title;
    // Default to the speed the player gets from tapping Speed once.
    if(!Intro && !M->ExhibitionWave && M->bSchool && PC->Front==Page::Playing && !M->InBuildPhase() && PC->SchoolSpeed && FParse::Param(FCommandLine::Get(),TEXT("SchoolFastCheck")))M->CombatSpeed=4;
    if(!Intro && M->bSchool && PC->LessonBloom() && PC->RevealTime>1.52f && PC->RevealTime<1.84f)
    {
        static int SeenWave=-1;
        if(SeenWave!=M->GetCurrentWave())
        {
            SeenWave=M->GetCurrentWave();
            const FString Shot=FString::Printf(TEXT("%sBloom%d.png"),FParse::Param(FCommandLine::Get(),TEXT("PhoneLesson"))?TEXT("Phone"):TEXT("School"),SeenWave);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/Shot),true,false);
        }
    }
    if(PC->FusionSpore && PC->Fusing() && PC->RevealTime>=0)
    {
        static int GrowthShot=0;
        const float Times[]={.06f,.38f,.83f,1.24f};
        if(GrowthShot<UE_ARRAY_COUNT(Times) && PC->RevealTime>=Times[GrowthShot])
        {
            const auto File=FString::Printf(TEXT("Colony%d.png"),GrowthShot++);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/File),true,false);
        }
    }
    if(PC->FusionSpore && PC->Fusing() && PC->RevealTime<0)
    {
        static int StrikeShot=0;
        const float Marks[]={.64f,.83f,1.04f,1.28f*PC->FusionSeeds.Num()+.82f};
        const TCHAR* Names[]={TEXT("Windup.png"),TEXT("Impact.png"),TEXT("Tamp.png"),TEXT("WaterSpore.png")};
        if(StrikeShot<UE_ARRAY_COUNT(Marks) && PC->FusionTime>=Marks[StrikeShot])
        {
            const auto File=FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/Names[StrikeShot++];
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(File),true,false);
        }
    }
    if(PC->FusionSeeds.Num()==2 && PC->FusionRecipe==INDEX_NONE)
    {
        static int KickShot=0;
        const float Times[]={1.16f,1.56f,2.31f};
        const TCHAR* Names[]={TEXT("Boot.png"),TEXT("Flight.png"),TEXT("Poof.png")};
        if(KickShot<UE_ARRAY_COUNT(Times) && PC->FusionTime>=Times[KickShot])
        {
            const auto File=FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/Names[KickShot++];
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(File),true,false);
        }
    }
    if(PC->FusionSeeds.Num()==3 && PC->FusionTime>1.02f && PC->FusionTime<1.19f)
    {
        static int InFlight=-1;
        if(InFlight!=M->GetCurrentWave())
        {
            InFlight=M->GetCurrentWave();
            const FString Shot=FString::Printf(TEXT("%sFlight%d.png"),FParse::Param(FCommandLine::Get(),TEXT("PhoneLesson"))?TEXT("Phone"):TEXT("School"),InFlight);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/Shot),true,false);
        }
    }
    if(PC->FusionSeeds.Num()==3)
    {
        static int SeenShots[5]={};
        const int Round=M->GetCurrentWave();
        const float T=PC->FusionTime;
        const float Times[]={.74f,5.57f,6.48f};
        for(int I=0;I<3 && Round>=0 && Round<5;++I)
            if(T>=Times[I] && !(SeenShots[Round]&(1<<I)))
            {
                SeenShots[Round]|=1<<I;
                const FString Shot=FString::Printf(TEXT("SchoolFusion%d_%d.png"),Round,I);
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/Shot),true,false);
            }
    }
    const int Action=TitlePage?3017:PC->Front!=Page::Playing?0:Intro?97+PC->TourPage:
        GuideOpen?(GuideTour==1?33:GuideTour==2?54:31):(PC->PendingRecipe!=INDEX_NONE || !PC->PendingUpgrade.IsEmpty())?184:PC->NextLesson(M).Key;
    static bool TestedPan=false,GoldShot=false;
    static bool SawHint=false,Dragged=false;
    if(M->bSchool && PC->bTouchMode && M->GetCurrentWave()==1 && !M->InBuildPhase())
    {
        if(!SawHint && PC->CameraHintAge>.52f)
        {
            SawHint=true;
            if(Action!=0 || PC->CameraHintFade>=0)UE_LOG(LogTemp,Error,TEXT("Camera hint skipped or overlapping"));
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide/CameraHint.png")),true,false);
        }
        if(Action==60 && PC->CameraHintFade<PC->CameraHintSeconds)
            UE_LOG(LogTemp,Error,TEXT("Speed appeared before the camera hint faded"));
        if(!Dragged && PC->CameraHintAge>2.15f && !FParse::Param(FCommandLine::Get(),TEXT("SkipHintDrag")))
        {
            Dragged=true;
            if(PC->CameraHintFade>=0.f)UE_LOG(LogTemp,Error,TEXT("Camera hint timed out without a gesture"));
            const FVector A(Canvas->SizeX*.68,Canvas->SizeY*.51,0);
            PC->TouchStartAt(ETouchIndex::Touch1,A);
            PC->TouchEndAt(ETouchIndex::Touch1,A);
            if(PC->CameraHintFade>=0.f)UE_LOG(LogTemp,Error,TEXT("Tap dismissed camera hint"));
            PC->TouchStartAt(ETouchIndex::Touch1,A);
            if(FParse::Param(FCommandLine::Get(),TEXT("HintPinch")))
            {
                PC->TouchStartAt(ETouchIndex::Touch2,A-FVector(200,0,0));
                PC->TouchEndAt(ETouchIndex::Touch2,A-FVector(180,150,0));
                PC->TouchEndAt(ETouchIndex::Touch1,A);
            }
            else PC->TouchEndAt(ETouchIndex::Touch1,A+FVector(42,0,0));
            if(PC->CameraHintFade<0.f){UE_LOG(LogTemp,Error,TEXT("Gesture did not dismiss camera hint"));}
            else UE_LOG(LogTemp,Display,TEXT("Camera hint dismissed by gesture"));
            for(int Expected:{2,4,8,16,1})
            {
                M->CycleSpeed();
                if(M->PlaySpeed()!=Expected)UE_LOG(LogTemp,Error,TEXT("Unexpected speed, wanted %d"),Expected);
            }
        }
    }
    if(!GoldShot && !PC->GoldFloats.IsEmpty() && Time-PC->GoldFloats[0].At>.16)
    {
        GoldShot=true;
        const FString Shot=FParse::Param(FCommandLine::Get(),TEXT("PhoneLesson"))?TEXT("PhoneGold.png"):TEXT("SchoolGold.png");
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/Shot),true,false);
    }
    if(!TestedPan && Action==2700 && !Intro && PC->bTouchMode && Time-Last>.30)
    {
        TestedPan=true;
        const auto Before=Gardener->GetFocus();
        const float Initial=Gardener->GetViewWidth();
        const FVector A(Canvas->SizeX*.4,Canvas->SizeY*.50,0),B=A+FVector(250,0,0);
        PC->TouchStartAt(ETouchIndex::Touch1,A);
        PC->TouchEndAt(ETouchIndex::Touch1,A-FVector(100,0,0));
        const bool Pan=FVector::Dist2D(Before,Gardener->GetFocus())>10;
        PC->TouchStartAt(ETouchIndex::Touch1,A);
        PC->TouchStartAt(ETouchIndex::Touch2,B);
        PC->TouchEndAt(ETouchIndex::Touch2,B+FVector(100,0,0));
        PC->TouchEndAt(ETouchIndex::Touch1,A);
        const bool Zoom=Gardener->GetViewWidth()<Initial;
        if(!Pan || !Zoom || !PC->LessonManual || !PC->GetOrders().IsEmpty())
            UE_LOG(LogTemp,Error,TEXT("School gestures pan=%d zoom=%d manual=%d"),Pan,Zoom,PC->LessonManual);
        PC->ClickCommand(2706,{});
        Last=Time;
    }
    const bool SporeDemo=Action==2716;
    if(SporeDemo)
    {
        static int Shot=0;
        if(PC->LessonAge>.35f && (!PC->LessonView || PC->LessonModels.Num()!=3 || M->GetActiveCreepCount() || M->GetLives()!=25 || !PC->SchoolMovedSpore))
            UE_LOG(LogTemp,Error,TEXT("Advanced spore demonstration failed"));
        const float Moments[]={.4f,1.58f,2.54f,3.1f,4.02f};
        if(Shot<UE_ARRAY_COUNT(Moments) && PC->LessonAge>=Moments[Shot])
        {
            const bool Phone=FParse::Param(FCommandLine::Get(),TEXT("PhoneLesson"));
            const auto File=FString::Printf(TEXT("%sTrap%d.png"),Phone?TEXT("Phone"):TEXT("Tablet"),Shot++);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/File),true,false);
        }
    }
    const bool PoppyDemo=Action==2704 && M->GetCurrentWave()==4;
    if(PoppyDemo)
    {
        static int Shot=0;
        const float Times[]={.51f,1.55f,2.61f};
        if(Shot<UE_ARRAY_COUNT(Times) && PC->LessonAge>=Times[Shot])
        {
            const auto File=FString::Printf(TEXT("FourPoppies%d.png"),Shot++);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/File),true,false);
        }
        FString PreviewPair;
        if(PC->LessonAge>.2f && (!PC->LessonView || M->Draft.Num()!=5 || !M->CanMerge(PC->GetSelectedWorldTower(),2,PreviewPair)))
            UE_LOG(LogTemp,Error,TEXT("Poppy example did not preserve the original pair"));
    }
    if(Intro)
    {
        const bool Phone=FParse::Param(FCommandLine::Get(),TEXT("PhoneLesson"));
        static int Shot=0;
        const int Pages[]={-3,-2,-2,-2,-1,-1,0,0,0,1,1,2,2};
        const float Moments[]={.8f,1.2f,3.3f,5.2f,1.7f,4.7f,1.7f,4.8f,6.3f,2.5f,5.0f,1.0f,3.5f};
        if(Shot<UE_ARRAY_COUNT(Pages) && PC->TourPage==Pages[Shot] && PC->TourTime>=Moments[Shot])
        {
            const auto File=FString::Printf(TEXT("%sRoll%d.png"),Phone?TEXT("Phone"):TEXT("Tablet"),Shot++);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/File),true,false);
        }
    }
    static bool TestedRecovery=false;
    if(Action==17 && !TestedRecovery && FParse::Param(FCommandLine::Get(),TEXT("RagwortRecovery")))
    {
        TestedRecovery=true;
        PC->SelectedWorldTower.Reset();
        UE_LOG(LogTemp,Display,TEXT("Testing lost Silver Ragwort selection"));
        return;
    }
    static bool ReturningToMenu=false;
    if(!ReturningToMenu && PC->MenuReturnFade>=.54f)
    {
        ReturningToMenu=true;
        UE_LOG(LogTemp,Display,TEXT("School menu fade reached %.2fs"),PC->MenuReturnFade);
    }
    if(ReturningToMenu && TitlePage && PC->MenuReturnFade<0.f)
    {
        UE_LOG(LogTemp,Display,TEXT("School completed and returned to the title"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    const bool Watching=(Action==2705 && PC->SchoolStatPage==3 && PC->RangeTime<2.35f) || (SporeDemo && PC->LessonAge<4.23f) || (PoppyDemo && PC->LessonAge<3.36f) || (Action==2703 && !M->IsGameOver() && PC->FinaleTime<10.15f) ||
        (Intro && (PC->TourFade>=0.f || (Action==94 && PC->TourTime<3.5f) ||
        (Action==95 && PC->TourTime<7.2f) || (Action==96 && PC->TourTime<8.0f) || (Action==97 && PC->TourTime<7.f) || (Action==98 && PC->TourTime<6.f) || (Action==99 && PC->TourTime<5.f)));
    if(!Watching && Action && Time-Last>(TitlePage?2.6:Intro?.49:Action==2708?2.74:Action==96?1.85:.42))
    {
        const auto* Match=Buttons.FindByPredicate([&](const auto& B){return B.Value==Action && CommandAt(B.Key.GetCenter())==Action && (Action!=31 || B.Key.GetSize().X<700);});
        if(Match && CommandAt(Match->Key.GetCenter())==Action)
        {
            const auto P=Match->Key.GetCenter();
            if(Intro && Action==94 && (M->ExhibitionWave!=37 || M->GetActiveCreepCount()<1 || Gardener->GetViewWidth()<SeedSporeBoard::MaxViewWidth-1.f))
                UE_LOG(LogTemp,Error,TEXT("Welcome live battle missing"));
            if(Intro && (Action==95 || Action==96) &&
                (M->Rocks.Num()!=4 || M->GetRollsLeft()!=0 || !M->CoachPlant.IsValid() || M->CoachPlant->GetTowerId()!=TEXT("h001") ||
                (Action==96 && (M->ExhibitionWave!=1 || M->GetActiveCreepCount()<1))))
                UE_LOG(LogTemp,Error,TEXT("First roll demonstration missing at %d"),Action);
            if(Intro && Action==96 && M->CoachPlant.IsValid() && M->CoachPlant->GetKills()<1)
                UE_LOG(LogTemp,Error,TEXT("Bluebell did not defeat any bugs in the defence lesson"));
            if(PC->InventoryOpen && PC->bTouchMode && (Action==187 || Action==64) && LastShot!=Steps)
            {
                // Tap the missing ingredient in the footer before pinning and before closing.
                const float Scale=Match->Key.GetSize().Y/46.f;
                const FVector2D Icon=P+FVector2D(397-(Action==187?844:1026),498-41)*Scale;
                const int Recipe=PC->FirstPin();
                const int PageBefore=PC->GoalPage;
                const int HitId=CommandAt(Icon);
                PC->TouchStartAt(ETouchIndex::Touch1,FVector(Icon,0));
                PC->TouchEndAt(ETouchIndex::Touch1,FVector(Icon,0));
                if(HitId!=-1 || !PC->InventoryOpen || PC->SchoolGarden || PC->FirstPin()!=Recipe || PC->GoalPage!=PageBefore)
                    {UE_LOG(LogTemp,Error,TEXT("Garden ingredient tap escaped the panel at %d"),Action);}
                else UE_LOG(LogTemp,Display,TEXT("Garden ingredient stayed open at %d"),Action);
            }
            if(LastShot!=Steps)
            {
                LastShot=Steps;
                if(Intro && Action==98 && (M->Rocks.Num()!=8 || !M->CoachPlant.IsValid() || M->CoachPlant->GetTowerId()!=TEXT("h005") || M->ExhibitionWave!=5))
                    UE_LOG(LogTemp,Error,TEXT("Second roll demo missing Poppy, hedges or live wave"));
                if(Intro && Action==99 && M->GetLives()!=24)
                    UE_LOG(LogTemp,Error,TEXT("Grove lesson did not cost exactly one life"));
                if(!Intro && Action==2720 && (M->GetLives()!=25 || M->ExhibitionWave || M->Rocks.Num() || M->GetActiveCreepCount() || M->GetGold()!=10 || M->RunDamage!=0 || M->GetRollsLeft()!=5))
                    UE_LOG(LogTemp,Error,TEXT("Exhibition left state in the first lesson"));
                if(M->GetCurrentWave()==3 && M->WaveReady &&
                    Action==2704 && (!M->CoachPlant.IsValid() || PC->SelectedWorldTower!=M->CoachPlant))
                    UE_LOG(LogTemp,Error,TEXT("The pinned seed should stay selected after Keep"));
                if(Action==2702 && (!M->CoachPlant.IsValid() || M->CoachPlant->GetTowerId()!=TEXT("h01A") || PC->SelectedWorldTower==M->CoachPlant))
                    UE_LOG(LogTemp,Error,TEXT("Unexpected plant recovery prompt"));
                const FString Shot=FString::Printf(TEXT("%s%d.png"),FParse::Param(FCommandLine::Get(),TEXT("PhoneLesson"))?TEXT("Phone"):TEXT("School"),Steps);
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/Shot),true,false);
                Last=Time-(TitlePage?2.5:Intro?.39:Action==2708?2.64:Action==96?1.75:.32);
            }
            else
            {
                UE_LOG(LogTemp,Display,TEXT("School step %d action %d wave %d lives %d kept %s"),Steps,Action,M->GetCurrentWave(),M->GetLives(),M->CoachPlant.IsValid()?*M->CoachPlant->GetTowerId():TEXT("none"));
                static int SilverGold=-1;
                if(!Intro && Action==17)
                {
                    SilverGold=M->GetGold();
                    if(!M->CoachPlant.IsValid() || PC->SelectedWorldTower!=M->CoachPlant ||
                       M->CoachPlant->GetTowerId()!=TEXT("h01A") || SilverGold<M->GetUpgradeCost(TEXT("h01A"),TEXT("h02O")))
                        UE_LOG(LogTemp,Error,TEXT("Silver Ragwort was not selected and ready to upgrade"));
                }
                if(!Intro && Action==2717)
                {
                    UE_LOG(LogTemp,Display,TEXT("Silver upgrade gold %d -> %d"),SilverGold,M->GetGold());
                    if(SilverGold-M->GetGold()!=M->GetUpgradeCost(TEXT("h01A"),TEXT("h02O")) ||
                       !M->CoachPlant.IsValid() || M->CoachPlant->GetTowerId()!=TEXT("h02O"))
                        UE_LOG(LogTemp,Error,TEXT("Silver upgrade did not complete at the advertised price"));
                }
                if(!Intro && Action==2700 && !PC->bRelocating && M->GetRollsLeft()<5 && !(M->GetCurrentWave()==5 && M->GetRollsLeft()==4) && FVector::Dist2D(PC->PlantStand,Gardener->GetActorLocation())>10)
                    UE_LOG(LogTemp,Error,TEXT("School keeper stepped out early"));
                if(Action==96 && !Intro)
                {
                    FString Tiles;
                    for(const auto& Point:M->Ground)
                    {
                        const FVector Cell=(Point-M->SidewinderCrossing())/SeedSporeBoard::Cell;
                        if(Cell.Y>8.)break;
                        Tiles+=FString::Printf(TEXT(" (%d,%d)"),FMath::RoundToInt(Cell.X),FMath::RoundToInt(Cell.Y));
                    }
                    UE_LOG(LogTemp,Display,TEXT("School route %d%s"),M->GetCurrentWave()+1,*Tiles);
                    const int N=M->GetCurrentWave();
                    const auto SavedPlant=PC->SelectedWorldTower;
                    const auto SavedHedge=PC->SelectedRock;
                    int Checks=0,Misses=0;
                    auto Probe=[&](FVector Site,bool Hedge){
                        for(double DX:{-.49,.49})for(double DY:{-.49,.49})
                        {
                            FVector2D Pt;
                            const FVector Foot=SeedSporeBoard::Snap(Site);
                            if(PC->ProjectWorldLocationToScreen(Foot+FVector(DX,DY,0)*SeedSporeBoard::Cell,Pt,true))
                            {
                                PC->PickDefense(Pt);
                                ++Checks;
                                const auto* Found=Hedge?static_cast<AActor*>(PC->SelectedRock.Get()):static_cast<AActor*>(PC->SelectedWorldTower.Get());
                                if(!Found || SeedSporeBoard::Snap(Found->GetActorLocation())!=Foot)++Misses;
                            }
                        }
                    };
                    for(const auto& Hedge:M->Rocks)if(Hedge.IsValid())Probe(Hedge->GetActorLocation(),true);
                    if(M->CoachPlant.IsValid())Probe(M->CoachPlant->GetActorLocation(),false);
                    PC->SelectedWorldTower=SavedPlant;PC->SelectedRock=SavedHedge;
                    UE_LOG(LogTemp,Display,TEXT("School tile corners %d"),Checks);
                    if(Misses || Checks<4)UE_LOG(LogTemp,Error,TEXT("School missed corners %d"),Misses);
                    if(M->GetLives()!=25)UE_LOG(LogTemp,Error,TEXT("School lost lives before wave %d"),N+1);
                    static const TCHAR* const Expected[]={TEXT("h001"),TEXT("e000"),TEXT("h03X"),TEXT("h02O"),TEXT("h00C"),TEXT("n000")};
                    if(N>5 || !M->CoachPlant.IsValid() || M->CoachPlant->GetTowerId()!=Expected[N])
                        UE_LOG(LogTemp,Error,TEXT("School unexpected plant on wave %d"),N+1);
                    if(N==5 && (!PC->SchoolMovedSpore || !M->CoachPlant.IsValid() ||
                        !M->Ground.ContainsByPredicate([&](const FVector& Q){return FVector::Dist2D(Q,M->CoachPlant->GetActorLocation())<10.;})))
                        UE_LOG(LogTemp,Error,TEXT("Fire Coral not on the live route"));
                    if(N!=3)
                    {
                        int Passes=0;
                        for(const auto& Pnt:M->Ground)
                            if(FVector::Dist2D(Pnt,M->SidewinderCrossing())<10)++Passes;
                        if(N>0 && Passes!=2)UE_LOG(LogTemp,Error,TEXT("School crossing visits %d wave %d"),Passes,N+1);
                    }
                    if(N==2 || N==4)
                    {
                        // One guided turn through each gap and two visits to the crossing.
                        const FIntPoint Turns[]={{1,-1},{0,0},{-1,1},{1,3},{-1,5}};
                        const int RequiredTurns=N==2?2:5;
                        int Turn=0;
                        for(const auto& Waypoint:M->Ground)
                        {
                            if(FVector::Dist2D(Waypoint,M->GetActiveRoute()[2])<10)break;
                            const auto At=M->SidewinderCrossing()+FVector(Turns[Turn].X,Turns[Turn].Y,0)*SeedSporeBoard::Cell;
                            if(FVector::Dist2D(Waypoint,At)<10 && ++Turn==RequiredTurns)break;
                        }
                        if(Turn!=RequiredTurns)UE_LOG(LogTemp,Error,TEXT("School missed maze turn %d"),Turn);
                    }
                }
                ++Steps;Last=Time;
                if(Action==2703)
                {
                    if(PC->ReturnRouteRound!=5 || PC->RingPage!=6 || !PC->SchoolSporeRuleSeen || !PC->SchoolUpgradeSeen || PC->SchoolSporePage!=2 || PC->LessonBug || PC->LessonTrap || !PC->SchoolRecapDone || PC->LessonView || !PC->SchoolOddsSeen || PC->SchoolRouteSeen!=5 || !PC->SchoolGarden || !PC->SchoolGuide || !PC->SchoolShop || !PC->SchoolSpeed || !PC->PinLessonDone || !PC->FeeLessonDone || M->GetQualityLevel()!=2 || M->GetCurrentWave()!=6 || M->IsGameOver() || M->ExhibitionWave!=39 || M->GetActiveCreepCount()<1 || Gardener->GetViewWidth()<SeedSporeBoard::MaxViewWidth-1.f || M->GetLives()!=25)UE_LOG(LogTemp,Error,TEXT("School defense failed"));
                }
                if(PC->bTouchMode)
                {
                    const FVector A(P,0);
                    PC->TouchStartAt(ETouchIndex::Touch1,A);
                    PC->TouchEndAt(ETouchIndex::Touch1,A);
                }
                else PC->ClickCommand(Action,P);
            }
        }
    }
}
