    {
        const double ClockFX=FPlatformTime::Seconds();
        const float LeakAge=float(ClockFX-PC->LeakAt);
        const float WaveAge=float(ClockFX-PC->WaveAt);
        PC->Petals.RemoveAllSwap([ClockFX](const auto& Petal){return ClockFX-Petal.At>=.32;});
        auto Word=[&](FString Name,FVector2D Center,float Width,float Alpha)
        {
            const FString Key=TEXT("Reward_")+Name;
            if(!Icons.Contains(Key))
            {
                TArray<uint8> Bytes;
                if(FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Data")/(Name+TEXT(".png")))))
                    Icons.Add(Key,FImageUtils::ImportBufferAsTexture2D(Bytes));
            }
            if(auto* Tex=Icons.FindRef(Key).Get())
            {
                const float Height=Width*Tex->GetSizeY()/Tex->GetSizeX();
                DrawTexture(Tex,Pixel((Center.X-Width*.5f)*S),Pixel((Center.Y-Height*.5f)*S),
                    Pixel(Width*S),Pixel(Height*S),0,0,1,1,FLinearColor::White.CopyWithNewOpacity(Alpha),BLEND_Translucent);
            }
        };
        if(!GuideOpen && !PC->ShopOpen && !PC->InventoryOpen)
        {
            const float LuckAge=Now-LuckyAt;
            if(LuckAge>=0 && LuckAge<1.48f && !LuckySeeds.IsEmpty())
            {
                const float Fade=1-FMath::SmoothStep(.87f,1.48f,LuckAge);
                const float Pop=PC->ReducedMotion?1.f:.48f+.52f*FMath::SmoothStep(0.f,.14f,LuckAge)
                    +.13f*FMath::Sin(PI*FMath::Clamp((LuckAge-.08f)/.29f,0.f,1.f));
                const FVector2D Mid(W*.5f,H*.408f-(PC->ReducedMotion?0:15*LuckAge));
                Art(TEXT("Glint"),Mid.X-230,Mid.Y-103,460,206,Violet.CopyWithNewOpacity(.86f*Fade));
                if(!PC->ReducedMotion)for(int I=0;I<18;++I)
                {
                    const float U=FMath::Clamp(LuckAge*1.08f-I%3*.045f,0.f,1.f);
                    const double A=I*PI/9+.24*U;
                    const float R=(1-FMath::Square(1-U))*(I%2?219:175);
                    const auto At=Mid+FVector2D(R*cos(A),R*.51*sin(A)+24*U*U);
                    Spark(At,(I%3?9:14)*(1-U*U),I%3?Lavender:Gold);
                }
                Word(TEXT("Lucky"),Mid,292*Pop,Fade);
#if WITH_EDITOR
                static bool CapturedLuck=false;
                if(!CapturedLuck && LuckAge>.30f && FParse::Param(FCommandLine::Get(),TEXT("GardenWallViews")))
                {
                    CapturedLuck=true;
                    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide/Luck.png")),true,false);
                }
#endif
            }
            else if(!M->Draft.IsEmpty() && M->Draft.Last().IsValid())
            {
                const int Grade=M->Draft.Last()->GrowthTier();
                const float Age=Now-PC->SproutAt;
                if(Grade>=2 && Grade<=5 && Age>=0 && Age<1.f)
                {
                    const TCHAR* Ranks[]={TEXT("Rare"),TEXT("Epic"),TEXT("Mythic"),TEXT("Ancient")};
                    const auto At=Screen(PC->SproutSite);
                    const float Lift=PC->ReducedMotion?0:Age*27;
                    Word(Ranks[Grade-2],{FMath::Clamp(double(At.X),120.,double(W-265)),FMath::Clamp(double(At.Y)-90-Lift,135.,double(Y-65))},90+13*Grade,1-FMath::SmoothStep(.56f,1.f,Age));
                }
            }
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
                const auto Hue=PC->FiveSeedBloom?Violet:Special?Gold:Mint;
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
                            Spark(Q,10-J*1.5f,J?Hue:Gold);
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
                    if(PC->FiveSeedBloom || !Special)
                        Word(PC->FiveSeedBloom?TEXT("Bloom"):TEXT("Upgrade"),{L+161,TopFX+17},PC->FiveSeedBloom?126:100,Fade);
                    else Txt(TEXT("Special combine"),L+63,TopFX+7,197,Hue.CopyWithNewOpacity(Fade),.98f);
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
                FString WaveText,BonusText;
                if(PC->WaveCaption.Split(TEXT(" clear   "),&WaveText,&BonusText))
                {
                    Word(TEXT("Clear"),{LeftFX+107,TopFX+21},136,FadeFX);
                    Txt(BonusText,LeftFX+183,TopFX+9,111,Gold.CopyWithNewOpacity(FadeFX),1.18f,true);
                }
                else Txt(PC->WaveCaption,LeftFX+8,TopFX+9,WidthFX-16,Gold.CopyWithNewOpacity(FadeFX),1.18f,true);
                for(int J:{-1,1})Art(TEXT("Sparkle"),W*.5f+J*WidthFX*.5f-12,TopFX+9,24,24,Mint.CopyWithNewOpacity(FadeFX));
            }
        }
    }
