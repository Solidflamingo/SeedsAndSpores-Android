#include "SeedSporeDefenseHUD.h"
#include "Misc/ScopeExit.h"
#include "Async/Async.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/FileManager.h"
#include "SeedSporeGrades.h"
#include "Engine/Canvas.h"
#include "Components/LineBatchComponent.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/CompositeFont.h"
#include "Engine/Font.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "SeedSporeDefenseController.h"
#include "SeedSporeDefensePawn.h"
#include "SeedSporeDefenseGameMode.h"
#include "SeedSporeDefenseActors.h"
#include "SeedSporeDataSubsystem.h"
#include "SeedSporeBoard.h"
#include "SeedSporeAudioSubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Misc/FileHelper.h"
#include "SeedSporeMenuFilm.inl"

void ASeedSporeDefenseHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if(HidMenuWorld)UGameplayStatics::SetEnableWorldRendering(this,true);
    // These world-space overlays have no actor owner to unregister them on map exit.
    if(IsValid(GroundRings.Get())) GroundRings->DestroyComponent();
    GroundRings=nullptr;
    Super::EndPlay(EndPlayReason);
}

void ASeedSporeDefenseHUD::InspectEffect(int32 Key)
{
    if(Key==2056 && InspectedEffects.Num()){EffectIndex=(EffectIndex+1)%InspectedEffects.Num();return;}
    InspectedEffects.Reset();
    EffectIndex=0;
    if(Key>=2050 && Key<2056)
        for(const auto& Item:VisibleEffects)if(Item.Group==Key-2050)InspectedEffects.Add(Item);
}

void ASeedSporeDefenseHUD::GuideCommand(int32 Id)
{
    if(Id==183){++LinkPage;return;}
    LinkPage=0;
    if(Id>=180 && Id<183 && GuideLinks.IsValidIndex(Id-180))
    {
        Section=2;
        FocusEntry=GuideLinks[Id-180];
        Sheet=FocusEntry/12;
        GuideLinks.Reset();
        return;
    }
    if(Id==36){FromCavern=false;WaveBook=GuideOpen=true;WavePage=INDEX_NONE;return;}
    if(Id==31)
    {
        GuideOpen=!GuideOpen;
        WaveBook=false;
        if(GuideOpen)
        {
            Section=4;
            auto* Rules=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
            if(Rules && Rules->bSchool && Rules->GetCurrentWave()==2)
            {
                Section=0;
                Lesson=3;
            }
            if(Rules && Rules->WaitingForGarden && (Rules->ViewedTips&56)==24)
            {
                Section=0;
                Lesson=3;
                Rules->ViewedTips|=32;
            }
        }
        return;
    }
    if(WaveBook)
    {
        if(Id>=190 && Id<=195)WaveSelection=WavePage*6+Id-190;
        if(Id==39 || Id==58){WavePage+=Id==58?1:-1;WaveSelection=WavePage*6;}
        return;
    }
    if(Id>=160 && Id<=170){Lesson=Id-160;Section=0;return;}
    if(Id>=32 && Id<=35)
    {
        if(Section>=2 || Id>33) Sheet=FocusEntry=0;
        Section=Id-32;
    }
    if(Id==196)Section=4;
    if(Section==4)return;
    if(Id>=52 && Id<58) GradeIndex=Id-52;
    if(Id==37 || Id==38)
    {
        int32 Count=FMath::Max(1,(Catalog[Section].Num()+11)/12);
        Sheet=(Sheet+Count+(Id==37?-1:1))%Count;
        FocusEntry=Sheet*12;
    }
    if(Id>=40 && Id<52 && (Section<2?Starts[GradeIndex]:Catalog[Section]).IsValidIndex(Sheet*12+Id-40)) FocusEntry=Sheet*12+Id-40;
}

int32 ASeedSporeDefenseHUD::CommandAt(FVector2D Point) const
{
    for(int32 I=Buttons.Num()-1;I>=0;--I)
        if(Buttons[I].Key.IsInside(Point)) return Buttons[I].Value;
    return 0;
}
#if WITH_EDITOR
void ASeedSporeDefenseHUD::CheckSchool(ASeedSporeDefenseGameMode* M,ASeedSporeDefenseController* PC,ASeedSporeDefensePawn* Gardener)
{
#include "SeedSporeSchoolCheck.inl"
}
#endif

void ASeedSporeDefenseHUD::DrawHUD()
{
    Super::DrawHUD();
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenMazePlate")))return;
#endif
    if(GroundRings) GroundRings->Flush();
    auto* M=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    auto* PC=Cast<ASeedSporeDefenseController>(GetOwningPlayerController());
    auto* Gardener=PC?Cast<ASeedSporeDefensePawn>(PC->GetPawn()):nullptr;
    if(!Canvas||!GEngine||!M||!Gardener||M->GetActiveRoute().IsEmpty()) return;
#if WITH_EDITOR
    CheckSchool(M,PC,Gardener);
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenHistoryCheck")))
    {
#include "SeedSporeRunCheck.inl"
    }
#endif
    Buttons.Reset();
    const bool Mobile=PC->bTouchMode || M->bSchool;
    // UE moves Canvas drawing inside the safe area. Touch and scene projections
    // remain in full viewport pixels, so cross that boundary exactly once.
    const FVector2D SafeOrigin=Mobile?FVector2D(Canvas->Canvas->GetTransform().GetOrigin()):FVector2D::ZeroVector;
    // The Android safe canvas can be narrower than the viewport by the cutout inset.
    // Position controls in safe space, but shade and dismiss over the entire screen.
    int32 BackdropX=0,BackdropY=0;
    PC->GetViewportSize(BackdropX,BackdropY);
    float S=FMath::Max(.3f,FMath::Min(Canvas->ClipX/1280.f,Canvas->ClipY/(Mobile?620.f:720.f)));
    const float ShadeWidth=FMath::Max(BackdropX,Canvas->SizeX)/S;
    const float ShadeHeight=FMath::Max(BackdropY,Canvas->SizeY)/S;
    const float W=Canvas->ClipX/S,H=Canvas->ClipY/S,Y=H-116;
    const float Now=GetWorld()->GetTimeSeconds();
    FVector2D Mouse(-100,-100);
    PC->PointerAt(Mouse);
    auto* Selected=M->bSchool && M->WaveReady && PC->NextLesson(M).Key==2708?nullptr:PC->GetSelectedWorldTower();
    auto* Stone=PC->SelectedRock.Get();
    auto* Enemy=PC->SelectedEnemy.Get();
    const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    if(!Face)
    {
        // Canvas requires a runtime UFont even when Slate can measure a stand-alone font.
        Face=NewObject<UFont>(this);
        Face->FontCacheType=EFontCacheType::Runtime;
        Face->GetMutableInternalCompositeFont()=FCompositeFont(TEXT("Garden"),
            FPaths::ProjectContentDir()/TEXT("Data/Type/Signika.ttf"),EFontHinting::Auto,EFontLoadingPolicy::LazyLoad);
        Face->GetMutableInternalCompositeFont().DefaultTypeface.Fonts.Emplace(FName(TEXT("Bree")),
            FPaths::ProjectContentDir()/TEXT("Data/Type/BreeSerif.ttf"),EFontHinting::Auto,EFontLoadingPolicy::LazyLoad);
    }
    FSlateFontInfo Font(Face.Get(),11,TEXT("Garden"));
    auto Pixel=[](double Value){return FMath::RoundToFloat(Value);};
    auto C=[](const TCHAR* Hex){return FLinearColor::FromSRGBColor(FColor::FromHex(Hex));};
    const auto Ink=C(TEXT("102125")),Brass=C(TEXT("976d43")),Gold=C(TEXT("ffdb88")),
        Cream=C(TEXT("fff1d4")),Mint=C(TEXT("bbf5a3")),Dim=C(TEXT("b4d4bd")),Red=C(TEXT("ff7254"));
    auto Rect=[&](float X,float T,float A,float B,FLinearColor Color){DrawRect(Color,Pixel(X*S),Pixel(T*S),Pixel((X+A)*S)-Pixel(X*S),Pixel((T+B)*S)-Pixel(T*S));};
    auto Line=[&](FVector2D A,FVector2D B,FLinearColor Color,float Thick=1){DrawLine(A.X*S,A.Y*S,B.X*S,B.Y*S,Color,Thick*S);};
    auto Txt=[&](FString Str,float X,float T,float Span,FLinearColor Color,float Size=1.f,bool Center=false)
    {
        if(Str.IsEmpty() || Span<=0) return;
        // Rasterise at the final size instead of stretching the medium bitmap font.
        Font.TypefaceFontName=Size>=1.25f?FName(TEXT("Bree")):FName(TEXT("Garden"));
        Font.Size=FMath::Max(6.f,Pixel((Mobile?12.65f:11.4f)*S*Size));
        FVector2D Extent=Measure->Measure(Str,Font);
        if(Extent.X>Span*S)
        {
            Font.Size=FMath::Max(5.f,FMath::FloorToFloat(Font.Size*Span*S/Extent.X));
            Extent=Measure->Measure(Str,Font);
        }
        const FVector2D At(Pixel(X*S+(Center?(Span*S-Extent.X)*.5:0)),Pixel(T*S+(S*18*Size-Extent.Y)*.5));
        FCanvasTextItem Item(At,FText::FromString(Str),Font,Color);
        Item.EnableShadow(Ink.CopyWithNewOpacity(Ink.A*Color.A),FVector2D(1,1));
        Canvas->DrawItem(Item);
    };
    // Keep button lettering and reveal highlights on the same kerning and atlas.
    auto ButtonText=[&](FString Str,float X,float T,float Span,FLinearColor Color,float Size=1.f,bool Center=false,float Sheen=-1.f,float Power=0.f)
    {
        if(Str.IsEmpty() || Span<=0)return;
        struct FWordSprite { int X,Y,Width; };
        static const TMap<FString,FWordSprite> Words={
#include "SeedSporeButtonWords.inl"
        };
        static const FString SheetKey=TEXT("ButtonLettering");
        if(!Icons.Contains(SheetKey))
        {
            TArray<uint8> Bytes;
            FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Data/Type/Buttons.png")));
            Icons.Add(SheetKey,FImageUtils::ImportBufferAsTexture2D(Bytes));
        }
        auto* Sheet=Icons[SheetKey].Get();
        Str.ToUpperInline();
        TArray<FString> Parts;
        Str.ParseIntoArrayWS(Parts);
        int Width=-10;
        for(const auto& Part:Parts)
        {
            auto* Word=Words.Find(Part);
            if(!Word || !Sheet){Txt(Str,X,T,Span,Color,Size,Center);return;}
            Width+=Word->Width+10;
        }
        if(Width<=0)return;
        const float Ratio=FMath::Min(Span/Width,(Mobile?.455f:.423f)*Size);
        float Cursor=X+(Center?(Span-Width*Ratio)*.5f:0.f);
        float Baseline=Pixel((T+9*Size-19*Ratio)*S);
        const float ShineX=Cursor*S+Width*Ratio*S*FMath::Lerp(-.17f,1.17f,Sheen);
        const float Band=(4.5f+2.5f*Power)*Ratio*S;
        for(const auto& Part:Parts)
        {
            const auto& Wd=Words.FindChecked(Part);
            const float Left=Pixel(Cursor*S),Right=Pixel((Cursor+Wd.Width*Ratio)*S);
            DrawTexture(Sheet,Left,Baseline,Right-Left,Pixel(41*Ratio*S),Wd.X/2048.f,Wd.Y/2048.f,Wd.Width/2048.f,41/2048.f,Color,BLEND_Translucent);
            // Sample a sliding slice of the original lettering. The atlas alpha keeps
            // the highlights inside the glyphs, including their counters and gaps.
            if(Sheen>=0 && Sheen<=1 && Right>Left)
            {
                for(int J=-5;J<=5;++J)
                {
                    const float A=FMath::Max(Left,Pixel(ShineX+(J-.5f)*Band));
                    const float B=FMath::Min(Right,Pixel(ShineX+(J+.5f)*Band));
                    if(B<=A)continue;
                    const float UV=Wd.Width/(2048.f*(Right-Left));
                    const float Opacity=Color.A*(.66f+.34f*Power)*(1.f-FMath::Abs(J)/6.f);
                    DrawTexture(Sheet,A,Baseline,B-A,Pixel(41*Ratio*S),Wd.X/2048.f+(A-Left)*UV,Wd.Y/2048.f,
                        (B-A)*UV,41/2048.f,FLinearColor(1,1,1,Opacity),BLEND_Translucent);
                }
            }
            Cursor+=(Wd.Width+10)*Ratio;
        }
    };
    // Draw the border and press state on the same contour at the final pixel scale.
    if(CornerMasks.IsEmpty())for(float RadiusPx:{3.f,6.f,10.f,16.f,25.f,40.f,64.f})
    {
        TArray64<uint8> Mask;
        Mask.Init(255,128*128*4);
        for(int J=0;J<128;++J)for(int I=0;I<128;++I)
        {
            const float Dx=FMath::Max(0.f,FMath::Abs(I-63.5f)-4);
            const float Dy=FMath::Max(0.f,FMath::Abs(J-63.5f)-4);
            Mask[(128*J+I)*4+3]=uint8(255*FMath::SmoothStep(0.f,75.f/RadiusPx,60-FMath::Sqrt(Dx*Dx+Dy*Dy)));
        }
        auto* MenuMask=UTexture2D::CreateTransient(128,128,PF_B8G8R8A8,NAME_None,Mask);
        MenuMask->Filter=TF_Bilinear;
        MenuMask->AddressX=TA_Clamp;
        MenuMask->AddressY=TA_Clamp;
        MenuMask->UpdateResource();
        CornerMasks.Add(MenuMask);
    }
    auto MenuRound=[&](float X,float T,float A,float B,float R,FLinearColor Tint)
    {
        R=FMath::Min(R,FMath::Min(A,B)*.5f);
        if(R<=0 || A<=0 || B<=0)return;
        const float Pixels=R*S;
        auto* MenuMaskPtr=CornerMasks[Pixels<4?0:Pixels<8?1:Pixels<13?2:Pixels<20?3:Pixels<32?4:Pixels<51?5:6].Get();
        const float U[]={0,60/128.f,68/128.f,1};
        const float XS[]={Pixel(X*S),Pixel((X+R)*S),Pixel((X+A-R)*S),Pixel((X+A)*S)};
        const float YS[]={Pixel(T*S),Pixel((T+R)*S),Pixel((T+B-R)*S),Pixel((T+B)*S)};
        for(int J=0;J<3;++J)for(int I=0;I<3;++I)
            if(XS[I+1]>XS[I] && YS[J+1]>YS[J])DrawTexture(MenuMaskPtr,XS[I],YS[J],XS[I+1]-XS[I],YS[J+1]-YS[J],U[I],U[J],U[I+1]-U[I],U[J+1]-U[J],Tint,BLEND_Translucent);
    };
    const auto& Round=MenuRound;
    auto Frame=[&](float X,float T,float A,float B,FLinearColor Fill,FLinearColor Edge)
    {
        Round(X,T+3,A,B,14,C(TEXT("142421")));
        Round(X,T,A,B,14,Edge);
        Round(X+2,T+2,A-4,B-4,12,Fill);
        Rect(X+15,T+3,A-30,1,Cream.CopyWithNewOpacity(.18f));
    };
    // Symmetric frame keeps header, body and scrolling masks inside one inset.
    auto Panel=[&](float X,float Y,float A,float B,bool Divide=true)
    {
        MenuRound(X-2,Y-1,A+4,B+6,18,C(TEXT("0b191c")));
        MenuRound(X,Y,A,B,16,C(TEXT("daab63")));
        MenuRound(X+2,Y+2,A-4,B-4,14,C(TEXT("55402b")));
        MenuRound(X+4,Y+4,A-8,B-8,12,C(TEXT("123531")));
        // Eight slices retain the same stem width on the shop and compact confirmations.
        static const FString Key=TEXT("PanelVine");
        if(!Icons.Contains(Key))
        {
            TArray<uint8> Bytes;
            FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Data/Type/PanelVine.png")));
            Icons.Add(Key,FImageUtils::ImportBufferAsTexture2D(Bytes));
        }
        if(auto* Vine=Icons[Key].Get())
        {
            const float U[]={0,64/1024.f,960/1024.f,1},V[]={0,64/544.f,480/544.f,1};
            const float XS[]={Pixel(X*S),Pixel((X+64)*S),Pixel((X+A-64)*S),Pixel((X+A)*S)};
            const float YS[]={Pixel(Y*S),Pixel((Y+64)*S),Pixel((Y+B-64)*S),Pixel((Y+B)*S)};
            for(int J=0;J<3;++J)for(int I=0;I<3;++I)if(I!=1||J!=1)
                DrawTexture(Vine,XS[I],YS[J],XS[I+1]-XS[I],YS[J+1]-YS[J],U[I],V[J],U[I+1]-U[I],V[J+1]-V[J],FLinearColor::White.CopyWithNewOpacity(.88f),BLEND_Translucent);
        }
        if(Divide)Rect(X+26,Y+75,A-52,1,C(TEXT("45614e")));
    };
    auto Heading=[&](const FString& Label,float X,float MidY,float Span,float FontSize=1.5f)
    {
        Txt(Label,X+12,MidY-9*FontSize,Span-24,Gold,FontSize,true);
    };
    auto Hit=[&](int32 Id,float X,float T,float A,float B){
        FBox2D Box(SafeOrigin+FVector2D(X*S,T*S),SafeOrigin+FVector2D((X+A)*S,(T+B)*S));
        Buttons.Emplace(Box,Id);
        const bool Flash=Id>0 && PC->FlashCommand==Id && PC->FlashUntil>FPlatformTime::Seconds();
        const bool Pressed=Id>0 && Mobile && PC->bContact[0] && !PC->bGesture && PC->TouchCommand==Id;
        return Pressed || Flash || (!Mobile && Box.IsInside(Mouse));
    };
    // Blender sheets are sampled in real time, independently of combat speed.
    enum class EFx { Daisy, Leaves, Scatter, Fire, Petal, Frost, Poison, OrchidBloom, Luck, Vines, Spores, Wreath, Impact, Roots, Growth };
    const double MotionClock=FPlatformTime::Seconds();
    if(!Icons.Contains(TEXT("RootMotion")))
        Icons.Add(TEXT("RootMotion"),LoadObject<UTexture2D>(nullptr,TEXT("/Game/Art/Gameplay/GroveUI/T_RootMotion.T_RootMotion")));
    if(!Icons.Contains(TEXT("DewGrowth")))
        Icons.Add(TEXT("DewGrowth"),LoadObject<UTexture2D>(nullptr,TEXT("/Game/Art/Gameplay/GroveUI/T_DewGrowth.T_DewGrowth")));
    const float LoopFX=PC->ReducedMotion?.28f:float(FMath::Fmod(MotionClock*60.,32.)/32.);
    auto Motion=[&](EFx Kind,FVector2D At,float Size,float Phase,FLinearColor Tint=FLinearColor::White)
    {
        if(Size<1 || Tint.A<=.01f)return;
        const bool Wide=Kind==EFx::Luck || Kind==EFx::Roots || Kind==EFx::Growth;
        const bool CastFX=Kind>=EFx::Vines;
        const FString Name=Kind==EFx::Growth?TEXT("DewGrowth"):Kind==EFx::Roots?TEXT("RootMotion"):Wide?TEXT("LuckyPetals"):CastFX?TEXT("GroveCasts"):TEXT("GroveMotion");
        if(!Icons.Contains(Name))
        {
            const FString Path=FString::Printf(TEXT("/Game/Art/Gameplay/GroveUI/T_%s.T_%s"),*Name,*Name);
            Icons.Add(Name,LoadObject<UTexture2D>(nullptr,*Path));
        }
        auto* Tex=Icons[Name].Get();
        if(!Tex)return;
        const int N=Wide?8:16,Count=(Wide || CastFX)?64:32;
        const int FrameFX=(Wide?0:CastFX?(int(Kind)-int(EFx::Vines))*64:int(Kind)*32)+FMath::Clamp(int(Phase*Count),0,Count-1);
        const float Pad=1.f/Tex->GetSizeX();
        DrawTexture(Tex,(At.X-Size*.5)*S,(At.Y-Size*.5)*S,Size*S,Size*S,
            (FrameFX%N)/float(N)+Pad,(FrameFX/N)/float(N)+Pad,1.f/N-2*Pad,1.f/N-2*Pad,Tint,BLEND_Translucent);
    };
    ON_SCOPE_EXIT
    {
        const float AgeFX=float(MotionClock-PC->ClickAt);
        if(!PC->ReducedMotion && AgeFX>=0 && AgeFX<.534f)
            Motion(EFx::Scatter,(PC->MenuPoint-SafeOrigin)/S,120,AgeFX*1.875f);
    };
    auto Art=[&](FString Name,float X,float T,float A,float B,FLinearColor Tint=FLinearColor::White,bool Add=false)
    {
        if(!Icons.Contains(Name))
        {
            FString Path=FString::Printf(TEXT("/Game/Art/Gameplay/%s/T_%s.T_%s"),Name==TEXT("Glint")?TEXT("Edging"):TEXT("GroveUI"),*Name,*Name);
            Icons.Add(Name,LoadObject<UTexture2D>(nullptr,*Path));
        }
        if(auto* Tex=Icons[Name].Get()) DrawTexture(Tex,Pixel(X*S),Pixel(T*S),Pixel((X+A)*S)-Pixel(X*S),Pixel((T+B)*S)-Pixel(T*S),0,0,1,1,Tint,BLEND_Translucent);
    };
    // The eight button faces share one texture. Keep input bounds stable during feedback.
    auto LeafKey=[&](int Style,float X,float T,float A,float B,bool Pressed,float Alpha=1.f)
    {
        static const FString KeyAtlas=TEXT("LeafKeys");
        if(!Icons.Contains(KeyAtlas))Icons.Add(KeyAtlas,LoadObject<UTexture2D>(nullptr,TEXT("/Game/Art/Gameplay/GroveUI/T_LeafKeys.T_LeafKeys")));
        if(auto* Face=Icons[KeyAtlas].Get())
            DrawTexture(Face,Pixel((X-2)*S),Pixel((T-3)*S),Pixel((X+A+2)*S)-Pixel((X-2)*S),Pixel((T+B+3)*S)-Pixel((T-3)*S),
                .5f*(Style%2),.25f*(Style/2),.5f,.25f,Pressed?FLinearColor(1.24f,1.24f,1.24f,Alpha):FLinearColor::White.CopyWithNewOpacity(Alpha),BLEND_Translucent);
    };
    enum class ETrim{Rim,Inset,Wreath,Socket,Vine,Label,Tab,Wave,Bank,Plant,Book,Tick};
    auto GroveTrim=[&](ETrim Style,float X,float T,float A,float B,FLinearColor Tint=FLinearColor::White)
    {
        static const FIntVector4 Region[]={
            {0,0,256,256},{256,0,256,256},{512,0,256,256},{768,0,256,256},
            {1024,0,160,960},{1192,0,528,136},{1192,142,528,136},
            {0,260,1024,150},{0,412,1024,150},{0,566,1024,452},
            {1176,320,868,692},{1760,6,272,272}
        };
        static const FString Name=TEXT("GroveTrims");
        if(!Icons.Contains(Name))Icons.Add(Name,LoadObject<UTexture2D>(nullptr,TEXT("/Game/Art/Gameplay/GroveUI/T_GroveTrims.T_GroveTrims")));
        const auto& R=Region[int(Style)];
        if(auto* Tex=Icons[Name].Get())
            DrawTexture(Tex,Pixel(X*S),Pixel(T*S),Pixel((X+A)*S)-Pixel(X*S),Pixel((T+B)*S)-Pixel(T*S),
                R.X/2048.f,R.Y/1024.f,R.Z/2048.f,R.W/1024.f,Tint,BLEND_Translucent);
    };
    auto Portrait=[&](FString Id,float X,float T,float Size,bool Seed=false)
    {
        FString Name=Id.IsEmpty()?FString(TEXT("Keeper")):FString(Seed?TEXT("Kernel"):TEXT("Crown"))+Id;
        if(!Icons.Contains(Name))
        {
            FString Path=FString::Printf(TEXT("/Game/Art/Gameplay/%s/T_Icon%s.T_Icon%s"),Name==TEXT("Keeper")?TEXT("Garden"):TEXT("Nursery"),*Name,*Name);
            Icons.Add(Name,LoadObject<UTexture2D>(nullptr,*Path));
        }
        if(auto* Tex=Icons[Name].Get()) DrawTexture(Tex,Pixel(X*S),Pixel(T*S),Pixel(Size*S),Pixel(Size*S),0,0,1,1,FLinearColor::White,BLEND_Translucent);
    };
#include "SeedSporeStartMenu.inl"
#include "SeedSporeScenesHUD.inl"
    auto PathArrow=[&](FVector2D Q,FVector2D D,FLinearColor Tint,float ScaleFX)
    {
        const FVector2D N(-D.Y,D.X);
        for(int Sign:{-1,1})
        {
            const auto Tail=Q+(-D*5+N*Sign*5)*ScaleFX;
            Line(Tail,Q+D*(3*ScaleFX),Ink.CopyWithNewOpacity(.88f),5.f*ScaleFX);
            Line(Tail,Q+D*(3*ScaleFX),Tint.CopyWithNewOpacity(.95f),2.3f*ScaleFX);
        }
    };
    auto GuideArrow=[&](FVector2D TipPoint,FVector2D Direction)
    {
        const auto D=Direction.GetSafeNormal();
        const FVector2D Across(-D.Y,D.X);
        const auto End=TipPoint-D*(PC->ReducedMotion?0.:5.+5.*FMath::Sin(Now*5));
        for(int Pass=0;Pass<2;++Pass)
        {
            const auto Tint=Pass?Gold:Ink;
            const float Stroke=Pass?10:17;
            Line(End-D*61,End,Tint,Stroke);
            for(int Sign:{-1,1})Line(End-D*24+Across*(Sign*23),End,Tint,Stroke);
        }
    };
    auto HedgeIcon=[&](float X,float Top,float D)
    {
        MenuRound(X,Top+D*.14f,D,D*.81f,D*.22f,C(TEXT("193e2a")));
        MenuRound(X+D*.04f,Top+D*.06f,D*.92f,D*.70f,D*.21f,C(TEXT("468340")));
        MenuRound(X+D*.09f,Top,D*.82f,D*.53f,D*.18f,C(TEXT("8aba45")));
        Art(TEXT("Sprig"),X+D*.26f,Top-D*.03f,D*.48f,D*.48f);
    };

    if(PC->TourTime>=0 && PC->TourPage>=0)
    {
        auto DrawTour=[&](){
        const bool MazeFX=PC->TourPage==1, TreeFX=PC->TourPage==2;
        const auto& Stops=M->GetActiveRoute();
        auto PinFX=[&](FVector Point,const TCHAR* Label)
        {
            FVector2D At;
            if(!PC->ProjectWorldLocationToScreen(Point,At,true))return;
            At=(At-SafeOrigin)/S;
            const float L=FMath::Clamp(float(At.X)-144,8.f,W-296);
            const float V=FMath::Max(12.f,float(At.Y)-(TreeFX?290:180));
            MenuRound(L,V,288,61,22,Ink);
            Txt(Label,L+7,V+13,274,Gold,1.58f,true);
            GuideArrow({At.X,V+140},{0,1});
        };
        const float DemoTime=PC->ReducedMotion?7.f:FMath::Fmod(PC->TourTime,10.f);
        const int Layout=PC->MazeSlide;
        if(MazeFX)
        {
            // GardenMazePlate renders the three stages. Coordinates follow the projected
            // pathfinder output (DemoMark) in that 1560 x 840 capture.
            const double Ratio=FMath::Max(double(ShadeWidth+4)/1560.,double(ShadeHeight+4)/840.);
            const double OriginX=-SafeOrigin.X/S+(ShadeWidth-1560*Ratio)*.5;
            const double OriginY=FMath::Clamp((H-165)*.5-354*Ratio,ShadeHeight-SafeOrigin.Y/S-840*Ratio,-SafeOrigin.Y/S);
            Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight,Ink);
            Art(Layout==0?TEXT("MazeOpen"):Layout==1?TEXT("MazeFirst"):TEXT("MazeBoth"),OriginX,OriginY,1560*Ratio,840*Ratio);
            auto ProjectDemo=[&](double X,double Row){return FVector2D(OriginX+(1135.4+64.62*X)*Ratio,OriginY+(392.3+50.2*Row)*Ratio);};
            TArray<FVector2D,TInlineAllocator<10>> Trace;
            Trace.Add(ProjectDemo(-12,0));
            if(Layout){
                Trace.Add(ProjectDemo(-9,0));Trace.Add(ProjectDemo(-8,1));
                Trace.Add(ProjectDemo(-6,1));Trace.Add(ProjectDemo(-5,0));
            }
            if(Layout>=2){
                Trace.Add(ProjectDemo(-5,-1));Trace.Add(ProjectDemo(-3,-1));Trace.Add(ProjectDemo(-2,0));
            }
            Trace.Add(ProjectDemo(-.6,0));
            double LengthFX=0;
            for(int I=1;I<Trace.Num();++I){
                LengthFX+=(Trace[I]-Trace[I-1]).Size();

            }
            auto AlongDemo=[&](double Distance){
                for(int I=1;I<Trace.Num();++I){
                    const auto D=Trace[I]-Trace[I-1];
                    if(Distance<=D.Size())return Trace[I-1]+D.GetSafeNormal()*Distance;
                    Distance-=D.Size();
                }
                return Trace.Last();
            };
            for(double At=32;At<LengthFX-15;At+=78*Ratio){
                const auto P=AlongDemo(At),Dir=(P-AlongDemo(At-6)).GetSafeNormal();
                PathArrow(P,Dir,Cream,1.34f);
            }
            for(int K=0;K<3;++K){
                const auto P=AlongDemo(LengthFX*FMath::Frac(DemoTime*.215f+K/3.f));
                if(Layout>0 && K==0)
                {
                    const FVector2D Shooters[]={ProjectDemo(-7,-2),ProjectDemo(-4,2)};
                    for(int J=0;J<(Layout==1?1:2);++J)
                    {
                        const auto Origin=Shooters[J];
                        if((Origin-P).Size()>255*Ratio)continue;
                        const double Phase=PC->ReducedMotion?.78:FMath::Frac(PC->TourTime*1.85);
                        const auto Shot=FMath::Lerp(Origin,P,Phase);
                        Line(Shot-(P-Origin).GetSafeNormal()*18,Shot,Gold,6);
                        MenuRound(Shot.X-7,Shot.Y-7,14,14,7,Cream);
                        if(Phase>.8)Motion(EFx::Impact,P,72,(Phase-.8)*5);
                    }
                }
                Art(TEXT("Bug"),P.X-21,P.Y-21,42,42);
            }
            if(Layout==0)
            {
                // Show five real seed portraits before showing the result of keeping Poppy.
                const float Mid=W*.5f;
                const float Top=FMath::Max(10.f,float(ProjectDemo(-7,0).Y)-220.f);
                const TCHAR* Seeds[]={TEXT("h001"),TEXT("h002"),TEXT("h005"),TEXT("h000"),TEXT("h003")};
                MenuRound(Mid-307,Top,614,159,25,Ink.CopyWithNewOpacity(.94f));
                Txt(TEXT("Here we kept the red Poppy"),Mid-286,Top+14,572,Gold,1.38f,true);
                for(int J=0;J<5;++J)
                {
                    const float X=Mid+(J-2)*108, CY=Top+98;
                    const bool Pick=J==2;
                    const float R=Pick?48.f:39.f;
                    MenuRound(X-R,CY-R,2*R,2*R,R,Pick?Gold:C(TEXT("446059")));
                    MenuRound(X-R+4,CY-R+4,2*R-8,2*R-8,R-4,Ink);
                    Portrait(Seeds[J],X-R+3,CY-R+3,2*R-6);
                }
            }
            if(Layout==1)
            {
                const auto Poppy=ProjectDemo(-7,-2);
                const auto Hedge=ProjectDemo(-7,-3);
                Line({Poppy.X-48,Poppy.Y},{Poppy.X-108,Poppy.Y},Gold,4);
                MenuRound(Poppy.X-301,Poppy.Y-24,201,48,16,Ink);
                Txt(TEXT("Poppy shoots"),Poppy.X-292,Poppy.Y-12,183,Gold,1.26f,true);
                Line({Hedge.X+42,Hedge.Y},{Hedge.X+95,Hedge.Y},Mint,4);
                MenuRound(Hedge.X+89,Hedge.Y-24,147,48,16,Ink);
                Txt(TEXT("Hedge"),Hedge.X+94,Hedge.Y-12,137,Mint,1.26f,true);
            }
            if(Layout && Layout<3){
                const auto Gap=Layout==1?ProjectDemo(-7,1):ProjectDemo(-4,-1);
                const int Side=Layout==1?1:-1;
                MenuRound(Gap.X-105,Gap.Y+(Side>0?56:-101),210,44,14,Ink);
                Txt(TEXT("Open gap"),Gap.X-96,Gap.Y+(Side>0?62:-95),192,Gold,1.32f,true);
                for(int Sign:{-1,1})Line(Gap+FVector2D(Sign*13,Side*43),Gap+FVector2D(0,Side*28),Gold,6);
            }
        }
        else if(TreeFX)
        {
            // Tutorial-only demonstration. No simulated damage or live enemies.
            FVector2D HeartAt;
            PC->ProjectWorldLocationToScreen(M->HeartBase,HeartAt,true);
            HeartAt=(HeartAt-SafeOrigin)/S;
            const float TimeFX=PC->ReducedMotion?2.28f:FMath::Fmod(PC->TourTime,6.4f);
            const int Cost=PC->GroveDemoLoss();
            const float Since=TimeFX-Cost*1.65f;
            const float Impact=Cost>0 && !PC->ReducedMotion?1-FMath::SmoothStep(0.f,.52f,Since):0.f;
            const float Badge=W-294, RowTop=FMath::Max(12.f,float(HeartAt.Y)-162);
            MenuRound(Badge,RowTop,272,124,22,Ink);
            Txt(TEXT("Animal Grove"),Badge+10,RowTop+9,252,Gold,1.46f,true);
            Art(TEXT("Heart"),Badge+62-Impact*6,RowTop+55-Impact*6,49+12*Impact,49+12*Impact);
            Txt(FString::FromInt(25-Cost),Badge+118,RowTop+47,92,Impact>.3f?C(TEXT("ff8963")):Cream,2.25f,true);
            if(Cost<3)
            {
                const float Walk=Since/1.65f;
                const auto Approach=(Stops.Last()-Stops[Stops.Num()-2]).GetSafeNormal2D();
                FVector2D BugAt;
                PC->ProjectWorldLocationToScreen(Stops.Last()-Approach*(SeedSporeBoard::Cell*5.*(1.-Walk)),BugAt,true);
                BugAt=(BugAt-SafeOrigin)/S;
                Art(TEXT("Bug"),BugAt.X-26,BugAt.Y-26+4*sin(24*Walk),52,52);
            }
            if(Cost>0 && Since<1.12f)
            {
                const float Rise=PC->ReducedMotion?0:Since*62;
                Art(TEXT("Glint"),HeartAt.X-119-2.5*SeedSporeBoard::Cell*W/Gardener->GetViewWidth(),HeartAt.Y-110,238,238,FLinearColor(1,.14f,.05f,.85f*Impact));
                Txt(TEXT("-1"),HeartAt.X-88-2.5*SeedSporeBoard::Cell*W/Gardener->GetViewWidth(),HeartAt.Y-102-Rise,176,C(TEXT("ff9671")),2.25f,true);
            }
        }
        else
        {
            const auto GatePoint=SeedSporeBoard::Snap(Stops[0]);
            const auto Bend=SeedSporeBoard::Snap(Stops[1]);
            const auto Inward=(Bend-GatePoint).GetSafeNormal2D();
            const auto Outward=(SeedSporeBoard::Snap(Stops[2])-Bend).GetSafeNormal2D();
            const double UnitFX=SeedSporeBoard::Cell;
            const double Run=FVector::Dist2D(GatePoint,Bend)/UnitFX;
            for(int J=0;J<3;++J)
            {
                const double Distance=FMath::Fmod((PC->ReducedMotion?.48:PC->TourTime)*1.88+J*(Run+2.4)/3.,Run+2.4);
                const double Beyond=Distance-Run;
                const double Size=48.*FMath::SmoothStep(0.,.28,Distance)*
                    (Beyond<0?FMath::SmoothStep(1.,1.55,-Beyond):FMath::SmoothStep(.45,.95,Beyond));
                if(Size<1)continue;
                const auto Spot=Bend+(Beyond<0?Inward:Outward)*Beyond*UnitFX;
                FVector2D AtBug;
                if(PC->ProjectWorldLocationToScreen(Spot,AtBug,true))
                {
                    AtBug=(AtBug-SafeOrigin)/S;
                    Art(TEXT("Bug"),AtBug.X-Size*.5,AtBug.Y-Size*.5+3*sin(Distance*13),Size,Size);
                }
            }
            PinFX(GatePoint,TEXT("Bugs enter here"));
            PinFX(M->HutCenter(1),TEXT("First hut"));
        }
        const float L=W*.5f-585,V=H-179;
        MenuRound(L,V,1170,151,28,Gold);
        MenuRound(L+3,V+3,1164,145,25,Ink);
        Art(MazeFX?TEXT("Sprig"):TreeFX?TEXT("Heart"):TEXT("Bug"),L+32,V+38,74,74);
        static const TCHAR* const Titles[]={TEXT("Let's plant our first 5 seeds!"),TEXT("See those 4 hedges?"),
            TEXT("Let's leave a gap here"),TEXT("Look at that! We made a maze!")};
        static const TCHAR* const Copy[]={TEXT("That's one roll. Each round, pick one seed to keep. It shoots on its own!"),
            TEXT("The seeds we didn't keep grew into hedges. Ground bugs go around them."),
            TEXT("Now leave a gap on the other side. Watch the bugs zigzag!"),
            TEXT("Our seeds get more time to shoot. Watch out for bugs that fly over hedges!")};
        Txt(MazeFX?Titles[Layout]:TreeFX?TEXT("Each animal is one life"):TEXT("Protect your Animal Grove"),L+114,V+(MazeFX?10:19),832,Gold,2.05f,true);
        Txt(MazeFX?Copy[Layout]:TreeFX?TEXT("We lose lives when bugs get in. If we run out, the game ends."):TEXT("See the bugs going through the huts? Let's stop them before they reach our grove."),L+114,V+(MazeFX?61:86),832,Cream,1.52f,true);
        const float BX=L+966,BY=V+33;
        Hit(-1,0,0,W,H);
        if(MazeFX)for(int J=0;J<4;++J)
        {
            const float X=L+585+(J-1.5f)*52;
            Hit(2710+J,X-25,V+98,50,52);
            const float R=Layout==J?9:6;
            MenuRound(X-R,V+122-R,2*R,2*R,R,FLinearColor::White.CopyWithNewOpacity(Layout==J?1.f:.46f));
        }
        const bool OverNext=Hit(97+PC->TourPage,BX,BY,180,85);
        LeafKey(3,BX,BY,180,85,OverNext);
        ButtonText(TEXT("Next"),BX+9,BY+22,124,Ink,1.78f,true);
        Line({BX+139,BY+30},{BX+151,BY+42},Ink,5);
        Line({BX+151,BY+42},{BX+139,BY+54},Ink,5);
        if(!PC->ReducedMotion)
        {
            const float FadeFX=1-FMath::SmoothStep(0.f,.19f,PC->TourTime);
            if(FadeFX>0) Rect(-120,-120,W+240,H+240,Ink.CopyWithNewOpacity(FadeFX));
        }
#if WITH_EDITOR
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenLessonCheck")) || FParse::Param(FCommandLine::Get(),TEXT("GardenMenuCheck")))
        {
            static int ShotFX=0;
            if(PC->TourTime>(MazeFX?6.3f:TreeFX?2.04f:1.47f) && ShotFX==PC->TourPage)
            {
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide")/(ShotFX==1?TEXT("TourMaze.png"):ShotFX?TEXT("TourTree.png"):TEXT("TourGate.png"))),true,false);
                ++ShotFX;
            }
            if(PC->TourTime>(MazeFX?7.f:4.f))
            {
                const FVector2D Tap=SafeOrigin+FVector2D(BX+90,BY+42)*S;
                if(CommandAt(Tap)!=97+PC->TourPage)FPlatformMisc::RequestExit(false);
                else if(Mobile)
                {
                    PC->TouchStartAt(ETouchIndex::Touch1,FVector(Tap,0));
                    PC->TouchEndAt(ETouchIndex::Touch1,FVector(Tap,0));
                }
                else PC->ClickCommand(CommandAt(Tap),Tap);
            }
        }
#endif
        };
        DrawTour();
        return;
    }
    auto Icon=[&](ASeedSporeTower* Plant,float X,float T,float Size)
    {
        Portrait(Plant?Plant->GetTowerId():FString(),X,T,Size,Plant && Plant->BloomRemaining()>.51f);
    };
    auto Button=[&](int32 Key,FString Label,float X,float T,float Width,bool Active=false)
    {
        const bool Hover=Hit(Key,X,T-(Mobile?13:0),Width,Mobile?61:35);
        const float Pad=Mobile?2.f:0.f;
        LeafKey(Active?2:0,X,T-Pad,Width,35+2*Pad,Hover);
        const float Gutter=FMath::Clamp(.085f*Width,8.f,16.f);
        ButtonText(Label,X+Gutter,T+8.5f,Width-2*Gutter,Active||Hover?Cream:Gold,.99f,true);
    };
    // The board is orthographic. Project the basis once per draw, including camera shake
    // and the phone safe area, instead of rebuilding the view for every leaf and arrow.
    auto ProjectPoint=[&](FVector P)
    {
        FVector2D Pixel(0,0);
        PC->ProjectWorldLocationToScreen(P,Pixel,true);
        return (Pixel-SafeOrigin)/S;
    };
    const FVector Pivot=Gardener->GetFocus();
    const FVector2D UV0=ProjectPoint(Pivot);
    const FVector2D AxisX=(ProjectPoint(Pivot+FVector(1024,0,0))-UV0)/1024.;
    const FVector2D AxisY=(ProjectPoint(Pivot+FVector(0,1024,0))-UV0)/1024.;
    const FVector2D AxisZ=(ProjectPoint(Pivot+FVector(0,0,1024))-UV0)/1024.;
    auto Screen=[&](FVector P)
    {
        const auto Delta=P-Pivot;
        return UV0+Delta.X*AxisX+Delta.Y*AxisY+Delta.Z*AxisZ;
    };
#include "SeedSporeFusionHUD.inl"
    // Mist follows the grove in world space. The clear inner lip stops outside the build grid.
    if(M->SceneryBounds.IsValid)
    {
        const auto MistA=Screen(M->SceneryBounds.Min);
        const auto MistB=Screen(M->SceneryBounds.Max);
        const double Drift=PC->UsesReducedMotion()?0.:FMath::Fmod(MotionClock*.008,1.);
        auto MistStrip=[&](bool Vertical,bool Reverse,double Edge,double UnitPx,double PhaseOffset)
        {
            const double Depth=FMath::Max(UnitPx*SeedSporeBoard::Cell*19.5,(Vertical?W:H)*.59+80.);
            const double StartEdge=Reverse?Edge:Edge-Depth;
            if(StartEdge+Depth< -120 || StartEdge>(Vertical?W:H)+120 || Depth<1.)return;
            const FString MistKey=Vertical?TEXT("MistWest"):TEXT("MistNorth");
            if(!Icons.Contains(MistKey))
            {
                const FString MistPath=FString::Printf(TEXT("/Game/Art/Gameplay/GroveUI/T_%s.T_%s"),*MistKey,*MistKey);
                Icons.Add(MistKey,LoadObject<UTexture2D>(nullptr,*MistPath));
            }
            auto* FogTex=Icons[MistKey].Get();
            if(!FogTex)return;
            const double LongEdge=(Vertical?H:W)+240.;
            const double RepeatLength=SeedSporeBoard::Cell*24.*(Vertical?AxisY.Size():AxisX.Size());
            const double Offset=(-120.-(Vertical?MistA.Y:MistA.X))/RepeatLength+PhaseOffset+(Reverse?-Drift:Drift);
            const float NearUV=Reverse?.998f:.002f, AcrossUV=Reverse?-.996f:.996f;
            DrawTexture(FogTex,(Vertical?StartEdge:-120.)*S,(Vertical?-120.:StartEdge)*S,
                (Vertical?Depth:LongEdge)*S,(Vertical?LongEdge:Depth)*S,
                Vertical?NearUV:Offset,Vertical?Offset:NearUV,Vertical?AcrossUV:LongEdge/RepeatLength,Vertical?LongEdge/RepeatLength:AcrossUV,
                FLinearColor(.036f,.121f,.079f,.43f),BLEND_Translucent);
        };
        MistStrip(true,false,MistA.X,AxisX.Size(),.05);
        MistStrip(true,true,MistB.X,AxisX.Size(),.61);
        MistStrip(false,false,MistA.Y,AxisY.Size(),.33);
        MistStrip(false,true,MistB.Y,AxisY.Size(),.78);
    }
    auto Ring=[&](FVector P,float R,FLinearColor Color,float Stroke,bool Foot=false)
    {
        auto O=Screen(P),U=Screen(P+FVector(R,0,0))-O,V=Screen(P+FVector(0,R,0))-O,Last=O+U;
        for(int32 I=1;I<=44;++I)
        {
            float A=2*PI*I/44;
            auto Next=O+U*FMath::Cos(A)+V*FMath::Sin(A);
            if(!Foot || I<=22) Line(Last,Next,Color,Stroke);
            Last=Next;
        }
    };
    auto Spark=[&](FVector2D A,float R,FLinearColor Col)
    {
        const float PhaseFX=PC->ReducedMotion?.2f:FMath::Frac(LoopFX+.26f);
        Motion(EFx::Petal,A,R*3.6f,PhaseFX,Col);
    };
    // World depth hides each arc under the models. Keep line width stable while zooming.
    TArray<FBatchedLine> GroundLines;
    const float UnitPerPixel=Gardener->GetViewWidth()/FMath::Max(1.f,W);
    auto GroundArc=[&](FVector Center,float Radius,FLinearColor Hue,float Width,bool OnRim=false)
    {
        if(Radius<=0.f)return;
        Center.Z=SeedSporeBoard::SoilZ+SeedSporeBoard::SoilTop+6.;
        if(OnRim)
        {
            Center.Y+=SeedSporeBoard::SoilTop/FMath::Tan(FMath::DegreesToRadians(SeedSporeBoard::CameraDownAngle));
            Center.Z=SeedSporeBoard::SoilZ+SeedSporeBoard::Cell*.122;
        }
        const int Steps=Radius>150.f?112:64;
        FVector Prev=Center+FVector(Radius,0,0);
        for(int J=1;J<=Steps;++J)
        {
            const double A=2.*PI*J/Steps;
            const FVector Next=Center+FVector(Radius*cos(A),Radius*sin(A),0);
            GroundLines.Emplace(Prev,Next,Hue,-1.f,Width*UnitPerPixel,SDPG_World);
            Prev=Next;
        }
    };
    const auto Violet=C(TEXT("bf72ff")),Lavender=C(TEXT("efd6ff"));
    const float DrawPulse=PC->ReducedMotion?1.f:.76f+.24f*FMath::Sin(Now*5);
    if(M->Draft.IsEmpty())
    {
        LastDrawSeed.Reset(); DrawSelection.Reset(); DrawType.Reset(); LuckySeeds.Reset();
        DrawProducts.Reset(); DrawPage=INDEX_NONE; LuckyAt=-10;
    }
    else if(LastDrawSeed!=M->Draft.Last() || DrawSelection.Get()!=Selected || (Selected && DrawType!=Selected->GetTowerId()) || DrawPage!=PC->RecipePage)
    {
        const bool Added=LastDrawSeed!=M->Draft.Last();
        DrawType=Selected?Selected->GetTowerId():FString();
        LastDrawSeed=M->Draft.Last(); DrawSelection=Selected; DrawPage=PC->RecipePage;
        LuckySeeds.Reset();
        TArray<ASeedSporeTower*> Used;
        FString Product;
        auto Highlight=[&]()
        {
            LuckySeeds.Reset();
            for(auto* Seed:Used) LuckySeeds.Add(Seed);
        };
        // Preview only. The combine command still requires all five placements.
        bool Discovered=false;
        auto* Book=M->GetReferenceData();
        for(int R=0;Book && R<Book->GetRecipeCount();++R)
        {
            for(auto Seed:M->Draft)
            {
                if(!M->MatchRecipe(Seed.Get(),R,Used,Product,true)) continue;
                const bool First=Added && !DrawProducts.Contains(Product);
                if(LuckySeeds.IsEmpty() || (First && !Discovered)) Highlight();
                if(First){DrawProducts.Add(Product);Discovered=true;}
                break;
            }
        }
        if(Discovered)
        {
            LuckyAt=Now;
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->GardenSound(TEXT("LuckyBloom"));
        }
        if(!M->GetRollsLeft() && Selected && M->Draft.Contains(Selected))
        {
            const auto Choices=M->MatchingRecipes(Selected);
            if(Choices.Num() && M->MatchRecipe(Selected,Choices[PC->RecipePage%Choices.Num()],Used,Product)) Highlight();
        }
    }
    if(!M->ExhibitionWave && Now>=CheckTime)
    {
        // XP, shots and position do not affect recipes. Skip the full recipe search
        // while the same plants and draft are in play.
        const bool WasClear=Ready.IsEmpty();
        CheckTime=Now+.24f;
        bool Changed=InputRolls!=M->GetRollsLeft() || InputBuild!=M->InBuildPhase();
        InputRolls=M->GetRollsLeft();
        InputBuild=M->InBuildPhase();
        int32 N=0;
        if(!M->IsGameOver())
            for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It,++N)
            {
                const bool Rolling=M->Draft.Contains(*It);
                if(!LastInputs.IsValidIndex(N))LastInputs.AddDefaulted();
                auto& Row=LastInputs[N];
                if(Row.Plant.Get()!=*It || Row.Type!=It->GetTowerId() || Row.Draft!=Rolling)
                {
                    Row={*It,It->GetTowerId(),Rolling};
                    Changed=true;
                }
            }
        if(N!=LastInputs.Num()){LastInputs.SetNum(N,EAllowShrinking::No);Changed=true;}
        if(Changed)
        {
            Ready.Reset();
            for(const auto& Row:LastInputs)
            {
                auto* Plant=Row.Plant.Get();
                FString Out;
                if(M->CanMerge(Plant,2,Out)||M->CanMerge(Plant,4,Out)||M->MatchingRecipes(Plant).Num())Ready.Add(Plant);
            }
        }
        if(WasClear && Ready.Num() && LuckySeeds.IsEmpty())
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->GardenSound(TEXT("Ready"));
    }
    if(!M->ExhibitionWave && !M->IsGameOver() && !Gardener->IsHidden()) for(auto P:Ready) if(P.IsValid() && !LuckySeeds.Contains(P))
    {
        auto V=P->GetActorLocation();
        auto Base=Screen(V);
        const double Buffer=(P->CrownWidth()+P->CrownHeight())*FMath::Max(AxisX.Size(),AxisZ.Size())+80;
        if(Base.X < -Buffer || Base.X>W+Buffer || Base.Y < -Buffer || Base.Y>H+Buffer)continue;
        Art(TEXT("Glint"),Base.X-30,Base.Y-14,60,36,FLinearColor(1,.52f,.05f,.28f),true);
        const float R=FMath::Max(61.f,P->CrownWidth()*.51f);
        GroundArc(V,R+5*FMath::Sin(5*Now),Gold,1.55f);
        for(int J=0;J<6;++J)
        {
            float A=Now*2+J*PI/3,L=FMath::Frac(Now*.77f+J*.1667f);
            Spark(Screen(V+FVector(R*cos(A),R*sin(A),16+L*P->CrownHeight()*.94f)),3*FMath::Sin(L*PI),Gold);
        }
    }
    if(!GuideOpen && !Gardener->IsHidden()) for(auto P:LuckySeeds) if(P.IsValid())
    {
        const FVector Foot=P->GetActorLocation();
        const float Radius=float(SeedSporeBoard::Cell*.48);
        GroundArc(Foot,Radius+4,Violet,5,true);
        GroundArc(Foot,Radius+7,Lavender.CopyWithNewOpacity(DrawPulse),1.7f,true);
        const auto Center=Screen(Foot);
        Art(TEXT("Glint"),Center.X-40,Center.Y-27,80,50,Violet.CopyWithNewOpacity(.38f*DrawPulse));
        for(int I=0;I<4;++I)
        {
            const float A=I*PI*.5f+(PC->ReducedMotion?0.f:Now*1.6f);
            Spark(Screen(Foot+FVector(Radius*cos(A),Radius*sin(A),19)),4*DrawPulse,Lavender);
        }
    }
    const FLinearColor SeedTints[]={C(TEXT("e4e4ce")),C(TEXT("8dee81")),C(TEXT("ffcf57")),C(TEXT("e7a2ff")),C(TEXT("ff7200")),C(TEXT("ff5273"))};
    if(Selected)
    {
        const bool IsSeed=!Selected->IsSpore() && !Selected->IsHybrid();
        const int Rank=FMath::Clamp(Selected->GrowthTier(),0,5);
        const auto Hue=LuckySeeds.Contains(Selected)?Violet:IsSeed?SeedTints[Rank]:Mint;
        const auto Foot=Selected->GetActorLocation();
        const float RadiusFX=float(SeedSporeBoard::Cell*.465);
        GroundArc(Foot,RadiusFX,Hue,3.f,IsSeed);
        if(IsSeed)
        {
            const float Pulse=PC->ReducedMotion?0.f:2.f*FMath::Sin(Now*4);
            if(Rank>=2)GroundArc(Foot,RadiusFX+14+Pulse,Hue.CopyWithNewOpacity(.76f),1.6f,true);
            for(int I=0;I<=Rank;++I)
            {
                const float Angle=PI*.5f+(I-Rank*.5f)*.30f;
                const auto At=Screen(Foot+FVector(cos(Angle),sin(Angle),0)*(RadiusFX+11+Pulse));
                Spark(At,4.6f,Ink);Spark(At,3.f,Hue);
            }
        }
        GroundArc(Foot,Selected->GetRange()*SeedSporeBoard::ModelScale,FLinearColor(.85f,.95f,.52f,.62f),1.75f);
    }
    else if(Enemy) Ring(Enemy->GetActorLocation(),57,Red,2);
    else if(Stone) GroundArc(Stone->GetActorLocation(),float(SeedSporeBoard::HedgeWidth*.56),Gold,2.5f);
    else if(!Mobile && !Gardener->IsHidden()) Ring(Gardener->GetActorLocation(),65,Mint,Mobile?3.8f:1.7f);
    if(Selected && Selected->FocusedEnemy())
    {
        auto V=Selected->FocusedEnemy()->GetActorLocation();
        Ring(V,56,Red,2.5f);
        auto P=Screen(V+FVector(0,0,119));
        Line(P+FVector2D(-7,-6),P,Gold,3);Line(P+FVector2D(7,-6),P,Gold,3);
    }
    if(!Mobile && PC->PlantTime>0 && PC->GetOrders().Num())
    {
        const auto SiteCenter=Screen(PC->GetOrders()[0]);
        Round(SiteCenter.X-32,SiteCenter.Y+21,64,7,3,Ink);
        Rect(SiteCenter.X-30,SiteCenter.Y+23,60*FMath::Clamp(PC->PlantTime/PC->PlantDuration,0.f,1.f),3,Mint);
    }
    if(Mobile && PC->RockOrder.IsValid()) Ring(PC->RockOrder->GetActorLocation(),66,Gold,3);
    auto SeedTile=[&](const FString& Id,float X,float T,float D,bool Missing=false,bool Lit=false,bool Rail=false)
    {
        const auto* Entry=M->GetReferenceData()->FindTowerRecord(Id);
        const int RankId=Entry?SeedSporeGrades::Keys.IndexOfByKey(Entry->GetStringField(TEXT("grade"))):INDEX_NONE;
        const auto Rim=RankId>=0?SeedTints[RankId]:Gold;
        if(Lit) GroveTrim(ETrim::Rim,X-3,T-3,D+6,D+6,Cream);
        GroveTrim(ETrim::Rim,X,T,D,D,Rim);
        GroveTrim(ETrim::Inset,X,T,D,D);
        Portrait(Id,X+D*.055f,T+D*.03f,D*.89f);
        if(Missing)GroveTrim(ETrim::Inset,X,T,D,D,C(TEXT("b8c9c4")).CopyWithNewOpacity(.55f));
        if(Lit || (Rail && RankId>=3))GroveTrim(ETrim::Wreath,X,T,D,D);
    };
#include "SeedSporeBuildTouchHUD.inl"
    if(!GuideOpen && !PC->ShopOpen && !PC->InventoryOpen && !M->IsGameOver())
    {
        const auto& RouteFX=M->GetActiveRoute();
        if(M->InBuildPhase() && (PC->ShowPathArrows || M->bSchool) && !PC->Fusing() && !(M->bSchool && M->WaveReady && PC->NextLesson(M).Key==2708))
        {
            const bool FlyingFX=M->AirWave();
            const auto& Course=FlyingFX?RouteFX:M->Ground;
            const auto ColorFX=FlyingFX?C(TEXT("adebff")):Cream;
            const double ProjectedRow=(Screen(RouteFX[0]+FVector(0,SeedSporeBoard::Cell,0))-Screen(RouteFX[0])).Size();
            const double Spacing=2.*FMath::Clamp(.94*ProjectedRow,37.,66.);
            TArray<FVector2D,TInlineAllocator<64>> DrawnArrows;
            TSet<TPair<FVector,FVector>> Segments;
            TArray<FVector2D,TInlineAllocator<8>> HutPixels;
            if(M->FullGrove())for(int I=1;I+1<RouteFX.Num();++I)HutPixels.Add(Screen(M->HutCenter(I)));
            TArray<FVector2D,TInlineAllocator<16>> Colonies;
            for(const auto& Input:LastInputs)
                if(auto* Plant=Input.Plant.Get(); Plant && Plant->IsSpore())Colonies.Add(Screen(Plant->GetActorLocation()));
            const double ColonyGap=FMath::Square(ProjectedRow*.64+6.);
            for(int I=1;I<Course.Num();++I)Segments.Add(TPair<FVector,FVector>(Course[I-1],Course[I]));
            double DistanceFX=PC->ReducedMotion?33.:FMath::Fmod(double(Now)*34.,Spacing);
            for(int I=1;I<Course.Num();++I)
            {
                const auto A=Screen(Course[I-1]),B=Screen(Course[I]);
                const double LengthFX=(B-A).Size();
                const auto D=(B-A).GetSafeNormal();
                const FVector2D N(-D.Y,D.X);
                const double ShiftFX=Segments.Contains(TPair<FVector,FVector>(Course[I],Course[I-1]))?FMath::Min(10.,ProjectedRow*.12):0.;
                for(;DistanceFX<LengthFX;DistanceFX+=Spacing)
                {
                    const auto Q=A+D*DistanceFX+N*ShiftFX;
                    if(Q.X<9 || Q.X>W-9 || Q.Y<75 || Q.Y>Y-18)continue;
                    if(HutPixels.ContainsByPredicate([&](FVector2D At){
                        return FMath::Abs(Q.X-At.X)<ProjectedRow*1.30 && FMath::Abs(Q.Y-At.Y)<ProjectedRow;
                    }))continue;
                    if(Colonies.ContainsByPredicate([&](const FVector2D& At){return (At-Q).SizeSquared()<ColonyGap;}))continue;
                    if(DrawnArrows.ContainsByPredicate([&](const FVector2D& Other){return (Other-Q).SizeSquared()<18*18;}))continue;
                    DrawnArrows.Add(Q);
                    PathArrow(Q,D,ColorFX,1.f);
                }
                DistanceFX-=LengthFX;
            }
        }
    }
    if(!GuideOpen && !PC->ShopOpen)
    {
        if(Now-PC->TapAt<.3)
        {
            const float Time=(Now-PC->TapAt)/.3f;
            Ring(PC->TapWorld,12+55*Time,Gold.CopyWithNewOpacity(.85f*(1-Time)),2.2f);
        }
        if(!PC->ReducedMotion && Now-PC->FlourishAt<.88 && FPlatformTime::Seconds()-PC->RewardAt>.9)
        {
            const float Time=(Now-PC->FlourishAt)/.88f;
            const auto P=Screen(PC->FlourishWorld);
            if(Time<.55f) for(auto Origin:PC->MergeOrigins)
            {
                const FVector2D A=Screen(Origin);
                for(int J=0;J<5;++J)
                {
                    const float U=FMath::Clamp((Time-J*.018f)/.46f,0.f,1.f);
                    const auto Q=A+(P-A)*(U*U*(3-2*U))-FVector2D(0,58*FMath::Sin(U*PI));
                    const float R=9-J*1.6f;
                    Motion(EFx::Petal,Q,3*R,LoopFX,Gold);
                }
            }
            if(!PC->ReducedMotion && Time<.61f)Motion(EFx::Scatter,P-FVector2D(0,32),192,Time*1.65f);
        }
    }
    for(auto P:PC->GetOrders()) Ring(P,50,Gold,2);
    if(PC->HasPreview() && !GuideOpen)
    {
        auto P=PC->GetPreviewLocation();
        auto Color=PC->GetPreviewProblem().IsEmpty()?Mint:Red;
        {
            auto F=P+FVector(0,0,5);
            FLinearColor Edge=Color;
            constexpr double RadiusFX=SeedSporeBoard::Cell*.5;
            for(int D:{-1,1})
            {
                Line(Screen(F+FVector(-RadiusFX,RadiusFX*D,0)),Screen(F+FVector(RadiusFX,RadiusFX*D,0)),Edge,1.4f);
                Line(Screen(F+FVector(RadiusFX*D,-RadiusFX,0)),Screen(F+FVector(RadiusFX*D,RadiusFX,0)),Edge,1.4f);
            }
        }
    }
    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
    {
        if(It->IsHidden())continue;
        if(It->TransplantAt>=0 && !PC->ReducedMotion)
        {
            const float AgeFX=Now-It->TransplantAt;
            const auto Dest=It->GetActorLocation();
            const float D=2.08f*(Screen(Dest+FVector(SeedSporeBoard::Cell,0,0))-Screen(Dest)).Size();
            if(AgeFX<.52f)
            {
                const auto Start=Screen(It->TransplantFrom);
                Motion(EFx::Roots,Start,D,AgeFX/1.04f);
            }
            if(AgeFX>=.43f && AgeFX<.96f)
                Motion(EFx::Roots,Screen(Dest),D,.5f+(AgeFX-.43f)*.94f);
        }
        if(It->IsSpore())
        {
            const auto Center=It->GetActorLocation()+FVector(0,0,15);
            const auto Hue=It->PollenColor();
            const float Age=.31f-It->GetBeamTime();
            if(Age<.31f)
            {
                const float T=Age/.31f;
                const auto Target=It->GetLastImpact();
                if(!PC->ReducedMotion)
                {
                    const float Spread=FMath::Clamp(float((Screen(Center+FVector(SeedSporeBoard::Cell,0,0))-Screen(Center)).Size()),35.f,124.f);
                    Motion(EFx::Spores,Screen(Center),Spread*1.6f,T,Hue);
                    if(T>.32f)Motion(EFx::Impact,Screen(Target),Spread*.68f,(T-.32f)/.68f,Hue);
                }
            }
            if(!PC->ReducedMotion && It->BloomRemaining()<=.1f)
            {
                const float Size=float((Screen(Center+FVector(SeedSporeBoard::Cell,0,0))-Screen(Center)).Size());
                const uint32 Kind=GetTypeHash(It->GetTowerId());
                const float PhaseFX=FMath::Frac(Now*(.26f+.023f*(Kind%6))+(Kind%31)/31.f+FMath::Abs(float(Center.X))*.001f);
                const float Alpha=.78f*FMath::Sin(PI*PhaseFX);
                Motion(EFx::Spores,Screen(Center),Size*1.39f,PhaseFX,Hue.CopyWithNewOpacity(Alpha));
            }
            continue;
        }
        if(!It->IsHybrid() && It->GrowthTier()>=2 && It->BloomRemaining()<=.1f && !PC->ReducedMotion)
        {
            // Tiny family details drift beside the shell, never across the eyes.
            const FName Family=It->BotanicalStyle();
            const FVector Base=It->GetActorLocation();
            const auto Mid=Screen(Base+FVector(0,0,It->CrownHeight()*.5));
            const float Extent=FMath::Abs(Screen(Base+FVector(It->CrownWidth()*.48,0,0)).X-Mid.X);
            if(Mid.X>-Extent && Mid.X<W+Extent && Mid.Y>-Extent && Mid.Y<H+Extent)
            {
                const int Grade=FMath::Min(5,It->GrowthTier());
                const float Size=FMath::Clamp(Extent*(.13f+.009f*Grade),2.8f,6.5f);
                const double Phase=Now*.33+Base.X*.0031+Base.Y*.0057;
                for(int J=0;J<1+Grade/2;++J)
                {
                    const double Cycle=Phase+J*.414;
                    const float U=Cycle-FMath::FloorToDouble(Cycle);
                    const float Alpha=.90f*FMath::Square(FMath::Sin(PI*U));
                    if(Alpha<.07f)continue;
                    const double Side=(FMath::FloorToInt(Cycle)+J)%2?1.:-1.;
                    const bool Falling=Family==TEXT("Acorn") || Family==TEXT("Poppy");
                    const FVector2D P=Mid+FVector2D(Side*Extent*(.94+.12*sin(U*8)),Extent*(Falling?U-.68:.34-U));
                    const auto Hue=SeedTints[Grade].CopyWithNewOpacity(Alpha);
                    Motion(Falling?EFx::Leaves:Family==TEXT("Sun")?EFx::Daisy:EFx::Petal,P,Size*4.1f,LoopFX,Hue);
                }
            }
        }
        if(It->IsHybrid() || It->BloomRemaining()>.1f)
        {
            const bool Bloom=It->BloomRemaining()>.1f;
            const float Power=It->IsHybrid() || It->BloomLevel()>0 ? .35f+It->BloomLevel()*.115f : It->GrowthTier()*.2f;
            const float Width=It->CrownWidth();
            auto Pollen=It->PollenColor();
            const int Count=Bloom?11:2+FMath::RoundToInt(Power*3.f);
            const auto Location=It->GetActorLocation();
            const float Phase=Now*(Bloom?1.9f:.43f)+Location.X*.005f+Location.Y*.007f;
            for(int J=0;J<Count;J++)
            {
                const float L=FMath::Frac(FMath::Abs(Phase+J*.38197f)), A=Phase*2.16f+J*2.4f;
                const float Radius=(.39f+.09f*cos(PI*L))*Width;
                const float Bright=FMath::Sin(L*PI);
                if(Bright<.12f)continue;
                auto P=Screen(Location+FVector(Radius*cos(A),Radius*sin(A),16+L*It->CrownHeight()*.89));
                const float G=Bright*(Bloom?12.f:5.f+Power*3.f);
                Art(TEXT("Glint"),P.X-G,P.Y-G,2*G,2*G,Pollen.CopyWithNewOpacity(.6f*Bright));
                if(J%2==0) Spark(P,(Bloom?3.15f:1.15f+Power*.78f)*Bright,Pollen);
                else Motion(EFx::Petal,P,5,LoopFX,Pollen);
            }
        }
        const float Age=.31f-It->GetBeamTime();
        if(Age>=.31f)continue;
        const auto Tint=It->PollenColor();
        const bool Landed=Age>=.15f;
        const float Life=Landed?(Age-.15f)/.16f:Age/.15f;
        auto Glow=Screen(Landed?It->GetLastImpact():It->ShotOrigin());
        const float Radius=(Landed?23.f:14.f)*(1+It->BloomLevel()*.036f+It->GrowthTier()*.12f);
        if(Landed && !PC->ReducedMotion)Motion(EFx::Impact,Glow,Radius*2.4f,Life,Tint);
        Art(TEXT("Glint"),Glow.X-Radius,Glow.Y-Radius,Radius*2,Radius*2,Tint.CopyWithNewOpacity(.68f*(1-Life)));
    }
    if(!PC->ReducedMotion)for(const auto& Pulse:M->HutPulses)
    {
        const double Age=GetWorld()->GetTimeSeconds()-Pulse.Value;
        const auto At=M->HutCenter(Pulse.Key);
        const auto Roof=Screen(At+FVector(0,0,SeedSporeBoard::Cell*.74));
        const float Span=AxisX.Size()*SeedSporeBoard::Cell;
        if(Roof.X<-Span || Roof.X>W+Span || Roof.Y<-Span || Roof.Y>H+Span)continue;
        const float T=FMath::Clamp(float(Age/.39),0.f,1.f);
        for(int Side:{-1,1})
        {
            const FVector2D Drift(Side*Span*(.29+.37*T),Span*(.17-.40*FMath::Sin(T*PI)+Side*.08));
            Motion(EFx::Leaves,Roof+Drift,Span*(Side<0?.40f:.31f),T);
        }
    }
#include "SeedSporeCombatHUD.inl"
    // Draw the actual board and combat effects, then only a floating caption and exit control.
    if(M->bSchool && ((PC->TourTime>=0 && PC->TourPage<0) || PC->FinaleTime>=0))
    {
        const bool Opening=PC->TourTime>=0;
        const float Age=Opening?PC->TourTime:PC->FinaleTime;
        const float Left=-SafeOrigin.X/S, Top=-SafeOrigin.Y/S;
        Buttons.Reset();
        Hit(-1,Left,Top,ShadeWidth,ShadeHeight);
        const float Fade=Opening?1.f-FMath::SmoothStep(0.f,.42f,Age):
            FMath::SmoothStep(.0f,.65f,Age)*(1.f-FMath::SmoothStep(1.f,1.6f,Age));
        if(Fade>0)Rect(Left,Top,ShadeWidth,ShadeHeight,Ink.CopyWithNewOpacity(Fade));
        if(!Opening && Age<1.6f)
        {
            Txt(TEXT("You did it, Gardener!"),0,H*.5f-31,W,Gold.CopyWithNewOpacity(Fade),2.5f,true);
            return;
        }
        const float Foot=H-120;
        // Feather the caption into the scene without borders or overlapping strips.
        TArray<FCanvasUVTri> Shade;
        Shade.Reserve(12);
        auto TintAt=[&](float U){return Ink.CopyWithNewOpacity(.92f*FMath::SmoothStep(0.f,.83f,U));};
        for(int J=0;J<6;++J)
        {
            const float U=J/6.f,V=(J+1)/6.f;
            const float A0=(Foot-64+U*184)*S,A1=(Foot-64+V*184)*S;
            FCanvasUVTri A{},B{};
            A.V0_Pos={Left*S,A0}; A.V1_Pos={(Left+ShadeWidth)*S,A0}; A.V2_Pos={Left*S,A1};
            B.V0_Pos=A.V2_Pos; B.V1_Pos=A.V1_Pos; B.V2_Pos={(Left+ShadeWidth)*S,A1};
            A.V0_Color=A.V1_Color=B.V1_Color=TintAt(U);
            A.V2_Color=B.V0_Color=B.V2_Color=TintAt(V);
            Shade.Add(A); Shade.Add(B);
        }
        FCanvasTileItem WhiteTile(FVector2D::ZeroVector,FVector2D(1,1),FLinearColor::White);
        FCanvasTriangleItem Gradient(Shade,WhiteTile.Texture);
        Gradient.BlendMode=SE_BLEND_Translucent;
        Canvas->DrawItem(Gradient);
        const float Span=W-316;
        Txt(Opening?TEXT("Welcome to Seeds and Spores TD!"):TEXT("Look what your garden can become!"),
            38,Foot+15,Span,Gold,2.05f);
        Txt(Opening?TEXT("Plant seeds and combine them into powerful plants to protect your grove!"):
            TEXT("There are endless ways to build a maze. Have fun, Gardener!"),38,Foot+66,Span,Cream,1.44f);
        const float BX=W-246,BY=Foot+23;
        const bool Over=Hit(Opening?96:2703,BX,BY,219,72);
        LeafKey(3,BX,BY,219,72,Over);
        ButtonText(Opening?TEXT("Next"):TEXT("Main menu"),BX+5,BY+20,209,Ink,Opening?1.64f:1.35f,true);
        return;
    }
#if !UE_BUILD_SHIPPING
    if(M->CastSheet>=0 && Gardener->IsHidden())
    {
        Rect(0,0,W,44,FLinearColor(.009f,.031f,.029f,.9f));
        if(M->CastSheet>1)
        {
            const TCHAR* Titles[]={TEXT("Hybrid plants"),TEXT("Walkable spores"),TEXT("Combination upgrades"),
                TEXT("Combination upgrades"),TEXT("Garden varieties"),TEXT("Rare blooms"),TEXT("Bloodroot ingredients")};
            Txt(Titles[M->CastSheet-2],W*.5f-190,7,380,Gold,1.42f,true);
            if(M->CastSheet==8)
            {
                Rect(0,H*.436f,W,38,FLinearColor(.009f,.031f,.029f,.85f));
                Txt(TEXT("Bloodroot and its upgrades"),W*.5f-220,H*.436f+6,440,Gold,1.25f,true);
            }
            for(auto Plant:M->CastPlants)if(Plant.IsValid())
            {
                auto P=Screen(Plant->GetActorLocation());
                Art(TEXT("Strip"),P.X-86,P.Y+27,172,29);
                Txt(Plant->GetBotanicalDisplayName(),P.X-81,P.Y+33,162,Cream,.95f,true);
            }
            return;
        }
        const auto& Headings=SeedSporeGrades::Labels;
        const TCHAR* Species[]={TEXT("Oak"),TEXT("Amethyst Deceiver"),TEXT("Poppy"),TEXT("Bluebell"),
            TEXT("Watermoss"),TEXT("Edelweiss"),TEXT("Carrot"),TEXT("Sunflower")};
        for(int I=0;I<6;I++)
        {
            auto Pos=Screen(M->CastCenter+FVector((I-2.5)*377+152,0,0));
            Txt(Headings[I],Pos.X-65,10,130,I<4?Cream:Gold,1.24f,true);
        }
        for(int I=0;I<4;I++)
        {
            auto Pos=Screen(M->CastCenter+FVector(0,(I-1.5)*428+50,0));
            Art(TEXT("Strip"),W*.5f-621,Pos.Y-19,190,39);
            Txt(Species[4*M->CastSheet+I],W*.5f-610,Pos.Y-10,168,Cream,1.03f,true);
        }
        return;
    }
#endif
    auto MarkSelection=[&]()
    {
        if((!Stone && !Selected) || GuideOpen || PC->InventoryOpen || PC->ShopOpen || M->IsGameOver())return;
        const auto BasePoint=Stone?Stone->GetActorLocation():Selected->GetActorLocation();
        const auto Root=Screen(BasePoint);
        const auto Crown=Screen(BasePoint+FVector(0,0,Stone?SeedSporeBoard::Cell*.47:Selected->CrownHeight()+12));
        const double Lift=PC->ReducedMotion?0.:3.5*(1+FMath::Sin(4.5*Now));
        const FVector2D Tip(Root.X,FMath::Min(Root.Y-22.,Crown.Y-8.-(Stone?SeedSporeBoard::Cell*.43:Selected->CrownWidth()*.28)*AxisY.Size())-Lift);
        if(Tip.Y>42 && Tip.Y<H && Tip.X>0 && Tip.X<W)
        {
            FCanvasTileItem White(FVector2D::ZeroVector,FVector2D(1,1),FLinearColor::White);
            auto Facet=[&](FVector2D A,FVector2D B,FVector2D D,FLinearColor Hue){
                FCanvasTriangleItem Tri((Tip+A)*S,(Tip+B)*S,(Tip+D)*S,White.Texture);
                Tri.SetColor(Hue);
                Canvas->DrawItem(Tri);
            };
            Facet({-18,-23},{18,-23},{0,3},Ink);
            Facet({-10,-33},{10,-33},{-10,-19},Ink);
            Facet({-10,-19},{10,-33},{10,-19},Ink);
            Facet({-7,-30},{7,-30},{-7,-18},Cream);
            Facet({-7,-18},{7,-30},{7,-18},Gold);
            Facet({-13,-20},{0,-17},{0,-2},C(TEXT("ffcf37")));
            Facet({0,-17},{13,-20},{0,-2},C(TEXT("eb851d")));
            Facet({-13,-20},{13,-20},{0,-17},Cream);
        }
    };
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenGraduation")))return;
#endif
    if(!M->bSchool && M->Coach!=ASeedSporeDefenseGameMode::ECoach::Remove)MarkSelection();
    auto DrawFeedback=[&]()
#include "SeedSporeFeedback.inl"
    ;
    DrawFeedback();
    // A landscape camera cutout at mid-height need not indent both corners.
    // Limit the reclaimed strip and leave larger insets and central dialogs alone.
    const float CornerOffset=Mobile && W>H*1.6f?-FMath::Clamp(float(SafeOrigin.X/S)-5.f,0.f,40.f):0.f;
    const float Left=Mobile?CornerOffset:(W-1280)*.5f;
    const bool Planting=M->InBuildPhase();
    auto DrawEntrance=[&](){
#include "SeedSporeCavernHUD.inl"
    };
    if(M->FullGrove() && !GuideOpen && !PC->ShopOpen && !PC->InventoryOpen)
    {
        const auto At=Screen(M->HeartBase+SeedSporeBoard::Cell*FVector(0.,-3.45,.61));
        const float CX=At.X,CY=FMath::Max(102.f,float(At.Y));
        if(CX>=63 && CX<=W-63 && At.Y<H-28 && Screen(M->HeartBase+SeedSporeBoard::Cell*FVector(0,3.45,0)).Y>100)
        {
            const float U=FMath::Clamp(Now-M->HeartChangedAt,0.f,1.f);
            const float Pulse=PC->ReducedMotion?0:FMath::Sin(U*PI)*6;
            const auto Accent=U<.65f?(M->HeartDelta<0?Red:Mint):Gold;
            MenuRound(CX-62,CY-28,124,56,25,Accent);
            MenuRound(CX-59,CY-25,118,50,22,Ink);
            Art(TEXT("Heart"),CX-44-Pulse,CY-16-Pulse,33+2*Pulse,33+2*Pulse);
            Txt(FString::FromInt(M->GetLives()),CX-10,CY-16,59,Cream,1.7f,true);
            if(U<1)Txt(FString::Printf(TEXT("%+d"),M->HeartDelta),CX+61,CY-14-30*U,66,Accent.CopyWithNewOpacity(1-U*U),1.72f,true);
        }
    }
    DrawEntrance();
    using CoachStep=ASeedSporeDefenseGameMode::ECoach;
    const bool Teaching=M->Coach==CoachStep::Off && M->QuickGuide && Planting && M->GetCurrentWave()==0;
    const bool TipVisible=Teaching && !GuideOpen && !PC->ShopOpen && !PC->InventoryOpen;
    const bool DraftSeed=Planting && Selected && M->Draft.Contains(Selected);
    float PlantCardTop=Y-42;
    FBox2D LessonPortrait(ForceInit),LessonStats(ForceInit);
    // The growth card, its lesson focus and its touch targets use the same local coordinates.
    struct FCardPart {float X,Y,W,H; const TCHAR* Title; const TCHAR* Tip;};
    static constexpr FCardPart CardParts[]={
        {0,0,440,149,TEXT("Every seed and plant has a Growth Card"),TEXT("Tap any seed or plant at any time to see its stats.")},
        {12,63,145,44,TEXT("Damage per hit"),TEXT("Bluebell deals 7 to 8 damage per hit before armour.")},
        {158,63,165,44,TEXT("Attack speed"),TEXT("At 1.25 shots per second, Bluebell fires 5 times in 4 seconds.")},
        {325,63,103,44,TEXT("Range"),TEXT("Bluebell can hit ground and flying bugs inside its circle.")},
        {308,29,125,33,TEXT("Bloom is a damage type"),TEXT("Bloom hits Royal armour harder. Tap Bloom to compare types.")},
        {44,110,352,29,TEXT("Bluebell slows bugs by 20%"),TEXT("Slower bugs stay in range longer, giving your plants more shots.")},
        {308,5,120,23,TEXT("Defeat bugs to level up"),TEXT("Each bug Bluebell defeats earns it 1 XP. Every 10 XP adds 10% damage.")}};
    static_assert(UE_ARRAY_COUNT(CardParts)==ASeedSporeDefenseController::StatPages);
    const int LessonTarget=M->bSchool && !GuideOpen?PC->NextLesson(M).Key:0;
    const bool CoachChoice=TipVisible && !M->WaitingForGarden && M->Draft.Num()==5;
    const bool CoachDecision=CoachChoice && DraftSeed && PC->TouchDetails.Get()==Selected;
    const bool CoachPlant=TipVisible && !M->WaitingForGarden && !PC->IsBuilding() && M->Draft.IsEmpty()
        && PC->WaveAt<PC->PlantPromptAt && !Stone && !Enemy && !PC->bRelocating;
    const int CoachAction=TipVisible && M->WaitingForGarden?
        (!(M->ViewedTips&8)?64:!(M->ViewedTips&16)?75:!(M->ViewedTips&32)?31:96):0;
    const float LessonPulse=PC->ReducedMotion?.65f:FMath::Square(.5f+.5f*FMath::Sin(Now*4.3f));
    // Composite the taught widgets above one continuous shade. Keep their input bounds fixed.
    auto DimBoard=[&](){
        Rect(-SafeOrigin.X/S-2,-SafeOrigin.Y/S-2,ShadeWidth+4,ShadeHeight+4,
            FLinearColor(.003f,.011f,.012f,CoachPlant?.57f:.71f));
    };
    auto LiftControl=[&](float CX,float CY,float Amplitude)
    {
        const double K=PC->ReducedMotion?1.:1.+Amplitude*LessonPulse;
        const FVector At(CX*S,CY*S,0);
        Canvas->Canvas->PushRelativeTransform(FScaleMatrix(FVector(K,K,1))*FTranslationMatrix(At*(1.-K)));
    };
    const float HeaderShift=Mobile?CornerOffset:-6.f;
    const float WaveX=HeaderShift+14;
    const int WaveNumber=FMath::Min(M->GetCurrentWave()+int(Planting && M->PendingTest==INDEX_NONE),M->bSchool?5:M->GetFinalWave());
    const bool WaveHot=Hit(36,WaveX,7,127,57);
    LeafKey(0,WaveX,16,127,41,WaveHot);
    Txt(FString::Printf(TEXT("Wave %d"),WaveNumber),WaveX+7,24,113,Gold,1.18f,true);
    auto Chevron=[&](float X,float V,FLinearColor Hue)
    {
        Line({X-5,V-2},{X,V+3},Hue,2.4f);
        Line({X,V+3},{X+5,V-2},Hue,2.4f);
    };
    const bool IsAir=M->AirWave();
    const float BankX=W*.5f-180;
    const float StockX=WaveX+135;
    constexpr float HalfBank=107.f;
    GroveTrim(ETrim::Bank,StockX,12,2*HalfBank,49);
    Hit(-1,StockX,12,2*HalfBank,49);
    for(int I=0;I<2;++I)
    {
        const float L=StockX+I*HalfBank;
        Art(I?TEXT("Heart"):TEXT("Gold"),L+15,24,25,25);
        Txt(FString::FromInt(I?M->GetLives():M->GetGold()),L+43,24,53,I?Cream:Gold,1.17f,true);
    }
    Rect(StockX+HalfBank-.5f,25,1,23,Brass);
    if(!Planting && !M->IsGameOver())
    {
        Button(60,FString::Printf(TEXT("Speed  %dx"),M->PlaySpeed()),W-388,19,103,M->PlaySpeed()>1);
        if(M->CanFinishEarly && M->CombatSpeed<8)
            Button(2721,M->FastFinish?TEXT("Cancel 8x"):TEXT("Finish wave  8x"),W-557,19,157,true);
        if(M->IsTestWave())
        {
            Art(TEXT("Toast"),WaveX,65,193,35);
            Txt(Amount(M->RoundDamage)+TEXT(" damage"),WaveX+9,72,175,Gold,1.02f,true);
        }
    }
    else if(Planting && !Teaching && !M->bSchool && M->GetRollsLeft() && Mobile && PC->IsBuilding())
    {
        const bool ErrorFX=PC->SiteErrorUntil>Now;
        const FString Note=ErrorFX?PC->SiteError:PC->GetOrders().Num()?FString(TEXT("Planting...")):FString(TEXT("Tap soil to plant"));
        Art(TEXT("Toast"),BankX,66,360,39);
        Txt(Note,BankX+10,75,340,ErrorFX?Red:Cream,1.07f,true);
    }
    if(CoachAction!=31)Button(31,TEXT("Field guide"),W-273,19,153);
    Button(3000,TEXT("Menu"),W-108,19,93);
#include "SeedSporeShop.inl"
    auto Describe=[&](const FString& Id,ASeedSporeDefenseGameMode::FWeapon& Base,ASeedSporeTower::FStats& CardStats)
    {
        auto* Data=M->GetReferenceData();
    const auto* Record=Data->FindTowerRecord(Id);
    FString Ability=ASeedSporeTower::Signature(Id);
    TArray<FString> TraitTags;
    if(const auto* Raw=Data->FindTowerRawOverride(Id))
    {
        double Radius;
        if(Raw->TryGetNumberField(TEXT("ua1f"),Radius) && Radius>0 && !Data->IsSporeRecord(*Record)) TraitTags.Add(TEXT("Hits nearby bugs"));
    }
    for(auto& Val:Record->GetArrayField(TEXT("abilities")))
    {
        const FString Skill=Val->AsString();
        auto* A=Data->FindAbilityOverride(Skill);
        if(!A) continue;
        const FString Kind=A->GetStringField(TEXT("base"));
        auto Num=[&](const TCHAR* Field,float Fallback=0.f){double V;return A->TryGetNumberField(Field,V)?float(V):Fallback;};
        if(Kind==TEXT("ACct") && Num(TEXT("Ocr2"),2)>1) TraitTags.Add(FString::Printf(TEXT("%g%% chance of %gx damage"),Num(TEXT("Ocr1"),20),Num(TEXT("Ocr2"),2)));
        if(Kind==TEXT("Aspo")) TraitTags.Add(FString::Printf(TEXT("Poison %g per sec   Slows by %.0f%%"),Num(TEXT("Spo1")),100*Num(TEXT("Spo2"),.5f)));
        if(Kind==TEXT("Aroc")) {TraitTags.Remove(TEXT("Hits nearby bugs")); TraitTags.Add(Num(TEXT("Efk3"))?FString::Printf(TEXT("Hits %d bugs"),1+int32(Num(TEXT("Efk3")))):FString(TEXT("Hits all bugs in range")));}
        if(Kind==TEXT("SCae")) TraitTags.Add(FString::Printf(TEXT("Allies +%.0f%% attack speed"),100*Num(TEXT("Oae2"))));
        if(Kind==TEXT("ACac") && Num(TEXT("Cac1"))>0) TraitTags.Add(FString::Printf(TEXT("Allies +%.0f%% damage"),100*Num(TEXT("Cac1"))));
        if(Kind==TEXT("AHad")) TraitTags.Add(FString::Printf(TEXT("%g armor aura"),Num(TEXT("Had1"))));
        if(Kind==TEXT("Afra")) TraitTags.Add(TEXT("Slows by 20%"));
        if(Kind==TEXT("AIcb")) TraitTags.Add(FString::Printf(TEXT("Removes %g armor"),Num(TEXT("Iarp"),5)));
        if(Kind==TEXT("ANpi"))
        {
            float Burn=Num(TEXT("Eim1"),10)/FMath::Max(.05f,Num(TEXT("adur"),.25f));
            TraitTags.Add(FString::Printf(TEXT("Burn %g per sec"),Burn));
            if(!Base.Enabled) { CardStats.Low=CardStats.High=Burn; Base.Range=Num(TEXT("aare"),265); }
        }
    }
    if(Ability.IsEmpty()) Ability=FString::Join(TraitTags,TEXT("    "));

        return Ability;
    };
    PC->IngredientLabels.Reset();
    const bool ShowingDetail=DraftSeed && Selected && PC->TouchDetails.Get()==Selected;
    const bool DraftVisible=Planting && M->Draft.Num()>0;
    struct FSeedGoal { FString Product; TArray<FString> Missing, Parts; int32 Recipe; int32 CostScore=0; };
    TArray<FSeedGoal> Goals;
    bool StarterRecipes=false;
    const auto PinBlue=C(TEXT("50caff")),RecipeGreen=C(TEXT("83f9a1")),OneShotPurple=C(TEXT("cc7cff"));
    TMap<FString,FString> Finishers;
    TArray<FString> Wanted;
    FString GoalProduct;
    int GoalTotal=0;
    if(PC->InventoryOpen || DraftVisible || PC->TrackedRecipe>=0)
    {
        TArray<FString> Owned;
        for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
            if(!M->Draft.Contains(*It)) Owned.Add(It->GetTowerId());
        auto* GoalData=M->GetReferenceData();
        TArray<FSeedGoal> Starters;
        for(int J=0;GoalData && J<GoalData->GetRecipeCount();++J)
        {
            const auto* Entry=GoalData->GetRecipeRecord(J);
            if(!PC->InventoryOpen && !DraftVisible && PC->TrackedRecipe!=J)continue;
            if(Entry->GetStringField(TEXT("category"))!=TEXT("Special gem")) continue;
            TArray<FString> Parts;
            Entry->TryGetStringArrayField(TEXT("required"),Parts);
            auto Remaining=Owned;
            FSeedGoal Goal{Entry->GetStringField(TEXT("id")),{},Parts,J};
            for(const auto& Part:Parts)
                if(!Remaining.RemoveSingle(Part)) Goal.Missing.Add(Part);
            if(PC->TrackedRecipe==J)
            {
                Wanted=Goal.Missing;
                GoalProduct=Goal.Product;
                GoalTotal=Parts.Num();
                if(Wanted.IsEmpty())
                {
                    PC->TrackedRecipe=INDEX_NONE;
                    CompletedGoal=GoalProduct;
                    GoalReadyAt=MotionClock;
                    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("RecipeBud"));
                }
            }
            if(Goal.Missing.Num()==Parts.Num() && (PC->InventoryOpen?PC->GardenPinAtOpen:PC->TrackedRecipe)!=J)
            {
                // A first-round special leaves nothing to match. Offer real, unowned recipes.
                if(PC->InventoryOpen && Parts.Num()>0 && Goals.IsEmpty())
                    Starters.Add(MoveTemp(Goal));
                continue;
            }
            if(!PC->InventoryOpen && Goal.Missing.IsEmpty()) continue;
            if(Goal.Missing.Num()==1) Finishers.Add(Goal.Missing[0],Goal.Product);
            Goals.Add(MoveTemp(Goal));
        }
        if(Goals.IsEmpty() && !Starters.IsEmpty())
        {
            for(auto& Entry:Starters)
            {
                for(const FString& Id:Entry.Parts)
                {
                    const auto* DataFX=GoalData->FindTowerRecord(Id);
                    const int32 Tier=DataFX?SeedSporeGrades::Keys.IndexOfByKey(DataFX->GetStringField(TEXT("grade"))):INDEX_NONE;
                    Entry.CostScore+=1 << FMath::Clamp(Tier==INDEX_NONE?6:Tier,0,6);
                }
            }
            Starters.StableSort([](const FSeedGoal& A,const FSeedGoal& B){return A.CostScore<B.CostScore;});
            Starters.SetNum(FMath::Min(3,Starters.Num()));
            Goals=MoveTemp(Starters);
            StarterRecipes=true;
        }
        const FString Focus=PC->InventoryOpen && PC->GardenInspect && Selected?Selected->GetTowerId():FString();
        Goals.StableSort([&](const FSeedGoal& A,const FSeedGoal& B)
        {
            if(M->bSchool && !PC->SchoolGarden && (A.Product==TEXT("h01A"))!=(B.Product==TEXT("h01A")))
                return A.Product==TEXT("h01A");
            if(!Focus.IsEmpty() && A.Parts.Contains(Focus)!=B.Parts.Contains(Focus))return A.Parts.Contains(Focus);
            if(A.Missing.IsEmpty()!=B.Missing.IsEmpty())return A.Missing.IsEmpty();
            if((A.Recipe==PC->GardenPinAtOpen)!=(B.Recipe==PC->GardenPinAtOpen))return A.Recipe==PC->GardenPinAtOpen;
            return A.Missing.Num()<B.Missing.Num();
        });
    }
    // Reserve only the two garden controls. All of the ground above them can be panned.
    const float GardenWidth=Mobile?175.f:148.f,GardenHeight=Mobile?67.f:56.f;
    const float GardenX=Mobile?Left+9.f:FMath::Max(9.f,Left-22.f),GardenY=H-GardenHeight-14;
    const float ShopY=GardenY-GardenHeight-10;
    const float CardShift=FMath::Max(0.f,GardenX+GardenWidth+12-Left-166);
    auto GardenControls=[&](bool Foreground)
    {
        if(GuideOpen || M->IsGameOver())return;
        if((CoachAction==64)==Foreground)
        {
            const float BX=GardenX,BY=GardenY;
            const bool Hot=Hit(64,BX,BY,GardenWidth,GardenHeight);
            LeafKey(0,BX,BY,GardenWidth,GardenHeight,Hot||PC->InventoryOpen);
            if(PC->TrackedRecipe>=0 && !PC->InventoryOpen && GoalTotal>0)
            {
                for(int J=0;J<GoalTotal;++J)
                    MenuRound(BX+GardenWidth*.5f+(J-GoalTotal*.5f)*20,BY+GardenHeight-17,16,6,3,J<GoalTotal-Wanted.Num()?Mint:C(TEXT("466660")));
            }
            ButtonText(PC->InventoryOpen?TEXT("Close"):TEXT("Garden"),BX+10,BY+GardenHeight*.5f-(Mobile?13:11)-(PC->TrackedRecipe>=0&&!PC->InventoryOpen?6:0),GardenWidth-20,Cream,Mobile?1.38f:1.13f,true);
        }

        if((CoachAction==75)==Foreground)
        {
            const int PriceFX=M->GetQualityLevel()<8?M->GetQualityUpgradeCost():M->GetExtraChanceUpgradeCost();
            const bool CanAfford=PriceFX>0 && M->GetGold()>=PriceFX;
            const bool ShopHover=Hit(75,GardenX,ShopY,GardenWidth,GardenHeight);
            if(CanAfford)
            {
                MenuRound(GardenX-5,ShopY-5,GardenWidth+10,GardenHeight+10,20,Gold.CopyWithNewOpacity(.50f*DrawPulse));
                MenuRound(GardenX-2,ShopY-2,GardenWidth+4,GardenHeight+4,17,Cream);
            }
            LeafKey(1,GardenX,ShopY,GardenWidth,GardenHeight,ShopHover||CanAfford);
            ButtonText(TEXT("Shop"),GardenX+10,ShopY+GardenHeight*.5f-(Mobile?13:11),GardenWidth-20,Cream,Mobile?1.38f:1.13f,true);
        }
    };
    GardenControls(false);
    if(!CompletedGoal.IsEmpty() && !GuideOpen && !PC->InventoryOpen && !PC->ShopOpen && !Teaching)
    {
        const float Age=float(MotionClock-GoalReadyAt);
        if(Age>=0 && Age<2.f)
        {
            const float Lift=PC->ReducedMotion?0:12*(1-FMath::SmoothStep(0.f,.18f,Age));
            const float T=ShopY-88+Lift;
            LeafKey(0,GardenX,T,252,74,false);
            Portrait(CompletedGoal,GardenX+8,T+7,58);
            Txt(TEXT("Recipe ready"),GardenX+68,T+8,173,Mint,1.01f,true);
            Txt(M->GetTowerDisplayName(CompletedGoal),GardenX+68,T+34,173,Cream,1.13f,true);
            if(!PC->ReducedMotion && Age<.8f)Motion(EFx::Leaves,{GardenX+39,T+37},92,Age/.8f);
        }
        else CompletedGoal.Reset();
    }
    if(CoachDecision)DimBoard();
#include "SeedSporeCommandDeck.inl"
    if(CoachChoice && !CoachDecision)DimBoard();
    auto DrawSeedChoices=[&](){
#include "SeedSporePlantBar.inl"
    };
    DrawSeedChoices();
    if(!GroundLines.IsEmpty())
    {
        if(!GroundRings)
        {
            GroundRings=NewObject<ULineBatchComponent>(GetWorld());
            GroundRings->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            GroundRings->SetCanEverAffectNavigation(false);
            GroundRings->RegisterComponentWithWorld(GetWorld());
        }
        GroundRings->DrawLines(GroundLines);
    }

    // A fixed command card keeps the same slots when switching selection.
    auto Slot=[&](int Col,int Row){return FVector2D(Cmd+Col*88,Y-11+Row*57);};
    const bool UseBar=M->IsGameOver() || Mobile || M->CanBeginDefense() || Selected || (!PC->MineOpen && !Enemy && !Stone && Planting);
    if(!UseBar)
    {
    Art(TEXT("Dock"),Cmd-14,Y-22,379,136);
    Hit(-1,Cmd-14,Y-22,379,136);
    for(int I=0;I<8;++I)
    {
        auto P=Slot(I%4,I/4);
        Rect(P.X,P.Y,84,54,Brass.CopyWithNewOpacity(.48f));
        Rect(P.X+1,P.Y+1,82,52,Ink);
    }
    }
    struct FPhoneAction { int32 Id; FString Name; FString Picture; bool Bright; };
    TArray<FPhoneAction,TInlineAllocator<8>> PhoneActions;
    FString CommandHint;
    auto Action=[&](int Key,FString Name,int Col,int Row,bool Bright=false)
    {
        const auto P=Slot(Col,Row);
        const float X=P.X,T=P.Y;
        const bool Hot=!UseBar && Hit(Key,X,T,84,54);
        const TCHAR* Pic=TEXT("Seed");
        FString Shortcut;
        switch(Key)
        {
            case 75:Pic=TEXT("Gold");break;
            case 1:Pic=TEXT("Spade");Shortcut=TEXT("B");break;
            case 2:Pic=TEXT("Sprig");Shortcut=TEXT("G");break;
            case 3:Pic=TEXT("Sparkle");Shortcut=TEXT("E");break;
            case 4:case 61:Pic=TEXT("Mallet");Shortcut=TEXT("X");break;
            case 5:Pic=TEXT("Sun");break;
            case 6:Shortcut=TEXT("Space");break;
            case 7:Pic=TEXT("Petal");Shortcut=TEXT("M");break;
            case 8:Pic=TEXT("Petal");Shortcut=TEXT("F");break;
            case 9:Pic=TEXT("Petal");Shortcut=TEXT("C");break;
            case 17:Pic=TEXT("Sprig");Shortcut=TEXT("U");break;
            case 25:Pic=TEXT("Heart");break;
            case 26:Pic=TEXT("Cap");break;
            case 29:Pic=TEXT("Gold");break;
            case 31:case 16:Pic=TEXT("Book");break;
            case 62:Pic=TEXT("Bug");break;
            default:Pic=TEXT("Arrow");break;
        }
        if(UseBar)
        {
            Bright|=(Key==62 && PC->bTargeting) || (Key==63 && PC->bRelocating) || (Key==4 && PC->IsRemoving());
            PhoneActions.Add(FPhoneAction{Key,Name,Pic,Bright});
            return;
        }
        if(Hot) CommandHint=Name+(Shortcut.IsEmpty()?FString():TEXT("     Key  ")+Shortcut);
        LeafKey(Bright?2:6,X,T,84,54,Hot);
        if(Key==63)
        {
            ButtonText(Name,X+4,T+(PC->bRelocating?16:6),76,Cream,1.f,true);
            if(!PC->bRelocating)Txt(TEXT("15 gold"),X+4,T+27,76,Gold,.96f,true);
            return;
        }
        if(Key==5) Portrait(TEXT(""),X+26,T,32);
        else if(Key!=1) Art(Pic,X+28,T+3,27,27);
        Txt(Shortcut,X+4,T+3,24,Gold,.72f);
        ButtonText(Name,X+7,T+(Key==1?18:31),70,Hot||Bright?Cream:Gold,Mobile?1.f:.9f,true);
    };
    FString Hint=M->GetLastActionMessage();
    if(M->IsGameOver())return;
    else if(Enemy)
    {
        if(!Mobile) Action(5,TEXT("Keeper"),0,0);
        Action(31,TEXT("Guide"),1,0);
        Hint.Reset();
    }
    else if(Stone)
    {
        Action(61,TEXT("Remove"),0,0,true);
        if(!UseBar) Action(5,TEXT("Keeper"),0,1);
        Hint=TEXT("Send the Keeper to clear this tile.");
    }
    else if(Mobile && !Selected)
    {
        if(Planting && M->GetRollsLeft()) Action(1,PC->IsBuilding()?TEXT("Cancel"):TEXT("Plant"),0,0,true);
        Hint.Reset();
    }
    else if(!Selected && PC->MineOpen && M->InBuildPhase())
    {
        Action(26,TEXT("Back"),0,1);
        Action(27,TEXT("Previous"),0,0);
        Action(28,TEXT("Next"),1,0);
        Action(29,FString::Printf(TEXT("Boost  %dg"),M->ChancePrice()),2,0,true);
        if(const auto* Bonus=M->GetReferenceData()->GetExtraChanceRecord(M->GetExtraChanceLevel()))
            Hint=FString::Printf(TEXT("%s     Bonus %d in %d until hit     Requires rarity 8 before planting"),
                *M->GetTowerDisplayName(M->ChanceTarget()),int32(Bonus->GetNumberField(TEXT("eligible_outcomes"))),
                int32(Bonus->GetNumberField(TEXT("roll_count"))));
    }
    else if(!Selected)
    {
        if(!PC->IsBuilding() && !PC->IsRemoving() && (Hint.StartsWith(TEXT("Select Plant")) || Hint.Contains(TEXT("cleared."))) ) Hint.Reset();
        if(M->InBuildPhase() && M->GetRollsLeft())
        {
            Action(1,PC->IsBuilding()?TEXT("Cancel"):TEXT("Plant"),0,0,true);
        }
        if(!Planting){ if(!Mobile) Action(5,TEXT("Find keeper"),0,1);Action(31,TEXT("Guide"),2,1); }
        if(!M->ChanceArmed().IsEmpty()) Hint=FString(TEXT("Extra chance for "))+M->GetTowerDisplayName(M->ChanceArmed());
        if(PC->IsRemoving()) Hint=TEXT("Select a hedge to remove it. Right click to cancel.");
        if(PC->IsBuilding()) Hint=PC->HasPreview()&&!PC->GetPreviewProblem().IsEmpty()?PC->GetPreviewProblem():TEXT("Choose a patch of soil. The keeper will plant each queued seed.");
    }
    else
    {
        if(Planting && M->GetRollsLeft() && !PC->bRelocating) Action(1,PC->IsBuilding()?TEXT("Cancel"):TEXT("Plant"),3,1,true);
        const bool Fresh=M->Draft.Contains(Selected);
        FString Output;
        if(Fresh && !M->GetRollsLeft()) Action(6,TEXT("Keep"),0,0,true);
        auto MergeAction=[&](int Count)
        {
            if(!M->CanMerge(Selected,Count,Output)) return;
            FString Species=Selected->GetBotanicalDisplayName();
            Species.RemoveFromEnd(TEXT(" Seed"));
            int Cut;
            if(Species.FindChar(' ',Cut)) Species=Species.Mid(Cut+1);
            if(Species.EndsWith(TEXT("y")) && !Species.EndsWith(TEXT("ey"))) Species=Species.LeftChop(1)+TEXT("ies");
            else if(Species.EndsWith(TEXT("ss"))) Species+=TEXT("es");
            else if(!Species.EndsWith(TEXT("s"))) Species+=TEXT("s");
            Action(Count==2?7:8,FString::Printf(TEXT("Combine %d %s"),Count,*Species),Count==2?1:2,0,true);
            if(!PhoneActions.IsEmpty())PhoneActions.Last().Picture=Output;
        };
        MergeAction(2);MergeAction(4);
        if(!Fresh && LessonTarget!=2705)
        {
            Action(63,PC->bRelocating?TEXT("Cancel"):TEXT("Move"),3,0);
            auto Targets=M->GetUpgradeTargets(Selected->GetTowerId());
            if(Targets.IsValidIndex(0))
            {
                auto To=Targets[0];
                Action(17,Targets.Num()>1?FString(TEXT("Upgrade")):FString::Printf(TEXT("Upgrade %dg"),M->GetUpgradeCost(Selected->GetTowerId(),To)),0,0,true);
                PhoneActions.Last().Picture=To;
            }
        }
        auto* Book=M->GetReferenceData();
        TArray<int32> Choices=M->MatchingRecipes(Selected);
        const int Available=Choices.Num();
        if(Fresh)
        {
            PC->ViewedRecipe=INDEX_NONE;
            if(!M->GetRollsLeft() && Available)
            {
                PC->RecipePage%=Available;
                PC->ViewedRecipe=Choices[PC->RecipePage];
                PhoneActions.Add({9,TEXT("Special combine"),Book->GetRecipeRecord(PC->ViewedRecipe)->GetStringField(TEXT("id")),true});
                if(Available>1) PhoneActions.Add({72,TEXT("Next"),TEXT("Arrow"),false});
            }
            if(const int Cost=M->DowngradePrice(Selected))
                PhoneActions.Add({30,FString::Printf(TEXT("%dg"),Cost),*Book->PreviousSeed(Selected->GetTowerId()),M->GetGold()>=Cost});
        }
        else
        {
            PC->ViewedRecipe=INDEX_NONE;
            if(Available && !PC->bRelocating)
            {
                PC->RecipePage%=Available;
                PC->ViewedRecipe=Choices[PC->RecipePage];
                Action(9,TEXT("Combine"),1,1,true);
                PhoneActions.Last().Picture=Book->GetRecipeRecord(PC->ViewedRecipe)->GetStringField(TEXT("id"));
                if(Available>1)Action(72,TEXT("Next recipe"),2,1);
            }
        }
    }
    if(!Planting && !M->IsGameOver() && !Selected && !Stone && !Enemy)
    {
        if(Mobile && PC->IsRemoving()) Action(67,TEXT("Cancel"),0,0,true);
        if(!PC->IsRemoving()) Hint.Reset();
    }
    if(Selected && !M->IsGameOver())
    {
        if(Hint==M->GetLastActionMessage()) Hint.Reset();
        if(PC->bTargeting) Hint=TEXT("Click an enemy to focus fire. Right click to cancel.");
        else if(CommandAt(Mouse)==62) Hint=TEXT("Right click an enemy to prioritise it while in range.");
        if(PC->FeedbackUntil>Now) Hint=PC->Feedback;
        if(Planting && M->Draft.Contains(Selected) && !M->GetRollsLeft())
        {
            int Matches=0;
            for(auto P:M->Draft) if(P.IsValid() && P->GetTowerId()==Selected->GetTowerId()) ++Matches;
            FString Next;
            if(Matches==3 && M->CanMerge(Selected,2,Next))
                Hint=TEXT("3 match. A pair grows ")+M->GetTowerDisplayName(Next)+TEXT(". Four raise two grades.");
        }
    }
    if(CommandAt(Mouse)==60) Hint=TEXT("Cycle combat speed     1x     2x     4x     8x");
    if(PC->SwapOpen) Hint=TEXT("Choose a kept plant or hedge within 1500 range.");
    if(CommandAt(Mouse)==2 && M->GetReferenceData())
    {
        const auto* Quality=M->GetReferenceData()->GetQualityLevelRecord(M->GetQualityLevel()+1);
        const TSharedPtr<FJsonObject>* Odds=nullptr;
        if(Quality && Quality->TryGetObjectField(TEXT("percent"),Odds))
        {
            Hint=TEXT("Next level");
            for(int I=0;I<6;++I)
                if(int N=M->GradePercent(M->GetQualityLevel()+1,I))
                    Hint+=FString::Printf(TEXT("    %s %d%%"),*SeedSporeGrades::Labels[I],N);
        }
        else Hint=TEXT("Maximum seed rarity");
    }
    if(CommandAt(Mouse)==3) Hint=TEXT("Improve the odds for your chosen seed.");
    if(Selected && (CommandAt(Mouse)==7 || CommandAt(Mouse)==8))
    {
        FString Outcome;
        if(M->CanMerge(Selected,CommandAt(Mouse)==7?2:4,Outcome)) Hint=TEXT("Grow ")+M->GetTowerDisplayName(Outcome);
    }
    if(PC->bRelocating) Hint=PC->HasPreview() && !PC->GetPreviewProblem().IsEmpty()?PC->GetPreviewProblem():TEXT("Choose a tile or hedge for 15 gold. Right click cancels.");
    else if(CommandAt(Mouse)==63) Hint=TEXT("Move to open ground or a hedge for 15 gold. The maze must stay connected.");
    else if(CommandAt(Mouse)==1) Hint=TEXT("Plant five seeds. Keep one or combine them.     B");
    else if(CommandAt(Mouse)==9) Hint=TEXT("Combine the highlighted ingredients at the selected tile.     C");
    else if(!CommandHint.IsEmpty() && CommandAt(Mouse)!=2 && CommandAt(Mouse)!=3 && CommandAt(Mouse)!=7 && CommandAt(Mouse)!=8 && CommandAt(Mouse)!=62)
        Hint=CommandHint;
    if(PC->bTouchMode)
    {
        if(PC->IsRemoving()) Hint=TEXT("Tap a hedge to remove it.");
        if(Selected && !PC->bTargeting && !PC->bRelocating && !PC->SwapOpen && !ShowingDetail)
            Hint.Reset();
        if(PC->bTargeting) Hint=TEXT("Tap an enemy to focus fire.");
        if(PC->bRelocating && !PC->HasPreview()) Hint=TEXT("Tap soil or a hedge to move for 15 gold.");
        if(PC->IsBuilding()) Hint.Reset();
        if(PC->SwapOpen) Action(67,TEXT("Cancel"),2,0,true);
        if(PC->TouchHintUntil>Now && Selected==PC->HintTower.Get()) Hint=PC->TouchHint;
    }
    if(!CoachChoice || CoachDecision)
    {
#include "SeedSporePhoneActions.inl"
    }
    if(Mobile && !GuideOpen && !M->IsGameOver())
    {
        if(PC->FeedbackUntil>Now) Hint=PC->Feedback;
        if(Selected && !PC->bRelocating && !PC->bTargeting && PC->FeedbackUntil<=Now && !PC->SwapOpen) Hint.Reset();
        if(PC->IsRemoving()) Hint=TEXT("Tap a hedge to send the Keeper");
        if(PC->bRelocating && PC->FeedbackUntil<=Now) Hint=TEXT("Move to soil or replace a hedge     15 gold");
        if(PC->RockOrder.IsValid()) Hint=TEXT("Clearing hedge");
        if(!Hint.IsEmpty() && !ShowingDetail && !M->WaitingForGarden && !M->bSchool)
        {
            Frame(W*.5f-258,72,516,46,Ink,Brass);
            Txt(Hint,W*.5f-246,85,492,Cream,1.06f,true);
        }
    }
    if(!Mobile && !DraftSeed && !Gardener->IsHidden() && !Hint.IsEmpty())
    {
        Font.TypefaceFontName=TEXT("Garden");
        Font.Size=Pixel(11.4f*S);
        const float A=Measure->Measure(Hint,Font).X/S;
        const float Span=FMath::Clamp(A+46,205.f,690.f);
        Art(TEXT("Toast"),W*.5f+65-Span*.5f,Y-90,Span,33);
        Txt(Hint,W*.5f+65-Span*.5f+8,Y-83,Span-16,Cream,1,true);
    }
    const float Welcome=float(FPlatformTime::Seconds()-PC->PlantPromptAt);
    if(Welcome<.52f)Rect(-150,-150,W+300,H+300,Ink.CopyWithNewOpacity(1-FMath::SmoothStep(0.f,.52f,Welcome)));
#include "SeedSporeUpgradePreview.inl"
    if(PC->PendingRecipe!=INDEX_NONE)
    {
        FString Product;
        TArray<ASeedSporeTower*> Used;
        if(!Selected || PC->PendingPlant.Get()!=Selected || GuideOpen || PC->InventoryOpen ||
            !M->MatchRecipe(Selected,PC->PendingRecipe,Used,Product))
            PC->PendingRecipe=INDEX_NONE;
        else
        {
            Buttons.Reset();
            Hit(-1,0,0,W,H);
            Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight,Ink.CopyWithNewOpacity(.8f));
            const float X=W*.5f-275,T=H*.5f-218;
            Panel(X,T,550,436,false);
            Txt(TEXT("Combine into"),X+22,T+17,506,Mint,1.18f,true);
            Txt(M->GetTowerDisplayName(Product),X+20,T+46,510,Gold,1.85f,true);
            Portrait(Product,X+199,T+88,152);
            ASeedSporeDefenseGameMode::FWeapon ResultWeapon{};
            ASeedSporeTower::FStats ResultStats{};
            M->ReadWeapon(Product,ResultWeapon);
            if(ResultWeapon.Enabled)AttackBadge(ResultWeapon.Type,X+372,T+151,94);
            Txt(Describe(Product,ResultWeapon,ResultStats),X+22,T+242,506,Cream,1.27f,true);
            for(int I=0;I<Used.Num();++I)
            {
                const float U=X+275-Used.Num()*74*.5f+I*74;
                SeedTile(Used[I]->GetTowerId(),U+9,T+283,55);
                if(I)Txt(TEXT("+"),U-10,T+297,20,Gold,1.18f,true);
            }
            for(int I=0;I<2;++I)
            {
                const float U=X+35+I*248;
                const bool Hot=Hit(I?184:185,U,T+353,232,64);
                LeafKey(I?3:0,U,T+353,232,64,Hot);
                if(M->bSchool && I)GuideArrow({U+244,T+385},{-1,0});
                ButtonText(I?TEXT("Confirm"):TEXT("Cancel"),U+12,T+371,208,I?Ink:Cream,1.48f,true);
            }
            return;
        }
    }
#include "SeedSporeInventory.inl"
    if(CoachAction)
    {
        if(CoachAction!=96 && CoachAction!=60)DimBoard();
        if(CoachAction==31)
        {
            LiftControl(W-196,36,.09f);
            Button(31,TEXT("Field guide"),W-273,19,153,true);
            Canvas->Canvas->PopTransform();
        }
        if(CoachAction==64 || CoachAction==75)
        {
            const float CenterY=(CoachAction==64?GardenY:ShopY)+GardenHeight*.5f;
            LiftControl(GardenX+GardenWidth*.5f,CenterY,.063f);
            GardenControls(true);
            Canvas->Canvas->PopTransform();
        }
    }
    if(CoachPlant)
    {
        M->ViewedTips|=1;
        const float Opacity=1.f;
        if(const auto* TargetButton=Buttons.FindByPredicate([](const auto& Pair){return Pair.Value==1;}))
        {
            const auto Corner=(TargetButton->Key.Min-SafeOrigin)/S;
            const auto Bounds=TargetButton->Key.GetSize()/S;
            const float BeatFX=PC->ReducedMotion?.55f:.5f+.5f*FMath::Sin(Welcome*6.f);

            const float MidFX=Corner.X+Bounds.X*.35f-13*BeatFX, TipFX=Corner.Y-20-17*BeatFX;
            for(int J=0;J<2;++J)
            {
                const float StrokeFX=J?13.f:20.f;
                const auto HueFX=(J?Gold:Ink).CopyWithNewOpacity(Opacity);
                Line({MidFX-60,TipFX-60},{MidFX,TipFX},HueFX,StrokeFX);
                Line({MidFX-41,TipFX},{MidFX,TipFX},HueFX,StrokeFX);
                Line({MidFX,TipFX-41},{MidFX,TipFX},HueFX,StrokeFX);
            }
        }
        const float X=W*.5f-356,Baseline=72-(PC->ReducedMotion?0:20*(1-FMath::SmoothStep(0.f,.22f,Welcome)));
        MenuRound(X,Baseline,712,106,22,Gold.CopyWithNewOpacity(Opacity));
        MenuRound(X+2,Baseline+2,708,102,20,Ink.CopyWithNewOpacity(Opacity));
        Txt(TEXT("Start planting!"),X,Baseline+10,712,Gold.CopyWithNewOpacity(Opacity),1.93f,true);
        Txt(TEXT("Your plants shoot bugs. Make the bugs take the long way."),X+12,Baseline+61,688,Cream.CopyWithNewOpacity(Opacity),1.32f,true);
        if(Welcome<3.65f)
        {
            const float AlphaFX=1-FMath::SmoothStep(3.f,3.65f,Welcome);
            const float TravelFX=PC->ReducedMotion?.5f:FMath::SmoothStep(.08f,.78f,FMath::Frac(Welcome/1.55f));
            const float L=W*.5f-130,TopFX=Baseline+111;
            MenuRound(L,TopFX,260,39,18,Ink.CopyWithNewOpacity(.88f*AlphaFX));
            Line({L+17,TopFX+19},{L+77,TopFX+19},Mint.CopyWithNewOpacity(.62f*AlphaFX),2);
            for(int K:{-1,1}) Line({L+69,TopFX+19+K*6},{L+77,TopFX+19},Gold.CopyWithNewOpacity(AlphaFX),2);
            MenuRound(L+12+TravelFX*50,TopFX+11,16,16,8,Cream.CopyWithNewOpacity(AlphaFX));
            Txt(Mobile?TEXT("Drag to pan"):TEXT("WASD to pan"),L+85,TopFX+8,162,Cream.CopyWithNewOpacity(AlphaFX),1.11f,true);
        }
    }
#include "SeedSporeQuickGuide.inl"
#include "SeedSporeFirstWave.inl"
    if(M->bSchool && !GuideOpen)
    {
        auto DrawLesson=[&](){
#include "SeedSporeSchoolHUD.inl"
        };
        DrawLesson();
        return;
    }
    if(!Enemy || GuideOpen)InspectedEffects.Reset();
    if(InspectedEffects.IsValidIndex(EffectIndex))
    {
        const auto& E=InspectedEffects[EffectIndex];
        const float L=Mobile?Left+167+CardShift:Dock,Top=Y-216;
        Buttons.Reset();
        Hit(198,-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight);
        MenuRound(L,Top,406,137,16,BadgeColors[E.Group]);
        MenuRound(L+2,Top+2,402,133,14,Ink);
        if(!E.Id.IsEmpty())Portrait(E.Id,L+9,Top+27,73);
        Txt(E.Name,L+90,Top+11,295,BadgeColors[E.Group],1.17f);
        Txt(E.Plant,L+90,Top+40,296,Cream,1.08f);
        Txt(E.Detail,L+90,Top+69,300,Cream,1.f);
        Txt(TEXT("At inspection"),L+90,Top+101,141,Dim,.92f);
        if(InspectedEffects.Num()>1)
        {
            Hit(2056,L+221,Top+92,182,48);
            LeafKey(0,L+229,Top+96,164,33,false);
            ButtonText(FString::Printf(TEXT("Next    %d of %d"),EffectIndex+1,InspectedEffects.Num()),L+232,Top+102,158,Gold,1.f,true);
        }
        return;
    }
    if(BuffOpen)
    {
        const auto* Buff=Buffs.FindByPredicate([&](const FBuffChip& B){return B.Key==BuffOpen;});
        if(!Buff || GuideOpen)BuffOpen=0;
        else
        {
            const float L=FMath::Min(ChipX,W-388.f),Top=FMath::Max(10.f,ChipY-123.f);
            Buttons.Reset();
            Hit(198,-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight);
            MenuRound(L,Top,374,115,17,Buff->Tint);
            MenuRound(L+2,Top+2,370,111,15,Ink);
            Icon(Buff->Source,L+9,Top+20,72);
            Txt(Buff->Label+TEXT("  ")+Buff->Value,L+91,Top+12,272,Buff->Tint,1.18f);
            Txt(Buff->Source->GetBotanicalDisplayName(),L+91,Top+43,272,Cream,1.05f);
            FString Detail=BuffOpen==2040?FString::Printf(TEXT("Level %d    %d XP"),Selected->PlantLevel(),Selected->GetKills()):
                BuffOpen==2043?FString::Printf(TEXT("Attack speed    %.1fs left"),Stats.HasteLeft):
                BuffOpen==2042?TEXT("Increases attacks per second"):TEXT("Increases damage per attack");
            Txt(Detail,L+91,Top+75,270,Dim,.98f);
            return;
        }
    }
    if(MatchupOpen && (!Selected || Stats.Type.IsEmpty() || GuideOpen))MatchupOpen=false;
    if(MatchupOpen && M->GetReferenceData())
    {
        const auto* Table=M->GetReferenceData();
        // Fit only meaningful matchups and anchor the popover to the selected card.
        const auto* Unit=M->DisplayWaveUnit();
        const FString Armour=Unit?FSeedSporeBugStats(*Unit).ArmorType:FString();
        struct FMatch { const TCHAR* Name; int Percent; };
        TArray<FMatch,TInlineAllocator<8>> Rows;
        FString Current;
        const FString Attack=Stats.Type.ToLower();
        for(const auto& Defence:Defences)
        {
            float Factor=1;
            Table->TryGetDamageMultiplier(Attack,Defence.Key,Factor);
            const int P=FMath::RoundToInt(100*Factor);
            if(Armour.Equals(Defence.Key,ESearchCase::IgnoreCase))
                Current=FString::Printf(TEXT("%s    %d%% damage"),Defence.Label,P);
            if(P!=100)Rows.Add({Defence.Label,P});
        }
        if(!Stats.Target.Contains(IsAir?TEXT("air"):TEXT("ground")))
            Current=IsAir?TEXT("Cannot hit flying bugs"):TEXT("Cannot hit ground bugs");
        Rows.StableSort([](const FMatch& A,const FMatch& B){return A.Percent>B.Percent;});
        const float L=Left+166+CardShift;
        const float Header=Current.IsEmpty()?59.f:92.f;
        const float Step=FMath::Min(35.f,(PlantCardTop-Header-38)/FMath::Max(1,Rows.Num()));
        const float Height=Header+Step*FMath::Max(1,Rows.Num())+12;
        const float Top=PlantCardTop-Height-9;
        Buttons.Reset();
        Hit(198,-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight);
        Hit(-1,L,Top,440,Height);
        MenuRound(L,Top+4,440,Height,20,Ink);
        MenuRound(L,Top,440,Height,20,Brass);
        MenuRound(L+2,Top+2,436,Height-4,18,C(TEXT("102928")));
        SeedTile(Selected->GetTowerId(),L+14,Top+9,39);
        Txt(CombatLabel(Stats.Type,Attacks)+TEXT(" damage"),L+65,Top+14,295,Gold,1.28f);
        Hit(198,L+379,Top,61,56);
        MenuRound(L+390,Top+10,36,36,18,C(TEXT("365048")));
        for(int Sign:{-1,1})Line({L+401,Top+28+Sign*7},{L+415,Top+28-Sign*7},Cream,2.5f);
        if(!Current.IsEmpty())
        {
            MenuRound(L+13,Top+52,414,32,10,C(TEXT("263e3d")));
            Art(IsAir?TEXT("Sparkle"):TEXT("Bug"),L+22,Top+56,23,23);
            Txt(TEXT("This wave"),L+53,Top+57,112,Sky,1.f);
            Txt(Current,L+166,Top+57,251,Cream,1.02f,true);
        }
        for(int I=0;I<Rows.Num();++I)
        {
            const float V=Top+Header+I*Step;
            const auto& Entry=Rows[I];
            const bool Strong=Entry.Percent>100;
            const auto Hue=Strong?Mint:C(TEXT("ffaf94"));
            MenuRound(L+13,V,414,Step-3,9,Strong?C(TEXT("1c463a")):C(TEXT("462e2b")));
            const double Mid=V+(Step-3)*.5;
            const int Dir=Strong?1:-1;
            for(int Sign:{-1,1})Line({L+33+Sign*6,Mid+Dir*3},{L+33,Mid-Dir*3},Hue,2.7f);
            Txt(Strong?TEXT("Strong against"):TEXT("Weak against"),L+51,Mid-10,157,Hue,1.f);
            Txt(Entry.Name,L+218,Mid-10,119,Cream,1.f);
            Txt(FString::Printf(TEXT("%d%%"),Entry.Percent),L+343,Mid-11,75,Hue,1.07f,true);
        }
        if(Rows.IsEmpty())Txt(TEXT("Normal damage against all defences"),L+15,Top+Header+5,410,Cream,1.f,true);
        return;
    }
    if(!GuideOpen || !M->GetReferenceData())return;
#if !UE_BUILD_SHIPPING
    // The guide pauses the world. Drive the visual check using display time while open.
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenCheck")) && !FParse::Param(FCommandLine::Get(),TEXT("GardenSchoolCheck")) && GetWorld()->IsPaused())
        PC->CheckGarden(FMath::Min(.05f,float(FApp::GetDeltaTime())));
#endif
    auto* Data=M->GetReferenceData();
#include "SeedSporeWaveBook.inl"
    const auto& Grades=SeedSporeGrades::Labels;
    if(Starts[0].IsEmpty())
    {
        auto Keys=Data->GetTowerIds();
        Keys.Sort([&](const FString& A,const FString& B){return M->GetTowerDisplayName(A)<M->GetTowerDisplayName(B);});
        for(const FString& Id:Keys)
        {
            const auto* Record=Data->FindTowerRecord(Id);
            const int Grade=SeedSporeGrades::Keys.IndexOfByKey(Record->GetStringField(TEXT("grade")));
            const auto Kind=Record->GetStringField(TEXT("category"));
            if(Grade!=INDEX_NONE) Starts[Grade].Add(Id);
            else Catalog[Kind==TEXT("Slate") && Id!=TEXT("n00H")?3:2].Add(Id);
        }
    }

    Buttons.Reset();
    float GX=W*.5f-494,GY=H*.5f-296;
    Hit(-1,0,0,W,H);
    Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight,FLinearColor(.003f,.012f,.017f,.8f));
    Panel(GX,GY,988,592);
    Heading(TEXT("Field guide"),GX+359,GY+39,270,1.64f);
    if(!Section)
    {
        // Warm the illustrations while the first guide page is open.
        for(const TCHAR* Key:{TEXT("h002"),TEXT("h001"),TEXT("h003"),TEXT("h005"),TEXT("h000"),TEXT("h009"),TEXT("h00X"),TEXT("h00O"),TEXT("h03R"),TEXT("h015"),TEXT("h02K")})
            if(!Icons.Contains(FString(TEXT("Crown"))+Key))Portrait(Key,-300,-300,1);
    }
    Button(196,TEXT("Damage chart"),GX+645,GY+22,185,Section==4);
    Button(31,TEXT("Close"),GX+841,GY+22,118);
    if(M->bSchool && M->GetCurrentWave()==2)GuideArrow({GX+901,GY+70},{0,-1});
    const TCHAR* Tabs[]={TEXT("How to play"),TEXT("Seeds"),TEXT("Plants"),TEXT("Spores")};
    for(int I=0;I<4;I++)Button(32+I,Tabs[I],GX+29+I*151,GY+87,142,I==Section);
    if(Section==4)
    {
        const float L=GX+29,Top=GY+142;
        Txt(TEXT("Plant attack"),L,Top,125,Gold,1.08f,true);
        Txt(TEXT("Bug defence"),L+130,Top,792,Gold,1.08f,true);
        for(int J=0;J<int(UE_ARRAY_COUNT(Defences));++J)
            Txt(Defences[J].Label,L+130+J*99,Top+28,96,Cream,1.07f,true);
        for(int I=0;I<int(UE_ARRAY_COUNT(Attacks));++I)
        {
            const float RowY=Top+58+I*44;
            AttackBadge(Attacks[I].Key,L+4,RowY+7,117);
            for(int J=0;J<int(UE_ARRAY_COUNT(Defences));++J)
            {
                float Factor=1;
                Data->TryGetDamageMultiplier(Attacks[I].Key,Defences[J].Key,Factor);
                const int Percent=FMath::RoundToInt(Factor*100);
                const float CellX=L+130+J*99;
                MenuRound(CellX,RowY,94,39,8,C(Percent>100?TEXT("22573f"):Percent<100?TEXT("512f2a"):TEXT("183530")));
                Txt(FString::Printf(TEXT("%d%%"),Percent),CellX,RowY+7,94,Percent>100?Mint:Percent<100?C(TEXT("ffb29c")):Cream,1.12f,true);
            }
        }
        Txt(TEXT("100% is full damage before armour. Read across your plant's row."),L,Top+376,925,Cream,1.12f,true);
        Txt(TEXT("Green deals extra damage"),L+95,Top+407,355,Mint,1.04f,true);
        Txt(TEXT("Red deals less damage"),L+475,Top+407,355,C(TEXT("ffb29c")),1.04f,true);
        return;
    }
    const auto& List=Section<2?Starts[GradeIndex]:Catalog[Section];
#include "SeedSporeLessons.inl"
    const int32 Pages=(List.Num()+11)/12;
    if(Section<2)
    {
        for(int I=0;I<6;I++) Button(52+I,Grades[I],GX+29+(I%3)*201,GY+463+(I/3)*54,191,GradeIndex==I);
    }
    else if(Pages>1)
    {
        Button(37,TEXT("Previous"),GX+148,GY+534,115);
        Button(38,TEXT("Next"),GX+395,GY+534,115);
        Txt(FString::Printf(TEXT("%d of %d"),Sheet+1,Pages),GX+268,GY+541,122,Gold,1,true);
    }
    else Txt(TEXT("Select a plant to inspect it"),GX+88,GY+537,470,Dim,1,true);
    for(int I=0;I<12 && List.IsValidIndex(Sheet*12+I);I++)
    {
        int J=Sheet*12+I;
        const float CellH=Section<2?150:122;
        float X=GX+29+150*(I%4),T=GY+137+(CellH+7)*(I/4);
        bool Over=Hit(40+I,X,T,143,CellH);
        LeafKey(FocusEntry==J?2:6,X+1,T+1,141,CellH-2,Over);
        float Size=Section==1?90.f+3.f*GradeIndex:85.f;
        Portrait(List[J],X+(143-Size)*.5f,T+(Section==1?110-Size:6),Size,Section==0);
        FString Title=M->GetTowerDisplayName(List[J]);
        if(Section<2)
        {
            Title.RemoveFromStart(Grades[GradeIndex]+TEXT(" "));
            Title.RemoveFromEnd(TEXT(" Spore"));
            Title.RemoveFromEnd(TEXT(" Seed"));
        }
        if(Section==3)Title.RemoveFromEnd(TEXT(" Spore"));
        Txt(Title,X+10,T+(Section<2?116:91),123,FocusEntry==J?Cream:Dim,1.f,true);
    }
    GuideLinks.Reset();
    if(!List.IsValidIndex(FocusEntry))return;
    const FString& Id=List[FocusEntry];
    float X=GX+642,T=GY+85;
    MenuRound(X,T,319,490,14,Ink);
    Txt(M->GetTowerDisplayName(Id),X+16,T+16,287,Gold,1.35f,true);
    FString Latin;
    Data->TryGetTowerScientificName(Id,Latin);
    Txt(Section==3?TEXT("Ground cover    Enemies walk over it"):Latin,X+14,T+44,291,Dim,.91f,true);
    const float Offset=Section==2?64.f:0.f;
    const float SizeFX=141-Offset;
    Portrait(Id,X+(319-SizeFX)*.5f,T+59,SizeFX);
    T-=Offset;
    ASeedSporeDefenseGameMode::FWeapon Base;
    if(!M->ReadWeapon(Id,Base)) return;
    auto CardStats=ASeedSporeTower::FStats();
    CardStats.Low=Base.Base+(Base.Sides>0?Base.Dice:0);
    CardStats.High=Base.Base+Base.Dice*Base.Sides;
    CardStats.Interval=Base.Enabled?Base.Interval:0;
    const int Wave=FMath::Max(1,M->GetCurrentWave()+int(Planting && M->PendingTest==INDEX_NONE));
    if(Id==TEXT("n008")) CardStats.Interval=.3f;
    if(Id==TEXT("n002")) {CardStats.Interval=3.52f; CardStats.Low=CardStats.High=160;}
    if(Id==TEXT("n003")) {CardStats.Interval=5.02f; CardStats.Low=CardStats.High=50*Wave;}
    if(Id==TEXT("n00C")) {CardStats.Interval=1.f; CardStats.Low=CardStats.High=20*Wave;}
    if(!Base.Enabled) CardStats.Low=CardStats.High=0;
    const bool Air=Base.Targets.Contains(TEXT("air")), Ground=Base.Targets.Contains(TEXT("ground"));
    const FString Target=!Base.Enabled?TEXT("Passive"):Air==Ground?TEXT("Attacks ground + air"):Air?TEXT("Attacks air"):TEXT("Attacks ground");
    if(!Base.Type.IsEmpty()) Base.Type[0]=FChar::ToUpper(Base.Type[0]);
    FString Ability=Describe(Id,Base,CardStats);
    Txt(Target,X+16,T+200,Base.Enabled?203:287,Sky,.97f,true);
    if(Base.Enabled)AttackBadge(Base.Type,X+220,T+196,84);
    StatsLine(X+18,T+224,283,CardStats,Base.Range);
    const auto GuideEffects=EffectLines(Ability,32);
    for(int I=0;I<GuideEffects.Num();++I)
        Txt(GuideEffects[I],X+16,T+(GuideEffects.Num()==1?272:264+I*40/GuideEffects.Num()),287,Mint,1.f,true);
    Rect(X+27,T+305,265,1,Brass);
    const FJsonObject* Recipe=nullptr;
    for(int I=0;I<Data->GetRecipeCount();I++)
    {
        auto* R=Data->GetRecipeRecord(I);
        if(R && R->GetStringField(TEXT("id"))==Id){Recipe=R;break;}
    }
    if(Section<2)
    {
        Txt(TEXT("Growth by rarity"),X+14,T+319,291,Mint,1,true);
        for(int I=0;I<6;I++)
        {
            float RowX=X+14+(I%3)*97,RowY=T+342+65*(I/3);
            if(!Starts[I].IsValidIndex(FocusEntry))continue;
            const float Scale=30.f+I*4;
            Portrait(Starts[I][FocusEntry],RowX+48-Scale*.5f,RowY+46-Scale,Scale);
            Txt(Grades[I],RowX,RowY+47,96,I==GradeIndex?Gold:Dim,.83f,true);
            Hit(52+I,RowX,RowY,96,64);
        }
    }
    else if(Recipe)
    {
        auto ShowNeeds=[&](const TCHAR* Key,float Top,const TCHAR* Label){
            const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
            if(!Recipe->TryGetArrayField(Key,Items)||Items->IsEmpty())return;
            Txt(Label,X+15,Top,289,Mint,.93f,true);
            const bool Stack=Section==2;
            const float Width=284.f/Items->Num();
            for(int I=0;I<Items->Num();I++)
            {
                auto Ingredient=(*Items)[I]->AsString();
                float CellX=X+17+I*Width;
                if(Stack)
                {
                    SeedTile(Ingredient,X+31,Top+23+I*34,30);
                    Txt(M->GetTowerDisplayName(Ingredient),X+71,Top+29+I*34,225,Cream,.97f);
                }
                else
                {
                    SeedTile(Ingredient,CellX+Width*.5f-17,Top+19,34);
                    Txt(M->GetTowerDisplayName(Ingredient),CellX+2,Top+55,Width-4,Cream,.84f,true);
                }
            }
        };
        ShowNeeds(TEXT("required"),T+313,TEXT("Recipe ingredients"));
        ShowNeeds(TEXT("plus_one_of"),T+391,TEXT("Fixed partner"));
    }
    if(Section==2)
    {
        TArray<FString> Links;
        for(int I=0;I<Data->GetUpgradeLinkCount();++I)
        {
            const auto* Link=Data->GetUpgradeLinkRecord(I);
            if(Link && Link->GetStringField(TEXT("target"))==Id)
                Links.AddUnique(Link->GetStringField(TEXT("source")));
        }
        const int Parents=Links.Num();
        Links.Append(M->GetUpgradeTargets(Id));
        const int PerPage=Recipe?1:3;
        const int PageCount=FMath::Max(1,(Links.Num()+PerPage-1)/PerPage);
        LinkPage%=PageCount;
        const float Top=Recipe?T+475:T+318;
        for(int I=0;I<PerPage && Links.IsValidIndex(LinkPage*PerPage+I);++I)
        {
            const int Index=LinkPage*PerPage+I;
            const bool From=Index<Parents;
            const auto& Other=Links[Index];
            const int Cost=From?M->GetUpgradeCost(Other,Id):M->GetUpgradeCost(Id,Other);
            const float RowY=Top+I*58;
            const float Width=Recipe && PageCount>1?224:291;
            GuideLinks.Add(Catalog[2].IndexOfByKey(Other));
            const bool Hot=Hit(180+I,X+14,RowY,Width,54);
            LeafKey(0,X+14,RowY,Width,54,Hot);
            Portrait(Other,X+19,RowY+4,46);
            Txt(From?TEXT("Upgraded from"):TEXT("Upgrades to"),X+71,RowY+8,Width-137,Mint,.92f);
            Txt(FString::Printf(TEXT("%dg"),Cost),X+Width-61,RowY+8,64,Gold,.93f,true);
            Txt(M->GetTowerDisplayName(Other),X+71,RowY+28,Width-71,Cream,1.06f);
        }
        if(PageCount>1)Button(183,TEXT("More"),Recipe?X+241:X+112,Recipe?Top+10:T+497,Recipe?65:95);
    }
}
