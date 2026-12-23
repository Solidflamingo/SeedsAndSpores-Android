    if(Teaching && !GuideOpen && !PC->ShopOpen)
    {
        const bool FinalTip=M->WaitingForGarden;
        const bool VisitShop=FinalTip && (M->ViewedTips&8) && !(M->ViewedTips&16);
        const bool ReadyForWave=FinalTip && (M->ViewedTips&24)==24;
        const float TargetY=VisitShop?ShopY:GardenY;
        const bool ChoosingTip=!FinalTip && M->Draft.Num()==5;
        const bool InspectTip=ChoosingTip && (!Selected || PC->TouchDetails.Get()!=Selected);
        const bool PlantTip=!FinalTip && !ChoosingTip && PC->IsBuilding();
        if(!ReadyForWave && (FinalTip || ChoosingTip || PlantTip) && !PC->InventoryOpen)
        {
            const bool Decide=ChoosingTip && !InspectTip;
            const float SpanFX=FinalTip?548:Decide?434:ChoosingTip?510:790;
            const float X=FinalTip?GardenX+GardenWidth+85:InspectTip?W-282-SpanFX:Decide?MapX+Side+45:(W-SpanFX)*.5f;
            const float TopFX=FinalTip?TargetY+GardenHeight*.5f-54:Decide?Y-207:75;
            if(FinalTip)GuideArrow({X-74,TopFX+54},{-1,0});
            if(InspectTip)GuideArrow({X+SpanFX+74,TopFX+43},{1,0});
            if(Decide)
            {
                for(const auto& Pair:Buttons)
                    if(Pair.Value>=6 && Pair.Value<=9)
                    {
                        const auto Btn=(Pair.Key.GetCenter()-SafeOrigin)/S;
                        GuideArrow({Btn.X,Y-5},{0,1});
                    }
            }
            MenuRound(X,TopFX,SpanFX,108,22,Gold);
            MenuRound(X+3,TopFX+3,SpanFX-6,102,19,Ink);
            const FString TitleFX=VisitShop?FString(TEXT("Open Shop")):FinalTip?TEXT("Open Garden"):InspectTip?(Mobile?TEXT("Tap a seed on the right"):TEXT("Click a seed on the right")):
                Decide?TEXT("Keep or combine?"):FString::Printf(TEXT("Plant five seeds. Keep one.     %d of 5"),M->Draft.Num());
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
                Art(TEXT("Sun"),X+194,TopFX+50,32,32);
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
            const FString BodyFX=VisitShop?TEXT("Compare seed odds before buying."):FinalTip?TEXT("Tap a recipe to preview its plant."):InspectTip?TEXT("Compare stats before choosing."):
                Decide?TEXT("The rest of the seeds will become maze hedges."):TEXT("The other four become hedges. Ground bugs go around them.");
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
            GuideArrow({BankX+459,74},{0,-1});
            MenuRound(W*.5f-314,213,628,105,24,Ink);
            Txt(TEXT("Begin the game and defend your grove!"),W*.5f-297,228,594,Gold,1.6f,true);
            Txt(TEXT("Open the Field Guide for maze examples."),W*.5f-296,273,592,Cream,1.21f,true);
            GuideArrow({W-79,64},{0,-1});
        }
    }
    if(M->CanBeginDefense() && !PC->InventoryOpen && !PC->ShopOpen && !GuideOpen)
    {
        if(M->PendingTest!=INDEX_NONE && !Selected)
        {
            MenuRound(W*.5f-260,67,520,42,16,Ink);
            Txt(TEXT("Damage test    Use your current plants. No lives at risk."),W*.5f-248,76,496,Gold,1.07f,true);
        }
        const float X=BankX+370,TopFX=12;
        const bool Over=Hit(96,X,TopFX-3,178,54);
        const float Shine=PC->ReducedMotion?.6f:.5f+.5f*FMath::Sin(Now*4);
        MenuRound(X-6,TopFX-6,190,59,21,Gold.CopyWithNewOpacity(.18f+.4f*Shine));
        MenuRound(X-2,TopFX-2,182,51,19,Cream);
        MenuRound(X,TopFX+3,178,47,17,Ink);
        MenuRound(X,TopFX,178,47,17,Over?Cream:Gold);
        Motion(EFx::Leaves,{X+171,TopFX+6},37,LoopFX);
        Art(TEXT("Arrow"),X+10,TopFX+9,29,29,Ink);
        Txt(M->PendingTest!=INDEX_NONE?TEXT("Start test"):TEXT("Start wave"),X+41,TopFX+11,128,Ink,1.18f,true);
    }
