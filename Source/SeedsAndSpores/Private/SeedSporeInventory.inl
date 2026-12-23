    if(!GuideOpen && !M->IsGameOver())
    {

        {
            const float BX=GardenX,BY=GardenY;
            const bool Hot=Hit(64,BX,BY,GardenWidth,GardenHeight);
            Frame(BX,BY,GardenWidth,GardenHeight,Hot?C(TEXT("946737")):PC->InventoryOpen?C(TEXT("276344")):Ink,Gold);
            Art(TEXT("Sprig"),BX+12,BY+(GardenHeight-44)*.5f,44,44);
            Txt(PC->InventoryOpen?TEXT("Close"):TEXT("Garden"),BX+53,BY+GardenHeight*.5f-16,GardenWidth-60,Cream,Mobile?1.47f:1.18f,true);
        }

        const bool CanAfford=M->GetQualityUpgradeCost()>0 && M->GetGold()>=M->GetQualityUpgradeCost();
        const bool ShopHover=Hit(75,GardenX,ShopY,GardenWidth,GardenHeight);
        Frame(GardenX,ShopY,GardenWidth,GardenHeight,ShopHover?C(TEXT("a7692a")):C(TEXT("653c24")),CanAfford?Gold:Brass);
        Art(TEXT("Gold"),GardenX+12,ShopY+(GardenHeight-(Mobile?44:35))*.5f,Mobile?44:35,Mobile?44:35);
        Txt(TEXT("Shop"),GardenX+53,ShopY+GardenHeight*.5f-16,GardenWidth-60,Cream,Mobile?1.47f:1.18f,true);
        if(CanAfford) Motion(EFx::Daisy,{GardenX+GardenWidth-12,ShopY+8},36,LoopFX);
        if(PC->InventoryOpen)
        {
            if(M->WaitingForGarden) M->ViewedTips|=8;
            auto& Stock=PC->InventorySlots;
            Stock.Reset();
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
            Art(TEXT("Sprig"),X+26,T+17,39,39);
            Txt(TEXT("Your garden"),X+77,T+19,289,Gold,1.6f);
            Rect(X+437,T+23,1,424,Brass);
            if(!Stock.Num())Txt(TEXT("Keep a seed to start your garden"),X+24,T+230,389,Mint,1.13f,true);
            if(!Goals.Num())Txt(TEXT("Partial recipes will appear here"),X+467,T+230,611,Dim,1.12f,true);
            const int Cols=Stock.Num()<=20?5:Stock.Num()<=36?6:Stock.Num()<=49?7:Stock.Num()<=64?8:10;
            const float Step=FMath::Min(80.f,385.f/FMath::Max(1,FMath::DivideAndRoundUp(Stock.Num(),Cols)));
            if(!Goals.IsValidIndex(PC->GoalPage-80)) for(int N=0;N<Stock.Num();++N)
            {
                const float U=X+23+400.f/Cols*(N%Cols),V=T+74+Step*(N/Cols);
                auto* Unit=Stock[N].Get();
                const bool Down=Hit(200+N,U,V,400.f/Cols,Step);
                SeedTile(Unit->GetTowerId(),U+2,V+2,FMath::Min(400.f/Cols,Step)-5,false,Down||Selected==Unit);
                if(Ready.Contains(Unit))Spark(FVector2D(U+FMath::Min(400.f/Cols,Step)-8,V+7),7,Gold);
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
                MenuRound(U,V,CardW,RowH-5,14,Active?C(TEXT("36624b")):C(TEXT("193e37")));
                const float D=FMath::Min(RowH-15,322.f/Goal.Parts.Num()-7);
                const float TileY=V+(RowH-5-D)*.5f;
                auto Missing=Goal.Missing;
                float L=U+9;
                for(const auto& Part:Goal.Parts)
                {
                    const bool Need=Missing.RemoveSingle(Part)>0;
                    SeedTile(Part,L,TileY,D,Need);
                    if(Need)
                    {
                        MenuRound(L+D-16,TileY-2,19,19,9,Gold);
                        Txt(TEXT("?"),L+D-16,TileY-2,19,Ink,.91f,true);
                    }
                    L+=D+7;
                }
                const float ResultX=U+364;
                Art(TEXT("Arrow"),ResultX-34,V+(RowH-31)*.5f,26,26);
                SeedTile(Goal.Product,ResultX,TileY,D,false,Active);
                MenuRound(ResultX+D-15,TileY-2,20,20,10,Gold);
                Txt(TEXT("i"),ResultX+D-15,TileY-2,20,Ink,.94f,true);
                {
                    Txt(M->GetTowerDisplayName(Goal.Product),U+435,V+RowH*.5f-27,169,Cream,1.05f,true);
                    Txt(Goal.Missing.IsEmpty()?FString(TEXT("Ready")):FString::Printf(TEXT("Need %d more"),Goal.Missing.Num()),U+435,V+RowH*.5f+3,169,Gold,.94f,true);
                }
            }
            // Mask only the scrolling column. The preview and Close stay fixed.
            Rect(RowX-1,T+4,CardW+2,77,C(TEXT("102e2b")));
            Rect(RowX-1,LastY,CardW+2,76,C(TEXT("102e2b")));
            Button(64,TEXT("Close"),X+967,T+16,126);
            Txt(TEXT("Plant recipes"),X+459,T+18,221,Gold,1.45f);
            if(Overflow)
            {
                Txt(Mobile?TEXT("Drag to scroll"):TEXT("Scroll for more"),X+718,T+21,201,Mint,1.03f,true);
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
                Button(PC->GoalPage,TEXT("Back"),X+316,T+16,103);
                Art(TEXT("Glint"),X+99,T+67,236,208,Mint.CopyWithNewOpacity(.32f));
                Portrait(Goal.Product,X+126,T+69,183);
                Txt(M->GetTowerDisplayName(Goal.Product),X+27,T+259,386,Gold,1.5f,true);
                Txt(!PreviewWeapon.Enabled?TEXT("Passive"):AirFX==GroundFX?TEXT("Attacks ground + air"):AirFX?TEXT("Attacks air"):TEXT("Attacks ground"),X+28,T+301,384,Sky,1.09f,true);
                StatsLine(X+43,T+348,351,ResultStats,PreviewWeapon.Range);
                Txt(AbilityFX,X+26,T+412,386,Mint,1.18f,true);
                Txt(TEXT("Recipe preview"),X+45,T+485,348,Gold,1.2f);
                Txt(TEXT("Select another recipe or go back."),X+45,T+517,396,Cream,1.f);
                if(Goal.Missing.IsEmpty())Txt(TEXT("Ready to combine. Select an ingredient on the map."),X+464,T+497,616,Mint,1.06f,true);
                else Txt(TEXT("Missing"),X+467,T+496,96,Dim,1.f);
                for(int J=0;J<Goal.Missing.Num();++J)
                {
                    const float L=X+565+174*J;
                    SeedTile(Goal.Missing[J],L+49,T+475,44);
                    Txt(M->GetTowerDisplayName(Goal.Missing[J]),L-8,T+522,160,Cream,.95f,true);
                }
            }
            else if(M->WaitingForGarden)
            {
                Art(TEXT("Sprig"),X+45,T+490,40,40);
                Txt(TEXT("Tap a plant to see its effects and recipe."),X+103,T+481,938,Gold,1.16f);
                Txt(TEXT("Close Garden to visit the Shop."),X+103,T+517,938,Cream,1.02f);
            }
            else if(Selected && !M->Draft.Contains(Selected))
            {
                SeedTile(Selected->GetTowerId(),X+33,T+479,62);
                Txt(Selected->GetBotanicalDisplayName(),X+110,T+482,346,Gold,1.21f);
                const auto LinesFX=EffectLines(Selected->TraitText(),44);
                for(int I=0;I<LinesFX.Num();++I)
                    Txt(LinesFX[I],X+110,T+509+I*20,375,Mint,.99f);
                Txt(FString::Printf(TEXT("%d kills"),Selected->GetKills()),X+505,T+495,137,Cream,1.18f);
                Txt(TEXT("Every 10 kills boosts attack power"),X+663,T+497,410,Mint,1.06f);
            }
            else Txt(TEXT("Select a plant or recipe for details"),X+45,T+495,1032,Cream,1.16f,true);
            return;
        }
    }
