#include "SeedSporeDefenseGameMode.h"
#if !UE_BUILD_SHIPPING
#include "SeedSporeDefenseActors.h"
#include "SeedSporeAudioSubsystem.h"
#include "SeedSporeDataSubsystem.h"
#include "SeedSporeBoard.h"
#include "Engine/StaticMeshActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonSerializer.h"

// Staged defense for visual testing. All placements go through the normal legality
// check. The wave, creep movement, shots and damage use the live game systems.
ASeedSporeTower* ASeedSporeDefenseGameMode::PreviewMaze()
{
    const FVector Start=SeedSporeBoard::Snap(FullGrove()?ActiveRoute[1]:ActiveRoute[0]);
    // A staged late-game example for the tutorial film, rendered through the game camera.
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenGraduation")))
    {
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
        const bool Welcome=FParse::Param(FCommandLine::Get(),TEXT("GardenWelcome"));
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
        for(int Y=-3;Y<=(Welcome?15:16);++Y)for(int X=-6;X<=(Welcome?24:14);++X)
        {
            if(Welcome?(Walk[Y+3][X+6]!='#'):(X==-6?Y!=6:Layout[Y+3][X+5]!='#'))continue;
            const auto At=Start+FVector(X,Y,0)*SeedSporeBoard::Cell;
            FString Why;
            if(!CanPlaceTower({},At,Why))
            {
                UE_LOG(LogTemp,Warning,TEXT("Skipped film tile %d,%d %s"),X,Y,*Why);
                continue;
            }
            auto* Bed=GetWorld()->SpawnActor<ASeedSporeTower>(At,FRotator::ZeroRotator);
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
        ModeName=TEXT("Classic");FinalWave=42;CurrentWaveNumber=Welcome?36:38;CurrentWaveIndex=CurrentWaveNumber-1;
        RollsLeft=0;WaveReady=true;QuickGuide=WaitingForGarden=false;
        BeginDefense();
        IntroLeft=0;CombatSpeed=1;
        // Spread several groups through the route so the viewer sees multiple turns at once.
        const int End=Ground.IndexOfByPredicate([&](auto P){return FVector::Dist2D(P,ActiveRoute[2])<8;});
        const int First=Ground.IndexOfByPredicate([&](auto P){return FVector::Dist2D(P,ActiveRoute[1])<8;});
        UE_LOG(LogTemp,Display,TEXT("Film routes first=%d second=%d"),First,End);
        int Checkpoint=1;
        for(int J=3;J<(Welcome?Ground.Num()-15:End+45) && J+1<Ground.Num();J+=3)
        {
            auto* Bug=GetWorld()->SpawnActor<ASeedSporeCreep>(Ground[J],FRotator::ZeroRotator);
            Bug->InitializeCreep(*CurrentUnitData,Ground);
            Bug->SetActorLocation(Ground[J]);
            Bug->SetActorScale3D(Bug->GetActorScale3D()*(1.48/1.20));
            Bug->NextWaypoint=J+1;
            if(Welcome)
            {
                for(int Step=J-2;Step<=J && ActiveRoute.IsValidIndex(Checkpoint);++Step)
                    if(SeedSporeBoard::Snap(Ground[Step])==SeedSporeBoard::Snap(ActiveRoute[Checkpoint]))++Checkpoint;
                Bug->NextCheckpoint=Checkpoint;
            }
            else Bug->NextCheckpoint=J<First?1:J<End?2:3;
            ++ActiveCreeps;
        }
        UE_LOG(LogTemp,Display,TEXT("Graduation wave=%d beds=%d hedges=%d bugs=%d second=%d"),CurrentWaveNumber,Beds,Rocks.Num(),ActiveCreeps,End);
        return nullptr;
    }
    const int32 InitialLength=Ground.Num();
    const TMap<FIntPoint,FString> Towers={
        {{3,-2},TEXT("h00T")},{{3,1},TEXT("h01O")},{{3,4},TEXT("h03W")},
        {{7,0},TEXT("h02U")},{{7,3},TEXT("h05E")},{{7,6},TEXT("h018")},
        {{11,-2},TEXT("h032")},{{11,1},TEXT("h04Y")},{{11,4},TEXT("h02P")},
        {{15,0},TEXT("h05F")},{{15,3},TEXT("h01B")},{{15,6},TEXT("h029")},
        {{5,8},TEXT("h016")},{{10,8},TEXT("h03U")},{{0,8},TEXT("h015")}
    };
    ASeedSporeTower* Focus=nullptr;
    for(int X=-2;X<=15;X++)for(int Y=-4;Y<=8;Y++)
    {
        if(!(X==-2 || Y==-4 || Y==8 || ((X==3 || X==11) && Y<=5) ||
                ((X==7 || X==15) && Y>=-1)))continue;
        FVector Spot=Start+FVector(SeedSporeBoard::Cell*X,SeedSporeBoard::Cell*Y,0);
        FString Issue;
        if(!CanPlaceTower(FString(),Spot,Issue))
        {
            UE_LOG(LogTemp,Display,TEXT("Maze skipped %d %d %s"),X,Y,*Issue);
            continue;
        }
        auto* Plant=GetWorld()->SpawnActor<ASeedSporeTower>(Spot,FRotator::ZeroRotator);
        if(const auto* Id=Towers.Find(FIntPoint(X,Y)))
        {
            InitializeTowerFromRecord(Plant,*Id);
            if(*Id==TEXT("h04Y"))Focus=Plant;
        }
        else MakeRock(Plant);
    }
    RefreshPath();
    UE_LOG(LogTemp,Display,TEXT("GardenCheck maze route %d to %d"),InitialLength,Ground.Num());
    ModeName=TEXT("Race");
    FinalWave=50;
    QualityLevel=8;
    const auto ClearPath=Ground;
    const TCHAR* Patches[]={TEXT("n001"),TEXT("n000"),TEXT("n002"),TEXT("n008"),TEXT("n005"),TEXT("n009"),TEXT("n004")};
    for(int I=0;I<7;I++)
    {
        const int Point=3+I*5;
        if(!Ground.IsValidIndex(Point))break;
        auto* Patch=GetWorld()->SpawnActor<ASeedSporeTower>(SeedSporeBoard::Snap(Ground[Point]),FRotator::ZeroRotator);
        InitializeTowerFromRecord(Patch,Patches[I]);
    }
    RefreshPath();
    UE_LOG(LogTemp,Display,TEXT("GardenCheck spore route unchanged=%d"),Ground==ClearPath);
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenDense")))
    {
        // Late Classic stress fixture. Use real recipe components and legal build sites.
        TArray<FString> Pool;
        for(int J=0;J<DataSubsystem->GetRecipeCount();++J)
        {
            const auto* Recipe=DataSubsystem->GetRecipeRecord(J);
            if(Recipe->GetStringField(TEXT("category"))!=TEXT("Special gem"))continue;
            TArray<FString> Parts;
            Recipe->TryGetStringArrayField(TEXT("required"),Parts);
            for(const auto& Part:Parts) Pool.AddUnique(Part);
        }
        int Added=0;
        for(int Col:{2,6,10,14,1,5,9,13,12,4,8})for(int Row=-3;Row<=7 && Added<32;++Row)
        {
            const FVector Spot=Start+FVector(Col,Row,0)*SeedSporeBoard::Cell;
            FString Issue;
            if(Pool.IsEmpty() || !CanPlaceTower({},Spot,Issue)) continue;
            auto* Plant=GetWorld()->SpawnActor<ASeedSporeTower>(Spot,FRotator::ZeroRotator);
            if(InitializeTowerFromRecord(Plant,Pool[Added%Pool.Num()]))Plant->InheritKills((Added++*17)%129);
            else Plant->Destroy();
        }
        RefreshPath();
        ModeName=TEXT("Classic");
        FinalWave=42;
        Gold=635;
        CurrentWaveNumber=FParse::Param(FCommandLine::Get(),TEXT("GardenDenseFinal"))?41:37;
        CurrentWaveIndex=CurrentWaveNumber-1;
        RollsLeft=0;
        WaveReady=true;
        UE_LOG(LogTemp,Display,TEXT("Dense maze extra=%d pool=%d hedges=%d path=%d"),Added,Pool.Num(),Rocks.Num(),Ground.Num());
        return Focus;
    }
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenCrowd")))
    {
        // Put the first few barrages and splash attacks in view of the wave spawn.
        const TCHAR* Mix[]={TEXT("h00W"),TEXT("h01A"),TEXT("h005"),TEXT("h03Y"),TEXT("h04Z"),TEXT("h03X"),
                            TEXT("h00H"),TEXT("h05E"),TEXT("h01B"),TEXT("h054"),TEXT("h03T"),TEXT("h05F")};
        int Added=0;
        for(int X=-5;X<12 && Added<35;++X)for(int Y:{1,-1,2,-2,3,-3,4,5,6,7})
        {
            if(Added>=35)break;
            const FVector At=Start+FVector(X,Y,0)*SeedSporeBoard::Cell;
            FString Reason;
            if(!CanPlaceTower({},At,Reason))continue;
            auto* P=GetWorld()->SpawnActor<ASeedSporeTower>(At,FRotator::ZeroRotator);
            if(InitializeTowerFromRecord(P,Mix[Added%UE_ARRAY_COUNT(Mix)]))++Added;
            else P->Destroy();
        }
        RefreshPath();
        UE_LOG(LogTemp,Display,TEXT("GardenCrowd added=%d path=%d"),Added,Ground.Num());
    }
#endif
    CurrentWaveIndex=47;
    RollsLeft=0;
    StartNextWave();
    return Focus;
}

// This temporary lineup only exists in an opt in visual test after the first wave.
void ASeedSporeDefenseGameMode::PreviewCast(FVector Center,int32 Sheet)
{
    for(auto Old:CastPlants)if(Old.IsValid())Old->Destroy();
    CastPlants.Reset();
    CastSheet=Sheet;
    CastCenter=Center;
    auto Place=[&](const FString& Id,double X,double Y)
    {
        auto* Plant=GetWorld()->SpawnActor<ASeedSporeTower>(Center+FVector(X,Y,0),FRotator::ZeroRotator);
        if(Plant && InitializeTowerFromRecord(Plant,Id))CastPlants.Add(Plant);
    };
    if(Sheet>=40)
    {
        const TCHAR* Crops[]={TEXT("e000"),TEXT("e001"),TEXT("e002"),TEXT("e003"),TEXT("e004"),TEXT("e005"),
            TEXT("h04Y"),TEXT("h04W"),TEXT("h02N"),TEXT("h057"),TEXT("h04V"),TEXT("h05C"),
            TEXT("h00Y"),TEXT("h03V"),TEXT("h00T"),TEXT("h03W"),TEXT("h04S"),TEXT("h05B")};
        const TCHAR* Spores[]={TEXT("n000"),TEXT("n001"),TEXT("n002"),TEXT("n003"),TEXT("n004"),TEXT("n005"),
            TEXT("n008"),TEXT("n009"),TEXT("n00A"),TEXT("n00C"),TEXT("n00E"),TEXT("n00F")};
        if(Sheet==42)return;
        for(int I=0;I<(Sheet==40?18:12);++I)
            Place(Sheet==40?Crops[I]:Spores[I],(I%6-2)*SeedSporeBoard::Cell,(I/6-1)*SeedSporeBoard::Cell);
        return;
    }
    if(Sheet==0 || Sheet==1)
    {
        const TArray<FString> Families={TEXT("Emerald"),TEXT("Amethyst"),TEXT("Ruby"),TEXT("Sapphire"),
            TEXT("Aquamarine"),TEXT("Diamond"),TEXT("Opal"),TEXT("Topaz")};
        const TArray<FString> Levels={TEXT("Chipped"),TEXT("Flawed"),TEXT("Normal"),TEXT("Flawless"),TEXT("Perfect"),TEXT("Great")};
        auto* Data=DataSubsystem.Get();
        for(auto Id:Data->GetTowerIds())
        {
            const auto* Entry=Data->FindTowerRecord(Id);
            int Row=Families.IndexOfByKey(Entry->GetStringField(TEXT("family")))-4*Sheet;
            int Col=Levels.IndexOfByKey(Entry->GetStringField(TEXT("grade")));
            if(Col>=0 && Row>=0 && Row<4) Place(Id,(Col-2.5)*377+152,(Row-1.5)*428+127);
        }
        return;
    }
    if(Sheet==8)
    {
        auto* Data=DataSubsystem.Get();
        for(int I=0;I<Data->GetRecipeCount();++I)
        {
            const auto* Row=Data->GetRecipeRecord(I);
            if(Row->GetStringField(TEXT("id"))!=TEXT("h01O"))continue;
            TArray<FString> Needs;
            Row->TryGetStringArrayField(TEXT("required"),Needs);
            for(int J=0;J<Needs.Num();J++)Place(Needs[J],(J-1)*470,-227);
            break;
        }
        const TCHAR* History[]={TEXT("h01O"),TEXT("h02U"),TEXT("h05E"),TEXT("h04Y")};
        for(int J=0;J<4;J++)Place(History[J],(J-1.5)*453,487);
        return;
    }
    if(Sheet==4 || Sheet==5)
    {
        // Each row follows three real upgrade links.
        const TCHAR* Routes[]={
            TEXT("h01O"),TEXT("h02U"),TEXT("h05E"),TEXT("h04Y"),
            TEXT("h01B"),TEXT("h02W"),TEXT("h05D"),TEXT("h05G"),
            TEXT("h01N"),TEXT("h02V"),TEXT("h058"),TEXT("h05B"),
            TEXT("h02K"),TEXT("h059"),TEXT("h05A"),TEXT("h05F"),
            TEXT("h04X"),TEXT("h053"),TEXT("h054"),TEXT("h055"),
            TEXT("h02P"),TEXT("h04T"),TEXT("h04W"),TEXT("h05C")};
        for(int I=0;I<12;I++)Place(Routes[12*(Sheet-4)+I],(I%4-1.5)*538,(I/4-1)*581+130);
        return;
    }
    if(Sheet==6 || Sheet==7)
    {
        // Remaining upgrades, grouped from early to late.
        const TCHAR* Forms[]={
            TEXT("h02M"),TEXT("h02O"),TEXT("h03Y"),TEXT("e006"),TEXT("h03Z"),
            TEXT("h02L"),TEXT("h02J"),TEXT("h033"),TEXT("h04U"),
            TEXT("h035"),TEXT("h041"),TEXT("h02N"),TEXT("h02R"),
            TEXT("h02Q"),TEXT("h056"),TEXT("h052"),TEXT("h04A"),
            TEXT("h04V"),TEXT("hatw"),TEXT("h050"),TEXT("h04Z"),
            TEXT("n00H"),TEXT("h051"),TEXT("h04S"),TEXT("h057")};
        for(int I=Sheet==6?0:13;I<(Sheet==6?13:25);I++)
        {
            int Row=I<5?0:((I-5)/4+1)%3;
            double Col=I<5?I-2.0:(I-5)%4-1.5;
            Place(Forms[I],Col*530,(Row-1)*581+130);
        }
        return;
    }
    if(Sheet==2 || Sheet==3)
    {
        auto* Data=DataSubsystem.Get();
        int Index=0;
        for(int I=0;I<Data->GetRecipeCount();++I)
        {
            auto Id=Data->GetRecipeRecord(I)->GetStringField(TEXT("id"));
            const bool Hybrid=Data->FindTowerRecord(Id)->GetStringField(TEXT("category"))==TEXT("Special gem");
            if((Sheet==2)==Hybrid)
            {
                const int N=Hybrid && Index<5?5:4;
                const int Row=Hybrid?(Index<5?0:1+(Index-5)/4):Index/4;
                const int Col=Hybrid && Row>0?(Index-5)%4:Index%N;
                Place(Id,(Col-(N-1)*.5)*524,(Row-1)*594+110);
                ++Index;
            }
        }
        return;
    }
    const TCHAR* CastIds[]={TEXT("h015"),TEXT("h018"),TEXT("n000"),TEXT("h016"),TEXT("n004"),
        TEXT("h01B"),TEXT("h04V"),TEXT("h029"),TEXT("n001"),TEXT("n005"),
        TEXT("h004"),TEXT("h002"),TEXT("h005"),TEXT("h001"),TEXT("e000")};
    int32 Index=0;
    for(auto* Id:CastIds)
    {
        Place(Id,(Index%5-2)*365,(Index/5-1)*386+56);
        ++Index;
    }
}

// Standalone, explicitly requested integration check against the unmodified map tables.
void ASeedSporeDefenseGameMode::AuditGarden()
{
    int32 Failed=0;
    auto Check=[&](bool Ok,const FString& Note)
    {
        if(!Ok){++Failed;UE_LOG(LogTemp,Error,TEXT("GardenAudit failed %s"),*Note);}
    };
    TSharedPtr<FJsonObject> Json;
    FString Text;
    FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Data/Gem TD v7.9 data.json")));
    if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Json)||!Json){UE_LOG(LogTemp,Error,TEXT("GardenAudit source file error"));FPlatformMisc::RequestExit(false);return;}
    auto* Data=DataSubsystem.Get();
    for(int32 I=1;I<=8;++I)
    {
        SelectRoute(I);
        FString Why;
        // Check actual traversal instead of assuming a fixed number of cells per lane.
        int NextStop=0;
        for(const auto& Step:Ground)
            if(ActiveRoute.IsValidIndex(NextStop) && SeedSporeBoard::Snap(Step)==SeedSporeBoard::Snap(ActiveRoute[NextStop])) ++NextStop;
        if(FullGrove() && ActiveRoute.Num()==8)
        {
            const int Steps[]={0,6,17,39,50,61,78,86};
            Check(Ground.Num()==87,TEXT("Classic covers 86 tile steps"));
            const auto GridSpan=(GardenBounds.GetSize()-FVector(200.))/SeedSporeBoard::Cell;
            Check(FMath::IsNearlyEqual(GridSpan.X,40.,.01) && FMath::IsNearlyEqual(GridSpan.Y,31.,.01),TEXT("Classic 41 by 32 tiles"));
            for(int X=-3;X<=3;++X)for(int Y=-3;Y<=3;++Y)
                Check(!CanPlaceTower({},HeartBase+FVector(X,Y,0)*SeedSporeBoard::Cell,Why),TEXT("Protected 7x7 Animal Grove"));
            Check(Ground.Num()>85 && SeedSporeBoard::Snap(Ground[85]).Equals(HeartBase-FVector(3*SeedSporeBoard::Cell,0,0),.01),TEXT("Middle tile at grove entrance"));
            Check((ActiveRoute.Last()-ActiveRoute[6]).Equals(FVector(8*SeedSporeBoard::Cell,0,0),.01),TEXT("Straight final approach"));
            for(int K=1;K<ActiveRoute.Num();++K)
            {
                Check(Ground.IsValidIndex(Steps[K]) && Ground[Steps[K]].Equals(ActiveRoute[K],.001),TEXT("Classic checkpoint spacing"));
                if(K==ActiveRoute.Num()-1)continue;
                static const FIntPoint Sides[]={{-1,1},{1,-1},{-1,-1},{-1,1},{1,1},{1,-1}};
                const auto Side=Sides[K-1];
                Check(HutCenter(K).Equals(SeedSporeBoard::Snap(ActiveRoute[K])+FVector(Side.X,Side.Y,0)*(.5*SeedSporeBoard::Cell),.01),TEXT("Court inside turn"));
                for(int X:{0,Side.X})for(int Y:{0,Side.Y})
                    Check(!CanPlaceTower({},ActiveRoute[K]+FVector(X,Y,0)*SeedSporeBoard::Cell,Why),TEXT("Protected hut footprint"));
            }
            Check(!CanPlaceTower({},ActiveRoute[0],Why),TEXT("Protected gate"));
            for(int K=1;K<=4;++K)Check(CanPlaceTower({},Ground[K],Why),TEXT("Four open entrance tiles"));
            Check(!CanPlaceTower({},Ground[5],Why),TEXT("First hut begins after four open tiles"));
        }
        Check(ActiveRoute.Num()==(FullGrove()?8:9) && NextStop==ActiveRoute.Num() && !CanPlaceTower(FString(),ActiveRoute[1],Why),FString::Printf(TEXT("Route %d"),I));
    }
    // Compare mesh type, position, orientation and scale before and after a detour.
    auto PavingSnapshot=[this]()
    {
        TArray<FString> Tiles;
        for(int32 Type=0;Type<3;++Type)
        {
            const auto* Part=Scenery[Type].Get();
            for(int32 Tile=0;Tile<Part->GetInstanceCount();++Tile)
            {
                FTransform Pose;
                Part->GetInstanceTransform(Tile,Pose,true);
                Tiles.Add(FString::FromInt(Type)+Pose.ToString());
            }
        }
        return Tiles;
    };
    for(int32 Lane=1;Lane<=8;++Lane)
    {
        SelectRoute(Lane);
        if(!Ground.IsValidIndex(4)) { Check(false,TEXT("No lane to test")); continue; }
        const auto Initial=Ground;
        const auto Road=PavingSnapshot();
        const int RoadIndex=FullGrove()?2:4;
        if(!Initial.IsValidIndex(RoadIndex)){Check(false,TEXT("Missing road"));continue;}
        const FVector SiteOnRoad=SeedSporeBoard::Snap(Initial[RoadIndex]);
        FString Problem;
        Check(!Rim.IsEmpty() && CanPlaceTower({},SiteOnRoad,Problem),TEXT("Open maze lane"));
        if(!Rim.IsEmpty())
        {
            const auto P=*Rim.begin();
            Check(!CanPlaceTower(FString(),FVector(P.X*SeedSporeBoard::Cell,P.Y*SeedSporeBoard::Cell,10),Problem),TEXT("Permanent edge"));
        }
        Check(!Road.IsEmpty(),TEXT("Empty cobblestones"));
        if(!TryPlaceTower(FString(),SiteOnRoad)) { Check(false,TEXT("Plant on cobbles")); continue; }
        const auto Detour=Ground;
        auto* OnPath=Draft.Last().Get();
        int32 Patches=0;
        for(const auto& Recipe:Json->GetArrayField(TEXT("recipes")))
        {
            auto Id=Recipe->AsObject()->GetStringField(TEXT("id"));
            if(Data->FindTowerRecord(Id)->GetStringField(TEXT("category"))!=TEXT("Slate"))continue;
            Check(InitializeTowerFromRecord(OnPath,Id) && OnPath->IsSpore(),TEXT("Walkable spore ")+Id);
            RefreshPath();
            Check(Ground==Initial && Road==PavingSnapshot(),TEXT("Spore on cobbles ")+Id);
            ++Patches;
        }
        Check(Patches==12,TEXT("All twelve ground spores"));
        UE_LOG(LogTemp,Display,TEXT("SporeCheck lane=%d patches=%d"),Lane,Patches);
        Check(InitializeTowerFromRecord(OnPath,TEXT("h002")),TEXT("Restore seed"));
        RefreshPath();
        Check(Ground==Detour,TEXT("Restored seed blocks again"));
        auto PathLength=[](const TArray<FVector>& Path)
        {
            double Length=0;
            for(int K=1;K<Path.Num();++K)Length+=FVector::Dist2D(Path[K-1],Path[K]);
            return Length;
        };
        int Diagonals=0;
        for(int K=1;K<Detour.Num();++K)
        {
            const auto A=SeedSporeBoard::Snap(Detour[K-1]),B=SeedSporeBoard::Snap(Detour[K]);
            if(A.X==B.X || A.Y==B.Y)continue;
            ++Diagonals;
            Check(FVector(A.X,B.Y,10)!=SiteOnRoad && FVector(B.X,A.Y,10)!=SiteOnRoad,TEXT("Diagonal clears corner"));
        }
        Check(Diagonals>0 && PathLength(Detour)>PathLength(Initial) && !Detour.Contains(Initial[RoadIndex]) && Road==PavingSnapshot(),TEXT("Diagonal detour with fixed road"));
        MakeRock(Draft.Last().Get());
        Draft.Reset();
        RefreshPath();
        Check(Ground==Detour && Road==PavingSnapshot(),TEXT("Rock detour with fixed road"));
        RemoveRock(SiteOnRoad);
        Check(Ground==Initial && Road==PavingSnapshot(),TEXT("Reopen the road without repaving"));
        UE_LOG(LogTemp,Display,TEXT("PavingCheck lane=%d tiles=%d route=%d blocked=%d reopened=%d"),Lane,Road.Num(),Initial.Num(),Detour.Num(),Ground.Num());
        ResetRun();
    }
    SelectRoute(1);
    const FVector Site=SeedSporeBoard::Snap(ActiveRoute[0])+FVector(4,2,0)*SeedSporeBoard::Cell;
    auto Spawn=[&](const FString& Kind,int32 Slot)
    {
        auto* Plant=GetWorld()->SpawnActor<ASeedSporeTower>(Site+FVector(SeedSporeBoard::Cell*Slot,0,0),FRotator::ZeroRotator);
        Check(InitializeTowerFromRecord(Plant,Kind),Kind);
        return Plant;
    };
    auto* Model=Spawn(TEXT("h005"),0);
    Check(Model->Cooldown==1.f && Model->SplashScale(150.f,TEXT("ground"))==1.f &&
        Model->SplashScale(165.f,TEXT("ground"))==.5f && Model->SplashScale(193.f,TEXT("ground"))==.25f &&
        Model->SplashScale(201.f,TEXT("ground"))==0.f && Model->SplashScale(100.f,TEXT("air"))==0.f,TEXT("Poppy cadence and splash"));
    InitializeTowerFromRecord(Model,TEXT("h03T"));
    Check(Model->Cooldown==.5f && Model->Range==350.f && !Model->Splash,TEXT("Watermoss cadence and range"));
    InitializeTowerFromRecord(Model,TEXT("e000"));
    Check(Model->MaxTargets==2 && Model->ExtraPower==4,TEXT("Chipped Sunflower"));
    InitializeTowerFromRecord(Model,TEXT("e004"));
    Check(Model->MaxTargets==8 && Model->ExtraPower==75,TEXT("Perfect Sunflower"));
    InitializeTowerFromRecord(Model,TEXT("h002"));
    Check(Model->PoisonRate==2 && Model->SlowSeconds==3 && Model->MaxTargets==1,TEXT("Chipped poison"));
    auto* Probe=GetWorld()->SpawnActor<ASeedSporeCreep>(Site,FRotator::ZeroRotator);
    {
        const FVector North=FVector(0,1,0)*Model->Range*SeedSporeBoard::ModelScale*2.;
        const FVector East=FVector(North.Y,0,0);
        const FVector Here=Model->GetActorLocation();
        Probe->SetActorLocation(Here+East);
        Probe->Route={Here,Here+East+North,Here-East+North,Here-East};
        Check(!Model->CanReachRemainingRoute(*Probe),TEXT("Outside all remaining attack segments"));
        Probe->Route.Add(Here+East);
        Check(Model->CanReachRemainingRoute(*Probe),TEXT("A later crossing still gives the plant a shot"));
        Probe->SetActorLocation(Site);
        Probe->Route.Reset();
    }
    Probe->Health=100;
    Probe->ApplyPoison(Model,Model->PoisonRate,Model->SlowSeconds,false);
    Probe->ApplyPoison(Model,Model->PoisonRate,Model->SlowSeconds,false);
    Probe->Slow(.85f,3.f);
    Probe->Slow(0.f,1.f);
    Probe->ReduceArmor(12,1,true);
    Probe->UpdateEffects(.5f);
    Check(Probe->Health==99 && !Probe->SpeedFactor && Probe->GetArmor()==-12,TEXT("Poison refresh with hold"));
    Probe->UpdateEffects(1.f);
    Check(Probe->SpeedFactor==.85f && Probe->GetArmor()==0,TEXT("Hold expires before slow"));
    Probe->UpdateEffects(2.f);
    Check(Probe->Health==94 && Probe->SpeedFactor==1.f,TEXT("Poison damage stops on expiry"));
#include "SeedSporeCombatAudit.inl"
    FString Draw;
    bool Bonus=false;
    const FString OldMode=ModeName;
    ModeName=TEXT("Classic");
    CurrentWaveNumber=0;
    Check(!RollTowerId(Draw,Bonus,10) && RollTowerId(Draw,Bonus,11) && !Bonus,TEXT("Classic first ten excluded"));
    ModeName=TEXT("Race");
    Check(RollTowerId(Draw,Bonus,1) && Draw==TEXT("h004"),TEXT("Race opening"));
    ModeName=OldMode;
    CurrentWaveNumber=1;
    for(QualityLevel=0;QualityLevel<=8;++QualityLevel)
    {
        const auto& Table=Data->GetQualityLevelRecord(QualityLevel)->GetArrayField(TEXT("ordinary_outcomes_1_to_80"));
        for(int Roll=1;Roll<=80;++Roll)
            Check(RollTowerId(Draw,Bonus,Roll) && !Bonus && Draw==Table[Roll-1]->AsString(),TEXT("Normal roll"));
    }
    QualityLevel=8;
    for(int Slots:{80,83,84,85,86,87,88})
    {
        Armed=Slots==80?FString():FString(TEXT("h00V"));
        ExtraChanceLevel=FMath::Max(0,Slots-83);
        int Promoted=0;
        for(int R=1;R<=Slots;++R)
        {
            if(RollTowerId(Draw,Bonus,R,Slots-1) && Data->FindTowerRecord(Draw)->GetStringField(TEXT("grade"))==TEXT("Great"))
                ++Promoted;
            Check(RollTowerId(Draw,Bonus,R,Slots) && Data->FindTowerRecord(Draw)->GetStringField(TEXT("grade"))!=TEXT("Great"),TEXT("Ancient roll boundary"));
        }
        Check(Promoted==8 && GradePercent(8,5)==1 && GradePercent(8,4)==9,TEXT("One percent Ancient"));
    }
    Armed=TEXT("h00V");
    for(ExtraChanceLevel=0;ExtraChanceLevel<=5;++ExtraChanceLevel)
    {
        int Natural=0,Hits=0;
        for(int Roll=1;Roll<=83+ExtraChanceLevel;++Roll)
        {
            Check(RollTowerId(Draw,Bonus,Roll) && Bonus==(Roll>80),TEXT("Bonus bucket"));
            if(Draw==Armed) { if(Bonus) ++Hits; else ++Natural; }
        }
        Check(Natural==1 && Hits==3+ExtraChanceLevel && !RollTowerId(Draw,Bonus,84+ExtraChanceLevel),TEXT("Natural perfect preserves bonus"));
    }
    QualityLevel=ExtraChanceLevel=CurrentWaveNumber=0;
    Armed.Reset();
    UE_LOG(LogTemp,Display,TEXT("GardenBalance checked all roll buckets, splash, poison, slow, armor and barrage"));
    FString Stats=TEXT("id|plant|base|dice|sides|enabled|cooldown|range|attack|targets|poison|slow|duration|maxTargets|extraDamage|crit|critScale|auras|burn|armorHit\n");
    struct FCrownProfile {float Width, Forward, ScreenWidth, ScreenHeight, Height;};
    static const TMap<FString,FCrownProfile> Profiles={
#include "SeedSporeGrowth.inl"
    };
    TMap<FString,TArray<FVector2D>> GradeSizes;
    TMap<FString,FVector2D> CombinationSizes;
    TMap<FString,FVector2D> SeedSizes;
    for(const TPair<FString, TSharedPtr<FJsonValue>> Row:Json->GetObjectField(TEXT("towers"))->Values)
    {
        auto Key=Row.Key;
        Check(InitializeTowerFromRecord(Model,Key),Key);
        if (!Data->FindTowerRecord(Key)->GetStringField(TEXT("family")).IsEmpty())
        {
            Check(!Model->LocalLip.IsZero() && Model->LocalLip.Z>0,TEXT("Seed mouth ")+Key);
            const TCHAR* Labels[]={TEXT("Common "),TEXT("Uncommon "),TEXT("Rare "),TEXT("Epic "),TEXT("Mythic "),TEXT("Ancient ")};
            Check(Model->GetBotanicalDisplayName().StartsWith(Labels[Model->GrowthTier()]),TEXT("Grade ")+Key);
        }
        TArray<FString> Chances,Multipliers;
        for(const auto& Critical:Model->Criticals)
        {
            Chances.Add(FString::Printf(TEXT("%g"),Critical.Chance));
            Multipliers.Add(FString::Printf(TEXT("%g"),Critical.Scale));
        }
        Stats+=FString::Printf(TEXT("%s|%s|%g|%d|%d|%d|%g|%g|%s|%s|%g|%g|%g|%d|%g|%s|%s|%d|%g|%g\n"),
            *Key,*Model->GetBotanicalDisplayName(),Model->Damage,Model->DamageDice,Model->DamageSides,
            int32(Model->bAttackEnabled),Model->Cooldown,Model->Range,*Model->AttackType,*Model->Targets,
            Model->PoisonRate,1.f-Model->SlowFactor,Model->SlowSeconds,Model->MaxTargets,Model->ExtraPower,
            *FString::Join(Chances,TEXT(" + ")),*FString::Join(Multipliers,TEXT(" + ")),Model->Auras.Num(),Model->BurnPerSecond,Model->ArmorPenalty);
        const FCrownProfile Fit=Profiles.FindRef(Key);
        const FVector2D Projection=FVector2D(Fit.ScreenWidth,Fit.ScreenHeight)*SeedSporeBoard::Cell;
        if(!Model->bHybrid && !Model->bSpore)
        {
            const FString Species=Data->FindTowerRecord(Key)->GetStringField(TEXT("family"));
            SeedSizes.Add(Species+FString::FromInt(Model->Tier),Projection);
        }
        Check(Model->HasAttackArt(),TEXT("Attack meshes ")+Key);
        if(!Model->bHybrid && !Model->bSpore && Model->AttackMesh)
            Check(Model->AttackMesh->GetName().StartsWith(TEXT("SM_Bolt")),TEXT("Seed bolt ")+Key);
        Check((Model->BurnPerSecond>0)==(Model->Wick!=nullptr),TEXT("Flame mesh ")+Key);
        Check(Model->SlowFactor>=1.f || Model->Rime!=nullptr,TEXT("Slow crystals ")+Key);
        Check(Model->IsSpore() || Model->RestScale.Equals(FVector(Model->RestScale.X),.00001),TEXT("Uniform model scale ")+Key);
        if(Model->bHybrid || Model->bSpore)
            Check(!Model->BurstForm.IsNone() && Model->BurstCount>=4,TEXT("Impact profile ")+Key);
        Model->BeginBotanicalAttack(Model->GetActorLocation()+FVector(310,150,40));
        Model->AnimateBotanicalAttack(.08f);
        Model->AnimateBotanicalAttack(.17f);
        Check(Model->AttackParts.ContainsByPredicate([](const auto& Part){return Part && Part->IsVisible();}),TEXT("Visible hit ")+Key);
        Model->AnimateBotanicalAttack(.4f);
        Check(!Model->AttackParts.ContainsByPredicate([](const auto& Part){return Part && Part->IsVisible();}),TEXT("Hit cleaned up ")+Key);
        if(auto* Bank=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
        {
            Check(Bank->HasSpeciesCall(FName(*Model->GetTowerId())),TEXT("Species voice ")+Key);
            Check(Bank->HasBotanicalSounds(Model->BotanicalStyle()),TEXT("Attack voice ")+Key);
            Check(Bank->HasBotanicalSounds(Model->ImpactVoice),TEXT("Impact voice ")+Key);
        }
        auto* Body=Model->MeshComponent.Get();
        Check(Body && Body->GetStaticMesh() && Body->GetStaticMesh()->GetName()==(TEXT("SM_Crown")+Key),TEXT("Model ")+Key);
        if(Data->FindTowerRecord(Key)->GetStringField(TEXT("family")).IsEmpty() && Body && Body->GetStaticMesh())
        {
            const auto Actual=Body->GetStaticMesh()->GetBounds().BoxExtent*Body->GetRelativeScale3D()*2.;
            const FVector2D Size(FMath::Max(Actual.X,Actual.Y),Actual.Z);
            if(Model->IsSpore())
                Check(Size.X>=SeedSporeBoard::Cell*.975 && Size.X<=SeedSporeBoard::Cell && Size.Y>=SeedSporeBoard::Cell*.17 && Size.Y<=SeedSporeBoard::Cell*.23,TEXT("Flat spore ")+Key);
            else Check(Size.X*Size.Y>SeedSporeBoard::Cell*SeedSporeBoard::Cell*.16,TEXT("Combination scale ")+Key);
            CombinationSizes.Add(Key,Model->IsSpore()?Size:Projection);
        }
        {
            FString Path=FString::Printf(TEXT("/Game/Art/Gameplay/Nursery/T_IconCrown%s.T_IconCrown%s"),*Key,*Key);
            Check(LoadObject<UTexture2D>(nullptr,*Path)!=nullptr,TEXT("Portrait ")+Key);
            Path=FString::Printf(TEXT("/Game/Art/Gameplay/Nursery/T_IconKernel%s.T_IconKernel%s"),*Key,*Key);
            Check(LoadObject<UTexture2D>(nullptr,*Path)!=nullptr,TEXT("Planting portrait ")+Key);
            Check(Model->GetKernel()->GetStaticMesh() && Model->GetKernel()->GetStaticMesh()->GetName()==TEXT("SM_Kernel")+Key,TEXT("Planting form ")+Key);
            auto Family=Data->FindTowerRecord(Key)->GetStringField(TEXT("family"));
            Check((Model->IsHybrid() || Model->IsSpore())==Family.IsEmpty(),TEXT("Size class ")+Key);
            auto Extent=Body->GetStaticMesh()->GetBounds().BoxExtent*Body->GetRelativeScale3D()*2.;
            FVector2D Dimensions(FMath::Max(Extent.X,Extent.Y),Extent.Z);
            if(!Model->IsSpore())
            {
                // The bed stays on one cell. Mature canopies may overhang the rim.
                const double WidthLimit=Model->IsHybrid()?1.91:Model->GrowthTier()==5?1.64:1.25;
                Check(Projection.X>0 && Fit.ScreenWidth<=WidthLimit+.00001,TEXT("Crown span ")+Key);
                Check(FMath::Abs(Dimensions.X-SeedSporeBoard::Cell*Fit.Width)<.5 &&
                      FMath::Abs(Dimensions.Y-SeedSporeBoard::Cell*Fit.Height)<.5,TEXT("Imported crown proportions ")+Key);
            }
            if(!Family.IsEmpty())
            {
                auto& Sizes=GradeSizes.FindOrAdd(Family);
                Sizes.SetNum(6);
                Sizes[Model->GrowthTier()]=Projection;
            }
        }
    }
    Check(SeedSizes.Num()==48,TEXT("All seed scales"));
    for(const auto& Entry:SeedSizes)
    {
        const int Rank=FCString::Atoi(*Entry.Key.Right(1));
        if(Rank==0)continue;
        const auto Prior=SeedSizes.FindRef(Entry.Key.LeftChop(1)+FString::FromInt(Rank-1));
        Check(Prior.X>0 && Entry.Value.X*Entry.Value.Y>Prior.X*Prior.Y*1.21,TEXT("Seed growth ")+Entry.Key);
    }
    Check(CombinationSizes.Num()==71,TEXT("Combination models"));
    int32 ProgressionChecks=0;
    Check(GradeSizes.Num()==8,TEXT("All eight families"));
    for(const auto& Pair:GradeSizes)
    {
        FVector2D Prior(0,0);
        FString Report;
        for(int32 Tier=0;Tier<Pair.Value.Num();++Tier)
        {
            const FVector2D D=Pair.Value[Tier];
            const double MinGain=Tier==5?1.56:1.35;
            Check(D.X>Prior.X && D.X*D.Y>Prior.X*Prior.Y*MinGain,TEXT("Increasing dimensions ")+Pair.Key);
            Report+=FString::Printf(TEXT(" %.0fx%.0f"),D.X,D.Y);
            Prior=D;
        }
        UE_LOG(LogTemp,Display,TEXT("GardenGrowth %s%s"),*Pair.Key,*Report);
    }
    for(int32 I=0;I<Data->GetUpgradeLinkCount();++I)
    {
        const auto* Row=Data->GetUpgradeLinkRecord(I);
        const auto Src=Row->GetStringField(TEXT("source")),Target=Row->GetStringField(TEXT("target"));
        if(CombinationSizes.Contains(Src) && CombinationSizes.Contains(Target))
        {
            auto Before=CombinationSizes[Src],After=CombinationSizes[Target];
            Check(After.X*After.Y>Before.X*Before.Y*1.05,TEXT("Upgrade growth ")+Src+TEXT(" to ")+Target);
            ++ProgressionChecks;
        }
        InitializeTowerFromRecord(Model,Src);
        Gold=100000;
        Check(TryUpgradePlacedTower(Model,GetUpgradeTargets(Src).IndexOfByKey(Target)) && Model->GetTowerId()==Target &&
            Gold==100000-int32(Row->GetNumberField(TEXT("gold"))),Src+TEXT(" upgrade ")+Target);
    }
    UE_LOG(LogTemp,Display,TEXT("GardenGrowth %d combinations, %d upgrades checked"),CombinationSizes.Num(),ProgressionChecks);
    for(int32 I=0;I<Data->GetRecipeCount();++I)
    {
        ResetRun();
        CurrentRecipeIndex=I;
        const auto* Row=Data->GetRecipeRecord(I);
        TArray<FString> Required,Alt;
        Row->TryGetStringArrayField(TEXT("required"),Required);
        Row->TryGetStringArrayField(TEXT("plus_one_of"),Alt);
        if(!Alt.IsEmpty()) Required.Add(Alt[0]);
        ASeedSporeTower* First=nullptr;
        for(int32 J=0;J<Required.Num();++J)
        {
            auto* Plant=Spawn(Required[J],J);
            Plant->InheritKills(8);
            if(!J) First=Plant;
        }
        auto Name=Row->GetStringField(TEXT("id"));
        if(Row->GetStringField(TEXT("category"))==TEXT("Basic slate"))
        {
            TArray<ASeedSporeTower*> Used;
            FString Product;
            Check(Alt.Num()==1,TEXT("Fixed spore partner ")+Name);
            Check(!MatchRecipe(First,I,Used,Product),TEXT("No saved basic spore ")+Name);
            Draft.Add(First);
            RollsLeft=0;
            Check(!MatchRecipe(First,I,Used,Product),TEXT("No previous ingredient ")+Name);
            ASeedSporeTower* Partner=nullptr;
            for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
                if(It->GetTowerId()==Alt[0]) Partner=*It;
            Check(Partner!=nullptr,TEXT("Draft partner ")+Name);
            if(!Partner) continue;
            Draft.Add(Partner);
            for(int K=2;K<5;++K) Draft.Add(Spawn(TEXT("h005"),K));
            Check(!MatchRecipe(Partner,I,Used,Product),TEXT("Select primary ")+Name);
            for(auto& Option:Alt)
            {
                InitializeTowerFromRecord(Partner,Option);
                Check(MatchRecipe(First,I,Used,Product) && Product==Name,TEXT("Current draft alternative ")+Option);
            }
            // Only matching ingredients transfer XP. All other draft tiles become hedges.
            Check(Combine(First) && First->GetTowerId()==Name && Rocks.Num()==4 && WaveReady && CurrentWaveNumber==0,TEXT("Draft spore ")+Name);
            continue;
        }
        Check(First && Combine(First) && First->GetTowerId()==Name && First->GetKills()==Required.Num()*8 && First->PlantLevel()==1+Required.Num()*8/10,TEXT("Combine ")+Name);
    }
    ResetRun();
    auto* Focal=Spawn(TEXT("h00X"),0);
    Spawn(TEXT("h00O"),1);
    Spawn(TEXT("h03R"),2);
    RollsLeft=0;
    StartNextWave();
    Check(!InBuildPhase() && Combine(Focal) && Focal->GetTowerId()==TEXT("h015"),TEXT("Live combination"));
    Gold=100000;
    InitializeTowerFromRecord(Focal,TEXT("h01A"));
    Check(TryUpgradePlacedTower(Focal,0),TEXT("Live upgrade"));
    const FVector SiteA=SeedSporeBoard::Snap(ActiveRoute[1])+FVector(3,3,0)*SeedSporeBoard::Cell;
    const int Funds=Gold;
    FString Problem;
    Check(!MovePlant(Focal,ActiveRoute[1],Problem,true) && Gold==Funds,TEXT("Reject checkpoint"));
    auto* RockTest=Spawn(TEXT("h000"),5);
    RockTest->SetActorLocation(SiteA);
    MakeRock(RockTest);
    const int RockCount=Rocks.Num();
    Gold=14;
    Check(!MovePlant(Focal,SiteA,Problem,true) && Gold==14 && Rocks.Num()==RockCount,TEXT("Unaffordable rock move"));
    Gold=Funds;
    Check(MovePlant(Focal,SiteA,Problem,false) && Gold==Funds && Rocks.Num()==RockCount,TEXT("Preview preserves rock"));
    Check(MovePlant(Focal,SiteA,Problem,true) && Gold==Funds-15 && Rocks.Num()==RockCount-1,TEXT("Replace rock in combat"));
    InitializeTowerFromRecord(Focal,TEXT("n001"));
    Check(MovePlant(Focal,SiteA+FVector(SeedSporeBoard::Cell,0,0),Problem,true) && Gold==Funds-30,TEXT("Move spore in combat"));
    CycleSpeed();CycleSpeed();
    Check(CombatSpeed==4,TEXT("Fast forward"));
    CycleSpeed();
    Check(PlaySpeed()==8 && !FastFinish,TEXT("Manual 8x during combat"));
    CycleSpeed();
    Check(PlaySpeed()==1,TEXT("8x returns to normal speed"));
    CycleSpeed();CycleSpeed();
    Tick(IntroSeconds-.125f);
    Check(ActiveCreeps==0 && FMath::IsNearlyEqual(IntroLeft,.125f),TEXT("Intro ignores combat speed"));
    Tick(.25f);
    Check(ActiveCreeps>0,TEXT("Accelerated wave"));
    Check(!PastDefences(),TEXT("Cannot fast finish with spawns remaining"));
    CreepsToSpawn=0;
    for(TActorIterator<ASeedSporeCreep> It(GetWorld());It;++It)
    {
        if(!It->IsAlive())continue;
        It->Route={ActiveRoute.Last()-FVector(90.,0.,0.),ActiveRoute.Last()};
        It->NextWaypoint=1;
        It->SetActorLocation(It->Route[0]);
        It->VenomLeft=1.f;
        Check(!PastDefences(),TEXT("Poison can still save the grove"));
        It->VenomLeft=0.f;
    }
    Check(PastDefences(),TEXT("Finish available after the last attack"));
    FastFinish=true;
    Check(PlaySpeed()==8 && CombatSpeed==4,TEXT("8x preserves chosen speed"));
    const int BeforeLeak=Lives;
    Tick(.25f);
    Check(Lives==BeforeLeak-1 && InBuildPhase() && !FastFinish,TEXT("8x counts the leak and ends with the wave"));
    Check(CombatSpeed==4,TEXT("Speed persists between waves"));
    ResetRun();
    Check(CombatSpeed==1,TEXT("Normal speed reset"));
    // A seed moved from open ground into a crowded bed keeps its rarity silhouette.
    {
        auto* Mythic=Spawn(TEXT("h03V"),0);
        auto* Nearby=Spawn(TEXT("h000"),1);
        Nearby->SetActorLocation(SiteA+FVector(SeedSporeBoard::Cell,0,0));
        Gold=100;
        const float Before=Mythic->CrownWidth();
        Check(!DowngradeSeed(Mythic),TEXT("Cannot downgrade kept plants"));
        Check(Mythic->GrowthTier()==4 && MovePlant(Mythic,SiteA,Problem,true),TEXT("Mythic move"));
        Check(FMath::IsNearlyEqual(Before,Mythic->CrownWidth()),TEXT("Mythic retains full size"));
        ResetRun();
    }
    // Silver Ragwort uses three distinct seeds. Neither side can pull from the other.
    auto* FreshSeed=Spawn(TEXT("e000"),0);
    auto* WhiteSeed=Spawn(TEXT("h000"),1);
    auto* BlueSeed=Spawn(TEXT("h001"),2);
    Draft.Add(FreshSeed);Draft.Add(WhiteSeed);RollsLeft=0;
    Check(MatchingRecipes(FreshSeed).IsEmpty() && MatchingRecipes(BlueSeed).IsEmpty(),TEXT("No mixed recipes"));
    Draft.Add(BlueSeed);
    Check(!MatchingRecipes(FreshSeed).IsEmpty(),TEXT("Current rolls can combine together"));
    Draft.Reset();
    Check(!MatchingRecipes(FreshSeed).IsEmpty(),TEXT("Kept seeds can combine together"));
    ResetRun();
    int Merges=0, MythicPairs=0;
    for(int Count:{2,4})
    {
        auto Table=Json->GetObjectField(TEXT("equal_gem_merges"))->GetObjectField(Count==2?TEXT("pair"):TEXT("four"));
        for(const TPair<FString, TSharedPtr<FJsonValue>> Row:Table->Values)
        {
            ResetRun();
            const FString Other=Row.Key==TEXT("h005")?TEXT("h003"):TEXT("h005");
            for(int J=0;J<5;++J) Draft.Add(Spawn(J<Count?Row.Key:Other,J));
            RollsLeft=0;
            auto* First=Draft[0].Get();
            FString Preview;
            Check(CanMerge(First,Count,Preview) && Preview==Row.Value->AsString(),TEXT("Merge preview ")+Row.Key);
            if(Count==2) Check(!CanMerge(First,4,Preview),TEXT("Only a pair ")+Row.Key);
            Check(TryMergePlacedTowers(First,Count) && First->GetTowerId()==Row.Value->AsString() && Rocks.Num()==4 && WaveReady && CurrentWaveNumber==0,TEXT("Equal ")+Row.Key);
            if(Count==2 && Data->FindTowerRecord(Row.Key)->GetStringField(TEXT("grade"))==TEXT("Perfect"))
            {
                const FString Species=GetTowerDisplayName(Row.Key).RightChop(FString(TEXT("Mythic ")).Len());
                Check(First->GetBotanicalDisplayName()==FString(TEXT("Ancient "))+Species,TEXT("Ancient pair ")+Row.Key);
                ++MythicPairs;
            }
            ++Merges;
        }
    }
    ResetRun();
    Check(MythicPairs==8,TEXT("Eight Mythic pairs"));
    UE_LOG(LogTemp,Display,TEXT("GardenBalance Mythic pairs tested=%d"),MythicPairs);
    Check(FFileHelper::SaveStringToFile(Stats,*(FPaths::ProjectSavedDir()/TEXT("TowerBalance.psv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("Save combat records"));
    Gold=1250;
    for(int I=0;I<8;++I) Check(UpgradeGemQuality(),TEXT("Rarity research"));
    for(int I=0;I<5;++I) Check(UpgradeExtraChance(),TEXT("Chance research"));
    Check(Gold==0 && QualityLevel==8 && ExtraChanceLevel==5,TEXT("Research spend"));
    Gold=500;
    ArmChance();ArmChance();
    Check(Gold==325 && Armed==TEXT("h00V"),TEXT("Perfect price and limit"));
    PrepareRound();
    TSet<FString> Boosts;
    for(int I=0;I<8;++I)
    {
        CycleChance(1);
        Boosts.Add(ChanceTarget());
        const auto* Type=Data->FindTowerRecord(ChanceTarget());
        Check(Type && !Data->IsSporeRecord(*Type) && Type->GetStringField(TEXT("grade"))==TEXT("Perfect"),TEXT("Only Mythic seeds can be boosted"));
    }
    Check(Boosts.Num()==8 && ChanceIndex==0,TEXT("Eight boost choices"));
    ResetRun();
    {
        auto* Pick=Spawn(TEXT("h03V"),0);
        Draft.Add(Pick);
        for(int Slot=1;Slot<5;Slot++)Draft.Add(Spawn(TEXT("h000"),Slot));
        Check(!DowngradeSeed(Pick),TEXT("No change while rolling"));
        RollsLeft=0;Gold=34;
        Check(!DowngradeSeed(Pick) && Gold==34,TEXT("Downgrade affordability"));
        Gold=70;
        const int InitialHedges=Rocks.Num();
        const int Rank=Pick->GrowthTier();
        Check(DowngradePrice(Pick)==35 && DowngradeSeed(Pick) && Pick->GrowthTier()==Rank-1,TEXT("One tier per downgrade"));
        Check(Draft.IsEmpty() && WaveReady && Rocks.Num()==InitialHedges+4,TEXT("Downgrade keeps the seed and makes four hedges"));
        Check(!DowngradeSeed(Pick) && Gold==35,TEXT("Downgrade commits the choice once"));
    }
    ResetRun();
    BuyLife();Check(Gold==0 && Lives==26,TEXT("Life purchase"));
    // Compare spawned defenses with the original object fields, including explicit zero.
    int32 Cases=0,InheritedArmor=0,InheritedTypes=0;
    const FString PriorDifficulty=DifficultyName;
    DifficultyName=TEXT("Normal");
    ModeName=TEXT("Classic");
    for(int I=0;I<Data->GetWaveCount();++I)
    {
        const auto* Wave=Data->GetWaveRecord(I);
        for(const TCHAR* Variant : {TEXT("standard"),TEXT("extreme_override")})
        {
            const TSharedPtr<FJsonObject>* Unit=nullptr;
            if(!Wave->TryGetObjectField(Variant,Unit) || !Unit || !Unit->IsValid()) continue;
            const auto Id=(*Unit)->GetStringField(TEXT("id"));
            const auto* Raw=Data->FindTowerRawOverride(Id);
            Check(Raw && Raw->GetStringField(TEXT("base"))==TEXT("hfoo"),TEXT("Footman base ")+Id);
            if(!Raw) continue;
            auto* Enemy=GetWorld()->SpawnActor<ASeedSporeCreep>(Site,FRotator::ZeroRotator);
            Enemy->InitializeCreep(**Unit,Ground);
            double Defense=0;
            FString Kind;
            if(!Raw->TryGetNumberField(TEXT("udef"),Defense)){Defense=2; ++InheritedArmor;}
            if(!Raw->TryGetStringField(TEXT("udty"),Kind)){Kind=TEXT("large"); ++InheritedTypes;}
            Check(Enemy->GetArmor()==Defense && Enemy->GetArmorType()==Kind,TEXT("Armor ")+Id);
            const float SheetHP=float((*Unit)->GetNumberField(TEXT("base_hp"))+
                (*Unit)->GetNumberField(TEXT("flat_hp_abilities_sum")));
            const float ExpectedHP=Id.Equals(TEXT("h01C"),ESearchCase::CaseSensitive)?SheetHP*.8f:SheetHP;
            if(Id.Equals(TEXT("h01C"),ESearchCase::CaseSensitive))
                Check(Enemy->GetGoldReward()==5,TEXT("Brood Queen pays five gold"));
            Check(Enemy->GetCurrentHealth()==ExpectedHP,TEXT("Regular health ")+Id);
            if(Id==TEXT("h01S"))
                Check(FMath::IsNearlyEqual(CalculateTowerDamage(100.f,TEXT("normal"),Enemy->GetArmorType(),Enemy->GetArmor()),160.f,.001f),
                    TEXT("Heavy armor multiplier and Normal difficulty applied once"));
            Enemy->Destroy();
            ++Cases;
        }
    }
    Check(Cases==76 && InheritedArmor==17 && InheritedTypes==10,TEXT("Standard and extreme coverage"));
    for(int I=0;I<Data->GetTestCount();++I)
    {
        const auto* Test=Data->GetTestRecord(I);
        const auto& Unit=Test->GetObjectField(TEXT("unit"));
        auto* Enemy=GetWorld()->SpawnActor<ASeedSporeCreep>(Site,FRotator::ZeroRotator);
        Enemy->InitializeCreep(*Unit,Ground);
        const int After=int(Test->GetNumberField(TEXT("after")));
        const int Expected=After==14?7500:After==28?150000:After==42?1000000:After==25?50000:After==50?2000000:0;
        Check(Enemy->GetCurrentHealth()==Expected && Enemy->GetHealthFraction()==1.f &&
            Enemy->GetArmorType()==TEXT("divine"),TEXT("Damage target ")+Unit->GetStringField(TEXT("id")));
        Enemy->Destroy();
    }
    UE_LOG(LogTemp,Display,TEXT("ClassicCheck verified units=%d inheritedArmor=%d heavyTypes=%d damageTests=%d"),Cases,InheritedArmor,InheritedTypes,Data->GetTestCount());
    DifficultyName=PriorDifficulty;
    // Progression test only. Actual drafts and spawns, synthetic damage, no player balance assertions.
    ModeName=TEXT("Classic");
    FinalWave=Data->GetFinalWaveForMode(ModeName);
    ResetRun();
    Check(FinalWave==42,TEXT("Classic length"));
    int32 NormalUnits=0,Tests=0,SiteIndex=0;
    for(int32 Wave=1;Wave<=42 && !bGameOver;++Wave)
    {
        Check(InBuildPhase() && RollsLeft==5,TEXT("Fresh Classic draft"));
        while(RollsLeft && SiteIndex<4096)
        {
            const int32 N=SiteIndex++;
            const FVector Point=SeedSporeBoard::Snap(GardenBounds.Min)+
                FVector(SeedSporeBoard::Cell*(1+N%64),SeedSporeBoard::Cell*(1+N/64),0);
            if(GardenBounds.ExpandBy(-100).IsInsideXY(Point)) TryPlaceTower(FString(),Point);
        }
        if(Draft.Num()!=5){Check(false,TEXT("Classic placement"));break;}
        Keep(Draft[0].Get());
        Check(CanBeginDefense() && CurrentWaveNumber==Wave-1,TEXT("Wait for manual wave start"));
        BeginDefense();
        Check(CurrentWaveNumber==Wave && !bTestWave && !bIntermission,TEXT("Classic wave begins"));
        int32 Attempts=0;
        while((!bIntermission || PendingTest!=INDEX_NONE) && !bGameOver && Attempts++<50)
        {
            if(PendingTest!=INDEX_NONE)
            {
                Check(CanBeginDefense(),TEXT("Wait for manual damage test start"));
                BeginDefense();
            }
            AdvanceWave(1.51f);
            for(TActorIterator<ASeedSporeCreep> It(GetWorld());It;++It)
            {
                if(!It->IsAlive()) continue;
                if(!bTestWave)
                {
                    ++NormalUnits;
                    It->ReceiveHit(It->GetCurrentHealth());
                    continue;
                }
                ++Tests;
                const float HP=It->GetCurrentHealth();
                Check(HP==(Wave==14?7500.f:Wave==28?150000.f:1000000.f),TEXT("Classic damage test health"));
                Check(Wave==14*Tests && RoundDamage==0,TEXT("Damage test order and reset"));
                It->ReceiveHit(1234.f);
                const int Before=Lives;
                for(int Step=0;Step<600 && It->IsAlive();++Step) It->AdvanceCombat(.5f);
                Check(!It->IsAlive() && Before==Lives && RoundDamage==1234,TEXT("Score without killing test unit"));
                UE_LOG(LogTemp,Display,TEXT("ClassicCheck wave=%d HP=%.0f score=%.0f lives=%d"),Wave,HP,RoundDamage,Lives);
            }
        }
        Check(bGameOver || bIntermission,TEXT("Classic transition"));
    }
    Check(Tests==3 && CurrentWaveNumber==42 && bWon && bGameOver && Lives==25 && RoundDamage==1234,TEXT("Classic finish with surviving boss"));
    UE_LOG(LogTemp,Display,TEXT("ClassicCheck completed=%d normalUnits=%d tests=%d won=%d score=%.0f"),CurrentWaveNumber,NormalUnits,Tests,int32(bWon),RoundDamage);
    RestartGrove();
    Check(InBuildPhase() && !HasWon() && CurrentWaveNumber==0 && RollsLeft==5 && RoundDamage==0 && Rocks.IsEmpty(),TEXT("Classic replay"));
    for(int I=0;I<50;++I)
    {
        ModeName=TEXT("Race");FinalWave=50;
        CurrentWaveIndex=I-1;StartNextWave();
        auto* Row=Data->GetWaveRecord(I);
        Check(CurrentWaveNumber==I+1 && CreepsToSpawn==int32(Row->GetNumberField(TEXT("per_active_lane"))) &&
            FMath::IsNearlyEqual(SpawnInterval,float(Row->GetNumberField(TEXT("spawn_wait_seconds")))),FString::Printf(TEXT("Wave %d"),I+1));
    }
    UE_LOG(LogTemp,Display,TEXT("GardenAudit complete errors=%d models=%d recipes=%d links=%d merges=%d routes=%d waveDefinitions=%d"),Failed,
        Data->GetTowerCount(),Data->GetRecipeCount(),Data->GetUpgradeLinkCount(),Merges,Data->GetRouteCount(),Data->GetWaveCount());
    FPlatformMisc::RequestExit(false);
}
#endif
