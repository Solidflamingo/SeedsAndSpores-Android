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
            const float RewardAge=float(ClockFX-PC->RewardAt);
            const bool Special=PC->SpecialBloom;
            const float DurationFX=Special?1.85f:1.25f;
            if(RewardAge<DurationFX)
            {
                const auto P=Screen(PC->RewardSite);
                const auto Hue=Special?Gold:Mint;
                const float DelayFX=Special && !PC->ReducedMotion?.39f:0.f;
                const float U=FMath::Clamp((RewardAge-DelayFX)/.97f,0.f,1.f);
                const float Fade=1-FMath::SmoothStep(DurationFX-.32f,DurationFX,RewardAge);
                if(!PC->ReducedMotion && U<1)
                {
                    if(Special && RewardAge<.49f)for(const auto& Site:PC->BloomSources)
                    {
                        const auto StartFX=Screen(Site);
                        for(int J=0;J<6;++J)
                        {
                            const float V=FMath::SmoothStep(0.f,.39f,RewardAge-.016f*J);
                            const auto Q=StartFX+(P-StartFX)*V-FVector2D(0,74*FMath::Sin(PI*V)+24*V);
                            Spark(Q,10-J*1.5f,J?Mint:Gold);
                        }
                    }
                    if(RewardAge>=DelayFX)
                    {
                        const float Travel=1-FMath::Square(1-U);
                        const float Size=(Special?175:115)*(1-U);
                        Art(TEXT("Glint"),P.X-Size*.5f,P.Y-Size*.5f-34,Size,Size,Hue.CopyWithNewOpacity(1-U));
                        Ring(PC->RewardSite,28+(Special?115:70)*Travel,Hue.CopyWithNewOpacity(1-U),3);
                        if(Special)for(int J=0;J<24;++J)
                        {
                            const float Angle=J*PI/12+Travel*.65f;
                            const float Radius=(J%2?107:76)*Travel;
                            const auto Q=P+FVector2D(Radius*FMath::Cos(Angle),Radius*.68f*FMath::Sin(Angle)-36-54*U);
                            const float D=(J%2?25:17)*(1-U*U);
                            Art(J%2?TEXT("Petal"):TEXT("Sparkle"),Q.X-D*.5f,Q.Y-D*.5f,D,D,Cream.CopyWithNewOpacity(1-U));
                        }
                        else for(int J=0;J<3;++J)
                        {
                            const float RiseFX=FMath::Clamp((U-J*.12f)*1.32f,0.f,1.f);
                            if(RiseFX<=0)continue;
                            const auto Q=P-FVector2D(0,30+RiseFX*93);
                            for(int Sign:{-1,1})
                            {
                                Line(Q,Q+FVector2D(16*Sign,12),Hue.CopyWithNewOpacity(1-RiseFX),4);
                                Art(TEXT("Sprig"),Q.X+Sign*(22+RiseFX*24)-9,Q.Y+12,18,18,Cream.CopyWithNewOpacity(1-RiseFX));
                            }
                        }
                    }
                }
                if(RewardAge>=DelayFX)
                {
                    const float L=FMath::Clamp(float(P.X)-136,18.f,W-398.f);
                    const float TopFX=FMath::Clamp(float(P.Y)-190,138.f,Y-82.f);
                    MenuRound(L,TopFX,272,61,18,Hue.CopyWithNewOpacity(Fade));
                    MenuRound(L+2,TopFX+2,268,57,16,Ink.CopyWithNewOpacity(Fade));
                    if(Fade>.25f)Portrait(PC->RewardId,L+7,TopFX+5,51);
                    Txt(PC->FiveSeedBloom?TEXT("Perfect draw!"):Special?TEXT("Special combine"):TEXT("Upgraded"),L+63,TopFX+7,197,Hue.CopyWithNewOpacity(Fade),.98f);
                    Txt(PC->RewardName,L+63,TopFX+28,197,Cream.CopyWithNewOpacity(Fade),1.19f);
                }
            }
            if(LeakAge<.42f)
            {
                const auto Warn=Red.CopyWithNewOpacity(.7f*(1-LeakAge/.42f));
                Rect(0,0,6,H,Warn);
                Rect(W-6,0,6,H,Warn);
            }
            if(WaveAge<1.45f && !PC->IsBuilding())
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
