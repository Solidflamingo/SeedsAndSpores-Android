    if(Planting && !M->WaveReady && !GuideOpen && !M->IsGameOver())
    {
        const float Step=FMath::Min(104.f,(Y-78)/5.f);
        const float Size=Step-9;
        const float X=W-61,Top=68.f;
        const int N=M->Draft.Num();
        const float Age=Now-PC->SproutAt;
        const bool NewSeed=N>0 && Age<1.35f && M->Draft.Last().IsValid();
        // A vertical stem holds the five choices in planting order.
        Hit(-1,X-117,Top,169,5*Step);
        Line(FVector2D(X,Top+.5f*Step),FVector2D(X,Top+4.5f*Step),Ink,10);
        Line(FVector2D(X,Top+.5f*Step),FVector2D(X,Top+4.5f*Step),Brass,3);
        for(int I=0;I<5;++I)
        {
            const float CY=Top+(I+.5f)*Step;
            auto* Plant=M->Draft.IsValidIndex(I)?M->Draft[I].Get():nullptr;
            const bool Fresh=NewSeed && I==N-1;

            const bool Chosen=Plant && Plant==Selected;
            const bool Needed=Plant && PC->TrackedRecipe>=0 && Wanted.Contains(Plant->GetTowerId());
            const bool Down=Hit(Plant?10+I:-1,X-(Chosen?218:145),Top+I*Step,Chosen?277:204,Step);
            const float Pulse=Fresh && !PC->ReducedMotion?FMath::Sin(FMath::Clamp(Age/.45f,0.f,1.f)*PI):0.f;
            const float CX=X-(Chosen?68.f:0.f)-Pulse*9-(Down&&!PC->ReducedMotion?5.f:0.f);
            const float D=Size+(Chosen?7.f:0.f)+Pulse*5;
            if(Chosen || (Down && Plant))
            {
                Art(TEXT("Glint"),CX-D*.8f,CY-D*.8f,D*1.6f,D*1.6f,Gold);
                Line(FVector2D(CX-D*.55,CY-6),FVector2D(CX-D*.64,CY),Gold,4);
                Line(FVector2D(CX-D*.55,CY+6),FVector2D(CX-D*.64,CY),Gold,4);
            }
            if(!Plant) Art(TEXT("Socket"),CX-D*.5f,CY-D*.5f,D,D);
            if(Plant)
            {
                const int RankIndex=FMath::Clamp(Plant->GrowthTier(),0,5);
                const auto Hue=SeedTints[RankIndex];
                if(RankIndex>=2) Art(TEXT("Glint"),CX-D*.72f,CY-D*.79f,D*1.44f,D*1.44f,Hue.CopyWithNewOpacity(.52f+Pulse*.4f));
                const float TileD=Step-7+Pulse*2+(Chosen?9:0);
                const float TileTop=CY-TileD*.5f-1;
                if(Chosen)
                {
                    const auto Selection=LuckySeeds.Contains(Plant)?Violet:Gold;
                    MenuRound(CX-TileD*.5f-6,TileTop-6,TileD+12,TileD+12,16,Selection.CopyWithNewOpacity(.7f*DrawPulse));
                    MenuRound(CX-TileD*.5f-3,TileTop-3,TileD+6,TileD+6,14,Selection);
                    const float Mark=CX+TileD*.5f+26;
                    MenuRound(Mark-17,CY-17,34,34,17,Selection);
                    Line({Mark-9,CY},{Mark-2,CY+7},Ink,4);
                    Line({Mark-2,CY+7},{Mark+10,CY-7},Ink,4);
                }
                if(LuckySeeds.Contains(Plant))
                {
                    Art(TEXT("Glint"),CX-D,CY-D,D*2,D*2,Violet.CopyWithNewOpacity(DrawPulse));
                    MenuRound(CX-TileD*.5f-4,TileTop-4,TileD+8,TileD+8,14,Violet);
                }
                else if(Finishers.Contains(Plant->GetTowerId()))
                {
                    const float GlowFX=PC->ReducedMotion?1.f:.8f+.2f*FMath::Sin(Now*5);
                    Art(TEXT("Glint"),CX-D,CY-D,D*2,D*2,Mint.CopyWithNewOpacity(GlowFX));
                    MenuRound(CX-TileD*.5f-4,TileTop-4,TileD+8,TileD+8,14,Mint.CopyWithNewOpacity(GlowFX));
                    GroundArc(Plant->GetActorLocation(),73,Mint.CopyWithNewOpacity(GlowFX),3);
                }
                SeedTile(Plant->GetTowerId(),CX-TileD*.5f,TileTop,TileD,false,Chosen||Down,true);
                const float TagY=CY-13,TagX=CX-TileD*.5f-39;
                Round(TagX-46,TagY,92,28,11,Hue);
                Round(TagX-44,TagY+2,88,24,9,Ink);
                Txt(SeedSporeGrades::Labels[RankIndex],TagX-43,TagY+4,86,Hue,1.f,true);
                if(Needed && !LuckySeeds.Contains(Plant))
                {
                    MenuRound(TagX-46,TagY+27,92,23,10,Mint);
                    Txt(TEXT("Pinned"),TagX-45,TagY+28,90,Ink,.94f,true);
                }
                else if(Chosen)
                {
                    MenuRound(TagX-46,TagY+28,92,20,9,LuckySeeds.Contains(Plant)?Lavender:Gold);
                    Txt(TEXT("Selected"),TagX-45,TagY+29,90,Ink,.88f,true);
                }
                if(LuckySeeds.Contains(Plant))
                {
                    const float Bloom=24+3*DrawPulse;
                    MenuRound(CX+D*.22f,CY-D*.54f,Bloom,Bloom,Bloom*.5f,C(TEXT("682396")));
                    Motion(EFx::OrchidBloom,{CX+D*.22f+Bloom*.5f,CY-D*.54f+Bloom*.5f},Bloom*1.16f,LoopFX);
                }
                else if(Ready.Contains(Plant)) Motion(EFx::Daisy,{CX+D*.38f,CY-D*.35f},33,LoopFX);

                const FString* Finish=Needed && Wanted.Num()==1?&GoalProduct:Finishers.Find(Plant->GetTowerId());
                if(Finish)
                {
                    // Anchor the reward to its seed so it follows the selection.
                    const float Beat=PC->ReducedMotion?0.f:.5f+.5f*FMath::Sin(Now*5);
                    const float BX=CX+TileD*.39f,BY=CY+TileD*.28f;
                    const float Radius=18+Beat*2;
                    MenuRound(BX-Radius-3,BY-Radius-3,2*Radius+6,2*Radius+6,Radius+3,Mint);
                    MenuRound(BX-Radius,BY-Radius,2*Radius,2*Radius,Radius,Ink);
                    Portrait(*Finish,BX-Radius,BY-Radius,Radius*2);
                    Spark({BX-14,BY-13},6+4*Beat,Gold);
                    if(Chosen && !PC->InventoryOpen && !GuideOpen && !M->QuickGuide)
                    {
                        const float U=TagX-304,V=CY-29;
                        Line({U+242,CY},{TagX-46,CY},Mint,3);
                        MenuRound(U,V,244,58,15,Mint);
                        MenuRound(U+2,V+2,240,54,13,Ink);
                        Portrait(*Finish,U+6,V+5,48);
                        Txt(TEXT("Keep to unlock"),U+60,V+6,174,Mint,.91f);
                        Txt(M->GetTowerDisplayName(*Finish),U+60,V+28,174,Gold,1.03f);
                    }
                }
                if(Fresh && LastReveal!=PC->SproutAt)
                {
                    LastReveal=PC->SproutAt;
                    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
                        Audio->GardenSound(RankIndex==5?TEXT("PrimordialReveal"):RankIndex==4?TEXT("AncientReveal"):RankIndex==3?TEXT("EpicReveal"):Finish?TEXT("Ready"):RankIndex==2?TEXT("RareReveal"):RankIndex==1?TEXT("GreenReveal"):TEXT("Reveal"));
                }
                if(Needed && !Finish && (Fresh||Chosen) && !M->QuickGuide)
                {
                    const float U=TagX-274;
                    MenuRound(U,CY-26,223,52,14,Ink);
                    Portrait(GoalProduct,U+3,CY-25,50);
                    Txt(M->GetTowerDisplayName(GoalProduct),U+55,CY-11,159,Mint,1.02f);
                }
                else if(!Finish && Fresh && !Selected && !PC->InventoryOpen)
                {
                    const float L=CX-D*.5f-303;
                    Frame(L,CY-22,207,44,Ink,Hue);
                    Txt(Plant->GetBotanicalDisplayName(),L+9,CY-11,190,Hue,1.07f,true);
                }
                if(Down && !Chosen) GroundArc(Plant->GetActorLocation(),62+4*FMath::Sin(Now*5),Gold,2.5f);
            }
            else if(I==N && PC->IsBuilding())
            {
                const auto Tone=Mint.CopyWithNewOpacity(.38f+.5f*DrawPulse);
                MenuRound(CX-D*.5f,CY-D*.5f,D,D,D*.5f,Tone);
                MenuRound(CX-D*.5f+3,CY-D*.5f+3,D-6,D-6,D*.5f-3,Ink);
                Art(TEXT("Sprig"),CX-19,CY-19,38,38);
                MenuRound(CX-141,CY-16,102,32,12,Ink);
                Txt(FString::Printf(TEXT("%d of 5"),N+1),CX-140,CY-12,100,Mint,1.06f,true);
            }
            else Txt(FString::FromInt(I+1),CX-17,CY-11,34,Dim,1.27f,true);
        }
    }
