    // Map compass. The route follows detours while the checkpoint jewels stay fixed.
    const float MapX=FMath::Max(2.f,Left-(Mobile?36.f:22.f));
    const float Side=Mobile?168.f:139.f;
    const float CardShift=Mobile?FMath::Max(0.f,MapX+Side+26-Left-166):0.f;
    const float MapY=Y+91-Side,MiniLeft=MapX+10,MiniTop=MapY+10;
    const float GardenWidth=Mobile?188.f:159.f,GardenHeight=Mobile?79.f:64.f;
    const float GardenX=MapX+(Side+20-GardenWidth)*.5f,GardenY=MapY-GardenHeight-21;
    const float ShopY=GardenY-GardenHeight-11;
    Art(TEXT("Map"),MapX,MapY,Side+20,Side+20);
    Hit(-1,MapX,MapY,Side+20,Side+20);
    Art(TEXT("Bough"),MapX,MapY-15,62,31);
    Mini=FBox2D(SafeOrigin+FVector2D((MiniLeft)*S,(MiniTop)*S),SafeOrigin+FVector2D((MiniLeft+Side)*S,(MiniTop+Side)*S));
    Hit(19,MiniLeft,MiniTop,Side,Side);
    MapCenter=M->GardenBounds.GetCenter();
    MapSize=M->GardenBounds.GetSize().GetMax();
    auto MiniPos=[&](FVector V){return FVector2D(MiniLeft+Side*.5f,MiniTop+Side*.5f)+FVector2D(V.X-MapCenter.X,V.Y-MapCenter.Y)*Side/MapSize;};
    Rect(MiniLeft,MiniTop,Side,Side,C(TEXT("112e2b")));
    for(int I=1;I<5;++I)
    {
        Rect(MiniLeft+I*Side/5,MiniTop,1,Side,Dim.CopyWithNewOpacity(.09f));
        Rect(MiniLeft,MiniTop+I*Side/5,Side,1,Dim.CopyWithNewOpacity(.09f));
    }
    for(const auto& Tile:M->Rim)
    {
        auto V=MiniPos(FVector(Tile.X*SeedSporeBoard::Cell,Tile.Y*SeedSporeBoard::Cell,0));
        Rect(V.X-1,V.Y-1,2.3f,2.3f,C(TEXT("596451")));
    }
    for(int I=1;I<M->Ground.Num();++I) Line(MiniPos(M->Ground[I-1]),MiniPos(M->Ground[I]),Jade,1.55f);
    auto Dot=[&](FVector V,FLinearColor Col,float R){auto A=MiniPos(V);Rect(A.X-R,A.Y-R,2*R,2*R,Col);};
    for(const auto& P:M->GetActiveRoute()){Dot(P,Ink,3);Dot(P,Gold,1.8f);}
    Dot(M->GetActiveRoute()[0],Mint,3);
    Dot(M->GetActiveRoute().Last(),Red,3);
    for(auto R:M->Rocks) if(R.IsValid()) Dot(R->GetActorLocation(),Mint,.85f);
    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It) Dot(It->GetActorLocation(),It->IsSpore()?Orchid:Mint,1.35f);
    for(TActorIterator<ASeedSporeCreep> It(GetWorld());It;++It) Dot(It->GetActorLocation(),It->IsFlying()?Sky:Red,2);
    auto Camera=MiniPos(Gardener->GetFocus());
    float Half=Gardener->GetViewWidth()*Side*.5f/MapSize;
    auto BoxA=FVector2D(FMath::Clamp(Camera.X-Half,double(MiniLeft),double(MiniLeft+Side)),FMath::Clamp(Camera.Y-Half*.55f,double(MiniTop),double(MiniTop+Side)));
    auto BoxB=FVector2D(FMath::Clamp(Camera.X+Half,double(MiniLeft),double(MiniLeft+Side)),FMath::Clamp(Camera.Y+Half*.55f,double(MiniTop),double(MiniTop+Side)));
    if(BoxB.X>BoxA.X&&BoxB.Y>BoxA.Y)
    {
        Rect(BoxA.X,BoxA.Y,BoxB.X-BoxA.X,BoxB.Y-BoxA.Y,Cream.CopyWithNewOpacity(.14f));
        Rect(BoxA.X,BoxA.Y,BoxB.X-BoxA.X,1,Cream);Rect(BoxA.X,BoxB.Y,BoxB.X-BoxA.X,1,Cream);
        Rect(BoxA.X,BoxA.Y,1,BoxB.Y-BoxA.Y,Cream);Rect(BoxB.X,BoxA.Y,1,BoxB.Y-BoxA.Y,Cream);
    }
    Spark(MiniPos(Gardener->GetActorLocation()),3.5f,Gold);

    const bool ShowUnit=!Mobile || Selected || Stone || Enemy;
    const float Cmd=Left+901,Dock=FMath::Max(Left+137,MapX+163);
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
    auto AttackBadge=[&](FString Type,float X,float T,float Width=78.f)
    {
        if(Type.IsEmpty())return;
        Type[0]=FChar::ToUpper(Type[0]);
        const auto Hue=Type==TEXT("Magic")?Lavender:Type==TEXT("Chaos")?C(TEXT("ffab93")):
            Type==TEXT("Pierce")?Sky:Type==TEXT("Siege")?Gold:Type==TEXT("Hero")?Mint:Cream;
        MenuRound(X,T,Width,25,10,C(TEXT("2e4641")));
        Txt(Type,X+4,T+3,Width-8,Hue,1.01f,true);
    };
    if(Selected)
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
        MenuRound(X,T,366,161+Extra,19,DraftSeed?PickColor:Brass);
        MenuRound(X+2,T+2,362,157+Extra,17,Ink);
        SeedTile(Selected->GetTowerId(),X+13,T+11,58);
        const float HeaderWidth=DraftSeed?270.f:176.f;
        FString ShownName=Selected->GetBotanicalDisplayName();
        if(!DraftSeed)ShownName.RemoveFromEnd(TEXT(" Seed"));
        Txt(ShownName,X+82,T+11,HeaderWidth,Gold,1.26f);
        Txt(Stats.Target,X+82,T+40,Stats.Type.IsEmpty()?264.f:168.f,(!Stats.Type.IsEmpty() && !Stats.Target.Contains(IsAir?TEXT("air"):TEXT("ground")))?Red:Sky,1.03f);
        const auto* WaveUnit=M->DisplayWaveUnit();
        if(!Stats.Type.IsEmpty() && WaveUnit && M->GetReferenceData())
        {
            const FSeedSporeBugStats Bug(*WaveUnit);
            float Mult=1;
            M->GetReferenceData()->TryGetDamageMultiplier(Stats.Type.ToLower(),Bug.ArmorType,Mult);
            const bool CanHit=Stats.Target.Contains(IsAir?TEXT("air"):TEXT("ground"));
            const int Bonus=FMath::RoundToInt((Mult-1)*100);
            const FString Badge=CanHit && Bonus?FString::Printf(TEXT("%s %+d%%"),*Stats.Type,Bonus):Stats.Type;
            MenuRound(X+255,T+38,102,25,10,C(TEXT("2e4641")));
            Txt(Badge,X+258,T+41,96,CanHit && Bonus?(Bonus>0?Mint:Red):Cream,1.f,true);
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
    else if(Mobile && ShowUnit)
    {
        const float X=Left+167+CardShift;
        Frame(X,Y+2,302,102,Ink,Brass);
        Hit(-1,X,Y+2,302,102);
            if(Enemy)Art(TEXT("Bug"),X+14,Y+25,55,55);else HedgeIcon(X+14,Y+25,55);
            Txt(Enemy?(Enemy->IsFlying()?TEXT("Flying enemy"):TEXT("Ground enemy")):TEXT("Maze hedge"),X+83,Y+18,212,Gold,1.2f);
            Txt(Enemy?FString::Printf(TEXT("%d HP    %g armor"),FMath::CeilToInt(Enemy->GetCurrentHealth()),Enemy->GetArmor()):FString(TEXT("Blocks ground enemies")),X+83,Y+46,212,Cream);
            Txt(Enemy?FString::Printf(TEXT("%dg reward    Costs %d lives"),Enemy->GetGoldReward(),Enemy->GetLeakPoints()):FString(TEXT("Remove to open this tile")),X+83,Y+72,212,Mint,.98f);
    }
    else if(ShowUnit)
    {
    Art(TEXT("Dock"),Dock+29,Y+5,369,101);
    Hit(-1,Dock+29,Y+5,369,101);
    Art(TEXT("Medal"),Dock,Y-2,108,108);
    if(Enemy) Art(TEXT("Bug"),Dock+20,Y+16,70,70);
    else if(Stone) HedgeIcon(Dock+24,Y+23,60);
    else Icon(Selected,Dock+10,Y+8,88);
    Hit(5,Dock,Y-2,108,108);
    const float Card=Dock+115;
    if(Enemy)
    {
        Txt(Enemy->IsFlying()?TEXT("Flying enemy"):TEXT("Ground enemy"),Card,Y+14,252,Gold,1.24f);
        Txt(FString::Printf(TEXT("%d HP     %g armor     %s"),FMath::CeilToInt(Enemy->GetCurrentHealth()),Enemy->GetArmor(),*Enemy->GetArmorType()),Card,Y+41,256,Cream);
        Rect(Card,Y+65,249,5,Ink);Rect(Card,Y+65,249*Enemy->GetHealthFraction(),5,Mint);
        Txt(FString::Printf(TEXT("%dg reward    Costs %d lives"),Enemy->GetGoldReward(),Enemy->GetLeakPoints()),Card,Y+75,252,Gold,.91f);
    }
    else if(Stone)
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
