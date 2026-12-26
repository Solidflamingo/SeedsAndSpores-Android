// Only the board, world-space teaching cues and a caption are visible.
using Tour=ASeedSporeDefenseController;
const bool More=PC->TourPage==Tour::SecondRollTour || PC->TourPage==Tour::MazeTour;
const bool FirstRoll=PC->TourPage==Tour::PlantTour || PC->TourPage==Tour::SecondRollTour;
const bool FirstDefence=PC->TourPage==Tour::DefenceTour || PC->TourPage==Tour::MazeTour;
const bool GroveView=PC->TourPage==Tour::GroveTour;
if(Opening && (FirstRoll || FirstDefence || GroveView))
{
    const int Planted=5-M->GetRollsLeft();
    const bool Chosen=Planted==5 && M->CoachPlant.IsValid();
    const auto Unit=SeedSporeBoard::Cell;
    const auto Middle=SeedSporeBoard::Snap(M->GetActiveRoute()[1]+(More?FVector(2,7,0):FVector(-1,4,0))*Unit);
    const double Beat=PC->ReducedMotion?0.:.5+.5*sin(Age*5.);
    if(FirstRoll && !Chosen)
    {
        // Outline the five actual buildable tiles. The active tile fills next.
        for(int J=Planted;J<5;++J)
        {
            FVector Site=Middle+FVector(J-2,0,0)*Unit;
            Site.Z=SeedSporeBoard::SoilZ+Unit*.031;
            const double R=Unit*.5;
            const FVector2D P[]={Screen(Site+FVector(-R,-R,0)),Screen(Site+FVector(R,-R,0)),
                Screen(Site+FVector(R,R,0)),Screen(Site+FVector(-R,R,0))};
            const bool Hot=J==Planted;
            FCanvasTileItem White(FVector2D::ZeroVector,FVector2D(1,1),FLinearColor::White);
            for(int I=1;I<=2;++I)
            {
                FCanvasTriangleItem Fill(P[0]*S,P[I]*S,P[I+1]*S,White.Texture);
                Fill.BlendMode=SE_BLEND_Translucent;
                Fill.SetColor(Hot?Gold.CopyWithNewOpacity(.23f):Ink.CopyWithNewOpacity(.16f));
                Canvas->DrawItem(Fill);
            }
            for(int I=0;I<4;++I)Line(P[I],P[(I+1)%4],Gold.CopyWithNewOpacity(Hot?1.f:.74f),Hot?3:2);
            if(Hot)PlantMarker(Site);
        }
    }
    if(FirstRoll && Planted==5)
    {
        auto Label=[&](FVector Spot,const TCHAR* Name,FLinearColor Tint)
        {
            const auto At=Screen(Spot);
            const float Bottom=At.Y-FMath::Min(153.,(Screen(Spot)-Screen(Spot-FVector(0,1,0)*Unit)).Size()*.75)-9;
            const float TagY=FMath::Max(12.f,Bottom-98);
            MenuRound(At.X-95,TagY,190,48,18,Ink);
            Txt(Name,At.X-91,TagY+8,182,Tint,1.37f,true);
            GuideArrow({At.X,TagY+119+5*Beat},{0,1});
        };
        if(More)Label(Middle-FVector(2*Unit,0,0),Chosen?TEXT("Poppy"):TEXT("Keep Poppy"),Gold);
        else Label(Middle+FVector(Unit,0,0),Chosen?TEXT("Bluebell"):TEXT("Keep Bluebell"),Gold);
        if(!More && Chosen && Age>7.1f)Label(Middle-FVector(Unit,0,0),TEXT("Hedge"),Mint);
    }
    if(FirstDefence)
    {
        // Use the pathfinder, including diagonal steps around the end of the hedge.
        const double Spacing=FMath::Clamp(double(Unit*AxisX.Size())*.78,52.,86.);
        TArray<FVector2D,TInlineAllocator<10>> BugPixels;
        for(TActorIterator<ASeedSporeCreep> It(GetWorld());It;++It)
            BugPixels.Add(Screen(It->GetActorLocation()));
        double Offset=PC->ReducedMotion?0.:FMath::Fmod(Age*36.,Spacing);
        for(int J=1;J<M->Ground.Num();++J)
        {
            const auto A=Screen(M->Ground[J-1]),B=Screen(M->Ground[J]);
            const auto Dir=(B-A).GetSafeNormal();
            const double Span=(B-A).Size();
            for(;Offset<Span;Offset+=Spacing)
            {
                const auto Q=A+Dir*Offset;
                if(Q.X<18 || Q.X>W-18 || Q.Y<20 || Q.Y>Foot-26)continue;
                if(FVector2D::Distance(Q,Screen(M->HutCenter(1)))<Unit*AxisX.Size()*1.12)continue;
                if(BugPixels.ContainsByPredicate([&](FVector2D At){return (At-Q).SizeSquared()<FMath::Square(32.);}))continue;
                PathArrow(Q,Dir,Cream,1.18f);
            }
            Offset-=Span;
        }
    }
    const bool Lost=GroveView && M->GetLives()<25;
    const float SinceLoss=GetWorld()->GetTimeSeconds()-M->HeartChangedAt;
    if(GroveView)
    {
        const auto Heart=Screen(M->HeartBase+FVector(0,-2.58,.49)*Unit);
        const float Y=FMath::Max(38.f,float(Heart.Y));
        MenuRound(Heart.X-60,Y-29,120,58,26,Gold);
        MenuRound(Heart.X-58,Y-27,116,54,24,Ink);
        Art(TEXT("Heart"),Heart.X-46,Y-17,34,34);
        Txt(FString::FromInt(M->GetLives()),Heart.X-9,Y-18,60,Lost?Gold:Cream,1.85f,true);
        if(Lost && SinceLoss<1.55f)
            Txt(TEXT("-1"),Heart.X+61,Y-18-(PC->ReducedMotion?0:14*SinceLoss),66,
                FLinearColor(1,.25f,.14f,1-FMath::SmoothStep(.85f,1.55f,SinceLoss)),1.98f,true);
    }
    const bool CanAdvance=FirstRoll?Chosen && Age>=7.55f:GroveView?(Lost && SinceLoss>.95f):Age>=(More?5.f:3.5f);
    const float Span=CanAdvance?W-314:W-76;
    FString Lead,Body;
    if(GroveView)
    {
        Lead=TEXT("Each animal is one life");
        Body=Lost?TEXT("That bug cost us one life. If we lose every animal, the game ends."):
            TEXT("Watch the bug on the path. What happens if it reaches the grove?");
    }
    else if(More && FirstDefence)
    {
        Lead=TEXT("Now we've made a maze!");
        Body=TEXT("Follow the arrows. Bugs go right, then left, giving both seeds more time to shoot.");
    }
    else if(More && Chosen)
    {
        Lead=TEXT("Poppy joins Bluebell!");
        Body=TEXT("Four new hedges block the shortcut. Let's see where the bugs go now.");
    }
    else if(More)
    {
        Lead=Planted==5?TEXT("Let's keep Poppy!"):TEXT("Next round, five more seeds");
        Body=Planted==5?TEXT("The other four will grow into hedges."):TEXT("We left a gap on the right last time. Now we'll leave one on the left.");
    }
    else if(FirstDefence)
    {
        Lead=TEXT("Your seeds shoot at bugs automatically!");
        Body=TEXT("Bugs visit each hut on their way to the grove. See how the hedges send them right?");
    }
    else if(Chosen)
    {
        Lead=TEXT("Bluebell is ours!");
        Body=TEXT("You keep one seed each round. The other four grow into hedges.");
    }
    else if(Planted==5)
    {
        Lead=TEXT("We get to keep one seed");
        Body=TEXT("Watch us pick Bluebell, the blue seed on the path.");
    }
    else
    {
        Lead=TEXT("Each round, plant 5 random seeds");
        Body=TEXT("Watch the gardener plant all five. That's one roll!");
    }
    Txt(Lead,38,Foot+14,Span,Gold,2.01f);
    Txt(Body,38,Foot+65,Span,Cream,1.42f);
    if(CanAdvance)
    {
        const float BX=W-246,BY=Foot+23;
        const bool Over=PC->TourFade<0.f && Hit(97+PC->TourPage,BX,BY,219,72);
        LeafKey(3,BX,BY,219,72,Over);
        ButtonText(TEXT("Next"),BX+5,BY+20,209,Ink,1.64f,true);
    }
#if WITH_EDITOR
    if(CanAdvance && PC->TourFade<0 && (FParse::Param(FCommandLine::Get(),TEXT("GardenLessonCheck")) ||
        FParse::Param(FCommandLine::Get(),TEXT("GardenMenuCheck"))))PC->ClickCommand(97+PC->TourPage,{});
#endif
    const float Cover=FMath::Max(1.f-FMath::SmoothStep(0.f,.38f,Age),FMath::SmoothStep(0.f,.32f,PC->TourFade));
    if(Cover>0 && !PC->ReducedMotion)Rect(Left,Top,ShadeWidth,ShadeHeight,Ink.CopyWithNewOpacity(Cover));
    return;
}
