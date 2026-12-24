    // Leave a fixed slot under the last seed portrait, clear of the action dock.
    constexpr float LaunchWidth=178.f*1.25f,LaunchHeight=47.f*1.25f;
    const float LaunchX=W-22-LaunchWidth,LaunchY=Y+54-LaunchHeight*.5f;
    if(M->CanBeginDefense() && !PC->InventoryOpen && !PC->ShopOpen && !GuideOpen)
    {
        if(M->PendingTest!=INDEX_NONE && !Selected)
        {
            MenuRound(W*.5f-260,67,520,42,16,Ink);
            Txt(TEXT("Damage test    Use your current plants. No lives at risk."),W*.5f-248,76,496,Gold,1.07f,true);
        }
        const bool Over=Hit(96,LaunchX,LaunchY-4,LaunchWidth,LaunchHeight+8);
        const float Shine=PC->ReducedMotion?.6f:.5f+.5f*FMath::Sin(Now*4);
        MenuRound(LaunchX-7,LaunchY-7,LaunchWidth+14,LaunchHeight+14,26,Gold.CopyWithNewOpacity(.18f+.4f*Shine));
        MenuRound(LaunchX,LaunchY+5,LaunchWidth,LaunchHeight,21,Ink);
        MenuRound(LaunchX-2,LaunchY-2,LaunchWidth+4,LaunchHeight+4,23,Cream);
        MenuRound(LaunchX,LaunchY,LaunchWidth,LaunchHeight,21,Over?Cream:Gold);
        Motion(EFx::Leaves,{LaunchX+LaunchWidth-9,LaunchY+5},45,LoopFX);
        Art(TEXT("Arrow"),LaunchX+13,LaunchY+11,36,36,Ink);
        Txt(M->PendingTest!=INDEX_NONE?TEXT("Start test"):TEXT("Start wave"),LaunchX+51,LaunchY+13,160,Ink,1.48f,true);
    }
    if(Teaching && !GuideOpen && !PC->ShopOpen)
    {
        const bool FinalTip=M->WaitingForGarden;
        const bool VisitShop=FinalTip && (M->ViewedTips&8) && !(M->ViewedTips&16);
        const bool VisitGuide=FinalTip && (M->ViewedTips&56)==24;
        const bool ReadyForWave=FinalTip && M->CanBeginDefense();
        if(VisitGuide && !PC->InventoryOpen)
        {
            Spotlight(31,31);
            GuideArrow({W-188,78},{0,-1});
            MenuRound(W-558,169,516,104,20,Gold);
            MenuRound(W-555,172,510,98,17,Ink);
            Txt(TEXT("Open the Field guide"),W-548,182,496,Gold,1.65f,true);
            Txt(TEXT("See how hedges give plants more shots."),W-548,227,496,Cream,1.22f,true);
        }
        const float TargetY=VisitShop?ShopY:GardenY;
        const bool ChoosingTip=!FinalTip && M->Draft.Num()==5;
        const bool InspectTip=ChoosingTip && (!Selected || PC->TouchDetails.Get()!=Selected);
        const bool PlantTip=!FinalTip && !ChoosingTip && PC->IsBuilding();
        if(!VisitGuide && !ReadyForWave && (FinalTip || ChoosingTip || PlantTip) && !PC->InventoryOpen)
        {
            const bool Decide=ChoosingTip && !InspectTip;
            const float SpanFX=FinalTip?548:Decide?434:ChoosingTip?510:790;
            const float X=FinalTip?GardenX+GardenWidth+85:InspectTip?W-375-SpanFX:Decide?GardenX+GardenWidth+45:(W-SpanFX)*.5f;
            const float TopFX=FinalTip?FMath::Min(H-120,TargetY+GardenHeight*.5f-54):Decide?Y-207:75;
            if(FinalTip)Spotlight(VisitShop?75:64,VisitShop?75:64);
            else if(InspectTip)Spotlight(10,14);
            else if(Decide)Spotlight(6,9);
            if(FinalTip)GuideArrow({GardenX+GardenWidth+10,TargetY+GardenHeight*.5f},{-1,0});
            if(InspectTip)GuideArrow({X+SpanFX+74,TopFX+43},{1,0});
            if(Decide)
            {
                for(const auto& Pair:Buttons)
                    if(Pair.Value>=6 && Pair.Value<=9)
                    {
                        const auto Btn=(Pair.Key.GetCenter()-SafeOrigin)/S;
                        GuideArrow({Btn.X,(Pair.Key.Min.Y-SafeOrigin.Y)/S-8},{0,1});
                    }
            }
            MenuRound(X,TopFX,SpanFX,108,22,Gold);
            MenuRound(X+3,TopFX+3,SpanFX-6,102,19,Ink);
            const FString TitleFX=VisitShop?FString(TEXT("Open Shop")):FinalTip?TEXT("Open Garden"):InspectTip?(Mobile?TEXT("Tap a seed on the right"):TEXT("Click a seed on the right")):
                Decide?TEXT("Keep or combine?"):FString::Printf(TEXT("Plant five seeds     %d of 5"),M->Draft.Num());
            const float InsetFX=PlantTip?232:15;
            if(PlantTip)
            {
                const FVector2D OriginFX(X+14,TopFX+9);
                const FVector2D PathFX[]={{23,57},{32,57},{32,15},{175,15},{175,57},{186,57}};
                for(int I=1;I<6;++I)Line(OriginFX+PathFX[I-1],OriginFX+PathFX[I],Gold,3);
                for(int I=0;I<2;++I)
                {
                    const double Tip=65+I*65+(PC->ReducedMotion?0:5*FMath::Sin(Now*3));
                    for(int Sign:{-1,1})Line(OriginFX+FVector2D(Tip-8,15+Sign*7),OriginFX+FVector2D(Tip,15),Gold,3);
                }
                for(int I:{0,1,3,4}) HedgeIcon(X+54+I*26,TopFX+50,25);
                MenuRound(X+105,TopFX+48,27,29,9,Gold);
                MenuRound(X+107,TopFX+50,23,25,7,Ink);
                Art(TEXT("Sprig"),X+107,TopFX+49,23,25);
                Art(TEXT("Bug"),X+10,TopFX+50,31,31);
                Art(TEXT("Wayhouse"),X+190,TopFX+44,43,43);
#if WITH_EDITOR
                static bool ShotPlant=false;
                if(!ShotPlant && FParse::Param(FCommandLine::Get(),TEXT("GardenLessonCheck")))
                {
                    ShotPlant=true;
                    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide/PlantTip.png")),true,false);
                }
#endif
            }
            Txt(TitleFX,X+InsetFX,TopFX+(PlantTip?16:12),SpanFX-InsetFX-15,Gold,1.72f,true);
            const FString BodyFX=VisitShop?TEXT("Raise seed rarity for better rolls."):FinalTip?TEXT("Select a recipe to preview the plant."):InspectTip?TEXT("Compare stats before choosing."):
                Decide?TEXT("The rest of the seeds will become maze hedges."):TEXT("Keep one. The rest become hedges that redirect ground bugs.");
            Txt(BodyFX,X+InsetFX,TopFX+(PlantTip?59:63),SpanFX-InsetFX-15,Cream,1.27f,true);
            if(!FinalTip)M->ViewedTips|=ChoosingTip?4:2;
            if(FinalTip)
            {
                const float GX=GardenX,GY=TargetY;
                const float ShineFX=PC->ReducedMotion?0:5*FMath::Sin(Now*5);
                Motion(EFx::Daisy,{GX+GardenWidth-6,GY+3},35+ShineFX,LoopFX);
            }
        }
        if(ReadyForWave && !PC->InventoryOpen)
        {
            Spotlight(96,96);
            GuideArrow({LaunchX+LaunchWidth*.5f,LaunchY-14},{0,1});
            MenuRound(W*.5f-314,213,628,68,24,Ink);
            Txt(TEXT("Start the wave to defend your grove!"),W*.5f-297,228,594,Gold,1.6f,true);
        }
    }
