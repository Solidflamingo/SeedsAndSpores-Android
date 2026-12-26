#include "SeedSporeDefenseGameMode.h"
#include "Materials/MaterialInterface.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMeshActor.h"
#include "SeedSporeBoard.h"
#include "SeedSporeGrades.h"
#include "Materials/MaterialInterface.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "SeedSporeAudioSubsystem.h"
#include "SeedSporeDataSubsystem.h"
#include "SeedSporeDefenseActors.h"
#include "SeedSporeDefenseController.h"
#include "SeedSporeDefenseHUD.h"
#include "SeedSporeDefensePawn.h"

namespace
{
#include "SeedSporeLaneLimits.inl"
    bool ReadNumber(const FJsonObject& Object, const TCHAR* Key, float& OutValue)
    {
        double Value = 0.0;
        if (!Object.TryGetNumberField(Key, Value))
        {
            return false;
        }
        OutValue = static_cast<float>(Value);
        return true;
    }

    bool ReadStringArray(const FJsonObject& Object, const TCHAR* Key, TArray<FString>& OutValues);

    bool ReadOptionalStringArray(const FJsonObject& Object, const TCHAR* Key, TArray<FString>& OutValues)
    {
        const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
        if (!Object.TryGetArrayField(Key, Values))
        {
            OutValues.Reset();
            return true;
        }
        return Values != nullptr && ReadStringArray(Object, Key, OutValues);
    }

    bool ReadNumberOrDefault(
        const FJsonObject& Primary,
        const FJsonObject* Fallback,
        const TCHAR* PrimaryKey,
        const TCHAR* FallbackKey,
        float DefaultValue,
        float& OutValue)
    {
        if (ReadNumber(Primary, PrimaryKey, OutValue))
        {
            return true;
        }
        if (Fallback != nullptr && ReadNumber(*Fallback, FallbackKey, OutValue))
        {
            return true;
        }
        OutValue = DefaultValue;
        return true;
    }

    bool ReadStringArray(const FJsonObject& Object, const TCHAR* Key, TArray<FString>& OutValues)
    {
        const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
        if (!Object.TryGetArrayField(Key, Values) || Values == nullptr)
        {
            return false;
        }

        OutValues.Reset();
        for (const TSharedPtr<FJsonValue>& Value : *Values)
        {
            FString StringValue;
            if (!Value.IsValid() || !Value->TryGetString(StringValue))
            {
                return false;
            }
            OutValues.Add(StringValue);
        }
        return true;
    }

    double DistanceSquaredToSegment2D(const FVector& Point, const FVector& Start, const FVector& End)
    {
        const FVector Segment = End - Start;
        const double LengthSquared = Segment.SizeSquared2D();
        if (LengthSquared <= SMALL_NUMBER)
        {
            return FVector::DistSquared2D(Point, Start);
        }

        const double Fraction = FMath::Clamp(((Point.X - Start.X) * Segment.X + (Point.Y - Start.Y) * Segment.Y) / LengthSquared, 0.0, 1.0);
        return FVector::DistSquared2D(Point, Start + Segment * Fraction);
    }
}

ASeedSporeDefenseGameMode::ASeedSporeDefenseGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    DefaultPawnClass = ASeedSporeDefensePawn::StaticClass();
    PlayerControllerClass = ASeedSporeDefenseController::StaticClass();
    HUDClass = ASeedSporeDefenseHUD::StaticClass();
}

void ASeedSporeDefenseGameMode::BeginPlay()
{
    Super::BeginPlay();

    UGameInstance* GameInstance = GetGameInstance();
    USeedSporeDataSubsystem* Data = GameInstance != nullptr
        ? GameInstance->GetSubsystem<USeedSporeDataSubsystem>()
        : nullptr;
    if (Data == nullptr || Data->GetWaveCount() == 0 || !LoadRoutes(Data))
    {
        UE_LOG(LogTemp, Error, TEXT("Cannot start gameplay: seed/spore waves or routes are unavailable."));
        bGameOver = true;
        return;
    }

    DataSubsystem = Data;
    FinalWave = Data->GetFinalWaveForMode(ModeName);
    if (FinalWave <= 0)
    {
        UE_LOG(LogTemp, Error, TEXT("Cannot start gameplay: final-wave data is unavailable for %s."), *ModeName);
        bGameOver = true;
        return;
    }

    ResetRun();
#if WITH_EDITOR
#include "SeedSporeBalance.inl"
#endif
#if !UE_BUILD_SHIPPING
    if(GetWorld()->WorldType==EWorldType::Game && FParse::Param(FCommandLine::Get(),TEXT("GardenAudit"))) AuditGarden();
#endif
}

void ASeedSporeDefenseGameMode::FitArenaBoard()
{
    for (TActorIterator<ADirectionalLight> Sun(GetWorld()); Sun; ++Sun)
    {
        Sun->SetActorRotation(FRotator(-53, -39, 0));
        if(auto* Key=Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
        {
            // The perspective camera dollies back more than 200 tiles at full view.
            const float Far=SeedSporeBoard::MaxViewWidth*(.5f/FMath::Tan(FMath::DegreesToRadians(.5f*SeedSporeBoard::GardenFov))+.71f);
            Key->SetDynamicShadowDistanceMovableLight(Far);
            Key->SetDynamicShadowDistanceStationaryLight(Far);
            Key->SetShadowDistanceFadeoutFraction(.045f);
        }
    }
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
    {
        UStaticMeshComponent* Board = It->GetStaticMeshComponent();
        if (!Board || !Board->GetStaticMesh() ||
            (Board->GetStaticMesh()->GetName() != TEXT("SM_SeedSporeBoard") &&
             (!Board->GetMaterial(0) || Board->GetMaterial(0)->GetFName()!=TEXT("M_SewnLawn"))))
        {
            continue;
        }
        Board->SetMobility(EComponentMobility::Movable);
        Board->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        auto* Meadow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Gameplay/Garden/M_SewnLawn.M_SewnLawn"));
        Board->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
        Board->SetMaterial(0,Meadow);
        Board->SetWorldLocationAndRotation(FVector(0,0,SeedSporeBoard::SoilZ),FRotator::ZeroRotator);
        // In Classic the visible surface is built from the fence mask below.
        Board->SetVisibility(!FullGrove());
        if(FullGrove())Board->SetCastShadow(false);
        else SeedSporeBoard::Fit(Board, 30000.0*SeedSporeBoard::ModelScale);
        return;
    }
    UE_LOG(LogTemp, Error, TEXT("Seeds and Spores Board missing. Open /Game/Maps/SeedSporeArena."));
}

bool ASeedSporeDefenseGameMode::LoadRoutes(USeedSporeDataSubsystem* Data)
{
    ActiveRoute.Reset();
    MineLocations.Reset();
    RoutesByPlayer.Reset();
    for (int32 RouteIndex = 0; RouteIndex < Data->GetRouteCount(); ++RouteIndex)
    {
        const FJsonObject* RouteRecord = Data->GetRouteRecord(RouteIndex);
        if (RouteRecord == nullptr)
        {
            continue;
        }

        const TArray<TSharedPtr<FJsonValue>>* Waypoints = nullptr;
        if (!RouteRecord->TryGetArrayField(TEXT("waypoints"), Waypoints) || Waypoints == nullptr || Waypoints->Num() < 2)
        {
            continue;
        }

        TArray<FVector> ParsedRoute;
        for (const TSharedPtr<FJsonValue>& WaypointValue : *Waypoints)
        {
            const TSharedPtr<FJsonObject>* Waypoint = nullptr;
            const TArray<TSharedPtr<FJsonValue>>* Center = nullptr;
            if (!WaypointValue.IsValid() || !WaypointValue->TryGetObject(Waypoint) ||
                Waypoint == nullptr || !Waypoint->IsValid() ||
                !(*Waypoint)->TryGetArrayField(TEXT("center"), Center) || Center == nullptr || Center->Num() < 2)
            {
                ParsedRoute.Reset();
                break;
            }

            double X = 0.0;
            double Y = 0.0;
            if (!(*Center)[0].IsValid() || !(*Center)[0]->TryGetNumber(X) ||
                !(*Center)[1].IsValid() || !(*Center)[1]->TryGetNumber(Y))
            {
                ParsedRoute.Reset();
                break;
            }
            // FBX scene conversion reflects Blender Y into Unreal's left-handed plane.
            ParsedRoute.Add(FVector(X*SeedSporeBoard::ModelScale, -Y*SeedSporeBoard::ModelScale, 12.0));
        }

        if (ParsedRoute.Num() < 2)
        {
            continue;
        }
        double PlayerNumber = 0.0;
        if (!RouteRecord->TryGetNumberField(TEXT("player"), PlayerNumber))
        {
            continue;
        }
        const int32 PlayerId = FMath::FloorToInt(PlayerNumber);
        RoutesByPlayer.Add(PlayerId, ParsedRoute);
        const TArray<TSharedPtr<FJsonValue>>* Mine = nullptr;
        if (RouteRecord->TryGetArrayField(TEXT("mine"), Mine) && Mine && Mine->Num() == 2)
        {
            MineLocations.Add(FVector((*Mine)[0]->AsNumber(), -(*Mine)[1]->AsNumber(), 0.0)*SeedSporeBoard::ModelScale);
        }
    }

    DataSubsystem=Data;
    SelectRoute(1);
    if (ActiveRoute.Num() < 2 || RoutesByPlayer.IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT("Seed/spore route data did not contain usable waypoint paths."));
        return false;
    }
    return true;
}

static constexpr double NurseryScale=SeedSporeBoard::TileScale*.9;

void ASeedSporeDefenseGameMode::SelectRoute(int32 PlayerNumber)
{
    const TArray<FVector>* Route = RoutesByPlayer.Find(PlayerNumber);
    if (Route != nullptr && Route->Num() >= 2)
    {
        ActiveRoutePlayer = PlayerNumber;
        ActiveRoute = *Route;
        if(FullGrove())
        {
            // Sidewinder. The vertical leg from hut 1 to 2 and the return
            // from 4 to 5 share a buildable crossing, never a checkpoint.
            static const FIntPoint Court[]={
                {-17,-7},{4,-7},{4,10},{-12,10},{-12,-1},{15,-1},{15,9}
            };
            ActiveRoute.SetNum(UE_ARRAY_COUNT(Court));
            for(int I=0;I<UE_ARRAY_COUNT(Court);++I)
                ActiveRoute[I]=FVector(Court[I].X*SeedSporeBoard::Cell,Court[I].Y*SeedSporeBoard::Cell,12.);
        }
        for (auto Flag : Flags) if (Flag.IsValid()) Flag->Destroy();
        Flags.Reset();
        HutPulses.Reset();
        for (int32 I=0; I<ActiveRoute.Num(); ++I)
        {
            if(FullGrove() && I==ActiveRoute.Num()-1)break; // The grove itself marks the finish.
            FString Shape=I==0?TEXT("FloraBell"):I==ActiveRoute.Num()-1?TEXT("FloraOak"):TEXT("GroveWayhouse");
            if(FullGrove() && I==0)Shape=TEXT("BugCavern");
            if(FullGrove() && I>0 && I+1<ActiveRoute.Num())Shape=FString::Printf(TEXT("GardenHut%d"),I);
            const FString Path=FString::Printf(TEXT("/Game/Art/Gameplay/Garden/SM_%s.SM_%s"),*Shape,*Shape);
            auto* Flag=GetWorld()->SpawnActor<AStaticMeshActor>(HutCenter(I),FRotator::ZeroRotator);
            if (!Flag) continue;
            Flags.Add(Flag);
            auto* Piece=Flag->GetStaticMeshComponent();
            Piece->SetMobility(EComponentMobility::Movable);
            Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Piece->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
            const bool Hut=I>0 && I+1<ActiveRoute.Num();
            if(Hut && FullGrove())
            {
                Piece->SetRelativeScale3D(FVector(NurseryScale));
                Flag->SetActorRotation(FRotator(0,HutYaw(I),0));
            }
            else SeedSporeBoard::Fit(Piece,Hut?SeedSporeBoard::Cell*1.176:SeedSporeBoard::TowerWidth);
            if(FullGrove() && I==0)
            {
                Piece->SetRelativeScale3D(FVector(SeedSporeBoard::TileScale));
            }
            if(Hut && !FullGrove())Piece->SetWorldRotation(FRotator(0,I%2?-14:15,0));
        }
        DressLane();
    }
}

double ASeedSporeDefenseGameMode::HutYaw(int Index) const
{
    // The carved door is on local +Y. Look from the root to the incoming lane.
    const auto Turn=SeedSporeBoard::Snap(ActiveRoute[Index]);
    const auto In=(ActiveRoute[Index-1]-ActiveRoute[Index]).GetSafeNormal2D();
    return (Turn+In*(1.5*SeedSporeBoard::Cell)-HutCenter(Index)).Rotation().Yaw-90.;
}

FVector ASeedSporeDefenseGameMode::HutCenter(int Index) const
{
    auto P=SeedSporeBoard::Snap(ActiveRoute[Index]);
    if(FullGrove() && Index>0 && Index+1<ActiveRoute.Num())
    {
        const FVector In=(ActiveRoute[Index-1]-ActiveRoute[Index]).GetSafeNormal2D();
        const FVector Out=(ActiveRoute[Index+1]-ActiveRoute[Index]).GetSafeNormal2D();
        P+=(In+Out)*(.5*SeedSporeBoard::Cell);
    }
    return P;
}

namespace
{
    constexpr int HeartRadius=2;
    constexpr double GroveScale=(2.*HeartRadius+1.)/9.;
}

#include "SeedSporeAnimalGrove.inl"

void ASeedSporeDefenseGameMode::DressLane()
{
    const auto& Lane=LaneMasks[ActiveRoutePlayer-1];
    constexpr double Unit=SeedSporeBoard::Cell;
    const bool Full=FullGrove();
    // 39 by 29 playable pitches, with an extra west and south fence index.
    auto GridIndex=[Full,&Lane](int Index,int Origin){
        if(!Full)return FMath::RoundToInt32(Index*SeedSporeBoard::ModelScale/SeedSporeBoard::TileScale);
        return Origin==25 ? -17+FMath::RoundToInt32(39.*(Index-Lane.X)/(Lane.Width-1))
                          : -15+FMath::RoundToInt32(29.*(Index-Lane.Y)/(Lane.Height-1));
    };
    GardenBounds=FBox(FVector(GridIndex(Lane.X,25)*Unit,GridIndex(Lane.Y,52)*Unit,0),
        FVector(GridIndex(Lane.X+Lane.Width-1,25)*Unit,GridIndex(Lane.Y+Lane.Height-1,52)*Unit,0)).ExpandBy(100.);
    Rim.Reset();
    NoPlant.Reset();
    for(int Y=0;Y<Lane.Height;++Y)for(int X=0;X<Lane.Width;++X)
    {
        const char Tile=Lane.Cells[Y*Lane.Width+X];
        const FIntPoint At(GridIndex(X+Lane.X,25),GridIndex(Y+Lane.Y,52));
        if(Tile=='#')Rim.Add(At);
    }
    auto Grid=[](FVector P){return FIntPoint(FMath::RoundToInt(P.X/SeedSporeBoard::Cell),FMath::RoundToInt(P.Y/SeedSporeBoard::Cell));};
    // The mouth opens into a rounded three-cell apron. Only planting and
    // relocation are restricted. The intact lane graph still admits bugs here.
    TSet<FIntPoint> Barren;
    if(Full)
    {
        const auto Inlet=Grid(ActiveRoute[0]);
        for(int X=1;X<=3;++X)
            for(int Y=X-4;Y<=4-X;++Y)
                Barren.Add(Inlet+FIntPoint(X,Y));
        NoPlant.Append(Barren);
    }
    auto OnAsh=[&](FVector P){return Full && Barren.Contains(Grid(P));};
    for(int I=0;I<ActiveRoute.Num();++I)
    {
        const auto Anchor=Grid(ActiveRoute[I]);
        NoPlant.Add(Anchor);
        if(!Full || I==0 || I+1==ActiveRoute.Num())continue;
        const auto Corner=Grid(HutCenter(I)-FVector(.5,.5,0)*Unit);
        for(int DX:{0,1})for(int DY:{0,1})NoPlant.Add(Corner+FIntPoint(DX,DY));
    }
    for(auto Component:Scenery) Component->DestroyComponent();
    Scenery.Reset();
    auto* BorderCloth=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Gameplay/Garden/M_QuiltBorder.M_QuiltBorder"));
    auto* GardenCloth=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Gameplay/Garden/M_QuiltGarden.M_QuiltGarden"));
    for(auto Name:{TEXT("Sett0"),TEXT("Sett1"),TEXT("Sett2"),Full?TEXT("Picket"):TEXT("BedSeam"),TEXT("Grass0"),TEXT("Grass1"),TEXT("Grass2"),
                   TEXT("GroveTree0"),TEXT("GroveTree1"),TEXT("GroveTree2"),TEXT("GroveTree3"),TEXT("Wild0"),TEXT("Wild1"),TEXT("Wild2"),TEXT("Wild3"),TEXT("Rimrock"),
                   TEXT("Meadow0"),TEXT("Meadow1"),TEXT("Meadow2"),TEXT("GeraniumPots"),TEXT("Apiary"),TEXT("BirdBath"),
                   TEXT("Toadstools"),TEXT("Lavender"),TEXT("StonePosy"),
                   TEXT("KeeperCottage"),TEXT("Windmill"),TEXT("MillSails"),TEXT("Glasshouse"),TEXT("FarmStand"),TEXT("LilyPool"),TEXT("Allotment0"),TEXT("Allotment1"),TEXT("Allotment2"),TEXT("Pickets"),TEXT("Drift0"),TEXT("Drift1"),TEXT("Drift2"),TEXT("ChimneyPuff"),TEXT("Skipper"),
                   TEXT("Sett3"),TEXT("Sett4"),TEXT("Sett5"),TEXT("Sett6"),TEXT("Sett7"),TEXT("GroveBrook0"),TEXT("GroveBrook1"),TEXT("BrookBridge"),TEXT("HedgeJoin0"),TEXT("HedgeJoin1"),TEXT("KitchenSoil"),TEXT("CourtFence"),TEXT("Weevil"),TEXT("BurrowLoam"),
                   TEXT("RoseArbor"),TEXT("PetalBank0"),TEXT("PetalBank1"),TEXT("PetalBank2"),TEXT("PetalBank3"),TEXT("HoneyScout"),
                   TEXT("DiningPot"),TEXT("Trowel"),TEXT("Reel0"),TEXT("Reel1"),TEXT("Sprinkler"),
                   TEXT("Sachet0"),TEXT("Sachet1"),TEXT("Sachet2"),TEXT("Echeveria0"),TEXT("Echeveria1"),TEXT("Sprig0"),TEXT("Sprig1"),TEXT("MossBed"),
                   TEXT("RimSun"),TEXT("Windfall"),TEXT("Crumbs"),TEXT("Robin"),TEXT("RobinWing"),TEXT("RobinLeft"),TEXT("Runner"),TEXT("Snips"),TEXT("Cutting"),TEXT("Ladybird"),TEXT("DiningTable"),TEXT("DroppedCloth")})
    {
        const int32 Index=Scenery.Num();
        FString Path=FString::Printf(TEXT("/Game/Art/Gameplay/%s/SM_%s.SM_%s"),Index==15 || FCString::Strncmp(Name,TEXT("Sett"),4)==0?TEXT("Trails"):Index>=7 && Index<15?TEXT("Edging"):TEXT("Garden"),Name,Name);
        // Cluster stationary foliage once. Animated pieces retain their stable instance indices.
        const bool Foliage=(Index>=4 && Index<=18) || (Index>=55 && Index<=58);
        UInstancedStaticMeshComponent* Part=nullptr;
        if(Foliage)
        {
            auto* Cluster=NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
            Cluster->bAutoRebuildTreeOnInstanceChanges=false;
            Part=Cluster;
        }
        else Part=NewObject<UInstancedStaticMeshComponent>(this);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
        if(const auto* Surface=Part->GetMaterial(0))
        {
            if(BorderCloth && Surface->GetFName()==TEXT("M_Border"))Part->SetMaterial(0,BorderCloth);
            if(GardenCloth && Surface->GetFName()==TEXT("M_Foliage"))Part->SetMaterial(0,GardenCloth);
        }
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow((Index>=61 && Index<=82 && Index!=79) || Index==3 || Index==51 || Index==15 || Index==47 || Index==54 || (Index>=25 && Index<=34) || (Index>=19 && Index<=23) || (Index>=7 && Index<11));
        Part->RegisterComponent();
        Part->SetVisibility(true);
        Part->SetHiddenInGame(false);
        Scenery.Add(Part);
    }
    // The Heart is scenery only. Leave the final path cell and the entrance to the grove clear.
    const auto LastStep=(ActiveRoute.Last()-ActiveRoute[ActiveRoute.Num()-2]).GetSafeNormal2D();
    const FVector ExitTile=SeedSporeBoard::Snap(ActiveRoute.Last());
    HeartBase=ExitTile+LastStep*Unit*(Full?HeartRadius-1.:1.45);
    // Extend the hedge beyond the goal, including the side edge on mirrored lanes.
    // The pathfinder and placement checks still use the original GardenBounds.
    SceneryBounds=GardenBounds;
    const FVector Across(-LastStep.Y,LastStep.X,0);
    if(!Full) for(double Sign:{-1.,1.})
        SceneryBounds+=ExitTile+LastStep*Unit*(Full?8:6)+Across*(Sign*Unit*(Full?5.6:5.));
    if(!Full)Scenery[10]->AddInstance(FTransform(FRotator(0,24,0),HeartBase,FVector(1.32,1.32,1.53)*SeedSporeBoard::ModelScale),true);
    SetActorHiddenInGame(false);
    FRandomStream Random(300+ActiveRoutePlayer);
    // The binding hugs the non-playable side of the tile boundary. No tall
    // posts, including at the four corner joins. Leave the inlet unstitched.
    auto BindEdge=[&](const FVector& From,const FVector& To)
    {
        const FVector Run=To-From;
        const int Sections=FMath::Max(1,FMath::RoundToInt(Run.Size()/(8.*Unit)));
        const FVector Size(Run.Size()/(800.*Sections),Unit/100.,Unit/100.);
        for(int I=0;I<Sections;++I)
            Scenery[3]->AddInstance(FTransform(Run.Rotation(),From+Run*((I+.5)/Sections),Size),true);
    };
    auto A=SceneryBounds.Min,B=SceneryBounds.Max;
    A.Z=B.Z=SeedSporeBoard::SoilZ;
    const FVector C(A.X,B.Y,A.Z),D(B.X,A.Y,A.Z);
    FitArenaBoard();
    FVector NW=A,SE=B;
    if(Full)
    {
        NW.X=(Grid(GardenBounds.Min).X+.38)*Unit;
        SE.Y=(Grid(GardenBounds.Max).Y-.38)*Unit;
    }
    const FVector SW(NW.X,SE.Y,A.Z);
    int32 LawnGroup=INDEX_NONE;
    if(Full)
    {
        const FIntPoint Lo=Grid(GardenBounds.Min),Hi=Grid(GardenBounds.Max),Mouth=Grid(ActiveRoute[0]);
        auto Playable=[&](FIntPoint P){
            return P.X>Lo.X && P.X<=Hi.X && P.Y>=Lo.Y && P.Y<Hi.Y && !Rim.Contains(P);
        };
        // World-space UVs let strips share the same knitted pattern without seams.
        auto* Grass=NewObject<UInstancedStaticMeshComponent>(this);
        Grass->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
        Grass->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Gameplay/Garden/M_SewnLawn.M_SewnLawn")));
        Grass->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Grass->SetCastShadow(false);
        Grass->RegisterComponent();
        LawnGroup=Scenery.Add(Grass);
        const FVector Cave(Mouth.X*Unit,Mouth.Y*Unit,SeedSporeBoard::SoilZ);
        for(const TCHAR* Name:{TEXT("BarrenFan"),TEXT("CinderTrail")})
        {
            auto* Layer=NewObject<UInstancedStaticMeshComponent>(this);
            const auto Asset=FString::Printf(TEXT("/Game/Art/Gameplay/Garden/SM_%s.SM_%s"),Name,Name);
            Layer->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Asset));
            Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Layer->SetCanEverAffectNavigation(false);
            Layer->SetCastShadow(false);
            Layer->RegisterComponent();
            Layer->AddInstance(FTransform(FQuat::Identity,Cave,FVector(SeedSporeBoard::TileScale)),true);
            Scenery.Add(Layer);
        }
        for(int Y=Lo.Y;Y<Hi.Y;++Y)
        {
            int X=Lo.X+1;
            while(X<=Hi.X)
            {
                if(!Playable({X,Y})){++X;continue;}
                const int First=X;
                while(X<=Hi.X && Playable({X,Y}))++X;
                Grass->AddInstance(FTransform(FQuat::Identity,
                    FVector(.5*(First+X-1)*Unit,Y*Unit,A.Z),FVector((X-First)*Unit/100.,Unit/100.,1)),true);
            }
        }
        for(int Y=Lo.Y;Y<Hi.Y;++Y)
        for(int X=Lo.X+1;X<=Hi.X;++X)
        {
            const FIntPoint Cell(X,Y);
            if(!Playable(Cell))continue;
            for(FIntPoint Dir:{FIntPoint(1,0),FIntPoint(-1,0),FIntPoint(0,1),FIntPoint(0,-1)})
            {
                if(Playable(Cell+Dir))continue;
                if(Dir.X<0 && X==Lo.X+1 && FMath::Abs(Y-Mouth.Y)<=1)continue;
                const FVector N(Dir.X,Dir.Y,0);
                Scenery[3]->AddInstance(FTransform(FRotator(0,N.Rotation().Yaw-90,0),
                    FVector(X*Unit,Y*Unit,A.Z)+N*(.5*Unit),FVector(Unit/100.)),true);
            }
        }
    }
    else { BindEdge(NW,SW);BindEdge(NW,D);BindEdge(SE,SW);BindEdge(SE,D); }
    // Use a separate stream so adding small props does not change the rest of the grove.
    FRandomStream Orchard(3071+ActiveRoutePlayer);
    auto Detail=[&](int Type,FVector At,double Scale,double Yaw)
    {
        if(OnAsh(At))return;
        Scenery[Type]->AddInstance(FTransform(FRotator(0,Yaw,0),At,FVector(Scale*SeedSporeBoard::ModelScale)),true);
    };
#include "SeedSporeVillage.inl"
    if(!Full)for(int Edge=0;Edge<4;++Edge)
    {
        const FVector Start=Edge<2?A:B;
        const FVector Along=(Edge%2?D:C)-Start;
        const FVector Outward=(Start+Along*.5-SceneryBounds.GetCenter()).GetSafeNormal2D();
        // Flower beds occur in drifts, with sheltered gaps in the grove canopy.
        const int BedsAlong=FMath::Max(2,FMath::FloorToInt(Along.Size()/(2.9*Unit)));
        for(int I=0;I<BedsAlong;++I)
        {
            const auto Center=Start+Along*((I+Orchard.FRandRange(.29f,.71f))/BedsAlong);
            const int Palette=(I+Edge)%3;
            const auto Tangent=Along.GetSafeNormal();
            for(int J=-1;J<=1;++J)
            {
                auto Place=Center+Tangent*(J*Unit*.62)-Outward*Orchard.FRandRange(27,65);
                if(!InClearing(Place,1.33))Detail(J==0?19+Palette:22+(I+Edge)%2,Place,J==0?1.21:.83,Orchard.FRandRange(-25,25));
            }
        }
        for(int I=0;I<45;++I)
        {
            const auto Base=Start+Along*Random.FRand();
            auto Tree=Base+Outward*(Random.FRandRange(208,550)+(Full && Edge==2?Unit*1.22:0.));
            if(!InClearing(Tree,2.18))Scenery[Random.RandRange(7,10)]->AddInstance(FTransform(FRotator(0,Random.FRandRange(0,360),0),Tree,FVector(Random.FRandRange(.7,1.33)*SeedSporeBoard::ModelScale)),true);
            const auto Flowers=Base-Outward*Random.FRandRange(38,110);
            if(!InClearing(Flowers,1.43))Scenery[Random.RandRange(11,14)]->AddInstance(FTransform(FRotator(0,Random.FRandRange(0,360),0),Flowers,FVector(Random.FRandRange(.72,1.35)*SeedSporeBoard::ModelScale)),true);
        }
    }
    // The shorter finish places the grove inside the arena. Keep the approach open.
    if(Full)
    {
        // Enter the animal grove through its north gate.
        // Only the centre approach is passable. Reserve the entire 5x5 animal grove.
        for(int Depth=-HeartRadius;Depth<=HeartRadius;++Depth)
            for(int Side=-HeartRadius;Side<=HeartRadius;++Side)
            {
                const auto Tile=Grid(HeartBase+Unit*(LastStep*Depth+Across*Side));
                NoPlant.Add(Tile);
                if(Side!=0 || Depth>1-HeartRadius)Rim.Add(Tile);
            }
    }
    RefreshPath();
    TSet<FVector> RoadTiles;
    for(auto Point:Ground) RoadTiles.Add(SeedSporeBoard::Snap(Point));
    PavedTiles=RoadTiles;
    for(int32 I=0;I<240;++I)
    {
        FVector P(Random.FRandRange(A.X,B.X),Random.FRandRange(A.Y,B.Y),A.Z);
        if(RoadTiles.Contains(SeedSporeBoard::Snap(P)) || InClearing(P,1.24)) continue;
        const double Scale=Random.FRandRange(.55,1.4);
        const int GrassType=Random.RandRange(4,6);
        const double GrassYaw=Random.FRandRange(0,360);
        if(!OnAsh(P))Scenery[GrassType]->AddInstance(FTransform(FRotator(0,GrassYaw,0),P,FVector(Scale*SeedSporeBoard::ModelScale)),true);
    }

    // Low sweeps of clover break up bare soil without covering a tile or a cobble.
    for(int J=0;J<14;++J)
    {
        FVector P(Orchard.FRandRange(GardenBounds.Min.X,GardenBounds.Max.X),
                  Orchard.FRandRange(GardenBounds.Min.Y,GardenBounds.Max.Y),A.Z);
        const double Yaw=Orchard.FRandRange(0,360);
        for(int K=0;K<11;++K)
        {
            const FVector Spot=P+FRotator(0,Yaw,0).RotateVector(FVector(77.*K,91*FMath::Sin(.61*K)+Orchard.FRandRange(-43,43),0));
            if(GardenBounds.IsInsideXY(Spot) && !Outside(Spot) && !RoadTiles.Contains(SeedSporeBoard::Snap(Spot)))
                Detail(16+J%3,Spot,Orchard.FRandRange(.85,1.63),K*69.);
        }
    }
    // Loose clusters of low wildflowers across the entire lawn. Each region has a dominant colour.
    FRandomStream Patchwork(8051);
    for(int Strip=0;Strip<6;++Strip)
    for(int Band=0;Band<6;++Band)
    {
        const FVector Anchor(FMath::Lerp(GardenBounds.Min.X,GardenBounds.Max.X,(Strip+Patchwork.FRandRange(.16,.84))/6.),
                             FMath::Lerp(GardenBounds.Min.Y,GardenBounds.Max.Y,(Band+Patchwork.FRandRange(.16,.84))/6.),A.Z);
        const double Heading=Patchwork.FRandRange(0,360);
        for(int K=-3;K<=3;++K)
        {
            const double Azimuth=Heading+137.51*K;
            const double PetalDistance=Unit*FMath::Sqrt(double(K+3))*.46;
            const auto Bud=Anchor+FRotator(0,Azimuth,0).RotateVector(FVector(PetalDistance,Patchwork.FRandRange(-.12,.12)*Unit,0));
            if(!GardenBounds.IsInsideXY(Bud) || Outside(Bud) || InClearing(Bud,1.) ||
               RoadTiles.Contains(SeedSporeBoard::Snap(Bud)) || FVector::Dist2D(Bud,HeartBase)<Unit*2.7)continue;
            Detail(55+(Strip/2+Band/2+int(K==2))%4,Bud,Patchwork.FRandRange(1.03,1.67),Azimuth+65.);
        }
    }
    for(int K=0;K<10;++K)Detail(59,FVector(FMath::Lerp(A.X,B.X,(K%5+.5)/5.),K<5?A.Y-(Full?1.15:2.1)*Unit:B.Y+(Full?1.05:12.6)*Unit,A.Z+103.),1.,0.);
    // Leave the playable cells open. Low ground cover follows the edges of the fixed path.
    for(int K=0;K<104;++K)
    {
        const FVector Center(Orchard.FRandRange(A.X,B.X),Orchard.FRandRange(A.Y,B.Y),A.Z);
        for(int I=0;I<=K%3;++I)
        {
            FVector P=Center+FVector(Orchard.FRandRange(-94,94),Orchard.FRandRange(-94,94),0);
            if(!RoadTiles.Contains(SeedSporeBoard::Snap(P)))
                Detail(16+K%3,P,Orchard.FRandRange(.67,1.15),Orchard.FRandRange(0,360));
        }
    }
    for(int I=1;I<Ground.Num();++I)
    {
        const FVector Axis=(Ground[I]-Ground[I-1]).GetSafeNormal2D();
        if(I%5>1)continue;
        Detail(16+(I/5)%3,SeedSporeBoard::Snap(Ground[I])+FVector(-Axis.Y,Axis.X,0)*Unit*(I%3?.57:-.56),.94,Axis.Rotation().Yaw);
    }
    // Lay the cobbles once along the empty lane. Only the creep route changes during play.
    TSet<FVector> Used;
    constexpr int32 Paving[]={0,1,2,40,41,42,43,44};
    FRandomStream Mason(173+ActiveRoutePlayer);
    int PrevStone=INDEX_NONE;
    if(Full)for(int I=1;I+1<ActiveRoute.Num();++I)
    {
        Scenery[50]->AddInstance(FTransform(FRotator(0,90.*(I%4),0),HutCenter(I),FVector(SeedSporeBoard::TileScale)),true);
        for(int DX:{0,1})for(int DY:{0,1})
        {
            const FVector At=SeedSporeBoard::Snap(HutCenter(I)+FVector(DX-.5,DY-.5,0)*Unit);
            Used.Add(At);
        }
    }
    for(const auto& Site:Ground)
    {
        auto P=SeedSporeBoard::Snap(Site);
        if(Used.Contains(P)) continue;
        Used.Add(P);
        // Edge profiles match in world orientation. Do not rotate on bends.
        int Stone=Mason.RandRange(0,UE_ARRAY_COUNT(Paving)-1);
        if(Stone==PrevStone)Stone=(Stone+1)%UE_ARRAY_COUNT(Paving);
        PrevStone=Stone;
        if(OnAsh(P))continue;
        Scenery[Paving[Stone]]->AddInstance(FTransform(FQuat::Identity,P+FVector(0,0,.014*Unit),FVector(SeedSporeBoard::TileScale)),true);
    }
    // Thread runs along exposed verges only. Keep crossings, doors and the walkable
    // middle clear. One instanced group, no collision or per-frame work.
    auto* Stitch=NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
    Stitch->SetMobility(EComponentMobility::Movable);
    Stitch->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Stitch->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Gameplay/Garden/M_Thread.M_Thread")));
    Stitch->SetCastShadow(false);
    Stitch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Stitch->SetCanEverAffectNavigation(false);
    Stitch->RegisterComponent();
    Scenery.Add(Stitch);
    TArray<FTransform> ThreadPoses;
    for(const FVector& Site:RoadTiles)
    {
        if(NoPlant.Contains(Grid(Site)))continue;
        for(const FVector& Out:{FVector::ForwardVector,FVector::BackwardVector,FVector::LeftVector,FVector::RightVector})
        {
            const auto Adjacent=SeedSporeBoard::Snap(Site+Out*Unit);
            if(RoadTiles.Contains(Adjacent)||NoPlant.Contains(Grid(Adjacent)))continue;
            const FVector Along(-Out.Y,Out.X,0);
            for(int J=-1;J<=1;++J)
            {
                const FVector Spot=Site+(Out*.513+Along*(J/3.))*Unit+FVector(0,0,.034*Unit);
                ThreadPoses.Emplace(FRotator(0.,Along.Rotation().Yaw+2*J,0.),Spot,FVector(.195,.033,.019)*(Unit/100.));
            }
        }
    }
    if(!ThreadPoses.IsEmpty())Stitch->AddInstances(ThreadPoses,false,true,false);
    for(const FIntPoint& Tile:Rim)
    {
        FVector At(Tile.X*Unit,Tile.Y*Unit,A.Z);
        if((Full && NoPlant.Contains(Tile)) || FVector::Dist2D(At,HeartBase)<Unit*3.5)continue;
        if(InClearing(At,1.24))
        {
            // Keep a visible boundary at every protected cell, including the cottage threshold.
            if(!InClearing(At,.73))
            {
                Detail(34,At+South*Unit*.29,.87,East.Rotation().Yaw);
                Detail(35+FMath::Abs(Tile.X/3)%3,At+South*Unit*.18,.76,East.Rotation().Yaw);
            }
            continue;
        }
        if(Full)
        {
            const int Pattern=Orchard.RandRange(0,11);
            // The bank fills the protected cell. Offset blossoms break up the grid.
            const double Angle=Orchard.FRandRange(0,360);
            Scenery[Pattern<9?75:72]->AddInstance(FTransform(FRotator(0,Pattern<9?0.:Angle,0),At,FVector(Unit/100.)),true);
            At+=FVector(Orchard.FRandRange(-.13,.13),Orchard.FRandRange(-.13,.13),.105)*Unit;
            if(Pattern<8)
            {
                if(Pattern==1 && Rim.Contains(Tile+FIntPoint(1,0)) && Rim.Contains(Tile-FIntPoint(1,0)))
                    Scenery[74]->AddInstance(FTransform(FRotator(0,Orchard.FRandRange(-17.,17.),0),At,FVector(Unit/100.)),true);
                continue;
            }
            const double Size=Orchard.FRandRange(.64,1.36);
            const int Type=Pattern==8?69:Pattern==11?70:Pattern==9?71:68;
            Scenery[Type]->AddInstance(FTransform(FRotator(0,Orchard.FRandRange(0,360),0),At,FVector(Size*Unit/100.)),true);
            continue;
        }
        bool Edge=false;
        for(const auto Offset:{FIntPoint(1,0),FIntPoint(0,1),FIntPoint(-1,0),FIntPoint(0,-1)})
            if(!Rim.Contains(Tile+Offset) && GardenBounds.IsInsideXY(At+FVector(Offset.X*Unit,Offset.Y*Unit,0))) Edge=true;
        if(!Edge)
        {
            if(Random.FRand()<.44f) Scenery[Random.RandRange(7,10)]->AddInstance(FTransform(FRotator(0,Random.FRandRange(0,360),0),At,FVector(Random.FRandRange(.52,.87)*SeedSporeBoard::ModelScale)),true);
            continue;
        }
        const float RockHeight=Random.FRandRange(.76,1.24);
        Scenery[15]->AddInstance(FTransform(FRotator(0,90*Random.RandRange(0,3),0),At,FVector(1.02*SeedSporeBoard::TileScale,1.02*SeedSporeBoard::TileScale,RockHeight*SeedSporeBoard::ModelScale)),true);
        const int Patch=Orchard.RandRange(0,11);
        if(Patch<8)
        {
            // Plant the nonbuildable rim. Keep the low front edge clear of nearby bugs.
            const int Type=Patch==0?19:Patch==1?23:Patch==2?22:Patch==3?20:Patch==4?21:24;
            Detail(Type,At+FVector(0,0,RockHeight*71*SeedSporeBoard::ModelScale),Type==24?1.18:Type==20 || Type==21?1.12:.93,Orchard.FRandRange(-60,60));
        }
    }
    if(Full)
    {
        // Keep the enclosure clear of legacy village props and retain the incoming cobbles.
        for(int I=3;I<Scenery.Num();++I)
        {
            if(I==3 || (I>=40 && I<=44) || I==LawnGroup)continue;
            auto* Group=Scenery[I].Get();
            TArray<int32> Remove;
            for(int J=Group->GetInstanceCount()-1;J>=0;--J)
            {
                FTransform Pose;
                Group->GetInstanceTransform(J,Pose,true);
                const auto OffsetFromGrove=(Pose.GetLocation()-HeartBase)/Unit;
                if(FMath::Abs(OffsetFromGrove.X)<HeartRadius+.62 && FMath::Abs(OffsetFromGrove.Y)<HeartRadius+.62)Remove.Add(J);
            }
            if(!Remove.IsEmpty())Group->RemoveInstances(Remove,true);
        }
    }
    // The west and south stitched edges occupy the outer cells. Reserve them after
    // scenery generation, without adding another row of visible rocks.
    if(Full)
    {
        const FIntPoint WestEdge=Grid(GardenBounds.Min),SouthEdge=Grid(GardenBounds.Max);
        const FIntPoint Inlet=Grid(ActiveRoute[0]);
        for(int Y=WestEdge.Y;Y<=SouthEdge.Y;++Y)
            if(Y!=Inlet.Y)Rim.Add(FIntPoint(WestEdge.X,Y));
        for(int X=WestEdge.X;X<=SouthEdge.X;++X)Rim.Add(FIntPoint(X,SouthEdge.Y));
    }
    PrepareSanctuary();
    for(auto Component:Scenery)
        if(auto* Cluster=Cast<UHierarchicalInstancedStaticMeshComponent>(Component.Get()))
            Cluster->BuildTreeIfOutdated(true,true);
}

void ASeedSporeDefenseGameMode::RefreshPath()
{
    TArray<FVector> NewGround;
    if(!FindPath(NewGround)) return;
    Ground=MoveTemp(NewGround);
    // Join foliage only across shared walls. Preserve the grid edge facing an open lane.
    constexpr double Step=SeedSporeBoard::Cell;
    auto Tile=[](const FVector& P){return FIntPoint(FMath::RoundToInt32(P.X/SeedSporeBoard::Cell),FMath::RoundToInt32(P.Y/SeedSporeBoard::Cell));};
    // Cosmetic only. Leave every actual crossing open, including diagonal
    // approaches and paths that revisit a courtyard later in the maze.
    if(FullGrove() && Scenery.IsValidIndex(52))
    {
        TMap<FIntPoint,int32> Gates;
        const FIntPoint Outward[]={{1,0},{0,1},{-1,0},{0,-1}};
        for(int I=1;I<Ground.Num();++I)
        {
            const FIntPoint A=Tile(Ground[I-1]),B=Tile(Ground[I]);
            if(!NoPlant.Contains(A) && !NoPlant.Contains(B))continue;
            for(int J=0;J<4;++J)
            {
                const auto D=Outward[J];
                if((B.X-A.X)*D.X+(B.Y-A.Y)*D.Y>0)
                {
                    Gates.FindOrAdd(A)|=1<<J;
                    Gates.FindOrAdd(B)|=1<<((J+2)%4);
                }
            }
        }
        TArray<FTransform> Rails;
        for(int I=1;I+1<ActiveRoute.Num();++I)
        {
            const auto Anchor=Tile(HutCenter(I)+FVector(.5,-.5,0)*Step);
            for(int J=0;J<4;++J)for(int Half=0;Half<2;++Half)
            {
                const auto D=Outward[J];
                const auto P=Anchor+FIntPoint(D.X==0?Half-1:D.X>0?0:-1,D.Y==0?Half:D.Y>0?1:0);
                if(Gates.FindRef(P)&(1<<J))continue;
                const FVector At((P.X+.465*D.X)*Step,(P.Y+.465*D.Y)*Step,SeedSporeBoard::SoilZ);
                Rails.Emplace(FRotator(0,90*(J+1),0),At,FVector(SeedSporeBoard::TileScale));
            }
        }
        Scenery[51]->ClearInstances();
        if(Rails.Num())Scenery[51]->AddInstances(Rails,false,true,false);
    }
    TSet<FIntPoint> Wall;
    for(auto R:Rocks) if(R.IsValid()) Wall.Add(Tile(R->GetActorLocation()));
    TSet<FIntPoint> Beds;
    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
        if(!It->IsSpore()) Beds.Add(Tile(It->GetActorLocation()));
    // Loose leaves where occupied corners meet. Keep the open cells clear.
    if(Scenery.Num()>=50)
    {
        TArray<FTransform> Joins[2];
        auto Occupied=[&](const FIntPoint& P){return Wall.Contains(P)||Beds.Contains(P);};
        auto Corners=[&](const FIntPoint& P)
        {
            for(int DX:{-1,1})
            {
                const FIntPoint Q=P+FIntPoint(DX,1);
                if(!Occupied(Q) || Occupied(P+FIntPoint(DX,0)) || Occupied(P+FIntPoint(0,1)))continue;
                const bool Tall=Wall.Contains(P) && Wall.Contains(Q);
                FRandomStream Sprig(HashCombine(GetTypeHash(P),GetTypeHash(DX)));
                const double Scale=Step/205.*Sprig.FRandRange(.77,1.05);
                const double Z=Tall?Sprig.FRandRange(.81,1.08):.42;
                const FVector Center((P.X+.5*DX)*Step,(P.Y+.5)*Step,SeedSporeBoard::SoilZ);
                const auto Turn=FRotator(0,Sprig.FRandRange(-19,19),0).Quaternion();
                const auto Offset=Turn.RotateVector(FVector(0,21*Scale,0));
                Joins[DX>0?1:0].Emplace(Turn,Center+FVector(0,21*Scale*Z,0)-Offset,FVector(Scale,Scale,Scale*Z));
            }
        };
        for(auto P:Wall)Corners(P);
        for(auto P:Beds)if(!Wall.Contains(P))Corners(P);
        for(int I=0;I<2;++I)
        {
            Scenery[48+I]->ClearInstances();
            if(Joins[I].Num())Scenery[48+I]->AddInstances(Joins[I],false,true,false);
        }
    }
    for(auto Weak:HedgeLeaves)
    {
        auto* Leaves=Weak.Get();
        if(!Leaves || !Leaves->GetStaticMesh() || !IsValid(Leaves->GetOwner())) continue;
        const auto P=Tile(Leaves->GetOwner()->GetActorLocation());
        const bool Side=Wall.Contains(P-FIntPoint(1,0)) || Wall.Contains(P+FIntPoint(1,0));
        const bool End=Wall.Contains(P-FIntPoint(0,1)) || Wall.Contains(P+FIntPoint(0,1));
        const int Turn=FMath::RoundToInt32(Leaves->GetRelativeRotation().Yaw/90.);
        const FRotator Rotation(0,90*Turn,0);
        const auto Bounds=Leaves->GetStaticMesh()->GetBounds();
        // Fit the projected skirt and crown, not the centre of the 3D box.
        // Boxwood's widest lobes sit below mid-height. Allow a small overlap
        // along connected edges only, with depth measured along world Y.
        const double Height=Step*(.485+.009*(GetTypeHash(P)%4));
        const double Rise=Height/FMath::Tan(FMath::DegreesToRadians(SeedSporeBoard::CameraDownAngle));
        const double Width=Step*(Side?1.065:.99);
        const double Depth=Step*(End?1.025:.985)-.43*Rise;
        const bool Crosswise=(Turn%2)!=0;
        const FVector Scale=FVector(Crosswise?Depth:Width,Crosswise?Width:Depth,Height)/(2.*Bounds.BoxExtent);
        Leaves->SetRelativeScale3D(Scale);
        for(auto& Bud:HedgeBuds)if(Bud.Mesh.Get()==Leaves)Bud.FullScale=Scale;
        Leaves->SetRelativeLocation(FVector(0,Rise*.345,Height*.5)-Rotation.RotateVector(Bounds.Origin*Scale));
    }
    if(bIntermission || bGameOver) return;
    // Removing a rock or growing a spore can open a shortcut mid wave.
    // Finish the current step and preserve all remaining checkpoints.
    for(TActorIterator<ASeedSporeCreep> It(GetWorld());It;++It)
    {
        if(It->IsFlying() || !It->IsAlive() || !It->Route.IsValidIndex(It->NextWaypoint)) continue;
        TArray<FVector> Remaining;
        if(FindPath(Remaining,nullptr,*It))
        {
            It->Route=MoveTemp(Remaining);
            It->NextWaypoint=0;
        }
    }
}

bool ASeedSporeDefenseGameMode::FindPath(TArray<FVector>& Out, const FVector* Extra, const ASeedSporeCreep* Walker,const ASeedSporeTower* Moving,TConstArrayView<FVector> Planned) const
{
    Out.Reset();
    if(ActiveRoute.Num()<2) return false;
    auto Cell=[](FVector P){return FIntPoint(FMath::RoundToInt32(P.X/SeedSporeBoard::Cell),FMath::RoundToInt32(P.Y/SeedSporeBoard::Cell));};
    auto Point=[](FIntPoint P){return FVector(P.X*SeedSporeBoard::Cell,P.Y*SeedSporeBoard::Cell,12.0);};
    TSet<FIntPoint> Walls=Rim;
    for(auto Rock:Rocks) if(Rock.IsValid()) Walls.Add(Cell(Rock->GetActorLocation()));
    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
    {
        if(*It!=Moving && !It->IsSpore())
            Walls.Add(Cell(It->GetActorLocation()));
    }
    if(Extra) Walls.Add(Cell(*Extra));
    for(const auto& Site:Planned) Walls.Add(Cell(Site));
    Out.Add(Walker?Walker->Route[Walker->NextWaypoint]:ActiveRoute[0]);
    for(int32 I=Walker?Walker->NextCheckpoint:1;I<ActiveRoute.Num();++I)
    {
        FIntPoint Start=Cell(Out.Last()), End=Cell(ActiveRoute[I]);
        if(Walls.Contains(Start)||Walls.Contains(End)) return false;
        // Octile A*: compare physical travel distance, independent of the paving.
        constexpr double Diagonal=1.4142135623730951;
        const auto Limits=GardenBounds.ExpandBy(-85);
        auto Estimate=[&](FIntPoint P)
        {
            const int32 X=FMath::Abs(P.X-End.X),Y=FMath::Abs(P.Y-End.Y);
            return FMath::Max(X,Y)+(Diagonal-1.)*FMath::Min(X,Y);
        };
        struct FStep { FIntPoint Tile; double Cost,Total; };
        auto Earlier=[](const FStep& L,const FStep& R)
        {
            return L.Total==R.Total?L.Cost>R.Cost:L.Total<R.Total;
        };
        TArray<FStep> Open;
        TMap<FIntPoint,double> Best;
        TMap<FIntPoint,FIntPoint> Prev;
        Open.Add(FStep{Start,0,Estimate(Start)});
        Best.Add(Start,0);
        Prev.Add(Start,Start);
        while(!Open.IsEmpty())
        {
            FStep Current;
            Open.HeapPop(Current,Earlier,EAllowShrinking::No);
            const FIntPoint P=Current.Tile;
            if(Current.Cost>Best.FindChecked(P))continue;
            if(P==End)break;
            for(int32 DX=-1;DX<=1;++DX)for(int32 DY=-1;DY<=1;++DY)
            {
                if(!DX && !DY)continue;
                const FIntPoint N=P+FIntPoint(DX,DY);
                if(Walls.Contains(N) || !Limits.IsInsideXY(Point(N)))continue;
                // Both adjacent cells must be open for a creep's footprint to clear the corner.
                if(DX && DY && (Walls.Contains(FIntPoint(P.X,N.Y)) || Walls.Contains(FIntPoint(N.X,P.Y))))continue;
                const double Cost=Current.Cost+(DX && DY?Diagonal:1.);
                const double* Old=Best.Find(N);
                if(Old && *Old<=Cost+1.e-9)continue;
                Prev.Add(N,P);
                Best.Add(N,Cost);
                Open.HeapPush(FStep{N,Cost,Cost+Estimate(N)},Earlier);
            }
        }
        if(!Prev.Contains(End)) return false;
        TArray<FVector> Back;
        for(auto N=End;N!=Start;N=Prev.FindChecked(N)) Back.Add(Point(N));
        for(int32 J=Back.Num()-1;J>=0;--J) Out.Add(Back[J]);
    }
    return true;
}

// Absolute rotation and scale keep the bed on the grid while its occupant animates.
// One instanced soft shadow layer for every occupied bed. Only rebuild after
// board edits. Camera movement and combat never need per-plant shadow ticks.
void ASeedSporeDefenseGameMode::RefreshPlantShadows()
{
    RefreshShadows=false;
    if(!PlantShade)
    {
        auto* Quad=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
        auto* Ink=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Gameplay/Trails/M_KeeperContact.M_KeeperContact"));
        if(!Quad || !Ink)return;
        PlantShade=NewObject<UInstancedStaticMeshComponent>(this);
        PlantShade->SetStaticMesh(Quad);
        PlantShade->SetMaterial(0,Ink);
        PlantShade->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        PlantShade->SetCanEverAffectNavigation(false);
        PlantShade->SetCastShadow(false);
        PlantShade->RegisterComponent();
    }
    TArray<FTransform> Poses;
    TArray<FTransform> Halo[3];
    constexpr double Unit=SeedSporeBoard::Cell;
    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
    {
        if(It->IsSpore() || It->IsHidden() || !It->CrownWidth())continue;
        const float Reach=FMath::Clamp(float(It->CrownWidth()/Unit),.44f,1.06f);
        const FVector Base=It->GetActorLocation();
        // Fit the luminous band over the glazed rim. World depth clips it
        // behind the stem and adjacent crowns, including during close-ups.
        const int Rarity=It->GrowthTier();
        if(!It->IsHybrid() && Rarity>=3 && Rarity<=5)
        {
            const double Y=SeedSporeBoard::SoilTop/FMath::Tan(FMath::DegreesToRadians(SeedSporeBoard::CameraDownAngle));
            Halo[Rarity-3].Emplace(FQuat::Identity,Base+FVector(0,Y,Unit*.102),FVector(Unit*.01225,Unit*.01225,1.));
        }
        // One contact patch on the bed and a softer cast shadow falling to the right.
        const double BedSurface=It->IsHybrid()?12.75:14.65;
        Poses.Emplace(FQuat::Identity,Base+FVector(.04,.135,BedSurface/128.)*Unit,
                      FVector(.86,.61,1.)*(Unit*.01*Reach));
        const double Lift=FMath::Min(1.6,It->CrownHeight()/Unit);
        Poses.Emplace(FRotator(0,16,0).Quaternion(),Base+FVector(.19+.12*Lift,.105,.033)*Unit,
                      FVector(1.06+.25*Lift,.84,1.)*(Unit*.01*Reach));
    }
    // Keep a projected contact layer under thin pickets and foliage when
    // cascades no longer resolve individual posts. All patches share one batch.
    auto Patch=[&](FVector Base,double Span,double Depth,double Offset,double Angle=0.)
    {
        Base.Z=SeedSporeBoard::SoilZ+Unit*.026;
        Poses.Emplace(FRotator(0,Angle,0).Quaternion(),Base+FVector(Offset,Offset*.61,0)*Unit,
            FVector(Span,Depth,1.)*(Unit*.01));
    };
    if(FullGrove() && Scenery.IsValidIndex(3) && Scenery[3])
    {
        const auto& Fence=Scenery[3];
        for(int I=0;I<Fence->GetInstanceCount();++I)
        {
            FTransform P;
            if(Fence->GetInstanceTransform(I,P,true))
                Patch(P.GetLocation(),1.63,.41,.091,P.Rotator().Yaw);
        }
        for(int I=1;I+1<ActiveRoute.Num();++I)
            Patch(ActiveRoute[I],2.85,2.25,.35);
    }
    for(const auto& Hedge:Rocks)if(Hedge.IsValid())Patch(Hedge->GetActorLocation(),1.53,1.22,.21);
    PlantShade->ClearInstances();
    if(!Poses.IsEmpty())PlantShade->AddInstances(Poses,false,true,false);
    // Only three batches regardless of the number of high-tier seeds.
    RarityRims.SetNum(UE_ARRAY_COUNT(Halo));
    for(int I=0;I<RarityRims.Num();++I)
    {
        auto& Batch=RarityRims[I];
        if(!Batch && !Halo[I].IsEmpty())
        {
            auto* Mat=LoadObject<UMaterialInterface>(nullptr,I==2?
                TEXT("/Game/Art/Gameplay/Garden/M_AncientRim.M_AncientRim"):I==1?
                TEXT("/Game/Art/Gameplay/Garden/M_MythicRim.M_MythicRim"):
                TEXT("/Game/Art/Gameplay/Garden/M_EpicRim.M_EpicRim"));
            if(!Mat)continue;
            Batch=NewObject<UInstancedStaticMeshComponent>(this);
            Batch->SetStaticMesh(PlantShade->GetStaticMesh());
            Batch->SetMaterial(0,Mat);
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Batch->SetCanEverAffectNavigation(false);
            Batch->SetCastShadow(false);
            Batch->RegisterComponent();
        }
        if(!Batch)continue;
        Batch->ClearInstances();
        if(!Halo[I].IsEmpty())Batch->AddInstances(Halo[I],false,true,false);
    }
}

static void SetSoilPlot(AActor* Owner,const TCHAR* Name)
{
    const FName Tag(TEXT("SoilPlot"));
    auto* Plot=Owner->FindComponentByTag<UStaticMeshComponent>(Tag);
    if(!Name)
    {
        if(Plot)Plot->SetVisibility(false);
        return;
    }
    if(!Plot)
    {
        Plot=NewObject<UStaticMeshComponent>(Owner);
        Plot->ComponentTags.Add(Tag);
        Plot->SetupAttachment(Owner->GetRootComponent());
        Plot->SetAbsolute(false,true,true);
        Plot->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Plot->SetCastShadow(false);
    }
    const auto Path=FString::Printf(TEXT("/Game/Art/Gameplay/Garden/SM_%s.SM_%s"),Name,Name);
    Plot->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
    Plot->SetVisibility(true);
    // The inlaid grade stones sit along the camera-facing edge.
    Plot->SetRelativeRotation(FRotator(0,90,0));
    const double Scale=SeedSporeBoard::Cell/128.;
    Plot->SetRelativeScale3D(FVector(Scale));
    Plot->SetRelativeLocation(FVector(0,SeedSporeBoard::SoilTop/FMath::Tan(FMath::DegreesToRadians(SeedSporeBoard::CameraDownAngle)),0));
    if(!Plot->IsRegistered())Plot->RegisterComponent();
}

void ASeedSporeDefenseGameMode::MakeRock(ASeedSporeTower* Plant)
{
    auto* Rock=GetWorld()->SpawnActor<AStaticMeshActor>(SeedSporeBoard::Snap(Plant->GetActorLocation()),FRotator::ZeroRotator);
    if(!Rock) return;
    auto* Anchor=Rock->GetStaticMeshComponent();
    Anchor->SetMobility(EComponentMobility::Movable);
    Anchor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // Keep the gameplay anchor on the cell. Height projects toward the previous row,
    // so reserve that space in the mesh depth and center its projected bounds.
    auto* Mesh=NewObject<UStaticMeshComponent>(Rock);
    Mesh->SetupAttachment(Anchor);
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    const auto Site=Rock->GetActorLocation();
    const FIntPoint Patch(FMath::RoundToInt32(Site.X/SeedSporeBoard::Cell),FMath::RoundToInt32(Site.Y/SeedSporeBoard::Cell));
    const uint32 Pattern=HashCombineFast(GetTypeHash(Patch.X),GetTypeHash(Patch.Y));
    const FString Asset=FString::Printf(TEXT("SM_Boxwood%d"),int(Pattern%5));
    auto* FoliageMesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Art/Gameplay/Garden/%s.%s"),*Asset,*Asset));
    if(!FoliageMesh)FoliageMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Gameplay/Garden/SM_MazeHedge.SM_MazeHedge"));
    Mesh->SetStaticMesh(FoliageMesh);
    Mesh->SetRelativeRotation(FRotator(0,90*((Pattern>>4)%4),0));
    Mesh->RegisterComponent();
    HedgeLeaves.Add(Mesh);
    Rocks.Add(Rock);
    RefreshShadows=true;
    Plant->Destroy();
}

void ASeedSporeDefenseGameMode::RemoveRock(FVector Location)
{
    if(bGameOver) return;
    for(int32 I=0;I<Rocks.Num();++I)
        if(Rocks[I].IsValid() && FVector::Dist2D(Location,Rocks[I]->GetActorLocation())<110)
        {
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->GardenSound(TEXT("Clear"));
            Rocks[I]->Destroy();
            Rocks.RemoveAtSwap(I);
            RefreshShadows=true;
            RefreshPath();
            return;
        }
}

void ASeedSporeDefenseGameMode::Keep(ASeedSporeTower* Choice,bool Combined)
{
    if(!InBuildPhase()||RollsLeft||!Choice||!Draft.Contains(Choice))
    {
        LastActionMessage=TEXT("Build five, then select one of the five to keep.");
        return;
    }
    if(!Choice->IsHybrid() && !Choice->IsSpore())
        if(auto* PC=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController()))
        {
            PC->SeedRewardAt=FPlatformTime::Seconds();
            PC->SeedRewardSite=Choice->GetActorLocation();
            PC->SeedRewardRank=Choice->GrowthTier();
            PC->SeedFused=Combined;
        }
    if(!Combined && !Choice->IsHybrid() && !Choice->IsSpore())
    {
        const auto* Viewer=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController());
        if(Viewer && !Viewer->UsesReducedMotion())
        {
            Choice->RollCueUntil=-1.f;
            Choice->KeepAge=0.f;
        }
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->PlaySeedReward(Choice->GrowthTier(),false);
    }
    const int FirstNew=HedgeLeaves.Num();
    for(auto Other:Draft) if(Other.IsValid() && Other.Get()!=Choice) MakeRock(Other.Get());
    Draft.Reset();
    RefreshPath();
    if(HedgeLeaves.Num()>FirstNew)
    {
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->GardenSound(TEXT("HedgeRise"));
        const auto* Viewer=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController());
        if(Viewer && !Viewer->UsesReducedMotion())
            for(int J=FirstNew;J<HedgeLeaves.Num();++J)
                if(auto* Mesh=HedgeLeaves[J].Get())
                {
                    HedgeBuds.Add(FHedgeBud{Mesh,Mesh->GetOwner()->GetActorLocation(),Mesh->GetRelativeScale3D(),GetWorld()->GetTimeSeconds()+.042*(J-FirstNew)});
                    Mesh->SetRelativeScale3D(Mesh->GetRelativeScale3D()*.015);
                }
    }
    WaveReady=true;
    if(bSchool || TeachingRoll)CoachPlant=Choice;
    WaitingForGarden=QuickGuide && CurrentWaveNumber==0;
    if(WaitingForGarden)
    {
        CoachPlant=Choice;
        Coach=ECoach::PickPlant;
    }
    LastActionMessage.Reset();
}

void ASeedSporeDefenseGameMode::BeginDefense()
{
    if(!CanBeginDefense())return;
    if(auto* LocalPC=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController()))
        LocalPC->FrameWaveStart();
    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("WavePress"));
    WaveReady=false;
    if(PendingTest!=INDEX_NONE)
    {
        const int Index=PendingTest;
        PendingTest=INDEX_NONE;
        StartTestWave(Index);
        return;
    }
    if(WaitingForGarden)Coach=ECoach::AwaitClear;
    QuickGuide=WaitingForGarden=false;
    StartNextWave();
}

void ASeedSporeDefenseGameMode::FinishCoach()
{
    Coach=ECoach::Off;
    if(ViewedTips==63 && !FParse::Param(FCommandLine::Get(),TEXT("GardenLessonCheck")))
    {
        GConfig->SetBool(TEXT("Garden"),TEXT("QuickGuideComplete"),true,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
}

int32 ASeedSporeDefenseGameMode::DowngradePrice(ASeedSporeTower* Plant) const
{
    static constexpr int32 Costs[]={0,5,10,20,35,50};
    if(!IsValid(Plant) || !InBuildPhase() || WaveReady || RollsLeft || Draft.Num()!=5 ||
        !Draft.Contains(Plant) || Plant->IsHybrid() || Plant->IsSpore() || !DataSubsystem.IsValid())return 0;
    const int Tier=Plant->GrowthTier();
    return Tier>0 && Tier<int(UE_ARRAY_COUNT(Costs)) && DataSubsystem->PreviousSeed(Plant->GetTowerId())?Costs[Tier]:0;
}

bool ASeedSporeDefenseGameMode::DowngradeSeed(ASeedSporeTower* Plant)
{
    const int32 Price=DowngradePrice(Plant);
    if(!Price || Price>Gold)return false;
    const FString Result=*DataSubsystem->PreviousSeed(Plant->GetTowerId());
    if(!InitializeTowerFromRecord(Plant,Result))return false;
    Gold-=Price;
    Keep(Plant);
    return true;
}

bool ASeedSporeDefenseGameMode::CanMerge(ASeedSporeTower* Plant,int32 Count,FString& Output) const
{
    if(!InBuildPhase() || RollsLeft || !Plant || !Draft.Contains(Plant) || !DataSubsystem.IsValid()) return false;
    int32 N=0;
    for(auto Item:Draft) if(Item.IsValid() && Item->GetTowerId()==Plant->GetTowerId()) ++N;
    return N>=Count && DataSubsystem->TryResolveEqualMerge(Plant->GetTowerId(),Count,Output);
}

bool ASeedSporeDefenseGameMode::MatchRecipe(ASeedSporeTower* Plant,int32 Index,TArray<ASeedSporeTower*>& Used,FString& Output,bool PreviewDraft) const
{
    Used.Reset();
    if(bGameOver || !IsValid(Plant) || !DataSubsystem.IsValid()) return false;
    bool bNew=Draft.Contains(Plant);
    if(bNew && RollsLeft && !PreviewDraft) return false;
    const auto* Record=DataSubsystem->GetRecipeRecord(Index);
    TArray<FString> Need, Alt;
    if(!Record || !Record->TryGetStringField(TEXT("id"),Output) ||
        !ReadStringArray(*Record,TEXT("required"),Need) ||
        !ReadOptionalStringArray(*Record,TEXT("plus_one_of"),Alt)) return false;
    // Either ingredient can host a new spore, but both must come from this roll.
    const bool BasicSpore=Record->GetStringField(TEXT("category"))==TEXT("Basic slate");
    if(BasicSpore && (!bNew || !InBuildPhase())) return false;
    if(!Need.RemoveSingle(Plant->GetTowerId()))
    {
        if(!Alt.Contains(Plant->GetTowerId())) return false;
        Alt.Reset();
    }
    Used.Add(Plant);
    // One pool per combination. Newly rolled seeds enter the kept pool only after Keep.
    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
    {
        if(*It==Plant || Draft.Contains(*It)!=bNew) continue;
        if(Need.RemoveSingle(It->GetTowerId())) Used.Add(*It);
        else if(Alt.Contains(It->GetTowerId())) {Alt.Reset();Used.Add(*It);}
        if(Need.IsEmpty() && Alt.IsEmpty()) return true;
    }
    return Need.IsEmpty() && Alt.IsEmpty();
}

TArray<int32> ASeedSporeDefenseGameMode::MatchingRecipes(ASeedSporeTower* Plant) const
{
    TArray<int32> Matches;
    TArray<ASeedSporeTower*> Used;
    FString Output;
    if(IsValid(Plant) && DataSubsystem.IsValid() && !bGameOver)
        for(int32 I=0;I<DataSubsystem->GetRecipeCount();++I)
            if(MatchRecipe(Plant,I,Used,Output)) Matches.Add(I);
    return Matches;
}

bool ASeedSporeDefenseGameMode::Combine(ASeedSporeTower* Choice)
{
    if(!IsValid(Choice) || bGameOver) return false;
    const auto Matches=MatchingRecipes(Choice);
    if(!Matches.IsEmpty() && !Matches.Contains(CurrentRecipeIndex)) CurrentRecipeIndex=Matches[0];
    TArray<ASeedSporeTower*> Used;
    FString Product;
    if(MatchRecipe(Choice,CurrentRecipeIndex,Used,Product))
    {
        if(!InitializeTowerFromRecord(Choice,Product)) return false;
        for(auto* Plant:Used) if(Plant!=Choice)Choice->InheritKills(Plant->GetKills());
        if(auto* LocalPC=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController()))
            LocalPC->CelebrateTower(Choice,true,Used);
        for(auto* Plant:Used) if(Plant!=Choice)
        {
            if(Draft.Contains(Plant)) continue;
            if(Product==TEXT("n003")||Product==TEXT("n00A")||Product==TEXT("n00F")||Product==TEXT("n005")) Plant->Destroy();
            else MakeRock(Plant);
        }
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
        {
            Audio->GardenSound(Draft.Contains(Choice)?TEXT("WildFusion"):TEXT("VineFusion"));
        }
        if(Draft.Contains(Choice)) Keep(Choice,true);
        else RefreshPath();
        return true;
    }
    LastActionMessage=TEXT("No matching plants for that recipe.");
    return false;
}

bool ASeedSporeDefenseGameMode::CanSwap(ASeedSporeTower* Tower) const
{
    if(!Tower || Draft.Contains(Tower) || !InBuildPhase() || !DataSubsystem.IsValid()) return false;
    auto* Record=DataSubsystem->FindTowerRecord(Tower->GetTowerId());
    TArray<FString> Skills;
    return Record && ReadStringArray(*Record,TEXT("abilities"),Skills) && Skills.Contains(TEXT("A05L"));
}

void ASeedSporeDefenseGameMode::Swap(ASeedSporeTower* Tower,FVector Where)
{
    if(!CanSwap(Tower)) return;
    if(Gold<200){ LastActionMessage=TEXT("Swapping costs 200 gold.");return; }
    auto From=Tower->GetActorLocation();
    AActor* Partner=nullptr;
    for(auto Rock:Rocks)
        if(Rock.IsValid() && FVector::Dist2D(Where,Rock->GetActorLocation())<80) Partner=Rock.Get();
    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
        if(*It!=Tower && !Draft.Contains(*It) && FVector::Dist2D(Where,It->GetActorLocation())<80) Partner=*It;
    if(!Partner || FVector::Dist2D(From,Partner->GetActorLocation())>1500)
    { LastActionMessage=TEXT("Choose a hedge or kept plant within 1500 range.");return; }
    FVector To=Partner->GetActorLocation();
    RefreshShadows=true;
    Partner->SetActorLocation(From);
    Tower->SetActorLocation(To);
    TArray<FVector> Path;
    if(!FindPath(Path))
    {
        Tower->SetActorLocation(From);
        Partner->SetActorLocation(To);
        LastActionMessage=TEXT("That swap would seal the maze.");
        return;
    }
    Gold-=200;
    RefreshPath();
    LastActionMessage=TEXT("Positions exchanged.");
}

// The mycelium sits at the surface of the tile. Centre its lower pad
// after projection, leaving the walkable actor anchor exactly on the grid.
void ASeedSporeDefenseGameMode::SeatSpore(ASeedSporeTower* Plant) const
{
    if(!Plant->IsSpore())return;
    const UStaticMesh* Body=Plant->MeshComponent->GetStaticMesh();
    if(!Body)return;
    const auto Bounds=Body->GetBounds();
    const FVector Scale=Plant->RestScale;
    const FVector Center=FRotator(0,90,0).RotateVector(Bounds.Origin*Scale);
    const bool Road=PavedTiles.Contains(SeedSporeBoard::Snap(Plant->GetActorLocation()));
    const double Floor=SeedSporeBoard::Cell*(Road?6.8:1.0)/128.;
    const double Surface=Floor+.32*Plant->CrownHeight();
    const double Forward=Surface/FMath::Tan(FMath::DegreesToRadians(SeedSporeBoard::CameraDownAngle));
    Plant->RestOffset=FVector(0,Forward,Floor+Bounds.BoxExtent.Z*Scale.Z)-Center;
    Plant->MeshComponent->SetRelativeLocation(Plant->RestOffset);
}

bool ASeedSporeDefenseGameMode::MovePlant(ASeedSporeTower* Tower,FVector To,FString& Problem,bool Commit)
{
    To=SeedSporeBoard::Snap(To);
    Problem.Reset();
    auto Fail=[&](const TCHAR* Why){Problem=Why;return false;};
    if(bGameOver || !IsValid(Tower) || Draft.Contains(Tower)) return Fail(TEXT("Choose a kept plant or spore."));
    if(Gold<15) return Fail(TEXT("Moving costs 15 gold."));
    const FIntPoint Tile(FMath::RoundToInt32(To.X/SeedSporeBoard::Cell),FMath::RoundToInt32(To.Y/SeedSporeBoard::Cell));
    if(!GardenBounds.ExpandBy(-85).IsInsideXY(To) || Rim.Contains(Tile))
        return Fail(TEXT("Choose open ground within the ridge."));
    if(NoPlant.Contains(Tile))return Fail(TEXT("Keep the gate, huts and grove clear."));
    if(!FullGrove())for(auto P:MineLocations) if(FVector::Dist2D(P,To)<315) return Fail(TEXT("Keep the nursery clear."));
    const int RockIndex=Rocks.IndexOfByPredicate([&](const auto& R){
        return R.IsValid() && SeedSporeBoard::Snap(R->GetActorLocation())==To;
    });
    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
        if(FVector::Dist2D(It->GetActorLocation(),To)<100) return Fail(TEXT("This tile is occupied."));
    if(!Tower->IsSpore())
    {
        TArray<FVector> Path;
        if(!FindPath(Path,&To,nullptr,Tower)) return Fail(TEXT("This move would seal the maze."));
        for(TActorIterator<ASeedSporeCreep> It(GetWorld());It;++It)
        {
            if(It->IsFlying() || !It->IsAlive() || !It->Route.IsValidIndex(It->NextWaypoint)) continue;
            const auto Closest=FMath::ClosestPointOnSegment(To,It->GetActorLocation(),It->Route[It->NextWaypoint]);
            if(FVector::Dist2D(Closest,To)<105 || !FindPath(Path,&To,*It,Tower))
                return Fail(TEXT("Wait for the enemies to pass."));
        }
    }
    if(Commit)
    {
        const FVector OldSite=Tower->GetActorLocation();
        if(!Tower->SetActorLocation(To)) return Fail(TEXT("Unable to move here."));
        RefreshShadows=true;
        if(RockIndex!=INDEX_NONE)
        {
            Rocks[RockIndex]->Destroy();
            Rocks.RemoveAtSwap(RockIndex);
        }
        Gold-=15;
        RefreshPath();
        SeatSpore(Tower);
        Tower->TransplantFrom=OldSite;
        Tower->TransplantAt=GetWorld()->GetTimeSeconds();
        Tower->LandingDue=true;
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->GardenSound(TEXT("VineLift"));
    }
    return true;
}

void ASeedSporeDefenseGameMode::BuyLife()
{
    if(bGameOver) return;
    if(Gold<10 || Lives>=50)return;
    Gold-=10;
    ++Lives;
    HeartDelta=1;HeartChangedAt=GetWorld()->GetTimeSeconds();
    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GroveCue(TEXT("GroveReturn"),.78f);
    LastActionMessage.Reset();
}

// Only Mythic seeds can be boosted. Stepping spores are recipe products.
static const TCHAR* const BoostSeeds[]={TEXT("h00V"),TEXT("h03V"),TEXT("h00Y"),TEXT("h00U"),
    TEXT("h00X"),TEXT("h00T"),TEXT("h00W"),TEXT("e004")};
FString ASeedSporeDefenseGameMode::ChanceTarget() const
{
    return BoostSeeds[FMath::Clamp(ChanceIndex,0,int(UE_ARRAY_COUNT(BoostSeeds))-1)];
}

void ASeedSporeDefenseGameMode::CycleChance(int32 Direction)
{
    constexpr int N=UE_ARRAY_COUNT(BoostSeeds);
    ChanceIndex=(ChanceIndex+Direction%N+N)%N;
}

void ASeedSporeDefenseGameMode::ArmChance()
{
    if(!InBuildPhase() || WaveReady || bUsedExtraChance || RollsLeft!=5 || QualityLevel!=8 || Gold<ChancePrice())
    {
        LastActionMessage=TEXT("Buy before planting at rarity 8. One choice per wave.");
        return;
    }
    Gold-=ChancePrice();
    bUsedExtraChance=true;
    Armed=ChanceTarget();
    LastActionMessage=FString(TEXT("Extra chance active for "))+GetTowerDisplayName(Armed);
}

bool ASeedSporeDefenseGameMode::CanPlaceTower(const FString& TowerId, const FVector& Location, FString& Reason,TConstArrayView<FVector> Planned) const
{
    if (!InBuildPhase())
    {
        Reason = TEXT("Wait until planting starts.");
        return false;
    }
    if(RollsLeft<=0){Reason=TEXT("Select a seed to keep.");return false;}
    if (!GardenBounds.ExpandBy(-85).IsInsideXY(Location))
    {
        Reason = TEXT("Outside the garden.");
        return false;
    }
    const auto Snapped=SeedSporeBoard::Snap(Location);
    const FIntPoint Tile(FMath::RoundToInt32(Snapped.X/SeedSporeBoard::Cell),FMath::RoundToInt32(Snapped.Y/SeedSporeBoard::Cell));
    if(NoPlant.Contains(Tile)){Reason=TEXT("Keep the gate, huts and grove clear.");return false;}
    if(Rim.Contains(Tile)) {Reason=TEXT("Build inside the garden edge.");return false;}
    if(!FullGrove())for (const FVector& Mine : MineLocations)
    {
        if (FVector::DistSquared2D(Location, Mine) < FMath::Square(315.0))
        {
            Reason = TEXT("Keep the nursery clear.");
            return false;
        }
    }
    for(auto R:Rocks) if(R.IsValid() && FVector::Dist2D(Location,R->GetActorLocation())<100)
    {Reason=TEXT("Select the hedge, then Remove.");return false;}
    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
        if(FVector::Dist2D(Location,It->GetActorLocation())<100){Reason=TEXT("Occupied");return false;}
    TArray<FVector> Path;
    if(Planned.Contains(Snapped)){Reason=TEXT("Already marked.");return false;}
    if(!FindPath(Path,&Location,nullptr,nullptr,Planned)){Reason=TEXT("Keep a path through every hut.");return false;}
    Reason.Reset();
    return true;
}

float ASeedSporeDefenseGameMode::GetTowerRange(const FString& TowerId) const
{
    const USeedSporeDataSubsystem* Data = DataSubsystem.Get();
    const FJsonObject* Record = Data ? Data->FindTowerRecord(TowerId) : nullptr;
    const FJsonObject* Raw = Data ? Data->FindTowerRawOverride(TowerId) : nullptr;
    float Range = 0.0f;
    if ((Record && ReadNumber(*Record, TEXT("range"), Range)) ||
        (Raw && ReadNumber(*Raw, TEXT("ua1r"), Range)) ||
        (Raw && ReadNumber(*Raw, TEXT("uacq"), Range)))
    {
        return Range;
    }
    // The map omits inherited Warcraft tower defaults.
    return 800.0f;
}

bool ASeedSporeDefenseGameMode::TryPlaceTower(const FString&, const FVector& Position)
{
    FString TowerId;
    const FVector Location = SeedSporeBoard::Snap(Position);
    if (!CanPlaceTower(TowerId, Location, LastActionMessage))
    {
        return false;
    }

    bool bBonusHit = false;
    if(!RollTowerId(TowerId,bBonusHit)) return false;
    ASeedSporeTower* Tower = GetWorld()->SpawnActor<ASeedSporeTower>(Location, FRotator::ZeroRotator);
    if (Tower == nullptr)
    {
        UE_LOG(LogTemp, Warning, TEXT("Could not place tower %s."), *TowerId);
        LastActionMessage = TEXT("Planting failed.");
        return false;
    }
    if (!InitializeTowerFromRecord(Tower, TowerId))
    {
        Tower->Destroy();
        return false;
    }

    Draft.Add(Tower);
    --RollsLeft;
    if(RollsLeft==0 || bBonusHit) Armed.Reset();
    RefreshPath();
    if (USeedSporeAudioSubsystem* Audio = GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
    {
        if (Tower->IsSpore())
        {
            Audio->PlayBuildSpore();
        }
        else
        {
            Audio->PlayBuildSeed();
        }
    }
    LastActionMessage = FString::Printf(TEXT("Built %s."), *GetTowerDisplayName(TowerId));
    return true;
}

bool ASeedSporeDefenseGameMode::ReadWeapon(const FString& TowerId,FWeapon& Out) const
{
    const auto* Data=DataSubsystem.Get();
    if(!Data) return false;
    const auto* TowerData=Data->FindTowerRecord(TowerId);
    const auto* RawTowerData=Data->FindTowerRawOverride(TowerId);
    if(!TowerData) return false;
    float Damage = 0.0f;
    float DamageDice = 0.0f;
    float DamageSides = 0.0f;
    float Cooldown = 1.0f;
    const float Range = GetTowerRange(TowerId);
    if (!ReadNumberOrDefault(*TowerData, RawTowerData, TEXT("base_damage"), TEXT("ua1b"), 0.0f, Damage) ||
        !ReadNumberOrDefault(*TowerData, RawTowerData, TEXT("dice"), TEXT("ua1d"), 0.0f, DamageDice) ||
        !ReadNumberOrDefault(*TowerData, RawTowerData, TEXT("sides"), TEXT("ua1s"), 0.0f, DamageSides) ||
        !ReadNumberOrDefault(*TowerData, RawTowerData, TEXT("cooldown"), TEXT("ua1c"), 1.0f, Cooldown))
    {
        return false;
    }

    // Deliberate balance override. The v7.9 Chipped Ruby record says 0.1s.
    // Keep the imported object data unchanged for map comparisons.
    if (TowerId == TEXT("h005")) Cooldown = 1.0f;

    double AttackEnabled = 1.0;
    const bool bAttackEnabledWasSet = TowerData->TryGetNumberField(TEXT("attack_enabled"), AttackEnabled) ||
        (RawTowerData != nullptr && RawTowerData->TryGetNumberField(TEXT("uaen"), AttackEnabled));
    const bool bAttackEnabled = !bAttackEnabledWasSet || AttackEnabled != 0.0;
    double SourceDice = 0.0;
    const bool bHasDamageDice = TowerData->TryGetNumberField(TEXT("dice"), SourceDice) ||
        (RawTowerData != nullptr && RawTowerData->TryGetNumberField(TEXT("ua1d"), SourceDice));
    if (!bHasDamageDice && DamageSides > 0.0f)
    {
        DamageDice = 1.0f;
    }

    FString AttackType;
    if (!TowerData->TryGetStringField(TEXT("attack_type"), AttackType) || AttackType.IsEmpty())
    {
        if (RawTowerData == nullptr || !RawTowerData->TryGetStringField(TEXT("ua1t"), AttackType) || AttackType.IsEmpty())
        {
            FString Family;
            TowerData->TryGetStringField(TEXT("family"), Family);
            AttackType = Family == TEXT("Amethyst") ? TEXT("pierce") : TEXT("normal");
        }
    }
    FString TargetFilter;
    if (!TowerData->TryGetStringField(TEXT("targets"), TargetFilter) || TargetFilter.IsEmpty())
    {
        if (RawTowerData != nullptr)
        {
            RawTowerData->TryGetStringField(TEXT("ua1g"), TargetFilter);
        }
    }

    Out={Damage,DamageDice,DamageSides,FMath::Max(.05f,Cooldown),Range,AttackType,TargetFilter,bAttackEnabled};
    if(RawTowerData && (AttackEnabled==2 || AttackEnabled==3))
    {
        double Value=0;
        if(RawTowerData->TryGetNumberField(TEXT("ua2r"),Value)) Out.Range=Value;
        if(AttackEnabled==3) Out.Targets=TEXT("ground,air");
        else
        {
            if(RawTowerData->TryGetNumberField(TEXT("ua2c"),Value)) Out.Interval=Value;
            if(RawTowerData->TryGetNumberField(TEXT("ua2b"),Value)) Out.Base=Value;
            if(RawTowerData->TryGetNumberField(TEXT("ua2d"),Value)) Out.Dice=Value;
            if(RawTowerData->TryGetNumberField(TEXT("ua2s"),Value)) Out.Sides=Value;
            RawTowerData->TryGetStringField(TEXT("ua2t"),Out.Type);
            RawTowerData->TryGetStringField(TEXT("ua2g"),Out.Targets);
        }
    }
    return true;
}

bool ASeedSporeDefenseGameMode::InitializeTowerFromRecord(ASeedSporeTower* Tower, const FString& TowerId)
{
    USeedSporeDataSubsystem* Data = DataSubsystem.Get();
    const FJsonObject* TowerData = Data != nullptr ? Data->FindTowerRecord(TowerId) : nullptr;
    if (Tower == nullptr || TowerData == nullptr || Data == nullptr)
    {
        LastActionMessage = FString::Printf(TEXT("Plant source data is missing for %s."), *TowerId);
        return false;
    }

    FWeapon Weapon;
    if(!ReadWeapon(TowerId,Weapon)) return false;
    FString DisplayName;
    if (!Data->TryGetTowerDisplayName(TowerId, DisplayName))
    {
        LastActionMessage = FString::Printf(TEXT("Botanical display data is missing for plant %s."), *TowerId);
        return false;
    }
    FString ScientificName;
    Data->TryGetTowerScientificName(TowerId, ScientificName);
    FString MeshAssetName;
    if (!Data->TryGetTowerMeshAssetName(TowerId, MeshAssetName))
    {
        LastActionMessage = FString::Printf(TEXT("Botanical mesh data is missing for plant %s."), *TowerId);
        return false;
    }

    Tower->InitializeTower(
        TowerId,
        DisplayName,
        ScientificName,
        MeshAssetName,
        Weapon.Base,
        FMath::Max(0, FMath::FloorToInt(Weapon.Dice)),
        FMath::Max(0, FMath::FloorToInt(Weapon.Sides)),
        Weapon.Enabled,
        Weapon.Interval,
        Weapon.Range,
        Weapon.Type,
        Weapon.Targets);
    Tower->ConfigureAbilities(*Data, *TowerData);
    const TCHAR* Bed=Tower->BurnPerSecond>0 || Tower->Splash>0?TEXT("BedClay"):
        Tower->SlowFactor<1.f?TEXT("BedLily"):TEXT("BedRoot");
    static const TCHAR* const SeedBeds[]={TEXT("BedSoil"),TEXT("BedSoil1"),TEXT("BedSoil2"),TEXT("BedSoil3"),TEXT("BedSoil4"),TEXT("BedSoil5")};
    if(Tower->bLessonPreview){SeatSpore(Tower);return true;}
    RefreshShadows=true;
    SeatSpore(Tower);
    SetSoilPlot(Tower,Tower->IsSpore()?nullptr:Tower->IsHybrid()?Bed:SeedBeds[FMath::Clamp(Tower->GrowthTier(),0,5)]);
    if(Tower->RingStones)Tower->RingStones->ClearInstances();
    if(!Tower->IsSpore() && !Tower->IsHybrid())
    {
        if(!Tower->RingStones)
        {
            auto* Stones=NewObject<UInstancedStaticMeshComponent>(Tower);
            Stones->SetupAttachment(Tower->FindComponentByTag<UStaticMeshComponent>(TEXT("SoilPlot")));
            Stones->SetCanEverAffectNavigation(false);
            Stones->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Stones->SetCastShadow(false);
            Stones->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Gameplay/Garden/SM_RingStone.SM_RingStone")));
            Stones->RegisterComponent();
            Tower->RingStones=Stones;
        }
        Tower->PoseRingStones(0.,true);
    }
    return true;
}

FString ASeedSporeDefenseGameMode::GetTowerDisplayName(const FString& TowerId) const
{
    FString DisplayName;
    if (const USeedSporeDataSubsystem* Data = DataSubsystem.Get())
    {
        Data->TryGetTowerDisplayName(TowerId, DisplayName);
    }
    return DisplayName.IsEmpty() ? TowerId : DisplayName;
}

FString ASeedSporeDefenseGameMode::GetCurrentRecipeLabel() const
{
    const USeedSporeDataSubsystem* Data = DataSubsystem.Get();
    const FJsonObject* Recipe = Data != nullptr ? Data->GetRecipeRecord(CurrentRecipeIndex) : nullptr;
    FString OutputId;
    if (Recipe == nullptr || !Recipe->TryGetStringField(TEXT("id"), OutputId))
    {
        return TEXT("No recipe selected");
    }
    return GetTowerDisplayName(OutputId);
}

FString ASeedSporeDefenseGameMode::GetCurrentRecipeIngredients() const
{
    const USeedSporeDataSubsystem* Data = DataSubsystem.Get();
    const FJsonObject* Recipe = Data != nullptr ? Data->GetRecipeRecord(CurrentRecipeIndex) : nullptr;
    TArray<FString> Required;
    TArray<FString> Alternatives;
    if (Recipe == nullptr ||
        !ReadStringArray(*Recipe, TEXT("required"), Required) ||
        !ReadOptionalStringArray(*Recipe, TEXT("plus_one_of"), Alternatives))
    {
        return TEXT("");
    }

    for (FString& TowerId : Required)
    {
        TowerId = GetTowerDisplayName(TowerId);
    }

    FString Summary = FString::Join(Required, TEXT(" + "));
    if (!Alternatives.IsEmpty())
    {
        for (FString& TowerId : Alternatives)
        {
            TowerId = GetTowerDisplayName(TowerId);
        }
        Summary += FString::Printf(TEXT(" + one of (%s)"), *FString::Join(Alternatives, TEXT(" or ")));
    }
    return Summary;
}

int32 ASeedSporeDefenseGameMode::GetQualityUpgradeCost() const
{
    const USeedSporeDataSubsystem* Data = DataSubsystem.Get();
    const FJsonObject* NextLevel = Data ? Data->GetQualityLevelRecord(QualityLevel + 1) : nullptr;
    double Price = 0.0;
    return NextLevel && NextLevel->TryGetNumberField(TEXT("gold_to_reach"), Price)
        ? FMath::Max(0, FMath::FloorToInt(Price)) : 0;
}

int32 ASeedSporeDefenseGameMode::GetExtraChanceUpgradeCost() const
{
    int32 GoldCost = 0;
    const USeedSporeDataSubsystem* Data = DataSubsystem.Get();
    return Data && ExtraChanceLevel + 1 < Data->GetExtraChanceLevelCount() &&
        Data->TryGetExtraChanceUpgradeCost(GoldCost) ? GoldCost : 0;
}

TArray<FString> ASeedSporeDefenseGameMode::GetUpgradeTargets(const FString& TowerId) const
{
    TArray<FString> Targets;
    const USeedSporeDataSubsystem* Data = DataSubsystem.Get();
    if (Data == nullptr)
    {
        return Targets;
    }

    for (int32 Index = 0; Index < Data->GetUpgradeLinkCount(); ++Index)
    {
        const FJsonObject* Link = Data->GetUpgradeLinkRecord(Index);
        FString SourceId;
        FString TargetId;
        if (Link != nullptr &&
            Link->TryGetStringField(TEXT("source"), SourceId) &&
            Link->TryGetStringField(TEXT("target"), TargetId) &&
            SourceId == TowerId)
        {
            Targets.Add(TargetId);
        }
    }
    return Targets;
}

int32 ASeedSporeDefenseGameMode::GetUpgradeCost(const FString& TowerId, const FString& TargetId) const
{
    const USeedSporeDataSubsystem* Data = DataSubsystem.Get();
    if (Data == nullptr)
    {
        return 0;
    }

    for (int32 Index = 0; Index < Data->GetUpgradeLinkCount(); ++Index)
    {
        const FJsonObject* Link = Data->GetUpgradeLinkRecord(Index);
        FString SourceId;
        FString LinkTargetId;
        double Cost = 0.0;
        if (Link != nullptr &&
            Link->TryGetStringField(TEXT("source"), SourceId) &&
            Link->TryGetStringField(TEXT("target"), LinkTargetId) &&
            Link->TryGetNumberField(TEXT("gold"), Cost) &&
            SourceId == TowerId && LinkTargetId == TargetId)
        {
            return FMath::Max(0, FMath::FloorToInt(Cost));
        }
    }
    return 0;
}

int ASeedSporeDefenseGameMode::GradePercent(int Level,int Grade) const
{
    if(Grade==5)return Level==8?1:0;
    if(Grade==4 && Level==8)return 9;
    const auto* Row=DataSubsystem.IsValid()?DataSubsystem->GetQualityLevelRecord(Level):nullptr;
    return Row && SeedSporeGrades::Keys.IsValidIndex(Grade)?int(Row->GetObjectField(TEXT("percent"))->GetNumberField(SeedSporeGrades::Keys[Grade])):0;
}

bool ASeedSporeDefenseGameMode::RollTowerId(FString& OutTowerId, bool& bBonusHit, int32 ForcedRoll, int32 PromotionRoll)
{
    bBonusHit = false;
    if(bSchool || TeachingRoll)
    {
        // After the first shop purchase, show both Common and Uncommon seeds.
        // Snap Pea uses only wave three. Wave five teaches a same-grade pair.
        static const TCHAR* const Lessons[][5]={
            {TEXT("h005"),TEXT("h002"),TEXT("h000"),TEXT("h001"),TEXT("h003")},
            {TEXT("h00A"),TEXT("e000"),TEXT("h004"),TEXT("h00B"),TEXT("h002")},
            {TEXT("h008"),TEXT("h03T"),TEXT("h005"),TEXT("h003"),TEXT("h002")},
            {TEXT("h000"),TEXT("h005"),TEXT("e001"),TEXT("h03S"),TEXT("h002")},
            {TEXT("h005"),TEXT("h00A"),TEXT("h005"),TEXT("h000"),TEXT("h002")},
            {TEXT("h00H"),TEXT("h002"),TEXT("h000"),TEXT("h003"),TEXT("h009")}
        };
        if(CurrentWaveNumber<0 || CurrentWaveNumber>=UE_ARRAY_COUNT(Lessons) || RollsLeft<1 || RollsLeft>5)return false;
        OutTowerId=Lessons[CurrentWaveNumber][5-RollsLeft];
        return true;
    }
    const USeedSporeDataSubsystem* Data = DataSubsystem.Get();
    const FJsonObject* QualityRecord = Data != nullptr ? Data->GetQualityLevelRecord(QualityLevel) : nullptr;
    TArray<FString> Outcomes;
    if (QualityRecord == nullptr ||
        !ReadStringArray(*QualityRecord, TEXT("ordinary_outcomes_1_to_80"), Outcomes) ||
        Outcomes.Num() != 80)
    {
        return false;
    }

#if !UE_BUILD_SHIPPING
    // Reproducible scenes for the standalone garden check.
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenCheck")) && RollsLeft>=1 && RollsLeft<=5)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenEffects")) && RollsLeft==5 && CurrentWaveNumber<3)
        {
            static const TCHAR* FxSeeds[]={TEXT("h016"),TEXT("h009"),TEXT("h00M")};
            OutTowerId=FxSeeds[CurrentWaveNumber];
            return true;
        }
        // Fixed draws for the visual review only. Exercise every rarity and late cards.
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenReview")) && CurrentWaveNumber>=2 && CurrentWaveNumber<10)
        {
            static const TCHAR* ReviewSeeds[]={TEXT("h03R"),TEXT("e002"),TEXT("h00R"),TEXT("h00Q"),TEXT("h00U"),TEXT("h03W"),TEXT("h02Y"),TEXT("h031")};
            if(RollsLeft==5 || (CurrentWaveNumber==4 && RollsLeft==3))
            {
                OutTowerId=ReviewSeeds[CurrentWaveNumber-2];
                return true;
            }
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenRun")) && CurrentWaveNumber<8)
        {
            static const TCHAR* Draws[8][5]={
                {TEXT("h000"),TEXT("e000"),TEXT("h001"),TEXT("h002"),TEXT("h005")},
                {TEXT("h003"),TEXT("h002"),TEXT("h03T"),TEXT("h001"),TEXT("e000")},
                {TEXT("h005"),TEXT("h004"),TEXT("h002"),TEXT("h03T"),TEXT("e000")},
                {TEXT("e000"),TEXT("h004"),TEXT("e000"),TEXT("h002"),TEXT("h003")},
                {TEXT("h03T"),TEXT("h001"),TEXT("h03T"),TEXT("h000"),TEXT("h005")},
                {TEXT("h001"),TEXT("h005"),TEXT("h001"),TEXT("h000"),TEXT("h003")},
                {TEXT("h005"),TEXT("h003"),TEXT("h004"),TEXT("h002"),TEXT("h03T")},
                {TEXT("h004"),TEXT("h005"),TEXT("h004"),TEXT("e000"),TEXT("h002")}};
            OutTowerId=Draws[CurrentWaveNumber][5-RollsLeft];
            if(CurrentWaveNumber==0 && RollsLeft==1 && FParse::Param(FCommandLine::Get(),TEXT("GardenMoveCheck")))OutTowerId=Draws[0][0];
            return true;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenMovie")))
        {
            const TCHAR* Draws[]={TEXT("h005"),TEXT("h000"),TEXT("h001"),TEXT("e000"),TEXT("h002"),
                TEXT("h005"),TEXT("h001"),TEXT("h005"),TEXT("e000"),TEXT("h002"),
                TEXT("h002"),TEXT("h004"),TEXT("h002"),TEXT("h03T"),TEXT("h003")};
            OutTowerId=Draws[FMath::Clamp(CurrentWaveNumber,0,2)*5+5-RollsLeft];
            return true;
        }
        static const TCHAR* Pair[]={TEXT("h005"),TEXT("h001"),TEXT("h005"),TEXT("e000"),TEXT("h002")};
        static const TCHAR* Special[]={TEXT("h005"),TEXT("h000"),TEXT("h001"),TEXT("e000"),TEXT("h002")};
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenPair"))){OutTowerId=Pair[5-RollsLeft];return true;}
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenRecipe"))){OutTowerId=Special[5-RollsLeft];return true;}
    }
#endif
    const bool Opening = CurrentWaveNumber == 0 && ModeName == TEXT("Classic");
    int32 Last = Outcomes.Num();
    if (!Opening && !Armed.IsEmpty())
    {
        const auto* Odds = Data->GetExtraChanceRecord(ExtraChanceLevel);
        if (!Odds) return false;
        Last = int32(Odds->GetNumberField(TEXT("roll_count")));
        if (Last != Outcomes.Num() + int32(Odds->GetNumberField(TEXT("eligible_outcomes")))) return false;
    }
    const int32 First = Opening ? 11 : 1;
    const int32 Roll = ForcedRoll ? ForcedRoll : FMath::RandRange(First, Last);
    if (Roll < First || Roll > Last) return false;
    // Only a bonus slot consumes the paid chance. A natural copy can still roll.
    bBonusHit = Roll > Outcomes.Num();
    OutTowerId = bBonusHit ? Armed : Outcomes[Roll - 1];
    // Eight natural Mythic slots. Promote 1% of all rolls, preserving boost
    // odds even when 3 to 8 paid slots have been added to the bag.
    if(QualityLevel==8 && !Opening && !bBonusHit &&
        Data->FindTowerRecord(OutTowerId)->GetStringField(TEXT("grade"))==TEXT("Perfect"))
    {
        const int Ticket=ForcedRoll?PromotionRoll:FMath::RandHelper(800);
        FString Ancient;
        if(Ticket<Last && Data->TryResolveEqualMerge(OutTowerId,2,Ancient))OutTowerId=Ancient;
    }
    return true;
}

bool ASeedSporeDefenseGameMode::UpgradeGemQuality()
{
    if (bGameOver) return false;
    const int32 Cost = GetQualityUpgradeCost();
    if (Cost <= 0)
    {
        LastActionMessage = TEXT("Your garden is at level 8.");
        return false;
    }
    if (Gold < Cost)
    {
        LastActionMessage = FString::Printf(TEXT("Upgrading your garden costs %d gold."), Cost);
        return false;
    }

    Gold -= Cost;
    ++QualityLevel;
    LastActionMessage.Reset();
    return true;
}

bool ASeedSporeDefenseGameMode::UpgradeExtraChance()
{
    if (bGameOver) return false;
    const USeedSporeDataSubsystem* Data = DataSubsystem.Get();
    const int32 Cost = GetExtraChanceUpgradeCost();
    if (Data == nullptr || ExtraChanceLevel + 1 >= Data->GetExtraChanceLevelCount() || Cost <= 0)
    {
        LastActionMessage = TEXT("Extra chance is already at its maximum.");
        return false;
    }
    if (Gold < Cost)
    {
        LastActionMessage = FString::Printf(TEXT("Increase Extra Chance costs %d gold."), Cost);
        return false;
    }

    Gold -= Cost;
    ++ExtraChanceLevel;
    LastActionMessage = FString::Printf(TEXT("Extra chance improved to level %d."), ExtraChanceLevel);
    return true;
}

bool ASeedSporeDefenseGameMode::TryMergePlacedTowers(ASeedSporeTower* SelectedTower, int32 TowerCount)
{
    if (bGameOver) return false;
    USeedSporeDataSubsystem* Data = DataSubsystem.Get();
    FString TargetId;
    if (bGameOver || SelectedTower == nullptr ||
        (TowerCount != 2 && TowerCount != 4) ||
        Data == nullptr ||
        !Data->TryResolveEqualMerge(SelectedTower->GetTowerId(), TowerCount, TargetId))
    {
        LastActionMessage = TEXT("That seed has no matching merge rule.");
        return false;
    }

    if(RollsLeft || !Draft.Contains(SelectedTower)) return false;
    const FString SourceId=SelectedTower->GetTowerId();
    TArray<ASeedSporeTower*> Candidates;
    for(auto Plant:Draft) if(Plant.IsValid() && Plant->GetTowerId()==SourceId) Candidates.Add(Plant.Get());
    if (Candidates.Num() < TowerCount || !InitializeTowerFromRecord(SelectedTower, TargetId))
    {
        if (Candidates.Num() < TowerCount)
        {
            LastActionMessage = FString::Printf(
                TEXT("Need %d matching %s plants to merge."),
                TowerCount,
                *GetTowerDisplayName(SourceId));
        }
        return false;
    }

    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->PlaySeedReward(SelectedTower->GrowthTier(),true);
    Keep(SelectedTower,true);
    return true;
}

bool ASeedSporeDefenseGameMode::TryUpgradePlacedTower(ASeedSporeTower* SelectedTower, int32 ChoiceIndex)
{
    if(Draft.Contains(SelectedTower)) return false;
    if (bGameOver || !IsValid(SelectedTower))
    {
        LastActionMessage = TEXT("Select a placed plant to upgrade.");
        return false;
    }

    const FString SourceId = SelectedTower->GetTowerId();
    const TArray<FString> Targets = GetUpgradeTargets(SourceId);
    if (Targets.IsEmpty())
    {
        LastActionMessage = FString::Printf(TEXT("%s has no upgrade link."), *GetTowerDisplayName(SourceId));
        return false;
    }

    if (!Targets.IsValidIndex(ChoiceIndex))
    {
        LastActionMessage = TEXT("No upgrade on this branch.");
        return false;
    }
    const FString TargetId = Targets[ChoiceIndex];
    const int32 Cost = GetUpgradeCost(SourceId, TargetId);
    if (Gold < Cost)
    {
        LastActionMessage = FString::Printf(TEXT("Upgrade costs %d gold."), Cost);
        return false;
    }
    const bool WasSpore=SelectedTower->IsSpore();
    if (!InitializeTowerFromRecord(SelectedTower, TargetId))
    {
        return false;
    }

    Gold -= Cost;
    if(WasSpore!=SelectedTower->IsSpore())RefreshPath();
    if(auto* LocalPC=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController()))
        LocalPC->CelebrateTower(SelectedTower,false,{});
    // The watering sequence times its own impact to the moment the bud opens.
    if(auto* PC=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController()); !PC || !PC->Fusing())
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->GardenSound(TEXT("BudBreak"));
    LastActionMessage.Reset();
    return true;
}

void ASeedSporeDefenseGameMode::CycleMode()
{
    if (!InBuildPhase() || CurrentWaveNumber != 0 || RollsLeft!=5 || WaveReady)
    {
        LastActionMessage = TEXT("Choose Classic or Race before planting.");
        return;
    }
    ModeName = ModeName == TEXT("Classic") ? TEXT("Race") : TEXT("Classic");
    if(ActiveRoutePlayer==1)SelectRoute(1);
    FinalWave = DataSubsystem.IsValid() ? DataSubsystem->GetFinalWaveForMode(ModeName) : 0;
    LastActionMessage = FString::Printf(TEXT("%s selected. Place five seeds."), *ModeName);
}

void ASeedSporeDefenseGameMode::RestartGrove()
{
    if (bGameOver && DataSubsystem.IsValid() && !ActiveRoute.IsEmpty() && FinalWave > 0)
    {
        ResetRun();
    }
}

void ASeedSporeDefenseGameMode::ClearBeds()
{
    for (TActorIterator<ASeedSporeTower> It(GetWorld()); It; ++It)
    {
        It->Destroy();
    }
    for (TActorIterator<ASeedSporeCreep> It(GetWorld()); It; ++It)
    {
        It->Destroy();
    }
    RefreshShadows=true;
    Draft.Reset();
    for(auto R:Rocks) if(R.IsValid()) R->Destroy();
    Rocks.Reset();
    HedgeLeaves.Reset();
    HedgeBuds.Reset();
    Brushed.Reset();PreviousBoots=FVector::ZeroVector;
}

#include "SeedSporeExhibition.inl"

void ASeedSporeDefenseGameMode::ResetRun()
{
    RefreshShadows=true;
    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->SetBossMusic(false);
    WaveReady=WaitingForGarden=false;
    PendingTest=INDEX_NONE;
    ViewedTips=0;
    Coach=ECoach::Off;CoachPlant.Reset();CoachHedge.Reset();
    ChanceIndex=0;
    ClearBeds();
    RefreshPath();
    Gold = 10;
    IntroLeft=BankLeft=0;BankedDamage=0;EnteringBoss.Reset();
    RoundDamage = 0;
    GoldEarnedTotal = 0;
    RunDamage=0;BugsDefeated=ClearedWaves=0;
    Lives = 25;
    AnimalCount=-1;HeartChangedAt=-10.f;NextCall=0;
    CurrentRecipeIndex = DataSubsystem->GetRecipeCount() ? 0 : INDEX_NONE;

    CurrentUnitData.Reset();
    QualityLevel = 0;
    ExtraChanceLevel = 0;
    CurrentWaveIndex = INDEX_NONE;
    CurrentWaveNumber = 0;
    CurrentTestIndex = INDEX_NONE;
    CreepsToSpawn = 0;
    ActiveCreeps = 0;
    bIntermission = false;
    bTestWave = false;
    bGameOver = false;
    bWon = false;
    ReturningBossHP=0;
    CombatSpeed=bGardenRace?4:1;
    PrepareRound();
    LastActionMessage = TEXT("Select Plant, then choose five tiles.");
}

void ASeedSporeDefenseGameMode::PrepareRound()
{
    if(bSchool && CurrentWaveNumber==5)Gold=FMath::Max(Gold,GetQualityUpgradeCost()+15);
    CombatRemainder=0;
    bIntermission = true;
    if(Coach==ECoach::AwaitClear)Coach=ECoach::Speed;
    bTestWave = false;
    RollsLeft = 5;
    bUsedExtraChance = false;
    Armed.Reset();
    LastActionMessage = FString::Printf(TEXT("Wave %d cleared. Place five new seeds."), CurrentWaveNumber);
}

void ASeedSporeDefenseGameMode::CycleDifficulty()
{
    if (!InBuildPhase())
    {
        LastActionMessage = TEXT("Change difficulty between waves.");
        return;
    }
    static const TArray<FString> Difficulties = {
        TEXT("Easy"), TEXT("Normal"), TEXT("Hard"), TEXT("Extreme")
    };
    const int32 CurrentIndex = Difficulties.IndexOfByKey(DifficultyName);
    DifficultyName = Difficulties[(CurrentIndex + 1 + Difficulties.Num()) % Difficulties.Num()];
    LastActionMessage = FString::Printf(TEXT("Difficulty set to %s."), *DifficultyName);
}

void ASeedSporeDefenseGameMode::CycleRoute()
{
    if(CurrentWaveNumber || RollsLeft!=5) return;
    if (!InBuildPhase())
    {
        LastActionMessage = TEXT("Choose your route between waves.");
        return;
    }
    if (RoutesByPlayer.IsEmpty())
    {
        return;
    }

    int32 NextPlayer = ActiveRoutePlayer;
    for (int32 Attempt = 0; Attempt < RoutesByPlayer.Num(); ++Attempt)
    {
        NextPlayer = NextPlayer % RoutesByPlayer.Num() + 1;
        if (RoutesByPlayer.Contains(NextPlayer))
        {
            SelectRoute(NextPlayer);
            LastActionMessage = FString::Printf(TEXT("Route %d selected."), ActiveRoutePlayer);
            return;
        }
    }
}

void ASeedSporeDefenseGameMode::SelectNextRecipe(int32 Direction)
{
    const USeedSporeDataSubsystem* Data = DataSubsystem.Get();
    const int32 RecipeCount = Data != nullptr ? Data->GetRecipeCount() : 0;
    if (RecipeCount <= 0)
    {
        CurrentRecipeIndex = INDEX_NONE;
        return;
    }

    if (CurrentRecipeIndex == INDEX_NONE)
    {
        CurrentRecipeIndex = Direction < 0 ? RecipeCount - 1 : 0;
    }
    else
    {
        CurrentRecipeIndex = (CurrentRecipeIndex + Direction + RecipeCount) % RecipeCount;
    }
    LastActionMessage = FString::Printf(TEXT("Recipe selected: %s."), *GetCurrentRecipeLabel());
}

void ASeedSporeDefenseGameMode::RequestNextWave()
{
    LastActionMessage=TEXT("Select a seed and press Space to keep it.");
}

float ASeedSporeDefenseGameMode::CalculateTowerDamage(
    float BaseDamage,
    const FString& AttackType,
    const FString& ArmorType,
    float Armor) const
{
    const USeedSporeDataSubsystem* Data = DataSubsystem.Get();
    float TypeMultiplier = 1.0f;
    if (Data != nullptr)
    {
        Data->TryGetDamageMultiplier(AttackType, ArmorType, TypeMultiplier);
        float DifficultyArmorBonus = 0.0f;
        Data->TryGetDifficultyArmorBonus(DifficultyName, ModeName, CurrentWaveNumber, DifficultyArmorBonus);
        Armor += DifficultyArmorBonus;
    }

    const float ArmorMultiplier = Armor >= 0.0f
        ? 1.0f / (1.0f + 0.06f * Armor)
        : 2.0f - FMath::Pow(0.94f, -Armor);
    return FMath::Max(0.0f, BaseDamage * TypeMultiplier * ArmorMultiplier);
}

const FJsonObject* ASeedSporeDefenseGameMode::DisplayWaveUnit() const
{
    if(!DataSubsystem.IsValid())return nullptr;
    if(PendingTest!=INDEX_NONE)return DataSubsystem->GetTestRecord(PendingTest)->GetObjectField(TEXT("unit")).Get();
    if(!InBuildPhase())return CurrentUnitData.Get();
    return NextRegularUnit();
}

const FJsonObject* ASeedSporeDefenseGameMode::CavernUnit(int& Number,bool& Test) const
{
    Test=PendingTest!=INDEX_NONE || (!InBuildPhase() && IsTestWave());
    Number=CurrentWaveNumber+int(InBuildPhase() && !Test);
    if(bSchool && Number>6)return nullptr;
    if(!LastBugSpawned())return DisplayWaveUnit();
    if(!DataSubsystem.IsValid() || (bSchool && CurrentWaveNumber>=6))return nullptr;
    for(int I=0;!bTestWave && I<DataSubsystem->GetTestCount();++I)
    {
        const auto* Row=DataSubsystem->GetTestRecord(I);
        if(Row && AcceptsTest(Row->GetStringField(TEXT("mode"))) && Row->GetNumberField(TEXT("after"))==WaveTemplate(CurrentWaveNumber))
        {
            Test=true;
            return Row->GetObjectField(TEXT("unit")).Get();
        }
    }
    Test=false;
    ++Number;
    return NextRegularUnit();
}

const FJsonObject* ASeedSporeDefenseGameMode::NextRegularUnit() const
{
    if(!bCombinedGarden && CurrentWaveIndex+1>=FinalWave)return nullptr;
    if(const auto* Boss=RaceUnit(CurrentWaveIndex+2))return Boss;
    auto* Wave=DataSubsystem->GetWaveRecord(WaveTemplate(CurrentWaveIndex+2)-1);
    const TSharedPtr<FJsonObject>* Unit=nullptr;
    if(!Wave) return nullptr;
    if(DifficultyName!=TEXT("Extreme") || !Wave->TryGetObjectField(TEXT("extreme_override"),Unit))
        Wave->TryGetObjectField(TEXT("standard"),Unit);
    return Unit?Unit->Get():nullptr;
}

bool ASeedSporeDefenseGameMode::AirWave() const
{
    const auto* Unit=DisplayWaveUnit();
    return Unit && Unit->GetBoolField(TEXT("flies"));
}

void ASeedSporeDefenseGameMode::BeginWaveIntro()
{
    IntroLeft=bTestWave?BossCard+BossShot:IntroSeconds;
    EnteringBoss.Reset();
    if(auto* LocalPC=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController()))LocalPC->WaveAt=-10;
    const FSeedSporeBugStats Bug(*CurrentUnitData);
    float Magic=1;
    DataSubsystem->TryGetDamageMultiplier(TEXT("magic"),Bug.ArmorType,Magic);
    if(RaceBoss(CurrentWaveNumber))IntroTip=CurrentWaveNumber==16?TEXT("Flying boss! Use air attacks. Leaks cost 5 lives."):TEXT("Boss leaks cost 5 lives. Each lap strips 10 armour.");
    else if(bTestWave)IntroTip=TEXT("Deal as much damage as you can to rack up points!");
    else if(CurrentUnitData->GetBoolField(TEXT("flies")))
        IntroTip=TEXT("They fly over hedges. Use plants that attack air.");
    else if(Magic<.999f)
        IntroTip=FString::Printf(TEXT("Their defence blocks %d%% of Pollen damage."),FMath::RoundToInt(100*(1-Magic)));
    else if(Magic>1.001f)
        IntroTip=FString::Printf(TEXT("Pollen attacks deal %d%% more damage."),FMath::RoundToInt(100*(Magic-1)));
    else if(CurrentWaveNumber==1) IntroTip=TEXT("Stop the bugs before they reach the Animal Grove.");
    else if(Bug.MoveSpeed>=320)IntroTip=TEXT("Fast bugs! Slow them down near your strongest plants.");
    else IntroTip=FString::Printf(TEXT("Each bug that reaches the grove costs %d %s."),Bug.LeakPoints,Bug.LeakPoints==1?TEXT("life"):TEXT("lives"));
    if(bTestWave)return;
    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
    {
        Audio->SetBossMusic(true);
        Audio->PlayWaveStart();
    }
}

void ASeedSporeDefenseGameMode::StartGardenRace()
{
    ConfigureRace();
    RaceUnits.Reset();
    for(int N=RaceInterval;N<=RaceFinish;N+=RaceInterval)
    {
        const auto* Row=DataSubsystem->GetWaveRecord(N-1);
        if(!Row)continue;
        auto Boss=MakeShared<FJsonObject>(*Row->GetObjectField(TEXT("standard")));
        Boss->SetBoolField(TEXT("flies"),N==16);
        Boss->SetStringField(TEXT("targeted_as"),N==16?TEXT("air"):TEXT("ground"));
        Boss->SetNumberField(TEXT("leak_points"),5);
        RaceUnits.Add(N,Boss);
    }
}

void ASeedSporeDefenseGameMode::StartNextWave()
{
    USeedSporeDataSubsystem* Data = DataSubsystem.Get();
    if (bGameOver || Data == nullptr || (!bCombinedGarden && CurrentWaveIndex + 1 >= FinalWave))
    {
        bGameOver = true;
        return;
    }

    RoundDamage=0;
    ++CurrentWaveIndex;
    const FJsonObject* WaveData = Data->GetWaveRecord(WaveTemplate(CurrentWaveIndex+1)-1);
    const TSharedPtr<FJsonObject>* UnitObject = nullptr;
    const TSharedPtr<FJsonObject>* ExtremeUnitObject = nullptr;
    double WaveNumber = 0.0;
    double CreepCount = 0.0;
    double WaveSpawnInterval = 1.5;
    if (WaveData == nullptr ||
        !WaveData->TryGetNumberField(TEXT("wave"), WaveNumber) ||
        !WaveData->TryGetNumberField(TEXT("per_active_lane"), CreepCount) ||
        !WaveData->TryGetNumberField(TEXT("spawn_wait_seconds"), WaveSpawnInterval) ||
        !WaveData->TryGetObjectField(TEXT("standard"), UnitObject) ||
        UnitObject == nullptr || !UnitObject->IsValid())
    {
        UE_LOG(LogTemp, Error, TEXT("Wave %d is missing required reference data."), CurrentWaveIndex + 1);
        bGameOver = true;
        return;
    }

    if (DifficultyName == TEXT("Extreme") &&
        WaveData->TryGetObjectField(TEXT("extreme_override"), ExtremeUnitObject) &&
        ExtremeUnitObject != nullptr && ExtremeUnitObject->IsValid())
    {
        CurrentUnitData = *ExtremeUnitObject;
    }
    else
    {
        CurrentUnitData = *UnitObject;
    }
    CurrentWaveNumber = bCombinedGarden?CurrentWaveIndex+1:FMath::FloorToInt(WaveNumber);
    RaceLeaks=0;
    if(RaceBoss(CurrentWaveNumber))CurrentUnitData=RaceUnits.FindChecked(CurrentWaveNumber);
    RacePack=FMath::Max(0,FMath::FloorToInt(CreepCount));
    CreepsToSpawn=RaceBoss(CurrentWaveNumber)?1:RacePack;
    SpawnInterval = FMath::Max(0.05f, static_cast<float>(WaveSpawnInterval));
    SpawnTimer = 0.0f;
    bIntermission = false;
    bTestWave = false;
    LastActionMessage = FString::Printf(TEXT("Wave %d underway. Select a plant to inspect it."), CurrentWaveNumber);

    BeginWaveIntro();
    {
        if(auto* LocalPC=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController()))
        {
            if(CurrentWaveNumber==1)LocalPC->CleanWaves=0;
            LocalPC->WaveLeaked=false;
        }
    }
    UE_LOG(LogTemp, Log, TEXT("Starting %s wave %d: %d creeps, %s."),
        *ModeName, CurrentWaveNumber, CreepsToSpawn, *CurrentUnitData->GetStringField(TEXT("name")));
}

void ASeedSporeDefenseGameMode::StartTestWave(int32 TestIndex)
{
    const USeedSporeDataSubsystem* Data = DataSubsystem.Get();
    const FJsonObject* TestData = Data != nullptr ? Data->GetTestRecord(TestIndex) : nullptr;
    const TSharedPtr<FJsonObject>* TestUnit = nullptr;
    FString TestMode;
    double AfterWave = 0.0;
    if (TestData == nullptr ||
        !TestData->TryGetStringField(TEXT("mode"), TestMode) ||
        !AcceptsTest(TestMode) ||
        !TestData->TryGetNumberField(TEXT("after"), AfterWave) ||
        FMath::FloorToInt(AfterWave) != WaveTemplate(CurrentWaveNumber) ||
        !TestData->TryGetObjectField(TEXT("unit"), TestUnit) ||
        TestUnit == nullptr || !TestUnit->IsValid())
    {
        UE_LOG(LogTemp, Error, TEXT("Test encounter %d is invalid for %s wave %d."), TestIndex, *ModeName, CurrentWaveNumber);
        bGameOver = true;
        return;
    }

    RoundDamage=0;
    CurrentTestIndex = TestIndex;
    CurrentUnitData = *TestUnit;
    CreepsToSpawn = 1;
    SpawnInterval = 1.5f;
    SpawnTimer = 0.0f;
    bIntermission = false;
    bTestWave = true;
    BeginWaveIntro();
    LastActionMessage.Reset();
}

void ASeedSporeDefenseGameMode::SpawnWaveCreep()
{
    if (CreepsToSpawn <= 0 || !CurrentUnitData.IsValid() || ActiveRoute.Num() < 2)
    {
        return;
    }

    ASeedSporeCreep* Creep = GetWorld()->SpawnActor<ASeedSporeCreep>(ActiveRoute[0], FRotator::ZeroRotator);
    if (Creep == nullptr)
    {
        UE_LOG(LogTemp, Warning, TEXT("Could not spawn a creep for wave %d."), CurrentWaveNumber);
        return;
    }

    bool bAir=false;
    CurrentUnitData->TryGetBoolField(TEXT("flies"),bAir);
    Creep->InitializeCreep(*CurrentUnitData,bAir || Ground.IsEmpty()?ActiveRoute:Ground,EnemyHealthScale(bTestWave,CurrentWaveNumber)*RaceHealth(CurrentWaveNumber,RacePack));
    if(RaceBoss(CurrentWaveNumber))
    {
        Creep->SetActorScale3D(Creep->GetActorScale3D()*1.65);
        if(ReturningBossHP>0)Creep->ResumeRaceLap(ReturningBossHP,RaceLeaks);
        ReturningBossHP=0;
    }
    Creep->bDamageTarget=bTestWave;
    if(bTestWave)
    {
        Creep->SetActorScale3D(Creep->GetActorScale3D()*1.35);
        EnteringBoss=Creep;
    }
    --CreepsToSpawn;
    ++ActiveCreeps;
}

void ASeedSporeDefenseGameMode::FinishWaveIfReady()
{
    const USeedSporeDataSubsystem* Data = DataSubsystem.Get();
    if (Data == nullptr)
    {
        bGameOver = true;
        return;
    }

    if (BankLeft>0 || CreepsToSpawn > 0 || ActiveCreeps > 0 || bIntermission || bGameOver)
    {
        return;
    }

    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->SetBossMusic(false);
    if (!bTestWave)
    {
        ++ClearedWaves;
        const int32 Bonus = 5 + CurrentWaveNumber * 2;
        Gold += Bonus;
        GoldEarnedTotal += Bonus;
        if(auto* LocalPC=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController()))
        {
            LocalPC->CleanWaves=LocalPC->WaveLeaked?0:LocalPC->CleanWaves+1;
            LocalPC->WaveNotice(FString::Printf(TEXT("Wave %d clear   +%d gold"),CurrentWaveNumber,Bonus));
        }
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->GardenSound(TEXT("WaveClear"));
    }

    for (int32 TestIndex = 0; !bTestWave && TestIndex < Data->GetTestCount(); ++TestIndex)
    {
        const FJsonObject* TestData = Data->GetTestRecord(TestIndex);
        FString TestMode;
        double AfterWave = 0.0;
        if (TestData != nullptr &&
            TestData->TryGetStringField(TEXT("mode"), TestMode) &&
            AcceptsTest(TestMode) &&
            TestData->TryGetNumberField(TEXT("after"), AfterWave) &&
            FMath::FloorToInt(AfterWave) == WaveTemplate(CurrentWaveNumber))
        {
            PendingTest=TestIndex;
            WaveReady=bIntermission=true;
            if(auto* PC=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController()))PC->FramePlanting();
            LastActionMessage.Reset();
            return;
        }
    }

    if (!bCombinedGarden && CurrentWaveNumber >= FinalWave)
    {
        if(auto* LocalPC=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController()))
            LocalPC->WaveNotice(TEXT("The grove is safe!"));
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->GardenSound(TEXT("LogoBloom"));
        bWon = true;
        bGameOver = true;
        LastActionMessage = TEXT("The grove is safe. Enter to play again.");
        return;
    }
    PrepareRound();
    if(auto* PC=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController()))PC->FramePlanting();
}

void ASeedSporeDefenseGameMode::RattleHut(int32 Checkpoint)
{
    if(Checkpoint<=0 || Checkpoint+1>=ActiveRoute.Num() || !Flags.IsValidIndex(Checkpoint) || !Flags[Checkpoint].IsValid())return;
    const double Now=GetWorld()->GetTimeSeconds();
    if(const auto* At=HutPulses.Find(Checkpoint);At && Now-*At<.23)return;
    HutPulses.Add(Checkpoint,Now);
    const auto* PC=GetWorld()->GetFirstPlayerController();
    const auto* Eye=PC?Cast<ASeedSporeDefensePawn>(PC->GetPawn()):nullptr;
    const auto Point=Flags[Checkpoint]->GetActorLocation();
    if(Eye && FVector::DistSquared2D(Eye->GetFocus(),Point)<FMath::Square(Eye->GetViewWidth()*1.22))
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("HutRattle"));
}

void ASeedSporeDefenseGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(RefreshShadows || (!PlantShade && Scenery.IsValidIndex(3)))RefreshPlantShadows();
    const auto* Viewer=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController());
    // Landscape view with a margin for camera tilt, movement and tall plants.
    const auto* CameraPawn=Viewer?Cast<ASeedSporeDefensePawn>(Viewer->GetPawn()):nullptr;
    ViewCentre=CameraPawn?CameraPawn->GetFocus():FVector::ZeroVector;
    AnimationRadius=CameraPawn?CameraPawn->GetViewWidth()*.7+SeedSporeBoard::Cell*2.:1.e30;
    UpdateSanctuary(Viewer,CameraPawn?CameraPawn->GetViewWidth():0.f);
    for(auto It=HutPulses.CreateIterator();It;++It)
    {
        const int32 Index=It.Key();
        if(!Flags.IsValidIndex(Index) || !Flags[Index].IsValid()){It.RemoveCurrent();continue;}
        const double T=FMath::Clamp((GetWorld()->GetTimeSeconds()-It.Value())/.39,0.,1.);
        const double Shake=Viewer && Viewer->UsesReducedMotion()?0.:FMath::Square(1.-T)*FMath::Sin(T*PI*5.);
        Flags[Index]->SetActorRotation(FRotator(2.4*Shake,(FullGrove()?HutYaw(Index):(Index%2?-14.:15.))+3.*Shake,5.7*Shake));
        if(T>=1.)It.RemoveCurrent();
    }
    for(int J=HedgeBuds.Num()-1;J>=0;--J)
    {
        const auto& Bud=HedgeBuds[J];
        auto* Leaf=Bud.Mesh.Get();
        if(!Leaf){HedgeBuds.RemoveAtSwap(J);continue;}
        const double Age=GetWorld()->GetTimeSeconds()-Bud.Start;
        if(Age>=.64 || !Viewer || Viewer->UsesReducedMotion())
        {
            Leaf->SetRelativeScale3D(Bud.FullScale);
            HedgeBuds.RemoveAtSwap(J);
            continue;
        }
        const double Grow=.015+.985*FMath::SmoothStep(.06,.47,Age);
        const double Lift=Grow+.14*sin(PI*FMath::Clamp((Age-.30)/.34,0.,1.));
        Leaf->SetRelativeScale3D(Bud.FullScale*FVector(Grow,Grow,Lift));
    }
    if(!bGameOver && Viewer && !Viewer->UsesReducedMotion() && GetWorld()->GetTimeSeconds()>=NextWind)
    {
        const double Time=GetWorld()->GetTimeSeconds();
        // Only decorative sway, butterflies, chimney puffs and sails use this cadence.
        NextWind=Time+1./32.;
        if(Scenery.Num()>=40 && ActiveRoute.Num()>=3)
        {

            if(FullGrove() && Scenery.IsValidIndex(82))
            {
                const double U=SeedSporeBoard::BenchUnit;
                auto* BugsOnBench=Scenery[82].Get();
                for(int J=0;J<BugsOnBench->GetInstanceCount();++J)
                {
                    const double Clock=Time*(.21+.037*J)+1.8*J;
                    const double Phase=Clock+.47*sin(Clock*2.);
                    const double X[]={-36.,36.,3.,21.,-24.}, Y[]={11.,-9.,24.,24.,-25.};
                    const FVector Centre(SceneryBounds.GetCenter().X,SceneryBounds.GetCenter().Y,SeedSporeBoard::SoilZ);
                    const FVector P=Centre+U*FVector(X[J]+4*cos(Phase),Y[J]+1.7*sin(2*Phase),(J==2 || J==3?-11.86:-12.08)+.019*sin(17*Time+J));
                    const double Angle=FMath::RadiansToDegrees(atan2(3.4*cos(2*Phase),-4*sin(Phase)));
                    BugsOnBench->UpdateInstanceTransform(J,FTransform(FRotator(0,Angle,6*sin(Time*11+J)),P,FVector(U*.0105)),true,J+1==BugsOnBench->GetInstanceCount(),true);
                }
            }
            if(FullGrove() && Scenery.IsValidIndex(78) && Scenery[78]->GetInstanceCount()==1)
            {
                // Enter over the worktop, follow the far rim and bank out again.
                const double Flight=FMath::Fmod(Time+.2,31.);
                const double T=FMath::Min(1.,Flight/7.);
                const double Cell=SeedSporeBoard::BenchUnit;
                const FVector Mid=SceneryBounds.GetCenter();
                const FVector Bird=FVector(Mid.X,Mid.Y,SeedSporeBoard::SoilZ)+Cell*FVector(
                    -54.+108.*T,-26.+12.8*sin(PI*T),5.+.58*sin(T*PI*4.));
                const FRotator Heading(4*cos(T*PI*4.),21.*cos(PI*T),-13.*sin(T*PI*2.));
                const double Stroke=sin(Flight*17.)*FMath::Clamp(1.2+cos(Flight*3.),.12,1.);
                const double Scale=1.58*Cell/100.;
                // Outside the pass, leave the meshes parked beyond the camera.
                if(Flight<7.12 || Time<.15)
                {
                    Scenery[76]->UpdateInstanceTransform(0,FTransform(Heading,Bird,FVector(Scale)),true,true,true);
                    for(int K=0;K<2;++K)
                    {
                        const double Side=K?1.:-1.;
                        const auto Shoulder=Bird+Heading.RotateVector(FVector(0,Side*39,20)*Scale);
                        const FQuat Flap=Heading.Quaternion()*FRotator(0,0,Side*(9+47*Stroke)).Quaternion();
                        Scenery[77+K]->UpdateInstanceTransform(0,FTransform(Flap,Shoulder,FVector(Scale)),true,true,true);
                    }
                }
            }
            // Move only the small instanced details. The village never participates in navigation.
            for(int K=0;K<Scenery[27]->GetInstanceCount();++K)
            {
                FTransform Hub;
                if(Scenery[27]->GetInstanceTransform(K,Hub,true) && InAnimationView(Hub.GetLocation()))
                {
                    Hub.SetRotation(FRotator(Time*18.+K*28,0,0).Quaternion());
                    Scenery[27]->UpdateInstanceTransform(K,Hub,true,true,true);
                }
            }
            const FVector Gate=SeedSporeBoard::Snap(ActiveRoute[0]);
            const auto East=(SeedSporeBoard::Snap(ActiveRoute[1])-Gate).GetSafeNormal2D();
            const auto South=(SeedSporeBoard::Snap(ActiveRoute[2])-SeedSporeBoard::Snap(ActiveRoute[1])).GetSafeNormal2D();
            if(FullGrove() && Scenery.IsValidIndex(52) && InAnimationView(Gate))
            {
                for(int K=0;K<Scenery[52]->GetInstanceCount();++K)
                {
                    // Stagger little sprints and pauses across the spoil, never onto playable cells.
                    const double T=Time*(.74+.037*K)+K*2.13;
                    const double Phase=T+.41*sin(T*2.);
                    const double Side=K%2?-1.:1.;
                    const double Radius=.26+.07*(K%3);
                    const double X=(K<4?-.44:K<8?-.91:-1.14)+Radius*cos(Phase);
                    const double Y=Side*((K<4?.78:K<8?1.71:2.41)+.32*sin(2*Phase)+.12*(K%3));
                    const FVector P=Gate+SeedSporeBoard::Cell*FVector(X,Y,.084+.009*sin(15*T));
                    const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Side*.64*cos(2*Phase),-Radius*sin(Phase)));
                    Scenery[52]->UpdateInstanceTransform(K,FTransform(FRotator(0,Yaw,7*sin(14*T)),P,FVector(2.8+.41*(K%3))*SeedSporeBoard::ModelScale),true,K+1==Scenery[52]->GetInstanceCount(),true);
                }
            }
            const auto Stack=Gate+SeedSporeBoard::Cell*(7.35*East-2.94*South)+FRotator(0,-9,0).RotateVector(FVector(108,-48,399)*1.08*SeedSporeBoard::ModelScale);
            if(InAnimationView(Stack)) for(int K=0;K<Scenery[38]->GetInstanceCount();++K)
            {
                const double T=FMath::Frac(Time*.255+K/3.);
                const FVector P=Stack+FVector(110*T*T+9*FMath::Sin(Time+K),0,190*T);
                Scenery[38]->UpdateInstanceTransform(K,FTransform(FRotator(0,T*90,0),P,FVector(.04+1.65*FMath::Sin(PI*T))*SeedSporeBoard::ModelScale),true,K==2,true);
            }
            // Submit one instance buffer update per visible wildlife group.
            bool BeesMoved=false, ButterfliesMoved=false;
            // Bees trace a figure eight between blossoms. Only animate visible beds.
            if(Scenery.IsValidIndex(59))for(int K=0;K<Scenery[59]->GetInstanceCount();++K)
            {
                const double U=SeedSporeBoard::Cell;
                const FVector Flower(FMath::Lerp(SceneryBounds.Min.X,SceneryBounds.Max.X,(K%5+.5)/5.),
                    K<5?SceneryBounds.Min.Y-(FullGrove()?1.15:2.1)*U:SceneryBounds.Max.Y+(FullGrove()?1.05:12.6)*U,SeedSporeBoard::SoilZ);
                if(!InAnimationView(Flower))continue;
                const double Phase=Time*1.36+K*2.7;
                const FVector Buzz=Flower+FVector(1.47*U*sin(Phase),.35*U*sin(2*Phase),113+43*cos(Phase*4)+7*sin(17*Phase));
                const auto Turn=FVector(1.47*cos(Phase),.7*cos(2*Phase),0).Rotation();
                Scenery[59]->UpdateInstanceTransform(K,FTransform(Turn,Buzz,FVector(1.58*SeedSporeBoard::ModelScale)),true,false,true);
                BeesMoved=true;
            }
            if(BeesMoved)Scenery[59]->MarkRenderStateDirty();
            for(int K=0;K<Scenery[39]->GetInstanceCount();++K)
            {
                const double T=Time*.83+K*3.7;
                const FVector Bed=K>=8?FVector(FMath::Lerp(SceneryBounds.Min.X,SceneryBounds.Max.X,(K-7.5)/6.),
                    SceneryBounds.Max.Y+SeedSporeBoard::Cell*(FullGrove()?1.18:12.75),SeedSporeBoard::SoilZ):K<3?HeartBase:Gate+(East*(K*4.1-11.)-South*1.64)*SeedSporeBoard::Cell;
                if(!InAnimationView(Bed))continue;
                ButterfliesMoved=true;
                const FVector P=Bed+FVector(252*FMath::Cos(T*.77),148*FMath::Sin(T),125+34*FMath::Sin(T*2.4));
                Scenery[39]->UpdateInstanceTransform(K,FTransform(FRotator(14*FMath::Sin(6*T),T*54,23*FMath::Cos(17*T)),P,FVector(.83+.13*FMath::Sin(T*17),.88,.91)*SeedSporeBoard::ModelScale),true,false,true);
            }
            if(ButterfliesMoved)Scenery[39]->MarkRenderStateDirty();
        }
        const FVector Boots=CameraPawn?CameraPawn->GetActorLocation():FVector::ZeroVector;
        const double Travel=FVector::Dist2D(Boots,PreviousBoots);
        constexpr double BrushRange=SeedSporeBoard::Cell*.87;
        const bool Walking=Travel>.5 && Travel<BrushRange && !PreviousBoots.IsZero();
        bool Rustled=false;
        for(auto It=Brushed.CreateIterator();It;++It)
            if(!It.Key().IsValid() || Time-It.Value().At>.68)It.RemoveCurrent();
        // Skip sub-degree wind animation outside the camera, including a margin for zoom and tilt.
        for(int32 I=HedgeLeaves.Num()-1;I>=0;--I)
        {
            auto* Leaves=HedgeLeaves[I].Get();
            if(!Leaves){ HedgeLeaves.RemoveAtSwap(I); continue; }
            const FVector P=Leaves->GetComponentLocation();
            if(!InAnimationView(P))continue;
            // A shared breeze travels down a hedge row. Only move the foliage.
            const double Wind=Time*1.37+P.X*.0017+P.Y*.0011;
            const double Yaw=90.*FMath::RoundToDouble(Leaves->GetRelativeRotation().Yaw/90.);
            const double Lean=1.28*FMath::Sin(Wind)+.32*FMath::Sin(Wind*1.61);
            const double Roll=.78*FMath::Cos(Wind*.87+P.Y*.0007);
            // Bend away on entry and rebound. Moving the leaves leaves the
            // grid anchor and pathfinding untouched.
            const auto Key=HedgeLeaves[I];
            const auto Base=Leaves->GetOwner()->GetActorLocation();
            if(Walking && FVector::DistSquared2D(Boots,Base)<BrushRange*BrushRange &&
                FVector::DistSquared2D(PreviousBoots,Base)>=BrushRange*BrushRange)
            {
                Brushed.Add(Key,FBrush{Time,(Base-Boots).GetSafeNormal2D()});
                Rustled=true;
            }
            FVector Bend=FVector::ZeroVector;
            if(const auto* Touch=Brushed.Find(Key))
            {
                const double Age=Time-Touch->At;
                Bend=Touch->Side*(16.*FMath::Sin(24.*Age)*FMath::Exp(-5.8*Age));
            }
            Leaves->SetRelativeRotation(FRotator(Lean-Bend.X,0.,Roll+Bend.Y).Quaternion()*FRotator(0.,Yaw,0.).Quaternion());
        }
        PreviousBoots=Boots;
        if(Rustled)
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("HedgeBrush"));
    }
    if (bGameOver || bIntermission)
    {
        return;
    }

    // No damage or leaks behind a close-up. Resume on the first frame of the pullback.
    if(Viewer && Viewer->Fusing())return;
    if(BankLeft>0)
    {
        const float BeforeBank=BankLeft;
        BankLeft=FMath::Max(0.f,BankLeft-DeltaSeconds);
        if(BeforeBank>BankDuration-.42f && BankLeft<=BankDuration-.42f)
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("CrownGoal"));
        if(BankLeft<=0)FinishWaveIfReady();
        return;
    }
    // Keep the title readable even at 8x combat speed. Pausing stops this clock.
    if(IntroLeft>0)
    {
        const float Used=FMath::Min(IntroLeft,DeltaSeconds);
        IntroLeft-=Used;
        if(bTestWave && IntroLeft<=BossShot && ActiveRoute.Num()>=2)
        {
            auto* Eye=Viewer?Cast<ASeedSporeDefensePawn>(Viewer->GetPawn()):nullptr;
            const float T=BossShot-IntroLeft;
            const bool Still=Viewer && Viewer->UsesReducedMotion();
            const double Unit=SeedSporeBoard::Cell;
            const auto Direction=(ActiveRoute[1]-ActiveRoute[0]).GetSafeNormal2D();
            if(IntroLeft+Used>BossShot)
            {
                if(Eye){BossFocus=Eye->GetFocus();BossWide=Eye->GetViewWidth();}
                if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
                {Audio->SetBossMusic(true);Audio->PlayWaveStart();}
            }
            if(Eye && !Still && BossWide>0)
            {
                const float Close=FMath::SmoothStep(0.f,.89f,T)*(1.f-FMath::SmoothStep(1.73f,BossShot,T));
                const float Width=FMath::Lerp(BossWide,float(7.4*Unit),Close);
                Eye->Zoom(Width/Eye->GetViewWidth());
                Eye->LookAtPoint(FMath::Lerp(BossFocus,ActiveRoute[0]+Direction*.28*Unit-FVector(0,.64*Unit,0),double(Close)));
            }
            if(T>=.86f && CreepsToSpawn>0)SpawnWaveCreep();
            if(auto* Boss=EnteringBoss.Get();Boss && !Still)
            {
                const double Rise=FMath::SmoothStep(.86,1.36,double(T));
                const double Pop=FMath::Sin(PI*FMath::Clamp((T-1.19f)/.46f,0.f,1.f));
                Boss->SetActorLocation(ActiveRoute[0]-Direction*(1.-Rise)*.84*Unit+FVector(0,0,Unit*(.19*Pop-.16*(1.-Rise))));
                Boss->SetActorRotation(Direction.Rotation()+FRotator(18*Pop,0,8*Pop));
                if(T-Used<1.42f && T>=1.42f)
                    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("CrownBreak"));
            }
        }
        DeltaSeconds-=Used;
        if(DeltaSeconds<=0)return;
    }
    CombatBatch(DeltaSeconds);
}

void ASeedSporeDefenseGameMode::CombatBatch(float DeltaSeconds)
{
    constexpr double Step=1./60.;
    // This changes only the number of normal simulation steps, never the outcome.
    CombatRemainder+=DeltaSeconds*PlaySpeed();
    // No player input between catch-up steps. Reuse this frame's plant snapshot at all speeds.
    TArray<ASeedSporeTower*,TInlineAllocator<64>> Plants;
    TArray<ASeedSporeTower*,TInlineAllocator<16>> Sources;
    bool PlantsReady=false;
    while(CombatRemainder>=Step && !bGameOver && !bIntermission)
    {
        CombatRemainder-=Step;
        AdvanceWave(float(Step));
        if(bGameOver || bIntermission) break;
        TArray<ASeedSporeCreep*,TInlineAllocator<32>> Bugs;
        if(!PlantsReady)
        {
            for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
            {
                Plants.Add(*It);
                if(!It->Auras.IsEmpty())Sources.Add(*It);
            }
            PlantsReady=true;
        }
        for(TActorIterator<ASeedSporeCreep> It(GetWorld());It && !bGameOver;++It)
        {
            auto* Bug=*It;
            if(!Bug->IsAlive())continue;
            Bug->AdvanceCombat(float(Step),Sources);
            if(IsValid(Bug) && Bug->IsAlive())Bugs.Add(Bug);
        }
        for(auto* Plant:Plants)
        {
            if(bGameOver)break;
            if(IsValid(Plant))Plant->AdvanceCombat(float(Step),Bugs,Sources);
        }
    }
    if(bIntermission || bGameOver)
    {
        CombatRemainder=0.;
    }
    if(bGameOver) CombatSpeed=1;
}

void ASeedSporeDefenseGameMode::AdvanceWave(float DeltaSeconds)
{
    SpawnTimer -= DeltaSeconds;
    if(ExhibitionWave)
    {
        if(TeachingRoll==3)return;
        if(TeachingRoll)
        {
            if(SpawnTimer<=0.f && ActiveCreeps<9)
            {
                AddExhibitionBug(0);
                SpawnTimer=1.18f;
            }
            return;
        }
        // Maintain a small stream through the active turns without restarting the camera.
        if(SpawnTimer<=0.f && ActiveCreeps<38)
        {
            const int32 Segment=ExhibitionCursor++%5;
            const int32 LastTurn=ExhibitionChecks.IsValidIndex(2)?ExhibitionChecks[2]:Ground.Num()/2;
            AddExhibitionBug(Segment==0?0:FMath::Clamp(LastTurn*(Segment-1)/4,0,Ground.Num()-2));
            SpawnTimer=.44f;
        }
        return;
    }
    if (CreepsToSpawn > 0 && SpawnTimer <= 0.0f)
    {
        SpawnWaveCreep();
        SpawnTimer = SpawnInterval;
    }
    FinishWaveIfReady();
}

void ASeedSporeDefenseGameMode::AwardTestThreshold(ASeedSporeCreep* Creep)
{
    const int32 Bonus=ModeName==TEXT("Classic")?(CurrentWaveNumber==14?50:CurrentWaveNumber==28?150:0):0;
    const int32 Reward=Creep->GetGoldReward()+Bonus;
    if(Reward<=0)return;
    AwardCombatGold(Reward);
    if(auto* PC=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController()))
        PC->OnBugPop(Creep->GetActorLocation(),Reward);
    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->PlayGold();
}

void ASeedSporeDefenseGameMode::NotifyCreepDefeated(ASeedSporeCreep* Creep)
{
    if (Creep == nullptr)
    {
        return;
    }
    ActiveCreeps = FMath::Max(0, ActiveCreeps - 1);
    if(ExhibitionWave)return;
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenGraduation")))UE_LOG(LogTemp,Display,TEXT("FilmDeath %.6f"),GetWorld()->GetTimeSeconds());
#endif
    ++BugsDefeated;
    const int32 Reward = Creep->GetGoldReward();
    Gold += Reward;
    GoldEarnedTotal += Reward;
    if(auto* LocalPC=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController()))
    {
        LocalPC->OnBugPop(Creep->GetActorLocation(), Reward);
        if(Reward>0)
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->PlayGold();
    }
}

void ASeedSporeDefenseGameMode::NotifyCreepLeaked(ASeedSporeCreep* Creep)
{
    if (Creep == nullptr)
    {
        return;
    }
    ActiveCreeps = FMath::Max(0, ActiveCreeps - 1);
    if(ExhibitionWave && TeachingRoll!=3)return;
    // The extra test unit measures damage and is not a regular leak.
    if (bTestWave)
    {
        BankedDamage=RoundDamage;
        RunDamage+=BankedDamage;
        BankLeft=BankedDamage>0?BankDuration:0.f;
        EnteringBoss.Reset();
        return;
    }
    HeartDelta=-FMath::Min(Lives,RaceBoss(CurrentWaveNumber)?5:Creep->GetLeakPoints());
    HeartChangedAt=GetWorld()->GetTimeSeconds();
    Lives+=HeartDelta;
    if(RaceBoss(CurrentWaveNumber) && Lives>0)
    {
        ++RaceLeaks;
        ReturningBossHP=Creep->GetCurrentHealth();
        CreepsToSpawn=1;
        SpawnTimer=1.f;
        if(auto* LocalPC=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController()))
            LocalPC->WaveNotice(RaceLeaks<=4?TEXT("Boss returns   -5 lives   -10 armour   +10% HP"):TEXT("Boss returns   -5 lives   -10 armour"));
    }
    if(auto* LocalPC=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController()))
        if(!TeachingRoll)LocalPC->OnGardenLeak();
    if (USeedSporeAudioSubsystem* Audio = GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
    {
        Audio->PlayCreepLeak(Creep->GetActorLocation());
    }
    if (Lives == 0)
    {
        bGameOver = true;
        bWon = false;
        LastActionMessage = TEXT("The grove fell. Press Enter to start again.");
        UE_LOG(LogTemp, Log, TEXT("The grove has fallen on wave %d."), CurrentWaveNumber);
    }
}
