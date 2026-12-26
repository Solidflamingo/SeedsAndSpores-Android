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
        auto SplitMetric=[&](float L,float Width,const FString& Label,const FString& BaseValue,const FString& Increase){
            Txt(Label,L,T,Width,Dim,.78f,true);
            const FString Add=TEXT("+")+Increase;
            const float Fraction=float(BaseValue.Len())/(BaseValue.Len()+Add.Len());
            const float Space=FMath::Min(Width-4,10.f*(BaseValue.Len()+Add.Len())+6);
            const float Start=L+(Width-Space)*.5f;
            Txt(BaseValue,Start,T+15,(Space-4)*Fraction,Cream,1.04f,true);
            Txt(Add,Start+(Space-4)*Fraction+4,T+15,(Space-4)*(1-Fraction),Mint,1.04f,true);
        };
        auto Compact=[](float Value){return FString::Printf(TEXT("%g"),FMath::RoundToFloat(Value*100.f)/100.f);};
        if(Stats.BaseRate>0 && Stats.High>Stats.BaseHigh+.001f)
        {
            auto PairText=[&](float Low,float High){
                const FString A=Compact(Low),B=Compact(High);
                return A==B?A:A+TEXT(" to ")+B;
            };
            SplitMetric(X,Span*.35f,TEXT("Damage"),PairText(Stats.BaseLow,Stats.BaseHigh),PairText(Stats.Low-Stats.BaseLow,Stats.High-Stats.BaseHigh));
        }
        else Metric(X,T,Span*.35f,Stats.Interval>0?TEXT("Damage"):TEXT("Burn per sec"),DamageText,Cream);
        if(Stats.Speed>0 && Stats.BaseRate>0)
            SplitMetric(X+Span*.35f,Span*.4f,TEXT("Attacks per sec"),Compact(Stats.BaseRate),Compact(1.f/Stats.Interval-Stats.BaseRate));
        else Metric(X+Span*.35f,T,Span*.4f,Stats.Interval>0?TEXT("Attack speed"):TEXT("Effect"),Rate,Cream);
        Metric(X+Span*.75f,T,Span*.25f,TEXT("Range"),Amount(Reach),Cream);
        for(float At:{.35f,.75f}) Rect(X+Span*At,T+3,1,27,Brass.CopyWithNewOpacity(.65f));
    };
    auto FlameTip=[&](FVector2D Point,float Radius,float PhaseFX)
    {
        Motion(EFx::Fire,Point-FVector2D(0,Radius*.83),Radius*3.9f,FMath::Frac(LoopFX+PhaseFX));
    };
    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
    {
        if(It->IsHidden())continue;
        const auto Origin=It->GetActorLocation();
        // Keep a short wake above the foliage. Follow the actual leading mesh, including lob height.
        if(It->AttackAge<.245f && !It->bSpore && !PC->UsesReducedMotion() &&
            It->AttackStyle!=TEXT("Root") && It->AttackStyle!=TEXT("Vine") &&
            (M->InAnimationView(Origin) || M->InAnimationView(It->LastImpact)))
        {
            static const FString WakeKey(TEXT("GroveWakes"));
            if(!Icons.Contains(WakeKey))
                Icons.Add(WakeKey,LoadObject<UTexture2D>(nullptr,TEXT("/Game/Art/Gameplay/GroveUI/T_GroveWakes.T_GroveWakes")));
            const auto WakeStyle=It->AttackStyle;
            const int WakeRow=It->PoisonRate>0 || WakeStyle==TEXT("Acorn")?3:
                It->SlowFactor<1 || WakeStyle==TEXT("Chime") || WakeStyle==TEXT("Silver")?0:
                WakeStyle==TEXT("Ember") || It->BurnPerSecond>0?2:WakeStyle==TEXT("Poppy")?1:
                WakeStyle==TEXT("Sun")?5:WakeStyle==TEXT("Dew")?6:
                WakeStyle==TEXT("Wing") || WakeStyle==TEXT("Pearl")?7:4;
            const float WakePower=It->bHybrid?.7f+.3f*It->BloomStage/11.f:It->Tier*.2f;
            const float WakeFade=1.f-FMath::SmoothStep(.15f,.245f,It->AttackAge);
            const FVector2D WakeSource=Screen(It->ReleasePoint);
            const FVector2D WakeTip=Screen(It->AttackAge<.15f && !It->Heads.IsEmpty() ?
                It->Heads[0].GetLocation():It->LastImpact);
            const FVector2D WakeDelta=WakeTip-WakeSource;
            const double WakeSpan=AxisX.Size()*SeedSporeBoard::Cell;
            const double WakeLength=FMath::Min(WakeDelta.Size(),WakeSpan*(.96+1.36*WakePower))*WakeFade;
            const double WakeWidth=FMath::Max(7.,WakeSpan*(.19+.21*WakePower));
            if(auto* WakeTex=Icons[WakeKey].Get();WakeTex && WakeLength>5.)
                DrawTexture(WakeTex,(WakeTip.X-WakeLength*.945)*S,(WakeTip.Y-WakeWidth*.5)*S,WakeLength*S,WakeWidth*S,
                    0,WakeRow*.125f+.001f,1,.123f,FLinearColor(1,1,1,.88f*WakeFade),BLEND_Translucent,1,false,
                    FMath::RadiansToDegrees(FMath::Atan2(WakeDelta.Y,WakeDelta.X)),FVector2D(.945,.5));
        }
        It->Splashes.RemoveAllSwap([&](const auto& Pool){return Now>Pool.Start+Pool.Duration;},EAllowShrinking::No);
        for(const auto& Pool:It->Splashes)
        {
            if(Now<Pool.Start || !M->InAnimationView(Pool.Point))continue;
            const double Phase=(Now-Pool.Start)/Pool.Duration;
            static const FString SplashAtlas(TEXT("GroveSplashes"));
            if(!Icons.Contains(SplashAtlas))
                Icons.Add(SplashAtlas,LoadObject<UTexture2D>(nullptr,TEXT("/Game/Art/Gameplay/GroveUI/T_GroveSplashes.T_GroveSplashes")));
            auto* ImpactSheet=Icons[SplashAtlas].Get();
            if(!ImpactSheet)continue;
            const bool Quiet=PC->UsesReducedMotion();
            const int ImpactFrame=48*int(Pool.Kind)+(Quiet?12:FMath::Clamp(int(Phase*48),0,47));
            const auto P=Screen(Pool.Point);
            const float D=Pool.Radius*SeedSporeBoard::ModelScale*AxisX.Size()*2.50f;
            const float Alpha=(Quiet?.40f:.91f)*(1.-FMath::SmoothStep(.34,1.,Phase));
            constexpr float TileUV=1.f/16;
            const float Trim=.75f/ImpactSheet->GetSizeX();
            DrawTexture(ImpactSheet,(P.X-D*.5)*S,(P.Y-D*.5)*S,D*S,D*S,
                (ImpactFrame%16)*TileUV+Trim,(ImpactFrame/16)*TileUV+Trim,TileUV-2*Trim,TileUV-2*Trim,
                FLinearColor(1,1,1,Alpha),BLEND_Translucent);
        }
        // Preserve long-range effects even if the caster is outside the camera.
        if(It->EffectAge>.57f && !M->InAnimationView(Origin))continue;
        const float AgeLevel=Now-It->GrowthTime;
        if(!M->ExhibitionWave && AgeLevel>=0 && AgeLevel<1.05f && !GuideOpen && !PC->ShopOpen && !PC->InventoryOpen)
        {
            const float Alpha=1.f-FMath::SmoothStep(.66f,1.05f,AgeLevel);
            const FVector2D Mark=Screen(Origin+FVector(0,0,It->CrownHeight()+40))-FVector2D(0,PC->ReducedMotion?0:AgeLevel*21);
            if(!PC->ReducedMotion)Motion(EFx::Growth,Mark,62,AgeLevel/1.05f,Cream.CopyWithNewOpacity(Alpha));
            Txt(FString::Printf(TEXT("Lv %d"),It->PlantLevel()),Mark.X-39,Mark.Y-38,78,Gold.CopyWithNewOpacity(Alpha),1.06f,true);
        }
        const bool Lit=It->HeatRadius()>0;
        // A local pulse rises out of the emitter. Keep the intervening lanes clear.
        if((It->Auras.Num() || It->PoisonRate>0) && It->BloomRemaining()<.1f)
        {
            const auto Point=It->MeshComponent->GetComponentLocation();
            const float Span=FMath::Clamp(float((Screen(Point+FVector(SeedSporeBoard::Cell,0,0))-Screen(Point)).Size()),28.f,132.f);
            const float ClockFX=Now*.68f+FMath::Abs(float(Origin.X*.0021+Origin.Y*.001));
            const auto Flower=Screen(Point+FVector(0,0,It->CrownHeight()*.54));
            if(It->PoisonRate>0)
            {
                const float Pulse=PC->ReducedMotion?.47f:FMath::Frac(ClockFX*1.34f);
                Motion(EFx::Poison,Flower-FVector2D(0,Pulse*Span*.25f),Span*.85f,Pulse,FLinearColor(.67f,1.f,.24f,.88f));
            }
            for(int J=0;J<It->Auras.Num();++J)
            {
                const auto& Aura=It->Auras[J];
                const auto Hue=Aura.Damage>0?Gold:Aura.Speed>0?Mint:Aura.Slow>0?Sky:Orchid;
                const float U=PC->ReducedMotion?.44f:FMath::Frac(ClockFX+J*.49f);
                const FVector2D Heart=Screen(Point+FVector(0,0,It->CrownHeight()*(.24+.35*U)));
                const float Alpha=.8f*FMath::Sin(PI*U);
                const float D=Span*(.8f+U*.78f);
                Motion(Aura.Slow>0?EFx::Frost:Aura.Armor>0?EFx::Spores:EFx::Wreath,Heart,D,U,Hue.CopyWithNewOpacity(Alpha));
            }
        }
        if((Lit || It->PetalPulse>0) && !M->InBuildPhase() && M->GetActiveCreepCount()>0)
        {
            const auto Crown=It->ShotOrigin();
            const float Radius=It->CrownWidth()*.36f;
            const float ScaleFX=FMath::Clamp(float((Screen(Crown+FVector(Radius,0,0))-Screen(Crown)).Size()),8.f,53.f);
            const int CountFX=Lit?0:PC->ReducedMotion?3:5;
            if(Lit)
            {
                const float R=ScaleFX*1.7f;
                const auto CenterHeat=Screen(Crown);
                Art(TEXT("Glint"),CenterHeat.X-R,CenterHeat.Y-R,2*R,2*R,FLinearColor(1.f,.32f,.03f,.43f));
                if(!PC->ReducedMotion)Motion(EFx::Scatter,CenterHeat-FVector2D(0,R*.46),R*1.9f,
                    FMath::Frac(Now*.93f+FMath::Abs(float(Origin.X)*.003f)),FLinearColor(1.f,.7f,.24f,.74f));
            }
            for(int J=0;J<CountFX;++J)
            {
                const float Angle=J*2*PI/CountFX;
                const auto Petal=Screen(Crown+FVector(cos(Angle)*Radius,sin(Angle)*Radius,0));
                {
                    const float F=FMath::Min(1.f,It->PetalPulse*5);
                    const float D=ScaleFX*.80f;
                    Art(TEXT("Glint"),Petal.X-D,Petal.Y-D,2*D,2*D,It->PetalHue.CopyWithNewOpacity(F*.65f));
                    Spark(Petal,4*F,It->PetalHue);
                }
            }
        }
        if(It->EffectAge>.57f) continue;
        const float A=It->EffectAge/.57f;
        auto Tint=It->EffectColor.CopyWithNewOpacity(FMath::Min(1.f,(1-A)*1.6f));
        const auto Center=Screen(It->EffectCenter);
        if(It->EffectRadius>0 && A<.8f)
        {
            if(!PC->ReducedMotion)for(int J=0;J<9;++J)
            {
                const float Angle=J*2.4f;
                const float Reach=It->EffectRadius*(.12f+A)*(.5f+.16f*(J%3));
                Spark(Screen(It->EffectCenter+FVector(cos(Angle)*Reach,sin(Angle)*Reach,18+32*A)),6*(1-A),Tint);
            }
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
        if(!M->ExhibitionWave && Center.Y>96 && Center.Y<Y)
            Txt(It->EffectText,Center.X-67,Center.Y-54-29*A,134,Tint,1.02f,true);
    }
    const FLinearColor BadgeColors[]={Gold,Sky,C(TEXT("9dfa44")),Orchid,C(TEXT("ff864a")),C(TEXT("7ff5df"))};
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
        else if(Code==5)
        {
            Round(A.X-6*K,A.Y-6*K,12*K,12*K,6*K,Ink);
            Round(A.X-4*K,A.Y-4*K,8*K,8*K,4*K,BadgeColors[5]);
            Round(A.X-2*K,A.Y-2*K,4*K,4*K,2*K,Ink);
        }
        else
        {
            Round(A.X-5*K,A.Y-2*K,10*K,8*K,4*K,Ink);
            Stroke(-3,1,1,-6,4,Ink);
            Stroke(0,4,1,-1,3,Gold);
        }
    };
    for(TActorIterator<ASeedSporeCreep> It(GetWorld());It;++It) if(It->IsAlive() && !It->InsideHut())
    {
        if(!M->InAnimationView(It->DisplayPoint()))continue;
        const auto P=Screen(It->DisplayPoint()+FVector(0,0,(It->bDamageTarget?148:99)*SeedSporeBoard::PestScale));
        if(M->ExhibitionWave)continue;
#if WITH_EDITOR
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenGraduation")))
        {
            // Keep the footage free of status text and only show damage where a shot has landed.
            if(It->GetHealthFraction()<.99f)
            {
                Round(P.X-12,P.Y-9,24,5,2,Ink);
                Rect(P.X-11,P.Y-8,22*It->GetHealthFraction(),3,Red);
            }
            continue;
        }
#endif
        if(It->bDamageTarget)
        {
            if(M->IntroLeft>0)continue;
            const FString Hits=FText::AsNumber(FMath::RoundToInt64(M->RoundDamage)).ToString();
            for(const FVector2D D:{FVector2D(-1.6,0),FVector2D(1.6,0),FVector2D(0,-1.6),FVector2D(0,2.)})
                ButtonText(Hits,P.X-90+D.X,P.Y-13+D.Y,180,Ink,1.38f,true);
            ButtonText(Hits,P.X-90,P.Y-13,180,C(TEXT("ff5450")),1.38f,true);
        }
        else
        {
            const float LifeWidth=40*It->GetHealthFraction();
            Round(P.X-22,P.Y-5,44,9,4,Ink);
            Rect(P.X-20,P.Y-3,40,5,C(TEXT("4a2a2b")));
            Rect(P.X-20,P.Y-3,LifeWidth,5,It->IsFlying()?Sky:Red);
            Rect(P.X-20,P.Y-3,LifeWidth,1,Cream.CopyWithNewOpacity(.5f));
        }
        const bool Frozen=It->Stunned(),Slow=!Frozen && It->Chilled();
        const int Count=int(Frozen||Slow)+int(It->Poisoned())+int(It->Exposed())+int(It->Scorched());
        float ColX=P.X-(Count-1)*10.f;
        auto Badge=[&](int Code){StatusGlyph(Code,FVector2D(ColX,P.Y-(It->bDamageTarget?24:17)),1.f);ColX+=20;};
        if(Frozen)Badge(0);
        const auto Body=Screen(It->DisplayPoint()+FVector(0,0,42*SeedSporeBoard::PestScale));
        if(It->AreaFlash>0)
        {
            const float F=FMath::Min(1.f,It->AreaFlash*4);
            Art(TEXT("Glint"),Body.X-23,Body.Y-23,46,46,It->AreaHue.CopyWithNewOpacity(.6f*F));
            for(int J=0;J<4;++J)
            {
                const float R=PC->ReducedMotion?12.f:21-32*It->AreaFlash;
                Spark(Body+FVector2D(R*cos(J*1.57),R*sin(J*1.57)),4*F,It->AreaHue);
            }
        }
        if(Slow)
        {
            Badge(1);
            Motion(EFx::Frost,Body+FVector2D(0,7),19,LoopFX);
        }
        if(It->Exposed())Spark(Body+FVector2D(0,10),4,Orchid);
        if(It->Poisoned())
        {
            Badge(2);
            Motion(EFx::Poison,Body-FVector2D(0,6),29,LoopFX);
        }
        if(It->Exposed())Badge(3);
        if(It->Scorched())
        {
            Badge(4);
            FlameTip(Body+FVector2D(-7,4),5.4f,.13f);
            FlameTip(Body+FVector2D(6,7),4.2f,.61f);
        }
    }
