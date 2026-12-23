
    if(WaveBook)
    {
        struct FEntry { int Number, Count; bool Test; const FJsonObject* Unit; };
        TArray<FEntry> Rows;
        int Active=0;
        const int Current=FMath::Min(M->GetFinalWave(),M->GetCurrentWave()+int(Planting && M->PendingTest==INDEX_NONE));
        const bool Test=M->PendingTest!=INDEX_NONE || (!Planting && M->IsTestWave());
        for(int N=1;N<=M->GetFinalWave();++N)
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
        const int Pages=FMath::Max(1,(Rows.Num()+5)/6);
        WavePage=WavePage==INDEX_NONE?Active/6:(WavePage+Pages)%Pages;
        const float L=W*.5f-494,T=H*.5f-279;
        Buttons.Reset();
        Hit(31,0,0,W,H);
        Hit(-1,L,T,988,558);
        Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,Canvas->SizeX/S,Canvas->SizeY/S,FLinearColor(.003f,.012f,.017f,.8f));
        Frame(L,T,988,558,Ink,Gold);
        Art(TEXT("Sun"),L+21,T+10,49,49);
        Txt(TEXT("Waves"),L+80,T+15,230,Cream,1.68f);
        Txt(M->GetDifficultyName(),L+314,T+21,360,Mint,1.12f,true);
        auto Nav=[&](int Key,float X,float V,const FString& Label){
            bool Over=Hit(Key,L+X,T+V,147,52);
            MenuRound(L+X,T+V+3,147,46,14,Over?Cream:Gold);
            Txt(Label,L+X,T+V+13,147,Ink,1.16f,true);
        };
        Nav(31,818,10,TEXT("Close"));
        const float Columns[]={28,159,302,405,537,707,830,959};
        auto CellText=[&](int Col,float V,const FString& Label,FLinearColor Tint,float Scale){
            Txt(Label,L+Columns[Col]+3,T+V,Columns[Col+1]-Columns[Col]-6,Tint,Scale,true);
        };
        const TCHAR* Titles[]={TEXT("Wave"),TEXT("Route"),TEXT("Bugs"),TEXT("Health"),TEXT("Armor"),TEXT("Speed"),TEXT("Lives lost")};
        for(int J=0;J<7;++J)CellText(J,72,Titles[J],Gold,1.f);
        bool HasTest=false;
        for(int J=0;J<6;++J)
        {
            const int K=WavePage*6+J;
            if(!Rows.IsValidIndex(K))break;
            const auto& R=Rows[K];
            HasTest|=R.Test;
            const FSeedSporeBugStats Bug(*R.Unit);
            const bool Air=R.Unit->GetBoolField(TEXT("flies"));
            const float V=101+58*J;
            const auto Hue=K==Active?Gold:R.Test?Lavender:Cream;
            if(K==Active)MenuRound(L+19,T+V-2,950,55,16,Gold);
            MenuRound(L+21,T+V,946,51,14,K==Active?C(TEXT("39563c")):C(TEXT("193e37")));
            CellText(0,V+13,R.Test?FString::Printf(TEXT("Test  %d"),R.Number):FString::FromInt(R.Number),Hue,1.14f);
            Art(Air?TEXT("Sparkle"):TEXT("Bug"),L+167,T+V+13,24,24);
            Txt(Air?TEXT("Flying"):TEXT("Ground"),L+197,T+V+14,101,Air?Sky:Mint,1.05f);
            CellText(2,V+13,FString::FromInt(R.Count),Cream,1.1f);
            CellText(3,V+13,FText::AsNumber(FMath::RoundToInt(Bug.Health)).ToString(),Cream,1.1f);
            float Bonus=0;
            Data->TryGetDifficultyArmorBonus(M->GetDifficultyName(),M->GetModeName(),R.Number,Bonus);
            FString Kind=Bug.ArmorType==TEXT("large")?FString(TEXT("Heavy")):Bug.ArmorType;
            if(Kind==TEXT("none"))Kind=TEXT("Unarmored");
            if(Kind==TEXT("fort"))Kind=TEXT("Fortified");
            if(!Kind.IsEmpty())Kind[0]=FChar::ToUpper(Kind[0]);
            CellText(4,V+13,FString::Printf(TEXT("%g  %s"),Bug.Armor+Bonus,*Kind),Cream,1.02f);
            CellText(5,V+13,FString::FromInt(FMath::RoundToInt(Bug.MoveSpeed)),Cream,1.1f);
            CellText(6,V+13,FString::FromInt(R.Test?0:Bug.LeakPoints),R.Test?Mint:Cream,1.1f);
        }
        Txt(HasTest?TEXT("Damage tests use your existing plants. No lives at risk."):TEXT("Health and lives lost are shown per bug."),L+30,T+452,928,Mint,1.02f,true);
        Nav(39,275,488,TEXT("Previous"));
        Txt(FString::Printf(TEXT("%d of %d"),WavePage+1,Pages),L+424,T+501,140,Cream,1.1f,true);
        Nav(58,566,488,TEXT("Next"));
        return;
    }
