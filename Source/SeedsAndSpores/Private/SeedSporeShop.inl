    if(PC->ShopOpen && !GuideOpen && !M->IsGameOver())
    {
        const bool ShopLesson=M->WaitingForGarden && (M->ViewedTips&8);
        if(ShopLesson) M->ViewedTips|=16;
        const float X=W*.5f-410,T=H*.5f-231;
        Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,Canvas->SizeX/S,Canvas->SizeY/S,Ink.CopyWithNewOpacity(.78f));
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
            const bool Pressed=Hit(Active?Key:-1,BX,BY,Width,54);
            Frame(BX,BY,Width,54,Pressed?C(TEXT("966433")):Active?C(TEXT("22614b")):Ink,Active?Gold:Brass);
            Txt(Name,BX+6,BY+16,Width-12,Active?Cream:Dim,1.1f,true);
        };
        KeyButton(76,X+662,T+20,128,TEXT("Close"),true);
        const bool Show=PC->ShopNoteUntil>Now;
        auto Card=[&](int Key,int I,FString Pic,FString Name,FString Rank,FString Desc,FString More,int Price)
        {
            const float L=X+30+I*255;
            Frame(L,T+85,246,209,I==0?C(TEXT("255642")):C(TEXT("193e37")),I==0?Gold:Brass);
            if(I==2 && M->GetQualityLevel()<8)
            {
                Art(TEXT("Sparkle"),L+100,T+112,46,46,Dim);
                Txt(TEXT("Seed boost"),L+10,T+170,226,Dim,1.25f,true);
                Txt(TEXT("Unlock at rarity 8"),L+10,T+210,226,Dim,1.f,true);
                return;
            }
            Art(Pic,L+15,T+97,45,45);
            Txt(Name,L+69,T+99,157,Gold,1.3f);
            Txt(Rank,L+69,T+124,157,Mint,1.f);
            Txt(Desc,L+12,T+158,222,Cream,1.02f,true);
            Txt(More,L+12,T+184,222,Dim,.99f,true);
            KeyButton(Key,L+16,T+222,214,Price?FString::Printf(TEXT("%s   %dg"),Key==25?TEXT("Buy life"):TEXT("Upgrade"),Price):FString(TEXT("Max level")),Price>0 && M->GetGold()>=Price);
        };
        Card(25,1,TEXT("Heart"),TEXT("Life"),FString::Printf(TEXT("%d of 50"),M->GetLives()),TEXT("Restore one life"),TEXT("Up to 50 lives"),M->GetLives()<50?10:0);
        Card(2,0,TEXT("Sprig"),TEXT("Seed rarity"),FString::Printf(TEXT("Level %d of 8"),M->GetQualityLevel()),TEXT("Better odds on every roll"),TEXT("Lasts for this game"),M->GetQualityUpgradeCost());
        FString OddsText=TEXT("For the seed chosen below.");
        if(auto* Data=M->GetReferenceData())
            if(const auto* Odds=Data->GetExtraChanceRecord(M->GetExtraChanceLevel()))
                OddsText=FString::Printf(TEXT("Bonus chance %.1f%%"),100.*Odds->GetNumberField(TEXT("eligible_outcomes"))/FMath::Max(1.,Odds->GetNumberField(TEXT("roll_count"))));
        Card(3,2,TEXT("Sparkle"),TEXT("Seed boost"),FString::Printf(TEXT("Level %d of 5"),M->GetExtraChanceLevel()),TEXT("Improve your chosen seed odds"),OddsText,M->GetExtraChanceUpgradeCost());
        if(M->GetQualityLevel()==8)
        {
        const bool Allowed=Planting && M->GetRollsLeft()==5 && !M->ChanceUsed();
        Art(TEXT("Cap"),X+35,T+311,49,49);
        Txt(TEXT("Focus"),X+94,T+317,174,Gold,1.25f);
        KeyButton(27,X+224,T+308,70,TEXT("Prev"),true);
        SeedTile(M->ChanceTarget(),X+300,T+311,48);
        Txt(M->GetTowerDisplayName(M->ChanceTarget()),X+350,T+323,178,Cream,1.f,true);
        KeyButton(28,X+533,T+308,70,TEXT("Next"),true);
        KeyButton(29,X+615,T+308,167,FString::Printf(TEXT("Arm   %dg"),M->ChancePrice()),Allowed && M->GetGold()>=M->ChancePrice());
        Txt(TEXT("Choose a seed before planting to boost its odds for one round."),X+24,T+372,772,Dim,1.f,true);
        }
        else
        {
            const int LevelFX=M->GetQualityLevel();
            const auto& BeforeFX=M->GetReferenceData()->GetQualityLevelRecord(LevelFX)->GetObjectField(TEXT("percent"));
            const auto& AfterFX=M->GetReferenceData()->GetQualityLevelRecord(LevelFX+1)->GetObjectField(TEXT("percent"));
            const TCHAR* IdsFX[]={TEXT("h002"),TEXT("h009"),TEXT("h00J"),TEXT("h00S"),TEXT("h00U")};
            const TCHAR* GradesFX[]={TEXT("Chipped"),TEXT("Flawed"),TEXT("Normal"),TEXT("Flawless"),TEXT("Perfect")};
            Txt(TEXT("Seed odds"),X+33,T+302,148,Gold,1.12f);
            Txt(TEXT("Now"),X+33,T+342,148,Cream,1.f);
            Txt(TEXT("After upgrade"),X+33,T+369,148,Mint,1.f);
            for(int J=0;J<5;++J)
            {
                const float L=X+185+122*J;
                const int Prev=BeforeFX->GetNumberField(GradesFX[J]),Next=AfterFX->GetNumberField(GradesFX[J]);
                SeedTile(IdsFX[J],L,T+299,35,Next==0);
                Txt(SeedSporeGrades::Labels[J],L+38,T+306,78,SeedTints[J],.91f);
                Txt(FString::Printf(TEXT("%d%%"),Prev),L,T+342,108,Prev?Cream:Dim,1.f,true);
                Txt(FString::Printf(TEXT("%d%%"),Next),L,T+369,108,Next>Prev?Mint:Next<Prev?Gold:Dim,1.04f,true);
            }
        }
        const int ShortFX=M->GetQualityUpgradeCost()-M->GetGold();
        FString HelpFX=ShortFX>0?FString::Printf(TEXT("Earn %d more gold to upgrade seed rarity."),ShortFX):FString(TEXT("Upgrade seed rarity to improve future rolls."));
        if(ShopLesson) HelpFX+=TEXT("  Close Shop to continue.");
        if(M->GetQualityLevel()==8) HelpFX=M->ChanceUsed()?TEXT("Seed focus used this round"):TEXT("Seed rarity is at maximum.");
        Txt(Show?PC->ShopNote:HelpFX,X+35,T+407,750,Show?(PC->ShopSuccess?Mint:Red):Cream,1.08f,true);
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
