// The game uses an orthographic camera tilted toward the garden. Framing is
// relative to the crown, with the same screen centre on tablets and phones.
void ASeedSporeDefenseController::FocusSeed()
{
    auto* Cam=Cast<ASeedSporeDefensePawn>(GetPawn());
    auto* Plant=SelectedWorldTower.Get();
    if(!Cam || !Plant || InventoryOpen || Fusing())return;
    CancelCameraEase();
    CameraFrom=Cam->GetFocus();
    CameraTo=Plant->GetActorLocation()-FVector(0,.042*Cam->GetViewWidth()+Plant->CrownHeight()*.35,0);
    FocusSeedTarget=Plant;
    FocusTime=0.f;
    if(ReducedMotion){Cam->LookAtPoint(CameraTo);FocusTime=-1.f;}
}

void ASeedSporeDefenseController::UpdateSeedCamera(ASeedSporeDefensePawn* Cam,float Dt)
{
    if(bGesture || (FocusTime>=0 && (!FocusSeedTarget.IsValid() || FocusSeedTarget!=SelectedWorldTower)))
    { CancelCameraEase();return; }
    const bool Back=ReturnTime>=0;
    float& Clock=Back?ReturnTime:FocusTime;
    Clock+=Dt;
    const float Duration=Back?1.28f:.43f;
    const float T=FMath::SmoothStep(0.f,Duration,Clock);
    if(Back)Cam->Zoom(FMath::Lerp(FromWidth,ReturnWidth,T)/Cam->GetViewWidth());
    Cam->LookAtPoint(FMath::Lerp(CameraFrom,CameraTo,double(T)));
    if(Clock>=Duration)Clock=-1.f;
}

bool ASeedSporeDefenseController::BeginFusion(ASeedSporeDefenseGameMode* Game,int Count)
{
    if(Fusing())return true;
    auto* Cam=Cast<ASeedSporeDefensePawn>(GetPawn());
    auto* Choice=SelectedWorldTower.Get();
    if(ReducedMotion || !Choice || !Cam || Game->IsGameOver())return false;
    FString Product;
    TArray<ASeedSporeTower*> Parts;
    if(Count)
    {
        if(!Game->CanMerge(Choice,Count,Product))return false;
        Parts.Add(Choice);
        for(const auto& Seed:Game->Draft)
            if(Parts.Num()<Count && Seed.IsValid() && Seed.Get()!=Choice && Seed->GetTowerId()==Choice->GetTowerId())
                Parts.Add(Seed.Get());
        if(Parts.Num()!=Count)return false;
    }
    else
    {
        if(ViewedRecipe==INDEX_NONE || !Game->MatchRecipe(Choice,ViewedRecipe,Parts,Product))return false;
    }
    if(Parts.Num()<2 || Parts[0]!=Choice)return false;
    for(auto* Part:Parts)FusionSeeds.Add(Part);
    FusionRecipe=Count?INDEX_NONE:ViewedRecipe;
    RewardSite=Choice->GetActorLocation();
    CancelCameraEase();
    FusionTime=0;RevealTime=-1;FusionBeat=0;
    CameraFrom=Cam->GetFocus();
    FromWidth=ReturnWidth=Cam->GetViewWidth();
    FusionOrigin=CameraFrom;
    TouchDetails.Reset();
    bSteer=bHasPreview=false;
    if(PlacementMarker)PlacementMarker->SetActorHiddenInGame(true);
    DisableInput(this);
    return true;
}

void ASeedSporeDefenseController::PlayFusion(ASeedSporeDefenseGameMode* Game,ASeedSporeDefensePawn* Cam,float Dt)
{
    constexpr double Unit=SeedSporeBoard::Cell;
    constexpr double Beat=.88;
    const int Count=FusionSeeds.Num();
    auto* Result=FusionSeeds[0].Get();
    auto Sound=[&](FName Id){if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(Id);};
    auto Finish=[&](bool Success)
    {
        for(auto Seed:FusionSeeds)if(Seed.IsValid())Seed->PresentSeed({},0,0);
        FusionSeeds.Reset();
        FusionRecipe=INDEX_NONE;
        RevealTime=-1.f;
        EnableInput(this);
        CameraFrom=Cam->GetFocus();
        FromWidth=Cam->GetViewWidth();
        CameraTo=Success?RewardSite-FVector(0,.042*ReturnWidth+Result->CrownHeight()*.35,0):FusionOrigin;
        ReturnTime=0.f;
        // The cinematic owns this reward. Do not play the old HUD popup again.
        RewardAt=SeedRewardAt=-100.;
        MergeOrigins.Reset();
    };
    if(!Result || Game->IsGameOver()){Finish(false);return;}
    const float Step=FMath::Min(.08f,Dt);
    FusionTime+=Step;
    const double Time=FusionTime;
    const double JoinAt=Beat*(Count-1);
    const double CloseWidth=Unit*5.65;
    auto Frame=[&](FVector Point,double Width)
    {
        Cam->Zoom(float(Width/Cam->GetViewWidth()));
        Cam->LookAtPoint(Point);
    };
    if(RevealTime<0)
    {
        for(auto Seed:FusionSeeds)if(!Seed.IsValid()){Finish(false);return;}
        // Each source gets its own shot. Follow the lifting crown, then leave
        // it orbiting the recipient until the last ingredient has arrived.
        const double Join=FMath::SmoothStep(JoinAt+.05,JoinAt+.54,Time);
        FVector Goal=RewardSite-FVector(0,.39*Unit,0);
        double Width=CloseWidth;
        for(int I=1;I<Count;++I)
        {
            auto* Seed=FusionSeeds[I].Get();
            const FVector Start=Seed->GetActorLocation();
            const double Age=Time-(I-1)*Beat;
            if(Age<=0)continue;
            if(Age>=.24 && I>FusionBeat){FusionBeat=I;Sound(TEXT("VineLift"));}
            const double Lift=FMath::SmoothStep(.20,.48,Age);
            const double Travel=FMath::SmoothStep(.39,.88,Age);
            const double Angle=.6+2*PI*(I-1)/(Count-1)+.94*(Time-JoinAt)+1.3*Join;
            const FVector Orbit=FVector(cos(Angle)*.84,sin(Angle)*.84,.78+.12*sin(Angle*2.))*(1.-Join);
            const FVector Point=FMath::Lerp(Start,RewardSite+Orbit*Unit,Travel)+
                FVector(0,0,Unit*(.54*Lift*(1.-Travel)+.37*sin(PI*Travel)));
            const double Size=(1.+.17*Lift-.52*Travel)*(1.-.97*Join);
            Seed->PresentSeed(Point-Start,Size,12.*sin(PI*Lift)+Travel*(70.+Age*85.));
            if(Age<Beat)
            {
                const double Cut=FMath::SmoothStep(0.,.31,Age);
                const FVector Last=I==1?FusionOrigin:Goal;
                const double Span=FVector::Dist2D(Start,RewardSite);
                const double Zoom=FMath::Min(3.*Unit,.24*Span);
                const FVector Follow=Point-FVector(0,.42*Unit+.80*(Point.Z-Start.Z),0);
                Goal=FMath::Lerp(Last,FMath::Lerp(Follow,Goal,FMath::SmoothStep(.60,.88,Age)),Cut);
                Width=FMath::Lerp(I==1?double(FromWidth):CloseWidth,CloseWidth,Cut)
                    +Zoom*(.52*sin(PI*Cut)+sin(PI*Travel));
            }
        }
        const double Surge=FMath::SmoothStep(JoinAt-.17,JoinAt+.10,Time);
        if(Surge>0)Result->PresentSeed(FVector(0,0,.24*Unit*Surge*(1.-Join)),1.+.19*Surge-1.15*Join,Join*108.);
        Frame(Goal,Width-Unit*.70*Join);
        if(Join<1)return;

        // Only mutate the board once, at impact. Never consume a different
        // ingredient if the preview became invalid during the shot.
        for(auto Seed:FusionSeeds)Seed->PresentSeed({},0,0);
        const bool Recipe=FusionRecipe!=INDEX_NONE;
        if(Recipe)
        {
            TArray<ASeedSporeTower*> Check;
            FString Product;
            if(!Game->MatchRecipe(Result,FusionRecipe,Check,Product) || Check.Num()!=Count ||
                Check.ContainsByPredicate([&](auto* Seed){return !FusionSeeds.Contains(Seed);}))
            {Finish(false);return;}
            while(Game->GetCurrentRecipeIndex()!=FusionRecipe)Game->SelectNextRecipe(1);
        }
        if(!(Recipe?Game->Combine(Result):Game->TryMergePlacedTowers(Result,Count)))
        {Finish(false);return;}
        SelectedWorldTower=Result;
        ViewedRecipe=INDEX_NONE;UpgradeBranch=RecipePage=0;
        RevealTime=0;
        RewardName=Result->GetBotanicalDisplayName();
        RewardSite=Result->GetActorLocation();
    }
    const double Age=RevealTime;
    RevealTime+=Step;
    if(Age<.21 && RevealTime>=.21)Sound(TEXT("SproutAscend"));
    const double Rise=FMath::SmoothStep(.02,.39,Age);
    const double Bounce=FMath::SmoothStep(.30,.42,Age)*(1-FMath::SmoothStep(.42,.70,Age));
    Result->PresentSeed(FVector(0,0,.095*Unit*Bounce),.04+.96*Rise+.16*Bounce,(-1.+Rise)*42.+Bounce*7.);
    const double Height=Result->CrownHeight();
    const double RevealWidth=FMath::Max(Unit*5.4,Height*3.62);
    Frame(RewardSite-FVector(0,FMath::Lerp(.39*Unit,.18*Unit+.285*Height,Rise),0),
          FMath::Lerp(Unit*4.95,RevealWidth,FMath::SmoothStep(0.,.74,Age)));
    if(RevealTime>=1.52f)Finish(true);
}
