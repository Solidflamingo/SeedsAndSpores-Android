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
            const float SpanFX=FinalTip?493:ChoosingTip?432:505;
            const float X=FinalTip?GardenX+163:ChoosingTip?W-231-SpanFX:(W-SpanFX)*.5f;
            const float TopFX=FinalTip?TargetY-8:ChoosingTip?72+.5f*FMath::Min(90.f,(Y-81)/5.f)-36:72;
            if(ChoosingTip || FinalTip)
            {
                const float Dir=ChoosingTip?1.f:-1.f;
                const float AX=(ChoosingTip?X+SpanFX:X)+Dir*(31+(PC->ReducedMotion?0:4*FMath::Sin(Now*5)));
                const FVector2D TipPoint(AX,TopFX+36);
                for(float Offset:{-10.f,10.f,0.f})
                    Line(TipPoint,TipPoint+FVector2D(-Dir*(Offset==0?33:12),Offset),Gold,5);
            };
            MenuRound(X,TopFX,SpanFX,73,20,Gold);
            MenuRound(X+2,TopFX+2,SpanFX-4,69,18,Ink);
            Art(FinalTip?TEXT("Sprig"):ChoosingTip?TEXT("Petal"):TEXT("Spade"),X+13,TopFX+16,39,39);
            const float TextWidth=SpanFX-76;
            Txt(VisitShop?FString(TEXT("Open Shop")):FinalTip?FString(TEXT("Open Garden")):InspectTip?FString(Mobile?TEXT("Tap a seed on the right"):TEXT("Click a seed on the right")):ChoosingTip?FString(TEXT("Choose your seed")):FString::Printf(TEXT("Plant five seeds     %d of 5"),M->Draft.Num()),X+63,TopFX+10,TextWidth,Gold,1.2f);
            Txt(VisitShop?TEXT("See how to roll stronger seeds."):FinalTip?TEXT("Find recipes and see which seeds you need."):InspectTip?TEXT("Check its stats before you choose."):ChoosingTip?TEXT("Keep this seed or combine matches below."):TEXT("Plant a wall with a gap. Unused seeds turn to rocks."),X+63,TopFX+39,TextWidth,Cream,1.f);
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
            MenuRound(W-434,72,405,55,16,Ink);
            Art(TEXT("Book"),W-421,83,31,31);
            Txt(TEXT("Field Guide has tips and maze examples"),W-380,88,340,Cream,1.f,true);
            Line({W-88,78},{W-88,59},Gold,4);
            for(int Dir:{-1,1})Line({W-88,59},{W-88+Dir*8,68},Gold,4);
        }
    }
    if(M->CanBeginDefense() && !PC->InventoryOpen && !PC->ShopOpen && !GuideOpen)
    {
        const float X=W*.5f-107,TopFX=69;
        const bool Over=Hit(96,X,TopFX,214,57);
        MenuRound(X,TopFX+3,214,57,19,Ink);
        MenuRound(X,TopFX,214,57,19,Over?Cream:Gold);
        Art(TEXT("Sprig"),X+13,TopFX+12,33,33);
        Txt(M->PendingTest!=INDEX_NONE?TEXT("Start test"):TEXT("Start wave"),X+49,TopFX+15,150,Ink,1.26f,true);
    }
