// Derive the active instruction from real completed actions. No timers advance a lesson.
namespace GroveLesson
{
    enum { Tile=2700, Hedge, Inspect, Finish, Explain };
    constexpr int Slots[]={3,1,4,3,0};
    FVector Site(const ASeedSporeDefenseGameMode* Game,int Row,int Column)
    {
        // Leave the right end open, then the left. Removing the first tip creates the first gap.
        // No overlap between the tips. A wider stagger makes going around the whole maze shorter.
        static constexpr int Offset[][5]={
            {-3,-2,-1,0,1},{1,2,3,4,5},{-4,-3,-2,-1,0},{5,4,3,1,2},{0,-1,-2,-3,-4}
        };
        const double X=Offset[Row][Column];
        return SeedSporeBoard::Snap(Game->GetActiveRoute()[1]+FVector(X,3+Row*2,0)*SeedSporeBoard::Cell);
    }
}

ASeedSporeDefenseController::FLesson ASeedSporeDefenseController::NextLesson(ASeedSporeDefenseGameMode* Game) const
{
    using namespace GroveLesson;
    const int Round=Game->GetCurrentWave();
    if(Game->IsGameOver())return {Finish,TEXT("Try another maze"),TEXT("Choose Tutorial in the main menu to try again.")};
    if(!Game->InBuildPhase())return {0,TEXT(""),TEXT("")};
    if(Round>=5)return {Finish,TEXT("You defended the grove!"),TEXT("Try Single Player with fresh seeds. The Field guide is there if you need it.")};
    if(!SawCavern)return {2720,TEXT("Meet the first bug"),TEXT("Tap its picture at the cave. Easy means a gentle first wave.")};
    if(RockOrder.IsValid())return {0,TEXT("Clearing the hedge"),TEXT("Watch the arrows change as the gap opens.")};
    if(Round==1 && Game->GetRollsLeft()==5)
    {
        const auto Tip=Site(Game,0,4);
        for(const auto& R:Game->Rocks)if(R.IsValid() && FVector::Dist2D(R->GetActorLocation(),Tip)<20)
        {
            if(SelectedRock==R)return {61,TEXT("Remove this hedge"),TEXT("This opens a gap. You can plant here again later.")};
            return {Hedge,TEXT("Change the route"),TEXT("Tap the hedge at the right end to open a gap."),Tip};
        }
    }
    if(Game->WaveReady)
    {
        if((Round==0 || Round==3) && SchoolInspect!=Round && Game->CoachPlant.IsValid())
            return {Inspect,Round==0?TEXT("Tap your new seed"):TEXT("Tap your kept seed"),
                Round==0?TEXT("The other four grew into hedges. Bugs must go around them."):TEXT("It now belongs to your garden. Check for a recipe."),Game->CoachPlant->GetActorLocation()};
        if(Round==3 && Game->CoachPlant.IsValid() && !Game->CoachPlant->IsHybrid())
        {
            if(SchoolExplained!=Round)return {Explain,TEXT("Use seeds you kept"),TEXT("These three seeds from different waves can grow into one plant.")};
            return {9,TEXT("Tap Combine"),TEXT("Bloodroot will grow here. Check its picture, then tap Confirm.")};
        }
        static const TCHAR* const Tips[]={
            TEXT("Follow the bug around your first hedge."),
            TEXT("Two rows make the bugs turn twice."),
            TEXT("More turns give your plants more shots."),
            TEXT("Flying bugs go straight over hedges."),
            TEXT("Watch bugs weave through all five rows.")};
        return {96,Round==4?TEXT("Start the last wave"):TEXT("Tap Start wave"),Tips[Round]};
    }
    if(Game->GetRollsLeft()>0)
    {
        static const TCHAR* const Tips[]={
            TEXT("Tap Plant to start. We will show you where to put each seed."),
            TEXT("Start a second row. Bugs will turn left to get around it."),
            TEXT("Leave a gap on the right. Bugs will turn back that way."),
            TEXT("Add a row below the others. Keep one end open."),
            TEXT("Make one last row. Look for two seeds that look alike.")};
        if(!bBuilding)return {1,FString::Printf(TEXT("Wave %d of 5    Tap Plant"),Round+1),Tips[Round]};
        static const TCHAR* const FirstRow[]={
            TEXT("Each square is one spot. Tap the gold square on the grass."),
            TEXT("Put the next seed beside it. Bugs cannot walk through seeds."),
            TEXT("Each new seed also appears on the right."),
            TEXT("You can plant on the stone path too. Watch the arrows change."),
            TEXT("One more seed finishes this row. Leave room to walk around it.")};
        const int Index=5-Game->GetRollsLeft();
        return {Orders.IsEmpty()?int(Tile):0,FString::Printf(TEXT("%s    %d of 5"),Orders.IsEmpty()?TEXT("Tap the glowing tile"):TEXT("Planting"),Index+1),
            Round==0?FirstRow[Index]:Tips[Round],Site(Game,Round,Index)};
    }
    const int Slot=Slots[Round];
    if(!Game->Draft.IsValidIndex(Slot) || !Game->Draft[Slot].IsValid())return {0,TEXT(""),TEXT("")};
    if(SchoolPick!=Round || SelectedWorldTower!=Game->Draft[Slot])
        return {10+Slot,TEXT("Choose ")+Game->Draft[Slot]->GetBotanicalDisplayName(),
            TEXT("Tap this picture on the right to see what the seed does.")};
    if(SchoolExplained!=Round)
    {
        if(Round==0)return {Explain,TEXT("Only one seed stays"),TEXT("The seed you keep will shoot. The other four become hedges that block bugs.")};
        if(Round==2)return {Explain,TEXT("Three seeds can make a plant"),TEXT("You planted these three together. Turn them into Snap Pea now.")};
        if(Round==4)return {Explain,TEXT("Two matching seeds"),TEXT("Same seed, same colour border. Together they make a stronger Poppy.")};
    }
    if(Round==2)return {9,TEXT("Tap Special combine"),TEXT("Snap Pea will grow where Oak is. The other four spots become hedges.")};
    if(Round==4)return {7,TEXT("Tap Combine 2 Poppies"),TEXT("One stronger Poppy will grow on this square.")};
    if(Round==3)return {6,TEXT("Keep Amethyst Deceiver"),TEXT("Tap Keep to put this seed in your garden alongside the others.")};
    return {6,Round?TEXT("Keep Poppy"):TEXT("Keep Watermoss"),Round?TEXT("Tap Keep. Poppy and Watermoss will help us grow a new plant later."):TEXT("Tap Keep. Watermoss will stay on the square you chose.")};
}

bool ASeedSporeDefenseController::HandleLesson(ASeedSporeDefenseGameMode* Game,int32 Key)
{
    using namespace GroveLesson;
    if(auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD());Panel && Panel->GuideOpen)return false;
    if(PendingRecipe!=INDEX_NONE)return Key!=184 && Key!=185;
    if(Key==36 || Key==60 || Key==2720)return false;
    const auto Step=NextLesson(Game);
    if(Key<=0 || Key!=Step.Key)return true;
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
        const FString Target=Game->GetCurrentWave()==2?TEXT("h03X"):TEXT("h01O");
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
    if(!SawCavern || Game->IsGameOver() || (Game->GetCurrentWave()>=5 && Game->InBuildPhase()))return;
    const bool Build=Game->InBuildPhase();
    const int Row=FMath::Clamp(Game->GetCurrentWave()-(Build?0:1),0,4);
    const int Step=Build?NextLesson(Game).Key:0;
    const bool Overview=!Build || Step==96;
    const bool Clearing=Row==1 && (Step==GroveLesson::Hedge || SelectedRock.IsValid() || RockOrder.IsValid());
    const double CenterY=Overview?3.+Row:(Clearing?3.:3.+Row*2);
    const double CenterX=Overview?-1.65:(Clearing?0.:Row%2?2.5:-1.);
    const auto Goal=Game->GetActiveRoute()[1]+FVector(CenterX,CenterY,0)*SeedSporeBoard::Cell;
    const float Width=SeedSporeBoard::Cell*(Overview?14.f+Row*2.2f:12.f);
    const float Blend=ReducedMotion?1.f:1.f-FMath::Exp(-9.f*Dt);
    const auto Pos=Camera->GetFocus();
    if(FVector::Dist2D(Pos,Goal)>.1 || FMath::Abs(Camera->GetViewWidth()-Width)>.1)
    {
        Camera->Zoom(FMath::Lerp(Camera->GetViewWidth(),Width,Blend)/Camera->GetViewWidth());
        Camera->LookAtPoint(FMath::Lerp(Pos,Goal,double(Blend)));
    }
}
