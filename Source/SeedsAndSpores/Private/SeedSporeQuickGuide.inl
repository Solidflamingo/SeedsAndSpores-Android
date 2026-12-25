    // Leave a fixed slot under the last seed portrait, clear of the action dock.
    constexpr float LaunchWidth=178.f*1.25f,LaunchHeight=47.f*1.25f;
    const float LaunchX=W-22-LaunchWidth,LaunchY=Y+54-LaunchHeight*.5f;
    if(!PC->bRelocating && M->CanBeginDefense() && (!M->bSchool || PC->NextLesson(M).Key==96) && !PC->InventoryOpen && !PC->ShopOpen && !GuideOpen)
    {
        if(M->PendingTest!=INDEX_NONE && !Selected)
        {
            MenuRound(W*.5f-260,67,520,42,16,Ink);
            Txt(TEXT("Damage test    Use your current plants. No lives at risk."),W*.5f-248,76,496,Gold,1.07f,true);
        }
        const bool Over=Hit(96,LaunchX,LaunchY-4,LaunchWidth,LaunchHeight+8);
        if(CoachAction==96 || LessonTarget==96)LiftControl(LaunchX+LaunchWidth*.5f,LaunchY+LaunchHeight*.5f,.071f);
        const float Shine=PC->ReducedMotion?.6f:.5f+.5f*FMath::Sin(Now*4);
        if(LessonTarget==96)
            MenuRound(LaunchX-13,LaunchY-13,LaunchWidth+26,LaunchHeight+26,30,Gold.CopyWithNewOpacity(.09f+.18f*Shine));
        MenuRound(LaunchX-7,LaunchY-7,LaunchWidth+14,LaunchHeight+14,26,Gold.CopyWithNewOpacity(.18f+.4f*Shine));
        LeafKey(3,LaunchX,LaunchY,LaunchWidth,LaunchHeight,Over);
        Motion(EFx::Leaves,{LaunchX+LaunchWidth-9,LaunchY+5},45,LoopFX);
        Art(TEXT("Arrow"),LaunchX+17,LaunchY+13,32,32,Ink);
        ButtonText(M->PendingTest!=INDEX_NONE?TEXT("Start test"):TEXT("Start wave"),LaunchX+53,LaunchY+17,149,Ink,1.36f,true);
        if(CoachAction==96 || LessonTarget==96)Canvas->Canvas->PopTransform();
    }
    if(Teaching && !GuideOpen && !PC->ShopOpen)
    {
        const bool FinalTip=M->WaitingForGarden;
        const bool VisitShop=FinalTip && (M->ViewedTips&8) && !(M->ViewedTips&16);
        const bool VisitGuide=FinalTip && (M->ViewedTips&56)==24;
        const bool ReadyForWave=FinalTip && M->CanBeginDefense();
        if(VisitGuide && !PC->InventoryOpen)
        {
            GuideArrow({W-196,78},{0,-1});
            MenuRound(W-558,169,516,104,20,Gold);
            MenuRound(W-555,172,510,98,17,Ink);
            Txt(TEXT("Open the Field guide"),W-548,182,496,Gold,1.65f,true);
            Txt(TEXT("See how hedges give plants more shots."),W-548,227,496,Cream,1.22f,true);
        }
        const float TargetY=VisitShop?ShopY:GardenY;
        const bool ChoosingTip=!FinalTip && M->Draft.Num()==5;
        const bool InspectTip=ChoosingTip && !CoachDecision;
        const bool PlantTip=!FinalTip && !ChoosingTip && PC->IsBuilding();
        if(!VisitGuide && !ReadyForWave && (FinalTip || ChoosingTip || PlantTip) && !PC->InventoryOpen)
        {
            const bool Decide=ChoosingTip && !InspectTip;
            const float SpanFX=FinalTip?548:Decide?480:ChoosingTip?510:790;
            const float X=FinalTip?GardenX+GardenWidth+85:InspectTip?W-375-SpanFX:Decide?GardenX+GardenWidth+45:(W-SpanFX)*.5f;
            const float TopFX=FinalTip?FMath::Min(H-120,TargetY+GardenHeight*.5f-54):Decide?PlantCardTop-194:75;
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
            const FString BodyFX=VisitShop?TEXT("Raise seed rarity for better rolls."):FinalTip?TEXT("Select a recipe to preview the plant."):InspectTip?TEXT("The card below shows each seed's stats."):
                Decide?TEXT("The rest of the seeds will become maze hedges."):TEXT("Keep one. The rest become hedges that redirect ground bugs.");
            Txt(BodyFX,X+InsetFX,TopFX+(PlantTip?59:63),SpanFX-InsetFX-15,Cream,1.27f,true);
            if(!FinalTip)M->ViewedTips|=ChoosingTip?4:2;
        }
        if(ReadyForWave && !PC->InventoryOpen)
        {
            GuideArrow({LaunchX+LaunchWidth*.5f,LaunchY-14},{0,1});
            MenuRound(W*.5f-314,213,628,68,24,Ink);
            Txt(TEXT("Start the wave to defend your grove!"),W*.5f-297,228,594,Gold,1.6f,true);
        }
    }
