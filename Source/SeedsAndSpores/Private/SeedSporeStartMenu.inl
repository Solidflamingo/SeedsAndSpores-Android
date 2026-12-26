    using EPage=ASeedSporeDefenseController::EFront;
    // The garden illustration completely covers the arena. Warm the scene back up under the fade.
    const bool HideArena=!PC->FromRun && PC->Front!=EPage::Playing &&
        (PC->Front!=EPage::Entering || FPlatformTime::Seconds()-PC->MenuChanged<.85);
    if(HideArena!=HidMenuWorld)
    {
        UGameplayStatics::SetEnableWorldRendering(this,!HideArena);
        HidMenuWorld=HideArena;
    }
    if(PC->Front!=EPage::Playing)
    {
        auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>();
        if(!Audio)return;
        if(!PC->FromRun && PC->MenuEpoch==0)
        {
            auto Still=[](const TCHAR* File)->UTexture2D*
            {
                TArray<uint8> Bytes;
                if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Data")/File)))return nullptr;
                return FImageUtils::ImportBufferAsTexture2D(Bytes);
            };
            static bool StudioShown=false;
            if(!StudioShown)
            {
                static double Began=0.;
                if(!Began)
                {
                    MenuFrame=Still(TEXT("SolidFlamingo.png"));
                    Began=FPlatformTime::Seconds();
                }
                const float U=float(FPlatformTime::Seconds()-Began);
                if(MenuFrame && U<1.95f)
                {
                    Hit(-1,-200,-200,W+400,H+400);
                    Rect(-200,-200,W+400,H+400,C(TEXT("08221f")));
                    const float Alpha=FMath::SmoothStep(0.f,.38f,U)*(1-FMath::SmoothStep(1.48f,1.95f,U));
                    const float Span=H*S*(PC->ReducedMotion?.68f:.64f+.04f*FMath::SmoothStep(0.f,1.8f,U));
                    static bool Called=false;
                    if(!Called && U>=.46f)
                    {
                        Called=true;
                        Audio->GardenSound(TEXT("FlamingoHello"));
                    }
                    const float Nod=PC->ReducedMotion?0.f:FMath::Clamp((U-.36f)/.72f,0.f,1.f);
                    const float Bob=FMath::Square(FMath::Sin(PI*Nod));
                    const float Bank=4.f*FMath::Sin(2*PI*Nod)*Bob;
                    DrawTexture(MenuFrame,(W*S-Span)*.5f,(H*S-Span)*.5f-Span*.028f*Bob,Span,Span,0,0,1,1,
                        FLinearColor::White.CopyWithNewOpacity(Alpha),BLEND_Translucent,1.f,false,Bank,FVector2D(.5,.76));
#if !UE_BUILD_SHIPPING
                    static bool ShotLogo=false;
                    if(!ShotLogo && U>.82f && FParse::Param(FCommandLine::Get(),TEXT("GardenMenuCheck")))
                    {
                        ShotLogo=true;
                        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Studio.png")),true,false);
                    }
#endif
                    return;
                }
                StudioShown=true;
            }
            TriedMenu=true;
            MenuFrame=Still(TEXT("FeltGarden.png"));
            Wordmark=Still(TEXT("Wordmark.png"));
            Icons.Add(TEXT("SproutLeft"),Still(TEXT("Sprout0.png")));
            Icons.Add(TEXT("SproutRight"),Still(TEXT("Sprout1.png")));
            Icons.Add(TEXT("Sunpool"),Still(TEXT("Sunpool.png")));
            Audio->SetMenuMusic(true);
            Audio->BeginTitleTrack();
            TrackAt=PC->MenuChanged=PC->MenuEpoch=FPlatformTime::Seconds();
        }
        const double Clock=FPlatformTime::Seconds();
        const bool Entering=PC->Front==EPage::Entering;
        const float TimeIn=float(Clock-PC->MenuChanged);
        const float MenuOpacity=Entering?1.f-FMath::SmoothStep(0.f,.23f,TimeIn):1.f;
        const float Flutter=Entering&&!PC->ReducedMotion?FMath::SmoothStep(0.f,.16f,TimeIn)*(1-FMath::SmoothStep(1.12f,1.65f,TimeIn)):0.f;
        int32 MenuX=0,MenuY=0;
        PC->GetViewportSize(MenuX,MenuY);
        const float FullW=FMath::Max(MenuX,Canvas->SizeX)+2.f,FullH=FMath::Max(MenuY,Canvas->SizeY)+2.f;
        const float Left=-SafeOrigin.X-1.f,Up=-SafeOrigin.Y-1.f;

        const float Age=PC->FromRun?10.f:float(Clock-PC->MenuEpoch);
        const bool Intro=PC->Front==EPage::Title && Age<.85f && !PC->ReducedMotion;
        if(!PlayedBloom && !PC->FromRun && Age>=.32f)
        {
            PlayedBloom=true;
            if(Intro && Age<.72f) Audio->GardenSound(TEXT("LogoBloom"));
        }
        const float TrackAge=TrackAt?float(Clock-TrackAt):0.f;
        if(!PC->FromRun && !Entering) Audio->UpdateTitleIntro(TrackAge);
        const float Pulse=PC->ReducedMotion?0.f:.5f+.5f*FMath::Sin(TrackAge*1.55f);
        const bool Solo=PC->Front==EPage::Solo || (Entering && !M->bSchool && !M->IsGardenRace());
        const bool Title=PC->Front==EPage::Title || (Entering && M->bSchool);
        const bool Multi=PC->Front==EPage::Multi || (Entering && M->IsGardenRace());
        const float L=W*.035f, D=397.f;
        const float Top=(H-566)*.5f-((Title || Solo)?20.f:0.f)+FMath::Min(36.f,20.f+.16f*(H-620.f));
        Hit(-1,-100,-100,W+200,H+200);
        if(!PC->FromRun)
        {
            auto* Backdrop=MenuFrame.Get();
            Rect(-150,-150,W+300,H+300,Ink);
            const float GardenFade=PC->ReducedMotion?1.f:FMath::SmoothStep(0.f,.48f,TrackAge);
            if(Backdrop)
            {
                const float Ratio=float(Backdrop->GetSizeX())/Backdrop->GetSizeY();
                const float TimeFX=PC->ReducedMotion?0.f:TrackAge;
                const float Enter=Entering&&!PC->ReducedMotion?FMath::SmoothStep(0.f,1.90f,TimeIn):0.f;
                const float Drift=PC->ReducedMotion?0.f:.5f+.5f*FMath::Sin(TimeFX*.142f);
                const float BaseW=FMath::Max(FullW,FullH*Ratio)*(1.036f+.028f*Drift);
                const float BaseH=BaseW/Ratio;
                // Pin the camera move to the pot centre across phone and tablet crops.
                const float CoverW=BaseW*(1.f+Enter*.36f),CoverH=CoverW/Ratio;
                const float X0=Left+(FullW-BaseW)*.695f+FullW*.014f*FMath::Sin(TimeFX*.174f);
                const float Y0=Up+(FullH-BaseH)*.50f+FullH*.014f*FMath::Sin(TimeFX*.121f);
                const float U=FMath::Lerp(X0+.6875f*BaseW,Left+.58f*FullW,Enter)-.6875f*CoverW;
                const float V=FMath::Lerp(Y0+.497f*BaseH,Up+.50f*FullH,Enter)-.497f*CoverH;
                const float Day=.5f+.5f*FMath::Cos(TimeFX*.153f);
                const auto Light=FMath::Lerp(FLinearColor(.74f,.70f,.92f,1),FLinearColor(1.04f,.99f,.92f,1),Day);
                DrawTexture(Backdrop,U,V,CoverW,CoverH,0,0,1,1,Light.CopyWithNewOpacity(GardenFade),BLEND_Translucent);
                // Follow the same crop and entrance zoom as the pot. Pivots are in artwork space.
                const float Breeze=PC->ReducedMotion?0.f:TimeFX;
                const float Gust=FMath::Sin(Breeze*1.41f)+.29f*FMath::Sin(Breeze*2.39f);
                const float Sun=.5f+.5f*FMath::Sin(Breeze*.62f);
                auto Leaf=[&](const TCHAR* Name,float X,float Y,FVector2D Pivot,float Tilt,float Shine)
                {
                    if(auto* Cut=Icons.FindRef(Name).Get())
                    {
                        const float LX=U+CoverW*(X/1920.f),LY=V+CoverH*(Y/960.f);
                        const float Width=CoverW*.2f,Height=CoverH*.25f;
                        DrawTexture(Cut,LX-CoverW*.002f,LY+CoverH*.008f,Width,Height,0,0,1,1,
                            FLinearColor(.009f,.023f,.016f,.26f*GardenFade),BLEND_Translucent,1,false,Tilt,Pivot);
                        DrawTexture(Cut,LX,LY,Width,Height,0,0,1,1,
                            (Light*Shine).CopyWithNewOpacity(GardenFade),BLEND_Translucent,1,false,Tilt,Pivot);
                    }
                };
                Leaf(TEXT("SproutLeft"),928,144,{341./384.,160./240.},2.25f*Gust+5*Flutter*FMath::Sin(16*TimeIn),.98f+.09f*Sun);
                Leaf(TEXT("SproutRight"),1312,72,{59./384.,191./240.},
                    PC->ReducedMotion?0.f:1.85f*FMath::Sin(Breeze*1.41f-.63f)+.46f*FMath::Sin(Breeze*2.2f)-5*Flutter*FMath::Sin(16*TimeIn-.6f),1.09f-.09f*Sun);
                if(auto* Pool=Icons.FindRef(TEXT("Sunpool")).Get())
                {
                    // Warm window light across the leaves and a softer bounce from the clay.
                    DrawTexture(Pool,U+CoverW*(.435f+.088f*FMath::Sin(Breeze*.39f)),V-CoverH*.34f,
                        CoverW*.62f,CoverH*1.12f,0,0,1,1,FLinearColor(1.f,.76f,.34f,(.038f+.047f*Sun)*GardenFade),BLEND_Translucent);
                    DrawTexture(Pool,U+CoverW*.495f,V+CoverH*.39f,CoverW*.33f,CoverH*.47f,
                        0,0,1,1,FLinearColor(1.f,.46f,.15f,(.026f+.035f*Sun)*GardenFade),BLEND_Translucent);
                }
            }
            // Joined triangles interpolate opacity without overlapping translucent strips.
            TArray<FCanvasUVTri> Shade;
            Shade.Reserve(24);
            auto TintAt=[&](float U){return Ink.CopyWithNewOpacity(MenuOpacity*.51f*(1.f-FMath::SmoothStep(.22f,.81f,U)));};
            for(int J=0;J<12;++J)
            {
                const float U=J/12.f,V=(J+1)/12.f;
                const float X0=Left+FullW*.63f*U,X1=Left+FullW*.63f*V;
                FCanvasUVTri A{},B{};
                A.V0_Pos={X0,Up}; A.V1_Pos={X1,Up}; A.V2_Pos={X0,Up+FullH};
                B.V0_Pos=A.V2_Pos; B.V1_Pos=A.V1_Pos; B.V2_Pos={X1,Up+FullH};
                A.V0_Color=A.V2_Color=B.V0_Color=TintAt(U);
                A.V1_Color=B.V1_Color=B.V2_Color=TintAt(V);
                Shade.Add(A); Shade.Add(B);
            }
            FCanvasTileItem WhiteTile(FVector2D::ZeroVector,FVector2D(1,1),FLinearColor::White);
            FCanvasTriangleItem Gradient(Shade,WhiteTile.Texture);
            Gradient.BlendMode=SE_BLEND_Translucent;
            Canvas->DrawItem(Gradient);
            const float Rise=Intro?FMath::SmoothStep(.02f,.38f,Age):1.f;
            const float Pop=1.f;
            const float LogoAlpha=MenuOpacity*FMath::SmoothStep(0.f,.7f,Rise);
            const float LW=(D+38+4*Pulse)*FMath::Max(.001f,Pop);
            if(Rise>0)
            {
            if(Wordmark) DrawTexture(Wordmark,(L+D*.5f-LW*.5f)*S,(Top+102-LW*.222f-Pulse)*S,LW*S,LW*.444f*S,0,0,1,1,FLinearColor::White.CopyWithNewOpacity(LogoAlpha),BLEND_Translucent);
            else Txt(TEXT("Seeds & Spores"),L,Top+90,D,Gold.CopyWithNewOpacity(LogoAlpha),2.6f,true);
            }
        }
        else
        {
            int32 FullX=0,FullY=0;
            PC->GetViewportSize(FullX,FullY);
            DrawRect(Ink.CopyWithNewOpacity(.82f),-SafeOrigin.X-2,-SafeOrigin.Y-2,
                FMath::Max(FullX,Canvas->SizeX)+4,FMath::Max(FullY,Canvas->SizeY)+4);
        }
        const float CX=PC->FromRun?(W-D)*.5f:L;
        const float StartY=PC->FromRun?(H-320)*.5f:Top+221;
        const float B=StartY-(Solo?72.f:0.f);
        // Move the complete key as a unit. Leave the touch targets anchored to the layout.
        auto MenuNudge=[&](int32 Row)->float
        {
            if((!Title && !Solo) || PC->FromRun || PC->ReducedMotion)return 0.f;
            const float Drift=Age*2.9f-Row*1.37f;
            return FMath::SmoothStep(.8f,1.6f,Age)*
                (1.85f*FMath::Sin(Drift)+.62f*FMath::Sin(Drift*2.7f));
        };
        auto MenuButton=[&](int Id,int Row,const TCHAR* Label,const TCHAR* Pic,bool Highlight=false,const FString& Sub=FString())
        {
            const float Arrival=Intro?FMath::SmoothStep(.04f,.36f,Age-Row*.026f):MenuOpacity;
            if(Arrival<=0)return;
            auto Tint=[Arrival](FLinearColor Col){Col.A*=Arrival;return Col;};
            const float T=B+Row*((Title || Solo)?72:91);
            const float Inset=0.f;
            if(Id==3019)
            {
                // Disabled modes have no hit area, pressed pose or chevron.
                const float Depth=(Title || Solo)?66.f:78.f;
                const float V=T-((Title || Solo)?6.f:0.f);
                const auto Muted=Tint(C(TEXT("d2d4c8")));
                Textile(2,CX+Inset,T,D-2*Inset,Depth,Tint(FLinearColor(.59f,.65f,.66f)));
                MenuRound(CX+19+Inset,V+15,45,45,22,Tint(C(TEXT("303638"))));
                const float LockX=CX+41+Inset;
                MenuRound(LockX-9,V+24,18,23,9,Muted);
                MenuRound(LockX-5,V+28,10,14,5,Tint(C(TEXT("303638"))));
                MenuRound(LockX-13,V+35,26,17,4,Muted);
                MenuRound(LockX-2,V+40,4,7,2,Tint(C(TEXT("303638"))));
                ButtonText(Label,CX+85,V+(Sub.IsEmpty()?24:12),D-140,Muted,1.58f);
                if(!Sub.IsEmpty())Txt(Sub,CX+86,V+43,D-125,Muted,1.0f);
                return;
            }
            const bool Over=Arrival>.45f && Hit(Id,CX,T,D,(Title || Solo)?66:80);
            const bool Held=Mobile?(PC->bContact[0] && PC->TouchCommand==Id && !PC->bGesture):Over && PC->IsInputKeyDown(EKeys::LeftMouseButton);
            const float V=T+(Held?4:Over?-2:0)-((Title || Solo)?6:0);
            const auto Letter=Highlight?C(TEXT("331a09")):Cream;
            const float KeyLeft=CX+MenuNudge(Row);
            LeafKey(Highlight?3:0,KeyLeft+Inset,V+((Title || Solo)?6:0),D-2*Inset,(Title || Solo)?66:78,Over,Arrival);
            MenuRound(KeyLeft+19+Inset,V+15,45,45,22,Tint(Ink.CopyWithNewOpacity(Highlight?.9f:.55f)));
            Art(Pic,KeyLeft+23+Inset,V+19,37,37,Tint(FLinearColor::White));
            ButtonText(Label,KeyLeft+85,V+(Sub.IsEmpty()?24:12),D-140,Tint(Letter),1.58f);
            if(!Sub.IsEmpty())Txt(Sub,KeyLeft+86,V+43,D-125,Tint(Highlight?Ink:Mint),1.0f);
            const float End=KeyLeft+D-33-Inset+(Over?4:0);
            Line({End-6,V+28},{End+3,V+37},Tint(Letter),3);
            Line({End+3,V+37},{End-6,V+46},Tint(Letter),3);
        };
        auto Header=[&](const TCHAR* Label){Txt(Label,CX,B-4,D,Gold,1.55f,true);};
        auto Back=[&](){
            const bool Over=Hit(3004,CX+105,B+277,D-210,53);
            LeafKey(0,CX+105,B+277,D-210,51,Over,MenuOpacity);
            ButtonText(TEXT("Back"),CX+105,B+291,D-210,Cream,1.2f,true);
        };
        if(MenuOpacity>0.f)switch(Title?EPage::Title:PC->Front)
        {
        case EPage::Title:
            MenuButton(3001,0,TEXT("Single Player"),TEXT("Sprig"),true);
            MenuButton(3002,1,TEXT("Multiplayer"),TEXT("Petal"));
            MenuButton(3025,2,TEXT("Help"),TEXT("Book"));
            if(PC->InviteTutorial && !Entering)
            {
                const float TX=W-258,TY=H-88;
                const bool Glow=MenuOpacity>.45f && Hit(3017,TX,TY,232,65);
                LeafKey(0,TX,TY,232,65,Glow,MenuOpacity);
                Art(TEXT("Book"),TX+14,TY+13,38,38,Cream.CopyWithNewOpacity(MenuOpacity));
                ButtonText(TEXT("Tutorial"),TX+58,TY+18,163,Cream.CopyWithNewOpacity(MenuOpacity),1.58f,true);
            }
            for(int J=0;J<(PC->bAppleLayout?1:2);++J)
            {
                const float Width=PC->bAppleLayout?D:(D-10)*.5f;
                const float FooterLeft=CX+J*(Width+10),V=B+216;
                const bool Hot=MenuOpacity>.45f && Hit(J?3015:3003,FooterLeft,V,Width,55);
                const float U=FooterLeft+MenuNudge(4+J);
                LeafKey(J?6:0,U,V,Width,55,Hot,MenuOpacity);
                if(!J)Art(TEXT("Sun"),U+12,V+12,30,30,Cream.CopyWithNewOpacity(MenuOpacity));
                ButtonText(J?TEXT("Quit"):TEXT("Settings"),U+(J?5:44),V+15,Width-(J?10:54),Cream.CopyWithNewOpacity(MenuOpacity),1.22f,true);
            }
            break;
        case EPage::Entering:
        case EPage::Solo:
        case EPage::Multi:
            if(Multi)
            {
                if(!LocalRoom)
                {
                    MenuButton(3040,0,TEXT("Host Race"),TEXT("Sun"),true,TEXT("Local network   /   2 to 8 players"));
                    MenuButton(3041,1,TEXT("Join Race"),TEXT("Petal"),false,TEXT("Same Wi-Fi or wired network"));
                    MenuButton(3026,2,TEXT("Practice"),TEXT("Sprig"),false,TEXT("Solo   /   40 waves   /   4x"));
                    if(!Entering)Back();
                }
                else if(!Entering)
                {
                    auto& R=*LocalRoom;
                    const float LW=FMath::Min(680.f,W-60),LX=(W-LW)*.5f,LY=(H-492)*.5f;
                    Rect(0,0,W,H,Ink.CopyWithNewOpacity(.62f));
                    Panel(LX,LY,LW,492,false);
                    auto KeyLan=[&](int ID,FString SLabel,float X,float Y0,float Span,bool Main=false){
                        const bool Active=ID>0 && Hit(ID,X,Y0,Span,48);
                        LeafKey(ID<=0?7:Main?3:0,X,Y0,Span,47,Active);
                        ButtonText(SLabel,X+6,Y0+13,Span-12,Main?Ink:Cream,1.16f,true);
                    };
                    Heading(R.Hosting?TEXT("Host Race"):TEXT("Join Race"),LX+10,LY+37,LW-20,1.68f);
                    KeyLan(3049,TEXT("Back"),LX+22,LY+417,145);
                    if(!R.Problem.IsEmpty())Heading(R.Problem,LX+20,LY+202,LW-40,1.35f);
                    else if(R.Looking)
                    {
                        Txt(TEXT("Nearby hosts"),LX+24,LY+83,280,Gold,1.3f,true);
                        if(!R.Found.Num())Txt(TEXT("Searching on this network…"),LX+24,LY+153,280,Cream,1.f,true);
                        for(int J=0;J<R.Found.Num();++J)KeyLan(3050+J,R.Found[J],LX+28,LY+132+J*62,270);
                        const float KX=LX+LW-324;
                        Txt(R.Digits.IsEmpty()?TEXT("Or enter the host IP"):R.Digits,KX,LY+84,300,Cream,1.25f,true);
                        for(int J=0;J<12;++J)
                        {
                            int N=J==9?10:J==10?0:J==11?11:J+1;
                            KeyLan(3060+N,N==11?TEXT("Del"):N==10?TEXT("."):FString::FromInt(N),KX+102*(J%3),LY+132+65*(J/3),92);
                        }
                        KeyLan(3072,TEXT("Join"),KX,LY+417,296,true);
                    }
                    else
                    {
                        Txt(FString::Printf(TEXT("%s   /   %d of 8   /   40 waves at 4x"),*R.Address,R.Players()),LX+20,LY+65,LW-40,Cream,1.16f,true);
                        for(int J=1;J<=8;++J)
                        {
                            const float PX=LX+32+(J-1)%2*(LW*.5f-4),PY=LY+111+(J-1)/2*60;
                            if(J==R.Seat || R.Live(J))
                            {
                                const bool Set=J==R.Seat?R.Ready:R.Peers[J]->Ready!=0;
                                SeatIcon(J,PX,PY,42);
                                Txt(FString::Printf(TEXT("Player %d%s"),J,J==R.Seat?TEXT("  (you)"):TEXT("")),PX+53,PY+10,145,FGardenLocalRoom::Colour(J),1.13f);
                                Txt(J==1?TEXT("Host"):Set?TEXT("Ready"):TEXT("Waiting"),PX+205,PY+11,85,Set?Mint:Gold,1.f);
                            }
                            else Txt(TEXT("Open"),PX+53,PY+11,155,Dim,.97f);
                        }
                        Txt(R.Hosting?TEXT("Keep this device connected for the whole race."):R.Seat?TEXT("The host starts once everyone is ready."):TEXT("Connecting…"),LX+22,LY+363,LW-44,Mint,1.1f,true);
                        if(R.Hosting)KeyLan(R.CanStart()?3042:0,TEXT("Start Race"),LX+LW-272,LY+417,248,R.CanStart());
                        else if(R.Seat)KeyLan(3043,R.Ready?TEXT("Cancel"):TEXT("Ready"),LX+LW-272,LY+417,248,!R.Ready);
                    }
                }
            }
            else
            {
                MenuButton(3005,1,TEXT("Easy"),TEXT("Sprig"),true);
                MenuButton(3006,2,TEXT("Medium"),TEXT("Petal"));
                MenuButton(3019,3,TEXT("Hard"),TEXT("Sparkle"));
                for(int J=0;J<2;++J)
                {
                    const float Half=(D-10)*.5f;
                    const float X=CX+J*(Half+10), V=B+216;
                    const bool Hot=Hit(J?3003:3018,X,V,Half,60);
                    const float U=X+MenuNudge(4+J);
                    LeafKey(0,U,V,Half,60,Hot,MenuOpacity);
                    Art(J?TEXT("Sun"):TEXT("Book"),U+13,V+14,31,31,Cream.CopyWithNewOpacity(MenuOpacity));
                    ButtonText(J?TEXT("Settings"):TEXT("History"),U+47,V+17,Half-55,Cream.CopyWithNewOpacity(MenuOpacity),1.24f,true);
                }
                const bool Over=Hit(3004,CX+105,B+356,D-210,51);
                const float BackX=CX+105+MenuNudge(6);
                LeafKey(6,BackX,B+356,D-210,51,Over,MenuOpacity);
                ButtonText(TEXT("Back"),BackX,B+369,D-210,Cream.CopyWithNewOpacity(MenuOpacity),1.2f,true);
            }
            break;
        case EPage::History:
        {
#include "SeedSporeRunBookHUD.inl"
            break;
        }
        case EPage::Options:
            Header(TEXT("Settings"));
            for(int J=0;J<4;++J)
            {
                const float T=B+37+59*J;
                Frame(CX,T,D,54,Ink,Brass);
                Txt(J==0?TEXT("Music"):J==1?TEXT("Effects"):J==2?TEXT("Menu motion"):TEXT("Path arrows"),CX+16,T+16,131,Cream,1.18f);
                if(J>=2)
                {
                    const bool Over=Hit(J==2?3014:3016,CX,T,D,54);
                    LeafKey(2,CX+250,T+6,134,42,Over);
                    ButtonText((J==2?!PC->ReducedMotion:PC->ShowPathArrows)?TEXT("On"):TEXT("Off"),CX+250,T+16,134,Gold,1.18f,true);
                    continue;
                }
                for(int K=0;K<2;++K)
                {
                    const float U=CX+155+K*178;
                    const bool Over=Hit(3010+J*2+K,U-5,T,66,54);
                    LeafKey(0,U,T+7,54,40,Over);
                    ButtonText(K?TEXT("+"):TEXT("-"),U,T+14,54,Cream,1.42f,true);
                }
                for(int K=0;K<5;++K)MenuRound(CX+219+K*22,T+14,16,26,7,K<(J?Audio->EffectsLevel:Audio->MusicLevel)?Gold:C(TEXT("42564a")));
            }
            Back();break;
        case EPage::Pause:
            Header(TEXT("Game paused"));
            MenuButton(3007,1,TEXT("Resume"),TEXT("Sprig"),true);
            MenuButton(3003,2,TEXT("Settings"),TEXT("Sun"));
            MenuButton(3008,3,TEXT("Main menu"),TEXT("Bough"));break;
        case EPage::Leave:
            Header(TEXT("Leave this run?"));
            Txt(TEXT("Your current garden will be lost."),CX,B+39,D,Cream,1.12f,true);
            MenuButton(3004,1,TEXT("Stay"),TEXT("Sprig"),true);
            MenuButton(3009,2,TEXT("Leave run"),TEXT("Arrow"));break;
        default:break;
        }
#if WITH_EDITOR
        // Optional offscreen navigation check, using the rendered controls' hit boxes.
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenMenuCheck")))
        {
            static int32 IntroSample=0;
            constexpr float IntroTimes[]={.22f,.5f,1.05f,1.62f,2.38f,4.35f,5.84f,6.88f,9.5f,11.12f};
            if(IntroSample<UE_ARRAY_COUNT(IntroTimes) && Age>=IntroTimes[IntroSample])
            {
                const auto File=FString::Printf(TEXT("Opening%d.png"),IntroSample++);
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/File),true,false);
            }
            static int32 CheckStep=0;
            static double NextCheck=0;
            const int32 Steps[]={3003,3004,3001,3005};
            if(Age>12.25 && Clock>NextCheck && CheckStep<UE_ARRAY_COUNT(Steps))
            {
                const int32 Id=Steps[CheckStep];
                if(PC->Front==EPage::Solo)
                {
                    const int Disabled=3019;
                    const auto Before=PC->Front;

                    PC->FrontCommand(Disabled);
                    if(PC->Front!=Before || Buttons.ContainsByPredicate([Disabled](const auto& P){return P.Value==Disabled;}))
                        {UE_LOG(LogTemp,Error,TEXT("Disabled menu action %d accepted input"),Disabled);}
                    else UE_LOG(LogTemp,Display,TEXT("Verified disabled menu action %d"),Disabled);
                }
                const auto* Found=Buttons.FindByPredicate([Id](const auto& Pair){return Pair.Value==Id;});
                if(!Found || CommandAt(Found->Key.GetCenter())!=Id)
                {
                    UE_LOG(LogTemp,Error,TEXT("GardenMenuCheck missing %d"),Id);
                    FPlatformMisc::RequestExit(false);
                    return;
                }
                if(CheckStep==0 || CheckStep==1 || CheckStep==3)
                {
                    const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Menu%s%d.png"),Mobile?TEXT("Phone"):TEXT("PC"),CheckStep));
                    FScreenshotRequest::RequestScreenshot(Path,true,false);
                }
                const FVector2D Point=Found->Key.GetCenter();
                if(Mobile)
                {
                    PC->TouchStartAt(ETouchIndex::Touch1,FVector(Point,1));
                    PC->TouchEndAt(ETouchIndex::Touch1,FVector(Point,0));
                }
                else PC->ClickCommand(Id,Point);
                NextCheck=Clock+.42;
                ++CheckStep;
            }
            if(Age>22) FPlatformMisc::RequestExit(false);
        }
#endif
        if(PC->Front==EPage::History)return;
        Txt(TEXT("2.1.0"),W-92,16,74,Cream.CopyWithNewOpacity(MenuOpacity*FMath::SmoothStep(.58f,1.25f,Age)),.91f,true);
        if(Entering)
        {
            Hit(-1,-150,-150,W+300,H+300);
            const float Fade=FMath::Clamp(TimeIn/1.85f,0.f,1.f);
            Rect(-SafeOrigin.X/S-4,-SafeOrigin.Y/S-4,ShadeWidth+8,ShadeHeight+8,
                 Ink.CopyWithNewOpacity(Fade*(1.f+Fade*(1.f-Fade))));
            #if WITH_EDITOR
            if(FParse::Param(FCommandLine::Get(),TEXT("GardenMenuCheck")))
            {
                static int ShotIndex=0;
                if(ShotIndex<3 && TimeIn>.31+.49*ShotIndex)
                    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("EnterPot%d.png"),ShotIndex++)),true,false);
            }
#endif
            if(TimeIn>=1.90f)PC->ClickCommand(3020,{});
            return;
        }
        return;
    }
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenMenuCheck")))
    {
        if(M->bSchool || PC->TourTime>=0 || M->QuickGuide)
        {
            UE_LOG(LogTemp,Error,TEXT("Single Player entered tutorial"));
            FPlatformMisc::RequestExit(false);
        }
        if(PC->Scene==ASeedSporeDefenseController::EScene::Arrival)
        {
            static int Sample=0;
            const float Times[]={.42f,1.37f,2.87f,3.99f};
            if(Sample<UE_ARRAY_COUNT(Times) && PC->SceneAge>=Times[Sample])
            {
                if(Sample==1 && Gardener->GetViewWidth()<SeedSporeBoard::MaxViewWidth-1)
                    UE_LOG(LogTemp,Error,TEXT("Arrival title was not at maximum zoom out"));
                const auto Shot=FString::Printf(TEXT("Entry%d.png"),Sample++);
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/Shot),true,false);
            }
        }
    }
    if(PC->Scene==ASeedSporeDefenseController::EScene::None && PC->TourTime<0 && FParse::Param(FCommandLine::Get(),TEXT("GardenMenuCheck")))
    {
        const double Elapsed=FPlatformTime::Seconds()-PC->PlantPromptAt;
        static bool CapturedPlant=false;
        if(!CapturedPlant && Elapsed>.6)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(Mobile?TEXT("PlantPhone.png"):TEXT("PlantPC.png"))),true,false);
            CapturedPlant=true;
        }
        if(Elapsed>1.1)Gardener->LookAtPoint(M->GetActiveRoute().Last());
        if(Elapsed>2.1 && FParse::Param(FCommandLine::Get(),TEXT("BenchCheck")))
        {
            static int View=0;
            if(View<6)
            {
                const FVector Center=M->GardenBounds.GetCenter();
                const FVector Angles[]={{0,0,0},{-21,-12,0},{21,-16,0},{21,16,0},{-21,16,0},{0,-16,0}};
                Gardener->Zoom(float(SeedSporeBoard::Cell*(View?18.:78.)/Gardener->GetViewWidth()));
                Gardener->LookAtPoint(Center+Angles[View]*SeedSporeBoard::Cell);
                if(Elapsed>2.7+1.*View)
                {
                    const auto File=FString::Printf(TEXT("Bench%d.png"),View++);
                    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/File),true,false);
                }
            }
            else FPlatformMisc::RequestExit(false);
            return;
        }
        static bool CapturedHeart=false;
        if(!CapturedHeart && Elapsed>1.6)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(Mobile?TEXT("HeartPhone.png"):TEXT("HeartPC.png"))),true,false);
            CapturedHeart=true;
        }
        if(Elapsed>2.1)
        {
            if(FParse::Param(FCommandLine::Get(),TEXT("GardenUICheck")))
            {
                static int Stage=0;
                static double OpenedAt=-1.;
                if(Stage<8 && OpenedAt<0 && Elapsed>=2.2+Stage*1.6)
                {
                    if(Stage==0)GuideCommand(31);
                    if(Stage==1)GuideCommand(163);
                    if(Stage>=2 && Stage<=4)GuideCommand(31+Stage);
                    if(Stage==5)GuideCommand(36);
                    if(Stage==6){GuideCommand(31);PC->ShopOpen=true;}
                    if(Stage==7){PC->ShopOpen=false;PC->InventoryOpen=true;}
                    OpenedAt=Elapsed;
                }
                if(OpenedAt>=0 && Elapsed>OpenedAt+1.12)
                {
                    OpenedAt=-1.;
                    const auto File=FString::Printf(TEXT("UICheck%d.png"),Stage++);
                    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/File),true,false);
                }
            }
            if(Elapsed>16.5 || !FParse::Param(FCommandLine::Get(),TEXT("GardenUICheck")))
            {
                UE_LOG(LogTemp,Display,TEXT("GardenMenuCheck reached gameplay"));
                FPlatformMisc::RequestExit(false);
            }
        }
    }
#endif
    if(TriedMenu){Icons.Remove(TEXT("SproutLeft"));Icons.Remove(TEXT("SproutRight"));Icons.Remove(TEXT("Sunpool"));MenuFrame=nullptr;Wordmark=nullptr;TriedMenu=false;}
