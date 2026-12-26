        static int Frame=0;
        ++Frame;
        auto Shot=[&](const TCHAR* Name){
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/Name),true,false);
        };
        auto Click=[&](int Id)
        {
            const auto* Control=Buttons.FindByPredicate([&](const auto& B){return B.Value==Id && CommandAt(B.Key.GetCenter())==Id;});
            if(!Control){UE_LOG(LogTemp,Error,TEXT("History control missing %d"),Id);return;}
            PC->ClickCommand(Id,Control->Key.GetCenter());
        };
        if(Frame==35)
        {
            if(M->GetModeName()!=TEXT("Classic"))M->CycleMode();
            M->PreviewMaze();
            M->EndReviewRun();
        }
        using ETestScene=ASeedSporeDefenseController::EScene;
        if(PC->Scene==ETestScene::Defeat)
        {
            static int Sample=0;
            const float Times[]={2.72f,4.84f,6.2f};
            if(Sample<3 && PC->SceneAge>=Times[Sample])
            {
                if(!PC->GetPawn()->GetActorLocation().Equals(PC->KeeperStart,1.))
                    {UE_LOG(LogTemp,Error,TEXT("Defeat moved the keeper"));}
                Shot(*FString::Printf(TEXT("Loss%d.png"),Sample++));
            }
        }
        static int Ticks=0;
        if(++Ticks>1400){UE_LOG(LogTemp,Error,TEXT("History timeout"));FPlatformMisc::RequestExit(false);}
        if(Frame==94 && (PC->Scene!=ETestScene::Results || PC->SceneAge<.95f))--Frame;
        if(Frame==126 && PC->Scene!=ETestScene::None)--Frame;
        if((PC->Scene==ETestScene::Defeat || PC->Scene==ETestScene::Arrival) && FMath::Abs(PC->SceneAge-1.3f)<.017f)
            Shot(PC->Scene==ETestScene::Defeat?TEXT("LastPet.png"):TEXT("Welcome.png"));
        if(Frame==95)
        {
            if(!PC->BookSaved || PC->Book->Games[0].Points()!=57181)UE_LOG(LogTemp,Error,TEXT("Score error"));
            Shot(TEXT("FinalScore.png"));
        }
        if(Frame==99)Click(3031);
        if(Frame==102){Shot(TEXT("CheckMaze.png"));if(Buttons.Num()!=2)UE_LOG(LogTemp,Error,TEXT("Inspection controls"));}
        if(Frame==103)Click(64);
        if(Frame==104){if(!PC->InventoryOpen)UE_LOG(LogTemp,Error,TEXT("Postgame garden closed")); Shot(TEXT("EndGarden.png"));}
        if(Frame==105)Click(64);
        if(Frame==107)Click(3000);
        if(Frame==110)Click(20);
        if(Frame==127)
        {
            if(M->IsGameOver() || M->RunDamage || M->BugsDefeated || M->ClearedWaves)UE_LOG(LogTemp,Error,TEXT("Restart failure"));
            PC->Book=nullptr;
            PC->Front=ASeedSporeDefenseController::EFront::Title;
            PC->MenuChanged=PC->MenuEpoch=FPlatformTime::Seconds()-5;
            PC->FrontCommand(3001);
        }
        if(Frame==159)Shot(TEXT("SoloBook.png"));
        if(Frame==179)Click(3018);
        if(Frame==210)
        {
            if(!PC->MazePhoto || !PC->Book || PC->Book->Games[0].Points()!=57181)UE_LOG(LogTemp,Error,TEXT("History save failed"));
            Shot(TEXT("RunBook.png"));
        }
        if(Frame==222)Click(3022);
        if(Frame==246)Shot(TEXT("RunPhoto.png"));
        if(Frame==258)
        {
            UE_LOG(LogTemp,Display,TEXT("Run book checked"));
            FPlatformMisc::RequestExit(false);
        }
