        if(!Choices.IsEmpty())
        {
            PC->RecipePage%=Choices.Num();
            const int Page=PC->RecipePage;
            PC->ViewedRecipe=Choices[Page];
            const auto* Row=Book->GetRecipeRecord(PC->ViewedRecipe);
            const auto Product=Row->GetStringField(TEXT("id"));
            const bool Basic=Row->GetStringField(TEXT("category"))==TEXT("Basic slate");
            const bool Complete=Page<Available;
            const float X=Mobile?Left+541+CardShift:Left+710,T=Mobile?Y-8:Y-168;
            Hit(-1,X,T,448,120);
            Frame(X,T,448,120,C(TEXT("102e2b")),Complete?Gold:Brass);
            ASeedSporeDefenseGameMode::FWeapon Weapon{};
            ASeedSporeTower::FStats Preview{};
            M->ReadWeapon(Product,Weapon);
            const FString Ability=Describe(Product,Weapon,Preview);
            Portrait(Product,X+15,T+5,50);
            if(Choices.Num()>1)
            {
                const bool Next=Hit(72,X+2,T+2,78,116);
                Frame(X+5,T+55,72,57,Next?C(TEXT("ac6129")):C(TEXT("276344")),Gold);
                Txt(TEXT("Next >"),X+7,T+60,68,Cream,1.08f,true);
                Txt(FString::Printf(TEXT("%d of %d"),Page+1,Choices.Num()),X+7,T+86,68,Gold,.86f,true);
            }
            Txt(M->GetTowerDisplayName(Product),X+84,T+10,218,Complete?Mint:Gold,1.23f);
            const bool Tip=PC->TouchHintUntil>Now && Selected==PC->HintTower.Get();
            Txt(Tip?PC->TouchHint:Ability,X+84,T+37,219,Tip?Gold:Cream,1.02f);
            TArray<FString> Needs,Any,Stored=KeptIds,Rolls=RolledIds;
            Row->TryGetStringArrayField(TEXT("required"),Needs);
            Row->TryGetStringArrayField(TEXT("plus_one_of"),Any);
            const int Required=Needs.Num();
            Needs.Append(Any);

            const float Step=FMath::Min(60.f,222.f/FMath::Max(1,Needs.Num()));
            for(int I=0;I<Needs.Num();++I)
            {
                const float Ix=X+84+I*Step;
                const bool Have=!Basic && Stored.RemoveSingle(Needs[I])>0;
                const bool Rolled=Rolls.RemoveSingle(Needs[I])>0;
                const FString Status=Have?TEXT("Kept"):Rolled?TEXT("Not kept"):TEXT("Missing");
                FString Info=Status+TEXT("    ")+M->GetTowerDisplayName(Needs[I]);
                if(Hit(1000+PC->IngredientLabels.Add(Info),Ix-5,T+60,Step,59) && !Mobile) Hint=Info;
                const float Size=FMath::Min(47.f,Step-14);
                SeedTile(Needs[I],Ix,T+63,Size,!Have);
                if(I) Txt(I>Required?TEXT("or"):TEXT("+"),Ix-16,T+76,15,Cream,.8f,true);
            }
            if(Complete)
            {
                const bool Hot=Hit(9,X+304,T+2,142,116);
                const float Glow=.5f+.5f*FMath::Sin(Now*4);
                Round(X+303,T+1,145,118,16,Gold.CopyWithNewOpacity(.13f+.27f*Glow));
                Frame(X+306,T+4,139,112,Hot?C(TEXT("946142")):C(TEXT("753e86")),Gold);
                Art(TEXT("Petal"),X+359,T+18,32,32);
                Art(TEXT("Sparkle"),X+392,T+21,11+Glow*4,11+Glow*4);
                Txt(TEXT("Special"),X+318,T+52,114,Cream,1.28f,true);
                Txt(TEXT("combine"),X+318,T+75,114,Gold,1.28f,true);
            }
            else
            {
                const bool Hot=Hit(31,X+315,T+12,120,96);
                Art(TEXT("Book"),X+349,T+26,43,43);
                Txt(TEXT("Field guide"),X+309,T+79,123,Hot?Gold:Dim,1.f,true);
            }
        }
