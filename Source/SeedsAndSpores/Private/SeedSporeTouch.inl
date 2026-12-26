#include "InputKeyEventArgs.h"

// Normal gameplay bindings stay disabled until the intro is dismissed.
bool ASeedSporeDefenseController::InputKey(const FInputKeyEventArgs& Params)
{
    if(Scene!=EScene::None && !Params.Key.IsTouch() && Params.Key!=EKeys::LeftMouseButton &&
       Params.Key!=EKeys::Escape && Params.Key!=EKeys::Android_Back &&
       !(Scene==EScene::Results && Params.Key==EKeys::Enter) &&
       !(Scene==EScene::Inspect && (Params.Key==EKeys::MouseScrollUp || Params.Key==EKeys::MouseScrollDown ||
          Params.Key==EKeys::RightMouseButton || Params.Key==EKeys::W || Params.Key==EKeys::A ||
          Params.Key==EKeys::S || Params.Key==EKeys::D || Params.Key==EKeys::Up || Params.Key==EKeys::Down ||
          Params.Key==EKeys::Left || Params.Key==EKeys::Right)) && Params.Event!=IE_Released)return true;
    if(Front==EFront::Playing && TourTime<0)
    {
        const auto* Game=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
        const auto* RoomHUD=Cast<ASeedSporeDefenseHUD>(GetHUD());
        if((Fusing() || (Game && Game->bSchool) || (RoomHUD && RoomHUD->Visiting)) && Params.Event!=IE_Released && !Params.Key.IsTouch() && Params.Key!=EKeys::LeftMouseButton &&
            Params.Key!=EKeys::MouseScrollUp && Params.Key!=EKeys::MouseScrollDown &&
            Params.Key!=EKeys::W && Params.Key!=EKeys::S && Params.Key!=EKeys::A && Params.Key!=EKeys::D &&
            Params.Key!=EKeys::Up && Params.Key!=EKeys::Down && Params.Key!=EKeys::Left && Params.Key!=EKeys::Right &&
            Params.Key!=EKeys::Escape && Params.Key!=EKeys::Android_Back)return true;
    }
    if(TourTime>=0 && !bTouchMode && Params.Key==EKeys::LeftMouseButton && Params.Event==IE_Pressed)
    {
        FVector2D At;
        if(auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD());Panel && PointerAt(At))
            ClickCommand(Panel->CommandAt(At),At);
        return true;
    }
    const auto* BookHUD=Cast<ASeedSporeDefenseHUD>(GetHUD());
    const bool WavesOpen=BookHUD && BookHUD->WaveBook;
    if(WavesOpen && (Params.Key==EKeys::MouseScrollUp || Params.Key==EKeys::MouseScrollDown))
    {
        if(Params.Event==IE_Pressed)RecipeOffset=FMath::Clamp(RecipeOffset+(Params.Key==EKeys::MouseScrollUp?-67.f:67.f),0.f,RecipeLimit);
        return true;
    }
    if(!bTouchMode && Params.Key==EKeys::LeftMouseButton)
    {
        FVector2D At;
        if(Params.Event==IE_Pressed && (InventoryOpen || WavesOpen) && RecipeLimit>0 && PointerAt(At) && RecipeWindow.IsInside(At))
        {
            RecipeMouse=true;
            TouchStart=At;
            DragOrigin=RecipeOffset;
            bGesture=false;
            return true;
        }
        if(RecipeMouse && Params.Event==IE_Released)
        {
            RecipeMouse=false;
            if((InventoryOpen || WavesOpen) && !bGesture && PointerAt(At) && (At-TouchStart).Size()<7*RecipeScale)
                if(auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD()))
                {
                    const int Key=Panel->CommandAt(TouchStart);
                    if((Key>=80 && Key<=95) || (WavesOpen && Key>=190 && Key<=195))ClickCommand(Key,TouchStart);
                }
            bGesture=false;
            return true;
        }
    }
    return Super::InputKey(Params);
}

// Android converts window coordinates to render pixels before passing them to Slate.
// The SurfaceView can start inside that window, particularly beside a cutout.
namespace GardenSurface
{
    inline FVector2D Local(FVector2D At,FVector2D View,FVector2D Reference,FVector2D Origin,FVector2D Size)
    {
        if(Size.X<=0 || Size.Y<=0 || View.X<2 || View.Y<2 || Reference.X<2 || Reference.Y<2) return At;
        return ((At*Reference/(View-FVector2D(1,1)))-Origin)*View/Size;
    }
#if PLATFORM_ANDROID
    static FCriticalSection Guard;
    static FVector2D Origin(0,0),Size(0,0);
#endif
}

#if PLATFORM_ANDROID
JNI_METHOD void Java_com_epicgames_unreal_GameActivity_nativeGardenSurface(JNIEnv*,jclass,jint X,jint Y,jint W,jint H)
{
    FScopeLock Lock(&GardenSurface::Guard);
    GardenSurface::Origin=FVector2D(X,Y);
    GardenSurface::Size=FVector2D(W,H);
}
#endif

// Handle viewport input in arrival order, including drags that start and end in a single frame.
bool ASeedSporeDefenseController::InputTouch(FTouchId Id,ETouchType::Type Type,const FVector2D& At,float Force,uint64 Stamp)
{
    if(!bTouchMode) return Super::InputTouch(Id,Type,At,Force,Stamp);
    FVector2D LocalAt=At;
#if PLATFORM_ANDROID
    int32 W=0,H=0,SurfaceW=0,SurfaceH=0;
    GetViewportSize(W,H);
    FAndroidWindow::CalculateSurfaceSize(SurfaceW,SurfaceH);
    {
        FScopeLock Lock(&GardenSurface::Guard);
        if(GardenSurface::Size.X>GardenSurface::Size.Y && W>H)
            LocalAt=GardenSurface::Local(At,FVector2D(W,H),FVector2D(SurfaceW,SurfaceH),GardenSurface::Origin,GardenSurface::Size);
    }
#endif
    const FVector P(LocalAt,Force);
    if(Type==ETouchType::Began) TouchStartAt(Id.GetIndex(),P);
    else if(Type==ETouchType::Ended) TouchEndAt(Id.GetIndex(),P);
    else TouchSlide(Id.GetIndex(),P);
    return true;
}

void ASeedSporeDefenseController::OrderRock(FVector Site)
{
    auto* Rules=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if(!Rules) return;
    ResetPlan();
    for(auto Rock:Rules->Rocks)
        if(Rock.IsValid() && SeedSporeBoard::Snap(Rock->GetActorLocation())==SeedSporeBoard::Snap(Site))
        {
            TrimTime=0;RockOrder=Rock;
            SelectedRock.Reset();
            bRemove=false;
            return;
        }
    Feedback=TEXT("Tap a maze hedge.");
    FeedbackUntil=GetWorld()->GetTimeSeconds()+1.2;
}

void ASeedSporeDefenseController::ResetPlan()
{
    if(PlotDuration>0.f && Orders.Num())CancelCameraEase();
    if(bTouchMode && (Orders.Num() || RockOrder.IsValid()))
    {
        if(auto* Keeper=Cast<ASeedSporeDefensePawn>(GetPawn())) Keeper->StopPlanting();
        Orders.Reset();
        RockOrder.Reset();TrimTime=0;
    }
    PlantTime=0;
    SiteErrorUntil=0;
}

void ASeedSporeDefenseController::MarkSite(FVector Site)
{
    auto* Rules=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if(!Rules || !bBuilding) return;
    const bool Cancel=Orders.Contains(Site);
    ResetPlan();
    if(Cancel) return;
    if(!Rules->CanPlaceTower(FString(),Site,SiteError))
    {
        BadSite=Site;
        SiteErrorUntil=GetWorld()->GetTimeSeconds()+1.8;
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("BlockedPlot"));
        return;
    }
    // Approach a free edge so the keeper does not cover the new seed or its neighbours.
    auto* Keeper=Cast<ASeedSporeDefensePawn>(GetPawn());
    if(!Keeper) return;
    const FVector Here=Keeper->GetActorLocation();
    const FBox Bounds=Rules->GardenBounds.ExpandBy(-82);
    // Leave the next guided leaf clear of the keeper, including the hat
    // which projects toward the rear of the board.
    const int Round=Rules->GetCurrentWave(),NextIndex=6-Rules->GetRollsLeft();
    const bool ShowNext=Rules->bSchool && Round>=0 && Round<6 && NextIndex>0 && NextIndex<5;
    const FVector NextSite=ShowNext?GroveLesson::Site(Rules,Round,NextIndex):FVector::ZeroVector;
    double Best=TNumericLimits<double>::Max();
    for(int I=0;I<8;++I)
    {
        const double Angle=I*PI/4;
        const FVector Candidate=Bounds.GetClosestPointTo(Site+FVector(FMath::Cos(Angle),FMath::Sin(Angle),0)*(SeedSporeBoard::BuilderWidth*.77));
        if(FVector::Dist2D(Site,Candidate)<185*SeedSporeBoard::BoardGrowth) continue;
        double Cost=FVector::Dist2D(Candidate,Here)+FMath::Abs(Candidate.Y-Site.Y)*.22;
        for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
            if(FVector::Dist2D(Candidate,It->GetActorLocation())<190*SeedSporeBoard::BoardGrowth) Cost+=1500;
        for(auto R:Rules->Rocks)
            if(R.IsValid() && FVector::Dist2D(Candidate,R->GetActorLocation())<185*SeedSporeBoard::BoardGrowth) Cost+=1000;
        for(int Hut=1;Hut<Rules->GetActiveRoute().Num();++Hut)
        {
            const FVector Delta=Candidate-Rules->GetActiveRoute()[Hut];
            if(FMath::Max(FMath::Abs(Delta.X),FMath::Abs(Delta.Y))<1.21*SeedSporeBoard::Cell)Cost+=5000;
        }
        const FVector Gap=(Candidate-NextSite)/SeedSporeBoard::Cell;
        if(ShowNext && FMath::Abs(Gap.X)<.95 && Gap.Y>-.73 && Gap.Y<1.55)Cost+=6200;
        if(Cost<Best){PlantStand=Candidate;Best=Cost;}
    }
    if(Best==TNumericLimits<double>::Max()) PlantStand=Bounds.GetClosestPointTo(Site);
    PlantStand=PlantStand.GetClampedToMaxSize2D(SeedSporeBoard::PlayRadius);
    Orders.Add(Site);
    FramePlanting(&Site);
    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->GardenSound(TEXT("Tap"));
}

// Defer the action until release so dragging a planted row never spends a roll.
bool ASeedSporeDefenseController::PointerAt(FVector2D& Position) const
{
    if (!bTouchMode) return GetMousePosition(Position.X,Position.Y);
    if (!bContact[0] || bGesture) return false;
    Position=Fingers[0];
    return true;
}

void ASeedSporeDefenseController::TouchStartAt(ETouchIndex::Type Finger,FVector Position)
{
    const int32 I=static_cast<int32>(Finger);
    if(!bTouchMode || I<0 || I>1) return;
    bSteer=false;
    Fingers[I]=FVector2D(Position);
    bContact[I]=true;
    TwistSlack=0.;
    if(I==0)
    {
        TouchStart=Fingers[0];
        DragOrigin=RecipeOffset;
        const auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD());
        TouchCommand=Panel?Panel->CommandAt(TouchStart):-1;
        FlashUntil=0;
        bGesture=bContact[1];
    }
    else bGesture=true;
}

void ASeedSporeDefenseController::TouchSlide(ETouchIndex::Type Finger,FVector Position)
{
    const int32 I=static_cast<int32>(Finger);
    if(!bTouchMode || I<0 || I>1 || !bContact[I]) return;
    const FVector2D Previous=Fingers[I];
    const FVector2D Next(Position);
    Fingers[I]=Next;
    if(TourTime>=0 || Fusing() || (Scene!=EScene::None && Scene!=EScene::Inspect))return;
    if (!bContact[0] || Previous==Next) return;
    auto* Keeper=Cast<ASeedSporeDefensePawn>(GetPawn());
    const auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD());
    if((InventoryOpen || (Panel && Panel->WaveBook)) && !bContact[1] && RecipeWindow.IsInside(TouchStart) && RecipeLimit>0)
    {
        const double Drag=(TouchStart.Y-Next.Y)/RecipeScale;
        if(bGesture || FMath::Abs(Drag)>7)
        {
            bGesture=true;
            RecipeOffset=FMath::Clamp(DragOrigin+float(Drag),0.f,RecipeLimit);
        }
        return;
    }
    if(!Keeper || !Panel || Panel->GuideOpen || InventoryOpen || ShopOpen) return;
    int32 Width=0,Height=0;
    GetViewportSize(Width,Height);
    const double Slop=FMath::Max(9.,Height*(TouchCommand>0?.055:.025));
    if(!bGesture && FVector2D::Distance(Next,TouchStart)<Slop) return;
    // Camera gestures never change queued planting orders.
    bGesture=true;

    if(Front!=EFront::Playing)return;
    const auto* Game=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if(Game && Game->ExhibitionWave)
    {
        if(TourTime>=0)return;
        // Drag to explore the finale without changing its wide framing.
        FVector From,To;
        if(!bContact[1] && TouchCommand<=0 && ScreenGround(Previous,From) && ScreenGround(Next,To))
        {
            Keeper->LookAtPoint(Keeper->GetFocus()+(From-To));
            WatchingManually=true;
        }
        return;
    }
    const bool Guided=Game && Game->bSchool;
    const bool SiteTap=Guided && TouchCommand>=2700 && TouchCommand<=2702;
    if(TouchCommand>0 && !SiteTap && !(Guided && bContact[1]))return;
    CancelCameraEase();
    const float OldWidth=Keeper->GetViewWidth();
    const FVector OldFocus=Keeper->GetFocus();
    const FVector2D Other=Fingers[1-I];
    const double OldYaw=Keeper->OrbitYaw;
    if(bContact[1])
    {
        const auto A=Previous-Other,B=Next-Other;
        if(FMath::Min(A.Size(),B.Size())>Slop*2)
        {
            const double Delta=FMath::RadiansToDegrees(FMath::Atan2(A.X*B.Y-A.Y*B.X,A.X*B.X+A.Y*B.Y));
            // Absorb incidental twist on a straight pinch, with no snap on crossing the threshold.
            const double Pending=TwistSlack+Delta;
            TwistSlack=FMath::Clamp(Pending,-3.,3.);
            Keeper->TwistZoom((Previous+Other)*.5,(Next+Other)*.5,FVector2D(Width,Height),Pending-TwistSlack,A.Size()/B.Size());
        }
        else TwistSlack=0.;
    }
    else
    {
        FVector Start,End;
        if(ScreenGround(Previous,Start) && ScreenGround(Next,End))
            Keeper->LookAtPoint(Keeper->GetFocus()+Start-End);
    }
    if(Guided && (OldYaw!=Keeper->OrbitYaw || OldWidth!=Keeper->GetViewWidth() || !OldFocus.Equals(Keeper->GetFocus())))
        ManualCameraMoved();
}

void ASeedSporeDefenseController::TouchEndAt(ETouchIndex::Type Finger,FVector Position)
{
    const int32 I=static_cast<int32>(Finger);
    if(!bTouchMode || I<0 || I>1 || !bContact[I]) return;
    TouchSlide(Finger,Position);
    if(I==0 && !bGesture)
    {
        const auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD());
        if(Panel && TouchCommand>0 && ((Front==EFront::Playing && TourTime<0) || Panel->CommandAt(Fingers[0])==TouchCommand))
        {
            FlashCommand=TouchCommand; FlashUntil=FPlatformTime::Seconds()+.19;
            ClickCommand(TouchCommand,TouchStart);
        }
        else if(TourTime<0 && Panel && TouchCommand==0 && !Panel->GuideOpen)
        {
            Fingers[0]=TouchStart;
            PlaceSelectedTower();
        }
    }
    bSteer=false;
    bContact[I]=false;
    if(!bContact[0] && !bContact[1]) bGesture=false;
}

void ASeedSporeDefenseController::TouchCancel()
{
    bGesture=bContact[0] || bContact[1];
    if(auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD());Panel && Panel->GuideOpen)
    {
        ClickCommand(31,FVector2D::ZeroVector);
        return;
    }
    if(ShopOpen){ShopOpen=false;return;}
    if(InventoryOpen){InventoryOpen=false;return;}
    ResetPlan();
    bTargeting=bRelocating=bRemove=bBuilding=SwapOpen=MineOpen=bSteer=false;
    SelectedRock.Reset();
    SelectedEnemy.Reset();
    SelectedWorldTower.Reset();
}
