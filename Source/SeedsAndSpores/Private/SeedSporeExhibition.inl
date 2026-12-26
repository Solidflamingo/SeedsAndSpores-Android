// These are placements only. Pathfinding, targeting, attacks, deaths and sound are live.
void ASeedSporeDefenseGameMode::PlantExhibition(bool Welcome)
{
    const FVector Start=SeedSporeBoard::Snap(ActiveRoute[1])-FVector(Welcome?12.:6.,0.,0.)*SeedSporeBoard::Cell;
    // Two mirrored coils share the throat of the central garden. Each bug
    // has to wind into a hut and back through the same battery to leave.
    static const char* const Layout[]={
        ".#########..........",
        ".#.......#..........",
        ".#.#####.#..........",
        ".#.#.....#########..",
        ".#.#.....#.#.#...#..",
        ".#.#######.#####.#..",
        ".#.........#...#.#..",
        ".#########.#.#.#.#..",
        "...........#.#.#.#..",
        "##########.#.#.#.###",
        ".........#.#.#.#.#.#",
        ".........#.#.#.#.#.#",
        ".#########...#...#.#",
        ".#.........###.#.#.#",
        ".#.#########.###....",
        ".#.#.....#.........#",
        ".#.#.....########..#",
        ".#.#####.#.........#",
        ".#.......#......####",
        ".#########..........",
    };
    const TMap<FIntPoint,FString> Flowers={
        {{-2,-1},TEXT("h03Z")},{{1,-1},TEXT("h02U")},{{4,0},TEXT("h035")},
        {{-2,2},TEXT("h02R")},{{1,2},TEXT("h02W")},{{4,2},TEXT("h02K")},
        {{-1,4},TEXT("h033")},{{2,4},TEXT("h02Y")},{{4,4},TEXT("h02P")},
        {{-3,6},TEXT("h02V")},{{0,6},TEXT("h035")},{{3,6},TEXT("h03W")},
        {{4,7},TEXT("h02U")},{{6,3},TEXT("h02R")},{{6,5},TEXT("h02P")},
        {{6,7},TEXT("h02K")},{{8,4},TEXT("h03Z")},{{8,6},TEXT("h033")},
        {{8,8},TEXT("h02W")},{{10,5},TEXT("h035")},{{10,7},TEXT("h02P")},
        {{-1,9},TEXT("h02Y")},{{2,9},TEXT("h02V")},{{4,9},TEXT("h02P")},
        {{6,10},TEXT("h030")},{{8,11},TEXT("h02U")},{{-2,11},TEXT("h033")},
        {{1,11},TEXT("h02W")},{{4,11},TEXT("h03Z")},{{4,13},TEXT("h02U")},
        {{-2,14},TEXT("h02R")},{{1,14},TEXT("h035")},{{12,8},TEXT("h03W")},
        {{12,5},TEXT("h031")},{{10,2},TEXT("h02V")},{{12,2},TEXT("h02U")}
    };
    // Two offset garden spirals, with a shared switchback between huts two and three.
    // Coordinates are relative to the first hut. Keep the spawn lane clear.
    static const char* const Walk[]={
        "...##########....##########....",
        "...#........#....#........#....",
        "...#..####..#....#..####..#....",
        ".........#..#..........#..#....",
        "......#..#..#######.#..#..#....",
        "...####..#..........#..####....",
        "...#.....############.....#....",
        "...#..##............####..#....",
        "...#..#..####..####....#..#....",
        "...#..#..#........#....#..#....",
        "...#..#..#.######.###..#..#....",
        "...####..#.#....#......####....",
        ".........#.#.##.######.........",
        "...#######.#.##........####....",
        "...#.......#.###########..#....",
        "...#..#..#.#..............#....",
        "...#..####.###########.####....",
        "...#.......#.........#.........",
        "...#########..#####..#........."
    };
    static const TCHAR* const BorderPlants[]={TEXT("h02R"),TEXT("h02U"),TEXT("h035"),TEXT("h02V"),TEXT("h02W"),
        TEXT("h03W"),TEXT("h033"),TEXT("h02K"),TEXT("h03Z"),TEXT("h02P"),TEXT("h030"),TEXT("h02Y")};
    int Beds=0,Plots=0;
    // The board is empty. Validate the fixed layout in one path search rather
    // than recomputing all six legs after each of two hundred hedge placements.
    TArray<FVector> Sites;
    TArray<FIntPoint> Offsets;
    for(int Y=-3;Y<=(Welcome?15:16);++Y)for(int X=-6;X<=(Welcome?24:14);++X)
    {
        if(Welcome?(Walk[Y+3][X+6]!='#'):(X==-6?Y!=6:Layout[Y+3][X+5]!='#'))continue;
        const auto At=Start+FVector(X,Y,0)*SeedSporeBoard::Cell;
        const FIntPoint Tile(FMath::RoundToInt32(At.X/SeedSporeBoard::Cell),FMath::RoundToInt32(At.Y/SeedSporeBoard::Cell));
        if(NoPlant.Contains(Tile) || Rim.Contains(Tile) || !GardenBounds.ExpandBy(-85).IsInsideXY(At))continue;
        Sites.Add(At);
        Offsets.Add(FIntPoint(X,Y));
    }
    TArray<FVector> Trial;
    const bool AllOpen=FindPath(Trial,nullptr,nullptr,nullptr,Sites);
    for(int I=0;I<Sites.Num();++I)
    {
        const auto At=Sites[I];
        const int X=Offsets[I].X,Y=Offsets[I].Y;
        FString Why;
        if(!AllOpen && !CanPlaceTower({},At,Why))continue;
        auto* Bed=GetWorld()->SpawnActor<ASeedSporeTower>(At,FRotator::ZeroRotator);
        if(!Bed)continue;
        if(Welcome)
        {
            if(Plots++%4==1)
            {
                InitializeTowerFromRecord(Bed,BorderPlants[(Beds*7+Y+3)%UE_ARRAY_COUNT(BorderPlants)]);
                ++Beds;
            }
            else MakeRock(Bed);
        }
        else if(const auto* Flower=Flowers.Find(FIntPoint(X,Y)))
        {
            InitializeTowerFromRecord(Bed,*Flower);
            ++Beds;
        }
        else MakeRock(Bed);
    }
    RefreshPath();
    UE_LOG(LogTemp,Display,TEXT("Exhibition beds=%d hedges=%d route=%d"),Beds,Rocks.Num(),Ground.Num());
}

void ASeedSporeDefenseGameMode::AddExhibitionBug(int32 Waypoint)
{
    if(!Ground.IsValidIndex(Waypoint+1) || !CurrentUnitData.IsValid())return;
    auto* Bug=GetWorld()->SpawnActor<ASeedSporeCreep>(Ground[Waypoint],FRotator::ZeroRotator);
    if(!Bug)return;
    Bug->InitializeCreep(*CurrentUnitData,Ground);
    Bug->SetActorLocation(Ground[Waypoint]);
    Bug->NextWaypoint=Waypoint+1;
    Bug->NextCheckpoint=1;
    for(const int32 Check:ExhibitionChecks)
        if(Waypoint>=Check)++Bug->NextCheckpoint;
    ++ActiveCreeps;
}

void ASeedSporeDefenseGameMode::StartExhibition(bool Welcome)
{
    if(ExhibitionWave || !bSchool || !InBuildPhase() || !DataSubsystem.IsValid() || ActiveRoute.Num()<3)return;
    // Ground waves showcase the extra distance through the coils. Wave 40 flies over them.
    const int32 Wave=Welcome?37:39;
    const auto* Row=DataSubsystem->GetWaveRecord(Wave-1);
    if(!Row)return;
    ClearBeds();
    PlantExhibition(Welcome);
    ExhibitionWave=Wave;
    CurrentUnitData=Row->GetObjectField(TEXT("standard"));
    ExhibitionChecks.Reset();
    int32 Check=1;
    for(int32 I=0;I<Ground.Num() && Check<ActiveRoute.Num()-1;++I)
        if(SeedSporeBoard::Snap(Ground[I])==SeedSporeBoard::Snap(ActiveRoute[Check]))
        {
            ExhibitionChecks.Add(I);
            ++Check;
        }
    const int32 Limit=FMath::Min(Ground.Num()-2,ExhibitionChecks.IsValidIndex(2)?ExhibitionChecks[2]+10:96);
    CombatSpeed=1;
    ActiveCreeps=ExhibitionCursor=0;
    SpawnTimer=.45f;
    CombatRemainder=0;
    bIntermission=false;
    for(int32 J=1;J<Limit;J+=FMath::Max(2,(Limit+31)/32))AddExhibitionBug(J);
    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->SetBossMusic(true);
}

// Retain the five real placements from the first-roll lesson. Only the spawner
// changes. Exhibition damage, leaks and rewards never reach the guided run.
void ASeedSporeDefenseGameMode::DemonstrateDefence()
{
    if(!TeachingRoll || !InBuildPhase() || !WaveReady || !DataSubsystem.IsValid())return;
    const auto* Row=DataSubsystem->GetWaveRecord(TeachingRoll==2?4:0);
    if(!Row)return;
    const int Hut=Ground.IndexOfByPredicate([&](const FVector& P){
        return SeedSporeBoard::Snap(P)==SeedSporeBoard::Snap(ActiveRoute[1]);
    });
    if(Hut<1)return;
    ExhibitionWave=TeachingRoll==2?5:1;
    CurrentUnitData=Row->GetObjectField(TEXT("standard"));
    ExhibitionChecks.Reset();
    ExhibitionChecks.Add(Hut);
    ActiveCreeps=0;
    CombatRemainder=0;
    CombatSpeed=2;
    SpawnTimer=.9f;
    bIntermission=false;
    WaveReady=false;
    if(TeachingRoll==2)AddExhibitionBug(Hut+3);
    AddExhibitionBug(Hut+1);
    AddExhibitionBug(Hut-1);
    AddExhibitionBug(0);
}

void ASeedSporeDefenseGameMode::StopDemoBugs()
{
    for(TActorIterator<ASeedSporeCreep> It(GetWorld());It;++It)It->Destroy();
    ActiveCreeps=0;
    ExhibitionChecks.Reset();
    ExhibitionWave=0;
    CurrentUnitData.Reset();
}

void ASeedSporeDefenseGameMode::NextTeachingRoll()
{
    StopDemoBugs();
    TeachingRoll=2;
    WaveReady=false;
    CoachPlant.Reset();
    PrepareRound();
}

void ASeedSporeDefenseGameMode::DemonstrateGrove()
{
    StopDemoBugs();
    TeachingRoll=3;
    ExhibitionWave=1;
    CombatSpeed=2;
    CombatRemainder=0;
    bIntermission=false;
    CurrentUnitData=DataSubsystem->GetWaveRecord(0)->GetObjectField(TEXT("standard"));
    const int32 Start=FMath::Max(0,Ground.Num()-7);
    for(int32 J=1;J+1<ActiveRoute.Num();++J)
        ExhibitionChecks.Add(Ground.IndexOfByPredicate([&](const FVector& P){
            return SeedSporeBoard::Snap(P)==SeedSporeBoard::Snap(ActiveRoute[J]);
        }));
    AddExhibitionBug(Start);
}

void ASeedSporeDefenseGameMode::LeaveWelcome()
{
    if(!bSchool && !TeachingRoll)return;
    TeachingRoll=0;
    ExhibitionWave=0;
    ExhibitionChecks.Reset();
    ResetRun();
}
