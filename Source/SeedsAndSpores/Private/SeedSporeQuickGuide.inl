    if(Teaching && !GuideOpen && !PC->ShopOpen)
    {
        const bool FinalTip=M->WaitingForGarden;
        const bool ChoosingTip=!FinalTip && M->Draft.Num()==5;
        const bool PlantTip=!FinalTip && !ChoosingTip && PC->IsBuilding();
        if((FinalTip || ChoosingTip || PlantTip) && !PC->InventoryOpen)
        {
            const float SpanFX=FinalTip?615:ChoosingTip?384:505;
            const float X=FinalTip?GardenX+163:ChoosingTip?W-155-SpanFX:(W-SpanFX)*.5f;
            const float TopFX=FinalTip?GardenY-8:ChoosingTip?72+1.5f*FMath::Min(90.f,(Y-81)/5.f)-36:72;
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
            const float TextWidth=SpanFX-(FinalTip?221:76);
            Txt(FinalTip?FString(TEXT("Explore your Garden")):ChoosingTip?FString(TEXT("Your five seeds")):FString::Printf(TEXT("Plant five seeds     %d of 5"),M->Draft.Num()),X+63,TopFX+10,TextWidth,Gold,1.2f);
            Txt(FinalTip?TEXT("Open Garden to see recipes and missing seeds."):ChoosingTip?(Mobile?TEXT("Tap one, then Keep or Combine."):TEXT("Click one, then Keep or Combine.")):TEXT("Unused seeds turn to rocks. Build a maze!"),X+63,TopFX+39,TextWidth,Cream,1.f);
            M->ViewedTips|=FinalTip?8:ChoosingTip?4:2;
            if(FinalTip)
            {
                const float GX=GardenX,GY=GardenY;
                const float ShineFX=PC->ReducedMotion?0:5*FMath::Sin(Now*5);
                Art(TEXT("Sparkle"),GX+110,GY-10,26+ShineFX,26+ShineFX);
            }
        }
        if(FinalTip && !PC->InventoryOpen)
        {
            MenuRound(GardenX+144,GardenY-65,480,48,15,Ink);
            Txt(TEXT("Shop tip    Upgrade rarity for stronger seeds"),GardenX+155,GardenY-53,457,Gold,1.06f,true);
        }
        if(FinalTip && (M->ViewedTips&8))
        {
            const float X=PC->InventoryOpen?W*.5f-72:GardenX+616,TopFX=PC->InventoryOpen?69:GardenY;
            const bool Over=Hit(96,X,TopFX,145,57);
            Frame(X,TopFX,145,57,Over?C(TEXT("ffdf80")):Gold,Brass);
            Txt(TEXT("Start wave"),X+5,TopFX+16,135,Ink,1.22f,true);
        }
    }
