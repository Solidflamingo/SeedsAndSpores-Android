// Exercise the real menu buttons and two separately simulated Sidewinder boards.
if(FParse::Param(FCommandLine::Get(),TEXT("VisitCheck")))
{
    static double StartAt=FPlatformTime::Seconds(),Due=StartAt+10.;
    static int StageId=0;
    static bool SawVisitor=false, SawMovement=false, SawWave=false;
    static FVector Observed;
    const double At=FPlatformTime::Seconds();
    auto TapWorld=[&](FVector Site){
        FVector2D Pixel;
        Site.Z=SeedSporeBoard::SoilZ;
        if(!PC->ProjectWorldLocationToScreen(Site,Pixel,true) || CommandAt(Pixel)!=0)return false;
        const FVector Finger(Pixel.X,Pixel.Y,0);
        PC->TouchStartAt(ETouchIndex::Touch1,Finger);
        PC->TouchEndAt(ETouchIndex::Touch1,Finger);
        const bool Hit=FVector::Dist2D(Site,VisitorGoal)<.02*SeedSporeBoard::Cell;
        UE_LOG(LogTemp,Display,TEXT("Visit touch pass=%d"),int(Hit));
        return Hit;
    };
    auto Press=[&](int Id){
        for(auto& Entry:Buttons)if(Entry.Value==Id && CommandAt(Entry.Key.GetCenter())==Id)
        {
            PC->ClickCommand(Id,Entry.Key.GetCenter());
            UE_LOG(LogTemp,Display,TEXT("Visit press %d"),Id);
            return true;
        }
        return false;
    };
    auto CaptureVisit=[&](const TCHAR* Tag){
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Local%d%s.png"),LocalRoom->Seat,Tag)),true,false);
    };
    if(At-StartAt>105){UE_LOG(LogTemp,Error,TEXT("Visit timeout stage=%d"),StageId);FPlatformMisc::RequestExit(false);}
    else if(At>=Due && StageId<2)
    {
        int Peer=0;FParse::Value(FCommandLine::Get(),TEXT("GardenPeer="),Peer);
        if(Press(StageId?(Peer==1?3040:3041):3002)){++StageId;Due=At+.65;}
    }
    else if(LocalRoom && !LocalRoom->Launched && At>=Due)
    {
        auto& Lobby=*LocalRoom;
        if(Lobby.Looking){Lobby.Digits=TEXT("127.0.0.1");Press(3072);}
        else if(Lobby.Seat==2 && !Lobby.Ready)Press(3043);
        else if(Lobby.CanStart()){CaptureVisit(TEXT("Lobby"));Press(3042);}
    }
    else if(LocalRoom && PC->Front==ASeedSporeDefenseController::EFront::Playing && PC->Scene==ASeedSporeDefenseController::EScene::None && StageId>=2)
    {
        auto& R=*LocalRoom;
        const int Me=R.Seat,Other=Me==1?2:1;
        const auto Centre=M->SidewinderCrossing();
        const double Pitch=SeedSporeBoard::Cell;
        if(StageId==2)
        {
            for(int Index=0;Index<4+Me;++Index)
            {
                auto Place=Centre+Pitch*(Me==1?FVector(Index-2,2,0):FVector(-2,Index-2,0));
                auto* Bed=GetWorld()->SpawnActor<ASeedSporeTower>(Place,FRotator::ZeroRotator);
                if(Index==0)M->SetReviewPlant(Bed,Me==1?TEXT("h004"):TEXT("h00Y"));
                else M->MakeRock(Bed);
            }
            M->RefreshPath();
            Gardener->SetActorLocation(Centre+Pitch*FVector(0,-2,0));
            ++StageId;
        }
        if(StageId==3 && R.Live(Other) && R.Peers[Other]->Hedges==3+Other)
        {
            M->VisitCheckStart();
            if(Me==1 && !M->InBuildPhase())
            {
                PC->SelectedRock=M->Rocks.Last();
                PC->ClickCommand(61,{});
            }
            ++StageId;Due=At+4.;
        }
        if(StageId>=4)
        {
            if(TActorIterator<ASeedSporeCreep> It(GetWorld());It && (Visiting || Me==2))SawWave=true;
            if(Me==2 && R.Avatars[1].IsValid() && !R.Avatars[1]->IsHidden())
            {
                auto* Guest=R.Avatars[1].Get();
                if(!SawVisitor){Observed=Guest->GetActorLocation();SawVisitor=true;}
                if(!SawMovement && FVector::Dist2D(Observed,Guest->GetActorLocation())>Pitch*1.75 && !Guest->GetActorEnableCollision() && Guest->GetActorScale3D().X==.5)
                {
                    SawMovement=true;CaptureVisit(TEXT("Guest"));
                    UE_LOG(LogTemp,Display,TEXT("Visit owner observed half-size guest running collision off"));
                }
            }
            if(!Visiting && StageId==4){Gardener->LookAtPoint(Centre);Gardener->Zoom(14*Pitch/Gardener->GetViewWidth());}
            if(At>=Due)
            {
                if(Me==1)
                {
                    if((StageId==4 || (StageId==5 && !RaceRoster)) && Press(2980)){StageId=5;Due=At+.6;}
                    else if(StageId==5 && RaceRoster && Press(2962)){++StageId;Due=At+.8;}
                    else if(StageId==6 && R.JumpAt<0 && Visiting==2 && R.Decor.Num()>=5)
                    {
                        int Wpx=0,Hpx=0;
                        PC->GetViewportSize(Wpx,Hpx);
                        const FVector Mid(.5*Wpx,.5*Hpx,0);
                        const FVector A(100,0,0),B(80,90,0);
                        PC->TouchStartAt(ETouchIndex::Touch1,Mid-A);
                        PC->TouchStartAt(ETouchIndex::Touch2,Mid+A);
                        PC->TouchSlide(ETouchIndex::Touch1,Mid-B);
                        PC->TouchSlide(ETouchIndex::Touch2,Mid+B);
                        PC->TouchEndAt(ETouchIndex::Touch2,Mid+B);
                        PC->TouchEndAt(ETouchIndex::Touch1,Mid-B);
                        UE_LOG(LogTemp,Display,TEXT("Visit twist yaw=%.2f ratio=%.3f"),Gardener->OrbitYaw,Gardener->GetViewWidth()/R.HomeWidth);
                        StageId=11;Due=At+.25;
                    }
                    else if(StageId==11 && Gardener->OrbitYaw < -44. && Gardener->GetViewWidth()<R.HomeWidth*.84)
                    {
                        StageId=6;
                        if(TapWorld(Centre+Pitch*FVector(-3,-1,0)))
                        {++StageId;Due=At+2.;}
                    }
                    else if(StageId==7)
                    {
                        if(TapWorld(Centre+Pitch*FVector(4,1,0)))
                        {CaptureVisit(TEXT("Visiting"));Gardener->Zoom(1.3f);Gardener->LookAtPoint(Centre+Pitch*FVector(2,0,0));++StageId;Due=At+2.;}
                    }
                    else if(StageId==8 && Press(2960)){++StageId;Due=At+.75;}
                    else if(StageId==9 && !Visiting)
                    {
                        const bool Good=Gardener->OrbitYaw==R.HomeYaw && SawWave && M->Rocks.Num()==3 && R.Mask.IsEmpty() && FVector::Dist2D(Gardener->GetFocus(),R.HomeFocus)<2. && FMath::Abs(Gardener->GetViewWidth()-R.HomeWidth)<2.;
                        UE_LOG(LogTemp,Display,TEXT("Visit home pass=%d remoteParts=%d wave=%d"),int(Good),R.Decor.Num(),int(SawWave));
                        CaptureVisit(TEXT("Home"));++StageId;Due=At+2.;
                    }
                    else if(StageId==10)FPlatformMisc::RequestExit(false);
                }
                else if(SawMovement && R.Live(1) && !R.Peers[1]->View && R.Avatars[1].IsValid() && R.Avatars[1]->IsHidden())
                {
                    UE_LOG(LogTemp,Display,TEXT("Visit owner pass=%d left=1"),int(M->Rocks.Num()==5 && SawWave));
                    FPlatformMisc::RequestExit(false);
                }
            }
        }
    }
}