    if(!GuideOpen && !M->IsGameOver())
    {

        if(PC->InventoryOpen)
        {
            if(M->WaitingForGarden) M->ViewedTips|=8;
            const bool Practice=M->bSchool && !PC->SchoolGarden;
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
            // Highlight exactly the copies missing from the recipe, including duplicate ingredients.
            const float SearchPulse=PC->ReducedMotion?1.f:.5f+.5f*FMath::Sin(4.f*Now);
            auto MissingSeed=[&](const FString& Part,float Left,float Top,float SizeFX,bool Muted)
            {
                const float MarginFX=4.f+2.f*SearchPulse;
                Art(TEXT("Glint"),Left-16,Top-16,SizeFX+32,SizeFX+32,PinBlue.CopyWithNewOpacity(.5f+.35f*SearchPulse));
                GroveTrim(ETrim::Rim,Left-MarginFX,Top-MarginFX,SizeFX+MarginFX*2,SizeFX+MarginFX*2,PinBlue);
                SeedTile(Part,Left,Top,SizeFX,Muted);
            };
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
                if(Active||Related||Tracked)MenuRound(U,V,CardW,RowH-5,14,Active?Gold:Tracked?PinBlue:Mint);
                if(Active||Related||Tracked)MenuRound(U+2,V+2,CardW-4,RowH-9,12,C(TEXT("295042")));
                else if(Complete)MenuRound(U+2,V+2,CardW-4,RowH-9,12,C(TEXT("1e4837")));
                else Rect(U+9,V+RowH-4,CardW-18,1,C(TEXT("31604a")));
                const float D=FMath::Min(RowH-15,300.f/Goal.Parts.Num()-8);
                const float TileY=V+(RowH-5-D)*.5f;
                auto Missing=Goal.Missing;
                float L=U+9;
                for(const auto& Part:Goal.Parts)
                {
                    const bool Need=Missing.RemoveSingle(Part)>0;
                    if(Practice && J==0 && Need)MissingSeed(Part,L,TileY,D,true);
                    else SeedTile(Part,L,TileY,D,Need,Related && Selected->GetTowerId()==Part);
                    if(Need)
                    {
                        MenuRound(L+D-16,TileY-2,19,19,9,Gold);
                        Txt(TEXT("?"),L+D-16,TileY-2,19,Ink,.91f,true);
                    }
                    L+=D+8;
                }
                const float ResultX=U+342;
                Art(TEXT("Arrow"),ResultX-34,V+(RowH-31)*.5f,26,26);
                SeedTile(Goal.Product,ResultX,TileY,D,false,Active);
                {
                    Txt(M->GetTowerDisplayName(Goal.Product),U+412,V+RowH*.5f-28,190,Cream,1.11f,true);
                    Txt(Complete?FString(TEXT("Ready")):Tracked?FString::Printf(TEXT("Pinned   %d left"),Goal.Missing.Num()):FString::Printf(TEXT("Need %d more"),Goal.Missing.Num()),U+412,V+RowH*.5f+2,190,Complete?Mint:Tracked?PinBlue:Gold,1.02f,true);
                }
            }
            // Mask only the scrolling column. The preview and Close stay fixed.
            Rect(RowX-1,T+14,CardW+2,72,C(TEXT("123531")));
            Rect(RowX-1,LastY,CardW+2,76,C(TEXT("123531")));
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
            if(CanPin && (!Practice || LessonTarget==187))GardenButton(187,X+746,T+18,196,PC->TrackedRecipe==PC->PreviewRecipe?TEXT("Unpin recipe"):TEXT("Pin recipe"));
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

                ASeedSporeDefenseGameMode::FWeapon PreviewWeapon{};
                ASeedSporeTower::FStats ResultStats{};
                M->ReadWeapon(Goal.Product,PreviewWeapon);
                ResultStats.Low=PreviewWeapon.Base+(PreviewWeapon.Sides>0?PreviewWeapon.Dice:0);
                ResultStats.High=PreviewWeapon.Base+PreviewWeapon.Dice*PreviewWeapon.Sides;
                ResultStats.Interval=PreviewWeapon.Enabled?PreviewWeapon.Interval:0;
                const FString AbilityFX=Describe(Goal.Product,PreviewWeapon,ResultStats);
                const bool AirFX=PreviewWeapon.Targets.Contains(TEXT("air")),GroundFX=PreviewWeapon.Targets.Contains(TEXT("ground"));
                if(!Practice)GardenButton(PC->GoalPage,X+281,T+18,132,TEXT("Back"));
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
                    const float Span=FMath::Min(224.f,806.f/Goal.Missing.Num());
                    const float L=X+285+J*Span;
                    if(Practice)
                    {
                        MissingSeed(Goal.Missing[J],L+Span*.5f-26,T+472,52,false);
                    }
                    else SeedTile(Goal.Missing[J],L+Span*.5f-23,T+474,46);
                    Txt(M->GetTowerDisplayName(Goal.Missing[J]),L+2,T+(Practice?532:522),Span-4,Practice?Mint:Cream,Practice?1.1f:.95f,true);
                }
            }
            else if(Practice)
            {
                Txt(TEXT("Look what we've saved!"),X+18,T+201,400,Mint,1.26f,true);
                Txt(TEXT("A recipe tells us which seeds"),X+18,T+266,400,Cream,1.18f,true);
                Txt(TEXT("we can combine into a plant."),X+18,T+298,400,Cream,1.18f,true);
                Txt(TEXT("See the grey seed with the blue ring? That's the one we still need."),X+45,T+483,1032,Cream,1.13f,true);
                Txt(TEXT("Tap Silver Ragwort to see what we can grow!"),X+45,T+517,1032,Gold,1.3f,true);
                GuideArrow({RowX-7,FirstY+34},{1,0});
            }
            else if(M->WaitingForGarden && !PC->GardenInspect)
            {
                Txt(StarterRecipes?TEXT("Preview a recipe. Keep its seeds across rounds."):TEXT("Select a seed to highlight matching recipes."),X+45,T+485,1032,Gold,1.16f,true);
                Txt(TEXT("Close Garden to visit the Shop."),X+45,T+517,1032,Cream,1.02f,true);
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
            else Txt(StarterRecipes?TEXT("Pick a recipe to see which seeds to keep."):TEXT("Select a seed to highlight its recipes, or preview a plant on the right."),X+45,T+504,1032,Cream,1.16f,true);
            if(Practice)
            {
                if(Previewing)
                {
                    const bool Pin=LessonTarget==187;
                    Txt(Pin?TEXT("We're one seed away!"):TEXT("We've pinned it!"),RowX+6,T+241,CardW-12,Gold,1.42f,true);
                    Txt(Pin?TEXT("All we need is a Common Edelweiss."):TEXT("Look for the blue Pinned label on Edelweiss."),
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
