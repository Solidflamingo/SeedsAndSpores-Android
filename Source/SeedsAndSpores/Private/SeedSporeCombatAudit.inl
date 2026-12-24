    // Use isolated actors and exact roll boundaries. No random draws or timing dependencies.
    {
        int SavedGold=Gold, SavedIncome=GoldEarnedTotal;
        CurrentWaveNumber=20;
        Probe->Health=1000000;
        auto* Second=GetWorld()->SpawnActor<ASeedSporeCreep>(Site+FVector(75,0,0),FRotator::ZeroRotator);
        Second->Health=1000000;
        auto Equip=[&](const TCHAR* Key)
        {
            Model->Kills=0;
            Check(InitializeTowerFromRecord(Model,Key),Key);
            Model->EffectText.Reset();
            Model->UpdateRank();
        };
        {
            const bool PausedForPlanting=bIntermission;
            const int PriorCount=ActiveCreeps;
            bIntermission=false;
            ActiveCreeps=2;
            Equip(TEXT("e004"));
            TArray<ASeedSporeCreep*> Pair{Probe,Second};
            Model->AdvanceCombat(.01f,Pair,{});
            Check(Model->Volley.Num()==2 && Model->Pending.Num()==2,TEXT("Two distinct barrage targets"));
            Model->AnimateBotanicalAttack(.07f);
            Check(Model->Heads.Num()>=2 && !Model->Heads[0].GetLocation().Equals(Model->Heads[1].GetLocation()),TEXT("Barrage separates in flight"));
            Model->AnimateBotanicalAttack(.55f);
            Check(Model->Volley.IsEmpty() && Model->Heads.IsEmpty(),TEXT("Barrage cleanup"));
            Equip(TEXT("h005"));
            Model->BeginBotanicalAttack(Site+FVector(120,0,40));
            Model->AnimateBotanicalAttack(.08f);
            Check(!Model->Heads.IsEmpty() && Model->Fragments.IsEmpty(),TEXT("Splash pod launched"));
            Model->AnimateBotanicalAttack(.24f);
            Check(!Model->Fragments.IsEmpty() && FMath::Abs(Model->Fragments[0].GetScale3D().X*100-Model->BlastRadius()*SeedSporeBoard::ModelScale)<1.,TEXT("Splash reaches damage boundary"));
            Model->AnimateBotanicalAttack(.29f);
            bIntermission=PausedForPlanting;
            ActiveCreeps=PriorCount;
        }
        Equip(TEXT("h040"));
        const auto ColdStart=Probe->Health;
        Model->Trigger(Probe,21);
        Check(Probe->Health==ColdStart && Model->Mana==10,TEXT("Frost roll threshold"));
        Model->Trigger(Probe,20);
        Check(Model->Mana==5 && Probe->Health<ColdStart && Second->Health<1000000,TEXT("Frost radius"));
        Model->Trigger(Probe,1);
        const auto Empty=Probe->Health;
        Model->Trigger(Probe,1);
        Check(Model->Mana==0 && Probe->Health==Empty,TEXT("Frost mana gate"));
        Equip(TEXT("h02U"));
        Model->Kills=100;
        Model->UpdateRank();
        Model->Trigger(Probe,10);
        Check(Model->Arcs.Num()==2 && Model->Mana==5 && Model->Criticals[0].Scale==30,TEXT("Rank eleven lightning"));
        Equip(TEXT("h01N"));
        Model->Trigger(Probe,2);
        Check(!Probe->Stunned(),TEXT("Root miss"));
        Model->Trigger(Probe,1);
        Check(Probe->Stunned(),TEXT("Root hit"));
        Probe->UpdateEffects(1.51f);
        Check(!Probe->Stunned(),TEXT("Root duration"));
        Equip(TEXT("h035"));
        Model->Trigger(Probe,1);
        Model->Trigger(Probe,2);
        Check(Probe->Stunned() && Gold==SavedGold+10,TEXT("Bamboo gold and stun"));
        Probe->UpdateEffects(2.1f);
        Equip(TEXT("n001"));
        Model->Trigger(Probe,20);
        Check(Model->Haste==5 && Model->CombatStats().Interval==.25f,TEXT("Sundew haste"));
        Equip(TEXT("n008"));
        Model->Trigger(Probe,1);
        Check(Model->Mana==15 && Model->CombatStats().Interval==.3f,TEXT("Venom pause"));
        const auto BeforeTick=Probe->Health;
        Probe->UpdateEffects(1.9f);
        Check(Probe->Health==BeforeTick,TEXT("No early venom tick"));
        Probe->UpdateEffects(.2f);
        Check(Probe->Health<BeforeTick,TEXT("Venom tick"));
        for(int Elder=0;Elder<2;++Elder)
        {
            Equip(Elder?TEXT("n00A"):TEXT("n009"));
            const int Before=Gold;
            int Spells=0;
            Model->Kills=20;
            for(int Roll=1;Roll<=100;++Roll)
            {
                Model->Mana=Model->MaxMana;
                Model->Trigger(Probe,Roll);
                if(Model->Mana<Model->MaxMana) ++Spells;
            }
            Check(Spells==(Elder?40:25) && Gold-Before==(Elder?35:15),TEXT("All spell and gold buckets"));
        }
        Equip(TEXT("n005"));
        const auto Initial=Second->Health;
        Model->Trigger(Second,1);
        Model->Trigger(Second,1);
        Check(Second->FlameCount==2 && Second->Health<Initial,TEXT("Incineration stacks"));
        const auto PreBlast=Probe->Health;
        Second->ReceiveHit(2000000,Model);
        Check(Probe->Health<PreBlast && Model->Kills==1,TEXT("Incineration blast"));
        Equip(TEXT("n00F"));
        const auto Burn=Model->BurnPerSecond;
        Model->Kills=100;
        Model->UpdateRank();
        Check(Model->BurnPerSecond>Burn && Model->Auras[0].Damage==2,TEXT("Spore aura growth"));
        Equip(TEXT("h005"));
        const auto PreDamage=Model->DamageDealt;
        Probe->Health=3;
        Probe->ReceiveHit(200,Model);
        Check(Model->DamageDealt==PreDamage+3 && Model->Kills==1,TEXT("Overkill credit"));
        Gold=SavedGold;
        GoldEarnedTotal=SavedIncome;
        Model->Kills=0;
        CurrentWaveNumber=0;
        RoundDamage=0;
        UE_LOG(LogTemp,Display,TEXT("GardenCombat checked 200 spore rolls, mana, crowd control, poison, kills, lightning, frost, flames and damage credit"));
    }
