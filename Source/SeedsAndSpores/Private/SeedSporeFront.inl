void ASeedSporeDefenseController::MenuBack()
{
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
    auto* Rules=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>();
    if(!Rules || !Audio) return;
    if(Front==EFront::Entering)
    {
        if(Key!=3020)return;
        Front=EFront::Playing;
        Audio->SetMenuMusic(false);
        UGameplayStatics::SetGamePaused(this,false);
        bool FinishedGuide=false;
        GConfig->GetBool(TEXT("Garden"),TEXT("QuickGuideComplete"),FinishedGuide,GGameUserSettingsIni);
        #if WITH_EDITOR
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenMenuCheck"))) FinishedGuide=false;
#endif
        Rules->QuickGuide=false;
        Rules->ViewedTips=0;
        PlantPromptAt=FPlatformTime::Seconds();
        if((Rules->bSchool || !FinishedGuide) && Rules->GetActiveRoute().Num()>=2)
        {
            MazeSlide=0; TourPage=Rules->bSchool?-1:0; TourTime=0;
            bContact[0]=bContact[1]=bSteer=bGesture=false;
            DisableInput(this);
        }
        else Audio->GardenSound(TEXT("GroveStart"));
        return;
    }
    const auto Prev=Front;
    if(Front==EFront::Title && Key>=3001)InviteTutorial=false;
    const bool School=Front==EFront::Title && Key==3017;
    const bool Solo=Front==EFront::Solo || School;
    if(Front==EFront::Playing && Key==3000)
    {
        FromRun=true;
        Front=EFront::Pause;
        bSteer=false;
        UGameplayStatics::SetGamePaused(this,true);
    }
    else if(Front==EFront::Title && Key==3015)
    {
        UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
        return;
    }
    else if(Front==EFront::Title && Key==3001) Front=EFront::Solo;
    else if(Front==EFront::Title && Key==3002){Front=EFront::Multi;MultiChoice=0;}
    else if((Front==EFront::Pause || Front==EFront::Title) && Key==3003) Front=EFront::Options;
    else if(Front==EFront::Pause && Key==3008) Front=EFront::Leave;
    else if(Front==EFront::Leave && Key==3009)
    {
        UGameplayStatics::SetGamePaused(this,false);
        UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/Maps/SeedSporeArena")));
        return;
    }
    else if((Solo && (School||Key==3005||Key==3006)) || (Front==EFront::Pause && (Key==3004||Key==3007)))
    {
        if(Solo)
        {
            if((Rules->GetModeName()==TEXT("Race"))!=(Key==3006)) Rules->CycleMode();
            Rules->bSchool=School;
            CenterLane();
            TrackedRecipe=PreviewRecipe=INDEX_NONE;
            Front=EFront::Entering;
            Audio->FadeMenuMusic();
            Audio->GardenSound(TEXT("GardenStart"));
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
