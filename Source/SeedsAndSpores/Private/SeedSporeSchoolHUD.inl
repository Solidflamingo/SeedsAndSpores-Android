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
                {TEXT("h001"),TEXT("e000"),TEXT("h000"),TEXT("h01A")},
                {TEXT("h005"),TEXT("h005"),TEXT(""),TEXT("h00C")}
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
        Buttons.Reset();
        Hit(-1,-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight);
        if(!M->IsGameOver())
        {
            if(GraduationAt<0)GraduationAt=MotionClock;
            const double Age=MotionClock-GraduationAt;
            StreamMenu(1290+int32(FMath::Fmod(Age,8.)*30.));
            if(MenuFrame && MenuClip==2)
            {
                // Show the complete film and leave a separate caption band on every aspect ratio.
                Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight,Ink);
                const float FW=FMath::Min(W,(H-90)*16/9);
                const float FH=FW*9/16;
                const float Fade=PC->ReducedMotion?1.f:FMath::Min(1.f,float(FMath::Min(FMath::Fmod(Age,8.),8.-FMath::Fmod(Age,8.))/.20));
                DrawTexture(MenuFrame,(W-FW)*.5f*S,(H-FH-90)*.5f*S,FW*S,FH*S,0,0,1,1,FLinearColor::White.CopyWithNewOpacity(Fade),BLEND_Translucent);
                Txt(TEXT("There are endless combinations of mazes and plants. Experiment and have fun!"),20,H-60,W-294,Gold,1.36f,true);
                const bool Over=Hit(Id,W-246,H-76,224,62);
                LeafKey(3,W-246,H-76,224,62,Over);
                ButtonText(TEXT("Main menu"),W-246,H-61,224,Ink,1.38f,true);
                return;
            }
        }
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
    if(Id==2705)Aim=LessonStats;
    if(LessonPortrait.bIsValid)Aim=LessonPortrait;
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
        if(OnBar && LessonPortrait.bIsValid)
        {
            // Follow the actual portrait, including the selected and newly planted offsets.
            const auto* Pick=M->Draft[Id-10].Get();
            const float D=2*Half.Y+4*LessonPulse;
            DimBoard();
            const bool PinnedPick=PC->TrackedRecipe>=0 && Wanted.Contains(Pick->GetTowerId());
            GroveTrim(ETrim::Rim,Center.X-D*.5f-6,Center.Y-D*.5f-6,D+12,D+12,PinnedPick?Mint:Gold);
            if(PinnedPick)
            {
                MenuRound(Center.X-D*.5f-114,Center.Y+15,97,26,11,Mint);
                Txt(TEXT("Pinned"),Center.X-D*.5f-114,Center.Y+16,97,Ink,1.04f,true);
            }
            SeedTile(Pick->GetTowerId(),Center.X-D*.5f,Center.Y-D*.5f,D,false,false,true);
            GuideArrow({Center.X-D*.5f-14,Center.Y-(PinnedPick?15:0)},{1,0});
        }
        else if(OnMap || Id==2720)
        {
            if(!Tile)Spotlight(Center.X,Center.Y,Half.X+5,Half.Y+5,true);
            GuideArrow({Center.X+Half.X+10,Center.Y},{-1,0});
        }
        else
        {
            // Only this control stays lit. The entire dock used to sit below the shade.
            const bool Header=Id==31 || Id==60;
            const float RY=Header?19.5f:Half.Y-(Id==96?4.f:0.f);
            Spotlight(Center.X,Center.Y,Half.X,RY,false,Id==96?.50f:.71f,16.f);
            if(Header)GuideArrow({Center.X,Center.Y+RY+12},{0,-1});
            else GuideArrow({Center.X,Center.Y-RY-12},{0,1});
        }
        Buttons.Emplace(Aim,Id);
    }
    const auto Anchor=Aim.bIsValid?(Aim.GetCenter()-SafeOrigin)/S:FVector2D(W*.5f,H*.5f);
    const bool Low=Id==64 || Id==75 || Id==2705 || Id==96 || Id==61 || Id==1 || Id==6 || Id==7 || Id==9;
    const float BannerW=FMath::Min(Id==96?520.f:650.f,W-350);
    const float L=Low?FMath::Clamp(float(Anchor.X)-BannerW*.5f,20.f,W-BannerW-20.f):(W-BannerW)*.5f;
    const float Extra=Id==2705?32.f:0.f;
    const float T=(Id==31 || Id==60)?156.f:Low?FMath::Max(66.f,float((Aim.Min.Y-SafeOrigin.Y)/S)-197.f-Extra):
        Id==2720?H*.57f:OnMap && Anchor.Y<195?H-233.f:69.f;
    MenuRound(L,T,BannerW,102+Extra,17,Gold);
    MenuRound(L+2,T+2,BannerW-4,98+Extra,15,Ink);
    Txt(Stage.Title,L+14,T+10,BannerW-28,Gold,1.62f,true);
    Txt(Stage.Tip,L+14,T+56,BannerW-28,Cream,1.2f,true);
    if(Id==2705)Txt(TEXT("Each kill earns 1 XP. Move a plant for 15 gold."),L+14,T+89,BannerW-28,Mint,1.16f,true);
    return;
}
