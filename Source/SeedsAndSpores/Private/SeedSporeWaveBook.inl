
    if(WaveBook)
    {
        struct FEntry { int Number, Count; bool Test; const FJsonObject* Unit; };
        TArray<FEntry> Rows;
        int Active=0;
        const int Current=FromCavern?GateWave:FMath::Min(M->GetFinalWave(),M->GetCurrentWave()+int(Planting && M->PendingTest==INDEX_NONE));
        const bool Test=FromCavern?GateTest:M->PendingTest!=INDEX_NONE || (!Planting && M->IsTestWave());
        for(int N=1;N<=(M->bSchool?5:M->GetFinalWave());++N)
        {
            const auto* Record=Data->GetWaveRecord(N-1);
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
                if(!Boss || Boss->GetStringField(TEXT("mode"))!=M->GetModeName() || Boss->GetNumberField(TEXT("after"))!=N)continue;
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
            return Id>0 && Id<=int(UE_ARRAY_COUNT(Names))?FString(Names[Id-1]):Item.Test?FString(TEXT("Damage test")):FString(TEXT("Garden pest"));
        };
        auto FaceArt=[&](const FEntry& Item,float X,float Y0,float Size){
            const int Id=FaceId(Item);
            Art(Id?FString::Printf(TEXT("PestFace%02d"),Id):FString(TEXT("Bug")),X,Y0,Size,Size);
        };
        const int Pages=FMath::DivideAndRoundUp(Rows.Num(),6);
        if(WavePage==INDEX_NONE){WavePage=Active/6;WaveSelection=Active;}
        WavePage=FMath::Clamp(WavePage,0,Pages-1);
        WaveSelection=FMath::Clamp(WaveSelection,WavePage*6,FMath::Min(Rows.Num()-1,WavePage*6+5));
        const float L=W*.5f-560,T=H*.5f-283;
        Buttons.Reset();
        Hit(31,0,0,W,H);
        Hit(-1,L,T,1120,566);
        Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight,FLinearColor(.003f,.012f,.017f,.81f));
        Panel(L,T,1120,566);
        Heading(TEXT("Waves"),L+20,T+39,202);
        Txt(FromCavern?FString(TEXT("At the cavern")):M->GetDifficultyName(),L+230,T+29,196,Mint,1.07f,true);
        auto Nav=[&](int Key,float X,float V,const FString& Label){
            bool Hot=Hit(Key,L+X,T+V,139,Key==31?46:54);
            LeafKey(Key<0?7:3,L+X,T+V,139,Key==31?46:54,Hot);
            ButtonText(Label,L+X+6,T+V+(Key==31?12:16),127,Key<0?Dim:Ink,1.15f,true);
        };
        Nav(31,952,17,TEXT("Close"));
        if(M->bSchool && FromCavern && M->GetCurrentWave()==0)
        {
            Txt(TEXT("These bugs cost one life each. Close to plant."),L+462,T+29,394,Gold,1.05f,true);
            GuideArrow({L+938,T+40},{1,0});
        }
        for(int J=0;J<6;++J)
        {
            const int K=WavePage*6+J;
            if(!Rows.IsValidIndex(K))break;
            const auto& R=Rows[K];
            const float V=T+85+67*J;
            const bool Hot=Hit(190+J,L+20,V,419,64);
            const bool Pick=WaveSelection==K;
            MenuRound(L+20,V,419,64,14,Pick?Gold:Hot?Mint:C(TEXT("33584b")));
            MenuRound(L+22,V+2,415,60,12,Pick?C(TEXT("34553c")):C(TEXT("162f30")));
            FaceArt(R,L+27,V+4,56);
            Txt(R.Test?TEXT("Test"):FString::Printf(TEXT("%02d"),R.Number),L+91,V+19,53,R.Test?Lavender:Gold,1.27f,true);
            Txt(Title(R),L+155,V+10,235,Pick?Gold:Cream,1.15f);
            const bool Air=R.Unit->GetBoolField(TEXT("flies"));
            Txt(Air?TEXT("Flying"):TEXT("Ground"),L+155,V+36,93,Air?Sky:Dim,.97f);
            if(K==Active)Txt(TEXT("Current"),L+267,V+35,102,Mint,.98f,true);
            Txt(TEXT(">"),L+402,V+19,28,Pick?Gold:Dim,1.22f,true);
        }
        Nav(WavePage>0?39:-1,20,494,TEXT("Previous"));
        Txt(FString::Printf(TEXT("%d of %d"),WavePage+1,Pages),L+163,T+511,134,Cream,1.1f,true);
        Nav(WavePage+1<Pages?58:-1,300,494,TEXT("Next"));
        const auto& R=Rows[WaveSelection];
        const FSeedSporeBugStats Bug(*R.Unit);
        float Bonus=0;
        Data->TryGetDifficultyArmorBonus(M->GetDifficultyName(),M->GetModeName(),R.Number,Bonus);
        const FString Kind=CombatLabel(Bug.ArmorType,Defences);
        const float RX=L+461;
        Heading(Title(R),RX,T+39,472);
        MenuRound(RX,T+85,637,230,20,Ink);
        Art(TEXT("Glint"),RX+2,T+80,253,226,Mint.CopyWithNewOpacity(.38f));
        FaceArt(R,RX+20,T+91,216);
        auto Stat=[&](int Index,const FString& Label,const FString& Value,FLinearColor Tint){
            const float V=T+94+41*Index;
            Txt(Label,RX+258,V,113,Dim,1.06f);
            Txt(Value,RX+372,V-1,248,Tint,1.16f,true);
        };
        Stat(0,TEXT("HP"),FText::AsNumber(FMath::RoundToInt(Bug.Health)).ToString(),Cream);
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
