    // Fade the controls as one layer. Roots, petals and lettering remain at full
    // opacity, and the user's normal camera is restored independently of the HUD.
    const bool Forging=PC->Fusing();
    const float DeckAlpha=Forging?1.f-FMath::SmoothStep(0.f,.20f,PC->FusionTime):
        PC->ReturnTime>=0.f?FMath::SmoothStep(0.f,.36f,PC->ReturnTime):1.f;
    if(Forging && DeckAlpha<=0.f)
    {
        const auto Center=Screen(PC->RewardSite);
        const float CellPx=FVector2D::Distance(Center,Screen(PC->RewardSite+FVector(SeedSporeBoard::Cell,0,0)));
        const float Age=PC->RevealTime;
        const float Spread=FMath::Min(.96f*H,CellPx*2.f);
        if(Age<0.f)
        {
            for(int I=1;I<PC->FusionSeeds.Num();++I)
            {
                auto* Seed=PC->FusionSeeds[I].Get();
                const float Lift=PC->FusionTime-(I-1)*.88f-.18f;
                if(!Seed || Lift<0.f || Lift>.69f)continue;
                const auto Root=Screen(Seed->GetActorLocation());
                Motion(EFx::Roots,Root,CellPx*1.22f,Lift/.69f,FLinearColor::White.CopyWithNewOpacity(.68f));
                Motion(EFx::Leaves,Root-FVector2D(0,Lift*CellPx*.64f),CellPx*1.42f,Lift/.69f);
            }
            const float Pull=PC->FusionTime-.88f*(PC->FusionSeeds.Num()-1)+.15f;
            if(Pull>0.f)
            {
                Motion(EFx::Wreath,Center,Spread,Pull/.72f);
                Motion(EFx::Vines,Center,Spread*.88f,Pull/.72f);
            }
        }
        else
        {
            const FVector2D Burst=Center-FVector2D(0,CellPx*.23f);
            const auto Honey=C(TEXT("ffdc82"));
            if(Age<.52f)Art(TEXT("Glint"),Burst.X-Spread*.54f,Burst.Y-Spread*.31f,Spread*1.08f,Spread*.62f,
                Honey.CopyWithNewOpacity(.80f*(1.f-Age/.52f)));
            if(Age<.54f)Motion(EFx::Growth,Center+FVector2D(0,CellPx*.18f),Spread*.66f,Age/.54f,
                FLinearColor::White.CopyWithNewOpacity(.8f*(1.f-FMath::SmoothStep(.15f,.46f,Age))));
            if(Age<1.24f)Motion(EFx::Luck,Burst,Spread*1.40f,Age/1.24f,FLinearColor::White.CopyWithNewOpacity(.82f));
            if(Age>.18f)
            {
                const float Pop=FMath::SmoothStep(.18f,.40f,Age)+.12f*FMath::Sin(PI*FMath::Clamp((Age-.31f)/.26f,0.f,1.f));
                const float Fade=FMath::SmoothStep(.18f,.29f,Age)*(1.f-FMath::SmoothStep(1.12f,1.50f,Age));
                const float Size=3.18f*Pop,Span=W*.74f*Pop;
                const float At=H*.147f-9*Size+14*(1-Pop)-5.f*Age;
                auto Title=[&](float X,float T,FLinearColor Color)
                {
                    ButtonText(PC->RewardName,(W-Span)*.5f+X,At+T,Span,Color.CopyWithNewOpacity(Fade),Size,true);
                };
                // Cooper Black word sprites use the same cut as Lucky. Outline
                // follows the glyphs, leaving the board visible between letters.
                for(int I=0;I<8;++I)Title(3.8f*cos(I*PI/4),3.8f*sin(I*PI/4)+2.f,Ink);
                Title(0,3,C(TEXT("994621")));
                Title(0,0,Honey);
            }
        }
        return;
    }
    TGuardValue<float> FadeControls(Canvas->Canvas->AlphaModulate,Canvas->Canvas->AlphaModulate*DeckAlpha);
