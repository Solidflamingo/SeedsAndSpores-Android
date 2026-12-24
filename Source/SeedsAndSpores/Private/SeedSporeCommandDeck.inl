    // Reserve only the two garden controls. All of the ground above them can be panned.
    const float GardenWidth=Mobile?181.f:152.f,GardenHeight=Mobile?73.f:61.f;
    const float GardenX=FMath::Max(9.f,Left-(Mobile?36.f:22.f)),GardenY=H-GardenHeight-14;
    const float ShopY=GardenY-GardenHeight-10;
    const float CardShift=FMath::Max(0.f,GardenX+GardenWidth+12-Left-166);
    VisibleEffects.Reset();
    const bool ShowUnit=!Mobile || Selected || Stone || Enemy;
    const float Cmd=Left+901,Dock=FMath::Max(Left+137,GardenX+GardenWidth+9);
    const auto Stats=Selected?Selected->CombatStats():ASeedSporeTower::FStats();
    auto EffectLines=[](const FString& Details,int Limit)
    {
        TArray<FString> Parts,Lines;
        Details.ParseIntoArray(Parts,TEXT("    "),true);
        for(const FString& Part:Parts)
        {
            if(Lines.IsEmpty() || Lines.Last().Len()+Part.Len()+3>Limit)Lines.Add(Part);
            else Lines.Last()+=TEXT("   ")+Part;
        }
        return Lines;
    };
    auto PlantProgress=[&](const ASeedSporeTower* Unit,float L,float Top,float Width){
        const int Level=Unit->PlantLevel();
        const bool Full=Level==ASeedSporeTower::MaxPlantLevel;
        MenuRound(L,Top,Width,48,13,C(TEXT("203d36")));
        Txt(FString::Printf(TEXT("Level %d"),Level),L+3,Top+2,Width-6,Gold,1.f,true);
        const FString XP=Full?TEXT("Max level"):FString::Printf(TEXT("%d of %d XP"),Unit->GetKills(),Level*ASeedSporeTower::XPPerLevel);
        Txt(XP,L+3,Top+24,Width-6,Mint,.88f,true);
    };
    struct FCombatLabel { const TCHAR* Key; const TCHAR* Label; };
    static constexpr FCombatLabel Attacks[]={
        {TEXT("normal"),TEXT("Strike")},{TEXT("pierce"),TEXT("Thorn")},{TEXT("magic"),TEXT("Pollen")},
        {TEXT("siege"),TEXT("Crush")},{TEXT("chaos"),TEXT("Wild")},{TEXT("hero"),TEXT("Snap")},{TEXT("spells"),TEXT("Bloom")}
    };
    static constexpr FCombatLabel Defences[]={
        {TEXT("none"),TEXT("Soft")},{TEXT("small"),TEXT("Light")},{TEXT("medium"),TEXT("Hide")},
        {TEXT("large"),TEXT("Heavy")},{TEXT("fort"),TEXT("Shell")},{TEXT("normal"),TEXT("Bark")},
        {TEXT("hero"),TEXT("Royal")},{TEXT("divine"),TEXT("Primal")}
    };
    auto CombatLabel=[](const FString& Key,const auto& Entries)->FString{
        for(const auto& Entry:Entries)if(Key.Equals(Entry.Key,ESearchCase::IgnoreCase))return Entry.Label;
        return Key;
    };
    auto AttackBadge=[&](FString Type,float X,float T,float Width=78.f)
    {
        if(Type.IsEmpty())return;
        Type[0]=FChar::ToUpper(Type[0]);
        const auto Hue=Type==TEXT("Magic")?Lavender:Type==TEXT("Chaos")?C(TEXT("ffab93")):
            Type==TEXT("Pierce")?Sky:Type==TEXT("Siege")?Gold:Type==TEXT("Hero")?Mint:Cream;
        MenuRound(X,T,Width,25,10,C(TEXT("2e4641")));
        Txt(CombatLabel(Type,Attacks),X+4,T+3,Width-8,Hue,1.01f,true);
    };
    struct FBuffChip { int Key; ASeedSporeTower* Source; FString Label,Value; FLinearColor Tint; };
    TArray<FBuffChip,TInlineAllocator<4>> Buffs;
    float ChipX=0,ChipY=0;
    if(Teaching && M->WaitingForGarden && (M->ViewedTips&24)!=24)
    {
        // The first Garden and Shop callouts occupy the plant card slot.
    }
    else if(Selected)
    {
        TArray<FString> Effects;
        Selected->TraitText().ParseIntoArray(Effects,TEXT("    "),true);
        auto Pair=[&](int I){return Effects.IsValidIndex(I+1) && Effects[I].Len()<=19 && Effects[I+1].Len()<=19;};
        int Rows=0;
        for(int I=0;I<Effects.Num();I+=Pair(I)?2:1)++Rows;
        const float Extra=(Rows-1)*30.f;
        const float X=Left+166+CardShift,T=Y-54-Extra;
        const auto PickColor=LuckySeeds.Contains(Selected)?Violet:Gold;
        if(DraftSeed)
        {
            MenuRound(X-8,T-8,382,177+Extra,26,PickColor.CopyWithNewOpacity(.22f*DrawPulse));
            MenuRound(X-4,T-4,374,169+Extra,23,PickColor.CopyWithNewOpacity(.64f*DrawPulse));
        }
        Hit(-1,X,T,366,161+Extra);
        if(!DraftSeed && Stats.Interval>0)
        {
            auto AddBuff=[&](int Key,ASeedSporeTower* Source,const TCHAR* Label,float Bonus,FLinearColor Tint){
                if(Source && Bonus>0)Buffs.Add(FBuffChip{Key,Source,Label,FString::Printf(TEXT("+%.0f%%"),100*Bonus),Tint});
            };
            AddBuff(2040,Selected,TEXT("Level damage"),Stats.Boost-Stats.DamageAura,Gold);
            AddBuff(2041,Stats.DamageSource,TEXT("Damage aura"),Stats.DamageAura,C(TEXT("ffa88b")));
            AddBuff(2042,Stats.SpeedSource,TEXT("Speed aura"),Stats.SpeedAura,Sky);
            AddBuff(2043,Selected,TEXT("Haste"),Stats.HasteLeft>0?1.f:0.f,Mint);
            ChipY=T-31;
            for(int I=0;I<Buffs.Num();++I)
            {
                const auto& Buff=Buffs[I];
                const float U=X+I*(Mobile?37.f:30.f);
                if(BuffOpen==Buff.Key)ChipX=U;
                const bool Hot=Hit(Buff.Key,U-(Mobile?5:2),ChipY-12,Mobile?37:30,43);
                const auto Hue=Hot||BuffOpen==Buff.Key?Cream:Buff.Tint;
                MenuRound(U,ChipY,26,26,5,Hue);
                MenuRound(U+1.5f,ChipY+1.5f,23,23,4,Ink);
                auto Stroke=[&](float AX,float AY,float BX,float BY,float Weight=2.4f){
                    Line(FVector2D(U+AX,ChipY+AY),FVector2D(U+BX,ChipY+BY),Hue,Weight);
                };
                if(Buff.Key==2040)
                {
                    for(float V:{7.f,14.f}){Stroke(6,V+5,13,V);Stroke(13,V,20,V+5);}
                }
                else if(Buff.Key==2041)
                {
                    Stroke(6,20,11,15);Stroke(7,12,14,19);
                    Stroke(11,15,18,8,4);Stroke(17,9,20,6,2);
                }
                else if(Buff.Key==2042)
                {
                    for(float V:{6.f,13.f}){Stroke(V,6,V+6,13);Stroke(V+6,13,V,20);}
                }
                else
                {
                    Stroke(16,5,9,14,3);Stroke(8,14,18,12,3);Stroke(17,12,10,21,3);
                }
            }
        }
        MenuRound(X,T,366,161+Extra,19,DraftSeed?PickColor:Brass);
        MenuRound(X+2,T+2,362,157+Extra,17,Ink);
        SeedTile(Selected->GetTowerId(),X+13,T+11,58);
        const float HeaderWidth=DraftSeed?270.f:176.f;
        FString ShownName=Selected->GetBotanicalDisplayName();
        if(!DraftSeed)ShownName.RemoveFromEnd(TEXT(" Seed"));
        Txt(ShownName,X+82,T+11,HeaderWidth,Gold,1.26f);
        Txt(Stats.Target,X+82,T+40,Stats.Type.IsEmpty()?264.f:168.f,(!Stats.Type.IsEmpty() && !Stats.Target.Contains(IsAir?TEXT("air"):TEXT("ground")))?Red:Sky,1.03f);
        const auto* WaveUnit=M->DisplayWaveUnit();
        if(!Stats.Type.IsEmpty() && M->GetReferenceData())
        {
            float Mult=1;
            if(WaveUnit)M->GetReferenceData()->TryGetDamageMultiplier(Stats.Type.ToLower(),FSeedSporeBugStats(*WaveUnit).ArmorType,Mult);
            const bool CanHit=Stats.Target.Contains(IsAir?TEXT("air"):TEXT("ground"));
            const int Bonus=FMath::RoundToInt((Mult-1)*100);
            const FString DamageName=CombatLabel(Stats.Type,Attacks);
            const FString Badge=CanHit && Bonus?FString::Printf(TEXT("%s %+d%%"),*DamageName,Bonus):DamageName;
            const bool HoverType=Hit(197,X+249,T+34,116,40);
            MenuRound(X+250,T+37,110,31,10,HoverType||MatchupOpen?Gold:Brass);
            MenuRound(X+252,T+39,106,27,9,C(TEXT("2e4641")));
            Txt(TEXT("i"),X+341,T+41,15,Gold,1.f,true);
            Txt(Badge,X+254,T+41,87,CanHit && Bonus?(Bonus>0?Mint:Red):Cream,1.f,true);
        }
        if(!DraftSeed){
            MenuRound(X+255,T+8,102,27,10,C(TEXT("203d36")));
            const FString Rank=Selected->PlantLevel()>=ASeedSporeTower::MaxPlantLevel?TEXT("Max level"):FString::Printf(TEXT("Lv %d   %d/%d XP"),Selected->PlantLevel(),Selected->GetKills(),Selected->PlantLevel()*ASeedSporeTower::XPPerLevel);
            Txt(Rank,X+258,T+12,96,Mint,.94f,true);
        }
        StatsLine(X+12,T+75,342,Stats,Selected->GetRange());
        int Row=0;
        for(int I=0;I<Effects.Num();++Row)
        {
            const int Count=Pair(I)?2:1;
            const float Width=Count==2?168.f:342.f;
            for(int J=0;J<Count;++J,++I)
            {
                const FString& Effect=Effects[I];
                const bool Cold=Effect.Contains(TEXT("slow")) || Effect.Contains(TEXT("frost"));
                const bool Fire=Effect.Contains(TEXT("burn")) || Effect.Contains(TEXT("fire"));
                const float U=X+12+J*174,V=T+121+Row*30;
                MenuRound(U,V,Width,26,9,Cold?C(TEXT("193e4b")):Fire?C(TEXT("543527")):C(TEXT("203e36")));
                Txt(Effect,U+5,V+2,Width-10,Cold?Sky:Fire?Gold:Mint,1.f,true);
            }
        }
        if(Selected->ManaFraction()>=0)
            Rect(X+14,T+69,56*Selected->ManaFraction(),3,Sky);
    }
    else if(Enemy)
    {
        static const TCHAR* PestTitles[]={
#include "SeedSporePestNames.inl"
        };
        const int PestPortraitId=Enemy->GetPestFaceId();
        const bool Known=PestPortraitId>0 && PestPortraitId<=int(UE_ARRAY_COUNT(PestTitles));
        const FString Title=Known?PestTitles[PestPortraitId-1]:(M->IsTestWave()?TEXT("Damage test"):TEXT("Garden pest"));
        const float X=Mobile?Left+167+CardShift:Dock;
        const float Top=Y-28;
        // Use the actual combat timers and winning aura sources. A tap snapshots details so
        // short effects can still be read while the wave continues.
        auto Effect=[&](int Group,const TCHAR* Label,TWeakObjectPtr<ASeedSporeTower> Source,FString Detail){
            const auto* Plant=Source.Get();
            VisibleEffects.Add(FEffectInfo{Group,Label,Plant?Plant->GetBotanicalDisplayName():FString(TEXT("Former plant")),Plant?Plant->GetTowerId():FString(),Detail});
        };
        for(const auto& Slow:Enemy->Slows)
            if(Slow.Key==0)Effect(0,TEXT("Immobilised"),Slow.Value.Owner,FString::Printf(TEXT("Cannot move for %.1fs"),Slow.Value.Left));
            else Effect(1,TEXT("Slow"),Slow.Value.Owner,FString::Printf(TEXT("%.0f%% slower for %.1fs"),100*(1-Slow.Key),Slow.Value.Left));
        if(Enemy->AuraSlow>0)Effect(1,TEXT("Slow aura"),Enemy->SlowEmitter,FString::Printf(TEXT("%.0f%% slower in range"),100*Enemy->AuraSlow));
        for(const auto& P:Enemy->Poisons)
            Effect(2,TEXT("Poison"),P.Source,FString::Printf(TEXT("%g damage per sec    %.1fs left"),P.Rate,P.Left));
        if(Enemy->VenomLeft>0)Effect(2,TEXT("Venom"),Enemy->VenomOwner,FString::Printf(TEXT("%g every %gs    %.1fs left"),Enemy->VenomPower,Enemy->VenomInterval,Enemy->VenomLeft));
        if(Enemy->AuraPenalty>0)Effect(3,TEXT("Armour aura"),Enemy->ArmorEmitter,FString::Printf(TEXT("%g less armour in range"),Enemy->AuraPenalty));
        if(Enemy->HitPenalty>0)Effect(3,TEXT("Armour break"),Enemy->HitOwner,FString::Printf(TEXT("%g less armour    %.1fs left"),Enemy->HitPenalty,Enemy->HitLeft));
        if(Enemy->HoldPenalty>0)Effect(3,TEXT("Hold"),Enemy->HoldOwner,FString::Printf(TEXT("%g less armour    %.1fs left"),Enemy->HoldPenalty,Enemy->HoldLeft));
        if(Enemy->FlameLeft>0)Effect(4,TEXT("Wildfire mark"),Enemy->FlameOwner,FString::Printf(TEXT("Explodes on death    %.1fs left"),Enemy->FlameLeft));
        for(const auto& E:Enemy->RecentAreas)
            Effect(E.Kind==TEXT("Burn")||E.Kind==TEXT("Wildfire")?4:5,*E.Kind.ToString(),E.Owner,FString::Printf(TEXT("Last area hit    %.1f damage"),E.Amount));
        int Slot=0;
        for(int Group=0;Group<6;++Group)
        {
            int Count=0;
            for(const auto& Item:VisibleEffects)if(Item.Group==Group)++Count;
            if(!Count)continue;
            const float U=X+Slot++*(Mobile?37:30),V=Top-32;
            const bool Hot=Hit(2050+Group,U-(Mobile?5:2),V-11,Mobile?37:30,42);
            MenuRound(U,V,26,26,5,Hot?Cream:Ink);
            StatusGlyph(Group,FVector2D(U+13,V+13),1.26f);
            if(Count>1){MenuRound(U+15,V-5,17,16,6,Ink);Txt(FString::FromInt(Count),U+15,V-5,17,Cream,.83f,true);}
        }
        Frame(X,Top,374,133,Ink,Brass);
        Hit(-1,X,Top,374,133);
        Art(Known?FString::Printf(TEXT("PestFace%02d"),PestPortraitId):FString(TEXT("Bug")),X+8,Top+18,84,84);
        Txt(Enemy->IsFlying()?TEXT("Flying"):TEXT("Ground"),X+5,Top+101,90,Sky,1.f,true);
        const float Info=X+99;
        Txt(Title,Info,Top+8,262,Gold,1.24f);
        const FString Kind=CombatLabel(Enemy->GetArmorType(),Defences);
        Txt(FString::Printf(TEXT("%s    Armour %g"),*Kind,Enemy->GetArmor()),Info,Top+36,262,Sky,1.f);
        Txt(FString::Printf(TEXT("%d of %d HP"),FMath::CeilToInt(Enemy->GetCurrentHealth()),FMath::CeilToInt(Enemy->GetMaxHealth())),Info,Top+61,262,Cream);
        Rect(Info,Top+86,259,5,Ink);
        Rect(Info,Top+86,259*Enemy->GetHealthFraction(),5,Mint);
        const int Lost=Enemy->GetLeakPoints();
        Txt(M->IsTestWave()?FString(TEXT("Damage test    No lives lost")):FString::Printf(TEXT("%dg reward    Costs %d %s"),Enemy->GetGoldReward(),Lost,Lost==1?TEXT("life"):TEXT("lives")),Info,Top+99,262,Gold,.98f);
    }
    else if(Mobile && ShowUnit)
    {
        const float X=Left+167+CardShift;
        Frame(X,Y+2,302,102,Ink,Brass);
        Hit(-1,X,Y+2,302,102);
        HedgeIcon(X+14,Y+25,55);
        Txt(TEXT("Maze hedge"),X+83,Y+18,212,Gold,1.2f);
        Txt(TEXT("Blocks ground enemies"),X+83,Y+46,212,Cream);
        Txt(TEXT("Remove to open this tile"),X+83,Y+72,212,Mint,.98f);
    }
    else if(ShowUnit)
    {
    Art(TEXT("Dock"),Dock+29,Y+5,369,101);
    Hit(-1,Dock+29,Y+5,369,101);
    Art(TEXT("Medal"),Dock,Y-2,108,108);
    if(Stone) HedgeIcon(Dock+24,Y+23,60);
    else Icon(Selected,Dock+10,Y+8,88);
    Hit(5,Dock,Y-2,108,108);
    const float Card=Dock+115;
    if(Stone)
    {
        Txt(TEXT("Maze hedge"),Card,Y+14,252,Gold,1.3f);
        Txt(TEXT("Blocks ground enemies"),Card,Y+43,258,Cream);
        Txt(Mobile?TEXT("Tap Remove to clear"):TEXT("Press X to remove"),Card,Y+69,258,Mint);
    }
    else
    {
        Txt(PC->IsBuilding()?TEXT("Plant seeds"):TEXT("Garden Keeper"),Card,Y+15,252,Gold,1.27f);
        Txt(FString::Printf(TEXT("Rarity  %d of 8      Bonus  %d of 5"),M->GetQualityLevel(),M->GetExtraChanceLevel()),Card,Y+44,258,Cream,1.f);
        Txt(PC->IsBuilding()?FString::Printf(TEXT("%d queued     Right click cancels"),PC->GetOrders().Num()):FString(TEXT("Hold left click to move")),Card,Y+70,258,Mint,.95f);
    }
    }
    if(!Mobile && !Selected && !Planting) Art(TEXT("Bough"),Cmd+297,Y-22,76,39);
