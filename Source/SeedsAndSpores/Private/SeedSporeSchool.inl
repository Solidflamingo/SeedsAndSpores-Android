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
    if(Game->IsGameOver())return {Finish,TEXT("Try another maze"),TEXT("Choose Tutorial in the main menu to try again.")};
    if(!Game->InBuildPhase())
    {
        if(Round==1 && !SchoolSpeed && Game->IntroLeft<=0 && Game->GetActiveCreepCount()>0)
            return {60,TEXT("Want faster waves?"),TEXT("Tap Speed to go faster. Tap again to cycle back to normal.")};
        return {0,TEXT(""),TEXT("")};
    }
    if(Fusing())return {0,TEXT(""),TEXT("")};
    if(Round>=5)return {Finish,TEXT("You defended the grove!"),TEXT("Try Single Player with fresh seeds. The Field guide is there if you need it.")};
    if(!SawCavern)return {2720,TEXT("Which bugs are coming?"),TEXT("Tap the bug at the cave. Easy means the bugs are weak.")};
    if(Round==1 && !SchoolShop)
    {
        if(!ShopOpen && (Game->GetQualityLevel()>0 || Game->GetGold()>=Game->GetQualityUpgradeCost()))
            return {75,TEXT("Defeating bugs earns gold!"),TEXT("Tap Shop for stronger seeds and new plant combinations.")};
        if(ShopOpen)return {!Game->GetQualityLevel()?2:SchoolOddsSeen?76:int(Odds),TEXT(""),TEXT("")};
    }
    if(Round==1 && Game->WaveReady && !SchoolGarden)
    {
        if(!InventoryOpen)return {64,TEXT("Find a plant you can grow"),TEXT("Tap Garden to see what your two saved seeds can make.")};
        return {GoalPage!=80?80:TrackedRecipe<0?187:64,TEXT(""),TEXT("")};
    }
    if(Round==2 && Game->WaveReady && !SchoolGuide)
        return {31,TEXT("Need a reminder?"),TEXT("Open the Field guide for maze examples and plant recipes.")};
    if(RockOrder.IsValid())return {0,TEXT("Clearing the hedge"),TEXT("We can plant on this square again.")};
    if(Round==3 && Game->GetRollsLeft()==5)
    {
        const auto Tip=Site(Game,0,4);
        for(const auto& R:Game->Rocks)if(R.IsValid() && FVector::Dist2D(R->GetActorLocation(),Tip)<20)
        {
            if(SelectedRock==R)return {61,TEXT("Remove this hedge"),TEXT("Tap Remove to free this square for planting.")};
            return {Hedge,TEXT("Make room for a seed"),TEXT("Tap the lit hedge beside Bluebell."),Tip};
        }
    }
    if(Game->WaveReady)
    {
        if((Round==0 || Round==3) && SchoolInspect!=Round && Game->CoachPlant.IsValid())
            return {Inspect,Round==0?TEXT("Tap your new seed"):TEXT("Tap your kept seed"),
                Round==0?TEXT("Tap Bluebell. This is the seed you kept."):TEXT("Tap Edelweiss. It can now join two seeds you kept earlier."),Game->CoachPlant->GetActorLocation()};
        if(Round==0 && SchoolExplained==0)
            return {Stats,TEXT("Tap your seed card"),TEXT("Damage is how hard it hits. Range is how far it shoots.")};
        if(Round==3 && Game->CoachPlant.IsValid() && !Game->CoachPlant->IsHybrid())
        {
            if(SchoolExplained!=Round)return {Explain,TEXT("You found the last seed!"),TEXT("Your saved seeds can now grow into Silver Ragwort!")};
            return {9,TEXT("Let's grow Silver Ragwort!"),TEXT("Tap Combine, then Confirm to bring your three seeds together.")};
        }
        if(SchoolRouteSeen!=Round)
        {
            static const TCHAR* const Watch[]={
                TEXT("Your plants and hedges change the bugs' path.\nMake it longer to give your plants more time to attack!"),
                TEXT("See the gap below the hut? Bugs squeeze through it."),
                TEXT("Bugs double back between your plants. More time to shoot!"),
                TEXT("Moths fly straight over hedges. Plants that hit air can stop them."),
                TEXT("Right, left, then right again. The longer they stay, the more shots you get.")};
            return {Route,Round==3?TEXT("Blue arrows show the flight path"):TEXT("Follow the white arrows"),Watch[Round]};
        }
        return {96,Round==4?TEXT("Start the last wave"):TEXT("Tap Start wave"),
            Round==3?TEXT("Watch your plants shoot the flying moths."):TEXT("Watch the bugs follow the arrows.")};
    }
    if(Game->GetRollsLeft()>0)
    {
        static const TCHAR* const Tips[]={
            TEXT("Every round starts with a roll. You plant 5 seeds, one at a time."),
            TEXT("Leave a gap for bugs. Watch the arrows move as you plant."),
            TEXT("Close the shortcut on the right to send bugs back past your seeds."),
            TEXT("Plant on the square you just cleared."),
            TEXT("Leave the next gap on the other side to make a zigzag.")};
        if(!bBuilding)return {1,FString::Printf(TEXT("Wave %d of 5    Tap Plant"),Round+1),Tips[Round]};
        if(!Orders.IsEmpty())return {0,TEXT(""),TEXT("")};
        const int Index=5-Game->GetRollsLeft();
        return {Tile,FString::Printf(TEXT("Tap the gold square    %d of 5"),Index+1),TEXT(""),Site(Game,Round,Index)};
    }
    const int Slot=Slots[Round];
    if(!Game->Draft.IsValidIndex(Slot) || !Game->Draft[Slot].IsValid())return {0,TEXT(""),TEXT("")};
    if(SchoolPick!=Round || SelectedWorldTower!=Game->Draft[Slot])
        return {10+Slot,TEXT("Choose ")+Game->Draft[Slot]->GetBotanicalDisplayName(),
            Round==3?TEXT("Tap the seed marked Pinned. It completes Silver Ragwort."):TEXT("Tap this picture to see how the seed fights.")};
    if(SchoolExplained!=Round)
    {
        if(Round==0)return {Explain,TEXT("Only one seed stays"),TEXT("Keep Bluebell to shoot at bugs. The other 4 become hedges.")};
        if(Round==2)return {Explain,TEXT("A whole recipe in one roll!"),TEXT("Sometimes all 3 seeds you need turn up in the same roll.")};
        if(Round==4)return {Explain,TEXT("Two matching seeds"),TEXT("Two Common Poppies make one stronger Uncommon Poppy.")};
    }
    if(Round==2)return {9,TEXT("Grow Snap Pea in one go!"),TEXT("Tap Special combine to join three seeds into Snap Pea!")};
    if(Round==4)return {7,TEXT("Tap Combine 2 Poppies"),TEXT("One stronger Poppy will grow on this square.")};
    if(Round==3)return {6,TEXT("Keep Edelweiss"),TEXT("Tap Keep to save the last seed for our recipe.")};
    return {6,Round?TEXT("Keep Sunflower"):TEXT("Keep Bluebell"),Round?TEXT("Keep Sunflower. Even a Common seed can finish a recipe."):TEXT("Tap Keep. Bluebell will shoot when bugs come close.")};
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
