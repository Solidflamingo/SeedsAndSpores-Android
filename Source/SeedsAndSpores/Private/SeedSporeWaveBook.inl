
    if(WaveBook)
    {
        struct FEntry { int Number, Count; bool Test; const FJsonObject* Unit; };
        TArray<FEntry> Rows;
        int Active=0;
        const int Current=FromCavern?GateWave:FMath::Min(M->GetFinalWave(),M->GetCurrentWave()+int(Planting && M->PendingTest==INDEX_NONE));
        const bool Test=FromCavern?GateTest:M->PendingTest!=INDEX_NONE || (!Planting && M->IsTestWave());
        for(int N=FMath::Max(1,Current-60);N<=(M->bSchool?6:M->GetFinalWave());++N)
        {
            const auto* Record=Data->GetWaveRecord(M->WaveTemplate(N)-1);
            if(!Record)continue;
            const TSharedPtr<FJsonObject>* Unit=nullptr;
            if(M->GetDifficultyName()!=TEXT("Extreme") || !Record->TryGetObjectField(TEXT("extreme_override"),Unit))
                Record->TryGetObjectField(TEXT("standard"),Unit);
            if(!Unit || !Unit->IsValid())continue;
            if(Current==N)Active=Rows.Num();
            Rows.Add(FEntry{N,int(Record->GetNumberField(TEXT("per_active_lane"))),false,Unit->Get()});
            for(int J=0;J<Data->GetTestCount();++J)
            {
                const auto* Boss=Data->GetTestRecord(J);
                if(!Boss || !M->AcceptsTest(Boss->GetStringField(TEXT("mode"))) || Boss->GetNumberField(TEXT("after"))!=M->WaveTemplate(N))continue;
                if(Current==N && Test)Active=Rows.Num();
                Rows.Add(FEntry{N,1,true,Boss->GetObjectField(TEXT("unit")).Get()});
            }
        }
        if(Rows.IsEmpty())return;
        static const TCHAR* Names[]={
#include "SeedSporePestNames.inl"
        };
        auto FaceId=[](const FEntry& Item){
            static const struct {const TCHAR* Id;int Index;} Map[]={
#include "SeedSporePestIds.inl"
            };
            const auto Code=Item.Unit->GetStringField(TEXT("id"));
            for(const auto& Pair:Map)if(Code.Equals(Pair.Id,ESearchCase::CaseSensitive))return Pair.Index;
            return 0;
        };
        auto Title=[&](const FEntry& Item){
            const int Id=FaceId(Item);
            return Id>0 && Id<=int(UE_ARRAY_COUNT(Names))?FString(Names[Id-1]):Item.Test?FString(TEXT("Boss Test")):FString(TEXT("Garden pest"));
        };
        auto FaceArt=[&](const FEntry& Item,float X,float Y0,float Size){
            const int Id=FaceId(Item);
            Art(Id?FString::Printf(TEXT("PestFace%02d"),Id):FString(TEXT("Bug")),X,Y0,Size,Size);
        };
        const float L=W*.5f-560,T=H*.5f-283;
        constexpr float Stride=67.f;
        PC->RecipeWindow=FBox2D(SafeOrigin+FVector2D(L+14,T+80)*S,SafeOrigin+FVector2D(L+462,T+492)*S);
        PC->RecipeScale=S;
        PC->RecipeLimit=FMath::Max(0,Rows.Num()-6)*Stride;
        if(WavePage==INDEX_NONE)
        {
            WaveSelection=Active;
            PC->RecipeOffset=Stride*(Active-2);
        }
        if(PC->RecipeMouse && Mouse.Y>=0)
        {
            const float Delta=(PC->TouchStart.Y-Mouse.Y)/S;
            PC->bGesture|=FMath::Abs(Delta)>7.f;
            if(PC->bGesture)PC->RecipeOffset=PC->DragOrigin+Delta;
        }
        PC->RecipeOffset=FMath::Clamp(PC->RecipeOffset,0.f,PC->RecipeLimit);
        WavePage=FMath::RoundToInt(PC->RecipeOffset/Stride);
        WaveSelection=FMath::Clamp(WaveSelection,0,Rows.Num()-1);
        Buttons.Reset();
        Hit(31,0,0,W,H);
        Hit(-1,L,T,1120,566);
        Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight,FLinearColor(.003f,.012f,.017f,.81f));
        Panel(L,T,1120,566);
        const bool LessonBook=M->bSchool && FromCavern && M->GetCurrentWave()==0;
        Heading(LessonBook?TEXT("Meet the bugs"):TEXT("Waves"),L+20,T+39,LessonBook?419:202);
        if(!LessonBook)Txt(FromCavern?FString(TEXT("At the cavern")):M->GetDifficultyName(),L+230,T+29,196,Mint,1.07f,true);
        auto Nav=[&](int Key,float X,float V,const FString& Label){
            bool Hot=Hit(Key,L+X,T+V,139,Key==31?46:54);
            LeafKey(Key<0?7:3,L+X,T+V,139,Key==31?46:54,Hot);
            ButtonText(Label,L+X+6,T+V+(Key==31?12:16),127,Key<0?Dim:Ink,1.15f,true);
        };
        Nav(31,952,17,TEXT("Close"));
        // Reserve the right header for the bug's name. Guidance goes below the wave list.
        if(LessonBook)GuideArrow({L+935,T+40},{1,0});
        for(int J=0;J<6;++J)
        {
            const int K=WavePage+J;
            if(!Rows.IsValidIndex(K))break;
            const auto& R=Rows[K];
            const float V=T+85+67*J;
            const bool Hot=Hit(190+J,L+20,V,419,64);
            const bool Pick=WaveSelection==K;
            MenuRound(L+20,V,419,64,14,Pick?Gold:Hot?Mint:C(TEXT("33584b")));
            MenuRound(L+22,V+2,415,60,12,Pick?C(TEXT("34553c")):C(TEXT("162f30")));
            FaceArt(R,L+27,V+4,56);
            if(R.Test)
            {
                Txt(TEXT("Boss"),L+88,V+10,59,Lavender,1.08f,true);
                Txt(TEXT("Test"),L+88,V+33,59,Lavender,1.08f,true);
            }
            else Txt(FString::Printf(TEXT("%02d"),R.Number),L+91,V+19,53,Gold,1.27f,true);
            Txt(Title(R),L+155,V+10,235,Pick?Gold:Cream,1.15f);
            const bool Air=R.Unit->GetBoolField(TEXT("flies"));
            Txt(Air?TEXT("Flying"):TEXT("Ground"),L+155,V+36,93,Air?Sky:Dim,.97f);
            if(K==Active)Txt(TEXT("Current"),L+267,V+35,102,Mint,.98f,true);
            Txt(TEXT(">"),L+402,V+19,28,Pick?Gold:Dim,1.22f,true);
        }
        if(PC->RecipeLimit>0)
        {
            const float Thumb=FMath::Max(40.f,399.f*6/Rows.Num());
            MenuRound(L+448,T+85,9,399,4,Ink);
            MenuRound(L+448,T+85+(399-Thumb)*PC->RecipeOffset/PC->RecipeLimit,9,Thumb,4,Gold);
            Txt(Mobile?TEXT("Swipe up or down for more waves"):TEXT("Scroll for more waves"),L+20,T+509,419,Mint,1.09f,true);
        }
        else if(M->bSchool)
        {
            Txt(TEXT("A wave is a group of bugs."),L+30,T+490,399,Gold,1.21f,true);
            Txt(TEXT("Tap a row to see what is coming."),L+30,T+519,399,Cream,1.06f,true);
        }
        const auto& R=Rows[WaveSelection];
        const FSeedSporeBugStats Bug(*R.Unit);
        float Bonus=0;
        Data->TryGetDifficultyArmorBonus(M->GetDifficultyName(),M->GetModeName(),R.Number,Bonus);
        const FString Kind=CombatLabel(Bug.ArmorType,Defences);
        const float RX=L+461;
        Heading(Title(R),RX,T+39,LessonBook?392:472);
        if(LessonBook && WaveSelection==Active && !R.Test)
        {
            // Use the first wave's actual numbers. No damage-table vocabulary is needed yet.
            MenuRound(RX,T+85,637,228,20,Ink);
            Art(TEXT("Glint"),RX+6,T+87,241,220,Mint.CopyWithNewOpacity(.32f));
            FaceArt(R,RX+18,T+92,212);
            Txt(FString::Printf(TEXT("Wave %d"),R.Number),RX+239,T+115,375,Gold,1.6f,true);
            Txt(FString::Printf(TEXT("%d bugs will leave the cave"),R.Count),RX+239,T+168,375,Cream,1.33f,true);
            Txt(TEXT("one after another."),RX+239,T+204,375,Cream,1.33f,true);
            Txt(TEXT("They walk around hedges."),RX+231,T+258,391,Mint,1.14f,true);
            Art(TEXT("Sprig"),RX+19,T+341,48,48);
            Txt(FString::Printf(TEXT("Each bug has %d health."),FMath::RoundToInt(Bug.Health)),RX+87,T+330,530,Gold,1.32f);
            Txt(TEXT("Our seeds shoot until the bug runs out of health."),RX+87,T+366,530,Cream,1.14f);
            Art(TEXT("Heart"),RX+19,T+423,48,48);
            Txt(TEXT("Protect the Animal Grove"),RX+87,T+414,530,Gold,1.32f);
            Txt(FString::Printf(TEXT("Each bug that gets through costs you %d %s."),Bug.LeakPoints,
                Bug.LeakPoints==1?TEXT("life"):TEXT("lives")),RX+87,T+450,530,Cream,1.14f);
            Txt(TEXT("Ready? Tap Close and let's plant!"),RX+10,T+508,617,Mint,1.28f,true);
            return;
        }
        MenuRound(RX,T+85,637,230,20,Ink);
        Art(TEXT("Glint"),RX+2,T+80,253,226,Mint.CopyWithNewOpacity(.38f));
        FaceArt(R,RX+20,T+91,216);
        auto Stat=[&](int Index,const FString& Label,const FString& Value,FLinearColor Tint){
            const float V=T+94+41*Index;
            Txt(Label,RX+258,V,113,Dim,1.06f);
            Txt(Value,RX+372,V-1,248,Tint,1.16f,true);
        };
        Stat(0,TEXT("HP"),R.Test?FString(TEXT("Unlimited")):FText::AsNumber(FMath::RoundToInt(Bug.Health)).ToString(),Cream);
        Stat(1,TEXT("Armour"),FString::Printf(TEXT("%g   %s"),Bug.Armor+Bonus,*Kind),Gold);
        Stat(2,TEXT("Speed"),FString::FromInt(FMath::RoundToInt(Bug.MoveSpeed)),Cream);
        Stat(3,TEXT("Enemies"),FString::Printf(TEXT("%d   %s"),R.Count,R.Unit->GetBoolField(TEXT("flies"))?TEXT("Flying"):TEXT("Ground")),Sky);
        Stat(4,TEXT("Lives lost"),R.Test?FString(TEXT("None")):FString::Printf(TEXT("%d per bug"),Bug.LeakPoints),R.Test?Mint:Red);
        // Matchups use exactly the same attack vs armour table as combat.
        struct FMatchup{FString Name;int Percent;};
        TArray<FMatchup> Weak,Resists;
        for(const TCHAR* Key:{TEXT("normal"),TEXT("pierce"),TEXT("magic"),TEXT("siege"),TEXT("chaos"),TEXT("hero"),TEXT("spells")})
        {
            float Mult=1;
            if(!Data->TryGetDamageMultiplier(Key,Bug.ArmorType,Mult))continue;
            const int Delta=FMath::RoundToInt(100*(Mult-1));
            if(!Delta)continue;
            const FString Type=CombatLabel(Key,Attacks);
            (Delta>0?Weak:Resists).Add({Type,Delta});
        }
        auto Matchups=[&](TArray<FMatchup>& List,bool Strong){
            const float X=RX+(Strong?324:0);
            const auto Color=Strong?C(TEXT("ffb496")):Mint;
            MenuRound(X,T+327,313,220,17,Strong?C(TEXT("382b25")):C(TEXT("193e32")));
            Txt(Strong?TEXT("Resists"):TEXT("Weak to"),X+16,T+341,282,Color,1.24f);
            List.StableSort([](const FMatchup& A,const FMatchup& B){return FMath::Abs(A.Percent)>FMath::Abs(B.Percent);});
            if(List.IsEmpty())Txt(TEXT("None"),X+17,T+386,276,Dim,1.08f);
            if(List.Num()==7 && List[0].Percent==List.Last().Percent){List.SetNum(1);List[0].Name=TEXT("All attacks");}
            const float Step=FMath::Min(34.f,163.f/FMath::Max(1,List.Num()));
            for(int J=0;J<List.Num();++J)
            {
                const float V=T+376+J*Step;
                Txt(List[J].Name,X+17,V,136,Cream,1.08f);
                Txt(FString::Printf(TEXT("%+d%% damage"),List[J].Percent),X+147,V,154,Color,1.04f,true);
            }
        };
        Matchups(Weak,false);Matchups(Resists,true);
        return;
    }
