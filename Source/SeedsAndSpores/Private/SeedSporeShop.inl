    if(PC->ShopOpen && !GuideOpen && !M->IsGameOver())
    {
        const bool ShopLesson=M->WaitingForGarden && (M->ViewedTips&8);
        if(ShopLesson) M->ViewedTips|=16;
        const float X=W*.5f-520,T=H*.5f-270;
        Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,Canvas->SizeX/S,Canvas->SizeY/S,Ink.CopyWithNewOpacity(.78f));
        Hit(76,0,0,W,H);
        Hit(-1,X,T,1040,540);
        Frame(X,T,1040,540,C(TEXT("123533")),Gold);
        Art(TEXT("Bough"),X-8,T-12,119,59);
        Art(TEXT("Bough"),X+932,T+506,115,55);
        Art(TEXT("Gold"),X+40,T+28,44,44);
        Txt(TEXT("Garden shop"),X+99,T+(ShopLesson?15:31),344,Gold,1.8f);
        if(ShopLesson)Txt(TEXT("Upgrade rarity first for better seeds on future rolls."),X+100,T+56,539,Mint,1.02f);
        Txt(FString::Printf(TEXT("%d gold"),M->GetGold()),X+669,T+35,175,Mint,1.38f,true);
        auto KeyButton=[&](int Key,float BX,float BY,float Width,FString Name,bool Active)
        {
            const bool Pressed=Hit(Active?Key:-1,BX,BY,Width,54) && Active;
            Frame(BX,BY,Width,54,Pressed?C(TEXT("966433")):Active?C(TEXT("22614b")):Ink,Active?Gold:Brass);
            Txt(Name,BX+6,BY+16,Width-12,Active?Cream:Dim,1.1f,true);
        };
        KeyButton(76,X+864,T+20,142,TEXT("Close"),true);
        const bool Show=PC->ShopNoteUntil>Now;
        auto Card=[&](int Key,int I,FString Pic,FString Name,FString Rank,FString Desc,FString More,int Price)
        {
            const float L=X+32+I*330;
            Frame(L,T+96,316,223,I==0?C(TEXT("255642")):C(TEXT("193e37")),I==0?Gold:Brass);
            if(I==2 && M->GetQualityLevel()<8)
            {
                Motion(EFx::Growth,{L+158,T+156},92,.48f);
                Txt(TEXT("Seed boost"),L+10,T+201,296,Dim,1.25f,true);
                Txt(TEXT("Unlocks at seed rarity 8"),L+10,T+246,296,Dim,1.f,true);
                return;
            }
            Art(Pic,L+30,T+117,62,62);
            Txt(Name,L+110,T+122,193,Gold,1.3f);
            Txt(Rank,L+110,T+154,193,Mint,1.f);
            Txt(Desc,L+15,T+(More.IsEmpty()?198:182),286,Cream,1.02f,true);
            Txt(More,L+15,T+209,286,Dim,.99f,true);
            KeyButton(Key,L+24,T+244,268,Price?FString::Printf(TEXT("%s   %dg"),Key==25?TEXT("Buy life"):TEXT("Upgrade"),Price):FString(TEXT("Max level")),Price>0 && M->GetGold()>=Price);
        };
        Card(25,1,TEXT("Heart"),TEXT("Life"),FString::Printf(TEXT("%d of 50"),M->GetLives()),TEXT("+1 life"),TEXT(""),M->GetLives()<50?10:0);
        Card(2,0,TEXT("Sprig"),TEXT("Seed rarity"),FString::Printf(TEXT("Level %d of 8"),M->GetQualityLevel()),TEXT("Better odds for rarer seeds"),TEXT(""),M->GetQualityUpgradeCost());
        const int BL=M->GetExtraChanceLevel();
        auto BoostRate=[&](int Level){
            const auto* Odds=M->GetReferenceData()->GetExtraChanceRecord(Level);
            return Odds?Odds->GetNumberField(TEXT("eligible_outcomes"))/FMath::Max(1.,Odds->GetNumberField(TEXT("roll_count"))):0.;
        };
        const double Rate=BoostRate(BL);
        const FString OddsText=BL<5?FString::Printf(TEXT("%.1f%%  to  %.1f%% per roll"),100*Rate,100*BoostRate(BL+1)):FString::Printf(TEXT("%.1f%% per roll"),100*Rate);
        Card(3,2,TEXT("Sparkle"),TEXT("Boost odds"),FString::Printf(TEXT("Level %d of 5"),BL),TEXT("Better chance for your target"),OddsText,M->GetExtraChanceUpgradeCost());
        if(M->GetQualityLevel()==8)
        {
            const bool Used=M->ChanceUsed();
            const bool Allowed=Planting && !M->WaveReady && M->GetRollsLeft()==5 && !Used;
            MenuRound(X+32,T+337,976,166,19,Ink);
            Txt(TEXT("Choose a seed to boost"),X+48,T+350,462,Gold,1.15f,true);
            KeyButton(27,X+50,T+402,72,TEXT("Prev"),!Used);
            SeedTile(M->ChanceTarget(),X+137,T+391,74);
            Txt(M->GetTowerDisplayName(M->ChanceTarget()),X+219,T+403,214,Cream,1.07f,true);
            Txt(Used?TEXT("Chosen"):TEXT("Target seed"),X+222,T+433,208,Mint,.95f,true);
            KeyButton(28,X+438,T+402,72,TEXT("Next"),!Used);
            Rect(X+528,T+353,1,133,Brass);
            Txt(FString::Printf(TEXT("%.1f%% chance in five rolls"),100*(1-FMath::Pow(1.-Rate,5.))),X+541,T+350,453,Gold,1.24f,true);
            Txt(TEXT("At most one extra hit per round"),X+541,T+382,453,Cream,1.f,true);
            const FString Label=Used?(M->ChanceArmed().IsEmpty()?TEXT("Boost used"):TEXT("Boost active")):
                !Allowed?FString::Printf(TEXT("Before planting   %dg"),M->ChancePrice()):FString::Printf(TEXT("Boost this round    %dg"),M->ChancePrice());
            KeyButton(29,X+594,T+424,343,Label,Allowed && M->GetGold()>=M->ChancePrice());
        }
        else
        {
            const int LevelFX=M->GetQualityLevel();
            const auto& BeforeFX=M->GetReferenceData()->GetQualityLevelRecord(LevelFX)->GetObjectField(TEXT("percent"));
            const auto& AfterFX=M->GetReferenceData()->GetQualityLevelRecord(LevelFX+1)->GetObjectField(TEXT("percent"));
            const TCHAR* GradesFX[]={TEXT("Chipped"),TEXT("Flawed"),TEXT("Normal"),TEXT("Flawless"),TEXT("Perfect")};
            Txt(TEXT("Seed odds after upgrade"),X+34,T+345,515,Cream,1.16f);
            Txt(FString::Printf(TEXT("Level %d to %d"),LevelFX,LevelFX+1),X+800,T+346,196,Gold,1.04f,true);
            int VisibleFX=0;
            for(auto GradeFX:GradesFX)
                if(BeforeFX->GetNumberField(GradeFX)>0 || AfterFX->GetNumberField(GradeFX)>0)++VisibleFX;
            const float StepFX=987.f/FMath::Max(1,VisibleFX);
            int SlotFX=0;
            for(int J=0;J<5;++J)
            {
                const int Prev=BeforeFX->GetNumberField(GradesFX[J]),Next=AfterFX->GetNumberField(GradesFX[J]);
                if(!Prev && !Next)continue;
                const float L=X+32+StepFX*SlotFX++,SpanFX=StepFX-14;
                const auto HueFX=SeedTints[J];
                MenuRound(L,T+386,SpanFX,118,16,Ink);
                MenuRound(L+12,T+401,SpanFX-24,32,12,HueFX.CopyWithNewOpacity(.13f));
                Txt(SeedSporeGrades::Labels[J],L+10,T+405,SpanFX-20,HueFX,1.18f,true);
                const float MidFX=L+SpanFX*.5f;
                if(Prev==Next) Txt(FString::Printf(TEXT("%d%%"),Next),L,T+451,SpanFX,Cream,1.23f,true);
                else
                {
                    const float HalfFX=FMath::Min(94.f,SpanFX*.5f-17);
                    Txt(FString::Printf(TEXT("%d%%"),Prev),MidFX-HalfFX-16,T+451,HalfFX,Dim,1.23f,true);
                    Art(TEXT("Arrow"),MidFX-13,T+449,26,26);
                    Txt(FString::Printf(TEXT("%d%%"),Next),MidFX+16,T+449,HalfFX,Next>Prev?Mint:Cream,1.38f,true);
                }
            }
        }
        if(ShopLesson && !PC->ReducedMotion)Motion(EFx::Daisy,{X+332,T+108},48,LoopFX);
        if(Show)
        {
            const float U=FMath::Clamp(float((Now+2.4-PC->ShopNoteUntil)/.52),0.f,1.f);
            const auto Tint=PC->ShopSuccess?Gold:Red;
            Round(X+335,T+514,370,3,1,Tint.CopyWithNewOpacity(1-U));
            if(PC->ShopSuccess && !PC->ReducedMotion && U<1)
                Motion(EFx::Scatter,{X+752,T+53},181,U);
        }
        return;
    }
