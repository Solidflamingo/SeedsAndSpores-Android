    if(Teaching && !GuideOpen && !PC->ShopOpen)
    {
        const bool FinalTip=M->WaitingForGarden;
        const bool ChoosingTip=!FinalTip && M->Draft.Num()==5;
        const bool PlantTip=!FinalTip && !ChoosingTip && PC->IsBuilding();
        if((FinalTip || ChoosingTip || PlantTip) && !PC->InventoryOpen)
        {
            const float SpanFX=FinalTip?638:524;
            const float X=(W-SpanFX)*.5f,TopFX=124;
            MenuRound(X,TopFX,SpanFX,73,20,Gold);
            MenuRound(X+2,TopFX+2,SpanFX-4,69,18,Ink);
            Art(FinalTip?TEXT("Sprig"):ChoosingTip?TEXT("Petal"):TEXT("Spade"),X+13,TopFX+16,39,39);
            const float TextWidth=SpanFX-(FinalTip?221:76);
            Txt(FinalTip?FString(TEXT("Explore your Garden")):ChoosingTip?FString(TEXT("Choose one seed")):FString::Printf(TEXT("Plant five seeds     %d of 5"),M->Draft.Num()),X+63,TopFX+10,TextWidth,Gold,1.2f);
            Txt(FinalTip?TEXT("Open Garden to see recipes and missing seeds."):ChoosingTip?TEXT("Keep one or combine matches. The rest become rocks."):TEXT("Pick five spots. Leave a path for the bugs."),X+63,TopFX+39,TextWidth,Cream,1.f);
            M->ViewedTips|=FinalTip?8:ChoosingTip?4:2;
            if(FinalTip)
            {
                const float GX=Left+9,GY=Y-(Mobile?91:66);
                const float ShineFX=PC->ReducedMotion?0:5*FMath::Sin(Now*5);
                Art(TEXT("Sparkle"),GX+110,GY-10,26+ShineFX,26+ShineFX);
            }
        }
        if(FinalTip && (M->ViewedTips&8))
        {
            const float X=W*.5f+164,TopFX=PC->InventoryOpen?69:132;
            const bool Over=Hit(96,X,TopFX,145,57);
            Frame(X,TopFX,145,57,Over?C(TEXT("ffdf80")):Gold,Brass);
            Txt(TEXT("Start wave"),X+5,TopFX+16,135,Ink,1.22f,true);
        }
    }
