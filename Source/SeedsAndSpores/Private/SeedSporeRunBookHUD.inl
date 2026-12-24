            Rect(-100,-100,W+200,H+200,Ink.CopyWithNewOpacity(.83f));
            const float X=(W-1176)*.5f,BookY=(H-576)*.5f;
            auto Key=[&](int Id,const TCHAR* Text,float L,float T,float Span)
            {
                LeafKey(0,L,T,Span,50,Hit(Id,L,T,Span,50));
                ButtonText(Text,L+9,T+13,Span-18,Cream,1.15f,true);
            };
            auto Photo=[&](float L,float T,float Span)
            {
                if(PC->MazePhoto)
                {
                    DrawTexture(PC->MazePhoto,L*S,T*S,Span*S,.6f*Span*S,0,0,1,1,FLinearColor::White,BLEND_Opaque);
                    Hit(3022,L,T,Span,Span*.6f);
                }
                else Txt(TEXT("No photo available"),L,T+172,Span,Dim,1.2f,true);
            };
            if(PC->PhotoLarge)
            {
                const float Span=FMath::Min(W-30,(H-26)/.6f);
                Photo((W-Span)*.5f,(H-Span*.6f)*.5f,Span);
                Key(3004,TEXT("Back"),W-160,16,138);
                break;
            }
            Panel(X,BookY,1176,576,false);
            Key(3004,TEXT("Back"),X+1008,BookY+16,141);
            Txt(TEXT("History"),X+32,BookY+21,157,Gold,1.68f);
            if(!PC->Book || PC->Book->Games.IsEmpty())
            {
                Art(TEXT("Sprig"),W*.5f-42,BookY+175,84,84);
                Txt(TEXT("Your first garden awaits"),X,BookY+280,1176,Gold,1.68f,true);
                Txt(TEXT("Finish a single player game to save your maze here."),X,BookY+338,1176,Cream,1.23f,true);
                break;
            }
            const auto& Games=PC->Book->Games;
            const int Index=PC->RunPage;
            const auto& Run=Games[Index];
            Txt(Run.Date,X+194,BookY+28,266,Dim,1.06f);
            Txt(FString::Printf(TEXT("%s    Wave %d    %s"),*Run.Mode,Run.Wave,Run.Won?TEXT("Victory"):TEXT("Defeat")),X+448,BookY+24,516,Cream,1.35f,true);
            MenuRound(X+24,BookY+79,678,410,14,Ink);
            Photo(X+28,BookY+83,670);
            if(Index+1<Games.Num())Key(3021,TEXT("Older"),X+28,BookY+502,140);
            Txt(FString::Printf(TEXT("Game %d of %d"),Games.Num()-Index,Games.Num()),X+186,BookY+515,354,Gold,1.14f,true);
            if(Index>0)Key(3020,TEXT("Newer"),X+558,BookY+502,140);
            const float R=X+727;
            Txt(FString::Printf(TEXT("Score   %lld"),Run.Points()),R,BookY+83,260,Gold,1.54f);
            Txt(FString::Printf(TEXT("Best  %lld"),PC->Book->Best(Run.Mode)),R+266,BookY+92,157,Mint,1.f,true);
            Txt(FString::Printf(TEXT("%lld damage"),Run.Damage),R,BookY+132,423,Cream,1.2f);
            Txt(FString::Printf(TEXT("%d bugs x 10     %d waves x 100"),Run.Bugs,Run.Cleared),R,BookY+167,423,Dim,1.1f);
            Line({R,BookY+205},{R+420,BookY+205},Brass,1);
            Txt(FString::Printf(TEXT("Seeds %d     Plants %d     Spores %d"),Run.Seeds.Num(),Run.Plants.Num(),Run.Spores.Num()),R,BookY+219,423,Gold,1.14f,true);
            TArray<TPair<FString,int>> Entries;
            for(const auto* List:{&Run.Plants,&Run.Seeds,&Run.Spores})
                for(const auto& Id:*List)
                {
                    if(!Entries.IsEmpty() && Entries.Last().Key==Id)++Entries.Last().Value;
                    else Entries.Emplace(Id,1);
                }
            const int Count=FMath::DivideAndRoundUp(Entries.Num(),4);
            for(int J=0;J<4 && Entries.IsValidIndex(PC->PlantPage*4+J);++J)
            {
                const auto& Entry=Entries[PC->PlantPage*4+J];
                const float At=BookY+259+J*58;
                MenuRound(R,At,424,54,10,Ink.CopyWithNewOpacity(.69f));
                Portrait(Entry.Key,R+6,At+2,50);
                Txt(M->GetTowerDisplayName(Entry.Key),R+66,At+14,297,Cream,1.09f);
                Txt(FString::Printf(TEXT("x%d"),Entry.Value),R+366,At+14,49,Mint,1.07f,true);
            }
            if(PC->PlantPage>0)Key(3023,TEXT("Previous"),R,BookY+502,144);
            if(Count>1)Txt(FString::Printf(TEXT("%d / %d"),PC->PlantPage+1,Count),R+153,BookY+515,120,Dim,1.13f,true);
            if(PC->PlantPage+1<Count)Key(3024,TEXT("Next"),R+283,BookY+502,141);
