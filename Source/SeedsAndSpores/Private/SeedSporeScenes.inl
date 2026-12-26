void ASeedSporeDefenseController::Stage(EScene Next)
{
    auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
    auto* Game=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if(Next==EScene::Arrival && Game->GetActiveRoute().Num()<3)return;
    CancelCameraEase();
    Cam->StopPlanting();
    Scene=Next; SceneAge=0;
    SceneFrom=Cam->GetFocus(); SceneWidth=Cam->GetViewWidth();
    KeeperStart=Cam->GetActorLocation();
    bContact[0]=bContact[1]=bSteer=bGesture=false;
    if(auto* Sound=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
    {
        if(Next==EScene::Arrival)Sound->GardenSound(TEXT("GroveReady"));
        if(Next==EScene::Retry)Sound->GardenSound(TEXT("KeeperUp"));
        if(Next==EScene::Defeat)Sound->GardenSound(TEXT("GroveLost"));
    }
    if(Next==EScene::Inspect)
    {
        Cam->Zoom(22.*SeedSporeBoard::Cell/SceneWidth);
        Cam->LookAtPoint(Game->HutCenter(1)+FVector(3.,3.,0.)*SeedSporeBoard::Cell);
    }
    if(Next==EScene::Arrival)AnimateScene(0);
}

void ASeedSporeDefenseController::AnimateScene(float Dt)
{
    auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
    auto* Game=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    const float Prev=SceneAge;
    SceneAge+=Dt;
    const float T=SceneAge;
    constexpr double Unit=SeedSporeBoard::Cell;
    auto Ease=[T](float A,float B){return FMath::SmoothStep(A,B,T);};
    auto Frame=[Cam](FVector P,double Width){Cam->Zoom(Width/Cam->GetViewWidth());Cam->LookAtPoint(P);};
    if(Scene==EScene::Arrival)
    {
        const auto& Route=Game->GetActiveRoute();
        const FVector Dir=(Route[2]-Route[1]).GetSafeNormal2D();
        FVector Door=Game->HutCenter(1)+.52*Unit*Dir;
        Door.Z=KeeperStart.Z;
        const FVector Wide=Game->FullGrove()?Game->GardenBounds.GetCenter():Game->HutCenter(1)+FVector(9.,6.,0.)*Unit;
        const double MaxWidth=SeedSporeBoard::MaxViewWidth;
        const double PlayWidth=FMath::Min(MaxWidth,1.10*1.12*FMath::Max(17.5*Unit,SceneWidth*1.58));
        const FVector Focus=FMath::Lerp(KeeperStart,Game->HutCenter(1),.38);
        const float Pan=ReducedMotion?(T>=1.96f?1.f:0.f):Ease(1.92f,3.84f);
        Frame(FMath::Lerp(Wide,Focus,Pan),FMath::Lerp(MaxWidth,PlayWidth,Pan));
        const float Walk=Ease(2.36f,3.94f);
        const float Jump=ReducedMotion?0.f:FMath::Sin(PI*Ease(2.43f,3.07f))+.62f*FMath::Sin(PI*Ease(3.12f,3.76f));
        const FVector Beyond=Door+Dir*Unit*1.16;
        const FVector Pos=FMath::Lerp(FMath::Lerp(Door,Beyond, Ease(2.36f,3.04f)),KeeperStart,Ease(2.98f,3.94f));
        Cam->ScoopSeed(Pos,FMath::Sin(T*16)*Ease(2.36f,2.55f)*(1-Ease(3.76f,3.96f)),.48f*Jump,0,.24f*Jump,
            FMath::Lerp(float(Dir.Rotation().Yaw),68.f,Walk),Jump);
        if(T>=4.25f)
        {
            Scene=EScene::None;
            PlantPromptAt=FPlatformTime::Seconds();
            Cam->MoveKeeper(0);
        }
        return;
    }
    const FVector View=Game->HeartBase+FVector(-.58,.12,0)*Unit;
    if(Scene==EScene::Results)
    {
        if(!Game->HasWon())Frame(View,11.5*Unit);
        return;
    }
    if(Scene==EScene::Defeat)
    {
        const float Pan=ReducedMotion?1.f:Ease(0,.99f);
        Frame(FMath::Lerp(SceneFrom,View,Pan),FMath::Lerp(double(SceneWidth),11.5*Unit,Pan));
        FVector Feet=Game->HeartBase+Unit*FVector(-.25,1.37,0);
        Feet.Z=SeedSporeBoard::SoilZ;
        Cam->SetActorLocation(Feet+FVector(1.42*(1-Ease(.52f,1.31f)),0,0)*Unit);
        Cam->Kneel(Ease(1.57f,2.04f),Ease(1.96f,2.67f));
        if(auto* Sound=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
        {
            if(Prev<1.16f && T>=1.16f)Sound->GardenSound(TEXT("LastPaws"));
            if(Prev<1.94f && T>=1.94f)Sound->GardenSound(TEXT("SpadeDrop"));
        }
        if(T>=3.25f)Stage(EScene::Results);
        return;
    }
    if(Scene==EScene::Retry)
    {
        if(!Game->HasWon())Cam->Kneel(1-Ease(.16f,.68f),1-Ease(.32f,.96f));
        if(T>=1.32f)
        {
            Scene=EScene::None;
            RestartRun();
        }
    }
}
