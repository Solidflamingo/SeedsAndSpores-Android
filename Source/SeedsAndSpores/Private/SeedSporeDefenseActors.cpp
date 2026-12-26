#include "SeedSporeDefenseActors.h"
#include "SeedSporeGrades.h"

#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"
#include "Kismet/GameplayStatics.h"
#include "SeedSporeBoard.h"
#include "SeedSporeDefenseController.h"
#include "SeedSporeDataSubsystem.h"
#include "Dom/JsonValue.h"
#include "SeedSporeAudioSubsystem.h"
#include "SeedSporeDefenseGameMode.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    bool TargetListsOverlap(const FString& TargetList, const FString& OtherList)
    {
        // "enemies" describes allegiance, not movement. In "ground,enemies"
        // it must not accidentally turn a ground-only attack into anti-air.
        const bool bAir = TargetList.Contains(TEXT("air"));
        const bool bGround = TargetList.Contains(TEXT("ground"));
        return (bAir && OtherList.Contains(TEXT("air"))) ||
            (bGround && OtherList.Contains(TEXT("ground"))) ||
            (!bAir && !bGround && (TargetList.IsEmpty() || TargetList.Contains(TEXT("enemies"))));
    }

    float Field(const FJsonObject& Record, const TCHAR* Key, float Fallback)
    {
        double Number = 0.0;
        return Record.TryGetNumberField(Key, Number) ? static_cast<float>(Number) : Fallback;
    }
}

ASeedSporeCreep::ASeedSporeCreep()
{
    PrimaryActorTick.bCanEverTick = true;
    MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderMesh"));
    SetRootComponent(MeshComponent);

    MeshComponent->SetMobility(EComponentMobility::Movable);
    MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CreepMesh(TEXT("/Game/Art/Gameplay/SM_Enemy_Creep.SM_Enemy_Creep"));
    if (CreepMesh.Succeeded())
    {
        MeshComponent->SetStaticMesh(CreepMesh.Object);
    }
    else
    {
        static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        MeshComponent->SetStaticMesh(SphereMesh.Object);
    }
}

#include "SeedSporePestMotion.inl"

int32 ASeedSporeCreep::GetPestFaceId() const
{
    return PestIndex ? PestIndex : PestForUnit(UnitCode);
}

FSeedSporeBugStats::FSeedSporeBugStats(const FJsonObject& UnitData)
{
    const FString Code=UnitData.GetStringField(TEXT("id"));
    const bool bFlying=UnitData.GetBoolField(TEXT("flies"));
    double Number = 0.0;
    if (UnitData.TryGetNumberField(TEXT("base_hp"), Number))
    {
        Health = static_cast<float>(FMath::Max(1.0, Number));
    }
    if (UnitData.TryGetNumberField(TEXT("flat_hp_abilities_sum"), Number))
    {
        Health += static_cast<float>(FMath::Max(0.0, Number));
    }
    // Combat, the cave and the wave book share these adjustments.
    if (Code.Equals(TEXT("h01J"), ESearchCase::CaseSensitive)) Health *= .88f;
    if (Code.Equals(TEXT("h01C"), ESearchCase::CaseSensitive) ||
        Code.Equals(TEXT("h01R"), ESearchCase::CaseSensitive)) Health *= .80f;
    // Test units use these original HP values as one-time gold milestones.
    // Only an actor spawned for a damage test ignores lethal damage.
    if (Code.Equals(TEXT("h02S"), ESearchCase::CaseSensitive)) Health = 7500.f;
    else if (Code.Equals(TEXT("h02T"), ESearchCase::CaseSensitive)) Health = 150000.f;
    else if (Code.Equals(TEXT("H036"), ESearchCase::CaseSensitive)) Health = 1000000.f;
    else if (Code.Equals(TEXT("H04B"), ESearchCase::CaseSensitive)) Health = 2000000.f;

    if (UnitData.TryGetNumberField(TEXT("speed"), Number))
    {
        MoveSpeed = static_cast<float>(FMath::Max(1.0, Number));
    }
    double MinimumSpeed = 0.0;
    if (UnitData.TryGetNumberField(TEXT("min_speed"), MinimumSpeed))
    {
        MoveSpeed = FMath::Max(MoveSpeed, static_cast<float>(MinimumSpeed));
    }
    MoveSpeed = FMath::Min(MoveSpeed, Field(UnitData, TEXT("max_speed"), 522.f));
    // Each missing override inherits independently. Heavy uses the map's
    // "large" multiplier column. Difficulty bonuses are applied at damage time.
    FString BaseId;
    const bool Footman = UnitData.TryGetStringField(TEXT("base_id"), BaseId) &&
        BaseId.Equals(TEXT("hfoo"), ESearchCase::CaseSensitive);
    Armor = UnitData.HasTypedField<EJson::Number>(TEXT("armor"))
        ? float(UnitData.GetNumberField(TEXT("armor"))) : (Footman ? 2.f : 0.f);
    // Both wave 21 variants inherit footman armour. Apply the wave adjustment
    // after inheritance and before difficulty modifiers, including in previews.
    if (Code.Equals(TEXT("h01S"), ESearchCase::CaseSensitive) ||
        Code.Equals(TEXT("h039"), ESearchCase::CaseSensitive))
    {
        Armor -= 2.f;
        Health *= .85f;
    }
    if (!UnitData.TryGetStringField(TEXT("armor_type"), ArmorType) || ArmorType.IsEmpty())
        ArmorType = Footman ? TEXT("large") : TEXT("normal");
    if (!UnitData.TryGetStringField(TEXT("targeted_as"), TargetedAs) || TargetedAs.IsEmpty())
    {
        TargetedAs = bFlying ? TEXT("air") : TEXT("ground");
    }
    if (UnitData.TryGetNumberField(TEXT("leak_points"), Number))
    {
        LeakPoints = FMath::Max(0, FMath::FloorToInt(Number));
    }

}

void ASeedSporeCreep::InitializeCreep(const FJsonObject& UnitData, const TArray<FVector>& InRoute, float HealthScale)
{
    if(auto* Rules=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())AddTickPrerequisiteActor(Rules);
    Route = InRoute;
    NextWaypoint = NextCheckpoint = 1;

    UnitData.TryGetBoolField(TEXT("flies"), bFlying);
    const FString Code=UnitData.GetStringField(TEXT("id"));
    UnitCode=Code;
    if(const auto* M=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
        if(const auto* D=M->GetReferenceData())
            if(const auto* R=D->FindTowerRawOverride(Code)) Acquisition=Field(*R,TEXT("uacq"),500);
    const int32 Kind=bFlying?1:(Code==TEXT("h00D")?0:((GetTypeHash(Code)%2)?0:2));
    PestKind=Kind;
    if(!BuildPest(PestForUnit(Code)))
    {
    FString Model=FString::Printf(TEXT("/Game/Art/Gameplay/Sprouts/SM_Pest%d.SM_Pest%d"),Kind,Kind);
    if(auto* Pest=LoadObject<UStaticMesh>(nullptr,*Model)) MeshComponent->SetStaticMesh(Pest);
    SeedSporeBoard::Fit(MeshComponent,SeedSporeBoard::CreepWidth);
    }
    if (bFlying)
    {
        for (FVector& Point : Route)
        {
            Point.Z += 185.0;
        }
    }
    if (Route.Num() >= 2)
    {
        SetActorLocationAndRotation(Route[0], (Route[1] - Route[0]).Rotation());
    }

    if(Route.Num()>=2)
    {
        auto* Shade=NewObject<UStaticMeshComponent>(this);
        Shade->SetupAttachment(MeshComponent);
        Shade->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
        Shade->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Gameplay/Trails/M_KeeperContact.M_KeeperContact")));
        Shade->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Shade->SetCastShadow(false);
        Shade->SetAbsolute(false,true,true);
        const double Span=SeedSporeBoard::CreepWidth*.012;
        Shade->SetWorldScale3D(FVector(Span,Span*.82,1));
        Shade->RegisterComponent();
        Shade->SetWorldLocation(FVector(Route[0].X,Route[0].Y,SeedSporeBoard::SoilZ+SeedSporeBoard::Cell*.065));
    }
    const FSeedSporeBugStats Stats(UnitData);
    MaxHealth=Health=Stats.Health*HealthScale;
    MoveSpeed=Stats.MoveSpeed;
    Armor=Stats.Armor;
    ArmorType=Stats.ArmorType;
    TargetedAs=Stats.TargetedAs;
    LeakPoints=Stats.LeakPoints;

    // Wave seven has a fixed per-queen bounty, independent of the source dice.
    if(Code.Equals(TEXT("h01C"),ESearchCase::CaseSensitive))
    {
        GoldReward=5;
        return;
    }
    double GoldBase = 0.0;
    double GoldDice = 0.0;
    double GoldSides = 0.0;
    UnitData.TryGetNumberField(TEXT("gold_base"), GoldBase);
    UnitData.TryGetNumberField(TEXT("gold_dice"), GoldDice);
    UnitData.TryGetNumberField(TEXT("gold_sides"), GoldSides);
    GoldReward = FMath::Max(0, FMath::FloorToInt(GoldBase));
    const int32 DiceCount = FMath::Max(0, FMath::FloorToInt(GoldDice));
    const int32 DiceSides = FMath::Max(0, FMath::FloorToInt(GoldSides));
    for (int32 DiceIndex = 0; DiceIndex < DiceCount && DiceSides > 0; ++DiceIndex)
    {
        GoldReward += FMath::RandRange(1, DiceSides);
    }
}

void ASeedSporeCreep::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!bAlive)
    {
        if(FallLength<=0)return;
        FallTime+=DeltaSeconds;
        const double T=FMath::Min(1.f,FallTime/FallLength);
        const double Arc=4*T*(1-T), Side=GetUniqueID()%2?1.:-1.;
        const double Size=(1.+.14*Arc)*(1.-FMath::SmoothStep(.29,1.,T));
        FVector At=FallPose.GetLocation()+FVector(Side*32*T,12*T,(bFlying?28.:PestKind==2?42.:74.)*Arc);
        if(bFlying)At.Z-=FMath::Min(115.,FMath::Max(0.,At.Z-12.))*T*T;
        const auto Flip=FRotator(-29*Arc,Side*61*T,Side*(bFlying?235.:PestKind==2?68.:165.)*T);
        SetActorTransform(FTransform(Flip.Quaternion()*FallPose.GetRotation(),At,FallPose.GetScale3D()*Size));
        return;
    }
    const auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    VisualShift=Mode?LastTravel*(Mode->VisualStepAlpha()-1.):FVector::ZeroVector;
    PassageScale=1.;
    bool Inside=false;
    if(Mode)
    {
        // Only the visual pose ducks into the doorway. Collision, flight and targeting stay on the route.
        const auto& Checks=Mode->GetActiveRoute();
        for(int32 I:{NextCheckpoint-1,NextCheckpoint})
        {
            if(I<1 || I+1>=Checks.Num())continue;
            const auto Hut=Mode->HutCenter(I);
            if(Mode->FullGrove())
            {
                // Stay on the lane centreline until the pest reaches the covered gate.
                const FVector Delta=DisplayPoint()-Hut;
                const double Edge=FMath::Max(FMath::Abs(Delta.X),FMath::Abs(Delta.Y))/SeedSporeBoard::Cell;
                if(Edge>1.35)continue;
                const double Duck=1.-FMath::SmoothStep(.58,1.08,Edge);
                // Draw the bug into the root in the last half tile below the canopy.
                const double Sink=1.-FMath::SmoothStep(.52,1.,Edge);
                VisualShift.X-=Delta.X*Sink*.51;
                VisualShift.Y-=Delta.Y*Sink*.51;
                Inside=Edge<.58;
                PassageScale=1.-.48*Duck;
                VisualShift.Z-=Duck*(Delta.Z+13.);
                break;
            }
            const auto PathPoint=bFlying?Checks[I]:SeedSporeBoard::Snap(Checks[I]);
            const double D=FVector::DistSquared2D(DisplayPoint(),PathPoint)/FMath::Square(SeedSporeBoard::Cell);
            if(D>2.25)continue;
            const double Radius=FMath::Sqrt(D);
            Inside=Radius<.32;
            const double Tuck=1.-FMath::SmoothStep(.29,.78,Radius);
            const double Dive=1.-FMath::SmoothStep(.43,1.48,Radius);
            PassageScale=1.-Tuck*.56;
            VisualShift+=FVector((Hut.X-PathPoint.X)*Dive,(Hut.Y-PathPoint.Y)*Dive,
                (Hut.Z-DisplayPoint().Z)*Dive-Tuck*15.);
            break;
        }
    }
    if(Inside!=bInsideHut)
    {
        bInsideHut=Inside;
        SetActorHiddenInGame(Inside);
    }
    if(PestIndex)
    {
        PestTime+=DeltaSeconds*SpeedFactor*(Mode?FMath::Sqrt(float(Mode->CombatSpeed)):1.f);
        // Interpolate the body only. Damage, pathfinding and targeting use the fixed step.
        PoseOffset=GetActorTransform().InverseTransformVector(VisualShift);
        if(!Inside && (bLessonPreview || !Mode || Mode->InAnimationView(DisplayPoint())))PosePest();
        if(PestTime>=NextChirp)
        {
            NextChirp=PestTime+4.5f;
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->PestSound(PestIndex,GetActorLocation(),false);
        }
    }
}

void ASeedSporeCreep::AdvanceCombat(float DeltaSeconds, TConstArrayView<ASeedSporeTower*> AuraSources)
{
    LastTravel=FVector::ZeroVector;
    if (!bAlive || !Route.IsValidIndex(NextWaypoint))
    {
        return;
    }

    auto* Mode = GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if (!Mode || Mode->IsGameOver())
    {
        return;
    }
    UpdateEffects(DeltaSeconds,AuraSources);
    if (!bAlive) return;
    double DistanceToTravel = MoveSpeed * SeedSporeBoard::ModelScale * SpeedFactor * DeltaSeconds;
    FVector CurrentLocation = GetActorLocation();
    while (DistanceToTravel > 0.0f && Route.IsValidIndex(NextWaypoint))
    {
        const FVector Target = Route[NextWaypoint];
        const FVector Offset = Target - CurrentLocation;
        const double DistanceToTarget = Offset.Size2D();
        if (DistanceToTarget <= DistanceToTravel)
        {
            CurrentLocation = Target;
            DistanceToTravel -= DistanceToTarget;
            const auto& Checks=Mode->GetActiveRoute();
            if(Checks.IsValidIndex(NextCheckpoint) && SeedSporeBoard::Snap(Target)==SeedSporeBoard::Snap(Checks[NextCheckpoint]))
            {
                Mode->RattleHut(NextCheckpoint);
                ++NextCheckpoint;
            }
            ++NextWaypoint;
        }
        else
        {
            CurrentLocation += Offset.GetSafeNormal2D() * DistanceToTravel;
            DistanceToTravel = 0.0f;
        }
    }

    const FVector Step = CurrentLocation - GetActorLocation();
    if (!Step.IsNearlyZero())
    {
        auto Facing=Step.Rotation();
        const float Clock=GetWorld()->GetTimeSeconds();
        Facing.Roll=FMath::Sin(Clock*(bFlying?15.f:18.f))*(PestIndex?1.f:6.f);
        CurrentLocation.Z=Route[0].Z+(bFlying?FMath::Sin(Clock*6)*11:4*FMath::Abs(FMath::Sin(Clock*18)));
        LastTravel=CurrentLocation-GetActorLocation();
        SetActorLocationAndRotation(CurrentLocation,Facing);
    }
    if (!Route.IsValidIndex(NextWaypoint))
    {
        Die(true);
    }
}

void ASeedSporeCreep::RecordArea(ASeedSporeTower* Source,FName Kind,float Amount)
{
    if(!Source || Amount<=0)return;
    const double Until=GetWorld()->GetTimeSeconds()+1.6;
    for(auto& Event:RecentAreas)
        if(Event.Owner.Get()==Source && Event.Kind==Kind){Event.Amount=Amount;Event.Until=Until;return;}
    RecentAreas.Add(FRecentArea{Source,Kind,Amount,Until});
}

void ASeedSporeCreep::Slow(float Factor, float Duration,ASeedSporeTower* Source)
{
    if (Duration <= 0.f || Factor >= 1.f) return;
    auto& State=Slows.FindOrAdd(FMath::Max(0.f,Factor));
    if(Duration>=State.Left){State.Left=Duration;State.Owner=Source;}
}

void ASeedSporeCreep::ApplyPoison(ASeedSporeTower* Source,float Rate,float Seconds,bool Stack)
{
    if (Rate<=0 || Seconds<=0) return;
    if (!Stack)
    {
        for(auto& P: Poisons)
            if(P.Source.Get()==Source)
            {
                P.Rate=Rate;
                P.Left=Seconds;
                return;
            }
    }
    Poisons.Add(FPoison{Source,Rate,Seconds});
}

void ASeedSporeCreep::ReduceArmor(float Amount,float Seconds,bool Hold,ASeedSporeTower* Source)
{
    float& Remaining=Hold?HoldLeft:HitLeft;
    float& Penalty=Hold?HoldPenalty:HitPenalty;
    if(Amount>=Penalty){ Penalty=Amount; Remaining=Seconds; (Hold?HoldOwner:HitOwner)=Source; }
}

void ASeedSporeCreep::UpdateEffects(float DeltaSeconds, TConstArrayView<ASeedSporeTower*> AuraSources)
{
    if(RecentAreas.Num())
    {
        const double Now=GetWorld()->GetTimeSeconds();
        RecentAreas.RemoveAllSwap([Now](const FRecentArea& E){return E.Until<=Now;},EAllowShrinking::No);
    }
    AreaFlash=FMath::Max(0.f,AreaFlash-DeltaSeconds);
    HeatFlash=FMath::Max(0.f,HeatFlash-DeltaSeconds);
    if(FlameLeft>0 && (FlameLeft-=DeltaSeconds)<=0) FlameCount=0;
    if(VenomLeft>0)
    {
        VenomTick-=FMath::Min(DeltaSeconds,VenomLeft);
        VenomLeft-=DeltaSeconds;
        while(VenomTick<=0)
        {
            VenomTick+=VenomInterval;
            if(auto* OwnerTower=VenomOwner.Get()) OwnerTower->SpellDamage(this,VenomPower);
            if(!bAlive) return;
        }
    }
    if ((HitLeft-=DeltaSeconds)<=0) HitPenalty=0;
    if ((HoldLeft-=DeltaSeconds)<=0) HoldPenalty=0;
    SpeedFactor=1.f;
    for(auto It=Slows.CreateIterator();It;++It)
    {
        if((It.Value().Left-=DeltaSeconds)<=0) It.RemoveCurrent();
        else SpeedFactor=FMath::Min(SpeedFactor,It.Key());
    }
    AuraPenalty=AuraSlow=0;
    ArmorEmitter.Reset();SlowEmitter.Reset();
    for(auto* Tower:AuraSources)
    {
        for(const auto& Aura:Tower->Auras)
        {
            if((Aura.Armor<=0 && Aura.Slow<=0) || !TargetListsOverlap(Aura.Filter,TargetedAs)) continue;
            if(SeedSporeBoard::CombatDistanceSquared(GetActorLocation(),Tower->GetActorLocation())>FMath::Square(Aura.Radius)) continue;
            Tower->PetalPulse=.23f;
            Tower->PetalHue=Aura.Slow>0?FLinearColor(.19f,.76f,1.f):FLinearColor(.84f,.27f,1.f);
            if(Aura.Armor>AuraPenalty){AuraPenalty=Aura.Armor;ArmorEmitter=Tower;}
            if(Aura.Slow>AuraSlow){AuraSlow=Aura.Slow;SlowEmitter=Tower;}
            SpeedFactor=FMath::Min(SpeedFactor,1.f-Aura.Slow);
        }
    }
    for(int i=Poisons.Num()-1;i>=0;--i)
    {
        auto& P=Poisons[i];
        ReceiveHit(P.Rate*FMath::Min(P.Left,DeltaSeconds),P.Source.Get());
        if(!bAlive) return;
        if((P.Left-=DeltaSeconds)<=0) Poisons.RemoveAtSwap(i);
    }
}

void ASeedSporeCreep::ReceiveHit(float Damage,ASeedSporeTower* Source)
{
    if (!bAlive || !FMath::IsFinite(Damage) || Damage <= 0.0f)
    {
        return;
    }

    // The test ends on arrival at the grove. Its original HP now sets only
    // the one-time gold threshold, with no cap on hits or damage points.
    const float Applied=bDamageTarget?Damage:FMath::Min(Damage,Health);
    if(Source)Source->DamageDealt+=Applied;
    if(auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();Mode && !bLessonPreview && !Mode->ExhibitionWave)
    {
        const double Before=Mode->RoundDamage;
        Mode->RoundDamage+=Applied;
        if(!bDamageTarget)Mode->RunDamage+=Applied;
        if(bDamageTarget && Before<MaxHealth && Mode->RoundDamage>=MaxHealth)
            Mode->AwardTestThreshold(this);
    }
    if(bDamageTarget)return;
    Health -= Damage;
    if (Health <= 0.0f)
    {
        if(Source)
        {
            const int Previous=Source->PlantLevel();
            ++Source->Kills;
            if(Source->PlantLevel()>Previous)
            {
                Source->GrowthTime=GetWorld()->GetTimeSeconds();
                if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("GrowthDew"));
            }
        }
        Die(false);
    }
}

void ASeedSporeCreep::Die(bool bLeaked)
{
    if (!bAlive)
    {
        return;
    }

    bAlive = false;
    if(bLessonPreview){SetActorHiddenInGame(true);return;}
    if(!bLeaked && FlameLeft>0 && FlameOwner.IsValid())
    {
        auto* Caster=FlameOwner.Get();
        const auto Here=GetActorLocation();
        Caster->Mark(TEXT("Wildfire"),Here,FLinearColor(1,.27f,.07f),FlameRadius);
        for(TActorIterator<ASeedSporeCreep> It(GetWorld());It;++It)
            if(It->IsAlive() && SeedSporeBoard::CombatDistanceSquared(Here,It->GetActorLocation())<=FMath::Square(FlameRadius))
            {
                It->HeatFlash=.48f;
                Caster->SpellDamage(*It,FlamePower,TEXT("Wildfire"));
            }
    }
    if (ASeedSporeDefenseGameMode* GameMode = Cast<ASeedSporeDefenseGameMode>(UGameplayStatics::GetGameMode(this)))
    {
        if (bLeaked)
        {
            GameMode->NotifyCreepLeaked(this);
        }
        else
        {
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
            {
                const FName Voice=PestKind==1?TEXT("FadeWing"):PestKind==2?TEXT("FadeGrub"):TEXT("FadeBug");
                if(PestIndex)Audio->PestSound(PestIndex,GetActorLocation(),true);
                else Audio->BotanicalSound(Voice,GetActorLocation(),false,.98f,true);
            }
            GameMode->NotifyCreepDefeated(this);
        }
    }
    const auto* Viewer=Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController());
    if(bLeaked || IsHidden() || (Viewer && Viewer->UsesReducedMotion())){Destroy();return;}
    SetActorEnableCollision(false);
    FallPose=GetActorTransform();
    FallLength=bFlying?.56f:PestKind==2?.32f:.42f;
    SetLifeSpan(FallLength);
}

void ASeedSporeTower::PoseRingStones(double Time, bool Create)
{
    if(!RingStones)return;
    const int N=FMath::Clamp(GrowthTier()+1,1,6);
    for(int I=0;I<N;++I)
    {
        const double A=(I-(N-1)*.5)*.217;
        const FTransform Pose(FRotator(0,FMath::RadiansToDegrees(A)+Time*105+I*18,0),
            FVector(56*cos(A),56*sin(A),17.2),FVector(1.12+.13*sin(Time*4+I)));
        if(Create)RingStones->AddInstance(Pose);
        else RingStones->UpdateInstanceTransform(I,Pose,false,I==N-1,true);
    }
}

ASeedSporeTower::ASeedSporeTower()
{
    PrimaryActorTick.bCanEverTick = true;
    MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderMesh"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("PlantAnchor")));
    MeshComponent->SetupAttachment(GetRootComponent());

    Kernel=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Kernel"));
    Kernel->SetupAttachment(MeshComponent);
    Kernel->SetAbsolute(false,true,true);
    Kernel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Kernel->SetVisibility(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> TowerMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (TowerMesh.Succeeded())
    {
        MeshComponent->SetStaticMesh(TowerMesh.Object);
    }

    MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    MeshComponent->SetMobility(EComponentMobility::Movable);
}

void ASeedSporeTower::InitializeTower(
    const FString& InTowerId,
    const FString& InDisplayName,
    const FString& InScientificName,
    const FString& InMeshAssetName,
    float InDamage,
    int32 InDamageDice,
    int32 InDamageSides,
    bool bInAttackEnabled,
    float InCooldown,
    float InRange,
    const FString& InAttackType,
    const FString& InTargets)
{
    TowerId = InTowerId;
    BotanicalDisplayName = InDisplayName;
    BotanicalScientificName = InScientificName;
    TimeUntilAttack = 0.f;
    BeamTime = 0.f;
    Pending.Reset();
#if WITH_EDITOR
    SetActorLabel(InDisplayName);
#endif
    Damage = FMath::Max(0.0f, InDamage);
    DamageDice = FMath::Max(0, InDamageDice);
    DamageSides = FMath::Max(0, InDamageSides);
    bAttackEnabled = bInAttackEnabled;
    Cooldown = FMath::Max(0.05f, InCooldown);
    Range = FMath::Max(0.0f, InRange);
    AttackType = InAttackType;
    Targets = InTargets;

    // IDs stay intact even when several species share the same display name.
    const FString Asset=FString::Printf(TEXT("/Game/Art/Gameplay/Nursery/SM_Crown%s.SM_Crown%s"),*TowerId,*TowerId);
    auto* Botanical=LoadObject<UStaticMesh>(nullptr,*Asset);
    if(!Botanical)
    {
        FString Fallback=FString::Printf(TEXT("/Game/Art/Gameplay/BotanicalTowers/%s.%s"),*InMeshAssetName,*InMeshAssetName);
        Botanical=LoadObject<UStaticMesh>(nullptr,*Fallback);
    }
    if(Botanical) MeshComponent->SetStaticMesh(Botanical);
    MeshComponent->SetWorldRotation(FRotator(0,77,0));
    Kernel->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Art/Gameplay/Nursery/SM_Kernel%s.SM_Kernel%s"),*TowerId,*TowerId)));
    Kernel->SetWorldRotation(FRotator(0,77,0));
    SeedSporeBoard::Fit(Kernel,87.15*SeedSporeBoard::ModelScale);
    KernelScale=Kernel->GetRelativeScale3D();
    Kernel->SetVisibility(Kernel->GetStaticMesh()!=nullptr);
    MeshComponent->SetVisibility(!Kernel->IsVisible());
    BloomTime=Kernel->IsVisible()?.96f:.46f;
}

void ASeedSporeTower::ConfigureAbilities(const USeedSporeDataSubsystem& Data, const FJsonObject& Record)
{
    const FString Family=Record.GetStringField(TEXT("family"));
    const FString Grade=Record.GetStringField(TEXT("grade"));
    bSpore=Data.IsSporeRecord(Record);
    bHybrid=Family.IsEmpty() && !bSpore;
    MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    MeshComponent->SetCastShadow(!bSpore);
    Tier=FMath::Max(0,SeedSporeGrades::Keys.IndexOfByKey(Grade));
    // Uniform mesh scale from its full crown, independent of adjacent tiles.
    struct FPlantFit {float Width, Forward, ScreenWidth, ScreenHeight, Height;};
    static const TMap<FString,FPlantFit> CrownSpans={
#include "SeedSporeGrowth.inl"
    };
    const FPlantFit Fit=CrownSpans.FindRef(TowerId);
    VisualWidth=Fit.Width*SeedSporeBoard::Cell;
    RestOffset=bSpore?FVector::ZeroVector:FVector(0,Fit.Forward*SeedSporeBoard::Cell,SeedSporeBoard::Cell*(bHybrid?12.:14.)/128.);
    MeshComponent->SetRelativeLocation(RestOffset);
    if(bSpore)MeshComponent->SetWorldRotation(FRotator(0,90,0));
    static const TMap<FString,int32> Stages={
#include "SeedSporeBloomTiers.inl"
    };
    BloomStage=Stages.FindRef(TowerId);
    if(bSpore)
    {
        VisualWidth=float(SeedSporeBoard::Cell)*.98f;
        // Widen the walkable patch with its tile without lifting spores above bugs.
        VisualHeight=float(SeedSporeBoard::Cell)*(BloomStage>=4?.22f:.18f);
    }
    SeedSporeBoard::Fit(MeshComponent,VisualWidth);
    RestScale=MeshComponent->GetRelativeScale3D();
    if(UStaticMesh* Body=MeshComponent->GetStaticMesh())
    {
        const double Height=Body->GetBounds().BoxExtent.Z*2;
        if(Height>0)
        {
            const float Natural=Height*RestScale.Z;
            if(bSpore)
                RestScale.Z=VisualHeight/Height;
            else VisualHeight=Natural;
            MuzzleHeight=VisualHeight*(Family==TEXT("Emerald")?.57f:.69f);
        }
    }
    MeshComponent->SetRelativeScale3D(RestScale);
    const bool Heavy=Family==TEXT("Emerald") || Family==TEXT("Opal") || TowerId==TEXT("h04V") || TowerId==TEXT("h04W") || TowerId==TEXT("n00H");
    const bool Quick=Family==TEXT("Aquamarine") || Family==TEXT("Ruby") || TowerId==TEXT("h015") || TowerId==TEXT("n001");
    SwayRate=Heavy?.98f:Quick?3.35f:Family==TEXT("Sapphire")?2.42f:1.67f;
    SwayDegrees=Heavy?.58f:Quick?2.33f:1.54f;
    Bounce=Heavy?.004f:Quick?.033f:.012f;
    static const TMap<FString,FColor> Colors={
        {TEXT("Emerald"),FColor(76,255,133)}, {TEXT("Ruby"),FColor(255,91,37)},
        {TEXT("Sapphire"),FColor(89,174,255)}, {TEXT("Opal"),FColor(255,222,164)},
        {TEXT("Aquamarine"),FColor(67,251,255)}, {TEXT("Diamond"),FColor(208,244,255)},
        {TEXT("Amethyst"),FColor(213,132,255)}, {TEXT("Topaz"),FColor(255,196,48)},
        {TEXT("h015"),FColor(231,122,255)}, {TEXT("h018"),FColor(54,254,213)},
        {TEXT("n005"),FColor(126,254,255)}, {TEXT("h029"),FColor(255,69,28)},
        {TEXT("n000"),FColor(235,188,97)}, {TEXT("n003"),FColor(205,133,255)},
        {TEXT("n00A"),FColor(109,228,250)}, {TEXT("n001"),FColor(255,96,126)}, {TEXT("n002"),FColor(186,107,255)},
        {TEXT("n008"),FColor(163,255,66)}, {TEXT("n009"),FColor(132,211,255)},
        {TEXT("n00F"),FColor(93,164,255)}, {TEXT("n00C"),FColor(255,87,38)},
        {TEXT("h01O"),FColor(255,161,63)}, {TEXT("h02U"),FColor(255,67,38)},
        {TEXT("h05E"),FColor(255,128,27)}, {TEXT("h04Y"),FColor(204,102,255)},
        {TEXT("h05B"),FColor(255,170,225)}, {TEXT("h05F"),FColor(255,89,137)},
        {TEXT("h05C"),FColor(114,244,255)}, {TEXT("h057"),FColor(143,222,255)},
        {TEXT("h02L"),FColor(54,254,213)}, {TEXT("h016"),FColor(255,99,44)}, {TEXT("n004"),FColor(171,137,255)}
    };
    if(bSpore)
    {
        SwayDegrees=0;
        Bounce=0;
        MuzzleHeight=12;
    }
    const FColor* Tint=Colors.Find(Family.IsEmpty()?TowerId:Family);
    Pollen=FLinearColor::FromSRGBColor(Tint?*Tint:FColor(255,211,112));
    // Clear the previous species' passives when upgrading a tower in place.
    Criticals.Reset();
    Splash = BurnPerSecond = BurnRange = PulseTimer = BurningNow = 0.f;
    Auras.Reset();
    Haste=Mana=MaxMana=ManaRegen=0;
    LastRank=-1;
    BurnId.Reset();
    PetalPulse=0;
    EffectAge=1;
    Arcs.Reset();
    SlowSeconds = PoisonRate = ArmorPenalty = ArmorSeconds = 0.f;
    bStackPoison=false;
    HalfSplash = QuarterSplash = ExtraPower = ExtraRadius = 0.f;
    SplashTargets.Reset();
    SlowFactor = 1.f;
    MaxTargets = 1;
    if (const FJsonObject* Raw = Data.FindTowerRawOverride(TowerId))
    {
        MaxMana=Field(*Raw,TEXT("umpm"),0);
        Mana=Field(*Raw,TEXT("umpi"),0);
        ManaRegen=Field(*Raw,TEXT("umpr"),0);
        Splash = Field(*Raw, TEXT("ua1f"), 0.f);
        HalfSplash = Field(*Raw,TEXT("ua1h"),0.f);
        QuarterSplash = Field(*Raw,TEXT("ua1q"),0.f);
        Raw->TryGetStringField(TEXT("ua1p"),SplashTargets);
    }
    const TArray<TSharedPtr<FJsonValue>>* Abilities = nullptr;
    if (!Record.TryGetArrayField(TEXT("abilities"), Abilities) || !Abilities)
    {
        SetBotanicalAttack(Family);
        return;
    }
    for (const auto& Value : *Abilities)
    {
        const FString Id = Value->AsString();
        const FJsonObject* Ability = Data.FindAbilityOverride(Id);
        FString Base;
        if (!Ability || !Ability->TryGetStringField(TEXT("base"), Base))
        {
            continue;
        }
        if (Base == TEXT("ACct"))
        {
            Criticals.Add(FCritical{Field(*Ability,TEXT("Ocr1"),Id==TEXT("A017")?20.f:0.f),
                Field(*Ability,TEXT("Ocr2"),2.f)});
        }
        else if (Base == TEXT("Afra") || Base == TEXT("Aspo"))
        {
            const bool Poison = Base==TEXT("Aspo");
            // Emerald and Jade tooltips supply defaults omitted by the map.
            SlowFactor = 1.f - Field(*Ability, TEXT("Spo2"), Poison?.5f:.2f);
            SlowSeconds = Field(*Ability, TEXT("adur"), Poison?5.f:2.f);
            if(Poison)
            {
                PoisonRate=Field(*Ability,TEXT("Spo1"),0.f);
                bStackPoison=Id==TEXT("A00J");
            }
        }
        else if(Base==TEXT("AIcb"))
        {
            ArmorPenalty=Field(*Ability,TEXT("Iarp"),5.f);
            ArmorSeconds=Field(*Ability,TEXT("adur"),5.f);
        }
        else if (Base == TEXT("ANpi"))
        {
            BurnId=Id;
            BurnRange = Field(*Ability, TEXT("aare"), 265.f);
            BurnPerSecond = Field(*Ability, TEXT("Eim1"), 10.f) / FMath::Max(.05f, Field(*Ability, TEXT("adur"), .25f));
        }
        else if (Base == TEXT("Aroc"))
        {
            // Barrage missiles are additional to the normal weapon.
            const int32 Extra=int32(Field(*Ability,TEXT("Efk3"),0.f));
            MaxTargets=Extra>0?1+Extra:MAX_int32;
            ExtraPower=Field(*Ability,TEXT("Efk1"),0.f);
            ExtraRadius=Field(*Ability,TEXT("aare"),Range);
            Splash=HalfSplash=QuarterSplash=0.f;
        }
        else if (Base==TEXT("ACac") || Base==TEXT("SCae") || Base==TEXT("AHad") || Base==TEXT("AUau"))
        {
            FString Filter;
            Ability->TryGetStringField(TEXT("atar"),Filter);
            Auras.Add(FGardenAura{
                Field(*Ability,TEXT("aare"),Id==TEXT("S009")?900.f:600.f),
                Field(*Ability,TEXT("Cac1"),Id==TEXT("A076")?.1f:0.f),
                Field(*Ability,TEXT("Oae2"),0.f),
                FMath::Max(0.f,-Field(*Ability,TEXT("Had1"),0.f)),
                FMath::Clamp(-Field(*Ability,TEXT("Uau1"),0.f),0.f,1.f),Filter});
        }
    }
    if (TowerId == TEXT("n001"))
    {
        SlowFactor = .85f;
        SlowSeconds = 3600.f;
    }
    SetBotanicalAttack(Family);
}

float ASeedSporeTower::SplashScale(float Distance,const FString& Target) const
{
    if(Splash<=0 || !TargetListsOverlap(SplashTargets,Target)) return 0.f;
    if(Distance<=Splash) return 1.f;
    if(Distance<=HalfSplash) return .5f;
    if(Distance<=QuarterSplash) return .25f;
    return 0.f;
}

bool ASeedSporeTower::FocusEnemy(ASeedSporeCreep* Enemy)
{
    if(!Enemy) { FocusTarget.Reset();return true; }
    if(!bAttackEnabled || !Enemy->IsAlive() || !TargetListsOverlap(Targets,Enemy->GetTargetedAs())) return false;
    FocusTarget=Enemy;
    return true;
}

void ASeedSporeTower::PresentSeed(FVector Offset,float Scale,float Twist,float Pitch)
{
    // Move only the visible crown. Board coordinates, collision and the recipe stay intact.
    KeepAge=-1.f;RollLift=0.f;RollCueUntil=-1.f;
    InSeedFlight=Scale>0.f;
    // Fusion drives growth directly, including freshly rolled seeds and the new sprout.
    BloomTime=0.f;
    Kernel->SetVisibility(false);
    MeshComponent->SetVisibility(true);
    MeshComponent->SetWorldLocation(StemBase()+Offset);
    MeshComponent->SetRelativeScale3D(RestScale*(InSeedFlight?Scale:1.f));
    MeshComponent->SetWorldRotation(FRotator(Pitch,(bSpore?90:77)+Twist,0));
}

void ASeedSporeTower::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(InSeedFlight)return;
    const auto* Rules=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if(Rules && Rules->InBuildPhase()) AdvanceCombat(DeltaSeconds);
    // Render projectiles once per display frame, including the frames between simulation steps.
    if(Rules && !Rules->IsGameOver())
        AnimateBotanicalAttack(DeltaSeconds*(Rules->InBuildPhase()?1.f:FMath::Pow(float(Rules->CombatSpeed),.28f)));
    if(Wick || Rime)AnimateElements();
    if(KeepAge>=0.f && TransplantAt<0)
    {
        // Acknowledgement is visual only. Never move the tile, base or attack origin.
        KeepAge+=FMath::Min(DeltaSeconds,.05f);
        const float T=FMath::Clamp(KeepAge/.32f,0.f,1.f);
        const float Hop=FMath::Clamp((T-.12f)/.56f,0.f,1.f);
        const float Air=4.f*Hop*(1.f-Hop);
        const float Dip=FMath::Sin(PI*FMath::Min(1.f,T/.16f));
        const float Settle=FMath::Sin(2.f*PI*FMath::Clamp((T-.68f)/.32f,0.f,1.f))*(1.f-T)*3.f;
        const float Press=.16f*Dip+.13f*Settle-.09f*Air;
        const float Height=RollLift*(1.f-FMath::SmoothStep(0.f,.15f,T))+SeedSporeBoard::Cell*(.31f+.020f*Tier)*Air;
        MeshComponent->SetRelativeLocation(RestOffset+FVector(0,0,Height));
        MeshComponent->SetRelativeScale3D(RestScale*FVector(1+Press*.62f,1+Press*.62f,1-Press));
        MeshComponent->SetWorldRotation(FRotator(-8*Air,77+17*Air*FMath::Sin(2*PI*Hop),11*Air-7*Settle));
        if(T>=1.f){KeepAge=-1.f;RollLift=0.f;}
    }
    else if(TransplantAt>=0)
    {
        if(KeepAge>=0.f){KeepAge=-1.f;RollLift=0.f;MeshComponent->SetRelativeScale3D(RestScale);}
        const float Age=GetWorld()->GetTimeSeconds()-TransplantAt;
        const auto* Local=::Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController());
        const bool Still=Local && Local->UsesReducedMotion();
        const float Slide=FMath::SmoothStep(.105f,.44f,Age);
        const float Lift=Age<.44f?FMath::Sin(PI*FMath::Clamp(Age/.44f,0.f,1.f))*SeedSporeBoard::Cell*.83f:
            12*FMath::Sin(PI*FMath::Clamp((Age-.44f)/.16f,0.f,1.f));
        const FVector Offset=Still?FVector::ZeroVector:(TransplantFrom-GetActorLocation())*(1-Slide)+FVector(0,0,Lift);
        MeshComponent->SetRelativeLocation(Offset+RestOffset);
        if(LandingDue && Age>=.44f)
        {
            LandingDue=false;
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("VineLand"));
        }
        if(Age>=1.06f)TransplantAt=-10;
    }
    else if(RollCueUntil>=0.f)
    {
        const float Clock=GetWorld()->GetTimeSeconds();
        const bool Active=Clock<=RollCueUntil && Rules && Rules->Draft.Contains(this);
        const float Goal=Active?SeedSporeBoard::Cell*(.075f+.052f*FMath::Sin(Clock*5.6f+GetActorLocation().X*.003f)):0.f;
        RollLift=FMath::FInterpTo(RollLift,Goal,DeltaSeconds,16.f);
        if(!Active && RollLift<.2f){RollLift=0.f;RollCueUntil=-1.f;}
        MeshComponent->SetRelativeLocation(RestOffset+FVector(0,0,RollLift));
    }
}

void ASeedSporeTower::AdvanceCombat(float DeltaSeconds, TConstArrayView<ASeedSporeCreep*> TargetsInPlay,TConstArrayView<ASeedSporeTower*> Sources)
{
    const bool Returning=BeamTime>0;
    BeamTime = FMath::Max(0.f,.31f-AttackAge);
    EffectAge+=DeltaSeconds;
    BurningNow=FMath::Max(0.f,BurningNow-DeltaSeconds);
    PetalPulse=FMath::Max(0.f,PetalPulse-DeltaSeconds);
    Mana=FMath::Min(MaxMana,Mana+ManaRegen*DeltaSeconds);
    Haste=FMath::Max(0.f,Haste-DeltaSeconds);
    UpdateRank();
    for(int32 I=Pending.Num()-1;I>=0;--I)
    {
        auto& Impact=Pending[I];
        Impact.Delay-=DeltaSeconds;
        auto* Enemy=Impact.Enemy.Get();
        if(!Enemy || !Enemy->IsAlive()) {Pending.RemoveAtSwap(I);continue;}
        if(Impact.Primary) LastImpact=Enemy->DisplayPoint()+FVector(0,0,40*SeedSporeBoard::PestScale);
        if(Impact.Delay>0) continue;
        if(Impact.Duration>0) Enemy->Slow(Impact.Factor,Impact.Duration,this);
        if(Impact.Primary)
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->BotanicalSound(ImpactVoice,LastImpact,true,VoicePitch,false,FName(*TowerId));
        if(PoisonRate>0) Enemy->ApplyPoison(this,PoisonRate,SlowSeconds,bStackPoison);
        if(ArmorPenalty>0) Enemy->ReduceArmor(ArmorPenalty,ArmorSeconds,false,this);
        if(Impact.Primary && TowerId==TEXT("n003")) Enemy->ReduceArmor(12.f,2.5f,true,this);
        if(BlastRadius()>0)
        {
            Enemy->RecordArea(this,TEXT("Splash"),Impact.Power);
            Enemy->AreaFlash=.28f;
            Enemy->AreaHue=PoisonRate>0?FLinearColor(.43f,1.f,.12f):Impact.Duration>0?FLinearColor(.27f,.78f,1.f):Pollen;
            PetalPulse=.27f;
            PetalHue=Enemy->AreaHue;
        }
        Enemy->ReceiveHit(Impact.Power,this);
        Pending.RemoveAtSwap(I);
    }
    auto* AnimationMode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    const double Phase=GetWorld()->GetTimeSeconds()*SwayRate+GetActorLocation().X*.014+GetActorLocation().Y*.023;
    const float PulseAge=FMath::Clamp(AttackAge/.31f,0.f,1.f);
    const float Swing=FMath::Sin(PI*PulseAge);
    // A short snap and a softer return. Heavy lobbers rock, quick shots barely twitch.
    const float Stroke=PulseAge;
    const float Snap=Stroke<1.f?FMath::Sin(PI*FMath::Pow(Stroke,.65f))*(1.f-Stroke):0.f;
    const float Windup=BlastRadius()>0?2.3f:AttackStyle==TEXT("Vine")?2.1f:AttackStyle==TEXT("Chime")?1.95f:1.72f;
    const float Kick=(Snap*Windup-.18f*FMath::Sin(PI*Stroke*2.f))*
        (bHybrid?5.f+BloomStage*.31f:4.2f+Tier*.65f)*(AttackStyle==TEXT("Dew")?.64f:1.f);
    if(!bSpore && (!AnimationMode || AnimationMode->InAnimationView(GetActorLocation())) && LastSwayFrame!=GFrameCounter)
    {
        LastSwayFrame=GFrameCounter;
        const auto* PC=::Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController());
        const double Time=GetWorld()->GetTimeSeconds();
        const double Breeze=Time*1.68+GetActorLocation().X*.003+GetActorLocation().Y*.002;
        const double Idle=PC && PC->UsesReducedMotion()?0.:1.;
        if(Idle && RingStones && RingStones->GetInstanceCount())PoseRingStones(Time,false);
        // Keep the roots planted. Woody canopies turn slowly, long stems bend
        // with a trailing nod, and seed heads occasionally peek over the rim.
        const double Wind=FMath::Sin(Breeze*.66+Pattern*.49);
        const double Beat=.5+.5*FMath::Sin(Phase*.58+Pattern*1.26);
        const double Peek=Beat*Beat*Beat*Beat;
        const double Flex=bHybrid?FMath::Clamp(VisualHeight/SeedSporeBoard::Cell,.65,1.65):1.;
        const double Lean=Idle*(bHybrid?SwayDegrees*Flex*(FMath::Sin(Phase)+.65*Wind):
            1.68*FMath::Sin(Breeze)+Wind*(.93+1.33*Peek));
        const double Nod=Idle*(bHybrid?(1.15*Flex*Wind+Peek*SwayDegrees):
            FMath::Cos(Phase)*.74+Peek*(2.95-.26*Tier));
        const double Twist=Idle*Swing*(Pattern%2?-1.:1.)*(bHybrid?4.6:1.8);
        MeshComponent->SetWorldRotation(FRotator(Kick*AimDirection.Y*Idle+Nod,
            77+Twist+Idle*(SwayDegrees*FMath::Cos(.71*Phase)+(bHybrid?1.2:3.2)*Peek*Wind),Lean+Kick*AimDirection.X*Idle));
    }
    if(Bounce>0 || BloomTime>0 || BeamTime>0 || Returning)
    {
        BloomTime=FMath::Max(0.f,BloomTime-DeltaSeconds*1.35f);
        const bool Germinating=BloomTime>.43f && Kernel->GetStaticMesh()!=nullptr;
        Kernel->SetVisibility(Germinating);
        MeshComponent->SetVisibility(BloomTime<=.51f);
        if(Germinating)
        {
            const float Age=.96f-BloomTime;
            float Pop=FMath::Clamp(Age*8.f+.25f,.1f,1.f)*FMath::Clamp((BloomTime-.43f)*9.f,.05f,1.f);
            Kernel->SetRelativeScale3D(KernelScale*Pop*(1.f+.12f*FMath::Sin(Age*16)));
            Kernel->SetWorldRotation(FRotator(0,77+13*FMath::Sin(Age*18),0));
        }
        float T=FMath::Min(1.f,BloomTime/.51f);
        float Recoil=bSpore?.046f*Swing:.105f*Swing+Bounce*FMath::Cos(Phase*1.35);
        float Grow=1.f-.88f*T*T+.26f*FMath::Sin(PI*T);
        MeshComponent->SetRelativeScale3D(RestScale*FMath::Max(.04f,Grow-Recoil*.42f));
    }
    auto* Mode = GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if (!Mode || Mode->IsGameOver() || (!bLessonPreview && (Mode->InBuildPhase() || !Mode->GetActiveCreepCount())))
    {
        return;
    }

    const FVector Here = GetActorLocation();
    PulseTimer -= DeltaSeconds;
    if (BurnPerSecond > 0.f && PulseTimer <= 0.f)
    {
        PulseTimer = .25f;
        bool NewPulse=BurningNow<=0;
        for (auto* It:TargetsInPlay)
        {
            if (IsValid(It) && It->IsAlive() && SeedSporeBoard::CombatDistanceSquared(Here, It->GetActorLocation()) <= FMath::Square(BurnRange))
            {
                if(NewPulse && !bAttackEnabled)
                {
                    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
                    {
                        Audio->BotanicalSound(AttackStyle,Here,false,VoicePitch,false,FName(*TowerId));
                        Audio->BotanicalSound(ImpactVoice,It->GetActorLocation(),true,VoicePitch,false,FName(*TowerId));
                    }
                    NewPulse=false;
                }
                It->HeatFlash=.34f;
                BurningNow=.34f;
                SpellDamage(It,BurnPerSecond*PulseTimer,TEXT("Burn"));
            }
        }
    }

    TimeUntilAttack -= DeltaSeconds;
    if (!bAttackEnabled || TimeUntilAttack > 0.f)
    {
        return;
    }
    TArray<ASeedSporeCreep*, TInlineAllocator<16>> Candidates;
    TArray<ASeedSporeCreep*, TInlineAllocator<16>> Nearby;
    const bool Grabs=TowerId==TEXT("n002") || TowerId==TEXT("n003");
    const float Fringe=FMath::Max3(Splash,HalfSplash,QuarterSplash);
    for (auto* It:TargetsInPlay)
    {
        if (!IsValid(It) || !It->IsAlive()) continue;
        const float D2=SeedSporeBoard::CombatDistanceSquared(Here,It->GetActorLocation());
        if(Fringe>0 && D2<=FMath::Square(Range+Fringe) && TargetListsOverlap(SplashTargets,It->GetTargetedAs()))
            Nearby.Add(It);
        if (D2>FMath::Square(FMath::Max(Range,130.f)))continue;
        if (!TargetListsOverlap(Targets, It->GetTargetedAs()) || (Grabs && !It->CanHold())) continue;
        const float Reach = TowerId == TEXT("n000") && !It->GetTargetedAs().Contains(TEXT("air")) ? 130.f : Range;
        if (D2 <= FMath::Square(Reach))
        {
            Candidates.Add(It);
        }
    }
    if (Candidates.IsEmpty())
    {
        TimeUntilAttack = .08f;
        return;
    }
    Candidates.Sort([Here](const ASeedSporeCreep& A, const ASeedSporeCreep& B)
    {
        return FVector::DistSquared2D(Here, A.GetActorLocation()) < FVector::DistSquared2D(Here, B.GetActorLocation());
    });

    // Prioritise a direct order only while it is a legal target. Preserve secondary shots.
    if(auto* Mark=FocusTarget.Get())
    {
        const int Index=Candidates.IndexOfByKey(Mark);
        if(Index>0) {Candidates.RemoveAt(Index);Candidates.Insert(Mark,0);}
    }
    const auto Weapon=StatsFromSources(true,Sources);
    const bool bHold = TowerId == TEXT("n002");
    const bool bAncient = TowerId == TEXT("n003");
    LastInterval=Weapon.Interval;
    // Keep fractional time between consecutive shots so the rate stays stable across frame rates.
    TimeUntilAttack=LastInterval+FMath::Max(TimeUntilAttack,-FMath::Min(DeltaSeconds,LastInterval*.5f));
    BeginBotanicalAttack(Candidates[0]->DisplayPoint()+FVector(0,0,40*SeedSporeBoard::PestScale));
#if !UE_BUILD_SHIPPING
    if(Mode->GetCurrentWave()>=3 && FParse::Param(FCommandLine::Get(),TEXT("GardenCheck")))
        UE_LOG(LogTemp,Log,TEXT("GardenAttack %s %s"),*TowerId,*AttackStyle.ToString());
#endif
    float Shot = Damage;
    for (int32 Index = 0; Index < DamageDice && DamageSides > 0; ++Index)
    {
        Shot += FMath::RandRange(1, DamageSides);
    }
    if (TowerId == TEXT("n00C"))
    {
        Shot = 10.f * Kills + 20.f * Mode->GetCurrentWave();
    }
    else if (bHold || bAncient)
    {
        Shot = bHold ? 160.f + 20.f * Kills : 50.f * Mode->GetCurrentWave() + Kills * FMath::RandRange(5, 120);
    }
    else
    {
        float Multiplier=1.f;
        for(const auto& Critical:Criticals)
            if(FMath::FRand()*100.f<Critical.Chance) Multiplier=FMath::Max(Multiplier,Critical.Scale);
        Shot*=Multiplier;
    }
    if(!Grabs && TowerId!=TEXT("n00C")) Shot *= 1.f + Weapon.Boost;
    auto QueueHit=[&](ASeedSporeCreep* Enemy, float Hit, bool Primary)
    {
        const bool Lock=(bHold||bAncient) && Primary;
        const float Duration=Lock?0.f:(TowerId==TEXT("n001") && (Enemy->UnitCode==TEXT("h02S") || Enemy->UnitCode==TEXT("h04Q") ||
            Enemy->UnitCode==TEXT("h02T") || Enemy->UnitCode==TEXT("H036") || Enemy->UnitCode==TEXT("H04B"))?0.f:SlowSeconds);
        const FString HitType = TowerId == TEXT("n000") && Enemy->GetTargetedAs().Contains(TEXT("air"))
            ? FString(TEXT("pierce")) : AttackType;
        const float Power=Mode->CalculateTowerDamage(Hit,HitType,Enemy->GetArmorType(),Enemy->GetArmor());
        Pending.Add(FSeedImpact{Enemy,.15f,Power,Lock?0.f:SlowFactor,Duration,Primary});
    };
    auto* Main=Candidates[0];
    QueueHit(Main,Shot,true);
    if(MaxTargets>1) Volley.Add(FPetalShot{Main,ReleasePoint,LastImpact,0,0});
    if(bHold || bAncient) Main->Slow(0,bHold?1.5f:2.5f,this);
    for(int32 Index=1; Index<FMath::Min(MaxTargets,Candidates.Num()); ++Index)
    {
        auto* Other=Candidates[Index];
        if(SeedSporeBoard::CombatDistanceSquared(Here,Other->GetActorLocation())>FMath::Square(ExtraRadius)) break;
        QueueHit(Other,ExtraPower>0?ExtraPower:Shot,false);
        Volley.Add(FPetalShot{Other,ReleasePoint,Other->DisplayPoint()+FVector(0,0,40*SeedSporeBoard::PestScale),0,Index});
    }
    // Splash is measured from the hit, including enemies slightly beyond weapon range.
    for(auto* Other:Nearby)
    {
        if(Other==Main) continue;
        const float Weight=SplashScale(FVector::Dist2D(Main->GetActorLocation(),Other->GetActorLocation())/SeedSporeBoard::ModelScale,Other->GetTargetedAs());
        if(Weight>0) QueueHit(Other,Shot*Weight,false);
    }
    const bool Root=TowerId==TEXT("h01N") || TowerId==TEXT("h02V");
    Trigger(Main,FMath::RandRange(1,Root?8:100));
}

void ASeedSporeTower::BeginBotanicalAttack(FVector Contact)
{
    ReleasePoint=ShotOrigin();
    LastImpact=Contact;
    AimDirection=(Contact-GetActorLocation()).GetSafeNormal2D();
    BeamTime=.31f;
    AttackAge=0.f;
    if(const double Radius=BlastRadius(); Radius>0.)
    {
        const auto* Rules=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
        const double Speed=Rules?FMath::Max(1.,double(Rules->CombatSpeed)):1.;
        const double Hold=SplashKind==ESplash::Sap?1.25:SplashKind==ESplash::Ice?1.12:SplashKind==ESplash::Fire?1.2:.98;
        if(Splashes.Num()>=3)Splashes.RemoveAt(0,1,EAllowShrinking::No);
        Splashes.Add(FSplashTrace{Contact-FVector(0,0,40.*SeedSporeBoard::PestScale-14.),SplashKind,
            GetWorld()->GetTimeSeconds()+.15/FMath::Pow(Speed,.28),Hold/FMath::Pow(Speed,.32),Radius});
    }
    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
        Audio->BotanicalSound(AttackStyle,GetActorLocation(),false,VoicePitch,false,FName(*TowerId));
}
