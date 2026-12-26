    if(PC->ShopOpen && !GuideOpen && !M->IsGameOver())
    {
        const bool Recap=M->bSchool && M->GetCurrentWave()==6;
        const bool Practice=M->bSchool && !PC->SchoolShop && !Recap;
        const int Level=Recap?8:M->GetQualityLevel();
        const bool Boost=Recap?PC->SchoolBoostSeen:Level==8 && PC->BoostPanel;
        const bool Last=Recap && !PC->SchoolBoostSeen;
        const float DepthFX=Boost?530:Practice || Recap?403:Level==8?278:332;
        if(Swinging && TapAge<.21f){Hit(-1,0,0,W,H);return;}
        Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight,Ink.CopyWithNewOpacity(.78f));
        const float X=W*.5f-520,T=(H-DepthFX)*.5f;
        Hit(Practice || Recap?-1:76,0,0,W,H);
        Hit(-1,X,T,1040,DepthFX);
        FrameVines(X+52);
        Elm(TEXT("ElmBoard"),X-7,T-6,1054,DepthFX+18);
        Blossom(X-10,T+DepthFX-26,82);
        Blossom(X+967,T-14,76,true);
        Art(TEXT("Sprig"),X+236,T+22,42,42);
        Art(TEXT("Sprig"),X+762,T+22,42,42);
        auto KeyButton=[&](int Key,float BX,float BY,float Width,FString Name,bool Active)
        {
            const float Depth=Key==76?46.f:54.f;
            const bool Pressed=Hit(Active?Key:-1,BX,BY,Width,Depth) && Active;
            LeafKey(Key==76?(Practice || Recap?3:6):Active?Key==2?3:2:7,BX,BY,Width,Depth,Pressed);
            ButtonText(Name,BX+10,BY+Depth*.5f-10,Width-20,Active?(Key==2 || (Key==76 && (Practice || Recap))?Ink:Cream):Dim,1.1f,true);
        };
        Heading(Boost?FString(TEXT("Seed boost")):FString::Printf(TEXT("Garden Level %d"),Level),X+220,T+42,600,1.56f);
        if(!Practice && !Recap)KeyButton(76,X+862,T+20,143,TEXT("Close"),true);
        const int A=Practice?0:Level;
        const int B=FMath::Min(8,A+1);
        for(int I=0;I<6;++I)
        {
            const float U=X+160+I*141;
            const auto Hue=SeedTints[I];
            ButtonText(SeedSporeGrades::Labels[I],U,T+95,141,Hue,1.07f,true);
            for(int J=A;J<=B;++J)
            {
                const float V=T+132+(J-A)*57;
                const int N=M->GradePercent(J,I);
                if(Practice && I==1 && J==Level)
                {
                    const float Glow=PC->ReducedMotion?.5f:.5f+.5f*FMath::Sin(float(Now*6.));
                    MenuRound(U+2,V-3,137,54,15,Hue.CopyWithNewOpacity(.63f+.36f*Glow));
                    MenuRound(U+5,V,131,48,12,C(TEXT("143324")));
                }
                else MenuRound(U+5,V,131,48,12,Hue.CopyWithNewOpacity(J==Level?.22f:.075f));
                ButtonText(SeedPercent(J,I),U+6,V+10,129,N?Hue:Dim,1.39f,true);
                if(I==0)
                {
                    ButtonText(J==Level?TEXT("Now"):J<Level?TEXT("Before"):TEXT("Next"),X+21,V+6,137,J==Level?Gold:Cream,.95f,true);
                    Txt(FString::Printf(TEXT("Level %d"),J),X+21,V+25,137,J==Level?Gold:Dim,.87f,true);
                }
            }
        }
        if(Recap && Boost)
        {
            const int Stage=PC->BoostStep;
            const FString Target=M->ChanceTarget();
            const double Age=FPlatformTime::Seconds()-PC->BoostDemoAt;
            const float Pulse=PC->ReducedMotion?0.f:float(sin(Now*6.));
            MenuRound(X+55,T+212,930,285,21,Ink);
            if(Stage<2)
            {
                Txt(Stage?TEXT("Try a boost before you plant"):TEXT("Which Mythic do you need?"),X+64,T+228,912,Gold,1.48f,true);
                SeedTile(Target,X+116,T+283,134+Pulse*3);
                Txt(M->GetTowerDisplayName(Target),X+66,T+436,240,SeedTints[4],1.16f,true);
                if(!Stage)
                {
                    Txt(TEXT("Tap Next to change your target."),X+349,T+299,530,Cream,1.32f,true);
                    GuideArrow({X+471,T+400},{1,0});
                    KeyButton(28,X+497,T+373,239,TEXT("Next"),true);
                }
                else
                {
                    Txt(TEXT("This Mythic gets an extra chance in your next five seeds."),X+317,T+281,634,Cream,1.15f,true);
                    Txt(TEXT("Practice only. Your gold is safe."),X+314,T+322,634,Mint,1.1f,true);
                    GuideArrow({X+423,T+409},{1,0});
                    KeyButton(29,X+445,T+382,396,FString::Printf(TEXT("Boost this round    %dg"),M->ChancePrice()),true);
                }
            }
            else
            {
                Txt(TEXT("A lucky example roll"),X+68,T+228,904,Gold,1.41f,true);
                const FString Samples[]={TEXT("h00A"),TEXT("h00H"),Target,TEXT("h009"),TEXT("h00B")};
                for(int J=0;J<5;++J)
                {
                    const float K=PC->ReducedMotion?1.f:float(FMath::SmoothStep(0.,.25,Age-J*.23));
                    if(K>.01f)
                    {
                        const float D=(J==2?115.f:86.f)*K;
                        SeedTile(Samples[J],X+236+142*J-D*.5,T+325-D*.5,D);
                    }
                }
                if(Age>1.3)
                {
                    Txt(TEXT("One boosted Mythic at most. You might also get none."),X+60,T+389,920,Mint,1.15f,true);
                    KeyButton(76,X+414,T+435,212,TEXT("Close"),true);
                }
            }
            return;
        }
        if(Practice || Last)
        {
            Txt(Practice?TEXT("Each new seed now has a 30% chance to be Uncommon!"):
                TEXT("At maximum level, Upgrade turns into Seed Boost!"),X+25,T+247,990,Gold,1.36f,true);
            Txt(Practice?TEXT("Uncommon is one tier stronger than Common. Upgrades improve every future roll."):
                TEXT("Need a specific Mythic for a recipe? Let's see how to improve your chances."),X+30,T+286,980,Cream,1.16f,true);
            KeyButton(Last?2714:76,X+390,T+328,260,Last?TEXT("Seed Boost"):TEXT("Close"),true);
        }
        else if(!Boost)
        {
            if(Level==8 && !M->ChanceArmed().IsEmpty())
            {
                const auto* Row=M->GetReferenceData()->GetExtraChanceRecord(M->GetExtraChanceLevel());
                const double Bonus=Row?100.*Row->GetNumberField(TEXT("eligible_outcomes"))/FMath::Max(1.,Row->GetNumberField(TEXT("roll_count"))):0.;
                SeedTile(M->ChanceArmed(),X+68,T+199,56);
                Txt(FString::Printf(TEXT("%s   +%.1f%% bonus roll chance"),*M->GetTowerDisplayName(M->ChanceArmed()),Bonus),
                    X+140,T+198,780,Gold,1.22f,true);
                Txt(TEXT("Active until the bonus seed appears or this roll ends."),X+140,T+231,780,Cream,1.06f,true);
            }
            else Txt(Level==8?TEXT("Maximum garden level. Use Seed Boost before planting to target a Mythic."):
                TEXT("Tap Upgrade on the board to improve your odds of rolling rarer seeds."),X+36,T+262-(Level==8?56:0),968,Cream,1.18f,true);
        }
        else
        {
        const int BL=M->GetExtraChanceLevel();
        auto BoostRate=[&](int Level){
            const auto* Odds=M->GetReferenceData()->GetExtraChanceRecord(Level);
            return Odds?Odds->GetNumberField(TEXT("eligible_outcomes"))/FMath::Max(1.,Odds->GetNumberField(TEXT("roll_count"))):0.;
        };
        const double Rate=BoostRate(BL);
        const FString OddsText=BL<5?FString::Printf(TEXT("%.1f%%  to  %.1f%% per seed"),100*Rate,100*BoostRate(BL+1)):FString::Printf(TEXT("%.1f%% per seed"),100*Rate);
            Txt(TEXT("Improve your boost"),X+43,T+219,413,Gold,1.3f,true);
            Txt(OddsText,X+41,T+255,417,Mint,1.12f,true);
            KeyButton(3,X+557,T+219,407,BL<5?FString::Printf(TEXT("Upgrade boost   %dg"),M->GetExtraChanceUpgradeCost()):TEXT("Maximum boost"),BL<5);
            if(PC->ShopNoteUntil>Now)Txt(PC->ShopNote,X+37,T+297,966,PC->ShopSuccess?Mint:Gold,1.04f,true);
            const bool Used=M->ChanceUsed();
            const bool Allowed=!Recap && Planting && !M->WaveReady && M->GetRollsLeft()==5 && !Used;
            MenuRound(X+32,T+337,976,166,19,Ink);
            Txt(TEXT("Choose a seed to boost"),X+48,T+350,462,Gold,1.15f,true);
            KeyButton(27,X+50,T+402,72,TEXT("Prev"),!Used);
            SeedTile(M->ChanceTarget(),X+137,T+391,74);
            Txt(M->GetTowerDisplayName(M->ChanceTarget()),X+225,T+403,194,Cream,1.07f,true);
            Txt(Used?TEXT("Chosen"):TEXT("Target seed"),X+225,T+433,194,Mint,.95f,true);
            KeyButton(28,X+438,T+402,72,TEXT("Next"),!Used);
            Rect(X+528,T+353,1,133,Brass);
            Txt(FString::Printf(TEXT("%.1f%% across five seeds"),100*(1-FMath::Pow(1.-Rate,5.))),X+541,T+350,453,Gold,1.24f,true);
            Txt(TEXT("Up to one boosted seed this round"),X+541,T+382,453,Cream,1.f,true);
            const FString Label=Used?(M->ChanceArmed().IsEmpty()?TEXT("Boost used"):TEXT("Boost active")):
                !Allowed?FString::Printf(TEXT("Before planting   %dg"),M->ChancePrice()):FString::Printf(TEXT("Boost this round    %dg"),M->ChancePrice());
            KeyButton(29,X+594,T+424,343,Label,Allowed && M->GetGold()>=M->ChancePrice());
        }
        return;
    }
