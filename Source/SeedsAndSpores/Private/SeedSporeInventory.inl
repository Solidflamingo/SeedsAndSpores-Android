    if(!GuideOpen && !M->IsGameOver())
    {

        if(PC->InventoryOpen)
        {
            if(M->WaitingForGarden) M->ViewedTips|=8;
            const bool OddsLesson=M->bSchool && LessonTarget==75;
            const bool Practice=M->bSchool && !PC->SchoolGarden && !OddsLesson;
            auto& Stock=PC->InventorySlots;
            Stock.Reset();
            PC->RecipeSites.Reset();PC->SiteRecipe=INDEX_NONE;
            for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
                if(!M->Draft.Contains(*It)) Stock.Add(*It);
            Stock.StableSort([](const auto& A,const auto& B)
            {
                if(A->IsSpore()!=B->IsSpore()) return !A->IsSpore();
                if(A->IsHybrid()!=B->IsHybrid()) return !A->IsHybrid();
                return A->GetBotanicalDisplayName()<B->GetBotanicalDisplayName();
            });
            const float X=W*.5f-561,T=H*.5f-284;
            Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight,Ink.CopyWithNewOpacity(.8f));
            // Keep tutorial taps inside Garden, even on missing ingredients and the backdrop.
            Hit(Practice?-1:64,0,0,W,H);
            Hit(-1,X,T,1122,568);
            Panel(X,T,1122,568);
            const bool Previewing=Goals.IsValidIndex(PC->GoalPage-80);
            PC->PreviewRecipe=Previewing?Goals[PC->GoalPage-80].Recipe:INDEX_NONE;
            const int Cols=Stock.Num()<=20?5:6;
            const int PerPage=Cols*5;
            const int Pages=FMath::Max(1,FMath::DivideAndRoundUp(Stock.Num(),PerPage));
            if(PC->InventoryPage<0)
            {
                const int Index=Stock.IndexOfByPredicate([&](const auto& Entry){return Entry.Get()==Selected;});
                PC->InventoryPage=FMath::Max(0,Index)/PerPage;
            }
            PC->InventoryPage=FMath::Clamp(PC->InventoryPage,0,Pages-1);
            const float Step=400.f/Cols;

            const bool Paged=!Previewing && Pages>1;
            if(Previewing)Heading(TEXT("Recipe preview"),X+19,T+39,Practice?400:252,1.36f);
            else Heading(TEXT("Your garden"),X+23,T+(Paged?28:40),400,1.42f);
            if(Paged)
            {
                for(int J=0;J<2;++J)
                {
                    const float U=X+(J?367:29);
                    const bool Can=J?PC->InventoryPage+1<Pages:PC->InventoryPage>0;
                    const bool Hover=Hit(Can?65+J:-1,U,T+15,50,48);
                    LeafKey(Can?3:7,U,T+15,50,48,Hover && Can);
                    Txt(J?TEXT(">"):TEXT("<"),U,T+24,50,Can?Ink:Dim,1.5f,true);
                }
                Txt(FString::Printf(TEXT("%d of %d"),PC->InventoryPage+1,Pages),X+118,T+45,210,Mint,.94f,true);
            }
            Rect(X+437,T+19,1,431,C(TEXT("45614e")));
            if(!Stock.Num() && !Previewing)Txt(TEXT("Keep a seed to start your garden"),X+24,T+230,389,Mint,1.13f,true);
            if(!Goals.Num())Txt(TEXT("Keep recipe ingredients to see matches here."),X+467,T+230,611,Dim,1.12f,true);
            if(!Previewing)for(int N=0;N<PerPage;++N)
            {
                const int Index=PC->InventoryPage*PerPage+N;
                if(!Stock.IsValidIndex(Index))break;
                const float U=X+23+Step*(N%Cols),V=T+84+75*(N/Cols);
                auto* Unit=Stock[Index].Get();
                const bool Down=Hit(200+Index,U,V,Step,76);
                const float D=FMath::Min(Step-6,69.f);
                SeedTile(Unit->GetTowerId(),U+(Step-D)*.5f,V+(76-D)*.5f,D,false,Down||Selected==Unit);
                if(Ready.Contains(Unit))Motion(EFx::Daisy,{U+Step-8,V+10},25,PC->ReducedMotion?.4f:LoopFX);
            }
            constexpr float RowH=74,ViewH=370,CardW=613;
            const float RowX=X+455,FirstY=T+86,LastY=FirstY+ViewH;
            PC->RecipeWindow=FBox2D(SafeOrigin+FVector2D(RowX,FirstY)*S,SafeOrigin+FVector2D(X+1102,LastY)*S);
            PC->RecipeScale=S;
            PC->RecipeLimit=FMath::Max(0.f,Goals.Num()*RowH-ViewH);
            if(PC->RecipeMouse && Mouse.Y>=0)
            {
                const float Delta=(PC->TouchStart.Y-Mouse.Y)/S;
                PC->bGesture|=FMath::Abs(Delta)>7.f;
                if(PC->bGesture)PC->RecipeOffset=PC->DragOrigin+Delta;
            }
            PC->RecipeOffset=FMath::Clamp(PC->RecipeOffset,0.f,PC->RecipeLimit);
            const bool Overflow=PC->RecipeLimit>0;
            if(Overflow)
            {
                Canvas->Canvas->Flush_GameThread();
                Canvas->Canvas->SetRenderTargetScissorRect(FIntRect(
                    FMath::RoundToInt(SafeOrigin.X+(RowX-3)*S),FMath::RoundToInt(SafeOrigin.Y+FirstY*S),
                    FMath::RoundToInt(SafeOrigin.X+(RowX+CardW+3)*S),FMath::RoundToInt(SafeOrigin.Y+LastY*S)));
            }
            for(int J=0;J<Goals.Num();++J)
            {
                const auto& Goal=Goals[J];
                const float U=RowX,V=FirstY+RowH*J-PC->RecipeOffset;
                if(V+RowH<=FirstY || V>=LastY) continue;
                const float Visible=FMath::Max(V,FirstY);
                const bool Down=Hit(80+J,U,Visible,CardW,FMath::Min(V+RowH,LastY)-Visible);
                const bool Active=Down||PC->GoalPage==80+J;
                const bool Complete=Goal.Missing.IsEmpty();
                const bool Tracked=PC->PinnedRecipes.Contains(Goal.Recipe);
                const bool Related=!Previewing && Selected && !M->Draft.Contains(Selected) && Goal.Parts.Contains(Selected->GetTowerId());
                if(Active||Related||Tracked)MenuRound(U,V,CardW,RowH-5,14,Active?Gold:Tracked?PinBlue:Mint);
                if(Active||Related||Tracked)MenuRound(U+2,V+2,CardW-4,RowH-9,12,C(TEXT("295042")));
                else if(Complete)MenuRound(U+2,V+2,CardW-4,RowH-9,12,C(TEXT("1e4837")));
                else Rect(U+9,V+RowH-4,CardW-18,1,C(TEXT("31604a")));
                constexpr float PlusGap=24.f;
                const float D=FMath::Min(RowH-15,(293.f-PlusGap*(Goal.Parts.Num()-1))/Goal.Parts.Num());
                const float TileY=V+(RowH-5-D)*.5f;
                auto Missing=Goal.Missing;
                float L=U+9;
                int PartsLeft=Goal.Parts.Num();
                for(const auto& Part:Goal.Parts)
                {
                    const bool Need=Missing.RemoveSingle(Part)>0;
                    SeedTile(Part,L,TileY,D,Need,!Need && Related && Selected->GetTowerId()==Part);
                    if(Need)
                    {
                        MenuRound(L+D-16,TileY-2,19,19,9,Gold);
                        Txt(TEXT("?"),L+D-16,TileY-2,19,Ink,.91f,true);
                    }
                    L+=D;
                    if(--PartsLeft>0)
                    {
                        const FVector2D Center(L+PlusGap*.5f,TileY+D*.5f);
                        Line(Center-FVector2D(6,0),Center+FVector2D(6,0),Cream,2.5);
                        Line(Center-FVector2D(0,6),Center+FVector2D(0,6),Cream,2.5);
                    }
                    L+=PlusGap;
                }
                const float ResultX=U+342;
                Art(TEXT("Arrow"),ResultX-34,V+(RowH-31)*.5f,26,26);
                SeedTile(Goal.Product,ResultX,TileY,D,false,Active);
                {
                    Txt(M->GetTowerDisplayName(Goal.Product),U+412,V+RowH*.5f-28,190,Cream,1.11f,true);
                    Txt(Complete?FString(TEXT("Ready")):Tracked?FString::Printf(TEXT("Pinned   %d left"),Goal.Missing.Num()):FString::Printf(TEXT("Need %d more"),Goal.Missing.Num()),U+412,V+RowH*.5f+2,190,Complete?Mint:Tracked?PinBlue:Gold,1.02f,true);
                }
            }
            if(Overflow)
            {
                Canvas->Canvas->Flush_GameThread();
                Canvas->Canvas->SetRenderTargetScissorRect(FIntRect(0,0,0,0));
            }
            Rect(RowX-1,T+75,CardW+2,1,C(TEXT("45614e")));
            auto GardenButton=[&](int Key,float LeftFX,float TopFX,float SpanFX,const FString& Label)
            {
                const bool Hot=Hit(Key,LeftFX,TopFX,SpanFX,46);
                LeafKey(Key==64?6:3,LeftFX,TopFX,SpanFX,46,Hot);
                ButtonText(Label,LeftFX+12,TopFX+12,SpanFX-24,Key==64?Cream:Ink,1.18f,true);
            };
            if(!Practice || LessonTarget==64)GardenButton(64,X+958,T+18,136,TEXT("Close"));

            const bool CanPin=Previewing && !Goals[PC->GoalPage-80].Missing.IsEmpty();
            Heading(StarterRecipes?TEXT("Starter recipes"):TEXT("Plant recipes"),X+453,T+39,Practice && Previewing?192:((Overflow||CanPin)?281:489),1.42f);
            if(CanPin && (!Practice || LessonTarget==187))
            {
                const bool Already=PC->PinnedRecipes.Contains(PC->PreviewRecipe);
                if(!Already && PC->PinnedRecipes.Num()>=PC->MaxPins)
                    Txt(TEXT("Unpin one first"),X+746,T+29,196,Gold,1.16f,true);
                else GardenButton(187,X+746,T+18,196,Already?TEXT("Unpin recipe"):TEXT("Pin recipe"));
            }
            if(Overflow)
            {
                if(!CanPin)Txt(Mobile?TEXT("Drag to scroll"):TEXT("Scroll for more"),X+744,T+30,198,Mint,1.03f,true);
                const float Grip=ViewH*ViewH/(ViewH+PC->RecipeLimit);
                MenuRound(X+1082,FirstY,9,ViewH,4,Ink);
                MenuRound(X+1081,FirstY+(ViewH-Grip)*PC->RecipeOffset/PC->RecipeLimit,11,Grip,5,Gold);
                if(PC->RecipeOffset<PC->RecipeLimit-1)
                    for(int Sign:{-1,1})Line({X+1086+Sign*8,LastY+3},{X+1086,LastY+10},Gold,3);
            }
            Rect(X+45,T+466,1032,1,C(TEXT("45614e")));
            if(Goals.IsValidIndex(PC->GoalPage-80))
            {
                const auto& Goal=Goals[PC->GoalPage-80];

                if(!Practice)GardenButton(PC->GoalPage,X+281,T+18,132,TEXT("Back"));
                const bool Complete=Goal.Missing.IsEmpty();
                const float Size=Complete?196:262, CX=X+219;
                Art(TEXT("Glint"),CX-Size*.56f,T+94,Size*1.12f,Size,Mint.CopyWithNewOpacity(.3f));
                Portrait(Goal.Product,CX-Size*.5f,T+93,Size);
                Txt(M->GetTowerDisplayName(Goal.Product),X+27,T+(Complete?295:374),386,Gold,1.52f,true);
                // Site choices stay with the finished plant. Odds remain visible in the footer.
                if(Complete)
                {
                    PC->SiteRecipe=Goal.Recipe;
                    Txt(TEXT("Tap a seed to choose where to combine."),X+32,T+334,376,Cream,1.01f,true);
                    TArray<FString> Remaining=Goal.Parts;
                    const float SiteSpacing=FMath::Min(85.f,386.f/FMath::Max(1,Remaining.Num()));
                    for(const auto& Weak:Stock)
                    {
                        auto* Plant=Weak.Get();
                        if(!Plant || !Remaining.RemoveSingle(Plant->GetTowerId()))continue;
                        const int Site=PC->RecipeSites.Add(Plant);
                        const float L=CX+(Site-Goal.Parts.Num()*.5f)*SiteSpacing;
                        const bool Down=Hit(2200+Site,L,T+368,SiteSpacing,79);
                        const float Dia=FMath::Min(65.f,SiteSpacing-6.f);
                        SeedTile(Plant->GetTowerId(),L+(SiteSpacing-Dia)*.5f,T+374,Dia,false,Down);
                    }
                }
            }
            if(Practice && !Previewing)
            {
                Txt(TEXT("These are the seeds we kept."),X+18,T+218,400,Mint,1.24f,true);
                Txt(TEXT("A recipe shows what they can grow into."),X+18,T+258,400,Cream,1.12f,true);
                Txt(TEXT("Tap Silver Ragwort to see what we need."),RowX+6,T+266,CardW-12,Gold,1.27f,true);
                Txt(TEXT("A question mark means a seed is missing."),RowX+6,T+310,CardW-12,Cream,1.15f,true);
                GuideArrow({RowX-7,FirstY+34},{1,0});
            }
            {
                const int Level=M->GetQualityLevel();
                const float L=X+31, Top=T+475, OddsStep=142.f;
                if(OddsLesson)LiftControl(L+94,Top+37,.056f);
                const bool Hot=Hit(75,L,Top,1057,72);
                LeafKey(0,L,Top,185,70,Hot);
                ButtonText(TEXT("Seed odds"),L+10,Top+11,165,Gold,1.12f,true);
                Txt(Level>=8?TEXT("Max level"):FString::Printf(TEXT("Level %d"),Level),L+10,Top+39,165,Cream,1.f,true);
                Chevron(L+163,Top+44,Gold);
                if(OddsLesson)Canvas->Canvas->PopTransform();
                for(int J=0;J<6;++J)
                {
                    const float Col=L+202+J*OddsStep;
                    const auto Tone=SeedTints[J];
                    ButtonText(SeedSporeGrades::Labels[J],Col+2,Top+9,OddsStep-4,Tone,1.01f,true);
                    ButtonText(SeedPercent(Level,J),Col+2,Top+37,OddsStep-4,Tone,1.36f,true);
                }
                if(OddsLesson)
                {
                    Panel(X+42,T+301,410,94);
                    Txt(M->GetCurrentWave()==6?TEXT("Let's look ahead!"):TEXT("Your rolls just got better!"),X+54,T+316,386,Gold,1.27f,true);
                    Txt(TEXT("Tap Seed Odds to compare levels."),X+54,T+354,386,Cream,1.1f,true);
                    GuideArrow({L+91,Top-4},{0,1});
                    Buttons.RemoveAll([](const auto& B){return B.Value!=-1 && B.Value!=75;});
                }
            }
            if(Practice)
            {
                if(Previewing)
                {
                    const bool Pin=LessonTarget==187;
                    Txt(Pin?TEXT("We're one seed away!"):TEXT("We've pinned it!"),RowX+6,T+241,CardW-12,Gold,1.42f,true);
                    Txt(Pin?TEXT("All we need is a Common Edelweiss."):TEXT("Look for the blue Pinned label when you plant."),
                        RowX+6,T+288,CardW-12,Cream,1.17f,true);
                    Txt(Pin?TEXT("Tap Pin Recipe so we can spot it later."):TEXT("When it turns up, let's keep it! Tap Close."),
                        RowX+6,T+329,CardW-12,Mint,1.19f,true);
                    GuideArrow({X+(Pin?734:946),T+41},{1,0});
                }
                Buttons.RemoveAll([&](const auto& B){return B.Value!=-1 && (B.Value!=LessonTarget || B.Key.GetSize().X>680*S);});
            }
            return;
        }
    }
