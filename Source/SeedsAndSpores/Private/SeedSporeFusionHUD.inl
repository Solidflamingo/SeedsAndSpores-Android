    const bool Forging=PC->Fusing();
    const float DeckAlpha=Forging?1.f-FMath::SmoothStep(0.f,.22f,PC->FusionTime):
        PC->ReturnTime>=0.f?FMath::SmoothStep(0.f,.36f,PC->ReturnTime):1.f;
    if(Forging && DeckAlpha<=0.f)
    {
        // The keeper, roots, soil and emerging crown are all in the world.
        // Only the wordmark is screen space. Reserve a clear baseline below the bed.
        const float Age=PC->RevealTime;
        const int Strength=FMath::Clamp(PC->FusionPower,0,5);
        const bool Water=PC->WaterBranch!=INDEX_NONE;
        const FLinearColor Colors[]={Cream,Mint,C(TEXT("ffda56")),C(TEXT("dc9aff")),C(TEXT("ff852b")),C(TEXT("ff424c"))};
        const auto GoldFX=Water?C(TEXT("abff84")):Colors[Strength];
        if(Age>=0 && Age<1.76f)
        {
            const auto Site=Screen(PC->RewardSite);
            const float Kick=FMath::SmoothStep(.04f,.32f,Age)*(1-FMath::SmoothStep(.39f,1.28f,Age));
            const float Span=H*(.24f+.065f*Strength+.17f*Kick);
            Art(TEXT("Glint"),Site.X-Span,Site.Y-1.13f*Span,2*Span,2*Span,GoldFX.CopyWithNewOpacity(Kick*(.29f+.08f*Strength)));
            if(Water || Strength>=3)
            {
                // Keep the plant visible through the world-space vines.
                if(Age>.39f && Age<1.58f)Motion(EFx::Scatter,Site-FVector2D(0,H*.12),H*(.54f+.084f*Strength),(Age-.39f)/1.19f);
            }
        }
        const float Hold=PC->NameHold();
        if(Age>.54f && Age<2.42f+Hold)
        {
            const float In=FMath::SmoothStep(.54f,.84f,Age);
            const float Punch=.14f*FMath::Sin(PI*FMath::Clamp((Age-.74f)/.32f,0.f,1.f));
            const float Fade=FMath::SmoothStep(.54f,.70f,Age)*(1.f-FMath::SmoothStep(1.92f+Hold,2.42f+Hold,Age));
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
            if(PC->FusionRecipe==INDEX_NONE && !Water && Strength<3)
            {
                Title(0,4,C(TEXT("994621")));
                Title(0,0,C(TEXT("ffe08c")));
            }
            else
            {
                // Recipe strength uses the same visual progression as the crown models.
                const int Stage=FMath::Clamp(PC->FusionStrength,0,4);
                const float Power=.25f*Stage;
                const FLinearColor Jewel[]={C(TEXT("ffcf53")),C(TEXT("7affaa")),C(TEXT("60eaff")),
                    C(TEXT("d49aff")),C(TEXT("ff823e"))};
                const FLinearColor Hue=PC->FusionRecipe==INDEX_NONE?GoldFX:Jewel[Stage];
                if(Strength>=3)
                {
                    for(int Side:{-1,1})
                    {
                        const float U=FMath::Clamp((Age-.70f)/1.46f,0.f,1.f);
                        const float Radius=H*(.095f+.02f*Strength);
                        const FVector2D End(W*.5+Side*FMath::Min(W*.34f,H*.57f)*FMath::SmoothStep(0.f,.54f,U),At+Size*8);
                        if(U>0 && U<1)Motion(EFx::OrchidBloom,End,Radius,U,Hue.CopyWithNewOpacity(Fade));
                    }
                }
                const float Sweep=(Age-.82f)/.87f;
                const float Pass=Stage>=4 && Age>1.69f?(Age-1.71f)/.55f:Sweep;
                Title(0,4,Hue*.38f);
                Title(0,2,Hue);
                ButtonText(PC->RewardName,Left,At,Span,
                    FMath::Lerp(Hue,Cream,.24f).CopyWithNewOpacity(Fade),Size,true,Pass,Power);
            }
        }
        return;
    }
    TGuardValue<float> FadeControls(Canvas->Canvas->AlphaModulate,Canvas->Canvas->AlphaModulate*DeckAlpha);
