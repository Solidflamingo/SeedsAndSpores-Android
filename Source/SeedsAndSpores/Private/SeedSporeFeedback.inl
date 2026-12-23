    {
        const double ClockFX=FPlatformTime::Seconds();
        const float LeakAge=float(ClockFX-PC->LeakAt);
        const float WaveAge=float(ClockFX-PC->WaveAt);
        PC->Petals.RemoveAllSwap([ClockFX](const auto& Petal){return ClockFX-Petal.At>=.32;});
        if(!GuideOpen && !PC->ShopOpen && !PC->InventoryOpen)
        {
            if(!PC->ReducedMotion)for(const auto& Petal:PC->Petals)
            {
                const auto CenterFX=Screen(Petal.Position);
                const float U=float(ClockFX-Petal.At)/.32f;
                for(int J=0;J<5;++J)
                {
                    const float A=J*2*PI/5;
                    const float D=10*(1-U);
                    Art(J%2?TEXT("Sparkle"):TEXT("Sprig"),CenterFX.X+36*U*FMath::Cos(A)-D*.5f,CenterFX.Y+24*U*FMath::Sin(A)-U*20,D,D,Cream.CopyWithNewOpacity(1-U));
                }
            }
            if(LeakAge<.42f)
            {
                const auto Warn=Red.CopyWithNewOpacity(.7f*(1-LeakAge/.42f));
                Rect(0,0,6,H,Warn);
                Rect(W-6,0,6,H,Warn);
            }
            if(WaveAge<1.45f)
            {
                const float FadeFX=1-FMath::SmoothStep(.98f,1.45f,WaveAge);
                const float TopFX=84-(PC->ReducedMotion?0:12*FMath::Square(1-FMath::Clamp(WaveAge*5,0.f,1.f)));
                const float WidthFX=PC->WaveCaption.Len()>10?320:162;
                const float LeftFX=(W-WidthFX)*.5f;
                Round(LeftFX,TopFX,WidthFX,42,21,Ink.CopyWithNewOpacity(.94f*FadeFX));
                Txt(PC->WaveCaption,LeftFX+8,TopFX+9,WidthFX-16,Gold.CopyWithNewOpacity(FadeFX),1.18f,true);
                for(int J:{-1,1})Art(TEXT("Sparkle"),W*.5f+J*WidthFX*.5f-12,TopFX+9,24,24,Mint.CopyWithNewOpacity(FadeFX));
            }
        }
    }
