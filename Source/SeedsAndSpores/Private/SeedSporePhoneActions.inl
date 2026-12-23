    if((Mobile || ChoiceDock) && PhoneActions.Num() && !GuideOpen)
    {
        const int Count=PhoneActions.Num();
        const int Main=PhoneActions.IndexOfByPredicate([](const FPhoneAction& A){return A.Id==1 || A.Id==6;});
        if(Main!=INDEX_NONE) PhoneActions.Swap(Main,Count-1);
        const float Right=Left+1268;
        // The selected unit and recipe occupy the left and middle of the dock.
        const float Start=Left+(ChoiceDock?(Mobile?938:889):ShowUnit?939:785);
        const int Rows=Count>3 && Planting && ShowUnit?2:1;
        const int Cols=(Count+Rows-1)/Rows;
        const float Step=FMath::Min(ChoiceDock?215.f:Count==1?174.f:147.f,(Right-Start+9)/Cols);
        const float Width=Step-9;
        const float Height=ChoiceDock?110:Rows==1?86:55;
        const float Top=Y+(ChoiceDock?-6:Rows==1?13:-9);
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
            if(ChoiceDock)MenuRound(X-3,T-3,Width+6,Height+6,17,Gold.CopyWithNewOpacity(PC->ReducedMotion?.5f:.5f+.25f*FMath::Sin(Now*4)));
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
