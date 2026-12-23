    if(PC->ShopOpen && Planting && !GuideOpen && !M->IsGameOver())
    {
        const float X=W*.5f-410,T=H*.5f-231;
        Rect(0,0,W,H,Ink.CopyWithNewOpacity(.66f));
        Hit(76,0,0,W,H);
        Hit(-1,X,T,820,462);
        Frame(X,T,820,462,C(TEXT("123533")),Gold);
        Art(TEXT("Bough"),X-8,T-12,119,59);
        Art(TEXT("Bough"),X+712,T+428,115,55);
        Art(TEXT("Gold"),X+40,T+28,44,44);
        Txt(TEXT("Garden shop"),X+99,T+31,344,Gold,1.8f);
        Txt(FString::Printf(TEXT("%d gold"),M->GetGold()),X+464,T+35,175,Mint,1.38f,true);
        auto KeyButton=[&](int Key,float BX,float BY,float Width,FString Name,bool Active)
        {
            const bool Pressed=Hit(Key,BX,BY,Width,54);
            Frame(BX,BY,Width,54,Pressed?C(TEXT("966433")):Active?C(TEXT("22614b")):Ink,Active?Gold:Brass);
            Txt(Name,BX+6,BY+16,Width-12,Active?Cream:Dim,1.1f,true);
        };
        KeyButton(76,X+662,T+20,128,TEXT("Close"),true);
        const bool Show=PC->ShopNoteUntil>Now;
        auto Card=[&](int Key,int I,FString Pic,FString Name,FString Rank,FString Desc,FString More,int Price)
        {
            const float L=X+30+I*255;
            Frame(L,T+85,246,209,C(TEXT("1a433a")),Brass);
            Art(Pic,L+15,T+97,45,45);
            Txt(Name,L+69,T+99,157,Gold,1.3f);
            Txt(Rank,L+69,T+124,157,Mint,1.f);
            Txt(Desc,L+12,T+158,222,Cream,1.02f,true);
            Txt(More,L+12,T+184,222,Dim,.99f,true);
            KeyButton(Key,L+16,T+222,214,Price?FString::Printf(TEXT("%d gold"),Price):FString(TEXT("Max level")),Price>0 && M->GetGold()>=Price);
        };
        Card(25,0,TEXT("Heart"),TEXT("Life"),FString::Printf(TEXT("%d of 50"),M->GetLives()),TEXT("Restore one life."),TEXT("Survive an extra leak."),M->GetLives()<50?10:0);
        Card(2,1,TEXT("Sprig"),TEXT("Rarity"),FString::Printf(TEXT("Level %d of 8"),M->GetQualityLevel()),TEXT("Grow higher grade seeds."),TEXT("Applies to future rolls."),M->GetQualityUpgradeCost());
        FString OddsText=TEXT("For the seed chosen below.");
        if(auto* Data=M->GetReferenceData())
            if(const auto* Odds=Data->GetExtraChanceRecord(M->GetExtraChanceLevel()))
                OddsText=FString::Printf(TEXT("Bonus chance %.1f%%"),100.*Odds->GetNumberField(TEXT("eligible_outcomes"))/FMath::Max(1.,Odds->GetNumberField(TEXT("roll_count"))));
        Card(3,2,TEXT("Sparkle"),TEXT("Chance"),FString::Printf(TEXT("Level %d of 5"),M->GetExtraChanceLevel()),TEXT("Boost the mine bonus."),OddsText,M->GetExtraChanceUpgradeCost());
        const bool Allowed=M->GetQualityLevel()==8 && M->GetRollsLeft()==5 && !M->ChanceUsed();
        Art(TEXT("Cap"),X+35,T+311,49,49);
        Txt(TEXT("Seed mine"),X+94,T+317,174,Gold,1.25f);
        KeyButton(27,X+224,T+308,70,TEXT("Prev"),true);
        SeedTile(M->ChanceTarget(),X+300,T+311,48);
        Txt(M->GetTowerDisplayName(M->ChanceTarget()),X+350,T+323,178,Cream,1.f,true);
        KeyButton(28,X+533,T+308,70,TEXT("Next"),true);
        KeyButton(29,X+615,T+308,167,FString::Printf(TEXT("Arm   %dg"),M->ChancePrice()),Allowed && M->GetGold()>=M->ChancePrice());
        Txt(TEXT("Extra chance for one seed this round. Requires rarity 8 before the first planting."),X+24,T+372,772,Dim,1.f,true);
        Txt(Show?PC->ShopNote:M->ChanceUsed()?FString(TEXT("Mine used this round")):FString(TEXT("Rarity and chance upgrades last for this game.")),X+45,T+407,730,Show?(PC->ShopSuccess?Mint:Red):Cream,1.13f,true);
        if(Show)
        {
            const float U=FMath::Clamp(float((Now+2.4-PC->ShopNoteUntil)/.52),0.f,1.f);
            const auto Tint=PC->ShopSuccess?Gold:Red;
            Round(X+225,T+436,370,3,1,Tint.CopyWithNewOpacity(1-U));
            if(PC->ShopSuccess && !PC->ReducedMotion && U<1)
                for(int J=0;J<6;++J)Spark(FVector2D(X+(J%2?772:48)+(J%2?-1:1)*J*7,T+423-U*(25+J*4)),8*(1-U),Gold);
        }
        return;
    }
