// Context lessons use the real board actors and existing command hit areas.
if(!GuideOpen && !PC->InventoryOpen && !PC->ShopOpen && !M->IsGameOver() &&
    M->Coach!=CoachStep::Off && M->Coach!=CoachStep::AwaitClear)
{
    const auto Step=M->Coach;
    const bool Picking=Step==CoachStep::PickPlant || Step==CoachStep::PickHedge;
    const bool SpeedTip=Step==CoachStep::Speed;
    const bool Removing=Step==CoachStep::Remove;
    const bool Inspect=Step==CoachStep::Stats;
    FBox2D Removal(ForceInit);
    for(const auto& Entry:Buttons)if(Entry.Value==61)Removal=Entry.Key;
    Buttons.Reset();
    Hit(-1,-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight);
    const float Span=FMath::Min(W-40.f,Picking?420.f:564.f);
    const float LeftTip=SpeedTip?W-Span-30:(W-Span)*.5f;
    const float TopTip=SpeedTip?146.f:80.f;
    auto Card=[&](float X,float V,const FString& Heading,const FString& Body,bool More){
        const float High=More?153:99;
        MenuRound(X,V,Span,High,18,Gold);
        MenuRound(X+2,V+2,Span-4,High-4,16,Ink);
        Txt(Heading,X+13,V+10,Span-26,Gold,1.55f,true);
        Txt(Body,X+14,V+56,Span-28,Cream,1.15f,true);
    };
    if(Picking)
    {
        const bool PlantStep=Step==CoachStep::PickPlant;
        AActor* Target=PlantStep?static_cast<AActor*>(M->CoachPlant.Get()):static_cast<AActor*>(M->CoachHedge.Get());
        if(!Target)
        {
            if(PlantStep)M->Coach=CoachStep::Off;
            else M->FinishCoach();
            return;
        }
        const FVector Spot=Target->GetActorLocation();
        const FVector2D P=Screen(Spot);
        if(P.X<90 || P.X>W-90 || P.Y<130 || P.Y>H-155)
            Gardener->LookAtPoint(Spot);
        const float R=FMath::Clamp(float(AxisX.Size()*SeedSporeBoard::Cell*.58),35.f,76.f);
        const bool Above=P.Y>H*.5;
        const float V=Above?68:H-244;
        Card(LeftTip,V,PlantStep?TEXT("Select your new plant"):TEXT("Select this hedge"),
            PlantStep?TEXT("See how it defends your grove."):TEXT("Hedges steer bugs through your maze."),false);
        Ring(Spot,R/AxisX.Size()*(1.+.08*LessonPulse),Gold,4);
        GuideArrow({P.X,P.Y+(Above?-R-16:R+10)},{0,Above?1.:-1.});
        Hit(PlantStep?171:174,P.X-R,P.Y-1.65f*R,2*R,2.65f*R);
    }
    else if(SpeedTip)
    {
        DimBoard();
        LiftControl(W-336,36,.07f);
        Button(60,FString::Printf(TEXT("Speed  %dx"),M->CombatSpeed),W-388,19,103,true);
        Canvas->Canvas->PopTransform();
        GuideArrow({W-336,64},{0,-1});
        Card(LeftTip,TopTip,TEXT("Bugs moving too slowly?"),TEXT("Use Speed to switch between 1x, 2x and 4x."),true);
        Button(173,TEXT("Keep current speed"),LeftTip+Span*.5f-114,TopTip+100,228);
    }
    else
    {
        Card(LeftTip,TopTip,Inspect?TEXT("Your plant at a glance"):TEXT("Need another planting spot?"),
             Inspect?TEXT("Check its stats below. Move it or match seeds to combine."):
                     TEXT("Remove clears this hedge so you can plant here."),true);
        Button(Inspect?172:175,Inspect?TEXT("Next"):TEXT("Keep hedge"),LeftTip+Span*.5f-90,TopTip+100,180,true);
        if(Removing && Removal.bIsValid)
        {
            Buttons.Emplace(Removal,61);
            GuideArrow({(Removal.GetCenter().X-SafeOrigin.X)/S,(Removal.Min.Y-SafeOrigin.Y)/S-8},{0,1});
        }
        if(Inspect)GuideArrow({Mobile?GardenX+GardenWidth+120.:W*.4,PlantCardTop-14},{0,1});
    }
    return;
}
