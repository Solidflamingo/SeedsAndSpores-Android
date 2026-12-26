void ASeedSporeDefenseController::MenuBack()
{
    if(auto* Room=Cast<ASeedSporeDefenseHUD>(GetHUD());Room && Room->LocalRoom)
    {
        if(Front==EFront::Multi){ClickCommand(3049,{});return;}
        if(Room->Visiting){ClickCommand(2960,{});return;}
    }
    if(Front==EFront::Title)
        if(auto* Guide=Cast<ASeedSporeDefenseHUD>(GetHUD());Guide && Guide->GuideOpen){ClickCommand(31,{});return;}
    if(Scene==EScene::Inspect && InventoryOpen){ToggleInventory();return;}
    if(Scene!=EScene::None){ClickCommand(3000,{});return;}
    if(!PendingUpgrade.IsEmpty()){PendingUpgrade.Reset();return;}
    if(PendingRecipe!=INDEX_NONE){PendingRecipe=INDEX_NONE;return;}
    if(Front==EFront::Playing)
    {
        if(auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD());Panel && Panel->GuideOpen){ClickCommand(31,{});return;}
        if(InventoryOpen || ShopOpen || bTargeting || bRelocating || bBuilding || bRemove){TouchCancel();return;}
        FrontCommand(3000);
    }
    else FrontCommand(3004);
}

void ASeedSporeDefenseController::FrontCommand(int32 Key)
{
    if(Key==3019)return;
    auto* Rules=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>();
    if(!Rules || !Audio) return;
    if(Front==EFront::Entering)
    {
        if(Key!=3020)return;
        Front=EFront::Playing;
        Audio->SetMenuMusic(false);
        UGameplayStatics::SetGamePaused(this,false);
        Rules->QuickGuide=false;
        Rules->ViewedTips=0;
        PlantPromptAt=FPlatformTime::Seconds();
        if(Rules->bSchool && Rules->FullGrove() && Rules->GetActiveRoute().Num()>=2)
        {
            TourPage=WelcomeTour; TourTime=0;
            bContact[0]=bContact[1]=bSteer=bGesture=false;
            DisableInput(this);
        }
        else Stage(EScene::Arrival);
        return;
    }
    const auto Prev=Front;

    const bool School=Front==EFront::Title && Key==3017;
    const bool Race=Front==EFront::Multi && Key==3026;
    const bool Solo=Front==EFront::Solo || School || Race;
    if(Front==EFront::Playing && Key==3000)
    {
        FromRun=true;
        Front=EFront::Pause;
        bSteer=false;
        UGameplayStatics::SetGamePaused(this,true);
    }
#if !PLATFORM_IOS
    else if(Front==EFront::Title && Key==3015)
    {
        UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
        return;
    }
#endif
    else if(Front==EFront::Title && Key==3002) Front=EFront::Multi;
    else if(Front==EFront::Title && Key==3001) Front=EFront::Solo;
    else if(Front==EFront::Solo && Key==3018){ShowRun(0);Front=EFront::History;}
    else if(Front==EFront::History)
    {
        if(Key==3004){if(PhotoLarge)PhotoLarge=false;else {Front=EFront::Solo;MazePhoto=nullptr;}}
        else if(Key==3020 || Key==3021)ShowRun(RunPage+(Key==3020?-1:1));
        else if(Key==3022 && MazePhoto)PhotoLarge=!PhotoLarge;
        else if(Key==3023 || Key==3024)PlantPage=FMath::Max(0,PlantPage+(Key==3023?-1:1));
        else return;
    }
    else if((Front==EFront::Pause || Front==EFront::Title || Front==EFront::Solo) && Key==3003)
    {
        SettingsFromSolo=Front==EFront::Solo;
        Front=EFront::Options;
    }
    else if(Front==EFront::Options && SettingsFromSolo && Key==3004){SettingsFromSolo=false;Front=EFront::Solo;}
    else if(Front==EFront::Pause && Key==3008) Front=EFront::Leave;
    else if(Front==EFront::Leave && Key==3009)
    {
        UGameplayStatics::SetGamePaused(this,false);
        UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/Maps/SeedSporeArena")));
        return;
    }
    else if((Solo && (Race||School||Key==3005||Key==3006)) || (Front==EFront::Pause && (Key==3004||Key==3007)))
    {
        if(Solo)
        {
            if(Rules->GetModeName()==TEXT("Race")) Rules->CycleMode();
            Rules->bSchool=School;
            if(!School)
            {
                using Tier=ASeedSporeDefenseGameMode::EGardenTier;
                if(Race)Rules->StartGardenRace();
                else Rules->StartGarden(Key==3006?Tier::Medium:Tier::Easy);
            }
            CenterLane();
            ResetPins();
            Front=EFront::Entering;
            Audio->FadeMenuMusic();
            Audio->GardenSound(TEXT("OrchardEnter"));
        }
        else
        {
            Front=EFront::Playing;
            UGameplayStatics::SetGamePaused(this,false);
        }
    }
    else if(Front==EFront::Multi && (Key==3005 || Key==3006)) MultiChoice=Key;
    else if(Key==3004 && Front!=EFront::Title) Front=FromRun?EFront::Pause:EFront::Title;
    else if(Front==EFront::Options && Key>=3010 && Key<=3016 && Key!=3015)
    {
        if(Key<=3011) Audio->MusicLevel=FMath::Clamp(Audio->MusicLevel+(Key==3010?-1:1),0,5);
        else if(Key<=3013) Audio->EffectsLevel=FMath::Clamp(Audio->EffectsLevel+(Key==3012?-1:1),0,5);
        else if(Key==3016)
        {
            ShowPathArrows=!ShowPathArrows;
            GConfig->SetBool(TEXT("Garden"),TEXT("ShowPathArrows"),ShowPathArrows,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
            Audio->GardenSound(TEXT("BudClick"));
            return;
        }
        else ReducedMotion=!ReducedMotion;
        Audio->ApplyLevels();
        GConfig->SetInt(TEXT("Garden"),TEXT("Music"),Audio->MusicLevel,GGameUserSettingsIni);
        GConfig->SetInt(TEXT("Garden"),TEXT("Effects"),Audio->EffectsLevel,GGameUserSettingsIni);
        GConfig->SetBool(TEXT("Garden"),TEXT("ReducedMotion"),ReducedMotion,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    else return;
    if(Prev!=Front) MenuChanged=FPlatformTime::Seconds();
    if(Front!=EFront::Entering)Audio->GardenSound(TEXT("BudClick"));
    UE_LOG(LogTemp,Display,TEXT("GardenMenu page=%d mode=%s paused=%d"),int32(Front),*Rules->GetModeName(),UGameplayStatics::IsGamePaused(this));
}
