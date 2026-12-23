    if(!GuideOpen && !M->IsGameOver())
    {

        {
            const float BX=GardenX,BY=GardenY;
            const bool Hot=Hit(64,BX,BY,GardenWidth,GardenHeight);
            Frame(BX,BY,GardenWidth,GardenHeight,Hot?C(TEXT("946737")):PC->InventoryOpen?C(TEXT("276344")):Ink,Gold);
            if(PC->TrackedRecipe>=0 && !PC->InventoryOpen && GoalTotal>0)
            {
                Portrait(GoalProduct,BX+6,BY+(GardenHeight-53)*.5f,53);
                for(int J=0;J<GoalTotal;++J)
                    MenuRound(BX+GardenWidth*.64f+(J-GoalTotal*.5f)*20,BY+GardenHeight-17,16,6,3,J<GoalTotal-Wanted.Num()?Mint:C(TEXT("466660")));
            }
            else Art(TEXT("Sprig"),BX+12,BY+(GardenHeight-44)*.5f,44,44);
            Txt(PC->InventoryOpen?TEXT("Close"):TEXT("Garden"),BX+53,BY+GardenHeight*.5f-16-(PC->TrackedRecipe>=0&&!PC->InventoryOpen?6:0),GardenWidth-60,Cream,Mobile?1.47f:1.18f,true);
        }

        const int PriceFX=M->GetQualityLevel()<8?M->GetQualityUpgradeCost():M->GetExtraChanceUpgradeCost();
        const bool CanAfford=PriceFX>0 && M->GetGold()>=PriceFX;
        const bool ShopHover=Hit(75,GardenX,ShopY,GardenWidth,GardenHeight);
        if(CanAfford)
        {
            MenuRound(GardenX-5,ShopY-5,GardenWidth+10,GardenHeight+10,20,Gold.CopyWithNewOpacity(.50f*DrawPulse));
            MenuRound(GardenX-2,ShopY-2,GardenWidth+4,GardenHeight+4,17,Cream);
        }
        Frame(GardenX,ShopY,GardenWidth,GardenHeight,ShopHover?C(TEXT("a7692a")):CanAfford?C(TEXT("834616")):C(TEXT("653c24")),CanAfford?Gold:Brass);
        Art(TEXT("Gold"),GardenX+11,ShopY+(GardenHeight-(Mobile?44:35))*.5f,Mobile?44:35,Mobile?44:35);
        Txt(TEXT("Shop"),GardenX+53,ShopY+GardenHeight*.5f-(CanAfford?28:16),GardenWidth-60,Cream,Mobile?1.47f:1.18f,true);
        if(CanAfford)
        {
            Txt(M->GetQualityLevel()<8?TEXT("Rarity up"):TEXT("Boost up"),GardenX+53,ShopY+GardenHeight*.5f+4,GardenWidth-60,Gold,Mobile?1.09f:.97f,true);
            Motion(EFx::Daisy,{GardenX+GardenWidth-12,ShopY+8},44,LoopFX);
        }
        if(PC->InventoryOpen)
        {
            if(M->WaitingForGarden) M->ViewedTips|=8;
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
            Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,Canvas->SizeX/S,Canvas->SizeY/S,Ink.CopyWithNewOpacity(.8f));
            Hit(64,0,0,W,H);
            Hit(-1,X,T,1122,568);
            MenuRound(X,T,1122,568,28,Brass);
            MenuRound(X+3,T+3,1116,562,26,C(TEXT("102e2b")));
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
            Art(TEXT("Sprig"),X+21,T+23,34,34);
            Txt(Previewing?TEXT("Recipe preview"):TEXT("Your garden"),X+63,T+21,Pages>1?174:238,Gold,1.44f);
            if(!Previewing && Pages>1)
            {
                for(int J=0;J<2;++J)
                {
                    const float U=X+240+J*125;
                    const bool Can=J?PC->InventoryPage+1<Pages:PC->InventoryPage>0;
                    const bool Hover=Hit(Can?65+J:-1,U,T+11,58,58);
                    MenuRound(U,T+11,58,58,17,Can?(Hover?Cream:Gold):Ink);
                    Txt(J?TEXT(">"):TEXT("<"),U,T+19,58,Can?Ink:Dim,1.75f,true);
                }
                Txt(FString::Printf(TEXT("%d of %d"),PC->InventoryPage+1,Pages),X+300,T+28,63,Cream,1.f,true);
            }
            Rect(X+437,T+23,1,424,Brass);
            if(!Stock.Num() && !Previewing)Txt(TEXT("Keep a seed to start your garden"),X+24,T+230,389,Mint,1.13f,true);
            if(!Goals.Num())Txt(TEXT("Keep recipe ingredients to see matches here."),X+467,T+230,611,Dim,1.12f,true);
            if(!Previewing)for(int N=0;N<PerPage;++N)
            {
                const int Index=PC->InventoryPage*PerPage+N;
                if(!Stock.IsValidIndex(Index))break;
                const float U=X+23+Step*(N%Cols),V=T+78+76*(N/Cols);
                auto* Unit=Stock[Index].Get();
                const bool Down=Hit(200+Index,U,V,Step,76);
                const float D=FMath::Min(Step-6,69.f);
                SeedTile(Unit->GetTowerId(),U+(Step-D)*.5f,V+(76-D)*.5f,D,false,Down||Selected==Unit);
                if(Ready.Contains(Unit))Motion(EFx::Daisy,{U+Step-8,V+10},25,PC->ReducedMotion?.4f:LoopFX);
            }
            constexpr float RowH=75,ViewH=375,CardW=613;
            const float RowX=X+455,FirstY=T+81,LastY=FirstY+ViewH;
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
            for(int J=0;J<Goals.Num();++J)
            {
                const auto& Goal=Goals[J];
                const float U=RowX,V=FirstY+RowH*J-PC->RecipeOffset;
                if(V+RowH<=FirstY || V>=LastY) continue;
                const float Visible=FMath::Max(V,FirstY);
                const bool Down=Hit(80+J,U,Visible,CardW,FMath::Min(V+RowH,LastY)-Visible);
                const bool Active=Down||PC->GoalPage==80+J;
                const bool Complete=Goal.Missing.IsEmpty();
                const bool Tracked=Goal.Recipe==PC->TrackedRecipe;
                const bool Related=!Previewing && Selected && !M->Draft.Contains(Selected) && Goal.Parts.Contains(Selected->GetTowerId());
                if(Active||Related||Tracked)MenuRound(U,V,CardW,RowH-5,14,Active?Gold:Mint);
                MenuRound(U+2,V+2,CardW-4,RowH-9,12,Active?C(TEXT("36624b")):Complete?C(TEXT("1d4938")):C(TEXT("182f2f")));
                const float D=FMath::Min(RowH-15,322.f/Goal.Parts.Num()-7);
                const float TileY=V+(RowH-5-D)*.5f;
                auto Missing=Goal.Missing;
                float L=U+9;
                for(const auto& Part:Goal.Parts)
                {
                    const bool Need=Missing.RemoveSingle(Part)>0;
                    SeedTile(Part,L,TileY,D,Need,Related && Selected->GetTowerId()==Part);
                    if(Need)
                    {
                        MenuRound(L+D-16,TileY-2,19,19,9,Gold);
                        Txt(TEXT("?"),L+D-16,TileY-2,19,Ink,.91f,true);
                    }
                    L+=D+7;
                }
                const float ResultX=U+342;
                Art(TEXT("Arrow"),ResultX-34,V+(RowH-31)*.5f,26,26);
                SeedTile(Goal.Product,ResultX,TileY,D,false,Active);
                {
                    Txt(M->GetTowerDisplayName(Goal.Product),U+412,V+RowH*.5f-28,190,Cream,1.11f,true);
                    Txt(Complete?FString(TEXT("Ready")):Tracked?FString::Printf(TEXT("Pinned   %d left"),Goal.Missing.Num()):FString::Printf(TEXT("Need %d more"),Goal.Missing.Num()),U+412,V+RowH*.5f+2,190,Complete||Tracked?Mint:Gold,1.02f,true);
                }
            }
            // Mask only the scrolling column. The preview and Close stay fixed.
            Rect(RowX-1,T+4,CardW+2,77,C(TEXT("102e2b")));
            Rect(RowX-1,LastY,CardW+2,76,C(TEXT("102e2b")));
            auto GardenButton=[&](int Key,float LeftFX,float TopFX,float SpanFX,const FString& Label)
            {
                const bool Hot=Hit(Key,LeftFX,TopFX,SpanFX,54);
                MenuRound(LeftFX,TopFX,SpanFX,54,16,Hot?Cream:Gold);
                Txt(Label,LeftFX+6,TopFX+13,SpanFX-12,Ink,1.18f,true);
            };
            GardenButton(64,X+954,T+12,144,TEXT("Close"));
            Txt(StarterRecipes?TEXT("Starter recipes"):TEXT("Plant recipes"),X+459,T+18,232,Gold,1.45f);
            const bool CanPin=Previewing && !Goals[PC->GoalPage-80].Missing.IsEmpty();
            if(CanPin)GardenButton(187,X+724,T+12,202,PC->TrackedRecipe==PC->PreviewRecipe?TEXT("Unpin recipe"):TEXT("Pin recipe"));
            if(Overflow)
            {
                if(!CanPin)Txt(Mobile?TEXT("Drag to scroll"):TEXT("Scroll for more"),X+718,T+21,201,Mint,1.03f,true);
                const float Grip=ViewH*ViewH/(ViewH+PC->RecipeLimit);
                MenuRound(X+1082,FirstY,9,ViewH,4,Ink);
                MenuRound(X+1081,FirstY+(ViewH-Grip)*PC->RecipeOffset/PC->RecipeLimit,11,Grip,5,Gold);
                if(PC->RecipeOffset<PC->RecipeLimit-1)
                    for(int Sign:{-1,1})Line({X+1086+Sign*8,LastY+3},{X+1086,LastY+10},Gold,3);
            }
            MenuRound(X+19,T+471,1084,79,17,Ink);
            if(Goals.IsValidIndex(PC->GoalPage-80))
            {
                const auto& Goal=Goals[PC->GoalPage-80];

                ASeedSporeDefenseGameMode::FWeapon PreviewWeapon{};
                ASeedSporeTower::FStats ResultStats{};
                M->ReadWeapon(Goal.Product,PreviewWeapon);
                ResultStats.Low=PreviewWeapon.Base+(PreviewWeapon.Sides>0?PreviewWeapon.Dice:0);
                ResultStats.High=PreviewWeapon.Base+PreviewWeapon.Dice*PreviewWeapon.Sides;
                ResultStats.Interval=PreviewWeapon.Enabled?PreviewWeapon.Interval:0;
                const FString AbilityFX=Describe(Goal.Product,PreviewWeapon,ResultStats);
                const bool AirFX=PreviewWeapon.Targets.Contains(TEXT("air")),GroundFX=PreviewWeapon.Targets.Contains(TEXT("ground"));
                GardenButton(PC->GoalPage,X+286,T+12,131,TEXT("Back"));
                Art(TEXT("Glint"),X+99,T+67,236,208,Mint.CopyWithNewOpacity(.32f));
                Portrait(Goal.Product,X+126,T+69,183);
                Txt(M->GetTowerDisplayName(Goal.Product),X+27,T+259,386,Gold,1.5f,true);
                Txt(!PreviewWeapon.Enabled?TEXT("Passive"):AirFX==GroundFX?TEXT("Attacks ground + air"):AirFX?TEXT("Attacks air"):TEXT("Attacks ground"),X+28,T+301,PreviewWeapon.Enabled?289:384,Sky,1.09f,true);
                if(PreviewWeapon.Enabled)AttackBadge(PreviewWeapon.Type,X+313,T+299,89);
                StatsLine(X+43,T+348,351,ResultStats,PreviewWeapon.Range);
                const auto Summary=EffectLines(AbilityFX,39);
                for(int I=0;I<Summary.Num();++I)
                    Txt(Summary[I],X+26,T+397+I*21,386,Mint,1.f,true);
                Txt(Goal.Missing.IsEmpty()?TEXT("Ingredients ready"):TEXT("Seeds to look for"),X+43,T+(Goal.Missing.IsEmpty()?480:495),259,Gold,1.2f);
                if(Goal.Missing.IsEmpty())
                {
                    PC->SiteRecipe=Goal.Recipe;
                    Txt(TEXT("Find on map"),X+50,T+514,264,Cream,.96f);
                    TArray<FString> Remaining=Goal.Parts;
                    for(const auto& Weak:Stock)
                    {
                        auto* Plant=Weak.Get();
                        if(!Plant || !Remaining.RemoveSingle(Plant->GetTowerId()))continue;
                        const int Site=PC->RecipeSites.Add(Plant);
                        const float L=X+323+Site*89;
                        const bool Down=Hit(2200+Site,L-8,T+471,86,79);
                        SeedTile(Plant->GetTowerId(),L,T+477,65,false,Down);
                    }
                    Txt(TEXT("Select a seed to choose the combine site."),X+698,T+495,386,Mint,1.03f,true);
                }
                for(int J=0;J<Goal.Missing.Num();++J)
                {
                    const float Span=FMath::Min(224.f,835.f/Goal.Missing.Num());
                    const float L=X+270+J*Span;
                    SeedTile(Goal.Missing[J],L+Span*.5f-23,T+474,46);
                    Txt(M->GetTowerDisplayName(Goal.Missing[J]),L+2,T+522,Span-4,Cream,.95f,true);
                }
            }
            else if(M->WaitingForGarden && !PC->GardenInspect)
            {
                Art(TEXT("Sprig"),X+45,T+490,40,40);
                Txt(StarterRecipes?TEXT("Preview a recipe. Keep its seeds across rounds."):TEXT("Select a seed to highlight matching recipes."),X+103,T+481,938,Gold,1.16f);
                Txt(TEXT("Close Garden to visit the Shop."),X+103,T+517,938,Cream,1.02f);
            }
            else if(Selected && !M->Draft.Contains(Selected))
            {
                SeedTile(Selected->GetTowerId(),X+33,T+479,62);
                Txt(Selected->GetBotanicalDisplayName(),X+110,T+482,346,Gold,1.21f);
                const auto LinesFX=EffectLines(Selected->TraitText(),78);
                AttackBadge(Selected->CombatStats().Type,X+471,T+480,92);
                for(int I=0;I<LinesFX.Num();++I)
                    Txt(LinesFX[I],X+110,T+507+I*19,825,Mint,.99f);
                PlantProgress(Selected,X+959,T+486,120);
            }
            else Txt(StarterRecipes?TEXT("Pick a recipe to see which seeds to keep."):TEXT("Select a seed to highlight its recipes, or preview a plant on the right."),X+45,T+495,1032,Cream,1.16f,true);
            return;
        }
    }
