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
    if(PC->bRelocating || (Teaching && M->WaitingForGarden && (M->ViewedTips&24)!=24))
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
        // Match the visible stack of buttons. Keep the teaching card at its original
        // dimensions so its animated callouts and range leader still track the text.
        const bool Tour=LessonTarget==2705;
        const float RowStep=Tour?30.f:Mobile?30.f:27.f;
        const float Extra=FMath::Max(0,Rows-1)*RowStep+(!Tour && Rows?10.f:0.f);
        const float CardHeight=Tour?149.f:GardenY+GardenHeight-ShopY-4;
        float X=Left+166+CardShift,T=Tour?Y-42-Extra:ShopY+2-Extra;
        PlantCardTop=T;
        // Draw the same card at native font resolution throughout the move.
        TGuardValue<float> RestoreScale(S,S);
        if(LessonTarget==2705)
        {
            const float Progress=FMath::SmoothStep(.08f,1.f,PC->SchoolCardAge);
            const float NormalK=FMath::Lerp(1.f,FMath::Min(1.84f,FMath::Min((W-60)/450.f,(H-244)/(159.f+Extra))),Progress);
            const float Shift=FMath::SmoothStep(0.f,1.f,PC->SchoolRangeMix);
            const float K=FMath::Lerp(NormalK,FMath::Min(1.45f,W*.46f/440.f),Shift);
            X=FMath::Lerp(FMath::Lerp(X,W*.5f-220*K,Progress),W-22-440*K,Shift)/K;
            T=FMath::Lerp(T,(H-112-(149+Extra)*K)*.5f,Progress)/K;
            S*=K;
            LessonStats=FBox2D(SafeOrigin+FVector2D(X,T)*S,SafeOrigin+FVector2D(X+440,T+149+Extra)*S);
        }
        if(M->Coach==CoachStep::Stats)DimBoard();
        if(CoachDecision)
        {
            MenuRound(X-5,T-5,450,159+Extra,24,Gold.CopyWithNewOpacity(.28f+.34f*LessonPulse));
            Txt(TEXT("Seed stats"),X+9,T-34,175,Gold,1.24f);
            GuideArrow({X+187,T-10},{0,1});
        }
        const auto PickColor=SporeSeeds.Contains(Selected)?SporeTint:BloomSeeds.Contains(Selected)?OneShotPurple:
            Wanted.Contains(Selected->GetTowerId())?PinBlue:Finishers.Contains(Selected->GetTowerId())?RecipeGreen:Gold;
        if(DraftSeed)
        {
            MenuRound(X-8,T-8,456,CardHeight+16+Extra,26,PickColor.CopyWithNewOpacity(.22f*DrawPulse));
            MenuRound(X-4,T-4,448,CardHeight+8+Extra,23,PickColor.CopyWithNewOpacity(.64f*DrawPulse));
        }
        Hit(-1,X,T,440,CardHeight+Extra);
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
                const float U=X+76+I*(Mobile?37.f:30.f);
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
        const float StatsY=Tour?63.f:Mobile?66.f:59.f;
        const float StatsH=Tour?44.f:Mobile?39.f:37.f;
        Textile(-1,X-4,T-5,448,CardHeight+10+Extra);
        Blossom(X-7,T+CardHeight+Extra-15,66);
        Blossom(X+399,T-6,46,true);
        const float Strip=T+StatsY+(Rows==0 && !Tour?(Mobile?11.f:7.f):0.f);
        MenuRound(X+12,Strip,416,StatsH,9,C(TEXT("193d38")));
        const int CardFocus=LessonTarget==2705 && PC->SchoolCardAge>=1.f && !PC->SchoolClosing?PC->SchoolStatPage:0;
        if(CardFocus)
        {
            const auto& Part=CardParts[CardFocus];
            MenuRound(X+Part.X,T+Part.Y,Part.W,Part.H,9,Gold.CopyWithNewOpacity(.12f+.10f*LessonPulse));
            Rect(X+Part.X+12,T+Part.Y+Part.H-2,Part.W-24,2,Gold);
        }
        SeedTile(Selected->GetTowerId(),X+(Tour?11:-1),T+(Tour?6:-12),Tour?59:71);
        const float HeaderWidth=DraftSeed?345.f:224.f;
        FString ShownName=Selected->GetBotanicalDisplayName();
        if(!DraftSeed)ShownName.RemoveFromEnd(TEXT(" Seed"));
        Txt(ShownName,X+78,T+(Tour?6:Mobile?11:9),HeaderWidth,Gold,1.31f);
        Txt(Stats.Target,X+78,T+(Tour?33:Mobile?38:34),Stats.Type.IsEmpty()?345.f:224.f,(!Stats.Type.IsEmpty() && !Stats.Target.Contains(IsAir?TEXT("air"):TEXT("ground")))?Red:Sky,1.03f);
        if(!Stats.Type.IsEmpty() && M->GetReferenceData())
        {
            const float Tab=T+(Tour?28:Mobile?31:28);
            const bool HoverType=Hit(197,X+310,Tab,123,35);
            GroveTrim(ETrim::Tab,X+310,Tab,120,Mobile?33:29,HoverType||MatchupOpen?FLinearColor(1.45f,1.45f,1.33f,1):FLinearColor::White);
            Txt(CombatLabel(Stats.Type,Attacks),X+316,Tab+(Mobile?6:5),85,CardFocus==4?Gold:Cream,1.f,true);
            Chevron(X+411,Tab+(Mobile?17:14),Gold);
        }
        if(!DraftSeed){

            const FString Rank=Selected->PlantLevel()>=ASeedSporeTower::MaxPlantLevel?TEXT("Max level"):FString::Printf(TEXT("Lv %d   %d/%d XP"),Selected->PlantLevel(),Selected->GetKills(),Selected->PlantLevel()*ASeedSporeTower::XPPerLevel);
            Txt(Rank,X+309,T+(Tour?7:Mobile?12:10),112,CardFocus==6?Gold:Mint,.94f,true);
        }
        StatsLine(X+12,Strip+(StatsH-36)*.5f,416,Stats,Selected->GetRange());
        int Row=0;
        for(int I=0;I<Effects.Num();++Row)
        {
            const int Count=Pair(I)?2:1;
            const float Width=Count==2?205.f:416.f;
            for(int J=0;J<Count;++J,++I)
            {
                const FString& Effect=Effects[I];
                const bool Cold=Effect.Contains(TEXT("slow")) || Effect.Contains(TEXT("frost"));
                const bool Fire=Effect.Contains(TEXT("burn")) || Effect.Contains(TEXT("fire"));
                const float U=X+12+J*211,V=Tour?T+110+Row*30:Strip+StatsH+10+Row*RowStep;
                if(!Tour && Row>0 && !J)Rect(X+54,V-4,332,1,Mint.CopyWithNewOpacity(.20f));
                if(Count==2 && J==1)Rect(U-4,V+5,1,15,Brass);
                const float Pad=Row==Rows-1?(Count==2?20.f:36.f):6.f;
                Txt(Effect,U+Pad,V+2,Width-2*Pad,Cold?Sky:Fire?Gold:Mint,Tour?1.04f:.99f,true);
            }
        }
        if(Selected->ManaFraction()>=0)
            Rect(X+14,T+StatsY-3,52*Selected->ManaFraction(),3,Sky);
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
        Txt(Enemy->bDamageTarget?FString(TEXT("Unlimited HP")):FString::Printf(TEXT("%d of %d HP"),FMath::CeilToInt(Enemy->GetCurrentHealth()),FMath::CeilToInt(Enemy->GetMaxHealth())),Info,Top+61,262,Cream);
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
        Txt(PC->IsBuilding()?FString::Printf(TEXT("%d queued     Right click cancels"),PC->GetOrders().Num()):FString(TEXT("Tap open ground during waves to run")),Card,Y+70,258,Mint,.95f);
    }
    }
    if(!Mobile && !Selected && !Planting) Art(TEXT("Bough"),Cmd+297,Y-22,76,39);
