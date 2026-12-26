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
            MenuRound(X,Y,232,PC->bTouchMode?188:160,26,Ink.CopyWithNewOpacity(.89f*Fade));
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
            Txt(PC->bTouchMode?TEXT("Pinch to zoom"):TEXT("Scroll to zoom in or out"),
                X+10,Y+119,212,Cream.CopyWithNewOpacity(Fade),1.12f,true);
            if(PC->bTouchMode)
                Txt(TEXT("Twist two fingers to rotate"),X+7,Y+148,218,Gold.CopyWithNewOpacity(Fade),1.02f,true);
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
        const int Round=M->GetCurrentWave();
        const bool Split=Round==1 || Round==5;
        bool Returning=false;
        TArray<FVector2D,TInlineAllocator<64>> Shown;
        for(int I=1;I<Trail.Num();++I)
        {
            if(FVector::Dist2D(Trail[I-1],M->GetActiveRoute()[4])<1.)Returning=true;
            const double Length=FVector::Dist2D(Trail[I],Trail[I-1])/CellSize;
            if(Length<.01)continue;
            if(Split && Returning!=(PC->ReturnRouteRound==Round)){Travel+=Length;continue;}
            const auto A=Screen(Trail[I-1]),B=Screen(Trail[I]);
            if(Travel<=Cursor && Cursor<Travel+Length)Bug=FMath::Lerp(A,B,(Cursor-Travel)/Length);
            const int N=FMath::Max(1,FMath::RoundToInt(Length));
            for(int K=0;K<N;++K)
            {
                const double U=(K+.52)/N;
                const auto Q=FMath::Lerp(A,B,U);
                if(Q.Y<65 || Q.Y>H-112 || Q.X<14 || Q.X>W-14)continue;
                if(Shown.ContainsByPredicate([&](const FVector2D& Other){return (Q-Other).SizeSquared()<22.*22.;}))continue;
                Shown.Add(Q);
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
        Textile(-1,X,T,Width,96);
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
    if(Id==2715 || Id==2716 || Id==2718)
    {
        Buttons.Reset();Hit(-1,-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight);
        DimBoard();
        auto SporeCard=[&]()
        {
            const bool Advanced=Id!=2715;
            const float Size=Advanced?476.f:390.f;
            const float CX=W*.5f,T=(H-Size)*.5f;
            Textile(-1,CX-405,T,810,Size);
            Txt(Stage.Title,CX-380,T+20,760,Gold,1.65f,true);
            Txt(Stage.Tip,CX-380,T+69,760,Cream,1.23f,true);
            if(Advanced)
            {
                if(PC->LessonView)DrawTexture(PC->LessonView.Get(),(CX-375)*S,(T+116)*S,750*S,225*S,0,0,1,1,FLinearColor::White,BLEND_Opaque);
                if(Id==2718)
                {
                    Txt(TEXT("Fire Coral hits the bug as it walks across."),CX-370,T+353,740,SporeTint,1.32f,true);
                    if(PC->LessonAge<2.2f)return;
                }
                else
                {
                    const bool Merged=PC->LessonFrame>=2.46f;
                    Txt(Merged?TEXT("Lion's Mane"):TEXT("Fire Coral    +    Violet Webcap"),CX-370,T+353,740,SporeTint,1.37f,true);
                    if(!PC->ReducedMotion && PC->LessonAge<3.4f)return;
                }
            }
            else
            {
                const FString Ids[]={M->Draft[0]->GetTowerId(),M->Draft[4]->GetTowerId(),TEXT("n000")};
                for(int J=0;J<3;++J)
                {
                    const float X=CX+(J-1)*247;
                    MenuRound(X-60,T+123,120,120,60,SporeTint);
                    MenuRound(X-56,T+127,112,112,56,Ink);
                    Portrait(Ids[J],X-52,T+131,104);
                    FString Name=M->GetTowerDisplayName(Ids[J]);
                    Name.RemoveFromEnd(TEXT(" Seed"));
                    Txt(Name,X-117,T+258,234,J==2?Gold:Cream,1.12f,true);
                }
                Txt(TEXT("+"),CX-153,T+155,59,Gold,2.14f,true);
                GuideArrow({CX+161,T+183},{1,0});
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
            Textile(-1,CX-405,T,810,486);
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
        Textile(-1,CX-411,T,822,384);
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
                MenuRound(X-D*.5f-3,T+175-D*.5f-3,D+6,D+6,D*.5f+3,Result?Gold:Row==2?OneShotPurple:Mint);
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
        Textile(-1,L,T,692,244);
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
        if(Page==3 && PC->SchoolRangeMix>.95f && M->CoachPlant.IsValid())
        {
            auto Foot=M->CoachPlant->GetActorLocation();
            Foot.Z=SeedSporeBoard::SoilZ+SeedSporeBoard::SoilTop+6.;
            const float Reach=M->CoachPlant->GetRange()*SeedSporeBoard::ModelScale;
            const auto Edge=Screen(Foot+FVector(Reach,0,0).RotateAngleAxis(Gardener->OrbitYaw,FVector::UpVector));
            GroundArc(Foot,Reach,Ink,7);
            GroundArc(Foot,Reach,Gold,3);
            const double PhaseFX=PC->ReducedMotion?.5:FMath::Fmod(double(PC->RangeTime),4.)*.25;
            const double Along=-1.18*FMath::Cos(PhaseFX*2.*PI);
            const auto BugPos=Screen(Foot+FVector(Along,-.42,0).RotateAngleAxis(Gardener->OrbitYaw,FVector::UpVector)*Reach);
            const bool Inside=Along*Along+.42*.42<=1.;
            const auto Source=Screen(Foot+FVector(0,0,SeedSporeBoard::Cell*.5));
            if(Inside)
            {
                const auto Spark=FMath::Lerp(Source,BugPos,FMath::Fmod(PC->RangeTime*1.25f,1.f));
                Line(Source,BugPos,Sky.CopyWithNewOpacity(.5f),3);
                MenuRound(Spark.X-6,Spark.Y-6,12,12,6,Gold);
            }
            Art(GatePortrait.IsEmpty()?FString(TEXT("Bug")):GatePortrait,BugPos.X-18,BugPos.Y-18,36,36);
            MenuRound(BugPos.X-58,BugPos.Y-54,116,30,12,Ink);
            Txt(Inside?TEXT("Firing!"):TEXT("Out of range"),BugPos.X-56,BugPos.Y-50,112,Inside?Mint:Gold,.95f,true);
            const FVector2D Anchor(Origin.X,Origin.Y+85*K);
            if(Edge.X<Anchor.X-10)
            {
                Line(Anchor,Edge,Ink,7);
                Line(Anchor,Edge,Gold,3);
                MenuRound(Edge.X-10,Edge.Y-10,20,20,10,Ink);
                MenuRound(Edge.X-7,Edge.Y-7,14,14,7,Gold);
            }
        }
        for(int I=1;I<PC->StatPages;++I)
        {
            const auto& P=CardParts[I];
            Hit(2731+I,Origin.X+K*P.X,Origin.Y+K*P.Y,K*P.W,K*P.H);
        }
        const float BW=FMath::Min(W-38,FMath::Max(850.f,Span+18)),L=(W-BW)*.5f,Top=(LessonStats.Max.Y-SafeOrigin.Y)/S+22;
        Textile(-1,L,Top,BW,111);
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
    if(Id==2714 || Id==2727)
    {
        Buttons.Reset();
        Hit(-1,-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight);
        DimBoard();
        const bool Family=Id==2727;
        const float CX=W*.5f,Size=Family?388.f:250.f,T=(H-Size)*.5f;
        Textile(-1,CX-486,T,972,Size);
        Txt(Stage.Title,CX-455,T+19,910,Gold,1.68f,true);
        Txt(Stage.Tip,CX-455,T+68,910,Cream,1.32f,true);
        if(Family)
        {
            FString FamilyId=TEXT("h001");
            for(int J=0;J<6;++J)
            {
                const float X=CX+(J-2.5f)*151.f,D=50+J*11.f;
                const auto Tint=SeedTints[J];
                MenuRound(X-60,T+111,120,120,60,Tint);
                MenuRound(X-55,T+116,110,110,55,Ink);
                Portrait(FamilyId,X-D/2,T+171-D/2,D);
                FCanvasTileItem White(FVector2D::ZeroVector,FVector2D(1,1),FLinearColor::White);
                for(int I=0;I<=J;++I)
                {
                    const FVector2D P(X+14*(I-.5*J),T+246);
                    const auto A=(P-FVector2D(0,8))*S,B=(P+FVector2D(0,8))*S;
                    FCanvasTriangleItem L(A,B,(P-FVector2D(5,0))*S,White.Texture);
                    FCanvasTriangleItem R(B,A,(P+FVector2D(5,0))*S,White.Texture);
                    L.SetColor(Tint); R.SetColor(Tint*.72f);
                    Canvas->DrawItem(L);Canvas->DrawItem(R);
                }
                ButtonText(SeedSporeGrades::Labels[J],X-72,T+265,144,Tint,1.09f,true);
                FString Higher;
                if(J<5 && M->GetReferenceData()->TryResolveEqualMerge(FamilyId,2,Higher))FamilyId=Higher;
            }
        }
        else Txt(TEXT("Check the Field Guide for more details."),CX-455,T+114,910,Mint,1.3f,true);
        const float Y=T+Size-80;
        const bool Hot=Hit(Id,CX-108,Y,216,58);
        LeafKey(3,CX-108,Y,216,58,Hot);
        ButtonText(TEXT("Close"),CX-108,Y+14,216,Ink,1.44f,true);
        return;
    }
    if(Id==2728)
    {
        const float Age=Now-PC->SporeDiscoveryAt;
        const bool Found=Age>=1.05f;
        const float Beat=Found?Age-1.05f:Age;
        const float Pop=PC->ReducedMotion?1.f:.56f+.44f*FMath::SmoothStep(0.f,.14f,Beat)
            +.12f*FMath::Sin(PI*FMath::Clamp((Beat-.07f)/.28f,0.f,1.f));
        if(!Found)
        {
            Word(TEXT("SporeQuestion"),{W*.5,H*.44},434*Pop,1-FMath::SmoothStep(.84f,1.05f,Age));
            return;
        }
        for(int Slot:{0,4})
        {
            if(!M->Draft.IsValidIndex(Slot) || !M->Draft[Slot].IsValid())continue;
            const FVector Point=M->Draft[Slot]->GetActorLocation();
            const auto P=Screen(Point);
            const double Radius=(Screen(Point+FVector(.5*SeedSporeBoard::Cell,0,0))-P).Size();
            if(!PC->ReducedMotion && Beat<1.067f)Motion(EFx::Luck,P,Radius*4.2f,Beat*.9375f);
            GuideArrow({P.X-Radius-8,P.Y},{1,0});
            GuideArrow({W-195,H*.203+Slot*H*.132},{1,0});
        }
        Word(TEXT("SporeDiscovery"),{W*.32,H*.43},488*Pop,1.f);
        if(Beat>.82f)
        {
            const float X=W*.32f-92,Y=H*.56f;
            const bool Hot=Hit(Id,X,Y,185,64);
            LeafKey(3,X,Y,185,64,Hot);
            ButtonText(TEXT("Next"),X,Y+16,185,Ink,1.42f,true);
        }
        return;
    }
    if(Id==2726)
    {
        const int Page=PC->RingPage;
        // Let the watering finish, the keeper move clear and the roll label fade.
        if(Page<=1 && Now-PC->SproutAt<1.18)return;

        const int Slot=Page==2?4:Page==3?1:0;
        const auto Tint=SeedTints[Page==2?1:Page==3?0:2];
        if(M->Draft.IsValidIndex(Slot) && M->Draft[Slot].IsValid())
        {
            const FVector Point=M->Draft[Slot]->GetActorLocation();
            const auto Pos=Screen(Point);
            const double Span=(Screen(Point+FVector(.5*SeedSporeBoard::Cell,0,0))-Pos).Size();
            if(Pos.Y<211+Span || Pos.Y+Span*.8+45>H)return;
            GuideArrow({Pos.X-Span-9,Pos.Y},{1,0});
            MenuRound(Pos.X+Span+14,Pos.Y-18,132,36,14,Ink);
            ButtonText(Page==2?TEXT("Uncommon"):Page==3?TEXT("Common"):TEXT("Rare"),Pos.X+Span+18,Pos.Y-11,124,Tint,1.13f,true);
        }
        const double IconY=H*.203+Slot*H*.132;
        GuideArrow({W-195,IconY},{1,0});
        const float L=W*.5f-387;
        Textile(-1,L,75,774,103);
        Txt(Stage.Title,L+14,87,562,Tint,1.53f,true);
        Txt(Stage.Tip,L+12,132,573,Cream,1.15f,true);
        const bool Hot=Hit(Id,L+596,94,153,63);
        LeafKey(3,L+596,94,153,63,Hot);
        ButtonText(TEXT("Next"),L+602,110,141,Ink,1.33f,true);
        return;
    }
    if(Id==2724)
    {
        Spotlight(GardenX+101,LifeY-31,106,26,false,.72f,17.f);
        GuideArrow({GardenX+220,LifeY-31},{-1,0});
    }
    if(Id==2709 || Id==2717 || Id==2724 || Id==2725)
    {
        const float Span=FMath::Min(788.f,W-44);
        const auto At=Aim.bIsValid?(Aim.GetCenter()-SafeOrigin)/S:FVector2D(W*.5,H-60);
        const float L=FMath::Clamp(float(At.X)-Span*.5f,20.f,W-Span-20.f);
        const float Top=Id!=2709?74.f:At.Y-(Aim.bIsValid?Aim.GetSize().Y/(2*S):44)-200;
        if(Aim.bIsValid)GuideArrow({At.X,Top+188},{0,1});
        Textile(-1,L,Top,Span,102);
        Txt(Stage.Title,L+15,Top+12,Span-194,Gold,1.5f,true);
        Txt(Stage.Tip,L+15,Top+56,Span-194,Cream,1.14f,true);
        const bool Hot=Hit(Id,L+Span-163,Top+20,148,62);
        LeafKey(3,L+Span-163,Top+20,148,62,Hot);
        ButtonText(TEXT("Next"),L+Span-154,Top+37,130,Ink,1.28f,true);
        return;
    }
    if(Id==17 && M->CoachPlant.IsValid())
    {
        const FVector P=M->CoachPlant->GetActorLocation();
        const double R=SeedSporeBoard::Cell*.52;
        FBox2D Crop(ForceInit);
        Crop+=Screen(P-FVector(R,R,-R))*S+SafeOrigin;
        Crop+=Screen(P+FVector(R,R,0))*S+SafeOrigin;
        Buttons.Emplace(Crop,2702);
    }
    if(LessonPortrait.bIsValid)Aim=LessonPortrait;
    const bool OnMap=Id>=2700 && Id<=2702;
    const bool OnBar=Id>=10 && Id<=14;
    if(OnMap)
    {
        constexpr double R=SeedSporeBoard::Cell*.5;
        FVector Site=Stage.Point;
        if(Id==2700)Site.Z=SeedSporeBoard::SoilZ+SeedSporeBoard::Cell*.031;
        const FVector2D Corners[]={Screen(Site+FVector(-R,-R,0)),Screen(Site+FVector(R,-R,0)),
                                   Screen(Site+FVector(R,R,0)),Screen(Site+FVector(-R,R,0))};
        Aim=FBox2D(ForceInit);
        for(const auto& Point:Corners)Aim+=SafeOrigin+Point*S;
        if(Id==2702)Aim.Min.Y-=Aim.GetSize().Y*.7;
        if(Id==2700)PlantMarker(Site);
    }
    // A player can look anywhere without losing the prompt for the next world target.
    if(PC->LessonManual && (OnMap || Id==2720))
    {
        if(!Aim.bIsValid || Aim.Max.X<=0 || Aim.Min.X>=BackdropX || Aim.Max.Y<=0 || Aim.Min.Y>=BackdropY)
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
        const bool RecipeStep=(RoundFX==2 || RoundFX==3 || RoundFX==5);
        if(Id==60)GuideArrow({Center.X,Center.Y+Half.Y+12},{0,-1});
        else if(Id==96)GuideArrow({Center.X,Center.Y-Half.Y-12},{0,1});
        else if(OnBar)
        {
            // Let the actual seed pulse. Leave the rest of the roll visible for comparison.
            GuideArrow({Center.X-Half.X-110,Center.Y},{1,0});
        }
        else if(Id==64 || Id==2)
        {
            Spotlight(Center.X,Center.Y,Half.X+2,Half.Y+2,false,.75f,16.f);
            GuideArrow({Center.X+Half.X+12,Center.Y},{-1,0});
        }
        else if(Id==17)
        {
            Spotlight(Center.X,Center.Y,Half.X+3,Half.Y+3,false,.76f,16.f);
            GuideArrow({Center.X,Center.Y-Half.Y-10},{0,1});
        }
        else if((RecipeStep && (Id==9 || Id==6)) || (RoundFX==4 && Id==7))
            GuideArrow({Center.X,Center.Y-Half.Y-10},{0,1});
        else if(OnMap || Id==2720)
        {
            if(!Tile)Spotlight(Center.X,Center.Y,Half.X+5,Half.Y+5,true);
            if(!Tile)GuideArrow({Center.X+Half.X+10,Center.Y},{-1,0});
        }
        else
        {
            // Only this control stays lit. The entire dock used to sit below the shade.
            const bool Header=Id==31 || Id==75;
            const float RY=Header?24.5f:Half.Y;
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
        Textile(-1,W*.5f-199,Top,398,53);
        Txt(Stage.Title,W*.5f-187,Top+11,374,Gold,1.4f,true);
        return;
    }
    const bool Low=Id==64 || Id==2 || Id==96 || Id==61 || Id==1 || Id==6 || Id==7 || Id==9;
    const float BannerW=FMath::Min(Id==60?425.f:Id==96?485.f:Id==7?518.f:650.f,W-350);
    const bool RecipeAction=Id==17 || Id==7 || Id==9 || (Id==6 && M->GetCurrentWave()==3);
    const float L=(Id==64 || Id==2)?FMath::Min(GardenX+GardenWidth+106.f,W-BannerW-20.f):Id==60?W-BannerW-24:Low && !RecipeAction?FMath::Clamp(float(Anchor.X)-BannerW*.5f,20.f,W-BannerW-20.f):(W-BannerW)*.5f;
    const bool FirstRoll=Id==1 && M->GetCurrentWave()==0;
    const float Extra=FirstRoll?32.f:0.f;
    const float T=(Id==64 || Id==2)?FMath::Max(280.f,LifeY-122.f):RecipeAction?74.f:(Id==31 || Id==60 || Id==75)?156.f:Low?FMath::Max(66.f,float((Aim.Min.Y-SafeOrigin.Y)/S)-197.f-Extra):
        Id==2720?H*.57f:OnMap && Anchor.Y<195?H-233.f:69.f;
    Textile(-1,L,T,BannerW,102+Extra);
    Txt(Stage.Title,L+14,T+10,BannerW-28,Gold,1.62f,true);
    Txt(Stage.Tip,L+14,T+56,BannerW-28,Cream,1.2f,true);
    if(FirstRoll)Txt(TEXT("Later, you can upgrade your garden for better seed odds."),L+14,T+89,BannerW-28,Mint,1.16f,true);
    return;
}
