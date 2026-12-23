    if(DraftSeed && !PhoneActions.IsEmpty() && !GuideOpen)
    {
        const int Count=PhoneActions.Num();
        const float Start=Left+554+CardShift,End=W-20;
        const bool HasSpecial=PhoneActions.ContainsByPredicate([](const FPhoneAction& A){return A.Id==9;});
        const float Space=End-Start-16*(Count-1);
        const float Unit=FMath::Min(254.f,Space/(Count+(HasSpecial?.07f:0.f)));
        float NextX=Start;
        for(int I=0;I<Count;++I)
        {
            const auto& A=PhoneActions[I];
            const bool Keep=A.Id==6,Special=A.Id==9,Merge=A.Id==7 || A.Id==8;
            const float Width=Unit*(Special?1.07f:1.f),X=NextX;
            NextX+=Width+16;
            const bool Hot=Hit(A.Id,X,Y-4,Width,105);
            const bool Held=PC->bContact[0] && !PC->bGesture && PC->TouchCommand==A.Id;
            const float T=Y-4+(Held?4:Hot?-2:0);
            const auto Tone=Keep?C(TEXT("ffca56")):Special?C(TEXT("652499")):Merge?C(TEXT("186359")):C(TEXT("174435"));
            if(Special)
            {
                MenuRound(X-7,T-6,Width+14,119,28,Violet.CopyWithNewOpacity(.34f*DrawPulse));
                MenuRound(X-4,T-3,Width+8,113,26,Violet);
            }
            MenuRound(X-2,T+3,Width+4,107,24,Ink);
            MenuRound(X,T,Width,105,22,Special?Lavender:Hot?Cream:Keep?Gold:Mint);
            MenuRound(X+3,T+3,Width-6,99,19,Hot?Tone*1.22f:Tone);
            if(Special)
            {
                MenuRound(X+5,T+5,Width-10,95,18,C(TEXT("8c3ac0")));
                MenuRound(X+7,T+7,Width-14,39,16,Violet.CopyWithNewOpacity(.45f));
                MenuRound(X+10,T+11,Width-20,82,15,C(TEXT("682099")).CopyWithNewOpacity(.55f));
                Art(TEXT("Glint"),X-6,T+6,92,92,Lavender.CopyWithNewOpacity(.48f*DrawPulse));
                Motion(EFx::OrchidBloom,{X+Width-10,T+10},41,LoopFX);
                Motion(EFx::Leaves,{X+12,T+94},35,LoopFX);
            }
            const float D=FMath::Min(Special?92.f:66.f,Width*.26f);
            if(Keep) Portrait(Selected->GetTowerId(),X+10,T+52-D*.5f,D);
            else if(Special || Merge) Portrait(A.Picture,X+10,T+52-D*.5f,D);
            else Art(*A.Picture,X+10,T+52-D*.5f,D,D);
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
                if(Merge && Width<245 && A.Name.Len()>15)
                {
                    FString Verb,Number,Species,Tail;
                    A.Name.Split(TEXT(" "),&Verb,&Tail);
                    Tail.Split(TEXT(" "),&Number,&Species);
                    Txt(Verb+TEXT(" ")+Number,LabelX,T+9,SpanFX,Cream,1.19f,true);
                    Txt(Species,LabelX,T+36,SpanFX,Cream,1.08f,true);
                    Txt(Result,LabelX,T+66,SpanFX,Gold,1.18f,true);
                    continue;
                }
                Txt(Special?FString(TEXT("Special combine")):A.Name,LabelX,T+21,SpanFX,Special?Lavender:Cream,Special?1.52f:1.34f,true);
                Txt(Result,LabelX,T+58,SpanFX,Gold,Special?1.35f:1.27f,true);
            }
            else if(Keep)
            {
                Txt(TEXT("Keep"),LabelX,T+16,SpanFX,Ink,1.65f,true);
                Txt(SeedSporeGrades::Labels[FMath::Clamp(Selected->GrowthTier(),0,5)],LabelX,T+59,SpanFX,Ink,1.25f,true);
            }
            else Txt(A.Name,LabelX,T+35,SpanFX,Keep?Ink:Cream,Keep?1.55f:1.22f,true);
        }
    }
    else if(UseBar && PhoneActions.Num() && !GuideOpen && (Selected || Stone || PhoneActions.ContainsByPredicate([](const FPhoneAction& A){return A.Id==1;})))
    {
        auto Priority=[](int Id){return Id==63?0:Id==17?1:Id==18?2:Id==30?3:Id==9?4:Id==72?5:6;};
        PhoneActions.StableSort([&](const FPhoneAction& A,const FPhoneAction& B){return Priority(A.Id)<Priority(B.Id);});
        auto Span=[](int Id){return Id==9 || Id==1?217.f:Id==17?164.f:128.f;};
        float Total=0;
        for(auto& A:PhoneActions)Total+=Span(A.Id)+10;
        const float LaunchReserve=M->CanBeginDefense()?258.f:0.f;
        const float Factor=FMath::Min(1.f,(W-Left-554-CardShift-LaunchReserve)/Total);
        float X=Stone?Left+484+CardShift:Selected?Left+546+CardShift:W-Total*Factor-12-LaunchReserve;
        for(auto& A:PhoneActions)
        {
            const bool Big=A.Id==1 || A.Id==9;
            const float Width=Span(A.Id)*Factor,Height=Big?98:83;
            const float T=Y+54-Height*.5f;
            const bool Hot=Hit(A.Id,X,T,Width,Height);
            const auto Tone=A.Id==9?C(TEXT("78398c")):A.Id==1?C(TEXT("197354")):C(TEXT("20483f"));
            MenuRound(X,T+4,Width,Height,21,Ink);
            MenuRound(X,T,Width,Height,21,Hot?Cream:Big?Gold:Brass);
            MenuRound(X+3,T+3,Width-6,Height-6,18,Hot?Tone*1.45f:Tone);
            const float D=Big?49:38;
            if(A.Id==9 || A.Id==17) Portrait(A.Picture,X+(Width-D)*.5f,T+6,D);
            else Art(A.Picture,X+(Width-D)*.5f,T+7,D,D);
            Txt(A.Name,X+6,T+D+7,Width-12,Big?Gold:Cream,Big?1.52f:1.13f,true);
            X+=Width+10*Factor;
        }
    }
    else if(Mobile && PhoneActions.Num() && !GuideOpen)
    {
        const int Count=PhoneActions.Num();
        const int Main=PhoneActions.IndexOfByPredicate([](const FPhoneAction& A){return A.Id==1 || A.Id==6;});
        if(Main!=INDEX_NONE) PhoneActions.Swap(Main,Count-1);
        const float Right=Left+1268-(M->CanBeginDefense()?252.f:0.f);
        // The selected unit and recipe occupy the left and middle of the dock.
        const float Start=Left+(M->CanBeginDefense()?560:ShowUnit?997:785);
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
                    Motion(EFx::Leaves,{X+Width*.72f,T+19},33,LoopFX);
                }
                Txt(A.Name,X+7,T+(Keep?67:51),Width-14,Cream,Keep?1.52f:1.2f,true);
            }
        }
    }
