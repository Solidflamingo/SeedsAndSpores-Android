        // Green always means owned before this roll. Gold distinguishes draft options.
        TArray<FString> KeptIds,RolledIds;
        for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
            (M->Draft.Contains(*It)?RolledIds:KeptIds).Add(It->GetTowerId());
        if(!Mobile && !Choices.Contains(PC->ViewedRecipe)) PC->ViewedRecipe=Choices.IsEmpty()?INDEX_NONE:Choices[0];
#include "SeedSporeTouchRecipe.inl"
        else if(Choices.Num())
        {
            const float X=Cmd-13,T=Y-30-104*Choices.Num()-36;
            Art(TEXT("Inset"),X,T,377,104*Choices.Num()+36);
            Hit(-1,X,T,377,104*Choices.Num()+36);
            Txt(TEXT("Recipes"),X+15,T+9,103,Gold,1.05f);
            Txt(TEXT("Kept"),X+152,T+10,51,Mint,.9f,true);
            Txt(TEXT("Rolled"),X+212,T+10,60,Gold,.9f,true);
            Txt(TEXT("Missing"),X+280,T+10,79,Dim,.9f,true);
            for(int N=0;N<Choices.Num();++N)
            {
                const int Index=Choices[N];
                const auto* Row=Book->GetRecipeRecord(Index);
                const auto Product=Row->GetStringField(TEXT("id"));
                const bool Basic=Row->GetStringField(TEXT("category"))==TEXT("Basic slate");
                const bool Active=Index==PC->ViewedRecipe,Complete=N<Available;
                TArray<FString> Need,Any;
                Row->TryGetStringArrayField(TEXT("required"),Need);
                Row->TryGetStringArrayField(TEXT("plus_one_of"),Any);
                const int Required=Need.Num();
                Need.Append(Any);
                const float Top=T+30+104*N;
                const bool Over=Hit(100+Index,X+7,Top,363,102);
                Rect(X+9,Top,359,100,Over?C(TEXT("32544a")):Active?C(TEXT("213f38")):Ink);
                Rect(X+9,Top,3,100,Active?Gold:Brass);
                Portrait(Product,X+14,Top+7,56);
                Txt(M->GetTowerDisplayName(Product),X+73,Top+7,284,Complete?Mint:Cream,1.07f);
                ASeedSporeDefenseGameMode::FWeapon Weapon{};
                ASeedSporeTower::FStats Preview{};
                M->ReadWeapon(Product,Weapon);
                Txt(Describe(Product,Weapon,Preview),X+73,Top+29,282,Dim,.91f);
                auto Owned=KeptIds;
                auto DraftPool=RolledIds;
                int MissingAfterKeep=0;
                for(int I=0;I<Need.Num();++I)
                {
                    const float Ix=X+15+I*53;
                    const bool Have=!Basic && Owned.RemoveSingle(Need[I])>0;
                    const bool Rolled=DraftPool.RemoveSingle(Need[I])>0;
                    const bool Candidate=Fresh && Selected->GetTowerId()==Need[I];
                    if(!Have && !Candidate) ++MissingAfterKeep;
                    if(I) Txt(I>Required?TEXT("or"):TEXT("+"),Ix-18,Top+64,18,Dim,.78f,true);
                    Rect(Ix,Top+55,36,36,Have?Mint:Rolled?Gold:C(TEXT("69726d")));
                    Rect(Ix+1,Top+56,34,34,Ink);
                    Portrait(Need[I],Ix+1,Top+56,34);
                    if(!Have) Rect(Ix+1,Top+56,34,34,FLinearColor(.035f,.042f,.044f,Rolled?.46f:.79f));
                    if(Rolled) Rect(Ix,Top+88,36,3,Gold);
                    if(Mobile)
                    {
                        const FString Status=Have?TEXT("Kept"):Rolled?TEXT("Rolled"):TEXT("Missing");
                        const int Label=PC->IngredientLabels.Add(Status+TEXT("     ")+M->GetTowerDisplayName(Need[I]));
                        Hit(1000+Label,Ix-6,Top+49,49,49);
                    }
                    if(Mouse.X>=Ix*S && Mouse.X<(Ix+36)*S && Mouse.Y>=(Top+55)*S && Mouse.Y<(Top+91)*S)
                        Hint=(Have?FString(TEXT("Kept     ")):Rolled?FString(TEXT("Rolled     ")):FString(TEXT("Missing     ")))+M->GetTowerDisplayName(Need[I]);
                }
                const bool After=Fresh && !Basic && !MissingAfterKeep && !Complete;
                FString State=Complete?(Fresh?TEXT("Draft ready"):TEXT("Ready")):Basic?TEXT("Same roll only"):
                    After?TEXT("Ready if kept"):FString::Printf(TEXT("Missing %d"),MissingAfterKeep);
                if(Basic && Fresh && !Complete && !M->GetRollsLeft() && RolledIds.Contains(Need[0]) && Selected->GetTowerId()!=Need[0])
                    State=TEXT("Select base");
                Txt(State,X+217,Top+56,140,Complete?Mint:After?Gold:Dim,.95f,true);
                Txt(Basic?TEXT("Basic spore"):Fresh?(Complete?TEXT("These five only"):TEXT("After keeping")):TEXT("Kept only"),X+217,Top+76,140,Dim,.8f,true);
                if(Active && Complete)
                {
                    TArray<ASeedSporeTower*> Used;
                    M->MatchRecipe(Selected,Index,Used,Output);
                    Action(9,TEXT("Combine"),1,1,true);
                    for(auto* Plant:Used) Ring(Plant->GetActorLocation(),58,Gold,1,true);
                }
            }
        }
