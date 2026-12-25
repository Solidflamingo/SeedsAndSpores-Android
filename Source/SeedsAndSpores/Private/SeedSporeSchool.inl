// Derive the active instruction from real completed actions. No timers advance a lesson.
namespace GroveLesson
{
    enum { Tile=2700, Hedge, Inspect, Finish, Explain, Stats, Recenter, Odds, Route };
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
            {{-1,6},{-3,6},{3,-2},{-2,3},{-2,6}}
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
    if(!Game->InBuildPhase())
    {
        if(Round==1 && !SchoolSpeed && Game->IntroLeft<=0 && Game->GetActiveCreepCount()>0 &&
            (CameraHintFade>=.52f || (CameraHintFade<0.f && CameraHintAge>=5.f)))
            return {60,TEXT("Want to speed things up?"),TEXT("Tap Speed to switch between 1x, 2x, 4x and 8x.")};
        return {0,TEXT(""),TEXT("")};
    }
    if(Fusing())return {0,TEXT(""),TEXT("")};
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
        return {31,TEXT("Want a few more tricks?"),TEXT("Tap Field Guide for maze ideas and recipes whenever you need help.")};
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
        if(Round==0 && SchoolInspect!=Round && Game->CoachPlant.IsValid())
            return {Inspect,TEXT("Meet your Bluebell!"),TEXT("Tap it on the grass to see what it can do."),Game->CoachPlant->GetActorLocation()};
        if(Round==0 && SchoolExplained==0)
            return {Stats,TEXT("Here's how to read this card."),TEXT("Damage is how hard Bluebell hits. Range is how far it shoots.")};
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
                TEXT("Moths fly right over our hedges. Good thing we can hit flying bugs!"),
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
            TEXT("Tap Plant. Each round, we plant 5 seeds. That's one roll."),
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
            TEXT("Tap Edelweiss on the right. See the green Pinned label?")};
        static const TCHAR* const PickTips[]={
            TEXT("Tap Bluebell on the right to see how it slows bugs."),
            TEXT("Tap Sunflower on the right. It can hit two bugs at once!"),
            TEXT("Tap Watermoss on the right. We've got a surprise!"),
            TEXT(""),TEXT("Tap the Poppy on the right. Can you spot its twin?")};
        return {10+Slot,TEXT("Let's try ")+Game->Draft[Slot]->GetBotanicalDisplayName(),PickTips[Round]};
    }
    if(SchoolExplained!=Round)
    {
        if(Round==0)return {Explain,TEXT("Which seed should we keep?"),TEXT("Let's keep Bluebell. The other four will grow into hedges.")};
        if(Round==2)return {Explain,TEXT("We got a whole recipe in one roll!"),TEXT("Sometimes all three seeds we need turn up together.")};
        if(Round==4)return {Explain,TEXT("We got two Poppies!"),TEXT("Let's combine these two Common seeds into one stronger Uncommon Poppy.")};
    }
    if(Round==2)return {9,TEXT("Let's grow Snap Pea!"),TEXT("Tap Special Combine. Watch those little peas pop!")};
    if(Round==4)return {7,TEXT("Ready for a stronger Poppy?"),TEXT("Tap Combine 2 Poppies. The new one will grow right here.")};
    if(Round==3)return {6,TEXT("Let's keep this one!"),TEXT("Tap Keep to save Edelweiss for Silver Ragwort.")};
    return {6,Round?TEXT("Keep Sunflower"):TEXT("Keep Bluebell"),Round?TEXT("Tap Keep. This Sunflower goes with the Bluebell we saved!"):TEXT("Tap Keep. Bluebell will shoot when bugs get close.")};
}

bool ASeedSporeDefenseController::HandleLesson(ASeedSporeDefenseGameMode* Game,int32 Key)
{
    using namespace GroveLesson;
    if(auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD());Panel && Panel->GuideOpen)return false;
    if(PendingRecipe!=INDEX_NONE)return Key!=184 && Key!=185;
    if(Key==Recenter){LessonManual=false;CancelCameraEase();return true;}
    if(Fusing())return true;
    if(Key==60){SchoolSpeed=true;return false;}
    if(Key==36 || Key==2720)return false;
    const auto Step=NextLesson(Game);
    if(Key<=0 || Key!=Step.Key)return true;
    if(Key==Odds){SchoolOddsSeen=true;return true;}
    if(Key==Route){SchoolRouteSeen=Game->GetCurrentWave();return true;}
    if(Key==64 && InventoryOpen)SchoolGarden=true;
    if(Key==76 && Game->GetQualityLevel()>0)SchoolShop=true;
    if(Key==31)SchoolGuide=true;
    if(Key==Stats){SchoolExplained=-1;return true;}
    if(Key==Explain)
    {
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
    if(Key==1 || Key==Hedge || Key==Inspect)
    {
        SelectedWorldTower.Reset();SelectedRock.Reset();TouchDetails.Reset();SelectedEnemy.Reset();
        if(Key==1)bBuilding=true;
        if(Key==Hedge)
            for(const auto& R:Game->Rocks)if(R.IsValid() && FVector::Dist2D(R->GetActorLocation(),Step.Point)<20)SelectedRock=R;
        if(Key==Inspect){SchoolInspect=Game->GetCurrentWave();SelectedWorldTower=Game->CoachPlant;FocusSeed();RecipePage=0;}
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(Key==1?TEXT("Tap"):TEXT("Choose"));
        return true;
    }
    return false;
}

#include "SeedSporeFusion.inl"

void ASeedSporeDefenseController::FrameLesson(ASeedSporeDefenseGameMode* Game,ASeedSporeDefensePawn* Camera,float Dt)
{
    if(Front!=EFront::Playing || LessonManual || bGesture || Game->IsGameOver() || (Game->GetCurrentWave()>=5 && Game->InBuildPhase()))return;
    const bool Build=Game->InBuildPhase();
    const int Row=FMath::Clamp(Game->GetCurrentWave()-(Build?0:1),0,4);
    const int Step=Build?NextLesson(Game).Key:0;
    const bool ShowingRoute=Step==GroveLesson::Route;
    const bool Overview=!Build || Step==96 || ShowingRoute;
    const bool Clearing=Row==3 && (Step==GroveLesson::Hedge || SelectedRock.IsValid() || RockOrder.IsValid());
    const double CenterY=ShowingRoute?(Row==4?2.4:1.95):Overview?1.35+Row*.5:(Clearing?2.:Row==0?1.:Row==1?2.:Row==4?2.:2.5);
    const double CenterX=Overview?.12:(Row==4?0.:-1.35);
    const double Unit=SeedSporeBoard::Cell;
    FVector Goal=Game->GetActiveRoute()[1]+FVector(CenterX,CenterY,0)*Unit;
    // Keep the full route visible during the demonstration. Planting uses the
    // closer gameplay scale and follows distant targets only when necessary.
    float Width=ShowingRoute?Unit*(Row==4?26.f:22.f):
        SeedSporeBoard::FramingUnit*(Overview?18.f:Row==0?13.f:Row>=3?21.f:16.f);
    if(Build && bBuilding && Game->GetRollsLeft()>0)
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
    const float Blend=ReducedMotion?1.f:1.f-FMath::Exp(-8.f*Dt);
    const auto Pos=Camera->GetFocus();
    if(FVector::Dist2D(Pos,Goal)>.5 || FMath::Abs(Camera->GetViewWidth()-Width)>.5)
    {
        Camera->Zoom(FMath::Lerp(Camera->GetViewWidth(),Width,Blend)/Camera->GetViewWidth());
        Camera->LookAtPoint(FMath::Lerp(Pos,Goal,double(Blend)));
    }
}
