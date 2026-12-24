if(M->bSchool && !GuideOpen)
{
    const auto Stage=PC->NextLesson(M);
    const int Id=Stage.Key;
    FBox2D Aim(ForceInit);
    for(const auto& Entry:Buttons)if(Entry.Value==Id)Aim=Entry.Key;
    // Intercept board taps too. The real pause, speed and wave details remain accessible.
    Buttons.RemoveAll([&](const auto& Entry){
        return Entry.Value!=2720 && Entry.Value!=3000 && Entry.Value!=60 && Entry.Value!=36;
    });
    Buttons.Insert(TPair<FBox2D,int32>(FBox2D(FVector2D(-1,-1),FVector2D(BackdropX+1,BackdropY+1)),-1),0);
    if(!Id && Stage.Title.IsEmpty())return;
    if(Id==2704)
    {
        Buttons.Reset();Hit(-1,-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight);
        DimBoard();
        const int Row=M->GetCurrentWave();
        const float CX=W*.5f,T=H*.5f-192;
        const bool Keep=Row==0,Pair=Row==4;
        MenuRound(CX-411,T,822,384,24,Gold);
        MenuRound(CX-408,T+3,816,378,21,Ink);
        Txt(Stage.Title,CX-390,T+17,780,Gold,1.84f,true);
        Txt(Stage.Tip,CX-388,T+68,776,Cream,1.31f,true);
        if(Keep)
        {
            for(int I=0;I<5;++I)
            {
                const float X=CX+(I-2)*139;
                const auto* Plant=M->Draft[I].Get();
                const bool Stays=Plant==Selected;
                Portrait(Plant->GetTowerId(),X-31,T+111,62,true);
                Line({X-8,T+173},{X,T+181},Gold,4);
                Line({X+8,T+173},{X,T+181},Gold,4);
                if(Stays)Portrait(Plant->GetTowerId(),X-34,T+186,68,true);
                else HedgeIcon(X-31,T+190,62);
                Txt(Stays?TEXT("Keep"):TEXT("Hedge"),X-65,T+256,130,Stays?Gold:Mint,1.17f,true);
            }
        }
        else
        {
            // Show the actual ingredients on the board, in the same order each time.
            static const TCHAR* const Ids[][4]={
                {TEXT("h03T"),TEXT("h002"),TEXT("h003"),TEXT("h03X")},
                {TEXT("h03U"),TEXT("h00T"),TEXT("h00H"),TEXT("h01O")},
                {TEXT("h00M"),TEXT("h00M"),TEXT(""),TEXT("h00R")}
            };
            for(int I=0;I<4;++I)
            {
                if(Pair && I==2)continue;
                const FString Code=Ids[Row-2][I];
                const bool Result=I==3;
                const float X=CX+(Result?270.f:-294.f+I*169.f)+(Pair?(Result?-70.f:80.f):0.f);
                const float D=Result?116+7*LessonPulse:92;
                MenuRound(X-D*.5f-3,T+175-D*.5f-3,D+6,D+6,D*.5f+3,Result?Gold:Mint);
                MenuRound(X-D*.5f,T+175-D*.5f,D,D,D*.5f,Ink);
                Portrait(Code,X-D*.5f,T+175-D*.5f,D,Pair || !Result);
                FString Name=M->GetTowerDisplayName(Code);
                Name.RemoveFromEnd(TEXT(" Seed"));
                if(!Pair)for(const TCHAR* Prefix:{TEXT("Common "),TEXT("Rare "),TEXT("Epic "),TEXT("Mythic ")})Name.RemoveFromStart(Prefix);
                Txt(Name,X-81,T+248,162,Result?Gold:Cream,1.16f,true);
                if(I && !Result)Txt(TEXT("+"),X-106,T+153,44,Gold,1.86f,true);
                if(Result)GuideArrow({X-77,T+175},{1,0});
            }
        }
        const bool Over=Hit(2704,CX-112,T+300,224,64);
        LeafKey(3,CX-112,T+300,224,64,Over);
        ButtonText(TEXT("Next"),CX-112,T+316,224,Ink,1.55f,true);
        return;
    }
    if(Id==2703)
    {
        DimBoard();
        const float L=W*.5f-346,T=H*.5f-122;
        MenuRound(L,T,692,244,24,Gold);
        MenuRound(L+3,T+3,686,238,21,Ink);
        Txt(Stage.Title,L+18,T+28,656,Gold,2.1f,true);
        Txt(Stage.Tip,L+20,T+96,652,Cream,1.28f,true);
        const bool Over=Hit(Id,L+210,T+153,272,68);
        LeafKey(3,L+210,T+153,272,68,Over);
        ButtonText(TEXT("Main menu"),L+210,T+171,272,Ink,1.55f,true);
        return;
    }
    const bool OnMap=Id>=2700 && Id<=2702;
    const bool OnBar=Id>=10 && Id<=14;
    if(OnMap)
    {
        const auto P=Screen(Stage.Point);
        const double HalfX=AxisX.Size()*SeedSporeBoard::Cell*.5;
        const double HalfY=AxisY.Size()*SeedSporeBoard::Cell*.5;
        const float Lift=Id==2700?0:HalfY*.7;
        const auto Center=P-FVector2D(0,Lift);
        const FVector2D Half(HalfX,HalfY+Lift);
        Aim=FBox2D(SafeOrigin+(Center-Half)*S,SafeOrigin+(Center+Half)*S);
        if(Id==2700)
        {
            Rect(P.X-HalfX,P.Y-HalfY,2*HalfX,2*HalfY,Mint.CopyWithNewOpacity(.24f+.18f*LessonPulse));
            for(int Sign:{1,-1})
            {
                Line({P.X-HalfX,P.Y+Sign*HalfY},{P.X+HalfX,P.Y+Sign*HalfY},Ink,8);
                Line({P.X+Sign*HalfX,P.Y-HalfY},{P.X+Sign*HalfX,P.Y+HalfY},Ink,8);
            }
            for(int Sign:{1,-1})
            {
                Line({P.X-HalfX,P.Y+Sign*HalfY},{P.X+HalfX,P.Y+Sign*HalfY},Gold,4);
                Line({P.X+Sign*HalfX,P.Y-HalfY},{P.X+Sign*HalfX,P.Y+HalfY},Gold,4);
            }
        }
    }
    if(Aim.bIsValid)
    {
        const auto Center=(Aim.GetCenter()-SafeOrigin)/S;
        const auto Half=Aim.GetSize()/(2*S);
        const bool Tile=Id==2700;
        const bool Compare=Id==6 || Id==7 || Id==9 || Id==96;
        if(OnBar)
        {
            const float Radius=Half.Y+4+LessonPulse*3;
            DimBoard();
            const auto* Pick=M->Draft[Id-10].Get();
            MenuRound(W-61-Radius,Center.Y-Radius,Radius*2,Radius*2,Radius,Gold);
            SeedTile(Pick->GetTowerId(),W-61-Radius+4,Center.Y-Radius+4,2*Radius-8,false,false,true);
        }
        else if(!Tile && !Compare)
        {
            const float R=Id==2720?1.25f:1.f;
            Spotlight(Center.X,Center.Y,(Half.X+2)*R,(Half.Y+2)*R,OnMap || Id==2720);
        }
        if(Compare)
        {
            if(Selected && Id!=96 && Id!=6)
            {
                const auto Spot=Screen(Selected->GetActorLocation());
                GuideArrow({Spot.X+AxisX.Size()*SeedSporeBoard::Cell*.55,Spot.Y-12},{-1,0});
            }
            const float ShadeTop=-SafeOrigin.Y/S-2;
            // Keep the plant information legible when teaching the decision.
            const float Bottom=FMath::Min(PlantCardTop-6,float(Center.Y-Half.Y)-6);
            Rect(-SafeOrigin.X/S-2,ShadeTop,ShadeWidth+4,Bottom-ShadeTop,Ink.CopyWithNewOpacity(.28f));
        }
        if(Id==2720)GuideArrow({Center.X+Half.X+12,Center.Y},{-1,0});
        else if(OnBar)GuideArrow({W-76-Half.Y,Center.Y},{1,0});
        else if(OnMap)GuideArrow({Center.X+Half.X+14,Center.Y},{-1,0});
        else GuideArrow({Center.X,Center.Y-Half.Y-12},{0,1});
        Buttons.Emplace(Aim,Id);
    }
    // Keep the current wave badge, seed rail and prompt disjoint as the camera moves.
    float BannerW=Id==96?418.f:FMath::Min(674.f,W-490);
    const float T=Id==2720?H*.53f:Id==96?H*.43f:74.f;
    float L=Id==96?18.f:(W-BannerW)*.5f;
    if(Id!=2720 && Id!=96)
    {
        for(const auto& B:Buttons)if(B.Value==2720)
        {
            const auto Far=(B.Key.Max-SafeOrigin)/S;
            const auto Near=(B.Key.Min-SafeOrigin)/S;
            if(Near.Y<T+104 && Far.Y>T && Far.X+14>L && Far.X<W*.5f)
            {
                L=Far.X+14;
                BannerW=FMath::Min(BannerW,W-222-L);
            }
        }
    }
    MenuRound(L,T,BannerW,102,17,Gold);
    MenuRound(L+2,T+2,BannerW-4,98,15,Ink);
    Txt(Stage.Title,L+14,T+10,BannerW-28,Gold,1.62f,true);
    Txt(Stage.Tip,L+14,T+56,BannerW-28,Cream,1.2f,true);
    return;
}
