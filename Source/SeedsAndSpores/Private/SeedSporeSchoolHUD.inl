if(M->bSchool && !GuideOpen)
{
    const auto Stage=PC->NextLesson(M);
    const int Id=Stage.Key;
    FBox2D Aim(ForceInit);
    for(const auto& Entry:Buttons)if(Entry.Value==(Id==2709?63:Id))Aim=Entry.Key;
    // Intercept board taps too. The real pause, speed and wave details remain accessible.
    Buttons.RemoveAll([&](const auto& Entry){
        return Entry.Value!=2720 && Entry.Value!=3000 && Entry.Value!=60 && Entry.Value!=36;
    });
    Buttons.Insert(TPair<FBox2D,int32>(FBox2D(FVector2D(-1,-1),FVector2D(BackdropX+1,BackdropY+1)),-1),0);
    if(!Id && Stage.Title.IsEmpty())
    {
        if(!M->InBuildPhase() && PC->CameraHintAge>=0.f && PC->CameraHintFade<PC->CameraHintSeconds)
        {
            // No button or modal here. The player can start a drag directly over the hint.
            const float Age=PC->CameraHintAge;
            const float Fade=FMath::SmoothStep(0.f,.22f,Age)*
                (1.f-FMath::SmoothStep(0.f,PC->CameraHintSeconds,PC->CameraHintFade));
            const float X=W*.68f-116.f,Y=H*.51f-80.f;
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
        const bool Air=M->AirWave();
        const auto& Trail=Air?M->GetActiveRoute():M->Ground;
        const double CellSize=SeedSporeBoard::Cell;
        const double Cursor=PC->RouteCursor();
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
    if(Id==2715 || Id==2716)
    {
        Buttons.Reset();Hit(-1,-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight);
        DimBoard();
        auto SporeCard=[&]()
        {
            const bool Walk=Id==2716;
            const float Size=Walk?480.f:534.f;
            const float CX=W*.5f,T=(H-Size)*.5f;
            MenuRound(CX-405,T,810,Size,20,Gold);
            MenuRound(CX-402,T+3,804,Size-6,17,Ink);
            Txt(Stage.Title,CX-380,T+15,760,Gold,1.68f,true);
            Txt(Stage.Tip,CX-380,T+56,760,Cream,1.25f,true);
            const float ClipWidth=Walk?750.f:660.f;
            if(PC->LessonView)
                DrawTexture(PC->LessonView.Get(),(CX-ClipWidth*.5f)*S,(T+(Walk?96:86))*S,ClipWidth*S,ClipWidth*.3f*S,0,0,1,1,FLinearColor::White,BLEND_Opaque);
            if(Walk)
            {
                for(int Tile:{-2,-1,1,2})
                {
                    if(IsValid(PC->LessonBug) && FMath::Abs(PC->LessonBugX-Tile)<.55f)continue;
                    PathArrow({CX+Tile*750.f/5.2f,T+239.f},{1,0},FLinearColor::White,1.82f);
                }
                if(IsValid(PC->LessonBug) && FMath::Abs(PC->LessonBugX)<2.25f)
                {
                    const float X=CX+PC->LessonBugX*750.f/5.2f;
                    const float HP=PC->LessonBug->GetHealthFraction();
                    const float Flash=PC->LessonHit<0.f?0.f:FMath::Clamp(1.f-(PC->LessonAge-PC->LessonHit)*2.f,0.f,1.f);
                    MenuRound(X-44,T+147,88,15,6,Ink);
                    Rect(X-40,T+151,80,7,FLinearColor(.39f,.07f,.025f));
                    Rect(X-40,T+151,80*HP,7,Flash>.3f?Gold:Mint);
                }
                Txt(TEXT("Put Fire Coral on the bugs' path so it hits them as they pass."),CX-380,T+336,760,Mint,1.22f,true);
                Txt(TEXT("Follow the white arrows to find a good spot."),CX-380,T+368,760,Cream,1.17f,true);
            }
            else
            {
                Txt(PC->LessonFormula,CX-380,T+292,760,Gold,1.16f,true);
                Rect(CX-330,T+326,660,1,Brass);
                Txt(TEXT("Combine certain spores in your garden to grow even stronger ones!"),CX-380,T+336,760,Mint,1.14f,true);
                static const TCHAR* const Caps[]={TEXT("n000"),TEXT("n002"),TEXT("n003")};
                for(int I=0;I<3;++I)
                {
                    const float X=CX+(I-1)*202;
                    Portrait(Caps[I],X-33,T+363,66);
                    FString Name=M->GetTowerDisplayName(Caps[I]);
                    Name.RemoveFromEnd(TEXT(" Spore"));
                    Txt(Name,X-95,T+429,190,I==2?Gold:Cream,1.12f,true);
                }
                Txt(TEXT("+"),CX-126,T+373,50,Gold,1.75f,true);
                GuideArrow({CX+136,T+397},{1,0});
            }
            const float NextY=T+Size-73;
            const bool Hot=Hit(Id,CX-110,NextY,220,58);
            LeafKey(3,CX-110,NextY,220,58,Hot);
            ButtonText(TEXT("Next"),CX-110,NextY+14,220,Ink,1.47f,true);
        };
        SporeCard();
        return;
    }
    if(Id==2704)
    {
        Buttons.Reset();Hit(-1,-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight);
        DimBoard();
        const int Row=M->GetCurrentWave();
        if(Row==4)
        {
            const float CX=W*.5f,T=H*.5f-243;
            MenuRound(CX-405,T,810,486,22,Gold);
            MenuRound(CX-402,T+3,804,480,19,Ink);
            Txt(Stage.Title,CX-380,T+15,760,Gold,1.75f,true);
            Txt(Stage.Tip,CX-380,T+56,760,Cream,1.27f,true);
            if(PC->LessonView)
                DrawTexture(PC->LessonView.Get(),(CX-375)*S,(T+99)*S,750*S,225*S,0,0,1,1,FLinearColor::White,BLEND_Opaque);
            Txt(TEXT("2 matching seeds"),CX-365,T+340,350,Cream,1.22f,true);
            Txt(TEXT("1 tier higher"),CX-365,T+371,350,Mint,1.29f,true);
            Txt(TEXT("4 matching seeds"),CX+15,T+340,350,Cream,1.22f,true);
            Txt(TEXT("2 tiers higher"),CX+15,T+371,350,Gold,1.29f,true);
            Rect(CX,T+341,1,57,Brass);
            const bool Hot=Hit(Id,CX-110,T+412,220,58);
            LeafKey(3,CX-110,T+412,220,58,Hot);
            ButtonText(TEXT("Next"),CX-110,T+426,220,Ink,1.47f,true);
            return;
        }
        const float CX=W*.5f,T=H*.5f-192;
        MenuRound(CX-411,T,822,384,24,Gold);
        MenuRound(CX-408,T+3,816,378,21,Ink);
        Txt(Stage.Title,CX-390,T+17,780,Gold,1.84f,true);
        Txt(Stage.Tip,CX-388,T+(Row==2?56:68),776,Cream,1.31f,true);
        if(Row==2)Txt(TEXT("When this happens, combine them right away!!"),CX-388,T+87,776,Mint,1.26f,true);
        {
            // Show the actual ingredients on the board, in the same order each time.
            static const TCHAR* const Ids[][4]={
                {TEXT("h03T"),TEXT("h002"),TEXT("h003"),TEXT("h03X")},
                {TEXT("h001"),TEXT("e000"),TEXT("h000"),TEXT("h01A")},
            };
            for(int I=0;I<4;++I)
            {
                const FString Code=Ids[Row-2][I];
                const bool Result=I==3;
                const float X=CX+(Result?270.f:-294.f+I*169.f);
                const float D=Result?116+7*LessonPulse:92;
                MenuRound(X-D*.5f-3,T+175-D*.5f-3,D+6,D+6,D*.5f+3,Result?Gold:Row==2?Violet:Mint);
                MenuRound(X-D*.5f,T+175-D*.5f,D,D,D*.5f,Ink);
                // Use the centred seed-picker art. The sprouting mesh portraits include loose soil.
                const float IconD=D*.91f;
                Portrait(Code,X-IconD*.5f,T+175-IconD*.5f,IconD);
                FString Name=M->GetTowerDisplayName(Code);
                Name.RemoveFromEnd(TEXT(" Seed"));
                for(const TCHAR* Prefix:{TEXT("Common "),TEXT("Rare "),TEXT("Epic "),TEXT("Mythic ")})Name.RemoveFromStart(Prefix);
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
        if(!M->IsGameOver())return;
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
    if(Id==2705)
    {
        Buttons.Reset();
        Hit(-1,-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight);
        if(!LessonStats.bIsValid || PC->SchoolCardAge<1.f || PC->SchoolClosing)return;
        const auto Origin=(LessonStats.Min-SafeOrigin)/S;
        const float Span=LessonStats.GetSize().X/S, K=Span/440.f;
        const int Page=PC->SchoolStatPage;
        for(int I=1;I<PC->StatPages;++I)
        {
            const auto& P=CardParts[I];
            Hit(2731+I,Origin.X+K*P.X,Origin.Y+K*P.Y,K*P.W,K*P.H);
        }
        const float BW=FMath::Min(W-38,FMath::Max(850.f,Span+18)),L=(W-BW)*.5f,Top=(LessonStats.Max.Y-SafeOrigin.Y)/S+22;
        MenuRound(L,Top,BW,111,18,Brass);
        MenuRound(L+2,Top+2,BW-4,107,16,Ink);
        const auto& PageText=CardParts[Page];
        Txt(PageText.Title,L+137,Top+10,BW-274,Gold,1.47f,true);
        Txt(PageText.Tip,L+131,Top+49,BW-262,Cream,1.17f,true);
        for(int I=0;I<PC->StatPages;++I)
            MenuRound(W*.5f+(I-(PC->StatPages-1)*.5f)*19-4,Top+87,8,8,4,I==Page?Gold:Dim);
        auto Nav=[&](int Key,float X,const TCHAR* Label){
            const bool Hot=Hit(Key,X,Top+25,113,61);
            LeafKey(Key==Id?3:1,X,Top+25,113,61,Hot);
            ButtonText(Label,X+7,Top+43,99,Key==Id?Ink:Cream,1.15f,true);
        };
        if(Page>0)Nav(2730,L+12,TEXT("Back"));
        Nav(Id,L+BW-125,Page==PC->StatPages-1?TEXT("Close"):TEXT("Next"));
        return;
    }
    if(Id==2709)
    {
        const float Span=FMath::Min(788.f,W-44);
        const auto At=Aim.bIsValid?(Aim.GetCenter()-SafeOrigin)/S:FVector2D(W*.5,H-60);
        const float L=FMath::Clamp(float(At.X)-Span*.5f,20.f,W-Span-20.f);
        const float Top=At.Y-(Aim.bIsValid?Aim.GetSize().Y/(2*S):44)-200;
        if(Aim.bIsValid)GuideArrow({At.X,Top+188},{0,1});
        MenuRound(L,Top,Span,102,16,Gold);
        MenuRound(L+2,Top+2,Span-4,98,14,Ink);
        Txt(Stage.Title,L+15,Top+12,Span-194,Gold,1.5f,true);
        Txt(Stage.Tip,L+15,Top+56,Span-194,Cream,1.14f,true);
        const bool Hot=Hit(Id,L+Span-163,Top+20,148,62);
        LeafKey(3,L+Span-163,Top+20,148,62,Hot);
        ButtonText(TEXT("Next"),L+Span-154,Top+37,130,Ink,1.28f,true);
        return;
    }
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
        if(Id==60)GuideArrow({Center.X,Center.Y+Half.Y+12},{0,-1});
        else if(Id==96)GuideArrow({Center.X,Center.Y-Half.Y-12},{0,1});
        else if(OnBar)
        {
            // Let the actual seed pulse. Leave the rest of the roll visible for comparison.
            GuideArrow({Center.X-Half.X-110,Center.Y},{1,0});
        }
        else if((RecipeStep && (Id==9 || Id==6)) || (RoundFX==4 && Id==7))
            GuideArrow({Center.X,Center.Y-Half.Y-10},{0,1});
        else if(OnMap || Id==2720)
        {
            if(!Tile)Spotlight(Center.X,Center.Y,Half.X+5,Half.Y+5,true);
            GuideArrow({Center.X+Half.X+10,Center.Y},{-1,0});
        }
        else
        {
            // Only this control stays lit. The entire dock used to sit below the shade.
            const bool Header=Id==31;
            const float RY=Header?19.5f:Half.Y;
            Spotlight(Center.X,Center.Y,Half.X,RY,false,.71f,16.f);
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
    const bool Low=Id==64 || Id==75 || Id==96 || Id==61 || Id==1 || Id==6 || Id==7 || Id==9;
    const float BannerW=FMath::Min(Id==60?425.f:Id==96?485.f:Id==7?518.f:650.f,W-350);
    const bool RecipeAction=Id==7 || Id==9 || (Id==6 && M->GetCurrentWave()==3);
    const float L=Id==60?W-BannerW-24:Low && !RecipeAction?FMath::Clamp(float(Anchor.X)-BannerW*.5f,20.f,W-BannerW-20.f):(W-BannerW)*.5f;
    const bool FirstRoll=Id==1 && M->GetCurrentWave()==0;
    const float Extra=FirstRoll?32.f:0.f;
    const float T=RecipeAction?74.f:(Id==31 || Id==60)?156.f:Low?FMath::Max(66.f,float((Aim.Min.Y-SafeOrigin.Y)/S)-197.f-Extra):
        Id==2720?H*.57f:OnMap && Anchor.Y<195?H-233.f:69.f;
    MenuRound(L,T,BannerW,102+Extra,17,Gold);
    MenuRound(L+2,T+2,BannerW-4,98+Extra,15,Ink);
    Txt(Stage.Title,L+14,T+10,BannerW-28,Gold,1.62f,true);
    Txt(Stage.Tip,L+14,T+56,BannerW-28,Cream,1.2f,true);
    if(FirstRoll)Txt(TEXT("Later, we'll visit the Shop for a better chance at stronger seeds."),L+14,T+89,BannerW-28,Mint,1.16f,true);
    return;
}
