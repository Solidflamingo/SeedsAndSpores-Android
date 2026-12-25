    using EPage=ASeedSporeDefenseController::EFront;
    TabletFilm=Mobile && BackdropY>0 && double(BackdropX)/BackdropY<1.9;
    // The fullscreen film completely covers the arena. Warm the scene back up under the fade.
    const bool HideArena=TabletFilm && !PC->FromRun && PC->Front!=EPage::Playing &&
        (PC->Front!=EPage::Entering || FPlatformTime::Seconds()-PC->MenuChanged<4.12);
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
            StreamMenu(0);
            Audio->SetMenuMusic(true);
            Audio->BeginTitleTrack();
            TrackAt=PC->MenuChanged=PC->MenuEpoch=FPlatformTime::Seconds();
        }
        const double Clock=FPlatformTime::Seconds();
        const bool Entering=PC->Front==EPage::Entering;
        const float TimeIn=float(Clock-PC->MenuChanged);
        if(Entering)
        {
            if(!BeforeLanding){BeforeLanding=MenuFrame;MenuFrame=nullptr;}
            StreamMenu(960+(PC->ReducedMotion?261:FMath::Min(329,int32(TimeIn*60))));
            if(!KeeperLanded && TimeIn>=1.58f){KeeperLanded=true;Audio->GardenSound(TEXT("SoilThump"));}
            if(!SpadeOut && TimeIn>=3.34f){SpadeOut=true;Audio->GardenSound(TEXT("SpadeTwang"));}
        }
        int32 MenuX=0,MenuY=0;
        PC->GetViewportSize(MenuX,MenuY);
        const float FullW=FMath::Max(MenuX,Canvas->SizeX)+2.f,FullH=FMath::Max(MenuY,Canvas->SizeY)+2.f;
        const float Left=-SafeOrigin.X-1.f,Up=-SafeOrigin.Y-1.f;
        const float CoverW=FMath::Max(FullW,FullH*16/9.f),CoverH=CoverW*9/16.f;
        auto DrawLanding=[&](){
            const float Fade=FMath::SmoothStep(0.f,.82f,TimeIn);
            if(MenuFrame)DrawTexture(MenuFrame,Left+(FullW-CoverW)*.5f,Up+(FullH-CoverH)*.5f,CoverW,CoverH,0,0,1,1,FLinearColor::White.CopyWithNewOpacity(Fade),BLEND_Translucent);
            if(M->bSchool)
                Rect(-150,-150,W+300,H+300,Ink.CopyWithNewOpacity(FMath::SmoothStep(4.66f,5.48f,TimeIn)));
            if(TimeIn>=(M->bSchool?5.48f:4.66f))PC->ClickCommand(3020,{});
        };
        if(Entering && TimeIn>=.82f)
        {
            Hit(-1,-150,-150,W+300,H+300);
            Rect(-150,-150,W+300,H+300,Ink);
            DrawLanding();
            return;
        }
        const float Age=PC->FromRun?10.f:float(Clock-PC->MenuEpoch);
        const bool Intro=PC->Front==EPage::Title && Age<1.95f && !PC->ReducedMotion;
        if(!PlayedBloom && !PC->FromRun && Age>=.72f)
        {
            PlayedBloom=true;
            if(Intro && Age<1.1f) Audio->GardenSound(TEXT("LogoBloom"));
        }
        const float TrackAge=TrackAt?float(Clock-TrackAt):0.f;
        if(!PC->FromRun && !Entering) Audio->UpdateTitleIntro(TrackAge);
        const float Beat=PC->ReducedMotion?0.f:float(FMath::Fmod(TrackAge*123./60.,32.));
        const float Pulse=PC->ReducedMotion?0.f:FMath::Square(FMath::Max(0.f,FMath::Cos(Beat*2*PI)));
        const float Ease=Entering || PC->ReducedMotion?1.f:FMath::Clamp(float(Clock-PC->MenuChanged)*6.f,0.f,1.f);
        const float Shift=14*FMath::Square(1-Ease);
        const bool Title=PC->Front==EPage::Title || (Entering && M->bSchool);
        const bool Multi=PC->Front==EPage::Multi;
        const float L=W*.061f, D=397.f;
        const float Top=(H-566)*.5f-(Title?20.f:0.f)+FMath::Min(36.f,20.f+.16f*(H-620.f));
        Hit(-1,-100,-100,W+200,H+200);
        if(!PC->FromRun)
        {
            if(!Entering)StreamMenu(int32(Beat*30)%960);
            auto* Backdrop=Entering?BeforeLanding.Get():MenuFrame.Get();
            Rect(-150,-150,W+300,H+300,Ink);
            const float GardenFade=FMath::SmoothStep(0.f,1.42f,TrackAge);
            if(Backdrop && GardenFade>0)DrawTexture(Backdrop,Left+(FullW-CoverW)*.5f,Up+(FullH-CoverH)*.5f,CoverW,CoverH,0,0,1,1,FLinearColor::White.CopyWithNewOpacity(GardenFade),BLEND_Translucent);
            // Joined triangles interpolate opacity without overlapping translucent strips.
            TArray<FCanvasUVTri> Shade;
            Shade.Reserve(24);
            auto TintAt=[&](float U){return C(TEXT("061f21")).CopyWithNewOpacity(.85f*(1-FMath::SmoothStep(.1f,1.f,U)));};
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
            const float Rise=Intro?FMath::SmoothStep(.19f,1.16f,Age):1.f;
            const float Pop=.90f+.10f*Rise+.046f*FMath::Sin(PI*Rise);
            const float LogoAlpha=FMath::SmoothStep(0.f,.7f,Rise);
            const float LW=(D+77+4*Pulse)*FMath::Max(.001f,Pop);
            if(Rise>0)
            {
            if(Wordmark) DrawTexture(Wordmark,(L+D*.5f-LW*.5f)*S,(Top+106-LW*.225f-Pulse)*S,LW*S,LW*.45f*S,0,0,1,1,FLinearColor::White.CopyWithNewOpacity(LogoAlpha),BLEND_Translucent);
            else Txt(TEXT("Seeds & Spores"),L,Top+90,D,Gold.CopyWithNewOpacity(LogoAlpha),2.6f,true);
            if(Rise>.42f){
            const float Trim=FMath::SmoothStep(.42f,.98f,Rise);
            Art(TEXT("Sprig"),L+350,Top+28-3*Pulse,53,53,FLinearColor::White.CopyWithNewOpacity(Trim));
            Motion(EFx::Daisy,{L+24,Top+63},38,LoopFX,FLinearColor::White.CopyWithNewOpacity(Trim));
            Motion(EFx::Leaves,{L+394,Top+147},38,LoopFX,FLinearColor::White.CopyWithNewOpacity(Trim));
            MenuRound(L+335,Top+173,60,37,17,Ink.CopyWithNewOpacity(Trim));
            MenuRound(L+338,Top+176,54,31,15,Gold.CopyWithNewOpacity(Trim));
            Txt(TEXT("TD"),L+338,Top+180,54,Ink.CopyWithNewOpacity(Trim),1.22f,true);
            }
            if(Intro && Age>.68f && Age<1.21f && !PC->ReducedMotion)
                Motion(EFx::Scatter,{L+D*.5f,Top+98},470,(Age-.68f)*1.875f);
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
        const float B=StartY+Shift-(PC->Front==EPage::Solo?74.f:0.f);
        auto MenuButton=[&](int Id,int Row,const TCHAR* Label,const TCHAR* Pic,bool Highlight=false,const FString& Sub=FString())
        {
            const float Arrival=Intro?FMath::SmoothStep(.30f,.98f,Age-Row*.055f):1.f;
            if(Arrival<=0)return;
            auto Tint=[Arrival](FLinearColor Col){Col.A*=Arrival;return Col;};
            const float T=B+Row*(Title?72:91)+16*FMath::Square(1-Arrival);
            const float Inset=4*(1-Arrival);
            if(Id==3002 || Id==3006)
            {
                // Disabled modes have no hit area, pressed pose or chevron.
                const float Depth=Title?66.f:78.f;
                const float V=T-(Title?6.f:0.f);
                const auto Muted=Tint(C(TEXT("b7bfbd")));
                MenuRound(CX+Inset,T+3,D-2*Inset,Depth,15,Tint(C(TEXT("202629"))));
                MenuRound(CX+Inset,T,D-2*Inset,Depth,15,Tint(C(TEXT("747e80"))));
                MenuRound(CX+Inset+2,T+2,D-2*Inset-4,Depth-4,13,Tint(C(TEXT("41494c"))));
                MenuRound(CX+14+Inset,V+10,55,55,27,Tint(C(TEXT("303638"))));
                const float LockX=CX+41+Inset;
                MenuRound(LockX-9,V+24,18,23,9,Muted);
                MenuRound(LockX-5,V+28,10,14,5,Tint(C(TEXT("303638"))));
                MenuRound(LockX-13,V+35,26,17,4,Muted);
                MenuRound(LockX-2,V+40,4,7,2,Tint(C(TEXT("303638"))));
                ButtonText(Label,CX+85,V+(Sub.IsEmpty()?24:12),D-140,Muted,1.58f);
                if(!Sub.IsEmpty())Txt(Sub,CX+86,V+43,D-125,Muted,1.0f);
                return;
            }
            const bool Over=Arrival>.45f && Hit(Id,CX,T,D,Title?66:80);
            const bool Held=Mobile?(PC->bContact[0] && PC->TouchCommand==Id && !PC->bGesture):Over && PC->IsInputKeyDown(EKeys::LeftMouseButton);
            const float V=T+(Held?4:Over?-2:0)-(Title?6:0);
            const auto Letter=Highlight?C(TEXT("352617")):Cream;
            LeafKey(Highlight?3:0,CX+Inset,V+(Title?6:0),D-2*Inset,Title?66:78,Over,Arrival);
            MenuRound(CX+14+Inset,V+10,55,55,27,Tint(Ink.CopyWithNewOpacity(Highlight?.9f:.55f)));
            Art(Pic,CX+23+Inset,V+18,37,37,Tint(FLinearColor::White));
            ButtonText(Label,CX+85,V+(Sub.IsEmpty()?24:12),D-140,Tint(Letter),1.58f);
            if(!Sub.IsEmpty())Txt(Sub,CX+86,V+43,D-125,Highlight?Ink:Mint,1.0f);
            const float End=CX+D-33-Inset+(Over?4:0);
            Line({End-6,V+28},{End+3,V+37},Tint(Letter),3);
            Line({End+3,V+37},{End-6,V+46},Tint(Letter),3);
        };
        auto Header=[&](const TCHAR* Label){Txt(Label,CX,B-4,D,Gold,1.55f,true);};
        auto Back=[&](){
            const bool Over=Hit(3004,CX+105,B+277,D-210,53);
            LeafKey(0,CX+105,B+277,D-210,51,Over);
            ButtonText(TEXT("Back"),CX+105,B+291,D-210,Cream,1.2f,true);
        };
        switch(Title?EPage::Title:PC->Front)
        {
        case EPage::Title:
            MenuButton(3001,0,TEXT("Single Player"),TEXT("Sprig"),true);
            MenuButton(3017,1,TEXT("Tutorial"),TEXT("Book"));
            if(PC->InviteTutorial && Age>=1.05f)
            {
                // Keep the first-run invitation separate from the button styling.
                const float Nudge=PC->ReducedMotion?0.f:5.f*FMath::Sin(Age*4);
                const float Point=CX+D+14+Nudge,Mid=B+105;
                for(int Pass:{0,1})
                {
                    const float Stroke=Pass?7:13;
                    const auto Hue=Pass?Gold:Ink;
                    Line({Point,Mid},{Point+45,Mid},Hue,Stroke);
                    for(int Dir:{-1,1})Line({Point,Mid},{Point+17,Mid+Dir*17},Hue,Stroke);
                }
                MenuRound(Point+54,Mid-23,160,46,19,Ink);
                Txt(TEXT("Start here"),Point+62,Mid-14,144,Gold,1.35f,true);
                Hit(3017,Point-4,Mid-29,220,58);
                if(!PC->InviteRecorded && !FParse::Param(FCommandLine::Get(),TEXT("GardenCheck")))
                {
                    PC->InviteRecorded=true;
                    GConfig->SetBool(TEXT("Garden"),TEXT("TutorialInvitationSeen"),true,GGameUserSettingsIni);
                    GConfig->Flush(false,GGameUserSettingsIni);
                }
            }
            MenuButton(3002,2,TEXT("Multiplayer"),TEXT("Petal"));
            MenuButton(3003,3,TEXT("Settings"),TEXT("Sun"));
            {
                const float Alpha=Intro?FMath::SmoothStep(.47f,1.14f,Age):1.f;
                const float QuitY=B+289+8*(1-Alpha);
                const bool Over=Alpha>.45f && Hit(3015,CX+91,QuitY,215,54);
                LeafKey(6,CX+91,QuitY,215,54,Over,Alpha);
                ButtonText(TEXT("Quit"),CX+91,QuitY+14,215,Cream.CopyWithNewOpacity(Alpha),1.32f,true);
            }
            break;
        case EPage::Entering:
        case EPage::Solo:
        case EPage::Multi:
            if(Multi)Header(TEXT("Multiplayer"));
            MenuButton(3005,1,TEXT("Classic"),TEXT("Sprig"),!Multi,TEXT("42 waves"));
            MenuButton(3006,2,TEXT("Race"),TEXT("Sparkle"),false,TEXT("50 waves"));
            if(Multi)Txt((PC->MultiChoice==3005?TEXT("Classic multiplayer is coming soon"):PC->MultiChoice==3006?TEXT("Race multiplayer is coming soon"):TEXT("Online play is coming soon")),CX,B+40,D,Cream,1.14f,true);
            if(Multi)Back();
            else
            {
                MenuButton(3018,3,TEXT("History"),TEXT("Book"));
                const bool Over=Hit(3004,CX+105,B+364,D-210,53);
                LeafKey(0,CX+105,B+364,D-210,51,Over);
                ButtonText(TEXT("Back"),CX+105,B+378,D-210,Cream,1.2f,true);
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
            constexpr float IntroTimes[]={.48f,.75f,1.05f,1.62f};
            if(IntroSample<UE_ARRAY_COUNT(IntroTimes) && Age>=IntroTimes[IntroSample])
            {
                const auto File=FString::Printf(TEXT("Opening%d.png"),IntroSample++);
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/File),true,false);
            }
            static int32 CheckStep=0;
            static double NextCheck=0;
            const int32 Steps[]={3003,3004,3001,3005};
            if(Age>5.8 && Clock>NextCheck && CheckStep<UE_ARRAY_COUNT(Steps))
            {
                const int32 Id=Steps[CheckStep];
                if(Title || PC->Front==EPage::Solo)
                {
                    const int Disabled=Title?3002:3006;
                    const auto Before=PC->Front;
                    const auto At=CommandAt({(CX+D*.5f)*S,(B+(Title?177.f:221.f))*S});
                    PC->FrontCommand(Disabled);
                    if(At>0 || PC->Front!=Before || Buttons.ContainsByPredicate([Disabled](const auto& P){return P.Value==Disabled;}))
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
            if(Age>15) FPlatformMisc::RequestExit(false);
        }
#endif
        if(Entering){DrawLanding();return;}
        if(PC->Front==EPage::History)return;
        Txt(TEXT("1.12.21"),W-92,H-42,74,Cream.CopyWithNewOpacity(FMath::SmoothStep(.58f,1.25f,Age)),.91f,true);
        if(Age<.78f)
            Rect(-120,-120,W+240,H+240,FLinearColor::Black.CopyWithNewOpacity(1-FMath::SmoothStep(0.f,.78f,Age)));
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
        static bool CapturedHeart=false;
        if(!CapturedHeart && Elapsed>1.6)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(Mobile?TEXT("HeartPhone.png"):TEXT("HeartPC.png"))),true,false);
            CapturedHeart=true;
        }
        if(Elapsed>2.1)
        {
            UE_LOG(LogTemp,Display,TEXT("GardenMenuCheck reached gameplay"));
            FPlatformMisc::RequestExit(false);
        }
    }
#endif
    // Keep playing the final frames over the live wide shot. Only the film fades.
    if(TriedMenu && !M->bSchool && PC->Scene==ASeedSporeDefenseController::EScene::Arrival && PC->SceneAge<.82f)
    {
        const float Age=PC->SceneAge;
        StreamMenu(960+(PC->ReducedMotion?261:FMath::Min(329,int32((4.66f+Age)*60))));
        if(MenuFrame)
        {
            const float Width=FMath::Max(ShadeWidth*S+4,(ShadeHeight*S+4)*16/9.f), Height=Width*9/16.f;
            DrawTexture(MenuFrame,-SafeOrigin.X+(ShadeWidth*S-Width)*.5f,-SafeOrigin.Y+(ShadeHeight*S-Height)*.5f,
                Width,Height,0,0,1,1,FLinearColor::White.CopyWithNewOpacity(1.f-FMath::SmoothStep(0.f,.82f,Age)),BLEND_Translucent);
            return;
        }
    }
    if(TriedMenu){PendingFilm=TFuture<TArray64<uint8>>();MenuFile.Reset();MenuClip=INDEX_NONE;MenuBytes.Empty();FrameOffsets.Empty();MenuFrame=nullptr;Wordmark=nullptr;BeforeLanding=nullptr;LastFrame=INDEX_NONE;TriedMenu=false;}
