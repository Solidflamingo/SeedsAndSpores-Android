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
                if(!PC->ReducedMotion && LuckAge<1.067f)Motion(EFx::Luck,Mid,598,LuckAge*.9375f);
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
                Motion(EFx::Scatter,CenterFX,98,U);
            }
            for(const auto& Bud:M->HedgeBuds)
            {
                const float U=FMath::Clamp(float(Now-Bud.Start)/.64f,0.f,1.f);
                if(U<=0 || U>=1) continue;
                const float FadeBud=1-FMath::SmoothStep(.43f,1.f,U);
                const auto Anchor=Screen(Bud.Site);
                const float Span=1.39f*(Screen(Bud.Site+FVector(SeedSporeBoard::Cell,0,0))-Anchor).Size();
                Motion(EFx::Vines,Anchor-FVector2D(0,Span*.22f),Span,U,FLinearColor::White.CopyWithNewOpacity(FadeBud));
            }
            const float RewardAge=float(ClockFX-PC->RewardAt);
            const bool Special=PC->SpecialBloom;
            const float DurationFX=Special?1.85f:1.25f;
            if(RewardAge<DurationFX)
            {
                const auto P=Screen(PC->RewardSite);
                const auto Hue=PC->FiveSeedBloom?Violet:Gold;
                const float DelayFX=Special && !PC->ReducedMotion?.39f:0.f;
                const float U=FMath::Clamp((RewardAge-DelayFX)/.97f,0.f,1.f);
                const float Fade=1-FMath::SmoothStep(DurationFX-.32f,DurationFX,RewardAge);
                if(!PC->ReducedMotion && U<1)
                {
                    if(!Special)
                    {
                        if(U<.55f)Motion(EFx::Scatter,P-FVector2D(0,32+65*U),202,U*1.82f);
                        Art(TEXT("Glint"),P.X-90,P.Y-138,180,180,Gold.CopyWithNewOpacity(.74f*(1-U)));
                    }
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
                        const float Size=(Special?175:115)*(1-U);
                        Art(TEXT("Glint"),P.X-Size*.5f,P.Y-Size*.5f-34,Size,Size,Hue.CopyWithNewOpacity(1-U));
                        if(Special)Motion(EFx::Luck,P-FVector2D(0,48+28*U),330,U);
                        else Motion(EFx::Wreath,P-FVector2D(0,52),184,U);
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
                for(int J:{-1,1})Motion(EFx::Leaves,{W*.5f+J*WidthFX*.5f,TopFX+21},32,LoopFX,FLinearColor::White.CopyWithNewOpacity(FadeFX));

            }
        }
    }
