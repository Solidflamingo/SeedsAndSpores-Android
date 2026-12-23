    if(DraftSeed && !PhoneActions.IsEmpty() && !GuideOpen)
    {
        const int Count=PhoneActions.Num();
        const float Start=MapX+Side+46,End=W-435;
        const float Step=FMath::Min(226.f,(End-Start+16)/Count),Width=Step-16;
        for(int I=0;I<Count;++I)
        {
            const auto& A=PhoneActions[I];
            const bool Keep=A.Id==6,Special=A.Id==9,Merge=A.Id==7 || A.Id==8;
            const float X=(Start+End-Step*Count+16)*.5f+I*Step;
            const bool Hot=Hit(A.Id,X,Y+12,Width,82);
            const bool Held=PC->bContact[0] && !PC->bGesture && PC->TouchCommand==A.Id;
            const float T=Y+12+(Held?4:Hot?-2:0);
            const auto Tone=Keep?C(TEXT("ffca56")):Special?C(TEXT("853e94")):Merge?C(TEXT("186359")):C(TEXT("174435"));
            MenuRound(X-2,T+3,Width+4,84,24,Ink);
            MenuRound(X,T,Width,82,22,Hot?Cream:Keep||Special?Gold:Mint);
            MenuRound(X+3,T+3,Width-6,76,19,Hot?Tone*1.22f:Tone);
            const float D=FMath::Min(51.f,Width*.26f);
            if(Keep) Portrait(Selected->GetTowerId(),X+10,T+41-D*.5f,D);
            else if(Special || Merge) Portrait(A.Picture,X+10,T+41-D*.5f,D);
            else Art(*A.Picture,X+10,T+41-D*.5f,D,D);
            const float LabelX=X+D+15,SpanFX=Width-D-25;
            if(Merge || Special)
            {
                FString Result=M->GetTowerDisplayName(A.Picture);
                if(Merge)
                {
                    const auto* EntryFX=M->GetReferenceData()->FindTowerRecord(A.Picture);
                    const int GradeFX=EntryFX?SeedSporeGrades::Keys.IndexOfByKey(EntryFX->GetStringField(TEXT("grade"))):INDEX_NONE;
                    if(GradeFX>=0)Result=SeedSporeGrades::Labels[GradeFX];
                }
                Txt(Special?FString(TEXT("Special combine")):A.Name,LabelX,T+15,SpanFX,Cream,1.15f,true);
                Txt(Result,LabelX,T+45,SpanFX,Gold,1.1f,true);
            }
            else if(Keep)
            {
                Txt(TEXT("Keep"),LabelX,T+11,SpanFX,Ink,1.38f,true);
                Txt(SeedSporeGrades::Labels[FMath::Clamp(Selected->GrowthTier(),0,5)],LabelX,T+46,SpanFX,Ink,1.f,true);
            }
            else Txt(A.Name,LabelX,T+25,SpanFX,Keep?Ink:Cream,Keep?1.55f:1.22f,true);
        }
    }
    else if(Mobile && PhoneActions.Num() && !GuideOpen)
    {
        const int Count=PhoneActions.Num();
        const int Main=PhoneActions.IndexOfByPredicate([](const FPhoneAction& A){return A.Id==1 || A.Id==6;});
        if(Main!=INDEX_NONE) PhoneActions.Swap(Main,Count-1);
        const float Right=Left+1268;
        // The selected unit and recipe occupy the left and middle of the dock.
        const float Start=Left+(ShowUnit?939:785);
        const int Rows=Count>3 && Planting && ShowUnit?2:1;
        const int Cols=(Count+Rows-1)/Rows;
        const float Step=FMath::Min(Count==1?174.f:147.f,(Right-Start+9)/Cols);
        const float Width=Step-9;
        const float Height=Rows==1?86:55;
        const float Top=Y+(Rows==1?13:-9);
        Hit(-1,Right-Step*Cols,Top,Step*Cols,Rows*Height+5);
        for(int I=0;I<Count;++I)
        {
            const auto& A=PhoneActions[I];
            const int Row=I/Cols;
            const float X=Right-Width-Step*((Count-1-I)%Cols);
            const float BaseT=Top+Row*(Height+6);
            const bool Shop=A.Id==75,Keep=A.Id==6,Merge=A.Id==7 || A.Id==8;
            const bool Down=Hit(A.Id,X,BaseT,Width,Height);
            const bool Held=PC->bContact[0] && !PC->bGesture && PC->TouchCommand==A.Id;
            const float Spring=A.Id==PC->FlashCommand?FMath::Clamp(float((PC->FlashUntil-FPlatformTime::Seconds())/.19),0.f,1.f):0.f;
            const float T=BaseT+(Held?3.f:-3.f*FMath::Sin(PI*Spring));
            const auto Base=Shop?C(TEXT("913e21")):Merge?C(TEXT("703e87")):Keep?C(TEXT("167357")):A.Id==1?C(TEXT("30592d")):C(TEXT("143636"));
            Frame(X,T,Width,Height,Down?C(TEXT("946937")):Base,Down?Cream:Shop||Keep||Merge?Gold:Brass);
            if(Rows==2)
            {
                Txt(A.Name,X+6,T+17,Width-12,Cream,1.12f,true);
                continue;
            }
            if(Merge && Selected)
            {
                Icon(Selected,X+Width*.5f-28,T+12,38);
                Icon(Selected,X+Width*.5f-4,T+12,38);
                FString First,Species;
                A.Name.Split(TEXT(" "),&First,&Species);
                Txt(First,X+4,T+54,Width-8,Cream,1.19f,true);
                Txt(Species,X+4,T+79,Width-8,Gold,1.23f,true);
            }
            else
            {
                if(Keep && Selected) Icon(Selected,X+Width*.5f-28,T+7,56);
                else Art(Shop?TEXT("Gold"):A.Picture,X+Width*.5f-18,T+8,36,36);
                if(Shop || Keep)
                {
                    const float Shine=13+3*FMath::Sin(Now*5);
                    Art(TEXT("Sparkle"),X+Width*.72f-Shine*.5f,T+12,Shine,Shine);
                    Art(TEXT("Sparkle"),X+Width*.24f,T+30,10,10);
                }
                Txt(A.Name,X+7,T+(Keep?67:51),Width-14,Cream,Keep?1.52f:1.2f,true);
            }
        }
    }
