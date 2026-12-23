    if(Teaching && !GuideOpen && !PC->ShopOpen)
    {
        const bool FinalTip=M->WaitingForGarden;
        const bool VisitShop=FinalTip && (M->ViewedTips&8) && !(M->ViewedTips&16);
        const bool ReadyForWave=FinalTip && (M->ViewedTips&24)==24;
        const float TargetY=GardenY-(VisitShop?66:0);
        const bool ChoosingTip=!FinalTip && M->Draft.Num()==5;
        const bool InspectTip=ChoosingTip && (!Selected || PC->TouchDetails.Get()!=Selected);
        const bool PlantTip=!FinalTip && !ChoosingTip && PC->IsBuilding();
        if(!ReadyForWave && (FinalTip || ChoosingTip || PlantTip) && !PC->InventoryOpen)
        {
            const bool Decide=ChoosingTip && !InspectTip;
            const bool Matches=Decide && PhoneActions.ContainsByPredicate([](const FPhoneAction& A){return A.Id>=7 && A.Id<=9;});
            const float SpanFX=FinalTip?548:Decide?434:ChoosingTip?510:790;
            const float X=FinalTip?GardenX+210:InspectTip?W-282-SpanFX:Decide?MapX+Side+45:(W-SpanFX)*.5f;
            const float TopFX=FinalTip?TargetY-55:Decide?Y-207:75;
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
                Decide?(Matches?TEXT("Keep or combine?"):TEXT("Keep this seed?")):FString::Printf(TEXT("Plant five seeds. Keep one.     %d of 5"),M->Draft.Num());
            const float InsetFX=PlantTip?184:15;
            if(PlantTip)
            {
                const FVector2D OriginFX(X+15,TopFX+11);
                const FVector2D PathFX[]={{29,56},{47,56},{47,14},{110,14},{110,56},{128,56}};
                for(int I=1;I<6;++I)Line(OriginFX+PathFX[I-1],OriginFX+PathFX[I],Gold,3);
                Line(OriginFX+FVector2D(96,7),OriginFX+FVector2D(104,14),Gold,3);
                Line(OriginFX+FVector2D(96,21),OriginFX+FVector2D(104,14),Gold,3);
                for(int I=0;I<2;++I)
                {
                    MenuRound(X+80,TopFX+42+28*I,28,26,10,C(TEXT("29543a")));
                    MenuRound(X+83,TopFX+44+28*I,20,15,7,C(TEXT("8aba45")));
                }
                Art(TEXT("Bug"),X+12,TopFX+50,34,34);
                Art(TEXT("Sun"),X+141,TopFX+50,34,34);
#if WITH_EDITOR
                static bool ShotPlant=false;
                if(!ShotPlant && FParse::Param(FCommandLine::Get(),TEXT("GardenLessonCheck")))
                {
                    ShotPlant=true;
                    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide/PlantTip.png")),true,false);
                }
#endif
            }
            Txt(TitleFX,X+InsetFX,TopFX+(PlantTip?6:12),SpanFX-InsetFX-15,Gold,1.72f,true);
            const FString BodyFX=VisitShop?TEXT("Compare seed odds before buying."):FinalTip?TEXT("Tap a recipe to preview its plant."):InspectTip?TEXT("Compare stats before choosing."):
                Decide?(Matches?TEXT("Combine to upgrade on this tile."):TEXT("Keep it here. The other four turn to hedges.")):TEXT("The other four become hedges that block ground bugs.");
            Txt(BodyFX,X+InsetFX,TopFX+(PlantTip?42:63),SpanFX-InsetFX-15,Cream,1.27f,true);
            if(PlantTip)Txt(TEXT("Plant in a row so bugs have to walk around it."),X+InsetFX,TopFX+72,SpanFX-InsetFX-15,Mint,1.22f,true);
            if(!FinalTip)M->ViewedTips|=ChoosingTip?4:2;
            if(FinalTip)
            {
                const float GX=GardenX,GY=TargetY;
                const float ShineFX=PC->ReducedMotion?0:5*FMath::Sin(Now*5);
                Art(TEXT("Sparkle"),GX+110,GY-10,26+ShineFX,26+ShineFX);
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
        const float X=BankX+370,TopFX=12;
        const bool Over=Hit(96,X,TopFX-3,178,54);
        MenuRound(X,TopFX+3,178,47,17,Ink);
        MenuRound(X,TopFX,178,47,17,Over?Cream:Gold);
        Art(TEXT("Sprig"),X+10,TopFX+9,29,29);
        Txt(M->PendingTest!=INDEX_NONE?TEXT("Start test"):TEXT("Start wave"),X+41,TopFX+11,128,Ink,1.18f,true);
    }
