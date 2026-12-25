    if(PC->ShopOpen && !GuideOpen && !M->IsGameOver())
    {
        const bool Recap=M->bSchool && M->GetCurrentWave()==5;
        const bool Practice=M->bSchool && !PC->SchoolShop && !Recap;
        const bool Bought=M->GetQualityLevel()>0;
        const bool ShopLesson=M->WaitingForGarden && (M->ViewedTips&8);
        if(ShopLesson) M->ViewedTips|=16;
        Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight,Ink.CopyWithNewOpacity(.78f));
        const float OriginalScale=S;
        const float Factor=Recap?FMath::Min(1.f,(H-127)/540.f):1.f;
        TGuardValue<float> RestoreScale(S,S*Factor);
        const float X=W*.5f/Factor-520,T=(H-(Recap?111.f:0.f))*.5f/Factor-270;
        Hit(76,0,0,W,H);
        Hit(-1,X,T,1040,540);
        Panel(X,T,1040,540);
        Heading(TEXT("Garden shop"),X+238,T+40,564,1.56f);
        Txt(FString::Printf(TEXT("%d gold"),M->GetGold()),X+32,T+29,146,Mint,1.3f,true);
        auto KeyButton=[&](int Key,float BX,float BY,float Width,FString Name,bool Active)
        {
            const float Depth=Key==76?46.f:54.f;
            const bool Pressed=Hit(Active?Key:-1,BX,BY,Width,Depth) && Active;
            LeafKey(Key==76?6:Active?Key==2?3:2:7,BX,BY,Width,Depth,Pressed);
            ButtonText(Name,BX+10,BY+Depth*.5f-10,Width-20,Active?(Key==2?Ink:Cream):Dim,1.1f,true);
        };
        if(Practice)
        {
            // One decision per page. Reuse the real purchase and keep the odds visible
            // until the player explicitly moves on to the animal/life lesson.
            Buttons.Reset();
            Hit(-1,-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight);
            const bool Lives=LessonTarget==76;
            const int Prev=M->GradePercent(0,1),Next=M->GradePercent(1,1);
            const float LessonLeft=X+42,Right=X+453;
            MenuRound(LessonLeft,T+100,370,380,21,Ink);
            Art(Lives?TEXT("Heart"):TEXT("Sprig"),LessonLeft+145,T+130,80,80);
            Txt(Lives?TEXT("Lives"):TEXT("Seed rarity"),LessonLeft+12,T+225,346,Gold,1.72f,true);
            Txt(Lives?FString::Printf(TEXT("%d of 50 lives"),M->GetLives()):FString::Printf(TEXT("Level %d of 8"),M->GetQualityLevel()),
                LessonLeft+16,T+278,338,Mint,1.30f,true);
            auto Point=[&](float BX,float BY,float Span,int Key,FString Label){
                const float Extra=4.f*LessonPulse;
                KeyButton(Key,BX-Extra,BY-Extra*.5f,Span+2*Extra,Label,true);
                GuideArrow({BX+Span+14+Extra,BY+26},{-1,0});
            };
            if(Lives)
            {
                Txt(TEXT("1 animal = 1 life"),LessonLeft+18,T+352,334,Cream,1.34f,true);
                Txt(TEXT("10 gold per life"),LessonLeft+18,T+401,334,Gold,1.24f,true);
                Txt(TEXT("We can bring animals back!"),Right,T+134,534,Gold,1.68f,true);
                Txt(TEXT("When bugs reach our grove, we lose lives."),Right,T+211,534,Cream,1.18f,true);
                Txt(TEXT("If we run out of lives, the game ends."),Right,T+254,534,Cream,1.18f,true);
                Txt(TEXT("Spend 10 gold here to bring one animal back."),Right,T+311,534,Mint,1.22f,true);
                KeyButton(76,X+816,T+397,171,TEXT("Close"),true);
                GuideArrow({X+804,T+420},{1,0});
            }
            else
            {
                Txt(Bought?TEXT("Nice! Our odds went up!"):TEXT("Want stronger seeds?"),Right,T+122,534,Gold,1.7f,true);
                Txt(Bought?TEXT("Here's our new chance of planting an Uncommon seed."):TEXT("An upgrade gives us a better chance with each seed."),
                    Right,T+190,534,Cream,1.17f,true);
                Txt(TEXT("Uncommon"),Right,T+248,534,SeedTints[1],1.37f,true);
                Txt(FString::Printf(TEXT("%d%%"),Prev),Right+78,T+297,135,Dim,1.94f,true);
                Art(TEXT("Arrow"),Right+244,T+299,46,46);
                Txt(FString::Printf(TEXT("%d%%"),Next),Right+322,T+297,135,Mint,2.05f,true);
                if(Bought)
                {
                    Txt(TEXT("Upgraded!"),LessonLeft+10,T+371,350,Mint,1.53f,true);
                    Txt(TEXT("Look for the green rim on Uncommon seeds."),Right,T+363,534,Cream,1.16f,true);
                    Point(Right+168,T+421,198,2707,TEXT("Next"));
                    if(!PC->ReducedMotion && PC->ShopNoteUntil>Now+1.5)
                        Motion(EFx::Scatter,{LessonLeft+185,T+172},183,FMath::Clamp(float((Now+2.4-PC->ShopNoteUntil)/.9),0.f,1.f));
                }
                else
                {
                    Txt(TEXT("Tap Upgrade to try it!"),Right,T+389,534,Mint,1.31f,true);
                    Point(LessonLeft+32,T+362,265,2,FString::Printf(TEXT("Upgrade   %dg"),M->GetQualityUpgradeCost()));
                }
            }
            return;
        }
        if(!Recap)KeyButton(76,X+866,T+18,142,TEXT("Close"),true);
        const bool Show=PC->ShopNoteUntil>Now;
        auto Card=[&](int Key,int I,FString Pic,FString Name,FString Rank,FString Desc,FString More,int Price)
        {
            const float L=X+32+I*330;
            if(I==0)GroveTrim(ETrim::Plant,L-1,T+95,318,228);
            if(I==2)Rect(L-8,T+114,1,178,Brass);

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
        Card(25,1,TEXT("Heart"),TEXT("Life"),FString::Printf(TEXT("%d of 50"),M->GetLives()),TEXT("+1 animal = +1 life"),TEXT(""),M->GetLives()<50?10:0);
        Card(2,0,TEXT("Sprig"),TEXT("Seed rarity"),FString::Printf(TEXT("Level %d of 8"),M->GetQualityLevel()),M->GetQualityLevel()==8?TEXT("Mythic 9%    Ancient 1%"):TEXT("Find rarer seeds more often"),TEXT(""),M->GetQualityUpgradeCost());
        const int BL=M->GetExtraChanceLevel();
        auto BoostRate=[&](int Level){
            const auto* Odds=M->GetReferenceData()->GetExtraChanceRecord(Level);
            return Odds?Odds->GetNumberField(TEXT("eligible_outcomes"))/FMath::Max(1.,Odds->GetNumberField(TEXT("roll_count"))):0.;
        };
        const double Rate=BoostRate(BL);
        const FString OddsText=BL<5?FString::Printf(TEXT("%.1f%%  to  %.1f%% per roll"),100*Rate,100*BoostRate(BL+1)):FString::Printf(TEXT("%.1f%% per roll"),100*Rate);
        Card(3,2,TEXT("Sparkle"),TEXT("Boost odds"),FString::Printf(TEXT("Level %d of 5"),BL),TEXT("Roll your chosen Mythic more often"),OddsText,M->GetExtraChanceUpgradeCost());
        if(M->GetQualityLevel()==8)
        {
            const bool Used=M->ChanceUsed();
            const bool Allowed=Planting && !M->WaveReady && M->GetRollsLeft()==5 && !Used;
            MenuRound(X+32,T+337,976,166,19,Ink);
            Txt(TEXT("Choose a seed to boost"),X+48,T+350,462,Gold,1.15f,true);
            KeyButton(27,X+50,T+402,72,TEXT("Prev"),!Used);
            SeedTile(M->ChanceTarget(),X+137,T+391,74);
            Txt(M->GetTowerDisplayName(M->ChanceTarget()),X+225,T+403,194,Cream,1.07f,true);
            Txt(Used?TEXT("Chosen"):TEXT("Target seed"),X+225,T+433,194,Mint,.95f,true);
            KeyButton(28,X+438,T+402,72,TEXT("Next"),!Used);
            Rect(X+528,T+353,1,133,Brass);
            Txt(FString::Printf(TEXT("%.1f%% chance per roll"),100*(1-FMath::Pow(1.-Rate,5.))),X+541,T+350,453,Gold,1.24f,true);
            Txt(TEXT("Up to one boosted seed this round"),X+541,T+382,453,Cream,1.f,true);
            const FString Label=Used?(M->ChanceArmed().IsEmpty()?TEXT("Boost used"):TEXT("Boost active")):
                !Allowed?FString::Printf(TEXT("Before planting   %dg"),M->ChancePrice()):FString::Printf(TEXT("Boost this round    %dg"),M->ChancePrice());
            KeyButton(29,X+594,T+424,343,Label,Allowed && M->GetGold()>=M->ChancePrice());
        }
        else
        {
            const int LevelFX=M->GetQualityLevel();
            Txt(TEXT("Seed odds after upgrade"),X+34,T+345,515,Cream,1.16f);
            Txt(FString::Printf(TEXT("Level %d to %d"),LevelFX,LevelFX+1),X+800,T+346,196,Gold,1.04f,true);
            int VisibleFX=0;
            for(int J=0;J<6;++J)
                if(M->GradePercent(LevelFX,J) || M->GradePercent(LevelFX+1,J))++VisibleFX;
            const float StepFX=987.f/FMath::Max(1,VisibleFX);
            int SlotFX=0;
            for(int J=0;J<6;++J)
            {
                const int Prev=M->GradePercent(LevelFX,J),Next=M->GradePercent(LevelFX+1,J);
                if(!Prev && !Next)continue;
                const float L=X+32+StepFX*SlotFX++,SpanFX=StepFX-14;
                const auto HueFX=SeedTints[J];
                if(SlotFX>1)Rect(L-7,T+408,1,72,Brass);
                const float Span=FMath::Min(190.f,SpanFX-12);
                const float Rail=L+(SpanFX-Span)*.5f;
                MenuRound(Rail,T+488,Span,6,3,Ink);
                if(Next>0)MenuRound(Rail,T+488,FMath::Max(6.f,Span*Next*.01f),6,3,HueFX);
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
        if(Recap)
        {
            // Keep the actual shop visible, but only allow the two tour controls.
            const bool Boost=PC->SchoolBoostSeen;
            GuideArrow({X+(Boost?850.f:190.f),T+106-5*LessonPulse},{0,1});
            S=OriginalScale;
            Buttons.Reset();
            Hit(-1,-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight);
            const float RecapX=W*.5f-510,Top=H-109;
            MenuRound(RecapX,Top,1020,96,20,Gold);
            MenuRound(RecapX+2,Top+2,1016,92,18,Ink);
            Txt(Boost?TEXT("Looking for a particular seed?"):TEXT("Put that gold to work!"),RecapX+15,Top+10,790,Gold,1.51f,true);
            Txt(Boost?TEXT("At rarity level 8, use Seed boost to aim for a specific Mythic seed."):
                TEXT("Spend gold on Seed rarity for better odds of rolling stronger seeds."),RecapX+15,Top+53,790,Cream,1.23f,true);
            const bool Hot=Hit(LessonTarget,RecapX+821,Top+17,177,62);
            LeafKey(3,RecapX+821,Top+17,177,62,Hot);
            ButtonText(Boost?TEXT("Close"):TEXT("Next"),RecapX+821,Top+32,177,Ink,1.37f,true);
            return;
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
