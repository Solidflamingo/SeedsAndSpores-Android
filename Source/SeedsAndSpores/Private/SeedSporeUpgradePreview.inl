    if(!PC->PendingUpgrade.IsEmpty())
    {
        const FString Product=PC->PendingUpgrade;
        const auto Choices=M->GetUpgradeTargets(PC->UpgradeSource);
        const int Index=Choices.IndexOfByKey(Product);
        ASeedSporeDefenseGameMode::FWeapon Weapon{};
        if(!Selected || PC->PendingPlant.Get()!=Selected || Selected->GetTowerId()!=PC->UpgradeSource ||
           Index==INDEX_NONE || GuideOpen || PC->InventoryOpen || PC->ShopOpen || !M->ReadWeapon(Product,Weapon))
            PC->PendingUpgrade.Reset();
        else
        {
            Buttons.Reset();
            Hit(-1,0,0,W,H);
            Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight,Ink.CopyWithNewOpacity(.79f));
            const float Height=Choices.Num()>1?496.f:426.f;
            const float X=W*.5f-307,T=(H-Height)*.5f;
            ResultPanel(X,T,614,Height,true);
            Txt(TEXT("Upgrade ")+M->GetTowerDisplayName(PC->UpgradeSource),X+22,T+15,570,Mint,1.27f,true);
            const FString Name=M->GetTowerDisplayName(Product);
            Font.TypefaceFontName=TEXT("Bree");
            Font.Size=FMath::Max(6.f,Pixel((Mobile?12.65f:11.4f)*S*1.72f));
            const float NameWidth=FMath::Min(446.f,float(Measure->Measure(Name,Font).X/S)+4);
            const float NameX=X+(614-NameWidth-102)*.5f;
            Txt(Name,NameX,T+46,NameWidth,Gold,1.72f,true);
            MenuRound(NameX+NameWidth+10,T+49,92,31,12,C(TEXT("234838")));
            Txt(FString::Printf(TEXT("Level %d"),Selected->PlantLevel()),NameX+NameWidth+12,T+52,88,Mint,1.13f,true);
            BloomPortrait(Product,X+29,T+96,149,true);
            MenuRound(X+193,T+163,396,52,11,C(TEXT("0d2627")));
            ASeedSporeTower::FStats PreviewStats{};
            const float Scale=1.f+.1f*(Selected->PlantLevel()-1);
            PreviewStats.Low=Weapon.Enabled?(Weapon.Base+(Weapon.Sides>0?Weapon.Dice:0))*Scale:0;
            PreviewStats.High=Weapon.Enabled?(Weapon.Base+Weapon.Dice*Weapon.Sides)*Scale:0;
            PreviewStats.Interval=Weapon.Enabled?Weapon.Interval:0;
            const bool Air=Weapon.Targets.Contains(TEXT("air")),Ground=Weapon.Targets.Contains(TEXT("ground"));
            const FString Target=!Weapon.Enabled?TEXT("Passive"):Air==Ground?TEXT("Attacks ground + air"):Air?TEXT("Attacks air"):TEXT("Attacks ground");
            const auto Lines=EffectLines(Describe(Product,Weapon,PreviewStats),46);
            const bool SilverLesson=M->bSchool && PC->UpgradeSource==TEXT("h01A");
            if(SilverLesson)
            {
                const auto Current=Selected->CombatStats();
                const FString OldHit=Amount(Current.Low)+TEXT("-")+Amount(Current.High);
                Txt(TEXT("Damage per hit rises from ")+OldHit+TEXT(" to ")+Amount(PreviewStats.High),X+198,T+88,386,Mint,1.11f,true);
            }
            Txt(Target,X+199,T+126,Weapon.Enabled?284:383,Sky,1.23f,true);
            if(Weapon.Enabled)AttackBadge(Weapon.Type,X+487,T+124,90);
            StatsLine(X+198,T+171,386,PreviewStats,Weapon.Range);
            const float Step=FMath::Min(27.f,98.f/FMath::Max(1,Lines.Num()));
            for(int I=0;I<Lines.Num();++I)
                Txt(Lines[I],X+20,T+298+(I-Lines.Num()*.5f)*Step,574,Cream,Step*.043f,true);
            if(Choices.Num()>1)
            {
                const float D=FMath::Min(62.f,550.f/Choices.Num());
                for(int I=0;I<Choices.Num();++I)
                {
                    const float U=X+307+(I-.5f*Choices.Num())*D;
                    const bool Hot=Hit(2100+I,U,T+344,D,58);
                    SeedTile(Choices[I],U+(D-50)*.5f,T+347,50,I!=Index && !Hot,I==Index);
                }
            }
            const int Cost=M->GetUpgradeCost(PC->UpgradeSource,Product);
            const bool Enough=M->GetGold()>=Cost;
            for(int I=0;I<2;++I)
            {
                const float U=X+24+I*288;
                const bool Hot=Hit(I?(Enough?184:-1):185,U,T+Height-81,278,62);
                const bool Bright=I?Enough:Hot;
                LeafKey(Bright?3:I?7:0,U,T+Height-81,278,62,Hot,1.f,I && Enough?FLinearColor(1.f,.81f,.48f):FLinearColor::White);
                const FString Label=I?(Enough?FString::Printf(TEXT("Confirm  %dg"),Cost):FString::Printf(TEXT("Needs %dg"),Cost)):FString(TEXT("Cancel"));
                if(SilverLesson && I && Enough)GuideArrow({U+290,T+Height-50},{-1,0});
                ButtonText(Label,U+12,T+Height-63,254,Bright?Ink:Cream,1.42f,true);
            }
            return;
        }
    }
