    {
        const double ClockFX=FPlatformTime::Seconds();
        const float LeakAge=float(ClockFX-PC->LeakAt);
        const float WaveAge=float(ClockFX-PC->WaveAt);
        PC->Petals.RemoveAllSwap([ClockFX](const auto& Petal){return ClockFX-Petal.At>=.32;});
        // Screen-space separation keeps a splash kill legible even when zoomed out.
        PC->GoldFloats.RemoveAll([ClockFX](const auto& F){return ClockFX-F.At>=.70;});
        TArray<FVector2D,TInlineAllocator<24>> Paid;
        for (const auto& F:PC->GoldFloats)
        {
            const float U=FMath::Clamp(float((ClockFX-F.At)/.70),0.f,1.f);
            auto At=Screen(F.Position);
            if(At.X<-40 || At.X>W+40 || At.Y<0 || At.Y>H+80)continue;
            // Leave room for the wave HUD when a bug dies close to the top.
            At.Y=FMath::Max(At.Y-36.,114.)-(PC->ReducedMotion?0:49*U*(1.6f-.6f*U));
            auto Clear=[&](const FVector2D& P){
                return !Paid.ContainsByPredicate([&](const FVector2D& B){
                    return FMath::Abs(P.X-B.X)<53 && FMath::Abs(P.Y-B.Y)<21;
                });
            };
            const auto Origin=At;
            for(int Slot=1;Slot<=11 && !Clear(At);++Slot)
            {
                const int Row=Slot/3;
                At=Origin+FVector2D((Slot%3==1?54:Slot%3==2?-54:0),Row*(Origin.Y<145?23:-23));
            }
            Paid.Add(At);
            const float Alpha=1-FMath::SmoothStep(.46f,1.f,U);
            const float Size=1.29f+(PC->ReducedMotion?0:.21f*(1-FMath::SmoothStep(0.f,.26f,U)));
            const auto GoldLabel=FString::Printf(TEXT("+%dG"),F.Gold);
            Txt(GoldLabel,At.X-34,At.Y+1.6f,68,C(TEXT("5a3008")).CopyWithNewOpacity(Alpha),Size,true);
            Txt(GoldLabel,At.X-34,At.Y,68,C(TEXT("ffdb48")).CopyWithNewOpacity(Alpha),Size,true);
        }
        auto RewardPop=[&](float AgeFX){
            if(PC->ReducedMotion)return 1.f;
            const float Progress=FMath::Clamp(AgeFX/.28f,0.f,1.f);
            return .66f+.34f*FMath::SmoothStep(0.f,.48f,Progress)+.12f*FMath::Sin(PI*Progress);
        };
        auto Word=[&](FString Name,FVector2D Center,float Width,float Alpha,float LetterHeight=0.f)
        {
            const bool WaveWord=Name.StartsWith(TEXT("Wave")) || Name.StartsWith(TEXT("Test"));
            const FString Key=TEXT("Reward_")+Name;
            if(WaveWord && !Icons.Contains(Key))
                for(auto It=Icons.CreateIterator();It;++It)
                    if(It.Key().StartsWith(TEXT("Reward_Wave")) || It.Key().StartsWith(TEXT("Reward_Test")))It.RemoveCurrent();
            if(!Icons.Contains(Key))
            {
                TArray<uint8> Bytes;
                if(FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Data")/(Name+TEXT(".png")))))
                    Icons.Add(Key,FImageUtils::ImportBufferAsTexture2D(Bytes));
            }
            if(auto* Tex=Icons.FindRef(Key).Get())
            {
                if(LetterHeight>0)Width=LetterHeight*Tex->GetSizeX()/Tex->GetSizeY();
                if(WaveWord)Width=FMath::Min(Width,88.f*Tex->GetSizeX()/Tex->GetSizeY());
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
            if(!M->Draft.IsEmpty() && M->Draft.Last().IsValid())
            {
                const int Grade=M->Draft.Last()->GrowthTier();
                const float Age=Now-PC->SproutAt;
                const float Duration=.62f+.13f*Grade;
                if(Grade>=0 && Grade<=5 && Age>=0 && Age<Duration)
                {
                    // Size by letter height. Uncommon has twice as many letters as Rare.
                    static const TCHAR* const Ranks[]={TEXT("Common"),TEXT("Uncommon"),TEXT("Rare"),TEXT("Epic"),TEXT("Mythic"),TEXT("Ancient")};
                    const float U=Age/Duration, Fade=1-FMath::SmoothStep(.56f,1.f,U);
                    const float Height=(25+Grade*7)*RewardPop(Age);
                    const auto At=Screen(PC->SproutSite);
                    const float Lift=PC->ReducedMotion?0:U*(16+Grade*4);
                    FVector2D Spot(FMath::Clamp(double(At.X),148.,double(W-289)),FMath::Clamp(At.Y-62-Grade*9-Lift,135.,double(Y-60)));
                    // Keep the final seed label clear of the larger Lucky wordmark.
                    if(LuckAge>=0 && LuckAge<1.48f && !LuckySeeds.IsEmpty() &&
                        FMath::Abs(Spot.X-W*.5f)<290 && FMath::Abs(Spot.Y-H*.408f)<111)
                        Spot.Y=H*.408f+112;
                    const auto Glow=SeedTints[Grade].CopyWithNewOpacity((.19f+.15f*Grade)*Fade);
                    const float Radius=77.f+Grade*18;
                    Art(TEXT("Glint"),Spot.X-Radius,Spot.Y-Radius*.51f,2*Radius,Radius*1.02f,Glow);
                    if(!PC->ReducedMotion && Grade>0)
                    {
                        const auto Tint=FLinearColor::White.CopyWithNewOpacity(Fade);
                        Motion(Grade==1?EFx::Leaves:Grade==2?EFx::Scatter:Grade==3?EFx::Growth:EFx::Wreath,Spot,87+Grade*32,U,Tint);
                        if(Grade>=4)Motion(EFx::Scatter,Spot,228+Grade*12,U,Tint);
                        if(Grade==5)Motion(EFx::OrchidBloom,Spot-FVector2D(0,16*U),204,U,Tint);
                    }
                    Word(Ranks[Grade],Spot,0.f,Fade,Height);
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
            // Reward the actual choice at its tile, leaving the maze and commands usable.
            const float KeptAge=float(ClockFX-PC->SeedRewardAt);
            if(KeptAge>=0 && KeptAge<1.4f)
            {
                const int Tier=FMath::Clamp(PC->SeedRewardRank,0,5);
                const auto Tint=SeedTints[Tier];
                const auto Base=Screen(PC->SeedRewardSite);
                const float Tile=(Screen(PC->SeedRewardSite+FVector(SeedSporeBoard::Cell,0,0))-Base).Size();
                const float Phase=KeptAge/(PC->SeedFused?1.06f:.55f+.068f*Tier);
                if(!PC->ReducedMotion && Phase<1.f)
                {
                    const float Size=Tile*((PC->SeedFused?2.32f:1.48f)+Tier*.21f);
                    const float Fade=1-FMath::SmoothStep(.64f,1.f,Phase);
                    if(PC->SeedFused || Tier>=3)
                        Motion(EFx::Wreath,Base-FVector2D(0,Tile*.31),Size*.86f,Phase,FLinearColor::White.CopyWithNewOpacity(.8f*Fade));
                    const int Bursts=PC->SeedFused?6+Tier:2+Tier;
                    for(int J=0;J<Bursts;++J)
                    {
                        const float Angle=(2.f*PI*J)/Bursts+Phase*1.12f;
                        const float Spread=Size*(.26f+.24f*Phase);
                        const auto Offset=FVector2D(FMath::Cos(Angle)*Spread,FMath::Sin(Angle)*Spread*.57f-Tile*(.14f+Phase*.97f));
                        Motion(EFx::Petal,Base+Offset,Size*.18f,Phase,Tint.CopyWithNewOpacity(Fade));
                    }
                }
                if(Tier>=2 && PC->SeedFused)
                {
                    const TCHAR* Ranks[]={TEXT("Rare"),TEXT("Epic"),TEXT("Mythic"),TEXT("Ancient")};
                    const FVector2D Spot(Base.X,FMath::Max(105.,Base.Y-Tile*1.55-(PC->ReducedMotion?0.:22.*KeptAge)));
                    Word(Ranks[Tier-2],Spot,(112+17*Tier)*RewardPop(KeptAge),1-FMath::SmoothStep(.75f,1.4f,KeptAge));
                }
            }
            const float RewardAge=float(ClockFX-PC->RewardAt);
            const bool Special=PC->SpecialBloom;
            const float DurationFX=Special?1.85f:1.48f;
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
                        Motion(EFx::Vines,StartFX-FVector2D(0,22),92,FMath::Min(1.f,RewardAge*2.1f),FLinearColor::White.CopyWithNewOpacity(1-FMath::SmoothStep(.24f,.48f,RewardAge)));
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
                        if(PC->FiveSeedBloom)Motion(EFx::Luck,P-FVector2D(0,48+28*U),330,U);
                        else if(Special)
                        {
                            Motion(EFx::Wreath,P-FVector2D(0,47),236,U);
                            if(U<.55f)Motion(EFx::Scatter,P-FVector2D(0,42),274,U*1.82f);
                        }
                        else Motion(EFx::Wreath,P-FVector2D(0,52),184,U);
                    }
                }
                if(!PC->FiveSeedBloom && RewardAge>=DelayFX)
                {
                    const float MidX=FMath::Clamp(float(P.X),180.f,W-180.f);
                    const float MidY=M->bSchool && PC->LessonBloom()?104.f:FMath::Clamp(float(P.Y)-152-(PC->ReducedMotion?0.f:16.f*U),122.f,Y-74.f);
                    const float PopFX=RewardPop(RewardAge-DelayFX);
                    if(!PC->ReducedMotion && RewardAge<.534f)
                        Motion(EFx::Scatter,{MidX,MidY},240,RewardAge*1.875f);
                    Word(Special?TEXT("Grown"):TEXT("Upgrade"),{MidX,MidY},(Special?230:211)*PopFX,Fade);
                    MenuRound(MidX-149,MidY+32,298,47,19,Ink.CopyWithNewOpacity(.95f*Fade));
                    if(Fade>.25f)Portrait(PC->RewardId,MidX-142,MidY+33,44);
                    Txt(PC->RewardName,MidX-95,MidY+43,231,Cream.CopyWithNewOpacity(Fade),1.17f,true);
                }
                else if(RewardAge>=DelayFX)
                {
                    const float L=FMath::Clamp(float(P.X)-136,18.f,W-398.f);
                    const float TopFX=M->bSchool && PC->LessonBloom()?93.f:FMath::Clamp(float(P.Y)-190,138.f,Y-82.f);
                    MenuRound(L,TopFX,272,61,18,Hue.CopyWithNewOpacity(Fade));
                    MenuRound(L+2,TopFX+2,268,57,16,Ink.CopyWithNewOpacity(Fade));
                    if(Fade>.25f)Portrait(PC->RewardId,L+7,TopFX+5,51);
                    Word(TEXT("Bloom"),{L+161,TopFX+17},126*RewardPop(RewardAge-DelayFX),Fade);
                    Txt(PC->RewardName,L+63,TopFX+28,197,Cream.CopyWithNewOpacity(Fade),1.19f);
                }
            }
            if(LeakAge<.42f)
            {
                const auto Warn=Red.CopyWithNewOpacity(.7f*(1-LeakAge/.42f));
                Rect(0,0,6,H,Warn);
                Rect(W-6,0,6,H,Warn);
            }
            if(M->IntroLeft>(M->IsTestWave()?M->BossShot:0.f) && !M->InBuildPhase() && !M->IsGameOver())
            {
                const float LeftFX=M->IntroLeft-(M->IsTestWave()?M->BossShot:0.f);
                const float AgeFX=(M->IsTestWave()?M->BossCard:M->IntroSeconds)-LeftFX;
                const float FadeFX=FMath::SmoothStep(0.f,.15f,AgeFX)*FMath::SmoothStep(0.f,M->IsTestWave()?.65f:.5f,LeftFX);
                const float MidX=W*.5f,MidY=H*.445f;
                const int N=M->GetCurrentWave();
                const bool Test=M->IsTestWave();
                const FString LabelFX=Test?(N==14 || N==28 || N==42?FString::Printf(TEXT("Test%d"),N):FString(TEXT("TestBug"))):
                    N<=42?FString::Printf(TEXT("Wave%d"),N):FString(TEXT("WaveBugs"));
                const auto Accent=Test?Lavender:Gold;
                MenuRound(MidX-321,MidY-90,642,Test?231:190,42,Ink.CopyWithNewOpacity(.92f*FadeFX));
                Txt(Test?FString(TEXT("Boss Test")):FString::Printf(TEXT("Wave %d"),N),MidX-137,MidY-80,274,Accent.CopyWithNewOpacity(FadeFX),1.55f,true);
                if(!PC->ReducedMotion && AgeFX<.533f)
                    Motion(EFx::Scatter,{MidX,MidY},446,AgeFX*1.875f,FLinearColor::White.CopyWithNewOpacity(.72f*FadeFX));
                if(LabelFX!=TEXT("TestBug"))Word(LabelFX,{MidX,MidY},483*RewardPop(AgeFX),FadeFX);
                else Txt(TEXT("Bonus boss!"),MidX-240,MidY-19,480,Gold.CopyWithNewOpacity(FadeFX),2.f,true);
                if(Test)Txt(TEXT("You can't kill this boss, but you won't lose any lives."),MidX-304,MidY+89,608,Mint.CopyWithNewOpacity(FadeFX),1.19f,true);
                Txt(M->IntroTip,MidX-300,MidY+52,600,Cream.CopyWithNewOpacity(FadeFX),1.21f,true);
                for(int Sign:{-1,1})Motion(EFx::Leaves,{MidX+Sign*281,MidY},50,LoopFX,FLinearColor::White.CopyWithNewOpacity(FadeFX));
#if WITH_EDITOR
                if(FParse::Param(FCommandLine::Get(),TEXT("GardenIntroCheck")))
                {
                    static int Captured=0;
                    if(Captured!=N && AgeFX>.8f)
                    {
                        Captured=N;
                        UE_LOG(LogTemp,Display,TEXT("Wave intro %d active=%d %s"),N,M->GetActiveCreepCount(),*M->IntroTip);
                        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/FieldGuide/Intro%d.png"),N)),true,false);
                    }
                }
#endif
            }
            else if(WaveAge<1.45f && !M->bSchool && !PC->IsBuilding())
            {
                const float FadeFX=1-FMath::SmoothStep(.98f,1.45f,WaveAge);
                const float TopFX=84-(PC->ReducedMotion?0:12*FMath::Square(1-FMath::Clamp(WaveAge*5,0.f,1.f)));
                const float WidthFX=PC->WaveCaption.Len()>10?320:162;
                const float LeftFX=(W-WidthFX)*.5f;
                Round(LeftFX,TopFX,WidthFX,42,21,Ink.CopyWithNewOpacity(.94f*FadeFX));
                FString WaveText,BonusText;
                if(PC->WaveCaption.Split(TEXT(" clear   "),&WaveText,&BonusText))
                {
                    const bool Milestone=PC->CleanWaves>0 && PC->CleanWaves%3==0;
                    const FVector2D CaptionAt(LeftFX+107,TopFX+21);
                    if(Milestone && !PC->ReducedMotion && WaveAge<.534f)
                        Motion(EFx::Scatter,CaptionAt,192,WaveAge*1.875f);
                    Word(Milestone?TEXT("Streak"):TEXT("Clear"),CaptionAt,136*RewardPop(WaveAge),FadeFX);
                    if(Milestone)
                    {
                        MenuRound(W*.5f-111,TopFX+46,222,32,13,Ink.CopyWithNewOpacity(.92f*FadeFX));
                        Txt(FString::Printf(TEXT("%d waves without a leak"),PC->CleanWaves),W*.5f-108,TopFX+51,216,Mint.CopyWithNewOpacity(FadeFX),1.f,true);
                    }
                    Txt(BonusText,LeftFX+183,TopFX+9,111,Gold.CopyWithNewOpacity(FadeFX),1.18f,true);
                }
                else Txt(PC->WaveCaption,LeftFX+8,TopFX+9,WidthFX-16,Gold.CopyWithNewOpacity(FadeFX),1.18f,true);
                for(int J:{-1,1})Motion(EFx::Leaves,{W*.5f+J*WidthFX*.5f,TopFX+21},32,LoopFX,FLinearColor::White.CopyWithNewOpacity(FadeFX));

            }
        }
    }
