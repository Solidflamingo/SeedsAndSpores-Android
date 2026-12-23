// Canvas overlay for short lived spell tells and the selected tower's live card.
    const auto Sky=C(TEXT("88e1ff")), Orchid=C(TEXT("efafff")), Jade=C(TEXT("4cc49a"));
    auto Metric=[&](float X,float T,float Span,FString Caption,FString Value,FLinearColor Col)
    {
        Txt(Caption,X,T,Span,Dim,.78f,true);
        Txt(Value,X,T+15,Span,Col,1.13f,true);
    };
    auto Amount=[](double N)->FString {
        if(N>=1.e9) return FString::Printf(TEXT("%.2fB"),N/1.e9);
        if(N>=1.e6) return FString::Printf(TEXT("%.2fM"),N/1.e6);
        if(N>=10000) return FString::Printf(TEXT("%.1fk"),N/1000);
        return FString::Printf(TEXT("%.0f"),N);
    };
    auto StatsLine=[&](float X,float T,float Span,const ASeedSporeTower::FStats& Stats,float Reach)
    {
        const auto DamageText=Stats.High-Stats.Low>.01f?Amount(Stats.Low)+TEXT(" to ")+Amount(Stats.High):Amount(Stats.High);
        const FString Rate=Stats.Interval>0?FString::Printf(TEXT("%g per sec"),FMath::RoundToFloat(100.f/Stats.Interval)/100.f):TEXT("Always on");
        Metric(X,T,Span*.35f,Stats.Interval>0?TEXT("Damage"):TEXT("Burn per sec"),DamageText,Stats.Boost>0?Mint:Cream);
        Metric(X+Span*.35f,T,Span*.4f,Stats.Interval>0?TEXT("Attack speed"):TEXT("Effect"),Rate,Stats.Speed>0?Mint:Cream);
        Metric(X+Span*.75f,T,Span*.25f,TEXT("Range"),Amount(Reach),Cream);
        for(float At:{.35f,.75f}) Rect(X+Span*At,T+3,1,27,Brass.CopyWithNewOpacity(.65f));
    };
    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
    {
        if(It->EffectAge>.57f || It->IsHidden()) continue;
        const float A=It->EffectAge/.57f;
        auto Tint=It->EffectColor.CopyWithNewOpacity(FMath::Min(1.f,(1-A)*1.6f));
        const auto Center=Screen(It->EffectCenter);
        if(It->EffectRadius>0 && A<.8f)
        {
            Ring(It->EffectCenter,It->EffectRadius*(1-FMath::Square(1-A*1.25f)),Tint.CopyWithNewOpacity(.7f-A*.85f),2.4f-1.4f*A);
            Art(TEXT("Glint"),Center.X-52,Center.Y-52,104,104,Tint.CopyWithNewOpacity(.58f*(1-A)));
        }
        if(A<.58f) for(auto End:It->Arcs)
        {
            auto Start=Screen(It->GetActorLocation()+FVector(0,0,It->ShootHeight()));
            auto To=Screen(End+FVector(0,0,32)), Prev=Start;
            const auto Unit=(To-Start).GetSafeNormal();
            for(int I=1;I<=7;++I)
            {
                auto Mid=Start+(To-Start)*(I/7.f);
                if(I!=7) Mid+=FVector2D(Unit.Y,-Unit.X)*6*FMath::Sin(I*37.f+FMath::FloorToFloat(A*8)*10);
                Line(Prev,Mid,Tint.CopyWithNewOpacity(.55f),4);
                Line(Prev,Mid,Cream,1.3f);
                Prev=Mid;
            }
            Spark(To,4,Tint);
        }
        if(Center.Y>96 && Center.Y<Y)
            Txt(It->EffectText,Center.X-67,Center.Y-54-29*A,134,Tint,1.02f,true);
    }
    for(TActorIterator<ASeedSporeCreep> It(GetWorld());It;++It) if(It->IsAlive())
    {
        const auto P=Screen(It->GetActorLocation()+FVector(0,0,99));
        const float Bar=M->IsTestWave()?42:17;
        const float LifeWidth=2*Bar*It->GetHealthFraction();
        Round(P.X-Bar-2,P.Y-5,2*Bar+4,9,4,Ink);
        Rect(P.X-Bar,P.Y-3,2*Bar,5,C(TEXT("4a2a2b")));
        Rect(P.X-Bar,P.Y-3,LifeWidth,5,It->IsFlying()?Sky:Red);
        Rect(P.X-Bar,P.Y-3,LifeWidth,1,Cream.CopyWithNewOpacity(.5f));
        float DotX=P.X-Bar+2;
        auto Status=[&](FLinearColor Col){Rect(DotX-3,P.Y-13,7,7,Ink); Spark({DotX,P.Y-10},2.3f,Col);DotX+=9;};
        if(It->Stunned()) Status(Gold);
        else if(It->Chilled()) Status(Sky);
        if(It->Poisoned()) Status(Mint);
        if(It->Exposed()) Status(Orchid);
        if(It->Scorched()) Status(Red);
    }
