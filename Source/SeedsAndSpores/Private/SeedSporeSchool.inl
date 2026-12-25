// Derive the active instruction from real completed actions. No timers advance a lesson.
namespace GroveLesson
{
    enum { Tile=2700, Hedge, Finish=2703, Explain, Stats, Recenter, Odds, Route, MoveTip, ShopRecap=2714, SporeBuild, SporePath, StatBack=2730, StatFirst };
    constexpr int Slots[]={3,1,4,0,0};
    FVector Site(const ASeedSporeDefenseGameMode* Game,int Round,int Index)
    {
        // Leave a corridor east of hut one, then fold it back west and east.
        // Wave four replants the final hedge from wave one.
        static const FIntPoint Plan[][5]={
            {{-2,1},{-1,2},{1,1},{0,2},{1,2}},
            {{-3,2},{0,4},{3,3},{2,4},{-4,3}},
            {{-5,4},{3,0},{3,1},{3,2},{1,4}},
            {{1,2},{3,-1},{-2,5},{-5,5},{-2,4}},
            {{-1,6},{3,-2},{-3,6},{-2,3},{-2,6}}
        };
        const auto Tile=Plan[Round][Index];
        return SeedSporeBoard::Snap(Game->GetActiveRoute()[1]+FVector(Tile.X,Tile.Y,0)*SeedSporeBoard::Cell);
    }
}

ASeedSporeDefenseController::FLesson ASeedSporeDefenseController::NextLesson(ASeedSporeDefenseGameMode* Game) const
{
    using namespace GroveLesson;
    const int Round=Game->GetCurrentWave();
    if(Game->IsGameOver())return {Finish,TEXT("Let's give it another go!"),TEXT("Tap Tutorial in the main menu to try a fresh maze.")};
    if(Round==5 && Game->ExhibitionWave)return {Finish,TEXT(""),TEXT("")};
    if(!Game->InBuildPhase())
    {
        if(Round>=1 && !SchoolSpeed && Game->IntroLeft<=0 && Game->GetActiveCreepCount()>0 &&
            CameraHintFade>=CameraHintSeconds)
            return {60,TEXT("Want to speed things up?"),TEXT("Tap Speed to switch between 1x, 2x, 4x and 8x.")};
        return {0,TEXT(""),TEXT("")};
    }
    if(Fusing())return {0,TEXT(""),TEXT("")};
    if(Round==5 && !SchoolRecapDone)
    {
        if(!ShopOpen)return {75,TEXT("Five waves down!"),TEXT("Tap Shop to see what you can do with all that gold.")};
        return {SchoolBoostSeen?76:int(ShopRecap),TEXT(""),TEXT("")};
    }
    if(Round>=5)return {Finish,TEXT("You did it, Gardener!"),TEXT("Ready for your own maze? Try Single Player!")};
    if(!SawCavern)return {2720,TEXT("Who's peeking out of the cave?"),TEXT("Tap the bug to meet our first visitors. Easy means they're weak.")};
    if(Round==1 && !SchoolShop)
    {
        if(!ShopOpen && (Game->GetQualityLevel()>0 || Game->GetGold()>=Game->GetQualityUpgradeCost()))
            return {75,TEXT("Great job! We earned some gold."),TEXT("Each bug you beat gives you gold. Tap Shop to spend some!")};
        if(ShopOpen)return {!Game->GetQualityLevel()?2:SchoolOddsSeen?76:int(Odds),TEXT(""),TEXT("")};
    }
    if(Round==1 && Game->WaveReady && !SchoolGarden)
    {
        if(!InventoryOpen)return {64,TEXT("Our seeds go together!"),TEXT("Tap Garden to see what Bluebell and Sunflower can grow into.")};
        return {GoalPage!=80?80:TrackedRecipe<0?187:64,TEXT(""),TEXT("")};
    }
    if(Round==2 && Game->WaveReady && !SchoolGuide)
    {
        if(ReturnTime>=0)return {0,TEXT(""),TEXT("")};
        if(!SchoolSporePage)return {SporeBuild,TEXT("You grew Snap Pea! Now meet Fire Coral."),TEXT("Basic spores only use seeds from a single roll.")};
        if(SchoolSporePage==1)return {SporePath,TEXT("Watch the bug walk right over it!"),TEXT("Spores don't block bugs. Many have a short range.")};
        return {31,TEXT("Want to find more recipes?"),TEXT("Tap Field Guide to see Fire Coral's recipe in the Spores tab.")};
    }
    if(RockOrder.IsValid())return {0,TEXT("Out it comes!"),TEXT("Now we can plant here again.")};
    if(Round==3 && Game->GetRollsLeft()==5)
    {
        const auto Tip=Site(Game,0,4);
        for(const auto& R:Game->Rocks)if(R.IsValid() && FVector::Dist2D(R->GetActorLocation(),Tip)<20)
        {
            if(SelectedRock==R)return {61,TEXT("That's the one!"),TEXT("Tap Remove so we can plant here again.")};
            return {Hedge,TEXT("Let's make a little room."),TEXT("Tap the glowing hedge next to Bluebell."),Tip};
        }
    }
    if(Game->WaveReady)
    {
        if(Round==0 && Game->CoachPlant.IsValid())
        {
            if(!SchoolCardDone)return {Stats,TEXT(""),TEXT("")};
            if(!SchoolMoveSeen)return {MoveTip,TEXT("Want a better spot?"),TEXT("You can move a plant for 15 gold. Let's leave Bluebell here for now.")};
        }
        if(Round==3 && Game->CoachPlant.IsValid() && !Game->CoachPlant->IsHybrid())
        {
            if(SchoolExplained!=Round)return {Explain,TEXT("You found the last seed!"),TEXT("Edelweiss, Bluebell and Sunflower make Silver Ragwort!")};
            return {9,TEXT("Let's grow Silver Ragwort!"),TEXT("Tap Combine, then Confirm. Watch all three seeds come together!")};
        }
        if(SchoolRouteSeen!=Round)
        {
            static const TCHAR* const Watch[]={
                TEXT("See how the arrows go around your hedges?\nThe longer the path, the more shots Bluebell gets!"),
                TEXT("There's our gap below the hut! Watch the bugs squeeze through."),
                TEXT("Look! The bugs have to pass our plants twice now."),
                TEXT("Every fourth wave brings flying bugs! They fly over your maze.\nWatch the blue arrows. They follow the cobblestone paths."),
                TEXT("See that zigzag? You've built a maze that gives our plants more shots!")};
            return {Route,Round==3?TEXT("Follow the blue arrows!"):TEXT("Follow the white arrows"),Watch[Round]};
        }
        static const TCHAR* const Ready[]={TEXT("Ready for your first wave?"),TEXT("Nice work on the maze!"),
            TEXT("Let's see Snap Pea in action!"),TEXT("Here come the moths!"),TEXT("One last wave. You've got this!")};
        return {96,Ready[Round],Round==3?TEXT("Tap Start Wave and watch Silver Ragwort take aim."):
            TEXT("Tap Start Wave and watch which way the bugs go.")};
    }
    if(Game->GetRollsLeft()>0)
    {
        static const TCHAR* const Tips[]={
            TEXT("Tap Plant, then follow the gold squares."),
            TEXT("Tap Plant and watch the arrows find a way through the gap."),
            TEXT("Tap Plant. We'll send the bugs past our plants twice."),
            TEXT("Tap Plant. We'll start on the square you just cleared."),
            TEXT("Tap Plant. Let's leave a gap on the other side to make a zigzag.")};
        if(!bBuilding)
        {
            static const TCHAR* const Starts[]={TEXT("Let's plant our first seeds!"),TEXT("Let's grow our maze!"),
                TEXT("Let's block that shortcut!"),TEXT("We've got room to plant!"),TEXT("One last roll!")};
            return {1,Starts[Round],Tips[Round]};
        }
        if(!Orders.IsEmpty())return {0,TEXT(""),TEXT("")};
        const int Index=5-Game->GetRollsLeft();
        return {Tile,FString::Printf(TEXT("Tap the gold square    %d of 5"),Index+1),TEXT(""),Site(Game,Round,Index)};
    }
    const int Slot=Slots[Round];
    if(!Game->Draft.IsValidIndex(Slot) || !Game->Draft[Slot].IsValid())return {0,TEXT(""),TEXT("")};
    if(SchoolPick!=Round || SelectedWorldTower!=Game->Draft[Slot])
    {
        if(Round==3)return {10+Slot,TEXT("We found our pinned seed!"),
            TEXT("The blue glow marks a seed we pinned. Tap Edelweiss!")};
        if(Round==0)return {10+Slot,TEXT("Meet Bluebell!"),TEXT("Tap the blue seed on the right.")};
        if(Round==2)return {10+Slot,TEXT("A Special recipe!"),TEXT("Purple borders mean you rolled a whole recipe. Tap Oak!")};
        if(Round==4)return {10+Slot,TEXT("Two Poppies!"),TEXT("Tap the glowing Poppy. Can you spot its twin?")};
        return {10+Slot,TEXT("Let's try Sunflower!"),TEXT("Tap Sunflower on the right. It can hit two bugs at once!")};
    }
    if(SchoolExplained!=Round)
    {
        if(Round==4)return {Explain,TEXT("Matching seeds grow stronger!"),TEXT("Use the same seed at the same rarity in one roll.")};
        if(Round==2)return {Explain,TEXT("Nice roll!"),TEXT("Sometimes all the seeds you need can turn up together.")};
    }
    if(Round==2)return {9,TEXT("Let's grow Snap Pea!"),TEXT("Tap Special Combine. Watch those little peas pop!")};
    if(Round==4)return {7,TEXT("Ready for a stronger Poppy?"),TEXT("Tap Combine. Your two Common Poppies make one Uncommon Poppy!")};
    if(Round==3)return {6,TEXT("Let's keep this one!"),TEXT("Tap Keep to save Edelweiss for Silver Ragwort.")};
    return {6,Round?TEXT("Keep Sunflower"):TEXT("This one's a keeper!"),Round?TEXT("Tap Keep. This Sunflower goes with the Bluebell we saved!"):TEXT("Tap Keep to add Bluebell to your garden.")};
}

bool ASeedSporeDefenseController::HandleLesson(ASeedSporeDefenseGameMode* Game,int32 Key)
{
    using namespace GroveLesson;
    if(auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD());Panel && Panel->GuideOpen)return false;
    if(PendingRecipe!=INDEX_NONE)return Key!=184 && Key!=185;
    if(Key==Recenter){LessonManual=false;CancelCameraEase();return true;}
    if(Fusing())return true;
    if(Key==60){if(CameraHintFade>=CameraHintSeconds)SchoolSpeed=true;return false;}
    if(Key==36 || Key==2720)return false;
    const auto Step=NextLesson(Game);
    if(Step.Key==Stats)
    {
        if(SchoolCardAge<1.f || SchoolClosing)return true;
        if(Key==StatBack)SchoolStatPage=FMath::Max(0,SchoolStatPage-1);
        else if(Key>=StatFirst && Key<StatFirst+StatPages)SchoolStatPage=Key-StatFirst;
        else if(Key==Stats)
        {
            if(SchoolStatPage==StatPages-1)SchoolClosing=true;
            else ++SchoolStatPage;
        }
        else return true;
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("Tap"));
        return true;
    }
    if(Key<=0 || Key!=Step.Key)return true;
    if(Key==SporeBuild || Key==SporePath)
    {
        ++SchoolSporePage;
        if(Key==SporePath)CloseLessonPreview();
        else {LessonAge=0.f;LessonFrame=-1.f;}
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("Tap"));
        return true;
    }
    if(Key==MoveTip)
    {
        SchoolMoveSeen=true;
        SelectedWorldTower.Reset();TouchDetails.Reset();
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("Tap"));
        return true;
    }
    if(Key==ShopRecap){SchoolBoostSeen=true;return true;}
    if(Key==76 && Game->GetCurrentWave()==5 && ShopOpen)
    {
        SchoolRecapDone=true;
        return false;
    }
    if(Key==Odds){SchoolOddsSeen=true;return true;}
    if(Key==Route){SchoolRouteSeen=Game->GetCurrentWave();LessonManual=false;return true;}
    if(Key==64 && InventoryOpen)SchoolGarden=true;
    if(Key==76 && Game->GetQualityLevel()>0)SchoolShop=true;
    if(Key==31)SchoolGuide=true;
    if(Key==Explain)
    {
        if(Game->GetCurrentWave()==4)CloseLessonPreview();
        SchoolExplained=Game->GetCurrentWave();
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("Tap"));
        return true;
    }
    if(Key==Finish)
    {
        UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/Maps/SeedSporeArena")));
        return true;
    }
    if(Key==Tile){MarkSite(Step.Point);return true;}
    if(Key==10 && Game->GetCurrentWave()==4)LessonManual=false;
    if(Key>=10 && Key<=14){SchoolPick=Game->GetCurrentWave();RecipePage=0;}
    if(Key==96){SelectedWorldTower.Reset();TouchDetails.Reset();SelectedRock.Reset();}
    if(Key==9)
    {
        const FString Target=Game->GetCurrentWave()==2?TEXT("h03X"):TEXT("h01A");
        for(int Index:Game->MatchingRecipes(SelectedWorldTower.Get()))
            if(Game->GetReferenceData()->GetRecipeRecord(Index)->GetStringField(TEXT("id"))==Target)
            {ViewedRecipe=Index;return false;}
        return true;
    }
    if(Key==1 || Key==Hedge)
    {
        SelectedWorldTower.Reset();SelectedRock.Reset();TouchDetails.Reset();SelectedEnemy.Reset();
        if(Key==1)bBuilding=true;
        if(Key==Hedge)
            for(const auto& R:Game->Rocks)if(R.IsValid() && FVector::Dist2D(R->GetActorLocation(),Step.Point)<20)SelectedRock=R;
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(Key==1?TEXT("Tap"):TEXT("Choose"));
        return true;
    }
    return false;
}

#include "SeedSporeFusion.inl"
#include "SeedSporePoppyPreview.inl"
#include "SeedSporeSporePreview.inl"

// The camera and the on-screen bug share one distance along the actual path.
double ASeedSporeDefenseController::RouteCursor() const
{
    const double Span=PreviewedRound>=2?20.:16.;
    return ReducedMotion?8.:FMath::Fmod(FMath::Max(0.,RouteAge-.55)*3.25,Span);
}

void ASeedSporeDefenseController::FrameLesson(ASeedSporeDefenseGameMode* Game,ASeedSporeDefensePawn* Camera,float Dt)
{
    if(Front!=EFront::Playing || Game->IsGameOver() || (Game->GetCurrentWave()>=5 && Game->InBuildPhase()))return;
    // FrameWaveStart owns the one-off combat move. Never fight manual pan or zoom.
    if(!Game->InBuildPhase())return;
    const int Row=FMath::Clamp(Game->GetCurrentWave(),0,4);
    const int Step=NextLesson(Game).Key;
    if(Step==GroveLesson::SporeBuild || Step==GroveLesson::SporePath)
    {
        ShowSpores(Game,Camera,Dt);
        return;
    }
    if(Row==4 && Step==GroveLesson::Explain)
    {
        ShowPoppies(Game,Camera,Dt);
        return;
    }
    const bool ShowingRoute=Step==GroveLesson::Route;
    if(ShowingRoute)
    {
        if(PreviewedRound!=Row)
        {
            PreviewedRound=Row;RouteAge=0.f;LessonManual=false;
        }
        RouteAge+=Dt;
    }
    if(LessonManual || bGesture)return;
    const bool Overview=Step==96 || ShowingRoute;
    const bool Clearing=Row==3 && (Step==GroveLesson::Hedge || SelectedRock.IsValid() || RockOrder.IsValid());
    const double CenterY=Clearing?2.:Row==0?1.:Row==1?2.:Row==4?2.:2.5;
    const double CenterX=Row==4?0.:-1.35;
    const double Unit=SeedSporeBoard::Cell;
    FVector Goal=Game->GetActiveRoute()[1]+FVector(CenterX,CenterY,0)*Unit;
    // Keep the full route visible during the demonstration. Planting uses the
    // closer gameplay scale and follows distant targets only when necessary.
    float Width=SeedSporeBoard::FramingUnit*(Row==0?13.f:Row>=3?21.f:16.f);
    if(Overview)
    {
        // Follow the first pass, then hold the whole maze in view, including on Next.
        const auto& Trail=Game->AirWave()?Game->GetActiveRoute():Game->Ground;
        const bool LongTurn=Row==2 || Row==4;
        const float PullBack=ReducedMotion || !ShowingRoute?1.f:
            FMath::SmoothStep(LongTurn?4.55f:3.2f,LongTurn?6.25f:4.95f,RouteAge);
        Goal=Game->GetActiveRoute()[1]+FVector(-.6,Row==4?2.45:1.95,0)*Unit;
        Width=Unit*FMath::Lerp(LongTurn?17.f:15.f,LongTurn?26.f:23.f,PullBack);
        if(PullBack<1.f)
        {
            double Remaining=RouteCursor()*Unit;
            for(int I=1;I<Trail.Num();++I)
            {
                const double Len=FVector::Dist2D(Trail[I-1],Trail[I]);
                if(Len>0. && Remaining<=Len)
                {
                    const auto At=FMath::Lerp(Trail[I-1],Trail[I],Remaining/Len);
                    const FVector Follow(At.X+Unit,At.Y+Unit,Goal.Z);
                    Goal=FMath::Lerp(Follow,Goal,double(PullBack));
                    break;
                }
                Remaining-=Len;
            }
        }
    }
    // The last Oak is the actual Snap Pea destination. Leave space above it for the wordmark.
    if(Row==2 && !Overview && !Game->WaveReady && Game->Draft.IsValidIndex(GroveLesson::Slots[2]))
    {
        if(auto* Oak=Game->Draft[GroveLesson::Slots[2]].Get())
        {
            Width=float(Unit*15.6);
            Goal=Oak->GetActorLocation()-FVector(0,Unit*.92,0);
        }
    }
    // Keep both Poppies in the clear space between the prompt and action dock.
    if(Row==4 && (Step==10 || Step==7) && Game->Draft.IsValidIndex(2) &&
        Game->Draft[0].IsValid() && Game->Draft[2].IsValid())
    {
        Width=float(Unit*(Step==7?10.25:13.5));
        Goal=(Game->Draft[0]->GetActorLocation()+Game->Draft[2]->GetActorLocation())*.5;
        Goal.Y-=.043*Width;
    }
    if(bBuilding && Game->GetRollsLeft()>0)
    {
        const auto Target=GroveLesson::Site(Game,Row,5-Game->GetRollsLeft());
        Goal.X=FMath::Clamp(Goal.X,Target.X-.25*Width,Target.X+.25*Width);
        Goal.Y=FMath::Clamp(Goal.Y,Target.Y-.145*Width,Target.Y+.065*Width);
    }
    if(!SawCavern)
    {
        Goal=TourReturn;
        Width=TourWidth;
    }
    const float Blend=ReducedMotion?1.f:1.f-FMath::Exp(-(ShowingRoute?3.f:Overview?1.65f:Step==7?3.6f:8.f)*Dt);
    const auto Pos=Camera->GetFocus();
    if(FVector::Dist2D(Pos,Goal)>.5 || FMath::Abs(Camera->GetViewWidth()-Width)>.5)
    {
        Camera->Zoom(FMath::Lerp(Camera->GetViewWidth(),Width,Blend)/Camera->GetViewWidth());
        Camera->LookAtPoint(FMath::Lerp(Pos,Goal,double(Blend)));
    }
}
