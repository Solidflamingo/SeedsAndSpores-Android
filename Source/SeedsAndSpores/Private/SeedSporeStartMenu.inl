    using EPage=ASeedSporeDefenseController::EFront;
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
            Rect(-150,-150,W+300,H+300,Ink.CopyWithNewOpacity(FMath::SmoothStep(4.66f,5.48f,TimeIn)));
            if(TimeIn>=5.48f)PC->ClickCommand(3020,{});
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
        const bool Title=PC->Front==EPage::Title;
        const bool Multi=PC->Front==EPage::Multi;
        const float L=W*.061f, D=397.f;
        const float Top=(H-566)*.5f+FMath::Min(36.f,20.f+.16f*(H-620.f));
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
            Art(TEXT("Sparkle"),L+12,Top+52,21+Pulse*6,21+Pulse*6,FLinearColor::White.CopyWithNewOpacity(Trim));
            Art(TEXT("Sparkle"),L+382,Top+139,21,21,FLinearColor::White.CopyWithNewOpacity(Trim));
            MenuRound(L+335,Top+173,60,37,17,Ink.CopyWithNewOpacity(Trim));
            MenuRound(L+338,Top+176,54,31,15,Gold.CopyWithNewOpacity(Trim));
            Txt(TEXT("TD"),L+338,Top+180,54,Ink.CopyWithNewOpacity(Trim),1.22f,true);
            }
            if(Intro && Age>.68f)
            {
                const float U=FMath::Clamp((Age-.68f)/1.08f,0.f,1.f);
                for(int I=0;I<18;++I)
                {
                    const float A=I*2*PI/18;
                    const float Size=(1-U)*(I%3?22.f:31.f);
                    const float Radius=1-FMath::Square(1-U);
                    Art(I%3?TEXT("Sparkle"):TEXT("Sprig"),L+D*.5f+FMath::Cos(A)*(112+122*Radius)-Size*.5f,Top+98+FMath::Sin(A)*(55+72*Radius)+26*U*U,Size,Size,Cream.CopyWithNewOpacity(.48f*FMath::Sin(PI*U)));
                }
            }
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
        const float B=StartY+Shift;
        auto MenuButton=[&](int Id,int Row,const TCHAR* Label,const TCHAR* Pic,bool Highlight=false,const FString& Sub=FString())
        {
            const float Arrival=Intro?FMath::SmoothStep(.30f,.98f,Age-Row*.055f):1.f;
            if(Arrival<=0)return;
            auto Tint=[Arrival](FLinearColor Col){Col.A*=Arrival;return Col;};
            const float T=B+Row*91+16*FMath::Square(1-Arrival);
            const float Inset=4*(1-Arrival);
            const bool Over=Arrival>.45f && Hit(Id,CX,T,D,80);
            const bool Held=Mobile?(PC->bContact[0] && PC->TouchCommand==Id && !PC->bGesture):Over && PC->IsInputKeyDown(EKeys::LeftMouseButton);
            const float V=T+(Held?4:Over?-2:0);
            const auto Rim=Highlight?C(TEXT("ffdb79")):Over?Mint:C(TEXT("ba8951"));
            const auto Fill=Highlight?C(Over?TEXT("ffcf58"):TEXT("eaa337")):C(Over?TEXT("296554"):TEXT("123d36"));
            const auto Letter=Highlight?C(TEXT("352617")):Cream;
            MenuRound(CX+Inset,V+6,D-2*Inset,78,26,Tint(C(TEXT("071d1c"))));
            MenuRound(CX+Inset,V,D-2*Inset,78,26,Tint(Rim));
            MenuRound(CX+Inset+2,V+2,D-2*Inset-4,74,24,Tint(Highlight?C(TEXT("ab562c")):C(TEXT("092b2c"))));
            MenuRound(CX+Inset+3,V+3,D-2*Inset-6,66,23,Tint(Fill));
            Rect(CX+24+Inset,V+5,D-48-2*Inset,2,Tint(Cream.CopyWithNewOpacity(.3f)));
            MenuRound(CX+14+Inset,V+10,55,55,27,Tint(Ink.CopyWithNewOpacity(Highlight?.9f:.55f)));
            Art(Pic,CX+23+Inset,V+18,37,37,Tint(FLinearColor::White));
            Txt(Label,CX+85,V+(Sub.IsEmpty()?22:12),D-140,Tint(Letter),1.58f);
            if(!Sub.IsEmpty())Txt(Sub,CX+86,V+43,D-125,Highlight?Ink:Mint,1.0f);
            const float End=CX+D-33-Inset+(Over?4:0);
            Line({End-6,V+28},{End+3,V+37},Tint(Letter),3);
            Line({End+3,V+37},{End-6,V+46},Tint(Letter),3);
        };
        auto Header=[&](const TCHAR* Label){Txt(Label,CX,B-4,D,Gold,1.55f,true);};
        auto Back=[&](){
            const bool Over=Hit(3004,CX+105,B+277,D-210,53);
            MenuRound(CX+105,B+277,D-210,51,22,Over?C(TEXT("2b6d54")):Ink);
            Txt(TEXT("Back"),CX+105,B+291,D-210,Cream,1.2f,true);
        };
        switch(PC->Front)
        {
        case EPage::Title:
            MenuButton(3001,0,TEXT("Single Player"),TEXT("Sprig"),true);
            MenuButton(3002,1,TEXT("Multiplayer"),TEXT("Petal"));
            MenuButton(3003,2,TEXT("Settings"),TEXT("Sun"));
            {
                const float Alpha=Intro?FMath::SmoothStep(.47f,1.14f,Age):1.f;
                const float QuitY=B+277+8*(1-Alpha);
                const bool Over=Alpha>.45f && Hit(3015,CX+91,QuitY,215,54);
                MenuRound(CX+91,QuitY,215,54,21,(Over?Mint:Brass).CopyWithNewOpacity(Alpha));
                MenuRound(CX+93,QuitY+2,211,50,19,(Over?C(TEXT("2b6d54")):Ink).CopyWithNewOpacity(Alpha));
                Txt(TEXT("Quit"),CX+91,QuitY+14,215,Cream.CopyWithNewOpacity(Alpha),1.32f,true);
            }
            break;
        case EPage::Entering:
        case EPage::Solo:
        case EPage::Multi:
            Header(Multi?TEXT("Multiplayer"):TEXT("Single Player"));
            MenuButton(3005,1,TEXT("Classic"),TEXT("Sprig"),!Multi,TEXT("42 waves"));
            MenuButton(3006,2,TEXT("Race"),TEXT("Sparkle"),false,TEXT("50 waves"));
            Txt(Multi?(PC->MultiChoice==3005?TEXT("Classic multiplayer is coming soon"):PC->MultiChoice==3006?TEXT("Race multiplayer is coming soon"):TEXT("Online play is coming soon")):TEXT("Choose a mode"),CX,B+40,D,Cream,1.14f,true);
            Back();break;
        case EPage::Options:
            Header(TEXT("Settings"));
            for(int J=0;J<3;++J)
            {
                const float T=B+41+76*J;
                Frame(CX,T,D,66,Ink,Brass);
                Txt(J==0?TEXT("Music"):J==1?TEXT("Effects"):TEXT("Menu motion"),CX+16,T+21,151,Cream,1.18f);
                if(J==2)
                {
                    const bool Over=Hit(3014,CX,T,D,66);
                    MenuRound(CX+250,T+9,134,48,21,Over?C(TEXT("39795c")):C(TEXT("235647")));
                    Txt(PC->ReducedMotion?TEXT("Off"):TEXT("On"),CX+250,T+22,134,Gold,1.18f,true);
                    continue;
                }
                for(int K=0;K<2;++K)
                {
                    const float U=CX+155+K*178;
                    const bool Over=Hit(3010+J*2+K,U-5,T,66,66);
                    MenuRound(U,T+7,54,52,22,Over?C(TEXT("39795c")):C(TEXT("235647")));
                    Txt(K?TEXT("+"):TEXT("-"),U,T+16,54,Cream,1.65f,true);
                }
                for(int K=0;K<5;++K)MenuRound(CX+219+K*22,T+20,16,26,7,K<(J?Audio->EffectsLevel:Audio->MusicLevel)?Gold:C(TEXT("42564a")));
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
            const int32 Steps[]={3003,3004,3002,3005,3004,3001,3005};
            if(Age>5.8 && Clock>NextCheck && CheckStep<UE_ARRAY_COUNT(Steps))
            {
                const int32 Id=Steps[CheckStep];
                const auto* Found=Buttons.FindByPredicate([Id](const auto& Pair){return Pair.Value==Id;});
                if(!Found || CommandAt(Found->Key.GetCenter())!=Id)
                {
                    UE_LOG(LogTemp,Error,TEXT("GardenMenuCheck missing %d"),Id);
                    FPlatformMisc::RequestExit(false);
                    return;
                }
                if(CheckStep==0 || CheckStep==1 || CheckStep==6)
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
        const float Burst=float(Clock-PC->ClickAt)*4;
        if(!PC->ReducedMotion && Burst<1)
        {
            const FVector2D P=(PC->MenuPoint-SafeOrigin)/S;
            for(int J=0;J<7;++J)
            {
                const float A=J*2*PI/7, R=14+Burst*49, GlintSize=21*(1-Burst);
                Art(TEXT("Sparkle"),P.X+R*FMath::Cos(A)-GlintSize*.5f,P.Y+R*FMath::Sin(A)-GlintSize*.5f,GlintSize,GlintSize,Gold.CopyWithNewOpacity(1-Burst));
            }
        }
        if(Entering){DrawLanding();return;}
        Txt(TEXT("1.10.12"),W-78,H-42,56,Cream.CopyWithNewOpacity(FMath::SmoothStep(.58f,1.25f,Age)),.91f,true);
        if(Age<.78f)
            Rect(-120,-120,W+240,H+240,FLinearColor::Black.CopyWithNewOpacity(1-FMath::SmoothStep(0.f,.78f,Age)));
        return;
    }
#if WITH_EDITOR
    if(PC->TourTime<0 && FParse::Param(FCommandLine::Get(),TEXT("GardenMenuCheck")))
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
    if(TriedMenu){MenuBytes.Empty();FrameOffsets.Empty();MenuFrame=nullptr;Wordmark=nullptr;BeforeLanding=nullptr;LastFrame=INDEX_NONE;TriedMenu=false;}
