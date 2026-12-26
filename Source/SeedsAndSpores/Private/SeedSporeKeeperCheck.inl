    // Record the in-game runner from the side, front and gameplay angle.
    // Advance locomotion once per rendered sample even on slow capture PCs.
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenStrideStudy")))
    {
        auto* Runner=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        if(CaptureTime<.85f || !Runner->MapCamera.IsValid())return;
        constexpr int Samples=90;
        const int View=CaptureStage/Samples;
        const int Frame=CaptureStage%Samples;
        if(View==3){FPlatformMisc::RequestExit(false);return;}
        const double Unit=SeedSporeBoard::Cell;
        if(!Frame)
        {
            // Run toward the key light for the frontal view.
            Runner->SetActorLocation(FVector((View==1?1.:-9.)*Unit,3*Unit,SeedSporeBoard::SoilZ));
            Runner->RunTo(FVector((View==1?-10.:2.)*Unit,3*Unit,SeedSporeBoard::SoilZ));
            for(int Warm=0;Warm<20;++Warm)Runner->MoveKeeper(1.f/60.f);
        }
        Runner->MoveKeeper(1.f/60.f);
        const FRotator ViewAngle=View==0?FRotator(-9,-90,0):View==1?FRotator(-13,9,0):FRotator(-SeedSporeBoard::CameraDownAngle,-90,0);
        const double Width=SeedSporeBoard::BuilderWidth*(View==2?2.86:2.62);
        const FVector Aim=Runner->GetActorLocation()+FVector(0,0,.655*SeedSporeBoard::BuilderWidth);
        Runner->MapCamera->GetCameraComponent()->SetOrthoWidth(Width);
        Runner->MapCamera->SetActorLocationAndRotation(Aim-ViewAngle.Vector()*(Width*.5/tan(FMath::DegreesToRadians(.5*SeedSporeBoard::GardenFov))),ViewAngle);
        const auto File=FString::Printf(TEXT("Step%03d.png"),CaptureStage++);
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/StrideStudy")/File),false,false);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenStrideCheck")))
    {
        auto* Runner=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        if(CaptureTime<.75f)return;
        if(!CaptureStage)
        {
            Runner->Zoom(6*SeedSporeBoard::Cell/Runner->GetViewWidth());
            Runner->RunTo(Runner->GetActorLocation()+FVector(8,2,0)*SeedSporeBoard::Cell);
            ++CaptureStage;
            return;
        }
        if(CaptureStage==17)
            Runner->RunTo(Runner->GetActorLocation()+FVector(-1,7,0)*SeedSporeBoard::Cell);
        if(CaptureStage==36)Runner->StopPlanting();
        if(CaptureStage>47){FPlatformMisc::RequestExit(false);return;}
        Runner->LookAtPoint(Runner->GetActorLocation());
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/FString::Printf(TEXT("Stride%d.png"),CaptureStage++)),true,false);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenBossCheck")))
    {
        auto Capture=[&](const FString& Name){
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/(Name+TEXT(".png"))),true,false);
            ++CaptureStage;
        };
        if(!CaptureStage && CaptureTime>.5f)
        {
            M->CurrentWaveNumber=14;
            M->WaveReady=true;M->RollsLeft=0;M->CombatSpeed=8;
            for(int I=0;I<M->GetReferenceData()->GetTestCount();++I)
            {
                const auto* Row=M->GetReferenceData()->GetTestRecord(I);
                if(Row->GetStringField(TEXT("mode"))==M->GetModeName() && Row->GetNumberField(TEXT("after"))==14)
                    {M->PendingTest=I;break;}
            }
            Capture(TEXT("BossReady"));
            CaptureTime=0;
        }
        else if(CaptureStage==1 && CaptureTime>.45f)
        {
            M->BeginDefense();++CaptureStage;CaptureTime=0;
        }
        else if(CaptureStage==2 && CaptureTime>4.9f)
        {
            if(!M->IsTestWave() || M->GetActiveCreepCount())UE_LOG(LogTemp,Error,TEXT("Boss early start"));
            Capture(TEXT("BossCard"));
        }
        else if(CaptureStage==3 && M->IntroLeft<1.31f)Capture(TEXT("BossCave"));
        else if(CaptureStage==4 && M->IntroLeft<=0)
        {
            if(auto* Bug=M->EnteringBoss.Get())
            {
                Bug->ReceiveHit(12750.f);
                if(M->RunDamage!=0 || !Bug->IsAlive())UE_LOG(LogTemp,Error,TEXT("Boss early credit"));
                Capture(TEXT("BossHits"));
            }
        }
        else if(CaptureStage==5 && CaptureTime>9.2f)
        {
            if(auto* Bug=M->EnteringBoss.Get())
                for(int I=0;I<1000 && Bug->IsAlive();++I)Bug->AdvanceCombat(.5f);
            ++CaptureStage;
        }
        else if(CaptureStage==6 && M->BankLeft<.8f)Capture(TEXT("BossBank"));
        else if(CaptureStage==7 && M->BankLeft<=0)
        {
            if(M->RunDamage!=12750 || M->GetLives()!=25 || !M->InBuildPhase())UE_LOG(LogTemp,Error,TEXT("Boss settlement failed"));
            UE_LOG(LogTemp,Display,TEXT("Boss settlement %.0f lives %d"),M->RunDamage,M->GetLives());
            FPlatformMisc::RequestExit(false);
        }
        if(CaptureTime>15.f){UE_LOG(LogTemp,Error,TEXT("Boss test stalled"));FPlatformMisc::RequestExit(false);}
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenWalkCheck")))
    {
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        const auto Gate=SeedSporeBoard::Snap(M->GetActiveRoute()[0]);
        const auto Dest=Gate+FVector(13,6,0)*SeedSporeBoard::Cell;
        static FVector Origin;
        if(CaptureStage==0 && CaptureTime>.7f)
        {
            PinnedRecipes={0,1,2};
            Origin=Cam->GetActorLocation();
            Cam->LookAtPoint(Dest);
            Cam->RunTo(Dest);
            CaptureTime=0;CaptureStage=1;
        }
        else if(CaptureStage==1 && CaptureTime>.16f)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide/RunTarget.png")),true,false);
            ++CaptureStage;
        }
        else if(CaptureStage==2 && CaptureTime>.6f)
        {
            if(FVector::Dist2D(Origin,Cam->GetActorLocation())<10)UE_LOG(LogTemp,Error,TEXT("No pre-wave movement"));
            BuildHere();
            Origin=Cam->GetActorLocation();
            Cam->RunTo(Dest+FVector(SeedSporeBoard::Cell,0,0));
            ++CaptureStage;
        }
        else if(CaptureStage==3 && CaptureTime>1.f)
        {
            if(!IsBuilding() || FVector::Dist2D(Origin,Cam->GetActorLocation())>1)UE_LOG(LogTemp,Error,TEXT("Movement during planting"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenKeepCheck")))
    {
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        if(CaptureStage==0 && CaptureTime>.65f)
        {
            const auto Gate=SeedSporeBoard::Snap(M->GetActiveRoute()[0]);
            for(int I=0;I<5;++I)
                if(!M->TryPlaceTower({},Gate+FVector(10+I,6,0)*SeedSporeBoard::Cell))
                {UE_LOG(LogTemp,Error,TEXT("Keep site unavailable"));FPlatformMisc::RequestExit(false);return;}
            SelectTowerSlot(2);
            Cam->Zoom(7*SeedSporeBoard::Cell/Cam->GetViewWidth());
            CaptureTime=0;CaptureStage=1;
        }
        else if(CaptureStage==1 && CaptureTime>1.f)
        {
            ClickCommand(6,{});
            CaptureTime=0;CaptureStage=2;
        }
        else if(CaptureStage>=2)
        {
            static double Peak=0;
            if(SelectedWorldTower.IsValid())
                Peak=FMath::Max(Peak,double(SelectedWorldTower->FlightCrown()->GetComponentLocation().Z-SelectedWorldTower->StemBase().Z));
            const float Marks[]={.035f,.12f,.23f,.5f};
            if(CaptureStage<6 && CaptureTime>=Marks[CaptureStage-2])
            {
                const FString File=FString::Printf(TEXT("KeepPose%d.png"),CaptureStage++);
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/File),true,false);
            }
            if(CaptureTime>1.2f)
            {
                UE_LOG(LogTemp,Display,TEXT("Keep peak %.3f tiles"),Peak/SeedSporeBoard::Cell);
                if(Peak<.20*SeedSporeBoard::Cell || !SelectedWorldTower.IsValid() || !M->WaveReady || M->Rocks.Num()!=4 || SelectedWorldTower->KeepAge>=0 ||
                   !SelectedWorldTower->FlightCrown()->GetComponentLocation().Equals(SelectedWorldTower->StemBase(),.5))
                    UE_LOG(LogTemp,Error,TEXT("Keep did not settle"));
                FPlatformMisc::RequestExit(false);
            }
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenKeeperCheck")))
    {
        struct FCase {TArray<FString> Parts; FString Output; int Recipe=-1,Count=0,Upgrade=-1; bool Roll=false;};
        static TArray<FCase> Cases;
        auto* Data=M->GetReferenceData();
        if(Cases.IsEmpty())
        {
            for(int I=0;I<Data->GetRecipeCount();++I)
            {
                const auto* Row=Data->GetRecipeRecord(I);
                FCase C;
                C.Recipe=I;
                C.Output=Row->GetStringField(TEXT("id"));
                Row->TryGetStringArrayField(TEXT("required"),C.Parts);
                TArray<FString> Alt;
                Row->TryGetStringArrayField(TEXT("plus_one_of"),Alt);
                if(Alt.Num())C.Parts.Add(Alt[0]);
                C.Roll=Row->GetStringField(TEXT("category"))==TEXT("Basic slate");
                if(!C.Roll)Cases.Add(C);
                if(!C.Parts.ContainsByPredicate([](const FString& Id){return Id.StartsWith(TEXT("n00"));}))
                {
                    C.Roll=true;
                    Cases.Add(C);
                }
            }
            for(int I=0;I<Data->GetUpgradeLinkCount();++I)
            {
                const auto* Row=Data->GetUpgradeLinkRecord(I);
                FCase C;
                C.Parts.Add(Row->GetStringField(TEXT("source")));
                C.Output=Row->GetStringField(TEXT("target"));
                C.Upgrade=M->GetUpgradeTargets(C.Parts[0]).IndexOfByKey(C.Output);
                if(C.Upgrade>=0)Cases.Add(C);
            }
            for(const auto& Id:Data->GetTowerIds())for(int N:{2,4})
            {
                FCase C;
                if(!Data->TryResolveEqualMerge(Id,N,C.Output))continue;
                C.Parts.Init(Id,N);C.Count=N;C.Roll=true;Cases.Add(C);
            }
        }
        if(CaptureStage>=Cases.Num())
        {
            UE_LOG(LogTemp,Display,TEXT("Keeper checked %d cases"),Cases.Num());
            FPlatformMisc::RequestExit(false);return;
        }
        const auto& C=Cases[CaptureStage++];
        M->Draft.Reset();M->RollsLeft=0;M->WaveReady=false;
        M->AwardCombatGold(10000);
        const auto Site=SeedSporeBoard::Snap(M->GetActiveRoute()[0])+FVector(10,6,0)*SeedSporeBoard::Cell;
        TArray<ASeedSporeTower*> Actors;
        for(const auto& Id:C.Parts)
        {
            auto* Plant=GetWorld()->SpawnActor<ASeedSporeTower>(Site+FVector(Actors.Num()*SeedSporeBoard::Cell,0,0),FRotator::ZeroRotator);
            Actors.Add(Plant);
            if(!M->SetReviewPlant(Plant,Id))UE_LOG(LogTemp,Error,TEXT("Keeper setup %s"),*Id);
            if(C.Roll)M->Draft.Add(Plant);
        }
        if(C.Recipe>=0)for(auto* Actor:Actors)
        {
            FString Product;TArray<ASeedSporeTower*> Used;
            if(!M->MatchRecipe(Actor,C.Recipe,Used,Product) || Product!=C.Output || Used.IsEmpty() || Used[0]!=Actor)
                UE_LOG(LogTemp,Error,TEXT("Keeper destination %s %s"),*C.Output,*Actor->GetTowerId());
        }
        SelectedWorldTower=Actors.Last();ViewedRecipe=C.Recipe;
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        const bool Started=BeginFusion(M,C.Count,C.Upgrade);
        int Frames=0,Hits=0;
        while(Fusing() && ++Frames<1500)
        {
            const bool Held=ImpactHold>0;
            PlayFusion(M,Cam,1.f/60.f);
            if(!Held && ImpactHold>0)++Hits;
        }
        const bool Good=Started && !Fusing() && IsValid(Actors.Last()) && Actors.Last()->GetTowerId()==C.Output;
        if(Good && FVector::Dist2D(GetPawn()->GetActorLocation(),Actors.Last()->GetActorLocation())>SeedSporeBoard::Cell*1.65)
            UE_LOG(LogTemp,Error,TEXT("Keeper ended too far from %s"),*C.Output);
        UE_LOG(LogTemp,Display,TEXT("Keeper %s recipe=%d roll=%d count=%d upgrade=%d frames=%d hits=%d ok=%d"),*C.Output,C.Recipe,C.Roll,C.Count,C.Upgrade,Frames,Hits,Good);
        if(!Good || Hits==0)UE_LOG(LogTemp,Error,TEXT("Keeper result %s"),*C.Output);
        for(auto* Actor:Actors)if(IsValid(Actor))Actor->Destroy();
        for(auto Rock:M->Rocks)if(Rock.IsValid())Rock->Destroy();
        M->Rocks.Reset();M->Draft.Reset();SelectedWorldTower.Reset();
        return;
    }
