    if(Planting && !M->WaveReady && !GuideOpen && !M->IsGameOver())
    {
        const float Step=FMath::Min(90.f,(Y-81)/5.f);
        const float Size=Step-12;
        const float X=W-57,Top=72.f;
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
            const bool Down=Hit(Plant?10+I:-1,X-117,Top+I*Step,169,Step);
            const bool Chosen=Plant && Plant==Selected;
            const float Pulse=Fresh?FMath::Sin(FMath::Clamp(Age/.45f,0.f,1.f)*PI):0.f;
            const float CX=X-(Chosen?8.f:0.f)-Pulse*9-(Down?5.f:0.f);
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
                const float TileD=Step-9+Pulse*3;
                if(LuckySeeds.Contains(Plant))
                {
                    Art(TEXT("Glint"),CX-D,CY-D,D*2,D*2,Violet.CopyWithNewOpacity(DrawPulse));
                    MenuRound(CX-TileD*.5f-4,CY-Step*.5f-1,TileD+8,TileD+8,14,Violet);
                }
                else if(Finishers.Contains(Plant->GetTowerId()))
                {
                    const float GlowFX=PC->ReducedMotion?1.f:.8f+.2f*FMath::Sin(Now*5);
                    Art(TEXT("Glint"),CX-D,CY-D,D*2,D*2,Mint.CopyWithNewOpacity(GlowFX));
                    MenuRound(CX-TileD*.5f-4,CY-Step*.5f-1,TileD+8,TileD+8,14,Mint.CopyWithNewOpacity(GlowFX));
                    GroundArc(Plant->GetActorLocation(),73,Mint.CopyWithNewOpacity(GlowFX),3);
                }
                SeedTile(Plant->GetTowerId(),CX-TileD*.5f,CY-Step*.5f+3,TileD,false,Chosen||Down);
                const float TagY=CY-13,TagX=CX-TileD*.5f-39;
                Round(TagX-46,TagY,92,28,11,Hue);
                Round(TagX-44,TagY+2,88,24,9,Ink);
                Txt(SeedSporeGrades::Labels[RankIndex],TagX-43,TagY+4,86,Hue,1.f,true);
                if(Chosen)
                {
                    MenuRound(TagX-46,TagY+28,92,20,9,Gold);
                    Txt(TEXT("Selected"),TagX-45,TagY+29,90,Ink,.88f,true);
                }
                if(LuckySeeds.Contains(Plant))
                {
                    const float Bloom=24+3*DrawPulse;
                    MenuRound(CX+D*.22f,CY-D*.54f,Bloom,Bloom,Bloom*.5f,C(TEXT("682396")));
                    Spark({CX+D*.22f+Bloom*.5f,CY-D*.54f+Bloom*.5f},9,Lavender);
                }
                else if(Ready.Contains(Plant)) Art(TEXT("Sparkle"),CX+D*.22f,CY-D*.51f,23,23);
                MenuRound(CX-D*.61f,CY-Step*.5f+1,21,21,10,Gold);
                Txt(TEXT("i"),CX-D*.61f,CY-Step*.5f+1,21,Ink,.92f,true);
                const FString* Finish=Finishers.Find(Plant->GetTowerId());
                if(Finish)
                {
                    const float Badge=Fresh?32+Pulse*10:29;
                    Art(TEXT("Sprig"),CX-D*.65f,CY+D*.14f,Badge,Badge);
                    if(Chosen && !PC->InventoryOpen && !GuideOpen)
                    {
                        const float V=Y-(PC->TouchDetails.Get()==Plant?150:57);
                        Frame(W-477,V,279,52,Ink,Mint);
                        Portrait(*Finish,W-470,V+4,44);
                        Txt(TEXT("Keep to unlock"),W-417,V+5,206,Mint,.88f);
                        Txt(M->GetTowerDisplayName(*Finish),W-417,V+26,206,Gold,1.f);
                    }
                }
                if(Fresh && LastReveal!=PC->SproutAt)
                {
                    LastReveal=PC->SproutAt;
                    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
                        Audio->GardenSound(RankIndex==5?TEXT("PrimordialReveal"):RankIndex==4?TEXT("AncientReveal"):RankIndex==3?TEXT("EpicReveal"):Finish?TEXT("Ready"):RankIndex==2?TEXT("RareReveal"):RankIndex==1?TEXT("GreenReveal"):TEXT("Reveal"));
                }
                if(!Finish && Fresh && !Selected && !PC->InventoryOpen)
                {
                    const float L=CX-D*.5f-303;
                    Frame(L,CY-22,207,44,Ink,Hue);
                    Txt(Plant->GetBotanicalDisplayName(),L+9,CY-11,190,Hue,1.07f,true);
                }
                if(Down && !Chosen) GroundArc(Plant->GetActorLocation(),62+4*FMath::Sin(Now*5),Gold,2.5f);
            }
            else Txt(FString::FromInt(I+1),CX-17,CY-11,34,Dim,1.27f,true);
        }
    }
