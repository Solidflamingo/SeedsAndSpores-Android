    if(Planting && !M->WaveReady && !GuideOpen && !M->IsGameOver())
    {
        const float Top=84.f;
        const float Step=FMath::Min(104.f,(Y-Top-21)/5.f);
        const float Size=Step-9;
        const float X=W-63;
        const int N=M->Draft.Num();
        const float Age=Now-PC->SproutAt;
        const bool NewSeed=N>0 && Age<1.35f && M->Draft.Last().IsValid();
        // A vertical stem holds the five choices in planting order.
        GroveTrim(ETrim::Vine,X-39,Top+.28f*Step,78,4.46f*Step);
        for(int I=0;I<5;++I)
        {
            const float CY=Top+(I+.5f)*Step;
            auto* Plant=M->Draft.IsValidIndex(I)?M->Draft[I].Get():nullptr;
            const bool Fresh=NewSeed && I==N-1;

            const bool Chosen=Plant && Plant==Selected;
            const FString* PinnedGoal=Plant?Wanted.Find(Plant->GetTowerId()):nullptr;
            const bool Needed=PinnedGoal!=nullptr;
            const bool Spore=Plant && SporeSeeds.Contains(Plant);
            const bool SpecialPlant=Plant && BloomSeeds.Contains(Plant);
            const bool Pair=Plant && PairSeeds.Contains(Plant);
            const bool OneShot=Spore || SpecialPlant;
            const FString* Finish=Needed && FinalPins.Contains(Plant->GetTowerId())?PinnedGoal:Plant?Finishers.Find(Plant->GetTowerId()):nullptr;
            const bool Signal=OneShot || Needed || Finish || Pair;
            const auto MatchColor=Spore?SporeTint:OneShot?OneShotPurple:Needed?PinBlue:Finish?RecipeGreen:Gold;
            // Soft light at the crown, leaving the soil rim and selection arrow alone.
            if(Signal && !PC->InventoryOpen && !PC->ShopOpen && !PC->Fusing() &&
                PC->TourTime<0 && !Plant->IsHidden())
            {
                if(!PC->ReducedMotion)Plant->RollCueUntil=GetWorld()->GetTimeSeconds()+.1f;
                const auto Crown=Screen(Plant->GetActorLocation()+FVector(0,0,Plant->RollLift+Plant->CrownHeight()*.62));
                const float Width=FMath::Max(9.f,float(Plant->CrownWidth()*AxisX.Size()));
                const float Halo=Width*(1.17f+.21f*DrawPulse);
                const auto Tint=MatchColor.CopyWithNewOpacity(.32f+.4f*DrawPulse);
                for(float Side:{-1.f,1.f})
                {
                    const float Mid=Crown.X+Side*.39f*Width;
                    Art(TEXT("Glint"),Mid-Halo*.5f,Crown.Y-Halo*.55f,Halo,Halo*.94f,Tint);
                }
            }
            // Unrolled sockets and gaps in the stem are decorative. Only the
            // actual portrait, rarity label and selection tick intercept the board.
            const bool Down=Plant && ((PC->bContact[0] && PC->TouchCommand==10+I && !PC->bGesture) ||
                (PC->FlashCommand==10+I && PC->FlashUntil>FPlatformTime::Seconds()));
            const float Pulse=Fresh && !PC->ReducedMotion?FMath::Sin(FMath::Clamp(Age/.45f,0.f,1.f)*PI):0.f;
            const bool Invite=Plant && (LessonTarget==10+I || (!M->bSchool && Chosen && LuckySeeds.Contains(Plant) && Now-LuckyAt<2.5f));
            const float BeatFX=Invite?(PC->ReducedMotion?.65f:.5f+.5f*FMath::Sin(Now*5.4f)):0.f;
            // A brief, staggered shake with a rest between beats. Tap slots stay stationary.
            const float Cycle=FMath::Frac(float(Now*.54f+.063f*I));
            const float Wiggle=Signal && !PC->ReducedMotion && Cycle<.33f?
                4.f*FMath::Sin(Cycle*38.f)*FMath::Sin(Cycle*9.52f):0.f;
            const float CX=X+Wiggle-(Invite?12+BeatFX*6:0)-(CoachChoice?12.f:0.f)-(Chosen?68.f:0.f)-Pulse*9-(Down&&!PC->ReducedMotion?5.f:0.f);
            const float D=Size+(Chosen?7.f:0.f)+Pulse*5;
            if(Chosen || (Down && Plant))
            {
                Art(TEXT("Glint"),CX-D*.8f,CY-D*.8f,D*1.6f,D*1.6f,Gold);
                Line(FVector2D(CX-D*.55,CY-6),FVector2D(CX-D*.64,CY),Gold,4);
                Line(FVector2D(CX-D*.55,CY+6),FVector2D(CX-D*.64,CY),Gold,4);
            }
            if(!Plant) GroveTrim(ETrim::Socket,CX-D*.47f,CY-D*.47f,D*.94f,D*.94f);
            if(Plant)
            {
                const int RankIndex=FMath::Clamp(Plant->GrowthTier(),0,5);
                const auto Hue=SeedTints[RankIndex];
                if(RankIndex>=2) Art(TEXT("Glint"),CX-D*.72f,CY-D*.79f,D*1.44f,D*1.44f,Hue.CopyWithNewOpacity(.52f+Pulse*.4f));
                const float TutorialLift=CoachChoice && !PC->ReducedMotion && (!CoachDecision || Chosen)?
                    4.f*FMath::Square(.5f+.5f*FMath::Sin(4.3f*Now-I*.54f)):0.f;
                const float TileD=FMath::Min(Step-(Chosen?13.f:17.f),
                    Step-19+Pulse*2+(Chosen?5:0)+TutorialLift+BeatFX*4);
                if(Invite)
                {
                    const auto InviteTint=MatchColor;
                    Art(TEXT("Glint"),CX-D*1.23f,CY-D*1.23f,D*2.46f,D*2.46f,InviteTint.CopyWithNewOpacity(.45f+.54f*BeatFX));
                    GroveTrim(ETrim::Rim,CX-TileD*.5f-10,CY-TileD*.5f-11,TileD+20,TileD+20,Gold.CopyWithNewOpacity(.55f+.44f*BeatFX));
                }
                const float TileTop=CY-TileD*.5f;
                Hit(10+I,CX-TileD*.5f-3,TileTop-3,TileD+6,TileD+6);
                if(Chosen)Hit(10+I,CX+TileD*.5f,CY-26,50,52);
                if(LessonTarget==10+I)LessonPortrait=FBox2D(SafeOrigin+FVector2D(CX-TileD*.5f,TileTop)*S,
                    SafeOrigin+FVector2D(CX+TileD*.5f,TileTop+TileD)*S);
                if(Chosen)
                {
                    const auto Selection=MatchColor;
                    GroveTrim(ETrim::Rim,CX-TileD*.5f-7,TileTop-7,TileD+14,TileD+14,Selection.CopyWithNewOpacity(DrawPulse));
                    const float Mark=CX+TileD*.5f+25;
                    GroveTrim(ETrim::Tick,Mark-26,CY-26,52,52);
                    Line({Mark-9,CY},{Mark-2,CY+7},Ink,4);
                    Line({Mark-2,CY+7},{Mark+10,CY-7},Ink,4);
                }
                if(Signal)
                {
                    // One outer pulse keeps the inner rarity colour readable.
                    const float Beat=PC->ReducedMotion?.65f:.5f+.5f*FMath::Sin(Now*5.1f);
                    const float Blur=D*(.89f+.27f*Beat);
                    Art(TEXT("Glint"),CX-Blur,CY-Blur,2*Blur,2*Blur,MatchColor.CopyWithNewOpacity(.53f+.45f*Beat));
                    if(!PC->ReducedMotion)
                    {
                        const double Orbit=Now*3.+I;
                        const float SPX=CX+.52f*TileD*cos(Orbit),SPY=CY+.52f*TileD*sin(Orbit);
                        Art(TEXT("Glint"),SPX-14,SPY-14,28,28,MatchColor);
                    }
                    const float Spread=6+Beat*1.5f;
                    GroveTrim(ETrim::Rim,CX-TileD*.5f-Spread,TileTop-Spread,TileD+2*Spread,TileD+2*Spread,
                        MatchColor.CopyWithNewOpacity(.50f+.36f*Beat));
                    GroveTrim(ETrim::Rim,CX-TileD*.5f-6,TileTop-6,TileD+12,TileD+12,MatchColor);
                }
                const float TagY=CY-16,TagX=CX-TileD*.5f-47;
                Hit(10+I,TagX-49,TagY-2,96,Signal?51:36);
                // Back the lettering with opaque cloth, even over the pale road and bright grass.
                Textile(0,TagX-56,TagY,112,Signal?29:32,FLinearColor(.76f,.85f,.84f,1));
                GroveTrim(ETrim::Label,TagX-58,TagY-2,126,36,C(TEXT("163930")));
                const auto Letter=RankIndex==0?FLinearColor::White:Hue;
                Txt(SeedSporeGrades::Labels[RankIndex],TagX-52,TagY+(Signal?3:5),94,Letter,1.04f,true);
                SeedTile(Plant->GetTowerId(),CX-TileD*.5f,TileTop,TileD,false,Chosen||Down,true);
                if(Signal)
                {
                    MenuRound(TagX-48,TagY+27,96,22,10,MatchColor);
                    Txt(Spore?TEXT("Spore"):OneShot?TEXT("Special"):Needed?TEXT("Pinned"):Finish?TEXT("Last seed"):TEXT("Pair"),TagX-46,TagY+28,92,Ink,.93f,true);
                }
                // The rail shows the matching Blender portraits even while the arrow
                // takes priority in the world. Leave the lower corner for a recipe result.
                int BadgeIndex=0;
                auto Badge=[&](const TCHAR* Name)
                {
                    const float Dia=FMath::Clamp(TileD*.37f,21.f,29.f);
                    const float Side=BadgeIndex==0?.355f:BadgeIndex==1?-.355f:0.f;
                    const float BX=CX+TileD*Side,BY=CY-TileD*(BadgeIndex<2?.353f:.424f);
                    ++BadgeIndex;
                    MenuRound(BX-Dia*.5f,BY-Dia*.5f,Dia,Dia,Dia*.5f,Ink);
                    Art(Name,BX-Dia*.5f,BY-Dia*.5f,Dia,Dia);
                };
                if(Spore)Badge(TEXT("RollSpore"));
                if(SpecialPlant)Badge(TEXT("RollBloom"));
                if(Pair)Badge(TEXT("RollTwins"));

                if(Finish && !OneShot)
                {
                    // Anchor the reward to its seed so it follows the selection.
                    const float Beat=PC->ReducedMotion?0.f:.5f+.5f*FMath::Sin(Now*5);
                    const float BX=CX+TileD*.39f,BY=CY+TileD*.28f;
                    const float Radius=18+Beat*2;
                    MenuRound(BX-Radius-3,BY-Radius-3,2*Radius+6,2*Radius+6,Radius+3,MatchColor);
                    MenuRound(BX-Radius,BY-Radius,2*Radius,2*Radius,Radius,Ink);
                    Portrait(*Finish,BX-Radius,BY-Radius,Radius*2);
                    Spark({BX-14,BY-13},6+4*Beat,Gold);
                    if((Chosen || (Fresh && !DraftSeed)) && !PC->InventoryOpen && !PC->ShopOpen && !GuideOpen && !M->QuickGuide && !M->bSchool)
                    {
                        const float U=TagX-304,V=CY-29;
                        Line({U+242,CY},{TagX-46,CY},MatchColor,3);
                        MenuRound(U-2,V-2,246,62,17,MatchColor);
                        MenuRound(U,V,244,58,15,MatchColor);
                        MenuRound(U+2,V+2,240,54,13,Ink);
                        Portrait(*Finish,U+6,V+5,48);
                        Txt(TEXT("Keep to unlock"),U+60,V+6,174,MatchColor,.91f);
                        Txt(M->GetTowerDisplayName(*Finish),U+60,V+28,174,Gold,1.03f);
                    }
                }
                if(Fresh && LastReveal!=PC->SproutAt)
                {
                    LastReveal=PC->SproutAt;
                    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
                    {
                        static const FName Cues[]={TEXT("Reveal"),TEXT("GreenReveal"),TEXT("RareReveal"),TEXT("EpicReveal"),TEXT("AncientReveal"),TEXT("PrimordialReveal")};
                        Audio->GardenSound(Cues[RankIndex]);
                        if(Finish && RankIndex<3 && LuckySeeds.IsEmpty())Audio->GardenSound(TEXT("Ready"));
                    }
                }
                if(Needed && !Finish && !OneShot && (Fresh||Chosen) && !M->QuickGuide && !M->bSchool)
                {
                    const float U=TagX-274;
                    MenuRound(U,CY-26,223,52,14,Ink);
                    Portrait(*PinnedGoal,U+3,CY-25,50);
                    Txt(M->GetTowerDisplayName(*PinnedGoal),U+55,CY-11,159,PinBlue,1.02f);
                }
                else if(!Finish && !OneShot && Fresh && !Selected && !PC->InventoryOpen && !M->bSchool)
                {
                    const float L=CX-D*.5f-303;
                    Frame(L,CY-22,207,44,Ink,Hue);
                    Txt(Plant->GetBotanicalDisplayName(),L+9,CY-11,190,Hue,1.07f,true);
                }
            }
            else if(I==N && PC->IsBuilding())
            {
                const auto Tone=Mint.CopyWithNewOpacity(.38f+.5f*DrawPulse);
                GroveTrim(ETrim::Rim,CX-D*.5f,CY-D*.5f,D,D,Tone);
                GroveTrim(ETrim::Inset,CX-D*.5f,CY-D*.5f,D,D);
                Art(TEXT("Sprig"),CX-19,CY-19,38,38);
                if(!M->bSchool)
                {
                    MenuRound(CX-141,CY-16,102,32,12,Ink);
                    Txt(FString::Printf(TEXT("%d of 5"),N+1),CX-140,CY-12,100,Mint,1.06f,true);
                }
            }
            else Txt(FString::FromInt(I+1),CX-17,CY-11,34,Dim,1.27f,true);
        }
    }
