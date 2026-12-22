    // Map compass. The route follows detours while the checkpoint jewels stay fixed.
    Art(TEXT("Map"),Left+6,Y-17,129,128);
    Hit(-1,Left+6,Y-17,129,128);
    Art(TEXT("Bough"),Left+4,Y-34,62,31);
    const float Side=109;
    Mini=FBox2D(SafeOrigin+FVector2D((Left+16)*S,(Y-7)*S),SafeOrigin+FVector2D((Left+16+Side)*S,(Y-7+Side)*S));
    Hit(19,Left+16,Y-7,Side,Side);
    MapCenter=M->GardenBounds.GetCenter();
    MapSize=M->GardenBounds.GetSize().GetMax();
    auto MiniPos=[&](FVector V){return FVector2D(Left+16+Side*.5f,Y-7+Side*.5f)+FVector2D(V.X-MapCenter.X,V.Y-MapCenter.Y)*Side/MapSize;};
    Rect(Left+16,Y-7,Side,Side,C(TEXT("112e2b")));
    for(int I=1;I<5;++I)
    {
        Rect(Left+16+I*Side/5,Y-7,1,Side,Dim.CopyWithNewOpacity(.09f));
        Rect(Left+16,Y-7+I*Side/5,Side,1,Dim.CopyWithNewOpacity(.09f));
    }
    for(const auto& Tile:M->Rim)
    {
        auto V=MiniPos(FVector(Tile.X*128,Tile.Y*128,0));
        Rect(V.X-1,V.Y-1,2.3f,2.3f,C(TEXT("596451")));
    }
    for(int I=1;I<M->Ground.Num();++I) Line(MiniPos(M->Ground[I-1]),MiniPos(M->Ground[I]),Jade,1.55f);
    auto Dot=[&](FVector V,FLinearColor Col,float R){auto A=MiniPos(V);Rect(A.X-R,A.Y-R,2*R,2*R,Col);};
    for(const auto& P:M->GetActiveRoute()){Dot(P,Ink,3);Dot(P,Gold,1.8f);}
    Dot(M->GetActiveRoute()[0],Mint,3);
    Dot(M->GetActiveRoute().Last(),Red,3);
    for(auto R:M->Rocks) if(R.IsValid()) Dot(R->GetActorLocation(),Brass,.85f);
    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It) Dot(It->GetActorLocation(),It->IsSpore()?Orchid:Mint,1.35f);
    for(TActorIterator<ASeedSporeCreep> It(GetWorld());It;++It) Dot(It->GetActorLocation(),It->IsFlying()?Sky:Red,2);
    auto Camera=MiniPos(Gardener->GetFocus());
    float Half=Gardener->GetViewWidth()*Side*.5f/MapSize;
    auto BoxA=FVector2D(FMath::Clamp(Camera.X-Half,Left+16.,Left+125.),FMath::Clamp(Camera.Y-Half*.55f,Y-7.,Y+102.));
    auto BoxB=FVector2D(FMath::Clamp(Camera.X+Half,Left+16.,Left+125.),FMath::Clamp(Camera.Y+Half*.55f,Y-7.,Y+102.));
    if(BoxB.X>BoxA.X&&BoxB.Y>BoxA.Y)
    {
        Rect(BoxA.X,BoxA.Y,BoxB.X-BoxA.X,BoxB.Y-BoxA.Y,Cream.CopyWithNewOpacity(.14f));
        Rect(BoxA.X,BoxA.Y,BoxB.X-BoxA.X,1,Cream);Rect(BoxA.X,BoxB.Y,BoxB.X-BoxA.X,1,Cream);
        Rect(BoxA.X,BoxA.Y,1,BoxB.Y-BoxA.Y,Cream);Rect(BoxB.X,BoxA.Y,1,BoxB.Y-BoxA.Y,Cream);
    }
    Spark(MiniPos(Gardener->GetActorLocation()),3.5f,Gold);

    const bool ShowUnit=!Mobile || Selected || Stone || Enemy;
    const float Slots=Left+(ShowUnit?553:163),Cmd=Left+901,Dock=Left+137;
    const auto Stats=Selected?Selected->CombatStats():ASeedSporeTower::FStats();
    bool HoverCard=false, HoverPortrait=false;
    if(Mobile && ShowUnit)
    {
        const float X=Left+146;
        Frame(X,Y+2,323,102,Ink,Brass);
        HoverCard=Hit(Selected?68:-1,X,Y+2,323,102);
        if(Selected)
        {
            SeedTile(Selected->GetTowerId(),X+8,Y+20,66);
            const FString BadgeArt=Stats.Type==TEXT("Siege")?TEXT("Mallet"):Stats.Type==TEXT("Chaos")?TEXT("Sun"):
                Stats.Type==TEXT("Hero")?TEXT("Medal"):Stats.Type==TEXT("Pierce")?TEXT("Arrow"):
                Stats.Type==TEXT("Magic")?TEXT("Sparkle"):Stats.Type==TEXT("Spells")?TEXT("Book"):TEXT("Pick");
            Round(X+80,Y+6,30,30,15,C(TEXT("305047")));
            Art(BadgeArt,X+82,Y+8,26,26);
            Txt(Selected->GetBotanicalDisplayName(),X+114,Y+10,199,Gold,1.19f);
            StatsLine(X+82,Y+38,222,Stats,Selected->GetRange());
            FString Trait=Selected->TraitText();
            int SplitAt=Trait.Find(TEXT("    "));
            if(SplitAt>0 && Trait.Len()>29) Trait=Trait.Left(SplitAt);
            Txt(Trait,X+80,Y+76,235,Mint,1.05f,true);
            Rect(X+82,Y+71,222,2,C(TEXT("35504b")));
            Rect(X+82,Y+71,222*(1-Selected->Recharge()),2,Mint);
        }
        else
        {
            Art(Enemy?TEXT("Bug"):TEXT("Mallet"),X+14,Y+25,55,55);
            Txt(Enemy?(Enemy->IsFlying()?TEXT("Flying enemy"):TEXT("Ground enemy")):TEXT("Maze rock"),X+83,Y+18,225,Gold,1.2f);
            Txt(Enemy?FString::Printf(TEXT("%d HP    %g armor"),FMath::CeilToInt(Enemy->GetCurrentHealth()),Enemy->GetArmor()):FString(TEXT("Blocks ground enemies")),X+83,Y+46,226,Cream);
            Txt(Enemy?FString::Printf(TEXT("Bounty %dg    Leak %d"),Enemy->GetGoldReward(),Enemy->GetLeakPoints()):FString(TEXT("Remove to open this tile")),X+83,Y+72,226,Mint,.98f);
        }
    }
    else if(ShowUnit)
    {
    Art(TEXT("Dock"),Dock+29,Y+5,369,101);
    HoverCard=Hit(Mobile && Selected?68:-1,Dock+29,Y+5,369,101);
    Art(TEXT("Medal"),Dock,Y-2,108,108);
    if(Enemy) Art(TEXT("Bug"),Dock+20,Y+16,70,70);
    else if(Stone) Art(TEXT("Mallet"),Dock+20,Y+16,70,70);
    else if(Selected) SeedTile(Selected->GetTowerId(),Dock+14,Y+12,80);
    else Icon(Selected,Dock+10,Y+8,88);
    HoverPortrait=Hit(Mobile?(Selected?68:-1):5,Dock,Y-2,108,108);
    const float Card=Dock+115;
    if(Selected)
    {
        const FString BadgeArt=Stats.Type==TEXT("Siege")?TEXT("Mallet"):Stats.Type==TEXT("Chaos")?TEXT("Sun"):
            Stats.Type==TEXT("Hero")?TEXT("Medal"):Stats.Type==TEXT("Pierce")?TEXT("Arrow"):
            Stats.Type==TEXT("Magic")?TEXT("Sparkle"):Stats.Type==TEXT("Spells")?TEXT("Book"):TEXT("Pick");
        Art(BadgeArt,Card,Y+9,27,27);
        Txt(Selected->GetBotanicalDisplayName(),Card+32,Y+14,232,Gold,1.23f,true);
        StatsLine(Card,Y+38,264,Stats,Selected->GetRange());
        Txt(Selected->TraitText(),Card,Y+76,185,Mint,1.f);
        Txt(FString::Printf(TEXT("%d kills"),Selected->GetKills()),Card+186,Y+76,78,Mint,.94f,true);
        Rect(Card,Y+72,264,2,Ink);
        Rect(Card,Y+72,264*(1-Selected->Recharge()),2,Gold);
        if(Selected->ManaFraction()>=0)
        {
            Rect(Dock+22,Y+95,66,5,Ink);
            Rect(Dock+23,Y+96,64*Selected->ManaFraction(),3,Sky);
        }
    }
    else if(Enemy)
    {
        Txt(Enemy->IsFlying()?TEXT("Flying enemy"):TEXT("Ground enemy"),Card,Y+14,252,Gold,1.24f);
        Txt(FString::Printf(TEXT("%d HP     %g armor     %s"),FMath::CeilToInt(Enemy->GetCurrentHealth()),Enemy->GetArmor(),*Enemy->GetArmorType()),Card,Y+41,256,Cream);
        Rect(Card,Y+65,249,5,Ink);Rect(Card,Y+65,249*Enemy->GetHealthFraction(),5,Mint);
        Txt(FString::Printf(TEXT("Bounty  %dg       Leak  %d"),Enemy->GetGoldReward(),Enemy->GetLeakPoints()),Card,Y+75,252,Gold,.91f);
    }
    else if(Stone)
    {
        Txt(TEXT("Maze rock"),Card,Y+14,252,Gold,1.3f);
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
    if(!Mobile) Art(TEXT("Bough"),Cmd+297,Y-22,76,39);
