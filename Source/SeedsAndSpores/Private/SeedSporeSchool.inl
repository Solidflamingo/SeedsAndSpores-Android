// Derive the active instruction from real completed actions. No timers advance a lesson.
namespace GroveLesson
{
    enum { Tile=2700, Hedge, Reselect, Finish=2703, Explain, Stats, Recenter, Odds, Route, MoveTip, ShopRecap=2714, SporeBuild, SporePath, UpgradeTip, SporeRule, StatBack=2730, StatFirst };
    constexpr int Slots[]={3,1,4,0,0,0};
    FVector Site(const ASeedSporeDefenseGameMode* Game,int Round,int Index)
    {
        // Alternate the openings at x=1 and x=-1. The eastbound return
        // stays open through the centre. Replant the end of row one on wave 4.
        static const FIntPoint Plan[][5]={
            {{-4,-1},{-3,-1},{-2,-1},{-1,-1},{0,-1}},
            {{0,1},{1,1},{2,1},{3,1},{4,1}},
            {{5,1},{-5,-1},{-2,3},{-1,3},{0,3}},
            {{0,-1},{6,1},{-6,-1},{-3,3},{-4,3}},
            // Extend the east wall too. Otherwise the expanded loop makes the outside shortcut shorter.
            {{0,5},{1,5},{2,5},{3,5},{7,1}},
            {{3,-6},{3,-5},{3,-4},{3,-3},{3,-2}}
        };
        const auto Tile=Plan[Round][Index];
        return SeedSporeBoard::Snap(Game->SidewinderCrossing()+FVector(Tile.X,Tile.Y,0)*SeedSporeBoard::Cell);
    }
}

ASeedSporeDefenseController::FLesson ASeedSporeDefenseController::NextLesson(ASeedSporeDefenseGameMode* Game) const
{
    using namespace GroveLesson;
    const int Round=Game->GetCurrentWave();
    if(Game->IsGameOver())return {Finish,TEXT("Let's give it another go!"),TEXT("Tap Tutorial in the main menu to try a fresh maze.")};
    if(Round==6 && Game->ExhibitionWave)return {Finish,TEXT(""),TEXT("")};
    if(!Game->InBuildPhase())
    {
        if(Round>=1 && !SchoolSpeed && Game->IntroLeft<=0 && Game->GetActiveCreepCount()>0 &&
            CameraHintFade>=CameraHintSeconds)
            return {60,TEXT("Want to speed things up?"),TEXT("Tap Speed to switch between 1x, 2x, 4x, 8x and 16x.")};
        return {0,TEXT(""),TEXT("")};
    }
    if(Fusing())return {0,TEXT(""),TEXT("")};
    if(Round==6 && !SchoolRecapDone)
    {
        if(SchoolSporePage==1)return {SporePath,TEXT("Some spores grow even stronger together!"),TEXT("Combine Fire Coral and Violet Webcap from your garden to grow Lion's Mane.")};
        return {ShopRecap,TEXT("Seed Boost unlocks at garden level 8!"),TEXT("At maximum level, boost your soil to look for a specific Mythic seed.")};
    }
    if(Round>=6)return {Finish,TEXT("You did it, Gardener!"),TEXT("Ready for your own maze? Try Single Player!")};
    if(!SawCavern)return {2720,TEXT("Who's peeking out of the cave?"),TEXT("Tap the bug to meet our first visitors. Easy means they're weak.")};
    if(Round==1 && !SchoolShop)
    {
        if(!Game->GetQualityLevel() && Game->GetGold()>=Game->GetQualityUpgradeCost())
            return {2,TEXT("You earned gold by beating bugs!"),TEXT("Tap Upgrade. Future rolls can include Uncommon seeds!")};
        if(!ShopOpen && !InventoryOpen && Game->GetQualityLevel())
            return {75,TEXT("Uncommon seeds went from 0% to 30%!"),TEXT("Tap the odds bar above to see what changed for each seed.")};
        if(ShopOpen)return {76,TEXT(""),TEXT("")};
    }
    if(Round==1 && Game->WaveReady && !SchoolGarden)
    {
        if(!InventoryOpen)return {64,TEXT("Our seeds go together!"),TEXT("Tap Garden to see what Bluebell and Sunflower can grow into.")};
        return {GoalPage!=80?80:PinnedRecipes.IsEmpty()?187:64,TEXT(""),TEXT("")};
    }
    if(Round==1 && SchoolGarden && !InventoryOpen && !PinLessonDone)
        return {2724,TEXT("Your pinned recipe is over here!"),TEXT("Green ticks show what you have. A red minus means you still need that seed.")};
    if(Round==2 && Game->WaveReady && !SchoolGuide)
    {
        if(ReturnTime>=0)return {0,TEXT(""),TEXT("")};
        return {31,TEXT("Want to learn more about your seeds?"),TEXT("Tap Field Guide. Let's see where to find help.")};
    }
    if(Round==5)
    {
        if(Game->GetQualityLevel()<2)return {2,TEXT("Let's upgrade our garden again!"),TEXT("Tap Upgrade to unlock a 10% chance of a Rare on each seed.")};
        if(Orders.IsEmpty() && Game->GetRollsLeft()==4 && RingPage==0)
            return {2726,TEXT("We got a Rare!"),TEXT("See the gold ring? This seed starts two tiers above Common.")};
        if(Game->GetRollsLeft()==0 && RingPage>=1 && RingPage<=3 && !SchoolSporePage)
        {
            if(RingPage==1)return {2726,TEXT("The rings show rarity"),TEXT("Gold means Rare. Look for the same ring on the right.")};
            if(RingPage==2)return {2726,TEXT("Green means Uncommon"),TEXT("One tier above Common. Oak helps us make a spore!")};
            return {2726,TEXT("White means Common"),TEXT("This is the starting tier. Even Common seeds can make special plants!")};
        }
        if(!Game->GetRollsLeft() && RingPage==4)return {2727,TEXT("One Bluebell, six tiers"),TEXT("Each tier grows bigger and gets a different ring. Count the diamonds!")};
        if(!Game->GetRollsLeft() && RingPage==5)return {2728,TEXT(""),TEXT("")};
        if(SchoolMovedSpore && !FeeLessonDone)return {2725,TEXT("Fire Coral is on the path!"),TEXT("Moving any seed, plant or spore costs 15 gold each time.")};
        if(Game->WaveReady && Game->CoachPlant.IsValid())
        {
            if(ReturnTime>=0)return {0,TEXT(""),TEXT("")};
            if(!SchoolMovedSpore)
            {
                if(!SchoolSporeRuleSeen)return {SporeRule,TEXT("Spores don't block bugs!"),TEXT("Place spores in your maze where bugs will walk over them.")};
                if(bRelocating)return {Tile,TEXT("Tap the leaf to move Fire Coral for 15 gold"),TEXT(""),
                    SeedSporeBoard::Snap(Game->SidewinderCrossing())};
                return {63,TEXT("Let's put Fire Coral on the crossing!"),TEXT("Tap Move. Moving Fire Coral to the crossing costs 15 gold.")};
            }
        }
        else if(!Game->GetRollsLeft() && !SchoolSporePage)
            return {SporeBuild,TEXT("Let's grow Fire Coral!"),TEXT("To grow a basic spore, you need both seeds in the same roll.")};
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
        if(Round==3 && Game->CoachPlant.IsValid() && Game->CoachPlant->GetTowerId()==TEXT("h000"))
        {
            if(SchoolExplained!=Round)return {Explain,TEXT("You found the last seed!"),TEXT("Edelweiss, Bluebell and Sunflower make Silver Ragwort!")};
            return {9,TEXT("Let's grow Silver Ragwort!"),TEXT("Tap Combine, then Confirm. Watch all three seeds come together!")};
        }
        if(Round==3 && Game->CoachPlant.IsValid() && !SchoolUpgradeSeen)
        {
            if(ReturnTime>=0.f)return {0,TEXT(""),TEXT("")};
            if(Game->CoachPlant->GetTowerId()==TEXT("h01A") && SelectedWorldTower!=Game->CoachPlant)
                return {Reselect,TEXT("Let's upgrade Silver Ragwort!"),TEXT("Tap Silver Ragwort to reopen its growth card."),Game->CoachPlant->GetActorLocation()};
            if(Game->CoachPlant->GetTowerId()==TEXT("h01A"))
                return {17,TEXT("Many plants can be upgraded for gold!"),FString::Printf(TEXT("Upgrading Silver Ragwort costs %d gold. Tap Upgrade to see what changes."),Game->GetUpgradeCost(TEXT("h01A"),TEXT("h02O")))};
            if(Game->CoachPlant->GetTowerId()==TEXT("h02O"))
                return {UpgradeTip,TEXT("You grew Frosted Silver Ragwort!"),TEXT("It hits much harder now. Just in time for the flying bugs!")};
        }
        if(SchoolRouteSeen!=Round)
        {
            if(Round==1 || Round==5)
            {
                if(ReturnRouteRound==Round)
                    return {Route,TEXT("Second pass after hut four"),Round==1?
                        TEXT("After hut four, bugs cross the same spot. Our seeds can hit them again!"):
                        TEXT("Fire Coral hits bugs again on the way back. One spore covers both paths!")};
                return {Route,TEXT("First pass after hut one"),Round==1?
                    TEXT("Bugs turn between the hedges. Watch them cross the cobbles."):
                    TEXT("Bugs walk over Fire Coral. It hits them without blocking the gap.")};
            }
            static const TCHAR* const Watch[]={
                TEXT("See how the arrows go around your hedges?\nThe longer the path, the more shots Bluebell gets!"),
                TEXT("Bugs cross the gap twice, once after each turn.\nOur seeds can hit them on both trips!"),
                TEXT("Follow the turns. Each extra turn gives Snap Pea more time to shoot."),
                TEXT("Every fourth wave brings flying bugs! They fly over your maze.\nWatch the blue arrows. They follow the cobblestone paths."),
                TEXT("See that zigzag? You've built a maze that gives our plants more shots!"),
                TEXT("Fire Coral sits on the crossing. Bugs walk over it twice!")};
            return {Route,Round==3?TEXT("Follow the blue arrows!"):TEXT("Follow the white arrows"),Watch[Round]};
        }
        static const TCHAR* const Ready[]={TEXT("Ready for your first wave?"),TEXT("Nice work on the maze!"),
            TEXT("Let's see Snap Pea in action!"),TEXT("Here come the moths!"),TEXT("Let's try our zigzag!"),TEXT("Let's see Fire Coral in action!")};
        return {96,Ready[Round],Round==3?TEXT("Tap Start Wave and watch Frosted Silver Ragwort take aim!"):
            TEXT("Tap Start Wave and watch which way the bugs go.")};
    }
    if(Game->GetRollsLeft()>0)
    {
        static const TCHAR* const Tips[]={
            TEXT("Tap Plant. Let's build where the two cobblestone paths cross."),
            TEXT("Tap Plant. Follow the leaves and keep the crossing open."),
            TEXT("Tap Plant. Extend the hedges so bugs stay near the crossing."),
            TEXT("Tap Plant. We'll start on the square you just cleared."),
            TEXT("Tap Plant. Let's leave a gap on the other side to make a zigzag."),
            TEXT("Tap Plant and grow five more seeds. We have one more surprise!")};
        if(!bBuilding)
        {
            static const TCHAR* const Starts[]={TEXT("Let's plant our first seeds!"),TEXT("Let's grow our maze!"),
                TEXT("Let's block that shortcut!"),TEXT("We've got room to plant!"),TEXT("Let's find a pair!"),TEXT("Let's hope we get a Rare this time!")};
            return {1,Starts[Round],Tips[Round]};
        }
        if(!Orders.IsEmpty())return {0,TEXT(""),TEXT("")};
        const int Index=5-Game->GetRollsLeft();
        return {Tile,FString::Printf(TEXT("Tap the leaf    %d of 5"),Index+1),TEXT(""),Site(Game,Round,Index)};
    }
    const int Slot=Slots[Round];
    if(!Game->Draft.IsValidIndex(Slot) || !Game->Draft[Slot].IsValid())return {0,TEXT(""),TEXT("")};
    if(SchoolPick!=Round || SelectedWorldTower!=Game->Draft[Slot])
    {
        if(Round==5)return {10+Slot,TEXT("Spot the lime-green Spore tags?"),TEXT("Tap the top seed to make a spore from this roll.")};
        if(Round==3)return {10+Slot,TEXT("We found our pinned seed!"),
            TEXT("The blue glow marks a seed we pinned. Tap Edelweiss!")};
        if(Round==0)return {10+Slot,TEXT("Meet Bluebell!"),TEXT("Tap the blue seed on the right.")};
        if(Round==2)return {10+Slot,TEXT("Pink rings mean Special!"),TEXT("We rolled a whole recipe! Tap Oak on the right.")};
        if(Round==4)return {10+Slot,TEXT("Paired leaves mean a match!"),TEXT("Tap the glowing Poppy. Can you spot its twin?")};
        return {10+Slot,TEXT("Let's try Sunflower!"),TEXT("Tap Sunflower on the right. It can hit two bugs at once!")};
    }
    if(SchoolExplained!=Round)
    {
        if(Round==4)return {Explain,TEXT("Matching seeds grow stronger!"),TEXT("Use the same seed at the same rarity in one roll.")};
        if(Round==2)return {Explain,TEXT("Nice roll!"),TEXT("Sometimes all the seeds you need can turn up together.")};
    }
    if(Round==5)return {9,TEXT("Let's grow Fire Coral!"),TEXT("Tap Spore to combine the two glowing seeds.")};
    if(Round==2)return {9,TEXT("Let's grow Snap Pea!"),TEXT("Tap Special Combine. Watch those little peas pop!")};
    if(Round==4)return {7,TEXT("Ready for a stronger Poppy?"),TEXT("Tap Combine. Your two Common Poppies make one Uncommon Poppy!")};
    if(Round==3)return {6,TEXT("Let's keep this one!"),TEXT("Tap Keep to save Edelweiss for Silver Ragwort.")};
    return {6,Round?TEXT("Keep Sunflower"):TEXT("This one's a keeper!"),Round?TEXT("Tap Keep. This Sunflower goes with the Bluebell we saved!"):TEXT("Tap Keep to add Bluebell to your garden.")};
}

bool ASeedSporeDefenseController::HandleLesson(ASeedSporeDefenseGameMode* Game,int32 Key)
{
    using namespace GroveLesson;
    if(auto* Panel=Cast<ASeedSporeDefenseHUD>(GetHUD());Panel && Panel->GuideOpen)return false;
    if(PendingRecipe!=INDEX_NONE || !PendingUpgrade.IsEmpty())return Key!=184 && Key!=185;
    if(Key==Recenter){if(auto* CameraPawn=Cast<ASeedSporeDefensePawn>(GetPawn()))CameraPawn->OrbitYaw=0.;LessonManual=false;CancelCameraEase();return true;}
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
    if(Key==Reselect && (Step.Key==17 || Step.Key==Reselect) && Game->CoachPlant.IsValid())
    {
        SelectedWorldTower=Game->CoachPlant;
        SelectedRock.Reset();LessonManual=false;
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("Choose"));
        return true;
    }
    if(Key<=0 || Key!=Step.Key)return true;
    if(Key>=2726 && Key<=2728)
    {
        ++RingPage;
        LessonManual=false;
        if(Key==2727)SporeDiscoveryAt=GetWorld()->GetTimeSeconds();
        return true;
    }
    if(Key==2724){PinLessonDone=true;return true;}
    if(Key==2725){FeeLessonDone=true;return true;}
    if(Key==SporeBuild || Key==SporePath)
    {
        ++SchoolSporePage;
        if(Key==SporePath)CloseLessonPreview();
        else {LessonAge=0.f;LessonFrame=-1.f;}
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("Tap"));
        return true;
    }
    if(Key==MoveTip || Key==UpgradeTip || Key==SporeRule)
    {
        if(Key==SporeRule){CloseLessonPreview();SchoolSporeRuleSeen=true;}
        else
        {
            if(Key==MoveTip)SchoolMoveSeen=true;
            else SchoolUpgradeSeen=true;
            SelectedWorldTower.Reset();TouchDetails.Reset();
        }
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("Tap"));
        return true;
    }
    if(Key==ShopRecap)
    {
        SchoolRecapDone=true;
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("Tap"));
        return true;
    }
    if(Key==Route)
    {
        const int Round=Game->GetCurrentWave();
        if((Round==1 || Round==5) && ReturnRouteRound!=Round)
        {
            ReturnRouteRound=Round;
            RouteAge=0.f;
        }
        else SchoolRouteSeen=Round;
        LessonManual=false;
        return true;
    }
    if(Key==64 && InventoryOpen)SchoolGarden=true;
    if(Key==76 && ShopOpen && Game->GetQualityLevel()>0){SchoolOddsSeen=true;SchoolShop=true;OddsChangedAt=-100.;}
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
        if(MenuReturnFade<0.f)
        {
            MenuReturnFade=0.f;
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("Tap"));
        }
        return true;
    }
    if(Key==Tile && bRelocating && Game->GetCurrentWave()==5)
    {
        if(Game->MovePlant(Game->CoachPlant.Get(),Step.Point,PreviewProblem,true))
        {
            bRelocating=false;
            SchoolMovedSpore=true;
            SelectedWorldTower.Reset();
            LessonManual=false;
        }
        return true;
    }
    if(Key==Tile){MarkSite(Step.Point);return true;}
    if(Key==10 && Game->GetCurrentWave()==4)LessonManual=false;
    if(Key>=10 && Key<=14){SchoolPick=Game->GetCurrentWave();RecipePage=0;}
    if(Key==96){SelectedWorldTower.Reset();TouchDetails.Reset();SelectedRock.Reset();}
    if(Key==9)
    {
        const FString Target=Game->GetCurrentWave()==5?TEXT("n000"):Game->GetCurrentWave()==2?TEXT("h03X"):TEXT("h01A");
        for(int Index:Game->MatchingRecipes(SelectedWorldTower.Get()))
            if(Game->GetReferenceData()->GetRecipeRecord(Index)->GetStringField(TEXT("id"))==Target)
            {ViewedRecipe=Index;return false;}
        return true;
    }
    if(Key==1 || Key==Hedge)
    {
        SelectedWorldTower.Reset();SelectedRock.Reset();TouchDetails.Reset();SelectedEnemy.Reset();
        if(Key==1){bBuilding=true;LessonManual=false;CancelCameraEase();}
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
    // Start just before the first hut, rather than at the far end of the inlet.
    const auto* Game=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    const auto& Path=Game->GetActiveRoute();
    if(ReturnRouteRound==PreviewedRound && PreviewedRound>=0)
    {
        double Length=0.,Exit=0.;
        const auto Cross=Game->SidewinderCrossing();
        const auto& Trail=Game->Ground;
        // Measure along the live route up to the second visit.
        for(int I=1;I<Trail.Num();++I)
        {
            Length+=FVector::Dist2D(Trail[I-1],Trail[I]);
            if(FVector::Dist2D(Trail[I],Cross)<1.)Exit=Length;
        }
        return Exit/SeedSporeBoard::Cell+(ReducedMotion?0.:FMath::Fmod(RouteAge*3.25,14.)-7.);
    }
    const double Inlet=FVector::Dist2D(Path[0],Path[1])/SeedSporeBoard::Cell;
    return Inlet-2.+(ReducedMotion?8.:FMath::Fmod(FMath::Max(0.,RouteAge-.55)*3.25,Span));
}

void ASeedSporeDefenseController::FrameLesson(ASeedSporeDefenseGameMode* Game,ASeedSporeDefensePawn* Camera,float Dt)
{
    if(Front!=EFront::Playing || Game->IsGameOver() || (Game->GetCurrentWave()>=6 && Game->InBuildPhase() && SchoolSporePage!=1))return;
    // FrameWaveStart owns the one-off combat move. Never fight manual pan or zoom.
    if(!Game->InBuildPhase())return;
    const int Row=FMath::Clamp(Game->GetCurrentWave(),0,5);
    const int Step=NextLesson(Game).Key;
    if(Step==2728 && !DiscoveryHeard && GetWorld()->GetTimeSeconds()-SporeDiscoveryAt>=1.05)
    {
        DiscoveryHeard=true;
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("LuckyBloom"));
    }
    if(Step==GroveLesson::SporePath || Step==GroveLesson::SporeRule)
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
    if((LessonManual && Step!=GroveLesson::Stats && (Step<2726 || Step>2728)) || bGesture)return;
    const bool Overview=Step==96 || ShowingRoute;
    const bool Clearing=Row==3 && (Step==GroveLesson::Hedge || SelectedRock.IsValid() || RockOrder.IsValid());
    const double CenterY=Clearing?-1.:Row==0?-1.:Row==1?.1:Row==4?3.:1.;
    const double CenterX=Row==0?-1.5:0.;
    const double Unit=SeedSporeBoard::Cell;
    FVector Goal=Game->SidewinderCrossing()+FVector(CenterX,CenterY,0)*Unit;
    // Keep the full route visible during the demonstration. Planting uses the
    // closer gameplay scale and follows distant targets only when necessary.
    float Width=1.10f*SeedSporeBoard::FramingUnit*(Row==0?13.f:Row>=3?21.f:16.f);
    if(Overview)
    {
        // Follow the first pass, then hold the whole maze in view, including on Next.
        const auto& Trail=Game->AirWave()?Game->GetActiveRoute():Game->Ground;
        const bool LongTurn=Row==2 || Row==4;
        const float PullBack=ReducedMotion || !ShowingRoute || Row==1 || Row==5?1.f:
            FMath::SmoothStep(LongTurn?4.55f:3.2f,LongTurn?6.25f:4.95f,RouteAge);
        Goal=Game->SidewinderCrossing()+FVector(0,Row==4?1.:0.,0)*Unit;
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
            Goal=Oak->GetActorLocation()-FVector(0,Unit*.92,0).RotateAngleAxis(Camera->OrbitYaw,FVector::UpVector);
        }
    }
    // Keep both Poppies in the clear space between the prompt and action dock.
    if(Row==4 && (Step==10 || Step==7) && Game->Draft.IsValidIndex(2) &&
        Game->Draft[0].IsValid() && Game->Draft[2].IsValid())
    {
        Width=float(Unit*(Step==7?10.25:13.5));
        Goal=(Game->Draft[0]->GetActorLocation()+Game->Draft[2]->GetActorLocation())*.5;
        Goal-=FVector(0,.043*Width,0).RotateAngleAxis(Camera->OrbitYaw,FVector::UpVector);
    }
    if(Row==3 && (Step==17 || Step==GroveLesson::Reselect || Step==GroveLesson::UpgradeTip) && Game->CoachPlant.IsValid())
    {
        Width=float(Unit*12.);
        Goal=Game->CoachPlant->GetActorLocation()-FVector(0,.045*Width,0).RotateAngleAxis(Camera->OrbitYaw,FVector::UpVector);
    }
    if(Row==5 && !Overview)
    {
        Width=float(Unit*12.);
        Goal=Game->SidewinderCrossing()+FVector(2.,Game->WaveReady?-1.:-4.,0)*Unit-FVector(0,.042*Width,0).RotateAngleAxis(Camera->OrbitYaw,FVector::UpVector);
    }
    if(bBuilding && Game->GetRollsLeft()>0)
    {
        const auto Target=GroveLesson::Site(Game,Row,5-Game->GetRollsLeft());
        Width=float(Unit*9.5);
        Goal=Target-FVector(0,.025*Width,0).RotateAngleAxis(Camera->OrbitYaw,FVector::UpVector);
    }
    if(Step==2726)
    {
        const int Index=RingPage==2?4:RingPage==3?1:0;
        Width=float(Unit*9.);
        Goal=GroveLesson::Site(Game,5,Index)+FVector(.04*Width,-.025*Width,0).RotateAngleAxis(Camera->OrbitYaw,FVector::UpVector);
    }
    if(Step==2727 || Step==2728)
    {
        Width=float(Unit*12.);
        Goal=GroveLesson::Site(Game,5,2)+FVector(-.14*Width,-.018*Width,0).RotateAngleAxis(Camera->OrbitYaw,FVector::UpVector);
    }
    if(!SawCavern)
    {
        Width=float(Unit*13.);
        Goal=Game->GetActiveRoute()[0]+FVector(3.,1.,0)*Unit;
    }
    const bool RangePage=Step==GroveLesson::Stats && SchoolStatPage==3 && Game->CoachPlant.IsValid();
    RangeTime=RangePage?RangeTime+Dt:0.f;
    SchoolRangeMix=ReducedMotion?float(RangePage):FMath::FInterpConstantTo(SchoolRangeMix,float(RangePage),Dt,3.6f);
    if(RangePage)
    {
        int32 ViewW,ViewH;
        GetViewportSize(ViewW,ViewH);
        const float Radius=Game->CoachPlant->GetRange()*SeedSporeBoard::ModelScale;
        Width=Radius*FMath::Max(5.2f,2.56f*ViewW/FMath::Max(ViewH,1));
        Goal=Game->CoachPlant->GetActorLocation()+FVector(.25*Width,.047*Width,0).RotateAngleAxis(Camera->OrbitYaw,FVector::UpVector);
    }
    const float Blend=ReducedMotion?1.f:1.f-FMath::Exp(-(ShowingRoute?3.f:Overview?1.65f:Step==7?3.6f:8.f)*Dt);
    const auto Pos=Camera->GetFocus();
    if(FVector::Dist2D(Pos,Goal)>.5 || FMath::Abs(Camera->GetViewWidth()-Width)>.5)
    {
        Camera->Zoom(FMath::Lerp(Camera->GetViewWidth(),Width,Blend)/Camera->GetViewWidth());
        Camera->LookAtPoint(FMath::Lerp(Pos,Goal,double(Blend)));
    }
}
