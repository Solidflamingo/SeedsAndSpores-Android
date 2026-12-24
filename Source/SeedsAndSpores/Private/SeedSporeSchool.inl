// Derive the active instruction from real completed actions. No timers advance a lesson.
namespace GroveLesson
{
    enum { Tile=2700, Hedge, Inspect, Finish, Explain, Stats };
    constexpr int Slots[]={3,1,4,3,0};
    FVector Site(const ASeedSporeDefenseGameMode* Game,int Round,int Index)
    {
        // Start at the hut and spiral out. The first hedge is removed for the west gate.
        static const FIntPoint Plan[][5]={
            {{-2,2},{-1,2},{1,1},{0,2},{1,2}},
            {{1,0},{1,-1},{0,-1},{-1,-1},{-2,-1}},
            {{-3,1},{-3,2},{-3,3},{-3,4},{-1,4}},
            {{-4,1},{-5,1},{-2,4},{0,4},{1,4}},
            {{3,4},{3,5},{3,6},{2,6},{1,6}}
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
    if(LessonBloom())return {0,TEXT(""),TEXT("")};
    if(Round>=5)return {Finish,TEXT("You defended the grove!"),TEXT("Try Single Player with fresh seeds. The Field guide is there if you need it.")};
    if(!SawCavern)return {2720,TEXT("Which bugs are coming?"),TEXT("Tap the bug at the cave. Easy means the bugs are weak.")};
    if(Round==1 && !SchoolShop)
    {
        if(!ShopOpen && Game->GetQualityLevel()==0 && Game->GetGold()>=Game->GetQualityUpgradeCost())
            return {75,TEXT("Defeating bugs earns gold!"),TEXT("Tap Shop for stronger seeds and new plant combinations.")};
        if(ShopOpen)return {Game->GetQualityLevel()?76:2,TEXT(""),TEXT("")};
    }
    if(Round==1 && Game->WaveReady && !SchoolGarden)
    {
        if(!InventoryOpen)return {64,TEXT("Find a plant you can grow"),TEXT("Tap Garden to see what your two saved seeds can make.")};
        return {GoalPage!=80?80:TrackedRecipe<0?187:64,TEXT(""),TEXT("")};
    }
    if(Round==2 && Game->WaveReady && !SchoolGuide)
        return {31,TEXT("Need a reminder?"),TEXT("Open the Field guide for maze examples and plant recipes.")};
    if(RockOrder.IsValid())return {0,TEXT("Clearing the hedge"),TEXT("Watch the arrows change as the gap opens.")};
    if(Round==1 && Game->GetRollsLeft()==5)
    {
        const auto Tip=Site(Game,0,0);
        for(const auto& R:Game->Rocks)if(R.IsValid() && FVector::Dist2D(R->GetActorLocation(),Tip)<20)
        {
            if(SelectedRock==R)return {61,TEXT("Remove this hedge"),TEXT("Tap Remove. Watch the path change as the gap opens.")};
            return {Hedge,TEXT("Change the route"),TEXT("Tap the hedge on the left. We need a way out here."),Tip};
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
        static const TCHAR* const Tips[]={
            TEXT("Follow the white arrows around the corner."),
            TEXT("Watch the bugs leave through your new gap."),
            TEXT("The bend keeps bugs near Snap Pea longer."),
            TEXT("Moths fly over hedges. Your plants can still hit them."),
            TEXT("Watch the bugs turn left, right, then left again.")};
        return {96,Round==4?TEXT("Start the last wave"):TEXT("Tap Start wave"),Tips[Round]};
    }
    if(Game->GetRollsLeft()>0)
    {
        static const TCHAR* const Tips[]={
            TEXT("Tap Plant. We will place 5 seeds around the hut."),
            TEXT("Close the right side so bugs have to use the gap."),
            TEXT("Bend the path so bugs stay near your seeds longer."),
            TEXT("Stop bugs taking a shortcut around the outside."),
            TEXT("Add one last bend. Leave a way out of the maze.")};
        if(!bBuilding)return {1,FString::Printf(TEXT("Wave %d of 5    Tap Plant"),Round+1),Tips[Round]};
        static const TCHAR* const How[][5]={
            {TEXT("Tap this square on the grass to plant your first seed."),
             TEXT("Plant beside it. Bugs cannot walk through seeds."),
             TEXT("Start a corner on the right side of the hut."),
             TEXT("Plant on the stones. Watch the white arrows turn."),
             TEXT("Join the corner. Bugs can still go around the right end.")},
            {TEXT("Plant here. A green rim means your seed is Uncommon."),
             TEXT("Turn the corner here. Keep the left gap open."),
             TEXT("Plant above the hut so bugs cannot go over the top."),
             TEXT("Keep going left to block the short way around."),
             TEXT("Finish the bend. Follow the arrows out on the left.")},
            {TEXT("Plant beside the gap, without closing it."),
             TEXT("Leave a narrow path between the two sides."),
             TEXT("Extend the outside edge down one square."),
             TEXT("Turn the corner here to guide bugs to the right."),
             TEXT("Plant near the stones. Flying bugs follow this path.")},
            {TEXT("Extend the hedge towards the cave."),
             TEXT("Block the shortcut, but leave the entrance open."),
             TEXT("Fill the gap beside Snap Pea to block the shortcut."),
             TEXT("Keep one square open between the hedges."),
             TEXT("This turn works on walkers. Moths can fly across.")},
            {TEXT("Leave a gap here for bugs to turn down."),
             TEXT("Plant below the last seed to make a corner."),
             TEXT("Extend the corner by one more square."),
             TEXT("Turn left here to bring bugs back past your plants."),
             TEXT("Leave the end open. Follow the arrows out.")}};
        const int Index=5-Game->GetRollsLeft();
        return {Orders.IsEmpty()?int(Tile):0,FString::Printf(TEXT("%s    %d of 5"),Orders.IsEmpty()?TEXT("Tap the gold square"):TEXT("Planting"),Index+1),
            How[Round][Index],Site(Game,Round,Index)};
    }
    const int Slot=Slots[Round];
    if(!Game->Draft.IsValidIndex(Slot) || !Game->Draft[Slot].IsValid())return {0,TEXT(""),TEXT("")};
    if(SchoolPick!=Round || SelectedWorldTower!=Game->Draft[Slot])
        return {10+Slot,TEXT("Choose ")+Game->Draft[Slot]->GetBotanicalDisplayName(),
            Round==3?TEXT("Tap the seed marked Pinned. It completes Silver Ragwort."):TEXT("Tap this picture to see how the seed fights.")};
    if(SchoolExplained!=Round)
    {
        if(Round==0)return {Explain,TEXT("Only one seed stays"),TEXT("Keep Bluebell to shoot at bugs. The other 4 become hedges.")};
        if(Round==2)return {Explain,TEXT("A perfect match!"),TEXT("You found all 3 seeds in one round. Grow Snap Pea right away!")};
        if(Round==4)return {Explain,TEXT("Two matching seeds"),TEXT("Two Common Poppies make one stronger Uncommon Poppy.")};
    }
    if(Round==2)return {9,TEXT("Grow Snap Pea in one go!"),TEXT("Tap Special combine. Watch Oak turn into Snap Pea!")};
    if(Round==4)return {7,TEXT("Tap Combine 2 Poppies"),TEXT("One stronger Poppy will grow on this square.")};
    if(Round==3)return {6,TEXT("Keep Edelweiss"),TEXT("Tap Keep to save the last seed for our recipe.")};
    return {6,Round?TEXT("Keep Sunflower"):TEXT("Keep Bluebell"),Round?TEXT("Keep Sunflower. Even a Common seed can finish a recipe."):TEXT("Tap Keep. Bluebell will shoot when bugs come close.")};
}

bool ASeedSporeDefenseController::HandleLesson(ASeedSporeDefenseGameMode* Game,int32 Key)
{
    using namespace GroveLesson;
    if(auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD());Panel && Panel->GuideOpen)return false;
    if(PendingRecipe!=INDEX_NONE)return Key!=184 && Key!=185;
    if(Key==2706){LessonManual=false;LessonReturnWidth=0;return true;}
    if(Key==60){SchoolSpeed=true;return false;}
    if(Key==36 || Key==2720)return false;
    const auto Step=NextLesson(Game);
    if(Key<=0 || Key!=Step.Key)return true;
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
        if(Key==Inspect){SchoolInspect=Game->GetCurrentWave();SelectedWorldTower=Game->CoachPlant;RecipePage=0;}
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(Key==1?TEXT("Tap"):TEXT("Choose"));
        return true;
    }
    return false;
}

void ASeedSporeDefenseController::FrameLesson(ASeedSporeDefenseGameMode* Game,ASeedSporeDefensePawn* Camera,float Dt)
{
    if(Front!=EFront::Playing || LessonManual || bGesture || Game->IsGameOver() || (Game->GetCurrentWave()>=5 && Game->InBuildPhase()))return;
    const bool Build=Game->InBuildPhase();
    const int Row=FMath::Clamp(Game->GetCurrentWave()-(Build?0:1),0,4);
    const int Step=Build?NextLesson(Game).Key:0;
    const bool Bloom=LessonBloom() && !ReducedMotion;
    const bool Restore=!Bloom && LessonReturnWidth>0;
    const bool Overview=!Build || Step==96;
    const bool Clearing=Row==1 && (Step==GroveLesson::Hedge || SelectedRock.IsValid() || RockOrder.IsValid());
    const double CenterY=Overview?.72+Row*.50:(Clearing?2.:Row<2?1.:Row==4?4.:2.5);
    const double CenterX=Overview?-.12:(Row==4?0.:-1.35);
    const double Unit=SeedSporeBoard::Cell;
    FVector Goal=Game->GetActiveRoute()[1]+FVector(CenterX,CenterY,0)*Unit;
    float Width=Unit*(Overview?18.f:Row<2?13.f:15.f);
    if(!SawCavern)
    {
        Goal=TourReturn;
        Width=TourWidth;
    }
    else if(Bloom)
    {
        // The first vines travel between ingredients. Follow them into the new plant.
        const double T=FMath::SmoothStep(.04,.60,FPlatformTime::Seconds()-RewardAt);
        FVector Average=RewardSite;
        for(const auto& Source:BloomSources)Average+=Source;
        Average/=1+BloomSources.Num();
        Goal=FMath::Lerp(Average,RewardSite,T)-FVector(0,.58*Unit,0);
        Width=Unit*FMath::Lerp(11.,7.2,T);
    }
    else if(Restore)
    {
        Goal=LessonReturn;
        Width=LessonReturnWidth;
    }
    const float Blend=ReducedMotion?1.f:1.f-FMath::Exp(-(Bloom?13.f:8.f)*Dt);
    const auto Pos=Camera->GetFocus();
    if(FVector::Dist2D(Pos,Goal)>.5 || FMath::Abs(Camera->GetViewWidth()-Width)>.5)
    {
        Camera->Zoom(FMath::Lerp(Camera->GetViewWidth(),Width,Blend)/Camera->GetViewWidth());
        Camera->LookAtPoint(FMath::Lerp(Pos,Goal,double(Blend)));
    }
    else if(Restore){LessonReturnWidth=0;LessonManual=true;}
}
