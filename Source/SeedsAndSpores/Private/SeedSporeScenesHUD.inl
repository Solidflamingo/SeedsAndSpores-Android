    using EStage=ASeedSporeDefenseController::EScene;
    const auto Cut=PC->Scene;
    const float ElapsedScene=PC->SceneAge;
    auto Curtain=[&](float Alpha)
    {
        if(Alpha>0)Rect(-SafeOrigin.X/S-4,-SafeOrigin.Y/S-4,ShadeWidth+8,ShadeHeight+8,FLinearColor(0,.009f,.012f,Alpha));
    };
    auto Headline=[&](const TCHAR* Title,float Top,float Scale,FLinearColor Color,float Alpha)
    {
        ButtonText(Title,W*.12f,Top+5,W*.76f,Ink.CopyWithNewOpacity(Alpha),Scale,true);
        ButtonText(Title,W*.12f,Top,W*.76f,Color.CopyWithNewOpacity(Alpha),Scale,true);
    };
    if(Cut==EStage::Arrival)
    {
        // The film-to-map dissolve is handled by StartMenu. Retry starts in darkness.
        Curtain(1-FMath::SmoothStep(0.f,.75f,ElapsedScene));
        const float Reveal=FMath::SmoothStep(.82f,1.10f,ElapsedScene);
        Headline(TEXT("Protect your Grove"),H*.5f-27.f,2.72f,Gold,Reveal*(1-FMath::SmoothStep(1.66f,1.98f,ElapsedScene)));
        if(ElapsedScene<3.66f)return;
    }
    if(Cut==EStage::Retry || Cut==EStage::Defeat)
    {
        if(Cut==EStage::Retry)Curtain(FMath::SmoothStep(.81f,1.31f,ElapsedScene));
        else
        {
            const float Fade=FMath::SmoothStep(2.48f,3.25f,ElapsedScene);
            Curtain(.32f*Fade);
            Headline(TEXT("You lose"),H*.11f,2.84f+.3f*Fade,C(TEXT("ffad7f")),Fade);
        }
        return;
    }
    if(Cut==EStage::Inspect)
    {
        LeafKey(0,W-155,16,136,53,Hit(3000,W-155,16,136,53));
        ButtonText(TEXT("Menu"),W-146,30,118,Cream,1.23f,true);
        if(Selected || Stone)
        {
            MenuRound(20,H-106,422,88,15,Ink.CopyWithNewOpacity(.95f));
            if(Selected)Portrait(Selected->GetTowerId(),30,H-98,70);
            Txt(Selected?Selected->GetBotanicalDisplayName():FString(TEXT("Hedge")),108,H-95,316,Gold,1.29f);
            Txt(Selected?FString::Printf(TEXT("Level %d    %d XP    Range %d"),Selected->PlantLevel(),Selected->GetKills(),FMath::RoundToInt(float(Selected->GetRange()))):FString(TEXT("Blocks ground bugs")),108,H-57,316,Cream,1.06f);
        }
        return;
    }
    if(Cut==EStage::Results && PC->Book && PC->Book->Games.Num())
    {
        const auto& Run=PC->Book->Games[0];
        Curtain(.32f);
        Headline(Run.Won?TEXT("Grove saved"):TEXT("You lose"),H*.11f,3.14f,Run.Won?Mint:C(TEXT("ffad7f")),1);
        const float L=(W-794)*.5f,Top=H-216;
        MenuRound(L,Top,794,102,16,Ink.CopyWithNewOpacity(.96f));
        const double Progress=PC->ReducedMotion?1.:FMath::SmoothStep(0.,.87,double(ElapsedScene));
        Txt(FString::Printf(TEXT("Wave %d"),Run.Wave),L+12,Top+16,185,Cream,1.43f,true);
        Txt(FString::Printf(TEXT("Score   %lld"),FMath::RoundToInt64(Run.Points()*Progress)),L+196,Top+12,350,Gold,1.79f,true);
        Txt(!PC->BookSaved?TEXT("Save failed"):PC->NewBest?TEXT("New best!"):FString::Printf(TEXT("Best   %lld"),PC->Book->Best(Run.Mode)),L+552,Top+16,224,Mint,1.28f,true);
        Txt(FString::Printf(TEXT("%lld damage     +     %d bugs x 10     +     %d waves cleared x 100"),Run.Damage,Run.Bugs,Run.Cleared),L+14,Top+62,766,Dim,1.09f,true);
        auto Action=[&](int Id,float Left,float Span,const TCHAR* Label)
        {
            LeafKey(Id==20?3:0,Left,H-100,Span,76,Hit(Id,Left,H-100,Span,76));
            ButtonText(Label,Left+13,H-76,Span-26,Id==20?Ink:Cream,Id==20?1.51f:1.2f,true);
        };
        Action(3030,L,242,TEXT("Return to menu"));
        Action(3031,L+255,227,TEXT("Check Garden"));
        Action(20,L+495,299,TEXT("Play again"));
        return;
    }
    const float GardenAlpha=Cut==EStage::Arrival?FMath::SmoothStep(3.66f,4.25f,ElapsedScene):1.f;
    TGuardValue<float> ShowGarden(Canvas->Canvas->AlphaModulate,Canvas->Canvas->AlphaModulate*GardenAlpha);
