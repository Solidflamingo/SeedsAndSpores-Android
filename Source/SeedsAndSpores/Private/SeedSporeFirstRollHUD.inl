// Only the board, world-space teaching cues and a caption are visible.
const bool FirstRoll=PC->TourTime>=0 && PC->TourPage==ASeedSporeDefenseController::PlantTour;
const bool FirstDefence=PC->TourTime>=0 && PC->TourPage==ASeedSporeDefenseController::DefenceTour;
if(FirstRoll || FirstDefence)
{
    const int Planted=5-M->GetRollsLeft();
    const bool Chosen=Planted==5 && M->CoachPlant.IsValid();
    const auto Unit=SeedSporeBoard::Cell;
    const auto Middle=SeedSporeBoard::Snap(M->GetActiveRoute()[1]+FVector(-1,4,0)*Unit);
    const double Beat=PC->ReducedMotion?0.:.5+.5*sin(Age*5.);
    if(FirstRoll && !Chosen)
    {
        // Outline the five actual buildable tiles. The active tile fills next.
        for(int J=Planted;J<5;++J)
        {
            const FVector Site=Middle+FVector(J-2,0,0)*Unit;
            const auto A=Screen(Site-FVector(.46,.46,0)*Unit);
            const auto B=Screen(Site+FVector(.46,.46,0)*Unit);
            const bool Hot=J==Planted;
            const auto Tint=Gold.CopyWithNewOpacity(Hot?1.f:.74f);
            MenuRound(A.X,A.Y,B.X-A.X,B.Y-A.Y,6,Hot?Gold.CopyWithNewOpacity(.40f):Ink.CopyWithNewOpacity(.16f));
            Line(A,{B.X,A.Y},Tint,3);
            Line({B.X,A.Y},B,Tint,3);
            Line(B,{A.X,B.Y},Tint,3);
            Line({A.X,B.Y},A,Tint,3);
            if(Hot)
            {
                const float Size=FMath::Min(62.,(B.Y-A.Y)*.68);
                Art(TEXT("Sprig"),(A.X+B.X-Size)*.5,(A.Y+B.Y-Size)*.5,Size,Size);
            }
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
        Label(Middle+FVector(Unit,0,0),Chosen?TEXT("Bluebell"):TEXT("Keep Bluebell"),Gold);
        if(Chosen && Age>6.1f)Label(Middle-FVector(Unit,0,0),TEXT("Hedge"),Mint);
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
    const bool CanAdvance=FirstRoll?Chosen && Age>=6.55f:Age>=3.5f;
    const float Span=CanAdvance?W-314:W-76;
    FString Lead,Body;
    if(FirstDefence)
    {
        Lead=TEXT("Your seeds shoot at bugs automatically!");
        Body=TEXT("Ground bugs go around hedges. That gives your seeds more time to protect the grove.");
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
    const float Cover=FMath::Max(1.f-FMath::SmoothStep(0.f,.38f,Age),FMath::SmoothStep(0.f,.32f,PC->TourFade));
    if(Cover>0 && !PC->ReducedMotion)Rect(Left,Top,ShadeWidth,ShadeHeight,Ink.CopyWithNewOpacity(Cover));
    return;
}
