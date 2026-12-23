    if(Planting && !GuideOpen && !M->IsGameOver())
    {
        const float Step=FMath::Min(90.f,(Y-81)/5.f);
        const float Size=Step-12;
        const float X=W-57,Top=72.f;
        const int N=M->Draft.Num();
        TArray<ASeedSporeTower*> Linked;
        if(N==5 && Selected && M->Draft.Contains(Selected))
        {
            const auto Matches=M->MatchingRecipes(Selected);
            FString Product;
            if(Matches.IsValidIndex(PC->RecipePage)) M->MatchRecipe(Selected,Matches[PC->RecipePage],Linked,Product);
        }
        const float Age=Now-PC->SproutAt;
        const bool NewSeed=N>0 && Age<1.35f && M->Draft.Last().IsValid();
        // A vertical stem holds the five choices in planting order.
        Hit(-1,X-49,Top,100,5*Step);
        Line(FVector2D(X,Top+.5f*Step),FVector2D(X,Top+4.5f*Step),Ink,10);
        Line(FVector2D(X,Top+.5f*Step),FVector2D(X,Top+4.5f*Step),Brass,3);
        for(int I=0;I<5;++I)
        {
            const float CY=Top+(I+.5f)*Step;
            auto* Plant=M->Draft.IsValidIndex(I)?M->Draft[I].Get():nullptr;
            const bool Fresh=NewSeed && I==N-1;
            const bool Down=Hit(Plant?10+I:-1,X-49,Top+I*Step,100,Step);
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
                const float TileD=Step-23+Pulse*4;
                if(Finishers.Contains(Plant->GetTowerId()))
                {
                    const float GlowFX=PC->ReducedMotion?1.f:.8f+.2f*FMath::Sin(Now*5);
                    Art(TEXT("Glint"),CX-D,CY-D,D*2,D*2,Mint.CopyWithNewOpacity(GlowFX));
                    MenuRound(CX-TileD*.5f-4,CY-Step*.5f-1,TileD+8,TileD+8,14,Mint.CopyWithNewOpacity(GlowFX));
                    Ring(Plant->GetActorLocation(),73,Mint.CopyWithNewOpacity(GlowFX),3);
                }
                SeedTile(Plant->GetTowerId(),CX-TileD*.5f,CY-Step*.5f+3,TileD,false,Chosen||Down);
                const float TagY=CY+Step*.5f-26;
                Round(CX-45,TagY,90,24,9,Hue);
                Round(CX-43,TagY+2,86,20,8,Ink);
                Txt(SeedSporeGrades::Labels[RankIndex],CX-42,TagY+2,84,Hue,1.f,true);
                if(Linked.Contains(Plant))
                {
                    const float Bloom=23+3*FMath::Sin(Now*5);
                    Art(TEXT("Petal"),CX+D*.28f,CY-D*.53f,Bloom,Bloom);
                }
                else if(Ready.Contains(Plant)) Art(TEXT("Sparkle"),CX+D*.22f,CY-D*.51f,23,23);
                const FString* Finish=Finishers.Find(Plant->GetTowerId());
                if(Finish)
                {
                    const float Badge=Fresh?32+Pulse*10:29;
                    Art(TEXT("Sprig"),CX-D*.6f,CY-D*.1f,Badge,Badge);
                    if(Chosen && !PC->InventoryOpen && !GuideOpen)
                    {
                        Frame(W-403,Y-57,279,52,Ink,Mint);
                        Portrait(*Finish,W-396,Y-53,44);
                        Txt(TEXT("Keep to unlock"),W-343,Y-52,206,Mint,.88f);
                        Txt(M->GetTowerDisplayName(*Finish),W-343,Y-31,206,Gold,1.f);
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
                    const float L=CX-D*.5f-220;
                    Frame(L,CY-22,207,44,Ink,Hue);
                    Txt(Plant->GetBotanicalDisplayName(),L+9,CY-11,190,Hue,1.07f,true);
                }
                if(Chosen || Down) Ring(Plant->GetActorLocation(),62+4*FMath::Sin(Now*5),Gold,2.5f);
            }
            else Txt(FString::FromInt(I+1),CX-17,CY-11,34,Dim,1.27f,true);
        }
    }
