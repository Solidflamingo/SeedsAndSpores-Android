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
    if(!Id && Stage.Title.IsEmpty())
    {
        if(M->GetCurrentWave()==1 && !M->InBuildPhase() && PC->CameraHintAge>=0.f && PC->CameraHintFade<.36f)
        {
            // No button or modal here. The player can start a drag directly over the hint.
            const float Age=PC->CameraHintAge;
            const float Fade=FMath::SmoothStep(0.f,.22f,Age-FMath::Max(PC->CameraHintFade,0.f))*
                (1.f-FMath::SmoothStep(0.f,.36f,PC->CameraHintFade));
            const float X=W-254.f,Y=H*.53f-80.f;
            const float Pulse=PC->ReducedMotion?.8f:.5f+.5f*FMath::Sin(Age*5.f);
            const float Drift=PC->ReducedMotion?0.f:19.f*FMath::Sin(Age*3.4f);
            const float CX=X+116.f,CY=Y+28.f;
            MenuRound(X,Y,232,160,26,Ink.CopyWithNewOpacity(.89f*Fade));
            if(PC->bTouchMode)
            {
                static const FString Hand=TEXT("PanHand");
                if(!Icons.Contains(Hand))
                {
                    TArray<uint8> Bytes;
                    FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Data/Type/PanHand.png")));
                    Icons.Add(Hand,FImageUtils::ImportBufferAsTexture2D(Bytes));
                }
                const float R=13+9*Pulse;
                MenuRound(CX+Drift-R,CY-R,2*R,2*R,R,Gold.CopyWithNewOpacity(Fade*(.23f+.32f*Pulse)));
                if(auto* Cursor=Icons[Hand].Get())
                    DrawTexture(Cursor,(CX+Drift-27)*S,(CY-10)*S,64*S,64*S,0,0,1,1,
                        FLinearColor::White.CopyWithNewOpacity(Fade*(.76f+.24f*Pulse)),BLEND_Translucent);
            }
            else Txt(TEXT("WASD"),X+12,Y+29,208,Gold.CopyWithNewOpacity(Fade),1.54f,true);
            for(int Side:{-1,1})
            {
                const float Tip=CX+Side*(80+4*Pulse),Mid=CY+16;
                const auto Tint=Gold.CopyWithNewOpacity(Fade*(.64f+.36f*Pulse));
                Line({CX+Side*52,Mid},{Tip,Mid},Tint,4);
                for(int K:{-1,1})Line({Tip-Side*10,Mid+K*10},{Tip,Mid},Tint,4);
            }
            Txt(PC->bTouchMode?TEXT("Drag to pan"):TEXT("Move the camera"),X+10,Y+86,212,Gold.CopyWithNewOpacity(Fade),1.43f,true);
            Txt(PC->bTouchMode?TEXT("Pinch to zoom in or out"):TEXT("Scroll to zoom in or out"),
                X+10,Y+121,212,Cream.CopyWithNewOpacity(Fade),1.12f,true);
        }
        return;
    }
    if(Id==2708)
    {
        // Walk a sample bug along the same route the wave will use, at uniform world speed.
        const int WaveIndex=M->GetCurrentWave();
        if(PreviewedRound!=WaveIndex){PreviewedRound=WaveIndex;RouteStartTime=Now;}
        const bool Air=M->AirWave();
        const auto& Trail=Air?M->GetActiveRoute():M->Ground;
        const double CellSize=SeedSporeBoard::Cell;
        const double Elapsed=FMath::Max(0.,Now-RouteStartTime);
        const double Cursor=PC->ReducedMotion?8.:FMath::Fmod(Elapsed*3.25,WaveIndex==4?20.:16.);
        Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight,Ink.CopyWithNewOpacity(.35f));
        double Travel=0.;
        FVector2D Bug(-100,-100);
        for(int I=1;I<Trail.Num() && Travel<23.;++I)
        {
            const double Length=FVector::Dist2D(Trail[I],Trail[I-1])/CellSize;
            if(Length<.01)continue;
            const auto A=Screen(Trail[I-1]),B=Screen(Trail[I]);
            if(Travel<=Cursor && Cursor<Travel+Length)Bug=FMath::Lerp(A,B,(Cursor-Travel)/Length);
            const int N=FMath::Max(1,FMath::RoundToInt(Length));
            for(int K=0;K<N;++K)
            {
                const double U=(K+.52)/N;
                const auto Q=FMath::Lerp(A,B,U);
                if(Q.Y<65 || Q.Y>H-112 || Q.X<14 || Q.X>W-14)continue;
                const double Gap=Travel+Length*U-Cursor;
                const float Pulse=PC->ReducedMotion?0.f:1.f-FMath::SmoothStep(.15f,1.7f,float(FMath::Abs(Gap-.9)));
                PathArrow(Q,(B-A).GetSafeNormal(),Air?Sky:FLinearColor::White,1.48f+.73f*Pulse);
            }
            Travel+=Length;
        }
        if(Bug.Y>75 && Bug.Y<H-111 && Bug.X>22 && Bug.X<W-22)
        {
            MenuRound(Bug.X-23,Bug.Y-23,46,46,23,Ink);
            Art(GatePortrait.IsEmpty()?FString(TEXT("Bug")):GatePortrait,Bug.X-20,Bug.Y-20,40,40);
        }
        const float Width=FMath::Min(W-36,946.f),X=(W-Width)*.5f,T=H-106;
        MenuRound(X,T,Width,96,16,Gold);
        MenuRound(X+2,T+2,Width-4,92,14,Ink);
        Txt(Stage.Title,X+18,T+10,Width-223,Gold,1.48f,true);
        FString FirstLine,SecondLine;
        if(Stage.Tip.Split(TEXT("\n"),&FirstLine,&SecondLine))
        {
            Txt(FirstLine,X+18,T+40,Width-223,Cream,1.13f,true);
            Txt(SecondLine,X+18,T+64,Width-223,Cream,1.13f,true);
        }
        else Txt(Stage.Tip,X+18,T+53,Width-223,Cream,1.13f,true);
        const bool Hot=Hit(Id,X+Width-183,T+17,161,62);
        LeafKey(3,X+Width-183,T+17,161,62,Hot);
        ButtonText(TEXT("Next"),X+Width-174,T+33,143,Ink,1.34f,true);
        return;
    }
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
        Txt(Stage.Tip,CX-388,T+(Row==2?56:68),776,Cream,1.31f,true);
        if(Row==2)Txt(TEXT("We can combine them right away to grow Snap Pea!"),CX-388,T+87,776,Mint,1.26f,true);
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
            const double PlayTime=FMath::Max(0.,Age-1.55);
            const double Phase=FMath::Fmod(PlayTime,8.);
            StreamMenu(1290+FMath::Min(239,int32(Phase*30.)));
            const float CX=ShadeWidth*.5f-SafeOrigin.X/S;
            const float CY=ShadeHeight*.5f-SafeOrigin.Y/S;
            const float FadeUp=FMath::SmoothStep(0.f,.4f,float(Age));
            Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight,
                Ink.CopyWithNewOpacity(.70f*FadeUp+.30f*FMath::SmoothStep(.9f,1.5f,float(Age))));
            if(Age<1.55)
            {
                const float Alpha=FadeUp*(1.f-FMath::SmoothStep(1.18f,1.54f,float(Age)));
                Txt(Stage.Title,CX-470,CY-48,940,Gold.CopyWithNewOpacity(Alpha),2.75f,true);
                Txt(TEXT("You did it, Gardener! Want a peek at a bigger maze?"),CX-440,CY+24,880,Cream.CopyWithNewOpacity(Alpha),1.58f,true);
                return;
            }
            if(MenuFrame && MenuClip==2 && LastFrame>=1290)
            {
                const int32 Cycle=int32(PlayTime/8.);
                if(GraduationLoop!=Cycle)
                {
                    GraduationLoop=Cycle;
                    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->PlayFinale();
                }
                // Centre the film on the physical display, with the caption on
                // the same centreline even on a phone with a side cutout.
                constexpr float Band=108;
                const float FW=FMath::Min(ShadeWidth,(H-Band)*16/9);
                const float FH=FW*9/16;
                const float Top=CY-(FH+Band)*.5f;
                const float Fade=FMath::SmoothStep(0.f,.24f,float(FMath::Min(Phase,8.-Phase)));
                DrawTexture(MenuFrame,(CX-FW*.5f)*S,Top*S,FW*S,FH*S,0,0,1,1,FLinearColor::White.CopyWithNewOpacity(Fade),BLEND_Translucent);
                const float Caption=Top+FH;
                const float Span=2*FMath::Min(CX-262.f,W-CX-262.f);
                Txt(TEXT("Just imagine all the mazes and plants you can try!"),CX-Span*.5f,Caption+12,Span,Gold,2.05f,true);
                Txt(TEXT("Have fun out there, Gardener!"),CX-Span*.5f,Caption+62,Span,Cream,1.72f,true);
                const float KeyY=FMath::Min(H-78,Caption+21);
                const bool Over=Hit(Id,W-244,KeyY,222,66);
                LeafKey(3,W-244,KeyY,222,66,Over);
                ButtonText(TEXT("Main menu"),W-244,KeyY+17,222,Ink,1.38f,true);
                return;
            }
            if(Age<3.)return;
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
        const float Lift=Id==2702?HalfY*.7:0.;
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
    // A player can look anywhere without losing the prompt for the next world target.
    if(PC->LessonManual && (OnMap || Id==2720))
    {
        const auto At=(Aim.GetCenter()-SafeOrigin)/S;
        if(!Aim.bIsValid || At.X<95 || At.X>W-140 || At.Y<90 || At.Y>H-113 ||
            (At.X<239 && At.Y>H-231))
        {
            const float LeftFX=W*.5f-158;
            const bool Hot=Hit(2706,LeftFX,77,316,68);
            LeafKey(3,LeftFX,77,316,68,Hot);
            ButtonText(TEXT("Show me where"),LeftFX+12,96,292,Ink,1.36f,true);
            return;
        }
    }
    if(Aim.bIsValid)
    {
        const auto Center=(Aim.GetCenter()-SafeOrigin)/S;
        const auto Half=Aim.GetSize()/(2*S);
        const bool Tile=Id==2700;
        const int RoundFX=M->GetCurrentWave();
        const bool RecipeStep=(RoundFX==2 || RoundFX==3);
        if(RecipeStep && (OnBar || Id==9 || Id==6 || Id==2702))
        {
            // Keep the garden visible through the one-roll and saved-seed combines.
            if(OnBar)GuideArrow({Center.X-Half.X-110,Center.Y},{1,0});
            else if(OnMap)GuideArrow({Center.X+Half.X+10,Center.Y},{-1,0});
            else GuideArrow({Center.X,Center.Y-Half.Y-10},{0,1});
        }
        else if(OnBar && LessonPortrait.bIsValid)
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
    if(Id==2700)
    {
        const float Top=Anchor.Y<156?H-166:72;
        MenuRound(W*.5f-199,Top,398,53,16,Gold);
        MenuRound(W*.5f-197,Top+2,394,49,14,Ink);
        Txt(Stage.Title,W*.5f-187,Top+11,374,Gold,1.4f,true);
        return;
    }
    const bool Low=Id==64 || Id==75 || Id==2705 || Id==96 || Id==61 || Id==1 || Id==6 || Id==7 || Id==9;
    const float BannerW=FMath::Min(Id==96?520.f:650.f,W-350);
    const bool RecipeAction=Id==9 || (Id==6 && M->GetCurrentWave()==3);
    const float L=Low && !RecipeAction?FMath::Clamp(float(Anchor.X)-BannerW*.5f,20.f,W-BannerW-20.f):(W-BannerW)*.5f;
    const bool FirstRoll=Id==1 && M->GetCurrentWave()==0;
    const float Extra=(Id==2705 || FirstRoll)?32.f:0.f;
    const float T=RecipeAction?74.f:(Id==31 || Id==60)?156.f:Low?FMath::Max(66.f,float((Aim.Min.Y-SafeOrigin.Y)/S)-197.f-Extra):
        Id==2720?H*.57f:OnMap && Anchor.Y<195?H-233.f:69.f;
    MenuRound(L,T,BannerW,102+Extra,17,Gold);
    MenuRound(L+2,T+2,BannerW-4,98+Extra,15,Ink);
    Txt(Stage.Title,L+14,T+10,BannerW-28,Gold,1.62f,true);
    Txt(Stage.Tip,L+14,T+56,BannerW-28,Cream,1.2f,true);
    if(FirstRoll)Txt(TEXT("Later, we'll visit the Shop for a better chance at stronger seeds."),L+14,T+89,BannerW-28,Mint,1.16f,true);
    if(Id==2705)Txt(TEXT("Bluebell earns 1 XP per bug it beats. You can move it for 15 gold."),L+14,T+89,BannerW-28,Mint,1.16f,true);
    return;
}
