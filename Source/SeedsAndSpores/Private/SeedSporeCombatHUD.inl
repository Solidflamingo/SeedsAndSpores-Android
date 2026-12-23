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
        if(It->IsHidden())continue;
        const auto Origin=It->GetActorLocation();
        const float Heat=It->HeatRadius();
        if(Heat>0)
        {
            const auto Fire=C(TEXT("ff752c"));
            Ring(Origin,Heat,Fire.CopyWithNewOpacity(.65f),2);
            for(int J=0;J<12;++J)
            {
                const float A=J*2.4f;
                const float U=FMath::Frac(Now*1.7f+J*.38f);
                auto P=Screen(Origin+FVector(cos(A)*Heat*.86,sin(A)*Heat*.86,8+U*58));
                const float Size=13*FMath::Sin(U*PI);
                Art(TEXT("Glint"),P.X-Size,P.Y-Size,Size*2,Size*2,Fire,true);
                Line(P,P+FVector2D(2,-Size*.6f),Gold.CopyWithNewOpacity(1-U),2);
            }
        }
        const float Blast=It->BlastRadius();
        const float Elapsed=.16f-It->GetBeamTime();
        if(Blast>0 && Elapsed>0 && Elapsed<.16f)
        {
            const auto CenterFX=It->GetLastImpact()-FVector(0,0,29);
            const float U=Elapsed/.16f;
            Ring(CenterFX,Blast*(1-FMath::Square(1-U)),It->PollenColor().CopyWithNewOpacity(1-U),3.3f);
            Ring(CenterFX,Blast,Cream.CopyWithNewOpacity(.65f*(1-U)),1.2f);
        }
        if(It->EffectAge>.57f) continue;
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
            auto Start=Screen(It->ShotOrigin());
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
    const FLinearColor BadgeColors[]={Gold,Sky,C(TEXT("9dfa44")),Orchid,C(TEXT("ff632d"))};
    auto StatusGlyph=[&](int Code,FVector2D A,float K)
    {
        auto Stroke=[&](float X1,float Y1,float X2,float Y2,float Width,FLinearColor Color){
            Line(A+FVector2D(X1*K,Y1*K),A+FVector2D(X2*K,Y2*K),Color,Width*K);
        };
        Round(A.X-9.5f*K,A.Y-9.5f*K,19*K,19*K,8*K,Ink);
        Round(A.X-8*K,A.Y-8*K,16*K,16*K,7*K,BadgeColors[Code]);
        if(Code==0)
        {
            for(int J=-1;J<=1;++J)
            {
                const FVector2D D(cos(J*PI/3)*6*K,sin(J*PI/3)*6*K);
                Line(A-D,A+D,Ink,2.3f*K);
            }
        }
        else if(Code==1)
        {
            for(int J:{-4,1})
            {
                Stroke(-5,J,0,J+3,2.4f,Ink);
                Stroke(5,J,0,J+3,2.4f,Ink);
            }
        }
        else if(Code==2)
        {
            Round(A.X-5.5f*K,A.Y-5*K,11*K,9*K,4*K,Ink);
            Rect(A.X-3*K,A.Y+2*K,6*K,4*K,Ink);
            for(int J:{-3,2})Rect(A.X+(J-1)*K,A.Y-2*K,3*K,3*K,Mint);
        }
        else if(Code==3)
        {
            for(int J:{-1,1})
            {
                Stroke(J*5,-5,J*4,2,2,Ink);
                Stroke(J*4,2,0,5,2,Ink);
            }
            Stroke(2,-5,-2,1,2,Ink);
        }
        else
        {
            Round(A.X-5*K,A.Y-2*K,10*K,8*K,4*K,Ink);
            Stroke(-3,1,1,-6,4,Ink);
            Stroke(0,4,1,-1,3,Gold);
        }
    };
    for(TActorIterator<ASeedSporeCreep> It(GetWorld());It;++It) if(It->IsAlive())
    {
        const auto P=Screen(It->GetActorLocation()+FVector(0,0,99));
        const float Bar=M->IsTestWave()?42:17;
        const float LifeWidth=2*Bar*It->GetHealthFraction();
        Round(P.X-Bar-2,P.Y-5,2*Bar+4,9,4,Ink);
        Rect(P.X-Bar,P.Y-3,2*Bar,5,C(TEXT("4a2a2b")));
        Rect(P.X-Bar,P.Y-3,LifeWidth,5,It->IsFlying()?Sky:Red);
        Rect(P.X-Bar,P.Y-3,LifeWidth,1,Cream.CopyWithNewOpacity(.5f));
        const bool Frozen=It->Stunned(),Slow=!Frozen && It->Chilled();
        const int Count=int(Frozen||Slow)+int(It->Poisoned())+int(It->Exposed())+int(It->Scorched());
        float ColX=P.X-(Count-1)*10.f;
        auto Badge=[&](int Code){StatusGlyph(Code,FVector2D(ColX,P.Y-17),1.f);ColX+=20;};
        if(Frozen)Badge(0);
        if(Slow)Badge(1);
        if(It->Poisoned())
        {
            Badge(2);
            auto Q=Screen(It->GetActorLocation()+FVector(0,0,45));
            for(int I=0;I<3;++I)
            {
                const float U=FMath::Frac(Now*1.4f+.33f*I);
                Round(Q.X+9*FMath::Sin(5*U+I),Q.Y-U*19,4,4,2,Mint.CopyWithNewOpacity(1-U));
            }
        }
        if(It->Exposed())Badge(3);
        if(It->Scorched())
        {
            Badge(4);
            auto Q=Screen(It->GetActorLocation()+FVector(0,0,42));
            Art(TEXT("Glint"),Q.X-18,Q.Y-18,36,36,C(TEXT("ff7816")),true);
        }
    }
