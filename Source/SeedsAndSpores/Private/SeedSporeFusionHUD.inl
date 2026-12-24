    const bool Forging=PC->Fusing();
    const float DeckAlpha=Forging?1.f-FMath::SmoothStep(0.f,.22f,PC->FusionTime):
        PC->ReturnTime>=0.f?FMath::SmoothStep(0.f,.36f,PC->ReturnTime):1.f;
    if(Forging && DeckAlpha<=0.f)
    {
        // The keeper, roots, soil and emerging crown are all in the world.
        // Only the wordmark is screen space. Reserve a clear baseline below the bed.
        const float Age=PC->RevealTime;
        if(Age>.54f && Age<2.42f)
        {
            const float In=FMath::SmoothStep(.54f,.84f,Age);
            const float Punch=.14f*FMath::Sin(PI*FMath::Clamp((Age-.74f)/.32f,0.f,1.f));
            const float Fade=FMath::SmoothStep(.54f,.70f,Age)*(1.f-FMath::SmoothStep(1.92f,2.42f,Age));
            const float Wiggle=FMath::Exp(-3.5f*FMath::Max(0.f,Age-.80f))*In;
            const float Pop=.46f+.54f*In+Punch;
            const float Size=3.60f*Pop,Span=W*.82f*Pop;
            const float Left=(W-Span)*.5f+10*Wiggle*FMath::Sin((Age-.77f)*29);
            const float At=H*.866f-9*Size+21*(1-In)+5*Wiggle*FMath::Sin((Age-.74f)*23)-13*(1-Fade);
            auto Title=[&](float X,float T,FLinearColor Color)
            {
                ButtonText(PC->RewardName,Left+X,At+T,Span,Color.CopyWithNewOpacity(Fade),Size,true);
            };
            for(int I=0;I<10;++I)Title(4.8f*cos(I*PI/5),4.8f*sin(I*PI/5)+2.f,Ink);
            Title(0,4,C(TEXT("994621")));
            Title(0,0,C(TEXT("ffe08c")));
        }
        return;
    }
    TGuardValue<float> FadeControls(Canvas->Canvas->AlphaModulate,Canvas->Canvas->AlphaModulate*DeckAlpha);
