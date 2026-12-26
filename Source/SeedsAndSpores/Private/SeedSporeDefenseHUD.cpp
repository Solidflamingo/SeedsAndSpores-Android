#include "SeedSporeDefenseHUD.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ScopeExit.h"
#include "Async/Async.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/FileManager.h"
#include "SeedSporeGrades.h"
#include "Engine/Canvas.h"
#include "Components/LineBatchComponent.h"
#include "Components/StaticMeshComponent.h"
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


#include "SeedSporeLocalRoom.inl"
void ASeedSporeDefenseHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if(HidMenuWorld)UGameplayStatics::SetEnableWorldRendering(this,true);
    LocalRoom.Reset();
    // These world-space overlays have no actor owner to unregister them on map exit.
    if(IsValid(GroundRings.Get())) GroundRings->DestroyComponent();
    GroundRings=nullptr;
    for(auto& Marker:RollMarkers)if(IsValid(Marker.Get()))Marker->DestroyComponent();
    RollMarkers.Reset();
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
    if(Id==36){BugTour=0;FromCavern=false;WaveBook=GuideOpen=true;WavePage=INDEX_NONE;return;}
    if(Id==31)
    {
        if(GuideOpen && WaveBook && FromCavern && BugTour<4)
        {
            const auto* Rules=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
            if(Rules && Rules->bSchool && Rules->GetCurrentWave()==0){++BugTour;return;}
        }
        if(GuideOpen && !WaveBook && GuideTour>0 && GuideTour<3)
        {
            return;
        }
        GuideTour=0;
        GuideOpen=!GuideOpen;
        if(WaveBook)if(auto* OwnerPC=Cast<ASeedSporeDefenseController>(GetOwningPlayerController()))OwnerPC->RecipeLimit=OwnerPC->RecipeOffset=0;
        WaveBook=false;
        if(GuideOpen)
        {
            Section=4;
            if(auto* OwnerPC=Cast<ASeedSporeDefenseController>(GetOwningPlayerController());OwnerPC && OwnerPC->Front==ASeedSporeDefenseController::EFront::Title)
                Section=Sheet=GradeIndex=FocusEntry=Lesson=0;
            auto* Rules=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
            if(Rules && Rules->bSchool && Rules->GetCurrentWave()==2)
            {
                Section=0;
                Sheet=GradeIndex=FocusEntry=Lesson=0;
                GuideTour=1;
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
        if(Id>=190 && Id<=195)WaveSelection=WavePage+Id-190;

        return;
    }
    if(Id>=160 && Id<=170){Lesson=Id-160;Section=0;return;}
    if(Id>=32 && Id<=35)
    {
        if(Section>=2 || Id>33) Sheet=FocusEntry=0;
        if(GuideTour==1 && Id==33){GuideTour=2;FocusEntry=0;}
        Section=Id-32;
    }
    if(Id==196)Section=4;
    if(Section==4)return;
    if(Id>=52 && Id<58)
    {
        GradeIndex=Id-52;
        if(GuideTour==2 && GradeIndex==2)GuideTour=3;
    }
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
    int32 UsedMarkers=0;
    ON_SCOPE_EXIT
    {
        for(int32 N=UsedMarkers;N<RollMarkers.Num();++N)
            if(RollMarkers[N]->IsVisible())RollMarkers[N]->SetVisibility(false);
    };
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenMazePlate")) || FParse::Param(FCommandLine::Get(),TEXT("GardenStrideStudy")))return;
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
#if WITH_EDITOR
    ON_SCOPE_EXIT
    {
#include "SeedSporeVisitCheck.inl"
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenRaceCheck")))
        {
            static double Start=FPlatformTime::Seconds(),Next=Start+12.;
            static int Step=0;
            const int Keys[]={3025,33,31,3002,3026,31,33,31,2980,2980,75};
            const double ClockNow=FPlatformTime::Seconds();
            if(ClockNow>Start+50){UE_LOG(LogTemp,Error,TEXT("Race check timeout %d"),Step);FPlatformMisc::RequestExit(false);}
            else if(ClockNow>=Next && Step<UE_ARRAY_COUNT(Keys))
            {
                int Key=Keys[Step];
                const auto* Target=Buttons.FindByPredicate([Key](const auto& Pair){return Pair.Value==Key;});
                if(PC->Scene==ASeedSporeDefenseController::EScene::None && Target && CommandAt(Target->Key.GetCenter())==Key)
                {
                    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("RaceCheck%d.png"),Step)),true,false);
                    const auto Point=Target->Key.GetCenter();
                    PC->ClickCommand(Key,Point);
                    UE_LOG(LogTemp,Display,TEXT("RaceCheck step=%d id=%d"),Step,Key);
                    Next=ClockNow+.65;
                    ++Step;
                }
            }
            else if(ClockNow>=Next && Step==UE_ARRAY_COUNT(Keys))
            {
                bool Ok=M->IsGardenRace() && M->GetFinalWave()==40 && M->PlaySpeed()==4 && PC->ShopOpen && !M->AcceptsTest(TEXT("Classic")) && !M->AcceptsTest(TEXT("Race"));
                for(int N=1;N<=40;++N)
                {
                    const auto* Unit=M->RaceUnit(N);
                    Ok &= N%8==0 ? Unit && Unit->GetBoolField(TEXT("flies"))==(N==16) : !Unit;
                }
                UE_LOG(LogTemp,Display,TEXT("RaceCheck schedule=%d"),int(Ok));
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("RaceCheckOdds.png")),true,false);
                ++Step;Next=ClockNow+.5;
            }
            else if(ClockNow>=Next && Step>UE_ARRAY_COUNT(Keys))FPlatformMisc::RequestExit(false);
        }
    };
#endif
    Buttons.Reset();
    const bool Mobile=PC->bTouchMode || M->bSchool;
#if WITH_EDITOR
    // Simulate the clipped landscape canvas and full-size touch viewport together.
    // Use representative margins here. On hardware Unreal supplies the actual insets.
    const float SavedW=Canvas->ClipX,SavedH=Canvas->ClipY;
    if(PC->bAppleLayout)
    {
        const bool Phone=FParse::Param(FCommandLine::Get(),TEXT("GardenApplePhone"));
        const float Inset=Phone?FMath::CeilToFloat(SavedW*.068f):0.f;
        Canvas->ClipX-=Inset*2;
        Canvas->ClipY-=FMath::CeilToFloat(SavedH*(Phone?.054f:.025f));
        Canvas->Canvas->PushRelativeTransform(FTranslationMatrix(FVector(Inset,0.,0.)));
    }
    ON_SCOPE_EXIT
    {
        if(PC->bAppleLayout)
        {
            Canvas->Canvas->PopTransform();
            Canvas->ClipX=SavedW;
            Canvas->ClipY=SavedH;
        }
    };
#endif
    // UE moves Canvas drawing inside the safe area. Touch and scene projections
    // remain in full viewport pixels, so cross that boundary exactly once.
    const FVector2D SafeOrigin=Mobile?FVector2D(Canvas->Canvas->GetTransform().GetOrigin()):FVector2D::ZeroVector;
    // The mobile safe canvas can be narrower than the viewport by the cutout inset.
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
            FPaths::ProjectContentDir()/TEXT("Data/Type/NunitoGarden.ttf"),EFontHinting::Auto,EFontLoadingPolicy::LazyLoad);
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
        // Use the same display figures for the bank and fast-changing score.
        const bool Figures=FChar::IsDigit(Str[0]) && !Str.Contains(TEXT(" ")) && !Str.EndsWith(TEXT("G")) && !Str.EndsWith(TEXT("X"));
        const int Gap=Figures?0:10;
        if(Figures){for(const TCHAR Ch:Str) Parts.Add(FString::Chr(Ch));}
        else Str.ParseIntoArrayWS(Parts);
        int Width=-Gap;
        for(const auto& Part:Parts)
        {
            auto* Word=Words.Find(Part);
            if(!Word || !Sheet){Txt(Str,X,T,Span,Color,Size,Center);return;}
            Width+=Word->Width+Gap;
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
            Cursor+=(Wd.Width+Gap)*Ratio;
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
    // Use the same cloth on small controls, full panels and the growth card.
    // Keep the seams near the edge even when stats and labels change the shape.
    auto Textile=[&](int Face,float X,float Y,float A,float B,FLinearColor Tint=FLinearColor::White,bool Raised=false,bool Compressed=false)
    {
        const bool Sheet=Face>=0;
        static const FString PanelName=TEXT("SewnPanel");
        static const FString ActionName=TEXT("GardenCaps"),CounterName=TEXT("GardenCounters");
        const FString& SheetName=Raised?ActionName:CounterName;
        const FString& Key=Sheet?SheetName:PanelName;
        if(!Icons.Contains(Key))
        {
            TArray<uint8> Bytes;
            FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Data")/(Key+TEXT(".png"))));
            Icons.Add(Key,FImageUtils::ImportBufferAsTexture2D(Bytes));
        }
        auto* Cloth=Icons[Key].Get();
        if(!Cloth||A<=0||B<=0)return;
        // Fit the same softly rounded fabric silhouette behind large sheets.
        // The dark hem and narrow warm welt belong to panels, never to controls.
        if(!Sheet && A>=300 && B>=82)
        {
            const float Rim=FMath::Clamp(B*.016f,2.f,4.5f);
            DrawTexture(Cloth,(X-Rim-1)*S,(Y-Rim+2)*S,(A+2*Rim+2)*S,(B+2*Rim+3)*S,
                0,0,1,1,FLinearColor(.009f,.018f,.016f,Tint.A*.88f),BLEND_Translucent);
            Round(X-Rim,Y-Rim,A+2*Rim,B+2*Rim,18,C(TEXT("101e1a")).CopyWithNewOpacity(Tint.A));
            Round(X-1.5f,Y-1.5f,A+3,B+3,15,C(TEXT("ab9158")).CopyWithNewOpacity(Tint.A));
        }
        const bool Cap=Sheet && Raised;
        const float X0=Sheet?20.f:0.f,X1=Sheet?1663.f:1672.f;
        const float Y0=Sheet?(43.f+Face*294.f):0.f,Y1=Sheet?Y0+269.f:938.f;
        const float Lip=Sheet?FMath::Clamp(B*.31f,9.f,20.f):FMath::Clamp(B*.107f,9.f,29.f);
        const float Hems=FMath::Min(A*.48f,Cap?Lip*1.16f:Lip),Sides=FMath::Min(B*.48f,Lip);
        // Shorten the visible side of the button when pressed. Keep the label and hit area stable.
        const float Travel=Cap && Compressed?Sides*.32f:0.f;
        const float U[]={X0,X0+105,X1-105,X1},V[]={Y0,Y0+(Sheet?73:108),Y1-(Sheet?73:108),Y1};
        const float XS[]={Pixel(X*S),Pixel((X+Hems)*S),Pixel((X+A-Hems)*S),Pixel((X+A)*S)};
        const float YS[]={Pixel((Y+Travel)*S),Pixel((Y+Sides+Travel)*S),Pixel((Y+B-Sides+Travel)*S),Pixel((Y+B)*S)};
        for(int J=0;J<3;++J)for(int I=0;I<3;++I)
            if(XS[I+1]>XS[I] && YS[J+1]>YS[J])
                DrawTexture(Cloth,XS[I],YS[J],XS[I+1]-XS[I],YS[J+1]-YS[J],
                    U[I]/1672.f,V[J]/941.f,(U[I+1]-U[I])/1672.f,(V[J+1]-V[J])/941.f,Tint,BLEND_Translucent);
    };
    auto Blossom=[&](float X,float Y,float Width,bool Flip=false)
    {
        static const FString Floral=TEXT("NeedleBloom");
        if(!Icons.Contains(Floral))
        {
            TArray<uint8> Bytes;
            FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Data/NeedleBloom.png")));
            Icons.Add(Floral,FImageUtils::ImportBufferAsTexture2D(Bytes));
        }
        if(auto* Detail=Icons[Floral].Get())
            DrawTexture(Detail,Pixel(X*S),Pixel(Y*S),Width*S,Width*S*.34f,
                Flip?1:0,Flip?1:0,Flip?-1:1,Flip?-1:1,FLinearColor::White,BLEND_Translucent);
    };
    auto Frame=[&](float X,float T,float A,float B,FLinearColor Fill,FLinearColor Edge)
    {
        if(A>=150 && B>=39 && Fill.A>.9f && Edge==Brass){Textile(-1,X,T,A,B);return;}
        Round(X,T+3,A,B,14,C(TEXT("142421")));
        Round(X,T,A,B,14,Edge);
        Round(X+2,T+2,A-4,B-4,12,Fill);
        Rect(X+15,T+3,A-30,1,Cream.CopyWithNewOpacity(.18f));
    };
    // Symmetric frame keeps header, body and scrolling masks inside one inset.
    auto Panel=[&](float X,float Y,float A,float B,bool Divide=true)
    {
        Textile(-1,X-2,Y-2,A+4,B+5);
        if(Divide)Rect(X+26,Y+75,A-52,1,C(TEXT("45614e")));
        if(A>610 && B>280)
        {
            Blossom(X-4,Y+B-23,84);
            Blossom(X+A-80,Y-5,84,true);
        }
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
    // Give the first Special its petals before the fifth seed finishes opening.
    if(M->Draft.Num() && !Icons.Contains(TEXT("LuckyPetals")))
        Icons.Add(TEXT("LuckyPetals"),LoadObject<UTexture2D>(nullptr,TEXT("/Game/Art/Gameplay/GroveUI/T_LuckyPetals.T_LuckyPetals")));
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
        if(!Tex || !Tex->GetResource() || Tex->GetSizeX()<=0)return;
#if WITH_EDITOR
        if(Tex->IsDefaultTexture())return;
#endif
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
    static const FString Patches=TEXT("ThreadIcons");
    if(!Icons.Contains(Patches))
    {
        TArray<uint8> Bytes;
        FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Data/ThreadIcons.png")));
        Icons.Add(Patches,FImageUtils::ImportBufferAsTexture2D(Bytes));
    }
    auto Patch=[&](int Slot,float X,float T,float A,float B,FLinearColor Tint=FLinearColor::White)
    {
        if(auto* Tex=Icons[Patches].Get())
            DrawTexture(Tex,Pixel(X*S),Pixel(T*S),Pixel(A*S),Pixel(B*S),
                .5f*(Slot%2),.5f*(Slot/2),.5f,.5f,Tint,BLEND_Translucent);
    };
    auto ThreadPortrait=[&](const FString& Key,UTexture2D* Texture,float X,float T,float A,float B)
    {
        auto& Item=Embroidered.FindOrAdd(Key);
        if(!Item)
        {
            auto* Fabric=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Gameplay/Loom/M_ThreadPortrait.M_ThreadPortrait"));
            if(!Fabric)return false;
            Item=UMaterialInstanceDynamic::Create(Fabric,this);
            Item->SetTextureParameterValue(TEXT("Portrait"),Texture);
        }
        DrawMaterial(Item.Get(),Pixel(X*S),Pixel(T*S),Pixel(A*S),Pixel(B*S),0,0,1,1);
        return true;
    };
    auto Art=[&](FString Name,float X,float T,float A,float B,FLinearColor Tint=FLinearColor::White,bool Add=false)
    {
        if(Name==TEXT("Gold") || Name==TEXT("Heart") || Name==TEXT("Sprig"))
        {
            Patch(Name==TEXT("Gold")?0:Name==TEXT("Heart")?1:3,X,T,A,B,Tint);return;
        }
        if(!Icons.Contains(Name))
        {
            FString Path=FString::Printf(TEXT("/Game/Art/Gameplay/%s/T_%s.T_%s"),Name==TEXT("Glint")?TEXT("Edging"):TEXT("GroveUI"),*Name,*Name);
            Icons.Add(Name,LoadObject<UTexture2D>(nullptr,*Path));
        }
        if(auto* Tex=Icons[Name].Get();Tex && !(Name.StartsWith(TEXT("PestFace")) && ThreadPortrait(Name,Tex,X,T,A,B))) DrawTexture(Tex,Pixel(X*S),Pixel(T*S),Pixel((X+A)*S)-Pixel(X*S),Pixel((T+B)*S)-Pixel(T*S),0,0,1,1,Tint,BLEND_Translucent);
    };
    // The eight button faces share one texture. Keep input bounds stable during feedback.
    // Each control casts one small soft shadow. The mask is cached across menus and play.
    auto KeyShade=[&](float X,float Y,float Width,float Height,float Alpha,bool Down)
    {
        static const FString ShadowName=TEXT("KeyShade");
        if(!Icons.Contains(ShadowName))
        {
            TArray<uint8> Bytes;
            FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Data/KeyShade.png")));
            Icons.Add(ShadowName,FImageUtils::ImportBufferAsTexture2D(Bytes));
        }
        if(auto* Mask=Icons.FindRef(ShadowName).Get(); Mask && Width>0 && Height>0)
        {
            const int Band=Width>Height*4.8f?0:(Width>Height*3.15f?1:(Width>Height*1.75f?2:3));
            static constexpr float Faces[]={400.f,252.f,156.f,82.f};
            const float Face=Faces[Band],SX=Width/Face,SY=Height/66.f;
            const float Offset=Down?1.f:FMath::Clamp(Height*.076f,2.f,5.f);
            DrawTexture(Mask,(X-16*SX+Offset*.28f)*S,(Y-16*SY+Offset)*S,
                (Face+32)*SX*S,98*SY*S,0,(Band*100.f)/400.f,(Face+32)/432.f,98.f/400.f,
                FLinearColor::White.CopyWithNewOpacity(Alpha*(Down?.38f:.78f)),BLEND_Translucent);
        }
    };
    auto LeafKey=[&](int Style,float X,float T,float A,float B,bool Pressed,float Alpha=1.f,FLinearColor Dye=FLinearColor::White)
    {
        // The slate strip takes dye for the cocoa, blueberry and violet actions.
        static const FLinearColor Yarn[]={
            {1.08f,1.22f,1.12f},{1.16f,.55f,.24f},{1.32f,2.24f,1.45f},{1.18f,1.28f,1.12f},
            {.25f,1.14f,1.64f},{.92f,.44f,1.82f},{.25f,.46f,.43f},{.68f,.73f,.75f},{.88f,.095f,.18f}
        };
        static constexpr int Faces[]={1,2,1,0,2,2,2,2,0};
        const int K=FMath::Clamp(Style,0,8);
        const bool Down=Pressed && (Mobile?(PC->bContact[0] && !PC->bGesture):PC->IsInputKeyDown(EKeys::LeftMouseButton));
        const bool Raised=K!=7;
        const float Lift=Down?.90f:Pressed?1.24f:1.f;
        if(Raised)KeyShade(X,T,A,B,Alpha,Down);
        Textile(Faces[K],X-1,T-1,A+2,B+3,Yarn[K]*Dye*FLinearColor(Lift,Lift,Lift,Alpha),Raised,Down);
    };
    enum class ETrim{Rim,Inset,Wreath,Socket,Vine,Label,Tab,Wave,Bank,Plant,Book,Tick};
    auto GroveTrim=[&](ETrim Style,float X,float T,float A,float B,FLinearColor Tint=FLinearColor::White)
    {
        if(Style==ETrim::Socket || Style==ETrim::Inset){Patch(2,X-A*.018f,T-B*.024f,A*1.036f,B*1.036f,Tint);return;}
        if(Style==ETrim::Rim){MenuRound(X,T,A,B,A*.5f,Tint);return;}
        if(Style==ETrim::Label){Textile(2,X,T,A,B,Tint*FLinearColor(4.9f,5.1f,5.3f,1));return;}
        if(Style==ETrim::Bank || Style==ETrim::Plant || Style==ETrim::Tab){Textile(-1,X,T,A,B,Tint);return;}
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
        if(auto* Tex=Icons[Name].Get();Tex && !ThreadPortrait(Name,Tex,X,T,Size,Size)) DrawTexture(Tex,Pixel(X*S),Pixel(T*S),Pixel(Size*S),Pixel(Size*S),0,0,1,1,FLinearColor::White,BLEND_Translucent);
    };
    auto SeatIcon=[&](int I,float X,float T,float Diameter){
        MenuRound(X-3,T-3,Diameter+6,Diameter+6,Diameter*.5f+3,Ink);
        MenuRound(X-2,T-2,Diameter+4,Diameter+4,Diameter*.5f+2,FGardenLocalRoom::Colour(I));
        MenuRound(X+1,T+1,Diameter-2,Diameter-2,Diameter*.5f-1,Ink);
        Portrait(TEXT(""),X+2,T+2,Diameter-4);
    };
    if(LocalRoom)
    {
        auto& Room=*LocalRoom;
        Room.Exchange(this,PC->GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>(),Gardener);
        if(Room.Started && !Room.Launched && Room.Seat)
        {
            Room.Launched=true;
            PC->FrontCommand(3026);
            return;
        }
        if(Room.Launched && (!Room.Problem.IsEmpty() || Room.Winner))
        {
            Buttons.Reset();Hit(-1,0,0,W,H);
            Rect(0,0,W,H,Ink.CopyWithNewOpacity(.65f));
            Panel(W*.5f-218,H*.5f-92,436,184,false);
            if(Room.Winner && !UGameplayStatics::IsGamePaused(this))UGameplayStatics::SetGamePaused(this,true);
            if(Room.Winner)SeatIcon(Room.Winner,W*.5f-24,H*.5f-78,48);
            Heading(Room.Winner?FString::Printf(TEXT("Player %d wins the Race!"),Room.Winner):Room.Problem,W*.5f-202,H*.5f,404,1.4f);
            const bool Hot=Hit(3048,W*.5f-115,H*.5f+29,230,48);
            LeafKey(3,W*.5f-115,H*.5f+29,230,48,Hot);
            ButtonText(TEXT("Main menu"),W*.5f-115,H*.5f+42,230,Ink,1.2f,true);
            return;
        }
    }
    const bool MenuGuide=GuideOpen && PC->Front==ASeedSporeDefenseController::EFront::Title;
    const auto DrawFront=[&](){
#include "SeedSporeStartMenu.inl"
    };
    if(!MenuGuide)
    {
        const auto PageBefore=PC->Front;
        DrawFront();
        if(PageBefore!=ASeedSporeDefenseController::EFront::Playing)return;
    }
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

    auto Icon=[&](ASeedSporeTower* Plant,float X,float T,float Size)
    {
        Portrait(Plant?Plant->GetTowerId():FString(),X,T,Size,Plant && Plant->BloomRemaining()>.51f);
    };
    auto Button=[&](int32 Key,FString Label,float X,float T,float Width,bool Active=false)
    {
        if(T==19 && (Key==31 || Key==3000 || Key==60))
        {
            const bool Over=Hit(Key,X,T-6,Width,49);
            LeafKey(Active?2:0,X,T-4,Width,44,Over);
            ButtonText(Label,X+12,T+7,Width-24,Active||Over?Cream:Gold,1.21f,true);
            return;
        }
        const bool Hover=Hit(Key,X,T-(Mobile?6:0),Width,Mobile?47:35);
        const float Pad=Mobile?2.f:0.f;
        LeafKey(Active?2:0,X,T-Pad,Width,35+2*Pad,Hover);
        const float Gutter=FMath::Clamp(.085f*Width,8.f,16.f);
        ButtonText(Label,X+Gutter,T+8.5f,Width-2*Gutter,Active||Hover?Cream:Gold,.99f,true);
    };
    ON_SCOPE_EXIT
    {
        if(LocalRoom && LocalRoom->JumpAt>=0)
        {
            const double Age=FPlatformTime::Seconds()-LocalRoom->JumpAt;
            const float Fade=FMath::SmoothStep(.09,.325,Age)*(1.-FMath::SmoothStep(.36,.65,Age));
            Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight,Ink.CopyWithNewOpacity(Fade));
        }
    };
    if(LocalRoom && LocalRoom->Seat && M->IsGardenRace() && PC->Front==ASeedSporeDefenseController::EFront::Playing)
    {
        {
            LocalRoom->Tick(this,PC,M,Gardener);
            if(Visiting)
            {
                const auto& Friend=*LocalRoom->Peers[Visiting];
                Panel(20,16,335,86,false);
                SeatIcon(Visiting,35,32,52);
                Heading(FString::Printf(TEXT("Player %d's garden"),Visiting),94,43,248,1.32f);
                Txt(FString::Printf(TEXT("Wave %d    %d lives"),FMath::Max(1,Friend.Wave),Friend.Lives),94,63,248,FGardenLocalRoom::Colour(Visiting),1.f,true);
                Button(2980,TEXT("Players"),W-320,27,144,RaceRoster);
                Button(2960,TEXT("Home"),W-166,27,144,true);
            }
            if(RaceRoster)
            {
                int Row=0;
                for(int I=1;I<=8;++I)if(LocalRoom->Live(I) && I!=Visiting)
                {
                    const auto& Peer=*LocalRoom->Peers[I];
                    Button(2960+I,FString::Printf(TEXT("Visit %d    Wave %d    %d lives"),I,FMath::Max(1,Peer.Wave),Peer.Lives),W*.5f-170,124+Row*49,340);
                    SeatIcon(I,W*.5f-210,125+Row*49,32);
                    ++Row;
                }
                if(!Row)Button(-1,TEXT("Waiting for keepers"),W*.5f-155,124,310);
            }
            if(Visiting)return;
        }
    }
    // Use the rendered view's projection for every world anchor, including the near edge.
    auto ProjectPoint=[&](const FVector& P)
    {
        const auto Point=Canvas->Project(P);
        // UCanvas::Project uses the clipped HUD width. Restore full viewport
        // coordinates before applying the display cutout offset exactly once.
        const FVector2D PixelPoint(Point.X*BackdropX/FMath::Max(1.f,Canvas->ClipX),
            Point.Y*BackdropY/FMath::Max(1.f,Canvas->ClipY));
        return (PixelPoint-SafeOrigin)/S;
    };
    const FVector Pivot=Gardener->GetFocus();
    const FVector2D UV0=ProjectPoint(Pivot);
    const FVector2D AxisX=(ProjectPoint(Pivot+FVector(1024,0,0))-UV0)/1024.;
    const FVector2D AxisY=(ProjectPoint(Pivot+FVector(0,1024,0))-UV0)/1024.;
    const FVector2D AxisZ=(ProjectPoint(Pivot+FVector(0,0,1024))-UV0)/1024.;
    const auto& Screen=ProjectPoint;
#include "SeedSporeFusionHUD.inl"
    // Mist follows the grove in world space. The clear inner lip stops outside the build grid.
    if(M->SceneryBounds.IsValid)
    {
        FBox2D FogBounds(ForceInit);
        for(double X:{M->SceneryBounds.Min.X,M->SceneryBounds.Max.X})
            for(double FogY:{M->SceneryBounds.Min.Y,M->SceneryBounds.Max.Y})
                FogBounds+=Screen(FVector(X,FogY,SeedSporeBoard::SoilZ));
        const auto MistA=FogBounds.Min,MistB=FogBounds.Max;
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
    const auto SporeTint=C(TEXT("b4db53")),OneShotPurple=C(TEXT("ff65cf"));
    const auto Violet=C(TEXT("bf72ff")),Lavender=C(TEXT("efd6ff"));
    const float DrawPulse=PC->ReducedMotion?1.f:.76f+.24f*FMath::Sin(Now*5);
    if(M->Draft.IsEmpty())
    {
        LastDrawSeed.Reset(); DrawSelection.Reset(); DrawType.Reset(); LuckySeeds.Reset();SporeSeeds.Reset();BloomSeeds.Reset();PairSeeds.Reset();
        DrawProducts.Reset(); DrawPage=INDEX_NONE; LuckyAt=-10;
    }
    else if(LastDrawSeed!=M->Draft.Last() || DrawSelection.Get()!=Selected || (Selected && DrawType!=Selected->GetTowerId()) || DrawPage!=PC->RecipePage)
    {
        const bool Added=LastDrawSeed!=M->Draft.Last();
        DrawType=Selected?Selected->GetTowerId():FString();
        LastDrawSeed=M->Draft.Last(); DrawSelection=Selected; DrawPage=PC->RecipePage;
        LuckySeeds.Reset();SporeSeeds.Reset();BloomSeeds.Reset();PairSeeds.Reset();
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
        // Include duplicates while planting, but never signal a capped tier.
        for(const auto& Item:M->Draft)if(auto* Seed=Item.Get())
        {
            FString PairResult;
            if(Book && M->Draft.ContainsByPredicate([&](const auto& Other){
                return Other.IsValid() && Other.Get()!=Seed && Other->GetTowerId()==Seed->GetTowerId();
            }) && Book->TryResolveEqualMerge(Seed->GetTowerId(),2,PairResult))PairSeeds.Add(Seed);
        }
        for(int R=0;Book && R<Book->GetRecipeCount();++R)
        {
            for(auto Seed:M->Draft)
            {
                if(!M->MatchRecipe(Seed.Get(),R,Used,Product,true)) continue;
                auto& Match=Product.StartsWith(TEXT("n00"))?SporeSeeds:BloomSeeds;
                // A recipe can use either copy of a matching seed.
                for(auto* Piece:Used)
                    for(const auto& Candidate:M->Draft)
                        if(Candidate.IsValid() && Candidate->GetTowerId()==Piece->GetTowerId())
                            Match.AddUnique(Candidate.Get());
                const bool First=Added && !DrawProducts.Contains(Product);
                if(LuckySeeds.IsEmpty() || (First && !Discovered)) Highlight();
                if(First){DrawProducts.Add(Product);Discovered=true;}
                break;
            }
        }
        if(Discovered && !(M->bSchool && M->GetCurrentWave()==5))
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
    auto TakeMarker=[&](UStaticMesh* Asset)
    {
        if(UsedMarkers==RollMarkers.Num())
            {
                auto* NewMarker=NewObject<UStaticMeshComponent>(GetWorld());
                NewMarker->SetMobility(EComponentMobility::Movable);
                NewMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                NewMarker->SetGenerateOverlapEvents(false);
                NewMarker->SetCanEverAffectNavigation(false);
                NewMarker->SetCastShadow(false);
                NewMarker->RegisterComponentWithWorld(GetWorld());
                RollMarkers.Add(NewMarker);
            }
            auto* Marker=RollMarkers[UsedMarkers++].Get();
            if(Marker->GetStaticMesh()!=Asset)
            {
                Marker->EmptyOverrideMaterials();
                Marker->SetStaticMesh(Asset);
            }
        Marker->SetVisibility(true);
        return Marker;
    };
#include "SeedSporeRollMarkers.inl"
    const FLinearColor SeedTints[]={C(TEXT("e4e4ce")),C(TEXT("8dee81")),C(TEXT("ffcf57")),C(TEXT("e7a2ff")),C(TEXT("ff7200")),C(TEXT("ff5273"))};
    if(Selected)
    {
        const bool IsSeed=!Selected->IsSpore() && !Selected->IsHybrid();
        const int Rank=FMath::Clamp(Selected->GrowthTier(),0,5);
        const auto Hue=IsSeed?SeedTints[Rank]:Mint;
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
        const bool TeachRange=M->bSchool && PC->SchoolRangeMix>.3f && PC->SchoolStatPage==3;
        GroundArc(Foot,Selected->GetRange()*SeedSporeBoard::ModelScale,TeachRange?Gold:FLinearColor(.85f,.95f,.52f,.62f),TeachRange?4.f:1.75f);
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
    auto DrawTrimCuts=[&](){
    if(PC->RockOrder.IsValid())
    {
        const FVector Bush=PC->RockOrder->GetActorLocation();
        if(PC->TrimTime<=0)GroundArc(Bush,float(SeedSporeBoard::Cell*.51),Gold,3);
        else if(!PC->ReducedMotion)
        {
            const double Cell=SeedSporeBoard::Cell;
            for(int SliceIndex=0;SliceIndex<4;++SliceIndex)
            {
                const double Age=(PC->TrimTime-.102-.135*SliceIndex)/.156;
                if(Age<0 || Age>=1)continue;
                const double Rake[]={.68,-.84,.08,1.53};
                const FVector Dir=FVector(1,0,Rake[SliceIndex]).GetSafeNormal()*(SliceIndex%2?-1.:1.);
                const auto Mid=Bush+FVector(0,0,.47-.073*SliceIndex)*Cell;
                FVector2D Last=FVector2D::ZeroVector;
                for(int J=0;J<=12;++J)
                {
                    const double T=FMath::Lerp(FMath::Max(0.,Age*1.6-.6),FMath::Min(1.,Age*3.),J/12.);
                    const auto At=Screen(Mid+(Dir*(T-.5)*(SliceIndex==3?2.29:1.82)+FVector(0,-.29*sin(PI*T),.13*sin(PI*T)))*Cell);
                    if(J>0)
                    {
                        const float Weight=sin(PI*(J-.5)/12.)*(1.-Age);
                        const FVector2D Side=FVector2D(At.Y-Last.Y,Last.X-At.X).GetSafeNormal();
                        Line(Last,At,C(TEXT("6089ff")).CopyWithNewOpacity(.32f),15*Weight);
                        Line(Last,At,C(TEXT("bafcff")).CopyWithNewOpacity(.77f),7*Weight);
                        Line(Last,At,FLinearColor::White,3*Weight);
                        for(int Sign:{-1,1})
                        {
                            const auto D=Side*(Sign*9.*Weight);
                            Line(Last+D,At+D,FLinearColor::White.CopyWithNewOpacity(.68f*Weight),1.35f);
                        }
                    }
                    Last=At;
                }
            }
        }
    }
    };
    DrawTrimCuts();
    auto SeedTile=[&](const FString& Id,float X,float T,float D,bool Missing=false,bool Lit=false,bool Rail=false)
    {
        const auto* Entry=M->GetReferenceData()->FindTowerRecord(Id);
        const int RankId=Entry?SeedSporeGrades::Keys.IndexOfByKey(Entry->GetStringField(TEXT("grade"))):INDEX_NONE;
        const auto Rim=RankId>=0?SeedTints[RankId]:Gold;
        if(Lit) GroveTrim(ETrim::Rim,X-3,T-3,D+6,D+6,Cream);
        const float Lip=Rail?FMath::Clamp(D*.061f,1.8f,4.5f):0.f;
        GroveTrim(ETrim::Rim,X-Lip,T-Lip,D+2*Lip,D+2*Lip,Rim);
        if(Rail)
        {
            // Centre the stitched face on the enamel ring. Its artwork includes
            // an asymmetric shadow, so inset the whole patch within the rim.
            GroveTrim(ETrim::Rim,X,T,D,D,Ink);
            Patch(2,X+D*.013f,T+D*.018f,D*.974f,D*.974f);
        }
        else GroveTrim(ETrim::Inset,X,T,D,D);
        Portrait(Id,X+D*.092f,T+D*.078f,D*.816f);
        if(Missing)GroveTrim(ETrim::Inset,X,T,D,D,C(TEXT("b8c9c4")).CopyWithNewOpacity(.55f));
        if(!Rail && Lit)GroveTrim(ETrim::Wreath,X,T,D,D);
    };
#include "SeedSporeBuildTouchHUD.inl"
    if(!GuideOpen && !PC->ShopOpen && !PC->InventoryOpen && !M->IsGameOver())
    {
        const auto& RouteFX=M->GetActiveRoute();
        if(PC->TourTime<0 && M->InBuildPhase() && (PC->ShowPathArrows || M->bSchool) && !PC->Fusing() && !(M->bSchool && M->WaveReady && PC->NextLesson(M).Key==2708))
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
        const float RunAge=float(Now-Gardener->RunMarkerAt);
        if(RunAge>=0 && RunAge<.58f && !PC->IsBuilding() && !PC->Fusing() && !M->IsGameOver())
        {
            const auto Point=Gardener->RunMarker;
            const auto Center=Screen(Point);
            const float Tile=(Screen(Point+FVector(SeedSporeBoard::Cell,0,0))-Center).Size();
            const float D=FMath::Clamp(Tile*.92f,42.f,84.f);
            const float Fade=1.f-FMath::SmoothStep(.28f,.58f,RunAge);
            const float U=PC->ReducedMotion?1.f:FMath::SmoothStep(0.f,.29f,RunAge);
            const float Radius=D*(.61f-.23f*U)*SeedSporeBoard::Cell/FMath::Max(Tile,1.f);
            Ring(Point,Radius,Ink.CopyWithNewOpacity(.88f*Fade),5.f);
            Ring(Point,Radius,Mint.CopyWithNewOpacity(Fade),2.7f);
            const float Size=D*(.64f+.19f*FMath::Sin(PI*U));
            Art(TEXT("Sprig"),Center.X-Size*.5f,Center.Y-Size*.5f,Size,Size,FLinearColor::White.CopyWithNewOpacity(Fade));
            if(!PC->ReducedMotion)
            {
                Motion(EFx::Leaves,Center,D*1.6f,RunAge/.58f,FLinearColor::White.CopyWithNewOpacity(Fade));
                for(int J=0;J<4;++J)
                {
                    const float Angle=.7854f+J*1.5708f+.28f*U;
                    Spark(Center+FVector2D(FMath::Cos(Angle),.74*FMath::Sin(Angle))*D*(.3+.4*U),D*.097f*Fade,Gold.CopyWithNewOpacity(Fade));
                }
            }
        }
        else if(Now-PC->TapAt<.3)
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
    auto PlantMarker=[&](FVector Site)
    {
        if(!SowVine)SowVine=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Gameplay/Garden/SM_PlantVine.SM_PlantVine"));
        if(!SowBud)SowBud=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Gameplay/Garden/SM_PlantBud.SM_PlantBud"));
        const double Beat=PC->ReducedMotion?.5:.5+.5*sin(Now*7.);
        const double Scale=.91*SeedSporeBoard::Cell/100.;
        Site.Y+=.074*SeedSporeBoard::Cell;
        Site.Z=SeedSporeBoard::SoilZ+.067*SeedSporeBoard::Cell;
        if(SowVine)TakeMarker(SowVine)->SetWorldTransform(FTransform(FQuat::Identity,Site,FVector(Scale)));
        if(SowBud)TakeMarker(SowBud)->SetWorldTransform(FTransform(FRotator(0,6.*Beat-3.,0),Site,FVector(Scale*(.91+.27*Beat))));
    };
    for(const auto& P:PC->GetOrders())PlantMarker(P);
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
    if(PC->TourTime>=0 || (M->bSchool && PC->FinaleTime>=0))
    {
#include "SeedSporeExhibitionHUD.inl"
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
    if((!M->bSchool || (Selected && M->Draft.Contains(Selected))) && M->Coach!=ASeedSporeDefenseGameMode::ECoach::Remove)MarkSelection();
        auto Word=[&](FString Name,FVector2D Center,float Width,float Alpha,float LetterHeight=0.f)
        {
            const bool WaveWord=Name.StartsWith(TEXT("Wave")) || Name.StartsWith(TEXT("Test"));
            const FString Key=TEXT("Reward_")+Name;
            if(WaveWord && !Icons.Contains(Key))
                for(auto It=Icons.CreateIterator();It;++It)
                    if(It.Key().StartsWith(TEXT("Reward_Wave")) || It.Key().StartsWith(TEXT("Reward_Test")))It.RemoveCurrent();
            if(!Icons.Contains(Key))
            {
                TArray<uint8> Bytes;
                if(FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Data")/(Name+TEXT(".png")))))
                    Icons.Add(Key,FImageUtils::ImportBufferAsTexture2D(Bytes));
            }
            if(auto* Tex=Icons.FindRef(Key).Get())
            {
                if(LetterHeight>0)Width=LetterHeight*Tex->GetSizeX()/Tex->GetSizeY();
                if(WaveWord)Width=FMath::Min(Width,88.f*Tex->GetSizeX()/Tex->GetSizeY());
                const float Height=Width*Tex->GetSizeY()/Tex->GetSizeX();
                DrawTexture(Tex,Pixel((Center.X-Width*.5f)*S),Pixel((Center.Y-Height*.5f)*S),
                    Pixel(Width*S),Pixel(Height*S),0,0,1,1,FLinearColor::White.CopyWithNewOpacity(Alpha),BLEND_Translucent);
            }
        };
    auto DrawFeedback=[&]()
#include "SeedSporeFeedback.inl"
    ;
    DrawFeedback();
    // A landscape camera cutout at mid-height need not indent both corners.
    // Limit the reclaimed strip and leave larger insets and central dialogs alone.
    const float CornerOffset=Mobile && !PC->bAppleLayout && W>H*1.6f?-FMath::Clamp(float(SafeOrigin.X/S)-5.f,0.f,40.f):0.f;
    const float Left=Mobile?CornerOffset:(W-1280)*.5f;
    const bool Planting=M->InBuildPhase();
    // Edge-only vignette in viewport pixels so camera movement and safe insets
    // don't disturb the cue. Each leak restarts one fade, never stacks opacity.
    const float HurtAge=Now-M->HeartChangedAt;
    const bool Healing=M->HeartDelta>0;
    const bool CriticalHitFX=!Healing && M->GetLives()<5;
    const float HeartDuration=Healing?.78f:CriticalHitFX?1.42f:.96f;
    if(M->HeartDelta!=0 && HurtAge>=0 && HurtAge<HeartDuration && !GuideOpen && !PC->InventoryOpen && !PC->ShopOpen)
    {
        const float Echo=CriticalHitFX && !PC->ReducedMotion?.26f*FMath::SmoothStep(.31f,.59f,HurtAge):0.f;
        const float Strength=((PC->ReducedMotion?(Healing?.26f:CriticalHitFX?.5f:.36f):Healing?.61f:CriticalHitFX?1.f:.82f)* (1.f-Echo*(1.f-FMath::SmoothStep(.44f,.68f,HurtAge))))*
            (1-FMath::SmoothStep(.08f,HeartDuration,HurtAge));
        const FVector2D Size(BackdropX,BackdropY);
        const double Depth=FMath::Min(Size.X,Size.Y)*(PC->ReducedMotion?.12:Healing?.21:CriticalHitFX?.34:.255);
        TArray<FCanvasUVTri> Band;
        Band.Reserve(96);
        auto Fade=[&](FVector2D A,FVector2D B,FVector2D C0,float P,float Q,float R){
            auto& Tri=Band.AddDefaulted_GetRef();
            Tri.V0_Pos=A-SafeOrigin;Tri.V1_Pos=B-SafeOrigin;Tri.V2_Pos=C0-SafeOrigin;
            Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D(.5,.5);
            const FLinearColor Ember=Healing?FLinearColor(.03f,.88f,.31f):FLinearColor(.88f,.012f,.025f);
            Tri.V0_Color=Ember.CopyWithNewOpacity(Strength*P);
            Tri.V1_Color=Ember.CopyWithNewOpacity(Strength*Q);
            Tri.V2_Color=Ember.CopyWithNewOpacity(Strength*R);
        };
        for(int K=0;K<4;++K)
        {
            const float A=K*.25f,B=A+.25f;
            auto Point=[&](int I,float U){
                const double Inset=U*Depth;
                return FVector2D((I==1 || I==2)?Size.X-Inset:Inset,I<2?Inset:Size.Y-Inset);
            };
            const float P=FMath::Square(1-A),Q=FMath::Square(1-B);
            for(int I=0;I<4;++I)
            {
                const int J=(I+1)%4;
                Fade(Point(I,A),Point(J,A),Point(J,B),P,P,Q);
                Fade(Point(I,A),Point(J,B),Point(I,B),P,Q,Q);
            }
        }
        FCanvasTileItem White(FVector2D::ZeroVector,FVector2D(1,1),FLinearColor::White);
        FCanvasTriangleItem DamageEdge(Band,White.Texture);
        DamageEdge.BlendMode=SE_BLEND_Translucent;
        Canvas->DrawItem(DamageEdge);
        if(Healing)
        {
            for(int I=0;I<16;++I)
            {
                const float U=(HurtAge-.03f*(I%4))/.67f;
                if(U<0 || U>1)continue;
                const float K=FMath::Sin(PI*U);
                const float Along=(I/4+.37f+.16f*(I%3))*.25f;
                const float DepthFX=22+(PC->ReducedMotion?0:36*U);
                const float X=(I%4<2?(I%4?W-DepthFX:DepthFX):W*Along);
                const float V=I%4<2?H*Along:I%4==2?DepthFX:H-DepthFX;
                const float Radius=6+6*K;
                Art(TEXT("Glint"),X-30,V-30,60,60,Mint.CopyWithNewOpacity(.65f*K));
                for(const FVector2D Arm:{FVector2D(Radius,0),FVector2D(0,Radius)})
                {
                    const FVector2D P(X,V);
                    Line(P-Arm,P+Arm,Ink.CopyWithNewOpacity(.56f*K),8);
                    Line(P-Arm,P+Arm,Mint.CopyWithNewOpacity(K),5);
                }
            }
        }
    }
    auto DrawEntrance=[&](){
#include "SeedSporeCavernHUD.inl"
    };
    if(M->FullGrove() && !GuideOpen && !PC->ShopOpen && !PC->InventoryOpen)
    {
        const auto At=Screen(M->HeartBase+SeedSporeBoard::Cell*FVector(0.,-2.58,.49));
        // Leave the north gate clear even when the projected tiles are tiny.
        const float CX=float(At.X)-82.f,CY=FMath::Max(102.f,float(At.Y));
        if(CX>=63 && CX<=W-63 && At.Y<H-28 && Screen(M->HeartBase+SeedSporeBoard::Cell*FVector(0,2.58,0)).Y>100)
        {
            const float U=FMath::Clamp(Now-M->HeartChangedAt,0.f,1.f);
            const float Pulse=PC->ReducedMotion?0:FMath::Sin(U*PI)*6;
            const auto Accent=U<.65f?(M->HeartDelta<0?Red:Mint):Gold;
            MenuRound(CX-62,CY-28,124,56,25,Accent);
            Textile(-1,CX-60,CY-26,120,52);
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
        {325,63,103,44,TEXT("Range"),TEXT("Bluebell fires when a bug enters the circle and stops when it leaves.")},
        {308,29,125,33,TEXT("Every tower has an attack type"),TEXT("Bluebell uses Bloom. Check the Field Guide to see which armour it's strong or weak against.")},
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
    const int WaveNumber=FMath::Min(M->GetCurrentWave()+int(Planting && M->PendingTest==INDEX_NONE),M->bSchool?6:M->GetFinalWave());
    constexpr float BarTop=13.f,BarH=49.f,BarMid=BarTop+BarH*.5f;
    constexpr float WaveW=160.f,HalfBank=108.f;
    const bool WaveHot=Hit(36,WaveX,BarTop-4,WaveW,BarH+8);
    LeafKey(0,WaveX,BarTop,WaveW,BarH,WaveHot);
    Art(TEXT("Sun"),WaveX+11,BarMid-16,32,32);
    ButtonText(FString::Printf(TEXT("Wave %d"),WaveNumber),WaveX+45,BarMid-12,WaveW-58,Gold,1.34f,true);
    auto Chevron=[&](float X,float V,FLinearColor Hue)
    {
        Line({X-5,V-2},{X,V+3},Hue,2.4f);
        Line({X,V+3},{X+5,V-2},Hue,2.4f);
    };
    const bool IsAir=M->AirWave();
    const float StockX=WaveX+WaveW+8;
    Textile(1,StockX-1,BarTop-1,2*HalfBank+2,BarH+3,FLinearColor(1.08f,1.22f,1.12f));
    Hit(-1,StockX,BarTop,2*HalfBank,BarH);
    for(int I=0;I<2;++I)
    {
        const float L=StockX+I*HalfBank;
        const float IconMid=L+28;
        const float R=13+(I && Healing && HurtAge>=0 && HurtAge<.62f && !PC->ReducedMotion?6*FMath::Sin(PI*HurtAge/.62f):0);
        Art(I?TEXT("Heart"):TEXT("Gold"),IconMid-R,BarMid-R,2*R,2*R);
        ButtonText(FString::FromInt(I?M->GetLives():M->GetGold()),L+42,BarMid-12,HalfBank-56,I?C(TEXT("ffdad0")):Gold,1.34f,true);
    }
    for(int J=-1;J<=1;++J)MenuRound(StockX+HalfBank-1,BarMid-3+8*J,2,5,1,Gold.CopyWithNewOpacity(.76f));
    Blossom(StockX+2*HalfBank-42,BarTop-5,46,true);
    // Paid Mythic slots are consumed on the first successful draw. The Ancient
    // promotion is already adjusted in RollTowerId to stay at one percent.
    auto SeedPercent=[&](int Level,int Index)->FString
    {
        const int BaseRate=M->GradePercent(Level,Index);
        if(Level==8 && !M->ChanceArmed().IsEmpty() && Index!=5)
        {
            const auto* Row=M->GetReferenceData()->GetExtraChanceRecord(M->GetExtraChanceLevel());
            if(Row)
            {
                const double Bonus=Row->GetNumberField(TEXT("eligible_outcomes"))/Row->GetNumberField(TEXT("roll_count"));
                const double Percent=Index==4?9.+90.*Bonus:BaseRate*(1.-Bonus);
                if(Percent>0.)return FString::Printf(TEXT("%.1f%%"),Percent);
            }
        }
        return FString::Printf(TEXT("%d%%"),BaseRate);
    };
    const float GapLeft=StockX+2*HalfBank+12,GapRight=W-((Planting || M->IsGardenRace())?330:450);
    const double SinceUpgrade=FPlatformTime::Seconds()-PC->OddsChangedAt;
    const bool UpNotice=PC->SiteErrorUntil<=Now && SinceUpgrade>=0 && SinceUpgrade<2.73 &&
        M->GetQualityLevel()>0 && !PC->InventoryOpen && !PC->ShopOpen && !GuideOpen;
    auto FrameVines=[&](float X){
        static const FString VineKey=TEXT("Briar");
        if(!Icons.Contains(VineKey))
        {
            TArray<uint8> Png;
            if(FFileHelper::LoadFileToArray(Png,*(FPaths::ProjectContentDir()/TEXT("Data/Type/Briar.png"))))
                Icons.Add(VineKey,FImageUtils::ImportBufferAsTexture2D(Png));
        }
        const float Wave=PC->UsesReducedMotion()?0.f:FMath::Sin(MotionClock*1.63);
        const float Margin=SafeOrigin.X/S;
        const float Span=FMath::Min(ShadeHeight*.309f,X+Margin-14);
        if(auto* Texture=Icons.FindRef(VineKey).Get();Texture && Span>24)
            for(int Side=0;Side<2;++Side)
            {
                const float Drift=Wave*(Side?-1.f:1.f);
                const float Edge=Side?ShadeWidth-Span+.075f*Span:-.075f*Span;
                DrawTexture(Texture,(Edge-Margin+5*Drift)*S,-SafeOrigin.Y+(-.06f*ShadeHeight+7*Drift)*S,
                    Span*S,ShadeHeight*1.12f*S,Side?1.f:0.f,0,Side?-1.f:1.f,1,FLinearColor::White,BLEND_Translucent);
            }
    };
    auto Elm=[&](const FString& Key,float X,float V,float D,float Height){
        if(!Icons.Contains(Key))
        {
            TArray<uint8> Data;
            if(FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Data/Type")/(Key+TEXT(".png")))))
                Icons.Add(Key,FImageUtils::ImportBufferAsTexture2D(Data));
        }
        if(auto* Sheet=Icons.FindRef(Key).Get())
            DrawTexture(Sheet,X*S,V*S,D*S,Height*S,0,0,1,1);
        else Textile(-1,X,V,D,Height);
    };
    const float TapAge=float(FPlatformTime::Seconds()-PC->SignTappedAt);
    const bool Swinging=!PC->ReducedMotion && PC->ShopOpen && TapAge<.32f;
    const bool OddsLesson=M->bSchool && LessonTarget==75;
    if(!M->IsGameOver() && !M->ExhibitionWave && !GuideOpen && (!PC->ShopOpen || Swinging) &&
        !PC->InventoryOpen && !PC->Fusing() && PC->TourTime<0)
    {
        const float PW=FMath::Min(560.f,GapRight-GapLeft-8.f);
        const float X=(GapLeft+GapRight-PW)*.5f;
        const float BadgeW=FMath::Clamp(PW*.115f,44.f,60.f),D=(PW-34-BadgeW)/6;
        const bool Down=Hit(75,X,BarTop-4,M->IsGardenRace()?BadgeW+19:PW,BarH+8);
        const float Swing=Swinging?FMath::Sin(34*TapAge)*FMath::Exp(-8*TapAge):0;
        const FVector Nail((X+PW*.5f)*S,-SafeOrigin.Y,0);
        Canvas->Canvas->PushRelativeTransform(FTranslationMatrix(-Nail)*FRotationMatrix(FRotator(0,1.2f*Swing,0))*
            FTranslationMatrix(Nail+FVector(S*6*Swing,S*(Down?2:0),0)));
        if(OddsLesson)LiftControl(X+PW*.5f,BarMid,.03f);
        for(float Peg:{X+PW*.018f,X+PW*.982f})
        {
            const FVector2D Start(Peg,-SafeOrigin.Y/S-3),Stop(Peg,BarTop+10);
            Line(Start,Stop,Ink,7);
            Line(Start,Stop,C(TEXT("d79956")),5);
            Line(Start-FVector2D(1,0),Stop-FVector2D(1,0),Cream,1);
        }
        Elm(TEXT("ElmSign"),X,BarTop,PW,BarH+2);
        const float LeafSize=BadgeW*.45f;
        MenuRound(X+13,BarMid-15,BadgeW-4,30,13,C(TEXT("315539")));
        Art(TEXT("Sprig"),X+16,BarMid-LeafSize*.5f,LeafSize,LeafSize,Mint);
        ButtonText(FString::FromInt(M->GetQualityLevel()),X+16+LeafSize,BarMid-12,BadgeW-LeafSize-9,Gold,1.30f,true);
        if(M->IsGardenRace())
        {
            constexpr int Finish=ASeedSporeDefenseGameMode::RaceFinish;
            const float Start=X+BadgeW+38,End=X+PW-30;
            const float Progress=(WaveNumber-1.f)/(Finish-1.f);
            const float At=FMath::Lerp(Start,End,Progress);
            Line({Start,BarMid},{End,BarMid},C(TEXT("563523")),10);
            Line({Start,BarMid},{End,BarMid},C(TEXT("bd8950")),5);
            if(Progress>0)Line({Start,BarMid},{At,BarMid},Gold,5);
            for(int N=8;N<=Finish;N+=8)
            {
                const float Pin=FMath::Lerp(Start,End,(N-1.f)/(Finish-1.f));
                if(FMath::Abs(Pin-At)<32)continue;
                MenuRound(Pin-15,BarMid-14,30,28,12,N<WaveNumber?C(TEXT("466937")):C(TEXT("5c3728")));
                Txt(FString::FromInt(N),Pin-14,BarMid-10,28,Gold,1.f,true);
            }
            if(LocalRoom)
            {
                int Stacks[41]={};
                for(int I=1;I<=8;++I)if(LocalRoom->Live(I))
                {
                    const int N=FMath::Clamp(LocalRoom->Peers[I]->Wave,1,40);
                    const float OtherX=FMath::Lerp(Start,End,(N-1.f)/39.f);
                    const float Shift=(FMath::Abs(OtherX-At)<21?22:0)+Stacks[N]++*12;
                    const float Pin=OtherX+(OtherX>(Start+End)*.5f?-Shift:Shift);
                    MenuRound(Pin-6,BarMid-6,12,12,6,FGardenLocalRoom::Colour(I));
                }
            }
            MenuRound(At-18,BarMid-18,36,36,18,LocalRoom?FGardenLocalRoom::Colour(LocalRoom->Seat):Gold);
            MenuRound(At-16,BarMid-16,32,32,16,Ink);
            Portrait(TEXT(""),At-15,BarMid-15,30);
        }
        else for(int I=0;I<6;++I)
        {
            const float U=X+17+BadgeW+I*D;
            const float R=FMath::Min(8.f,D*.105f);
            const auto Hue=SeedTints[I];
            const FVector2D Center(U+R+3,BarMid-1);
            // Fixed faceted seed markers stay legible at every animation frame.
            const FVector2D Up(0,R+1),Side(R*.8,0);
            FCanvasTileItem White(FVector2D::ZeroVector,FVector2D(1,1),FLinearColor::White);
            for(int Sign:{-1,1})
            {
                FCanvasTriangleItem Facet((Center-Up)*S,(Center+Up)*S,(Center+Side*Sign)*S,White.Texture);
                Facet.SetColor(Sign<0?Hue:Hue*FLinearColor(.70f,.70f,.70f,1));
                Canvas->DrawItem(Facet);
            }
            ButtonText(SeedPercent(M->GetQualityLevel(),I),U+2*R+6,BarMid-11,D-2*R-9,Hue,1.13f,true);
        }
        if(OddsLesson)Canvas->Canvas->PopTransform();
        Canvas->Canvas->PopTransform();
    }
    if(!M->IsGameOver() && !M->ExhibitionWave && !M->bSchool)
    {
        // Group rapid hits in real time so 8x combat still reads as one reward at a time.
        const bool Banking=M->BankLeft>0.f;
        const float BankAge=M->BankDuration-M->BankLeft;
        const float Credit=FMath::SmoothStep(.42f,1.02f,BankAge);
        const int64 Total=FMath::RoundToInt64(M->RunDamage-M->BankedDamage*(1.-Credit));
        if(Total<DamageReadout || Total==0)
        {
            DamageBurst=DamageBucket=0;
            DamageBatchAt=DamagePulseAt=-1.;
        }
        if(Banking)DamageBucket=DamageBurst=0;
        if(!Banking && Total>DamageReadout)
        {
            if(!DamageBucket)DamageBatchAt=MotionClock;
            DamageBucket+=Total-DamageReadout;
        }
        DamageReadout=Total;
        if(DamageBucket && MotionClock-DamageBatchAt>.085 && MotionClock-DamagePulseAt>.29)
        {
            DamageBurst=DamageBucket;
            DamageBucket=0;
            DamagePulseAt=MotionClock;
        }
        const float Age=Banking?FMath::Max(0.f,BankAge-.42f):float(MotionClock-DamagePulseAt);
        const float Heat=FMath::Clamp((FMath::LogX(10.f,float(DamageBurst+1))-1.f)/3.f,0.f,1.f);
        const float Rank=FMath::Clamp((FMath::LogX(10.f,float(Total+1))-3.f)/4.f,0.f,1.f);
        const float Flash=Banking?(BankAge<.42f?0.f:1.55f*FMath::Square(1.f-FMath::Clamp(Age/.61f,0.f,1.f))):FMath::Square(1.f-FMath::Clamp(Age/.33f,0.f,1.f));
        const float Kick=PC->UsesReducedMotion()?0.f:Flash*(.65f+2.2f*Heat+1.7f*Rank);
        const float L=WaveX+Kick*FMath::Sin(89.f*Age), V=BarTop+BarH+7.f+Kick*.68f*FMath::Cos(71.f*Age);
        const auto Amber=C(TEXT("ffb334")),Sun=C(TEXT("ffe48d"));
        constexpr float DamageW=WaveW;
        if(Flash>.01f)MenuRound(L-2,V-2,DamageW+4,50,16,Amber.CopyWithNewOpacity(Flash*(.2f+.3f*Heat)));
        Textile(2,L-1,V-1,DamageW+2,BarH+3,FLinearColor(.74f+.57f*Rank+.85f*Flash,.27f+.14f*Rank+.32f*Flash,.17f,1));
        static const FString Bolt=TEXT("NeedleBolt");
        if(!Icons.Contains(Bolt))
        {
            TArray<uint8> Bytes;
            FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Data/NeedleBolt.png")));
            Icons.Add(Bolt,FImageUtils::ImportBufferAsTexture2D(Bytes));
        }
        const float BoltRadius=12.5f+2.f*Flash;
        const float Mid=V+BarH*.5f;
        if(auto* Badge=Icons[Bolt].Get()) DrawTexture(Badge,(L+27-BoltRadius)*S,(Mid-BoltRadius)*S,
            2*BoltRadius*S,2*BoltRadius*S,0,0,1,1,FLinearColor::White,BLEND_Translucent);
        Blossom(L-4,V+BarH-10,49);
        const float CounterScale=1.31f+.10f*Rank+.04f*Kick;
        ButtonText(FText::AsNumber(Total).ToString(),L+44,Mid-9*CounterScale,DamageW-54,
            FMath::Lerp(FMath::Lerp(Sun,Amber,Rank),Cream,Flash),CounterScale,true);
        if(Banking)
        {
            const float Fly=PC->ReducedMotion?1.f:FMath::SmoothStep(0.f,.42f,BankAge);
            const float Alpha=FMath::SmoothStep(0.f,.26f,M->BankLeft);
            const float X=FMath::Lerp(W*.5f,L+DamageW+94,Fly);
            const float BankY=FMath::Lerp(H*.42f,Mid,Fly)-38.f*FMath::Sin(PI*Fly);
            const float Pop=PC->ReducedMotion?0.f:FMath::Sin(PI*FMath::Clamp(Age/.32f,0.f,1.f));
            if(!PC->ReducedMotion && BankAge>=.42f && Age<.65f)
            {
                Motion(EFx::Scatter,{L+DamageW*.52f,Mid},230,Age/.65f);
                Motion(EFx::Leaves,{X,BankY},168,Age/.65f);
            }
            const auto Bonus=TEXT("+")+FText::AsNumber(FMath::RoundToInt64(M->BankedDamage)).ToString();
            const float Size=1.64f+.54f*(1-Fly)+.42f*Pop;
            ButtonText(Bonus,X-91,BankY-9*Size+3,182,Ink.CopyWithNewOpacity(Alpha),Size,true);
            ButtonText(Bonus,X-91,BankY-9*Size,182,Sun.CopyWithNewOpacity(Alpha),Size,true);
        }
        if(DamageBurst && Age<.54f)
        {
            const float Fade=1.f-FMath::SmoothStep(.19f,.54f,Age);
            const float Slide=PC->UsesReducedMotion()?0.f:8.f*FMath::SmoothStep(0.f,.54f,Age);
            const float Size=1.28f+.19f*Heat+.13f*Rank;
            const auto Gain=TEXT("+")+FText::AsNumber(DamageBurst).ToString();
            const float Span=FMath::Clamp(17.f+Gain.Len()*12.f,52.f,130.f);
            MenuRound(L+DamageW+5+Slide,Mid-18,Span,36,15,Ink.CopyWithNewOpacity(.85f*Fade));
            Txt(Gain,L+DamageW+5+Slide,Mid-9*Size,Span,FMath::Lerp(Sun,Amber,Heat).CopyWithNewOpacity(Fade),Size,true);
        }
    }
    if(M->IsGardenRace() && !M->IsGameOver() && !GuideOpen && !PC->ShopOpen && !PC->InventoryOpen && !PC->Fusing() && !UpNotice)
    {
        const float Mid=GapRight-80;
        // Keep the dynamic fraction out of the display font's word lookup.
        auto PlayersKey=[&](int Count)
        {
            Button(2980,TEXT(""),Mid-75,73,150,RaceRoster);
            ButtonText(TEXT("Players"),Mid-67,81.5f,89,RaceRoster?Cream:Gold,.99f,true);
            MenuRound(Mid+26,77,42,25,11,Ink.CopyWithNewOpacity(.76f));
            Txt(FString::Printf(TEXT("%d/%d"),Count,ASeedSporeDefenseGameMode::RaceSeats),Mid+26,80,42,Cream,.99f,true);
        };
        if(LocalRoom && LocalRoom->Seat)
        {
            int Count=1;
            for(int I=1;I<=8;++I)Count+=LocalRoom->Live(I)?1:0;
            PlayersKey(Count);
        }
        else
        {
        PlayersKey(1);
        if(RaceRoster)
        {
            Panel(Mid-165,119,330,103,false);
            Hit(-1,Mid-165,119,330,103);
            Portrait(TEXT(""),Mid-148,138,60);
            Heading(TEXT("You   /   Practice"),Mid-80,148,224,1.2f);
            Txt(FString::Printf(TEXT("Wave %d    %d lives    4x"),WaveNumber,M->GetLives()),Mid-80,177,224,Cream,1.f,true);
        }
        }
    }
    else RaceRoster=false;
    if(!Planting && !M->IsGameOver() && !M->IsGardenRace())
    {
        Button(60,FString::Printf(TEXT("Speed  %dx"),M->PlaySpeed()),W-438,19,110,M->PlaySpeed()>1);
    }
    if(!Teaching && !GuideOpen && !PC->InventoryOpen && !PC->ShopOpen &&
            (PC->IsBuilding() || PC->bRelocating) && PC->SiteErrorUntil>Now && !PC->SiteError.IsEmpty())
    {
        const float D=FMath::Min(W-120.f,510.f),X=(W-D)*.5f;
        const auto BadPoint=Screen(PC->BadSite);
        const float T=H*.5f-49.f-(FMath::Abs(BadPoint.Y-H*.5)<112. && FMath::Abs(BadPoint.X-W*.5)<D*.5+55?H*.21f:0.f);
        const float A=FMath::Clamp(float(PC->SiteErrorUntil-Now)*5.f,0.f,1.f);
        const bool Block=PC->SiteError.Contains(TEXT("path"));
        Textile(-1,X,T,D,98,FLinearColor(1,.79f,.72f,A));
        ButtonText(Block?TEXT("Path blocked!"):PC->bRelocating?TEXT("Can't move here"):TEXT("Can't plant here"),X+14,T+13,D-28,Gold.CopyWithNewOpacity(A),1.48f,true);
        Txt(Block?FString(TEXT("Leave a gap so bugs can reach every hut.")):PC->SiteError,
            X+16,T+56,D-32,Cream.CopyWithNewOpacity(A),1.19f,true);
    }
    if(CoachAction!=31)Button(31,TEXT("Field guide"),W-316,19,182);
    Button(3000,TEXT("Menu"),W-124,19,108);
    if(PC->ShopOpen && !GuideOpen && !M->IsGameOver())
    {
        auto DrawOddsPanel=[&](){
#include "SeedSporeShop.inl"
        };
        DrawOddsPanel();
        return;
    }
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
        if(Kind==TEXT("SCae")) TraitTags.Add(FString::Printf(TEXT("Nearby allies attack %.0f%% faster"),100*Num(TEXT("Oae2"))));
        if(Kind==TEXT("ACac") && Num(TEXT("Cac1"))>0) TraitTags.Add(FString::Printf(TEXT("Nearby allies deal %.0f%% more damage"),100*Num(TEXT("Cac1"))));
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
    const bool DraftVisible=Planting && M->Draft.Num()>0;
    struct FSeedGoal { FString Product; TArray<FString> Missing, Parts; int32 Recipe; int32 CostScore=0; };
    TArray<FSeedGoal> Goals;
    bool StarterRecipes=false;
    const auto PinBlue=C(TEXT("50caff")),RecipeGreen=C(TEXT("83f9a1"));
    TMap<FString,FString> Finishers;
    TMap<FString,FString> Wanted;
    TSet<FString> FinalPins;
    TArray<FSeedGoal,TInlineAllocator<4>> PinRows;
    if(PC->InventoryOpen || DraftVisible || !PC->PinnedRecipes.IsEmpty())
    {
        TArray<FString> Owned;
        for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
            if(!M->Draft.Contains(*It)) Owned.Add(It->GetTowerId());
        auto* GoalData=M->GetReferenceData();
        TArray<FSeedGoal> Starters;
        for(int J=0;GoalData && J<GoalData->GetRecipeCount();++J)
        {
            const auto* Entry=GoalData->GetRecipeRecord(J);
            if(!PC->InventoryOpen && !DraftVisible && !PC->PinnedRecipes.Contains(J))continue;
            if(Entry->GetStringField(TEXT("category"))!=TEXT("Special gem")) continue;
            TArray<FString> Parts;
            Entry->TryGetStringArrayField(TEXT("required"),Parts);
            auto Remaining=Owned;
            FSeedGoal Goal{Entry->GetStringField(TEXT("id")),{},Parts,J};
            for(const auto& Part:Parts)
                if(!Remaining.RemoveSingle(Part)) Goal.Missing.Add(Part);
            if(PC->PinnedRecipes.Contains(J))
            {
                if(Goal.Missing.IsEmpty())
                {
                    PC->PinnedRecipes.RemoveSingle(J);
                    CompletedGoal=Goal.Product;
                    GoalReadyAt=MotionClock;
                    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("RecipeBud"));
                }
                else
                {
                    PinRows.Add(Goal);
                    for(const auto& Part:Goal.Missing)
                    {
                        if(!Wanted.Contains(Part) || Goal.Missing.Num()==1)Wanted.Add(Part,Goal.Product);
                        if(Goal.Missing.Num()==1)FinalPins.Add(Part);
                    }
                }
            }
            if(Goal.Missing.Num()==Parts.Num() && !(PC->InventoryOpen?PC->PinsAtOpen:PC->PinnedRecipes).Contains(J))
            {
                // A first-round special leaves nothing to match. Offer real, unowned recipes.
                if(PC->InventoryOpen && Parts.Num()>0 && (Goals.IsEmpty() || Owned.IsEmpty()))
                    Starters.Add(MoveTemp(Goal));
                continue;
            }
            if(!PC->InventoryOpen && Goal.Missing.IsEmpty()) continue;
            if(Goal.Missing.Num()==1) Finishers.Add(Goal.Missing[0],Goal.Product);
            Goals.Add(MoveTemp(Goal));
        }
        if((Goals.IsEmpty() || Owned.IsEmpty()) && !Starters.IsEmpty())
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
            Starters.SetNum(FMath::Clamp(PC->MaxPins-Goals.Num(),0,Starters.Num()));
            Goals.Append(MoveTemp(Starters));
            StarterRecipes=true;
        }
        const FString Focus=PC->InventoryOpen && PC->GardenInspect && Selected?Selected->GetTowerId():FString();
        Goals.StableSort([&](const FSeedGoal& A,const FSeedGoal& B)
        {
            if(M->bSchool && !PC->SchoolGarden && (A.Product==TEXT("h01A"))!=(B.Product==TEXT("h01A")))
                return A.Product==TEXT("h01A");
            if(!Focus.IsEmpty() && A.Parts.Contains(Focus)!=B.Parts.Contains(Focus))return A.Parts.Contains(Focus);
            if(A.Missing.IsEmpty()!=B.Missing.IsEmpty())return A.Missing.IsEmpty();
            const int PinA=PC->PinsAtOpen.Find(A.Recipe),PinB=PC->PinsAtOpen.Find(B.Recipe);
            if(PinA!=PinB)return PinB==INDEX_NONE || (PinA!=INDEX_NONE && PinA<PinB);
            return A.Missing.Num()<B.Missing.Num();
        });
    }
    // Only the two garden controls reserve input. The pin strip passes through.
    const float GardenWidth=175.f,GardenHeight=67.f;
    const float GardenX=Mobile?Left+9.f:FMath::Max(9.f,Left-22.f),GardenY=H-GardenHeight-14;
    const float ShopY=GardenY-GardenHeight-10,LifeY=ShopY-57;
    const float CardShift=FMath::Max(0.f,GardenX+GardenWidth+12-Left-166);
    auto GardenControls=[&](bool Foreground)
    {
        if(GuideOpen || M->IsGameOver())return;
        if((CoachAction==64)==Foreground)
        {
            const float BX=GardenX,BY=GardenY;
            const bool Hot=Hit(64,BX,BY,GardenWidth,GardenHeight);

            if(!PC->InventoryOpen && !PC->ShopOpen && !PC->bRelocating && !PC->Fusing() && !PinRows.IsEmpty())
            {
                // Pass taps through to the board. Garden handles pinning and unpinning.
                PinRows.Sort([&](const FSeedGoal& A,const FSeedGoal& B){
                    return PC->PinnedRecipes.Find(A.Recipe)<PC->PinnedRecipes.Find(B.Recipe);
                });
                const float RowStep=FMath::Min(51.f,(LifeY-114.f)/PinRows.Num());
                for(int Index=0;Index<PinRows.Num();++Index)
                {
                    const auto& Pin=PinRows[Index];
                    const int N=Pin.Parts.Num();
                    const float Gap=16,ArrowGap=23;
                    const float D=FMath::Min(RowStep-6,(GardenWidth+28-Gap*(N-1)-ArrowGap)/(N+1));
                    const float Span=(N+1)*D+(N-1)*Gap+ArrowGap;
                    float L=GardenX+FMath::Max(0.f,(GardenWidth-Span)*.5f);
                    const float Mid=LifeY-5-(PinRows.Num()-Index-.5f)*RowStep;
                    MenuRound(L-5,Mid-D*.5f-3,Span+10,D+6,(D+6)*.5f,Ink.CopyWithNewOpacity(.84f));
                    auto Missing=Pin.Missing;
                    for(int K=0;K<=N;++K)
                    {
                        const auto& Id=K==N?Pin.Product:Pin.Parts[K];
                        const bool Need=K!=N && Missing.RemoveSingle(Id)>0;
                        const float T=Mid-D*.5f;
                        if(K==N)GroveTrim(ETrim::Rim,L-1,T-1,D+2,D+2,PinBlue);
                        SeedTile(Id,L+1,T+1,D-2,Need,false,K!=N);
                        if(K<N)
                        {
                            const float R=D*.196f;
                            const FVector2D Mark(L+D*.86f,T+D*.82f);
                            MenuRound(Mark.X-R-1,Mark.Y-R-1,2*R+2,2*R+2,R+1,Ink);
                            MenuRound(Mark.X-R,Mark.Y-R,2*R,2*R,R,Need?C(TEXT("ed3544")):Mint);
                            if(Need)Line(Mark-FVector2D(.58*R,0),Mark+FVector2D(.58*R,0),FLinearColor::White,2.4f);
                            else
                            {
                                Line(Mark+FVector2D(-.6*R,0),Mark+FVector2D(-.14*R,.43*R),Ink,2.2f);
                                Line(Mark+FVector2D(-.14*R,.43*R),Mark+FVector2D(.59*R,-.45*R),Ink,2.2f);
                            }
                        }
                        L+=D;
                        if(K==N-1)Art(TEXT("Arrow"),L+1,Mid-10.5f,21,21,Gold);
                        else if(K<N-1)
                        {
                            const FVector2D Center(L+Gap*.5f,Mid);
                            for(auto Axis:{FVector2D(5,0),FVector2D(0,5)})
                                Line(Center-Axis,Center+Axis,Ink,4);
                            for(auto Axis:{FVector2D(5,0),FVector2D(0,5)})
                                Line(Center-Axis,Center+Axis,Cream,2.6f);
                        }
                        L+=Gap+(K==N-1?ArrowGap-Gap:0.f);
                    }
                }
            }
            if(LessonTarget==64)LiftControl(BX+GardenWidth*.5f,BY+GardenHeight*.5f,.047f);
            LeafKey(0,BX,BY,GardenWidth,GardenHeight,Hot||PC->InventoryOpen);
            ButtonText(PC->InventoryOpen?TEXT("Close"):TEXT("Garden"),BX+10,BY+GardenHeight*.5f-(Mobile?13:11),GardenWidth-20,Cream,Mobile?1.38f:1.13f,true);
            if(!PC->InventoryOpen)
            {
                MenuRound(BX+GardenWidth*.5f-28,BY+GardenHeight-14,56,14,7,Ink);
                for(int I=0;I<PC->MaxPins;++I)
                {
                    const float DotX=BX+GardenWidth*.5f+(I-(PC->MaxPins-1)*.5f)*16.f;
                    const float DotY=BY+GardenHeight-7.f;
                    MenuRound(DotX-5,DotY-5,10,10,5,Ink);
                    MenuRound(DotX-4,DotY-4,8,8,4,I<PC->PinnedRecipes.Num()?PinBlue:FLinearColor::White);
                }
            }
            if(LessonTarget==64)Canvas->Canvas->PopTransform();
        }

        if(!Foreground && !PC->InventoryOpen && !PC->bRelocating)
        {
            const bool Max=M->GetQualityLevel()>=8;
            const int Cost=M->GetQualityUpgradeCost();
            const bool Ready=!Max && M->GetGold()>=Cost;
            const bool Over=Hit(Max?78:Ready?2:-1,GardenX,ShopY,GardenWidth,GardenHeight);
            const double Age=FPlatformTime::Seconds()-PC->OddsChangedAt;
            const bool Bounce=Age>=0 && Age<.36;
            if(Bounce)
            {
                const double Phase=Age/.36;
                const double ScaleFX=PC->ReducedMotion?1.:1.-.092*FMath::Sin(Phase*3.5*PI)*FMath::Square(1.-Phase)+.08*FMath::Sin(Phase*PI);
                const FVector Pivot((GardenX+GardenWidth*.5)*S,(ShopY+GardenHeight*.5)*S,0);
                Canvas->Canvas->PushRelativeTransform(FScaleMatrix(FVector(ScaleFX,ScaleFX,1))*FTranslationMatrix(Pivot*(1.-ScaleFX)));
            }
            else if(Ready)LiftControl(GardenX+GardenWidth*.5f,ShopY+GardenHeight*.5f,.038f);
            LeafKey(Max?5:Ready?3:7,GardenX,ShopY,GardenWidth,GardenHeight,(Max || Ready) && Over,1.f,
                Bounce?FLinearColor(1.65f,1.65f,1.16f):Ready?FLinearColor(1.f+.13f*LessonPulse,1.f+.1f*LessonPulse,1.f):FLinearColor::White);
            ButtonText(Max?TEXT("Seed boost"):TEXT("Upgrade"),GardenX+10,ShopY+(Max?23:10),GardenWidth-20,Ready?Ink:Cream,Max?1.2f:1.26f,true);
            if(!Max)ButtonText(FString::Printf(TEXT("%dG"),Cost),GardenX+10,ShopY+34,GardenWidth-20,Ready?Ink:Dim,1.05f,true);
            if(Ready || Bounce)Canvas->Canvas->PopTransform();
            if(Age>=0 && Age<.56 && !PC->ReducedMotion)
            {
                const float Phase=Age/.56f;
                for(int J=0;J<5;++J)
                {
                    const float U=GardenX+12+(GardenWidth-24)*J*.25f+6*FMath::Sin(J*4.f+Phase*5);
                    Art(J%2?TEXT("Sprig"):TEXT("Sparkle"),U-9,ShopY+19-Phase*(40+9*(J%3)),18,18,Gold.CopyWithNewOpacity(FMath::Sin(Phase*PI)));
                }
            }
            const bool CanHeal=M->GetGold()>=10 && M->GetLives()<50;
            const bool Life=Hit(CanHeal?25:-1,GardenX,LifeY,GardenWidth,49);
            LeafKey(CanHeal?0:7,GardenX,LifeY,GardenWidth,49,CanHeal && Life);
            ButtonText(TEXT("Buy life"),GardenX+11,LifeY+15,97,CanHeal?Cream:Dim,1.04f,true);
            Txt(M->GetLives()>=50?TEXT("Max"):TEXT("10g"),GardenX+110,LifeY+13,51,CanHeal?Gold:Dim,1.14f,true);
            if(UpNotice && !OddsLesson)
            {
                const int Level=M->GetQualityLevel();
                const float Alpha=PC->ReducedMotion?1.f:1.f-FMath::SmoothStep(2.25f,2.73f,float(Age));
                TArray<int,TInlineAllocator<6>> Changed;
                for(int J=0;J<6;++J)
                    if(SeedPercent(Level-1,J)!=SeedPercent(Level,J))Changed.Add(J);
                const float PanelWidth=FMath::Min(GapRight-GapLeft-12.f,FMath::Max(428.f,44.f+150.f*Changed.Num()));
                const float T=float(Age), Spring=PC->ReducedMotion?0.f:FMath::Exp(-6.f*T);
                const float L=(GapLeft+GapRight-PanelWidth)*.5f+7*Spring*FMath::Sin(44*T);
                const float Top=BarTop+BarH+8+5*Spring*FMath::Cos(32*T);
                const auto Thread=Gold.CopyWithNewOpacity(Alpha);
                MenuRound(L,Top+6,PanelWidth,174,18,Ink.CopyWithNewOpacity(.5f*Alpha));
                MenuRound(L+3,Top+3,PanelWidth-6,168,16,C(TEXT("0D2824")).CopyWithNewOpacity(Alpha));
                Textile(-1,L,Top,PanelWidth,174,FLinearColor(1,1,1,Alpha));
                for(float X:{L+23,L+PanelWidth-55})
                    Art(TEXT("Sprig"),X,Top+14,32,32,Mint.CopyWithNewOpacity(Alpha));
                ButtonText(FString::Printf(TEXT("Garden level %d!"),Level),L+60,Top+13,PanelWidth-120,Thread,1.58f,true);
                const float Column=(PanelWidth-32)/FMath::Max(1,Changed.Num());
                for(int K=0;K<Changed.Num();++K)
                {
                    const int J=Changed[K];
                    const auto Hue=SeedTints[J].CopyWithNewOpacity(Alpha);
                    const float U=L+16+K*Column;
                    if(K)MenuRound(U-1,Top+66,2,77,1,Gold.CopyWithNewOpacity(.28f*Alpha));
                    ButtonText(SeedSporeGrades::Labels[J],U+5,Top+59,Column-10,Hue,1.12f,true);
                    ButtonText(SeedPercent(Level,J),U,Top+85,Column,Hue,1.84f,true);
                    Txt(FString(TEXT("was "))+SeedPercent(Level-1,J),U,Top+130,Column,Cream.CopyWithNewOpacity(.84f*Alpha),1.08f,true);
                }
            }
        }
    };
    GardenControls(false);
    if(!CompletedGoal.IsEmpty() && !GuideOpen && !PC->InventoryOpen && !PC->ShopOpen && !Teaching)
    {
        const float Age=float(MotionClock-GoalReadyAt);
        if(Age>=0 && Age<2.f)
        {
            const float Lift=PC->ReducedMotion?0:12*(1-FMath::SmoothStep(0.f,.18f,Age));
            const float T=LifeY-88+Lift;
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
        LeafKey(Name==TEXT("Cancel")?8:Bright?2:6,X,T,84,54,Hot);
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
    if(M->IsGameOver() && !(Cut==EStage::Inspect && PC->InventoryOpen))return;
    else if(M->IsGameOver()){Buttons.Reset();}
    else if(Enemy)
    {
        if(!Mobile) Action(5,TEXT("Keeper"),0,0);
        Action(31,TEXT("Guide"),1,0);
    }
    else if(Stone)
    {
        Action(61,TEXT("Remove"),0,0,true);
        if(!UseBar) Action(5,TEXT("Keeper"),0,1);
    }
    else if(Mobile && !Selected)
    {
        if(Planting && M->GetRollsLeft()) Action(1,PC->IsBuilding()?TEXT("Cancel"):TEXT("Plant"),0,0,true);
    }
    else if(!Selected && PC->MineOpen && M->InBuildPhase())
    {
        Action(26,TEXT("Back"),0,1);
        Action(27,TEXT("Previous"),0,0);
        Action(28,TEXT("Next"),1,0);
        Action(29,FString::Printf(TEXT("Boost  %dg"),M->ChancePrice()),2,0,true);
    }
    else if(!Selected)
    {
        if(M->InBuildPhase() && M->GetRollsLeft())
        {
            Action(1,PC->IsBuilding()?TEXT("Cancel"):TEXT("Plant"),0,0,true);
        }
        if(!Planting){ if(!Mobile) Action(5,TEXT("Find keeper"),0,1);Action(31,TEXT("Guide"),2,1); }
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
                {
                    const FString RecipeIdFX=Book->GetRecipeRecord(PC->ViewedRecipe)->GetStringField(TEXT("id"));
                    PhoneActions.Add({9,RecipeIdFX.StartsWith(TEXT("n00"))?TEXT("Spore"):TEXT("Special combine"),RecipeIdFX,true});
                }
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
    }
    if(PC->bTouchMode && PC->SwapOpen) Action(67,TEXT("Cancel"),2,0,true);
    if(!CoachChoice || CoachDecision)
    {
#include "SeedSporePhoneActions.inl"
    }
    const float Welcome=float(FPlatformTime::Seconds()-PC->PlantPromptAt);
    // Put the flowering strands in the side gutters, outside every hit target.
    auto ResultPanel=[&](float X,float Top,float Width,float Height,bool Upgrade)
    {
        const float Wave=PC->UsesReducedMotion()?0.f:FMath::Sin(MotionClock*1.63);
        FrameVines(X);
        const auto Accent=Upgrade?C(TEXT("ffd068")):C(TEXT("cb9cff"));
        MenuRound(X-4,Top-4,Width+8,Height+8,20,Accent.CopyWithNewOpacity(.17f+.045f*Wave));
        Panel(X,Top,Width,Height,false);
        Rect(X+38,Top+81,Width-76,1,Accent.CopyWithNewOpacity(.29f));
    };
    auto BloomPortrait=[&](const FString& Id,float L,float Top,float D,bool Upgrade)
    {
        const float Sway=PC->UsesReducedMotion()?0.f:FMath::Sin(MotionClock*2.08);
        const auto Tint=Upgrade?C(TEXT("ffd068")):C(TEXT("d3acff"));
        MenuRound(L-3,Top-3,D+6,D+6,D*.5f+3,Tint.CopyWithNewOpacity(.28f+.08f*Sway));
        GroveTrim(ETrim::Inset,L,Top,D,D);
        Portrait(Id,L+8,Top+4+3*Sway,D-16);
        GroveTrim(ETrim::Wreath,L,Top+3,D,D);
    };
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
            ResultPanel(X,T,550,436,false);
            ButtonText(TEXT("Combine"),X+22,T+17,506,C(TEXT("e0bcff")),1.22f,true);
            Txt(M->GetTowerDisplayName(Product),X+20,T+46,510,Gold,1.85f,true);
            BloomPortrait(Product,X+204,T+91,142,false);
            ASeedSporeDefenseGameMode::FWeapon ResultWeapon{};
            ASeedSporeTower::FStats ResultStats{};
            M->ReadWeapon(Product,ResultWeapon);
            if(ResultWeapon.Enabled)AttackBadge(ResultWeapon.Type,X+372,T+151,94);
            const auto Traits=EffectLines(Describe(Product,ResultWeapon,ResultStats),44);
            const float LineH=FMath::Min(23.f,60.f/FMath::Max(1,Traits.Num()));
            for(int I=0;I<Traits.Num();++I)
                Txt(Traits[I],X+22,T+262+(I-.5f*Traits.Num())*LineH,506,Cream,LineH*.051f,true);
            for(int I=0;I<Used.Num();++I)
            {
                const float U=X+275-Used.Num()*74*.5f+I*74;
                SeedTile(Used[I]->GetTowerId(),U+9,T+293,52);
                if(I)Txt(TEXT("+"),U-10,T+307,20,Gold,1.18f,true);
            }
            for(int I=0;I<2;++I)
            {
                const float U=X+35+I*248;
                const bool Hot=Hit(I?184:185,U,T+353,232,64);
                LeafKey(I?5:8,U,T+353,232,64,Hot);
                if(M->bSchool && I)GuideArrow({U+244,T+385},{-1,0});
                ButtonText(I?TEXT("Confirm"):TEXT("Cancel"),U+12,T+371,208,I?Gold:Cream,1.48f,true);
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
            LiftControl(W-225,36,.09f);
            Button(31,TEXT("Field guide"),W-316,19,182,true);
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
        Textile(-1,X+2,Baseline+2,708,102,FLinearColor::White.CopyWithNewOpacity(Opacity));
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
        Textile(-1,L+2,Top+2,402,133);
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
            Textile(-1,L+2,Top+2,370,111);
            Icon(Buff->Source,L+9,Top+20,72);
            Txt(Buff->Label+TEXT("  ")+Buff->Value,L+91,Top+12,272,Buff->Tint,1.18f);
            Txt(Buff->Source->GetBotanicalDisplayName(),L+91,Top+43,272,Cream,1.05f);
            FString Detail=BuffOpen==2040?FString::Printf(TEXT("Level %d    %d XP"),Selected->PlantLevel(),Selected->GetKills()):
                BuffOpen==2043?FString::Printf(TEXT("+100%% attack speed for %.1fs"),Stats.HasteLeft):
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
        Textile(-1,L+2,Top+2,436,Height-4);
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
    if(MenuGuide)DrawFront();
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

    if(Section==3 && FocusEntry==INDEX_NONE)
        FocusEntry=FMath::Max(0,Catalog[3].IndexOfByKey(TEXT("n000")));
    Buttons.Reset();
    float GX=W*.5f-494,GY=H*.5f-296;
    Hit(-1,0,0,W,H);
    Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,ShadeWidth,ShadeHeight,FLinearColor(.003f,.012f,.017f,.8f));
    Panel(GX,GY,988,592);
    if(MenuGuide)Button(3017,TEXT("Tutorial"),GX+24,GY+21,168);
    Heading(MenuGuide?TEXT("Help"):TEXT("Field guide"),GX+359,GY+39,270,1.64f);
    if(!Section)
    {
        // Warm the illustrations while the first guide page is open.
        for(const TCHAR* Key:{TEXT("h002"),TEXT("h001"),TEXT("h003"),TEXT("h005"),TEXT("h000"),TEXT("h009"),TEXT("h00X"),TEXT("h00O"),TEXT("h03R"),TEXT("h015"),TEXT("h02K")})
            if(!Icons.Contains(FString(TEXT("Crown"))+Key))Portrait(Key,-300,-300,1);
    }
    Button(196,TEXT("Damage chart"),GX+645,GY+22,185,Section==4);
    Button(31,TEXT("Close"),GX+841,GY+22,118);
    ON_SCOPE_EXIT
    {
        if(GuideTour>0)
        {
            // Retain only the actual highlighted control. The portrait shortcuts
            // share IDs with the six bottom keys, so exclude the right pane.
            const int Target=GuideTour==1?33:GuideTour==2?54:31;
            Buttons.RemoveAll([&](const auto& B){
                return B.Value!=-1 && (B.Value!=Target ||
                    (Target==54 && B.Key.GetCenter().X>SafeOrigin.X+(GX+640)*S));
            });
            if(GuideTour==1)
            {
                Spotlight(GX+251,GY+108,74,24,false,.58f,13.f);
                GuideArrow({GX+251,GY+147},{0,-1});
                Textile(-1,GX+155,GY+238,678,114);
                Txt(TEXT("How to Play is your refresher"),GX+169,GY+255,650,Gold,1.5f,true);
                Txt(TEXT("Come back here for help with mazes and recipes. Tap Seeds above."),GX+169,GY+305,650,Cream,1.16f,true);
            }
            else
            {
                const bool Compared=GuideTour==3;
                const float V=GY+233;
                if(!Compared)Spotlight(GX+526,GY+480,99,26,false,.42f,14.f);
                Textile(-1,GX+25,V,604,137);
                Txt(Compared?TEXT("Now you're looking at Rare seeds!"):TEXT("Compare the same seed at different tiers"),GX+38,V+16,578,Gold,1.36f,true);
                Txt(Compared?TEXT("Check the damage and range on the right."):TEXT("The buttons below change the whole seed list."),GX+38,V+59,578,Cream,1.15f,true);
                Txt(Compared?TEXT("Tap Close to return to your garden."):TEXT("Tap Rare below to see how the stats change."),GX+38,V+93,578,Mint,1.15f,true);
                if(Compared)GuideArrow({GX+963,GY+44},{-1,0});
                else GuideArrow({GX+526,GY+457},{0,1});
            }
        }
    };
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
        Txt(TEXT("100% is full damage before armour. Read across your plant's row."),L,Top+370,925,Cream,1.12f,true);
        Txt(TEXT("Green deals extra damage"),L+95,Top+396,355,Mint,1.04f,true);
        Txt(TEXT("Red deals less damage"),L+475,Top+396,355,C(TEXT("ffb29c")),1.04f,true);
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
    else Txt(Section==3?TEXT("Select a spore to see its recipe"):TEXT("Select a plant to inspect it"),GX+88,GY+537,470,Dim,1,true);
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
    Textile(-1,X,T,319,490);
    FString CardName=M->GetTowerDisplayName(Id);
    if(Section==1)CardName.RemoveFromEnd(TEXT(" Seed"));
    Txt(CardName,X+27,T+20,265,Gold,1.29f,true);
    FString Latin;
    Data->TryGetTowerScientificName(Id,Latin);
    Txt(Section==3?TEXT("Ground cover    Enemies walk over it"):Latin,X+22,T+46,275,Dim,.91f,true);
    const float Offset=Section==2?64.f:32.f;
    const float SizeFX=141-Offset;
    Portrait(Id,X+(319-SizeFX)*.5f,T+59,SizeFX);
    const float CardBottom=T+490;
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
        Txt(GuideEffects[I],X+16,T+268+I*19,287,Mint,.95f,true);
    T+=FMath::Max(0,GuideEffects.Num()*19-32);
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
            const bool Stack=Section==2 && T+535<=CardBottom;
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
        const int PerPage=Recipe?1:FMath::Clamp(int((CardBottom-T-368)/58),1,3);
        const int PageCount=FMath::Max(1,(Links.Num()+PerPage-1)/PerPage);
        LinkPage%=PageCount;
        const float Top=Recipe?FMath::Min(CardBottom-74,T+475):T+318;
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
        if(PageCount>1)Button(183,TEXT("More"),Recipe?X+241:X+112,Recipe?Top+10:CardBottom-52,Recipe?65:95);
    }
}
